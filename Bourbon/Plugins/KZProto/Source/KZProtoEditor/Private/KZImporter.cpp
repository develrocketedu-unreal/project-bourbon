#include "KZPipeline.h"
#include "KZProtoTable.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Editor.h"
#include "Misc/PackageName.h"
#include "UObject/EnumProperty.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "UObject/StructOnScope.h"
#include "UObject/TextProperty.h"
#include "UObject/UnrealType.h"

namespace KZ
{
	static bool Fill(const FBook& Book, const FSchema& Schema, int32 Row, const UScriptStruct* Type, void* Memory, FString& Error);

	static bool Assign(const FBook& Book, FProperty* Property, void* Dest, const FString& Raw, FString& Error)
	{
		if (const FStrProperty* String = CastField<FStrProperty>(Property))
		{
			String->SetPropertyValue(Dest, Raw);

			return true;
		}

		if (const FTextProperty* Text = CastField<FTextProperty>(Property))
		{
			Text->SetPropertyValue(Dest, FText::FromString(Raw));

			return true;
		}

		const FString Value = Raw.TrimStartAndEnd();

		if (Value.IsEmpty())
		{
			return true;
		}

		if (const FNameProperty* Name = CastField<FNameProperty>(Property))
		{
			if (Value.Len() >= NAME_SIZE)
			{
				return false;
			}

			Name->SetPropertyValue(Dest, FName(*Value));

			return true;
		}

		if (const FBoolProperty* Boolean = CastField<FBoolProperty>(Property))
		{
			bool OutFlag;
			if (!TryParseBool(Value, OutFlag))
			{
				return false;
			}

			Boolean->SetPropertyValue(Dest, OutFlag);

			return true;
		}

		if (const FNumericProperty* Number = CastField<FNumericProperty>(Property))
		{
			if (Number->IsInteger())
			{
				int64 OutInteger;
				if (!TryParseInteger(Value, OutInteger) || (Number->IsA<FIntProperty>() && (OutInteger < MIN_int32 || OutInteger > MAX_int32)))
				{
					return false;
				}

				Number->SetIntPropertyValue(Dest, static_cast<uint64>(OutInteger));

				return true;
			}

			double OutDouble;
			if (!TryParseDouble(Value, Number->IsA<FFloatProperty>(), OutDouble))
			{
				return false;
			}

			Number->SetFloatingPointPropertyValue(Dest, OutDouble);

			return true;
		}
		if (const FEnumProperty* Enum = CastField<FEnumProperty>(Property))
		{
			const UEnum* Definition = Enum->GetEnum();

			int64 OutInteger;
			if (!TryParseInteger(Value, OutInteger))
			{
				OutInteger = Definition->GetValueByNameString(Value);
			}

			if (OutInteger < 0 || !Definition->IsValidEnumValue(OutInteger) || (OutInteger == Definition->GetMaxEnumValue() && Definition->ContainsExistingMax()))
			{
				return false;
			}

			Enum->GetUnderlyingProperty()->SetIntPropertyValue(Dest, static_cast<uint64>(OutInteger));

			return true;
		}

		if (const FSoftObjectProperty* Soft = CastField<FSoftObjectProperty>(Property))
		{
			FString Path = FPackageName::ExportTextPathToObjectPath(Value);

			if (Soft->IsA<FSoftClassProperty>() && Path.StartsWith(TEXT("/Game/")) && !Path.EndsWith(TEXT("_C")))
			{
				Path += TEXT("_C");
			}

			if (!FPackageName::IsValidObjectPath(Path))
			{
				return false;
			}

			const FSoftObjectPath Reference(Path);

			UObject* Asset = Reference.TryLoad();

			if (!Asset || !Asset->IsA(Soft->PropertyClass))
			{
				return false;
			}

			if (const FSoftClassProperty* Class = CastField<FSoftClassProperty>(Property))
			{
				if (!CastChecked<UClass>(Asset)->IsChildOf(Class->MetaClass))
				{
					return false;
				}
			}

			Soft->SetPropertyValue(Dest, FSoftObjectPtr(Asset));

			return true;
		}

		if (const FStructProperty* Struct = CastField<FStructProperty>(Property))
		{
			for (const FSchema& Part : Book.PartArray)
			{
				if (Part.Name == Struct->Struct->GetName())
				{
					int64 OutKey;
					if (!TryParseInteger(Value, OutKey) || OutKey < MIN_int32 || OutKey > MAX_int32)
					{
						return false;
					}

					const int32* Row = Part.RowByKeyMap.Find(static_cast<int32>(OutKey));

					return Row && Fill(Book, Part, *Row, Struct->Struct, Dest, Error);
				}
			}

			const TCHAR* End = Property->ImportText_Direct(*Value, Dest, nullptr, PPF_None);

			return End && !*End;
		}

		return false;
	}

