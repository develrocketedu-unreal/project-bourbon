#include "BBProtoTableAssetDefinition.h"
#include <charconv>
#include "BBProtoTable.h"
#include "DetailsViewArgs.h"
#include "IDetailsView.h"
#include "IStructureDetailsView.h"
#include "PropertyEditorModule.h"
#include "Styling/AppStyle.h"
#include "Toolkits/AssetEditorToolkit.h"
#include "UObject/EnumProperty.h"
#include "UObject/Package.h"
#include "UObject/StructOnScope.h"
#include "UObject/TextProperty.h"
#include "UObject/UnrealType.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SHeaderRow.h"
#include "Widgets/Views/SListView.h"

namespace BBTableEditor
{
	static const FName TableTab(TEXT("BBProto.Rows"));
	static const FName IdColumn(TEXT("Id"));

	static FString FormatValue(const FProperty& Field, const void* Value)
	{
		if (const auto* Text = CastField<FTextProperty>(&Field))
		{
			return Text->GetPropertyValue(Value).ToString();
		}

		if (const auto* Enum = CastField<FEnumProperty>(&Field))
		{
			return Enum->GetEnum()->GetNameStringByValue(Enum->GetUnderlyingProperty()->GetSignedIntPropertyValue(Value));
		}

		// Use the shortest round-trippable representation so padding zeros are not searchable.
		if (Field.IsA<FFloatProperty>() || Field.IsA<FDoubleProperty>())
		{
			char Buffer[64] = {};
			const auto* Float = CastField<FFloatProperty>(&Field);
			const auto [ptr, ec] = Float ? std::to_chars(Buffer, Buffer + 63, Float->GetPropertyValue(Value)) : std::to_chars(Buffer, Buffer + 63, CastFieldChecked<FDoubleProperty>(&Field)->GetPropertyValue(Value));

			if (ec == std::errc())
			{
				return FString(UTF8_TO_TCHAR(Buffer));
			}
		}

		if (const auto* Soft = CastField<FSoftObjectProperty>(&Field))
		{
			const FSoftObjectPath Path = Soft->GetPropertyValue(Value).ToSoftObjectPath();

			return Path.IsNull() ? TEXT("None") : Path.ToString();
		}

		if (const auto* Array = CastField<FArrayProperty>(&Field))
		{
			FScriptArrayHelper Elements(Array, Value);
			TArray<FString> PartArray;

			for (int32 Index = 0; Index < Elements.Num(); ++Index)
			{
				PartArray.Add(FormatValue(*Array->Inner, Elements.GetRawPtr(Index)));
			}

			return FString::Printf(TEXT("[%s]"), *FString::Join(PartArray, TEXT(", ")));
		}

		if (const auto* Struct = CastField<FStructProperty>(&Field))
		{
			TArray<FString> PartArray;

			for (TFieldIterator<FProperty> It(Struct->Struct); It; ++It)
			{
				PartArray.Add(FString::Printf(TEXT("%s=%s"), *It->GetName(), *FormatValue(**It, It->ContainerPtrToValuePtr<void>(Value))));
			}

			if (!PartArray.IsEmpty())
			{
				return FString::Join(PartArray, TEXT(", "));
			}
		}

		FString Result;
		Field.ExportTextItem_Direct(Result, Value, nullptr, nullptr, PPF_None);

		return Result;
	}

	struct FRow
	{
		int32 Index = INDEX_NONE;
		int32 Id = 0;
		TMap<FName, FString> CellMap;
	};

	using FItem = TSharedPtr<FRow>;

	class SRow final : public SMultiColumnTableRow<FItem>
	{
	public:
		SLATE_BEGIN_ARGS(SRow) {}
		SLATE_END_ARGS()

		void Construct(const FArguments&, const TSharedRef<STableViewBase>& Owner, FItem InItem)
		{
			Item = InItem;

			SMultiColumnTableRow<FItem>::Construct(FSuperRowType::FArguments(), Owner);
		}

		virtual TSharedRef<SWidget> GenerateWidgetForColumn(const FName& Column) override
		{
			const FString& Value = Item->CellMap.FindChecked(Column);
			const FText Preview = FText::FromString(Value.Replace(TEXT("\r"), TEXT(" ")).Replace(TEXT("\n"), TEXT(" ")));

			return SNew(SBox).Padding(FMargin(6, 4)).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(Preview).OverflowPolicy(ETextOverflowPolicy::Ellipsis).ToolTipText(FText::FromString(Value))
			];
		}

