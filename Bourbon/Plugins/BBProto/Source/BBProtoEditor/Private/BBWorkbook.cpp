#include "BBWorkbook.h"
#include "Misc/FileHelper.h"
#include "Misc/ScopeExit.h"

THIRD_PARTY_INCLUDES_START
#define ZIP_STATIC
#include <libzip/zip.h>
#undef ZIP_STATIC
#include <pugixml.hpp>
THIRD_PARTY_INCLUDES_END

namespace BB
{
	FString FSheet::Cell(const int32 Row, const int32 ColumnIndex) const
	{
		const auto* CellMap = RowMap.Find(Row);
		return CellMap ? CellMap->FindRef(ColumnIndex) : FString();
	}

	int32 FSheet::Column(const int32 Row, const FString& Value) const
	{
		if (const auto* CellMap = RowMap.Find(Row))
		{
			for (const auto& Pair : *CellMap)
			{
				if (Pair.Value.TrimStartAndEnd().Equals(Value, ESearchCase::IgnoreCase))
				{
					return Pair.Key;
				}
			}
		}

		return INDEX_NONE;
	}

	static bool ReadXml(zip_t* Archive, const FString& Path, pugi::xml_document& Doc)
	{
		zip_stat_t Info;
		zip_stat_init(&Info);

		if (zip_stat(Archive, TCHAR_TO_UTF8(*Path), 0, &Info) != 0 || Info.size == 0 || Info.size > 256ull * 1024 * 1024)
		{
			return false;
		}

		zip_file_t* File = zip_fopen_index(Archive, Info.index, 0);

		if (!File)
		{
			return false;
		}

		TArray<uint8> BufferArray;
		BufferArray.SetNumUninitialized(static_cast<int32>(Info.size));

		const auto Read = zip_fread(File, BufferArray.GetData(), Info.size);

		zip_fclose(File);

		return Read == BufferArray.Num() && Doc.load_buffer(BufferArray.GetData(), BufferArray.Num(), pugi::parse_default | pugi::parse_ws_pcdata_single);
	}

	static FString RichText(const pugi::xml_node Node)
	{
		FString Text = UTF8_TO_TCHAR(Node.child_value("t"));

		for (auto Run : Node.children("r"))
		{
			Text.Append(UTF8_TO_TCHAR(Run.child_value("t")));
		}

		return Text;
	}

	static bool ParseSheet(const pugi::xml_node Data, const TArray<FString>& SharedStringArray, FSheet& Sheet, FString& Error)
	{
		int32 Number = 0;

		for (auto Row : Data.children("row"))
		{
			Number = Row.attribute("r").as_int(Number + 1);
			int32 ColumnIndex = 0;

			for (auto Cell : Row.children("c"))
			{
				const FString Ref = UTF8_TO_TCHAR(Cell.attribute("r").value());

				if (!Ref.IsEmpty())
				{
					ColumnIndex = 0;

					for (const TCHAR Ch : Ref)
					{
						if (Ch < 'A' || Ch > 'Z')
						{
							break;
						}

						ColumnIndex = ColumnIndex * 26 + Ch - 'A' + 1;

						if (ColumnIndex > 16384)
						{
							return false;
						}
					}

					if (ColumnIndex == 0)
					{
						return false;
					}

					--ColumnIndex;
				}

				const FString Type = UTF8_TO_TCHAR(Cell.attribute("t").value());
				// Formula cells use only the result cached by Excel. Never evaluate the formula.
				FString Value = UTF8_TO_TCHAR(Cell.child_value("v"));

				if (Type == TEXT("e") || (Cell.child("f") && !Cell.child("v").first_child()))
				{
					Error = FString::Printf(TEXT("%s!%s: Excel error or missing cached formula result. Recalculate and save."), *Sheet.Name, *Ref);

					return false;
				}

				if (Type == TEXT("s"))
				{
					const int32 Index = Cell.child("v").text().as_int(-1);

					if (!SharedStringArray.IsValidIndex(Index))
					{
						Error = FString::Printf(TEXT("%s!%s: invalid shared string"), *Sheet.Name, *Ref);

						return false;
					}

					Value = SharedStringArray[Index];
				}
				else if (Type == TEXT("inlineStr"))
				{
					Value = RichText(Cell.child("is"));
				}

				if (!Value.IsEmpty())
				{
					Sheet.RowMap.FindOrAdd(Number).Add(ColumnIndex, MoveTemp(Value));
				}

				++ColumnIndex;
			}
		}

		Sheet.RowMap.KeySort([](const int32 A, const int32 B) { return A < B; });

		return true;
	}

	bool ReadWorkbook(const FString& Path, TArray<FSheet>& SheetArray, FString& ErrorMessage)
	{
		ErrorMessage = FString::Printf(TEXT("Invalid or unreadable Excel workbook: %s"), *Path);

		TArray<uint8> ByteArray;

		if (!FFileHelper::LoadFileToArray(ByteArray, *Path))
		{
			return false;
		}

		zip_source_t* Source = zip_source_buffer_create(ByteArray.GetData(), ByteArray.Num(), 0, nullptr);

		if (!Source)
		{
			return false;
		}

		zip_t* Archive = zip_open_from_source(Source, ZIP_RDONLY, nullptr);

		if (!Archive)
		{
			zip_source_free(Source);

			return false;
		}

		ON_SCOPE_EXIT { zip_discard(Archive); };

		pugi::xml_document Workbook, Relations, Strings;

		if (!ReadXml(Archive, TEXT("xl/workbook.xml"), Workbook) || !ReadXml(Archive, TEXT("xl/_rels/workbook.xml.rels"), Relations))
		{
			return false;
		}

		TArray<FString> SharedStringArray;

		if (ReadXml(Archive, TEXT("xl/sharedStrings.xml"), Strings))
		{
			for (const auto Entry : Strings.child("sst").children("si"))
			{
				SharedStringArray.Add(RichText(Entry));
			}
		}

		for (auto SheetNode : Workbook.child("workbook").child("sheets").children("sheet"))
		{
			const auto Link = Relations.child("Relationships").find_child_by_attribute("Id", SheetNode.attribute("r:id").value());

			if (!Link)
			{
				return false;
			}

			// Only follow internal worksheets. Ignore macro sheets, VBA projects and external targets.
			const FString RelationType = UTF8_TO_TCHAR(Link.attribute("Type").value());
			const FString TargetMode = UTF8_TO_TCHAR(Link.attribute("TargetMode").as_string("Internal"));

			if (!RelationType.EndsWith(TEXT("/worksheet")) || TargetMode != TEXT("Internal"))
			{
				continue;
			}

			FString Target = UTF8_TO_TCHAR(Link.attribute("Target").value());

			if (!Target.RemoveFromStart(TEXT("/")))
			{
				Target.InsertAt(0, TEXT("xl/"));
			}

			pugi::xml_document Doc;
			if (!ReadXml(Archive, Target, Doc))
			{
				return false;
			}

			FSheet& Sheet = SheetArray.AddDefaulted_GetRef();
			Sheet.Name = UTF8_TO_TCHAR(SheetNode.attribute("name").value());

			if (!ParseSheet(Doc.child("worksheet").child("sheetData"), SharedStringArray, Sheet, ErrorMessage))
			{
				return false;
			}
		}

		if (SheetArray.IsEmpty())
		{
			return false;
		}

		ErrorMessage.Reset();

		return true;
	}
}