	static bool Fill(const FBook& Book, const FSchema& Schema, const int32 Row, const UScriptStruct* Type, void* Memory, FString& Error)
	{
		for (const FColumn& Column : Schema.ColumnArray)
		{
			const FString Raw = Schema.Sheet.Cell(Row, Column.Index);
			FProperty* Property = Type->FindPropertyByName(FName(*Column.Name));

			Error = FString::Printf(TEXT("%s · Invalid %s value or reference '%s'."), *CellLocation(Book.FileName, Schema.Sheet, Row, Column.Index), *Column.Type, *Raw.Left(80));

			if (!Property)
			{
				return false;
			}

			void* Dest = Property->ContainerPtrToValuePtr<void>(Memory);

			if (const FArrayProperty* Array = CastField<FArrayProperty>(Property))
			{
				TArray<FString> ItemArray;

				if (!SplitArray(Raw, ItemArray))
				{
					return false;
				}

				FScriptArrayHelper Helper(Array, Dest);

				Helper.Resize(ItemArray.Num());

				for (int32 Index = 0; Index < ItemArray.Num(); ++Index)
				{
					if (!Assign(Book, Array->Inner, Helper.GetRawPtr(Index), ItemArray[Index], Error))
					{
						return false;
					}
				}
			}
			else if (!Assign(Book, Property, Dest, Raw, Error))
			{
				return false;
			}
		}

		return true;
	}

	bool CheckBranch(const FSettings& Settings, const FBatch& Batch, FString& Error)
	{
		IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
		Registry.ScanPathsSynchronous({ TEXT("/Game/Proto") });
		TArray<FAssetData> AssetArray;
		Registry.GetAssetsByClass(UKZProtoTable::StaticClass()->GetClassPathName(), AssetArray);

		TSet<FName> SelectedSet;

		for (const FBook& Book : Batch.BookArray)
		{
			SelectedSet.Add(FName(*Book.PackageName()));
		}

		bool bRequireFullImport = false;

		for (const FAssetData& Asset : AssetArray)
		{
			if (!Asset.PackageName.ToString().StartsWith(TEXT("/Game/Proto/")))
			{
				continue;
			}

			const UKZProtoTable* Table = Cast<UKZProtoTable>(Asset.GetAsset());

			if (!Table || !Table->GetRowStruct())
			{
				Error = TEXT("Invalid table: ") + Asset.GetObjectPathString();
				return false;
			}

			const bool bDifferentBranch = Table->GetSourceBranch().IsEmpty() || Table->GetSourceBranch() != Settings.Branch;
			bRequireFullImport |= bDifferentBranch;

			if (SelectedSet.Contains(Asset.PackageName))
			{
				continue;
			}

			if (bDifferentBranch)
			{
				Error = FString::Printf(TEXT("Branch changed or unknown. Import all tables for '%s', including %s."), *Settings.Branch, *Asset.PackageName.ToString());
				return false;
			}
		}

		if (bRequireFullImport)
		{
			for (const FString& Path : Settings.Discover())
			{
				if (!Settings.FileArray.Contains(Path))
				{
					Error = FString::Printf(TEXT("Branch changed or unknown. Import all workbooks for '%s', including %s."), *Settings.Branch, *Path);

					return false;
				}
			}
		}
		return true;
	}