	private:
		FItem Item;
	};

	class STableView final : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(STableView) {}
		SLATE_END_ARGS()

		void Construct(const FArguments&, UBBProtoTable* InTable)
		{
			Table = InTable;
			FDetailsViewArgs ViewArgs;
			ViewArgs.NameAreaSettings = FDetailsViewArgs::HideNameArea;
			ViewArgs.bAllowSearch = false;
			ViewArgs.bHideSelectionTip = true;
			ViewArgs.bShowOptions = false;
			FStructureDetailsViewArgs StructArgs;
			StructArgs.bShowObjects = true;
			StructArgs.bShowInterfaces = true;

			Details = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor")).CreateStructureDetailView(ViewArgs, StructArgs, TSharedPtr<FStructOnScope>());
			Details->GetDetailsView()->SetIsPropertyEditingEnabledDelegate(FIsPropertyEditingEnabled::CreateLambda([]() { return false; }));

			Header = SNew(SHeaderRow);

			ChildSlot
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(8)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 16, 0)
					[
						SNew(STextBlock).Text(FText::FromName(InTable->GetFName())).Font(FAppStyle::GetFontStyle("BoldFont"))
					]
					+ SHorizontalBox::Slot().FillWidth(1)
					[
						SAssignNew(Search, SSearchBox).HintText(FText::FromString(TEXT("Search by Id or cell value"))).OnTextChanged(this, &STableView::Filter)
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16, 0, 0, 0)
					[
						SAssignNew(Counter, STextBlock)
					]
				]
				+ SVerticalBox::Slot().FillHeight(1)
				[
					SNew(SSplitter).Orientation(Orient_Vertical)
					+ SSplitter::Slot().Value(0.58f)
					[
						SNew(SOverlay)
						+ SOverlay::Slot()
						[
							SNew(SScrollBox).Orientation(Orient_Horizontal).ConsumeMouseWheel(EConsumeMouseWheel::Never)
							+ SScrollBox::Slot()
							[
								SAssignNew(GridBox, SBox)
								[
									SAssignNew(List, SListView<FItem>)
									.ListItemsSource(&FilteredArray)
									.SelectionMode(ESelectionMode::Single)
									.HeaderRow(Header)
									.OnGenerateRow_Lambda([](FItem Item, const TSharedRef<STableViewBase>& Owner) -> TSharedRef<ITableRow> { return SNew(SRow, Owner, Item); })
									.OnSelectionChanged(this, &STableView::Select)
								]
							]
						]
						+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
						[
							SAssignNew(Empty, STextBlock).Visibility(EVisibility::Collapsed)
						]
					]
					+ SSplitter::Slot().Value(0.42f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(8, 6)
						[
							SAssignNew(DetailTitle, STextBlock).Font(FAppStyle::GetFontStyle("BoldFont"))
						]
						+ SVerticalBox::Slot().FillHeight(1)
						[
							Details->GetWidget().ToSharedRef()
						]
					]
				]
			];

			Rebuild();

			if (Table.IsValid())
			{
				Table->OnRowsChanged.AddSP(this, &STableView::Rebuild);
			}
		}

		~STableView() override
		{
			if (Table.IsValid())
			{
				Table->OnRowsChanged.RemoveAll(this);
			}
		}

	private:
		void Rebuild()
		{
			RowArray.Reset();
			Header->ClearColumns();

			const UScriptStruct* Type = Table->GetRowStruct();

			if (!Type)
			{
				Filter(Search->GetText());

				return;
			}

			TArray<const FProperty*> FieldArray;
			for (TFieldIterator<FProperty> It(Type); It; ++It)
			{
				if (It->GetFName() == IdColumn)
				{
					FieldArray.Insert(*It, 0);
				}
				else
				{
					FieldArray.Add(*It);
				}
			}

			float Width = 0;
			for (const FProperty* Field : FieldArray)
			{
				const float Size = Field->GetFName() == IdColumn ? 90.0f : FMath::Max(140.0f, Field->GetName().Len() * 8.0f + 30.0f);

				Width += Size;

				Header->AddColumn(SHeaderRow::Column(Field->GetFName()).DefaultLabel(FText::FromName(Field->GetFName())).DefaultTooltip(Field->GetToolTipText()).FillWidth(Size));
			}

			GridBox->SetMinDesiredWidth(Width);

			for (int32 Index = 0; Index < Table->GetRowCount(); ++Index)
			{
				const FBBProto* Data = Table->GetRow(Index);

				if (!Data)
				{
					continue;
				}

				FItem Row = MakeShared<FRow>();
				Row->Index = Index;
				Row->Id = Data->GetId();

				for (const FProperty* Field : FieldArray)
				{
					Row->CellMap.Add(Field->GetFName(), FormatValue(*Field, Field->ContainerPtrToValuePtr<void>(Data)));
				}

				RowArray.Add(MoveTemp(Row));
			}

			Filter(Search->GetText());
		}

		void Filter(const FText& Text)
		{
			const FString Query = Text.ToString().TrimStartAndEnd();

			FilteredArray.Reset();
			FItem Next;

			for (const FItem& Row : RowArray)
			{
				bool bMatch = Query.IsEmpty();

				for (const auto& Cell : Row->CellMap)
				{
					if (bMatch || Cell.Value.Contains(Query))
					{
						bMatch = true;
						break;
					}
				}

				if (bMatch)
				{
					FilteredArray.Add(Row);

					if (!Next || SelectedId == Row->Id)
					{
						Next = Row;
					}
				}
			}

			if (!Query.IsEmpty())
			{
				if (const auto* Exact = FilteredArray.FindByPredicate([&Query](const FItem& Row) { return Row->CellMap.FindRef(IdColumn) == Query; }))
				{
					Next = *Exact;
				}
			}

			Counter->SetText(FText::FromString(FString::Printf(TEXT("%d / %d rows  ·  Read-only"), FilteredArray.Num(), RowArray.Num())));
			Empty->SetText(FText::FromString(RowArray.IsEmpty() ? TEXT("This table has no rows.") : TEXT("No matching rows.")));
			Empty->SetVisibility(Next ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
			List->RequestListRefresh();

			if (Next)
			{
				List->SetSelection(Next);
				List->RequestScrollIntoView(Next);
			}
			else
			{
				List->ClearSelection();
				Select(nullptr, ESelectInfo::Direct);
			}
		}

		void Select(const FItem Item, ESelectInfo::Type)
		{
			SelectedId.Reset();
			DetailTitle->SetText(FText::FromString(TEXT("Row Details")));

			const FBBProto* Data = Item && Table.IsValid() ? Table->GetRow(Item->Index) : nullptr;

			if (!Data || Data->GetId() != Item->Id)
			{
				Details->SetStructureData(nullptr);
				return;
			}

			// An import can replace the table's native storage while this tab stays open.
			const UScriptStruct* Type = Table->GetRowStruct();
			const TSharedRef<FStructOnScope> Copy = MakeShared<FStructOnScope>(Type);

			Type->CopyScriptStruct(Copy->GetStructMemory(), Data);

			Details->SetStructureData(Copy);
			SelectedId = Item->Id;
			DetailTitle->SetText(FText::FromString(FString::Printf(TEXT("Row Details  ·  Id %d"), Item->Id)));
		}

		TWeakObjectPtr<UBBProtoTable> Table;
		TArray<FItem> RowArray;
		TArray<FItem> FilteredArray;
		TOptional<int32> SelectedId;
		TSharedPtr<IStructureDetailsView> Details;
		TSharedPtr<SHeaderRow> Header;
		TSharedPtr<SBox> GridBox;
		TSharedPtr<SListView<FItem>> List;
		TSharedPtr<SSearchBox> Search;
		TSharedPtr<STextBlock> Counter;
		TSharedPtr<STextBlock> Empty;
		TSharedPtr<STextBlock> DetailTitle;
	};

	class FTableToolkit final : public FAssetEditorToolkit
	{
	public:
		void Open(UBBProtoTable* Table, const FAssetOpenArgs& Args)
		{
			const TSharedRef<FTabManager::FLayout> Layout = FTabManager::NewLayout("BBProtoTableEditor_v1")->AddArea(FTabManager::NewPrimaryArea()->Split(FTabManager::NewStack()->AddTab(TableTab, ETabState::OpenedTab)->SetHideTabWell(true)));
			const TArray<UObject*> ObjectArray = {Table};

			InitAssetEditor(Args.GetToolkitMode(), Args.ToolkitHost, TEXT("BBProtoTableEditor"), Layout, true, false, ObjectArray, false, false, EAssetOpenMethod::View);
		}

		virtual FName GetToolkitFName() const override { return TEXT("BBProtoTableEditor"); }
		virtual FText GetBaseToolkitName() const override { return FText::FromString(TEXT("BBProto Table")); }
		virtual FString GetWorldCentricTabPrefix() const override { return TEXT("BBProto "); }
		virtual FLinearColor GetWorldCentricTabColorScale() const override { return FLinearColor(FColor(47, 168, 172)); }

		virtual void RegisterTabSpawners(const TSharedRef<FTabManager>& Manager) override
		{
			FAssetEditorToolkit::RegisterTabSpawners(Manager);

			Manager->RegisterTabSpawner(TableTab, FOnSpawnTab::CreateSP(this, &FTableToolkit::SpawnTable)).SetDisplayName(GetBaseToolkitName()).SetReadOnlyBehavior(ETabReadOnlyBehavior::Custom);
		}

		virtual void UnregisterTabSpawners(const TSharedRef<FTabManager>& Manager) override
		{
			Manager->UnregisterTabSpawner(TableTab);

			FAssetEditorToolkit::UnregisterTabSpawners(Manager);
		}

	private:
		TSharedRef<SDockTab> SpawnTable(const FSpawnTabArgs&)
		{
			return SNew(SDockTab).TabRole(ETabRole::PanelTab)[SNew(STableView, CastChecked<UBBProtoTable>(GetEditingObject()))];
		}
	};
}

TSoftClassPtr<UObject> UBBProtoTableAssetDefinition::GetAssetClass() const
{
	return UBBProtoTable::StaticClass();
}

EAssetCommandResult UBBProtoTableAssetDefinition::OpenAssets(const FAssetOpenArgs& Args) const
{
	for (UBBProtoTable* Table : Args.LoadObjects<UBBProtoTable>())
	{
		MakeShared<BBTableEditor::FTableToolkit>()->Open(Table, Args);
	}

	return EAssetCommandResult::Handled;
}