	bool Import(const FBatch& Batch, FString& Error)
	{
		if (GEditor && GEditor->PlayWorld)
		{
			Error = TEXT("Stop PIE before importing tables.");

			return false;
		}

		struct FPending
		{
			FString PackageName;
			UScriptStruct* ScriptType = nullptr;
			TArray<TSharedPtr<FStructOnScope>> RowArray;
			TStrongObjectPtr<UKZProtoTable> ExistingProtoTable;
			TStrongObjectPtr<UKZProtoTable> Staged;
			TStrongObjectPtr<UKZProtoTable> Target;
			FString Filename;
			FString Backup;

			bool bSaved = false;
		};

		TArray<FPending> PendingArray;
		TSet<FName> PackageSet;
		TSet<const UScriptStruct*> TypeSet;

		for (const FBook& Book : Batch.BookArray)
		{
			FPending& Pending = PendingArray.AddDefaulted_GetRef();
			Pending.PackageName = Book.PackageName();
			const FString& PackageName = Pending.PackageName;
			const FString TypePath = FString::Printf(TEXT("/Script/%s.%s"), FApp::GetProjectName(), *Book.Main.Name);
			UScriptStruct* Type = FindObject<UScriptStruct>(nullptr, *TypePath);
			Pending.ScriptType = Type;

			if (!Type || !Type->IsChildOf(FKZProto::StaticStruct()) || Type->GetMetaData(TEXT("KZSchema")) != Book.Hash)
			{
				Error = FString::Printf(TEXT("Import stopped because the compiled struct '%s' does not match the Excel columns."), *TypePath);

				return false;
			}

			TypeSet.Add(Type);
			PackageSet.Add(FName(*PackageName));

			for (const auto& Pair : Book.Main.RowByKeyMap)
			{
				auto Row = MakeShared<FStructOnScope>(Type);

				if (!Fill(Book, Book.Main, Pair.Value, Type, Row->GetStructMemory(), Error))
				{
					return false;
				}

				Pending.RowArray.Add(Row);
			}

			const FString ObjectPath = FString::Printf(TEXT("%s.%s"), *PackageName, *FPackageName::GetShortName(PackageName));

			if (FPackageName::DoesPackageExist(PackageName) || FindObject<UObject>(nullptr, *ObjectPath))
			{
				UKZProtoTable* Existing = LoadObject<UKZProtoTable>(nullptr, *ObjectPath);

				if (!Existing || Existing->GetRowStruct() != Type || Existing->GetPackage()->IsDirty())
				{
					Error = TEXT("Conflicting asset or unsaved edits: ") + ObjectPath;

					return false;
				}

				Pending.ExistingProtoTable.Reset(Existing);
			}
		}

		// Also compare against tables not represented in the selected folder.
		IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
		Registry.ScanPathsSynchronous({ TEXT("/Game/Proto") });

		TArray<FAssetData> OutAssetArray;
		Registry.GetAssetsByClass(UKZProtoTable::StaticClass()->GetClassPathName(), OutAssetArray);

		TSet<int32> OtherNumberSet;

		for (const FAssetData& Asset : OutAssetArray)
		{
			if (!Asset.PackageName.ToString().StartsWith(TEXT("/Game/Proto/")) || PackageSet.Contains(Asset.PackageName))
			{
				continue;
			}

			const UKZProtoTable* Table = Cast<UKZProtoTable>(Asset.GetAsset());

			if (!Table || !Table->GetRowStruct() || TypeSet.Contains(Table->GetRowStruct()))
			{
				Error = TEXT("Duplicate or missing row type: ") + Asset.GetObjectPathString();

				return false;
			}

			TypeSet.Add(Table->GetRowStruct());

			for (int32 Index = 0; Index < Table->GetRowCount(); ++Index)
			{
				const int32 Num = Table->GetRow(Index)->GetNum();

				if (Batch.NumberMap.Contains(Num) || OtherNumberSet.Contains(Num))
				{
					Error = FString::Printf(TEXT("%s · Duplicate Num %d. Already used in %s."), *Batch.NumberMap.FindRef(Num), Num, *Asset.GetObjectPathString());

					return false;
				}

				OtherNumberSet.Add(Num);
			}
		}

		IFileManager& Files = IFileManager::Get();
		const FString BackupDir = FPaths::ProjectSavedDir() / TEXT("KZProto/Backups");
		bool bCommitted = false;

		ON_SCOPE_EXIT
		{
			for (FPending& Pending : PendingArray)
			{
				if (!bCommitted && Pending.Target.IsValid())
				{
					UKZProtoTable* Table = Pending.Target.Get();
					Table->SwapRows(*Pending.Staged.Get());
					Table->GetPackage()->SetDirtyFlag(false);

					if (!Pending.ExistingProtoTable.IsValid())
					{
						if (Pending.bSaved)
						{
							FAssetRegistryModule::AssetDeleted(Table);
						}

						Table->ClearFlags(RF_Public | RF_Standalone);
						Table->MarkAsGarbage();
					}

					if (Pending.bSaved || (!Pending.Backup.IsEmpty() && !Files.FileExists(*Pending.Filename)))
					{
						const bool bRestored = Pending.Backup.IsEmpty() ? Files.Delete(*Pending.Filename) : Files.Copy(*Pending.Filename, *Pending.Backup) == COPY_OK;

						if (!bRestored)
						{
							Error += FString::Printf(TEXT("\nCould not restore %s. Backup: %s"), *Pending.Filename, *Pending.Backup);
							continue;
						}
					}
				}

				if (!Pending.Backup.IsEmpty())
				{
					Files.Delete(*Pending.Backup);
				}
			}
		};

		// Validate the entire batch and back up existing packages before changing any live table.
		for (FPending& Pending : PendingArray)
		{
			Pending.Staged.Reset(NewObject<UKZProtoTable>());

			if (!Pending.Staged->ReplaceRows(Pending.ScriptType, Pending.RowArray, Batch.Branch))
			{
				Error = TEXT("Invalid table: ") + Pending.PackageName;
				return false;
			}

			Pending.RowArray.Reset();
			Pending.Filename = FPackageName::LongPackageNameToFilename(Pending.PackageName, FPackageName::GetAssetPackageExtension());

			if (Files.FileExists(*Pending.Filename))
			{
				if (Files.IsReadOnly(*Pending.Filename) || !Files.MakeDirectory(*BackupDir, true))
				{
					Error = TEXT("Cannot write package or create its backup: ") + Pending.Filename;
					return false;
				}

				Pending.Backup = FPaths::CreateTempFilename(*BackupDir, TEXT("PT_"), TEXT(".bak"));

				if (Files.Copy(*Pending.Backup, *Pending.Filename, false) != COPY_OK)
				{
					Error = TEXT("Could not back up package: ") + Pending.Filename;

					return false;
				}
			}
		}

		for (FPending& Pending : PendingArray)
		{
			UPackage* Package = CreatePackage(*Pending.PackageName);

			Package->FullyLoad();

			UKZProtoTable* Table = Pending.ExistingProtoTable.Get();

			if (!Table)
			{
				Table = NewObject<UKZProtoTable>(Package, *FPackageName::GetShortName(Pending.PackageName), RF_Public | RF_Standalone);
			}

			Pending.Target.Reset(Table);
			Table->SwapRows(*Pending.Staged.Get());

			FSavePackageArgs Arguments;
			Arguments.TopLevelFlags = RF_Public | RF_Standalone;
			Arguments.SaveFlags = SAVE_NoError;

			if (!UPackage::SavePackage(Package, Table, *Pending.Filename, Arguments))
			{
				Error = FString::Printf(TEXT("Failed to save package: %s"), *Pending.Filename);
				return false;
			}

			Pending.bSaved = true;
		}

		bCommitted = true;

		for (const FPending& Pending : PendingArray)
		{
			if (!Pending.ExistingProtoTable.IsValid())
			{
				FAssetRegistryModule::AssetCreated(Pending.Target.Get());
			}
		}

		return true;
	}
}
