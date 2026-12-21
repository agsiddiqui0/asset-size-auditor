#include "SAssetAuditPanel.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Modules/ModuleManager.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SHeaderRow.h"
#include "Widgets/Views/STableRow.h"

#define LOCTEXT_NAMESPACE "SAssetAuditPanel"

namespace AssetAuditColumns
{
	static const FName Name("Name");
	static const FName Class("Class");
	static const FName Size("Size");
	static const FName Deps("Deps");
	static const FName Total("Total");
	static const FName Flags("Flags");
}

//One row of the results table (one text cell per column)
class SAssetAuditRow : public SMultiColumnTableRow<TSharedPtr<FAssetAuditRow>>
{
public:
	SLATE_BEGIN_ARGS(SAssetAuditRow) {}
		SLATE_ARGUMENT(TSharedPtr<FAssetAuditRow>, Item)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& OwnerTable)
	{
		Item = InArgs._Item;
		FSuperRowType::Construct(FSuperRowType::FArguments(), OwnerTable);
	}

	virtual TSharedRef<SWidget> GenerateWidgetForColumn(const FName& ColumnName) override
	{
		using namespace AssetAuditColumns;

		FText Text;
		if (ColumnName == Name)       
			{ Text = FText::FromString(Item->AssetName); }
		else if (ColumnName == Class) 
			{ Text = FText::FromString(Item->ClassName); }
		else if (ColumnName == Size)  
			{ Text = FText::AsMemory(static_cast<uint64>(Item->DiskSizeBytes)); }
		else if (ColumnName == Deps)  
			{ Text = FText::AsNumber(Item->DependencyCount); }
		else if (ColumnName == Total) 
			{ Text = FText::AsMemory(static_cast<uint64>(Item->TotalSizeBytes)); }
		else if (ColumnName == Flags)
		{
			TArray<FString> Parts;
			if (Item->bOversized)      { Parts.Add(TEXT("Oversized")); }
			if (Item->bPossiblyUnused) { Parts.Add(TEXT("Possibly unused")); }
			Text = FText::FromString(FString::Join(Parts, TEXT(", ")));
		}

		const bool bFlagged = Item->bOversized || Item->bPossiblyUnused;

		return SNew(SBox)
			.Padding(FMargin(4.f, 2.f))
			[
				SNew(STextBlock)
				.Text(Text)
				.ColorAndOpacity(bFlagged ? FSlateColor(FLinearColor(1.f, 0.45f, 0.35f)) : FSlateColor::UseForeground())
			];
	}

private:
	TSharedPtr<FAssetAuditRow> Item;
};

void SAssetAuditPanel::Construct(const FArguments& InArgs)
{
	using namespace AssetAuditColumns;

	ChildSlot
	[
		SNew(SVerticalBox)

		//Path box + Scan button
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(4.f)
		[
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(0.f, 0.f, 6.f, 0.f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("PathLabel", "Content path:"))
			]

			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			[
				SAssignNew(PathBox, SEditableTextBox)
				.Text(FText::FromString(TEXT("/Game")))
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(6.f, 0.f, 0.f, 0.f)
			[
				SNew(SButton)
				.Text(LOCTEXT("ScanButton", "Scan"))
				.IsEnabled(this, &SAssetAuditPanel::IsScanEnabled)
				.OnClicked(this, &SAssetAuditPanel::OnScanClicked)
			]
		]

		//Status line
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(4.f, 0.f)
		[
			SAssignNew(StatusText, STextBlock)
			.Text(LOCTEXT("StatusIdle", "Enter a content path (like /Game) and click Scan."))
		]

		//Results table
		+ SVerticalBox::Slot()
		.FillHeight(1.f)
		.Padding(4.f)
		[
			SAssignNew(ListView, SListView<TSharedPtr<FAssetAuditRow>>)
			.ListItemsSource(&Items)
			.OnGenerateRow(this, &SAssetAuditPanel::OnGenerateRow)
			.SelectionMode(ESelectionMode::Single)
			.HeaderRow
			(
				SNew(SHeaderRow)
				+ SHeaderRow::Column(Name).DefaultLabel(LOCTEXT("ColName", "Name")).FillWidth(0.28f)
				+ SHeaderRow::Column(Class).DefaultLabel(LOCTEXT("ColClass", "Class")).FillWidth(0.18f)
				+ SHeaderRow::Column(Size).DefaultLabel(LOCTEXT("ColSize", "Size")).FillWidth(0.12f)
				+ SHeaderRow::Column(Deps).DefaultLabel(LOCTEXT("ColDeps", "Deps")).FillWidth(0.08f)
				+ SHeaderRow::Column(Total).DefaultLabel(LOCTEXT("ColTotal", "Total Size")).FillWidth(0.14f)
				+ SHeaderRow::Column(Flags).DefaultLabel(LOCTEXT("ColFlags", "Flags")).FillWidth(0.20f)
			)
		]
	];
}

FReply SAssetAuditPanel::OnScanClicked()
{
	//Asset Registry paths look like /Game/Characters (w/ no trailing slash)
	FString Path = PathBox->GetText().ToString().TrimStartAndEnd();
	while (Path.Len() > 1 && Path.EndsWith(TEXT("/")))
	{
		Path.LeftChopInline(1);
	}

	TArray<FAssetAuditRow> Results = Auditor.Scan(FName(*Path), OversizeThresholdBytes);

	Items.Reset(Results.Num());
	for (FAssetAuditRow& Row : Results)
	{
		Items.Add(MakeShareable(&Row));
	}

	//Start with largest total cost
	Items.Sort([](const TSharedPtr<FAssetAuditRow>& A, const TSharedPtr<FAssetAuditRow>& B)
	{
		return A->TotalSizeBytes > B->TotalSizeBytes;
	});

	ListView->RequestListRefresh();

	//Calculate totals for summary line
	int64 TotalBytes = 0;
	int32 NumOversized = 0;
	int32 NumUnused = 0;

	for (const TSharedPtr<FAssetAuditRow>& Item : Items)
	{
		TotalBytes += Item->DiskSizeBytes;
		if (Item->bOversized)
		{
			NumOversized++;	
		}
		if (Item->bPossiblyUnused)
		{
			NumUnused++;	
		}
	}

	StatusText->SetText(Items.Num() > 0
		? FText::Format(LOCTEXT("StatusDone", "{0} assets under {1}: {2}, {3} oversized, {4} possibly unused"),
			FText::AsNumber(Items.Num()),
			FText::FromString(Path),
			FText::AsMemory(static_cast<uint64>(TotalBytes)),
			FText::AsNumber(NumOversized),
			FText::AsNumber(NumUnused))
		: FText::Format(LOCTEXT("StatusEmpty", "No assets found under {0}. Paths look like /Game or /Game/Characters."), FText::FromString(Path)));

	return FReply::Handled();
}

bool SAssetAuditPanel::IsScanEnabled() const
{
	//Registry is still filling in right after the editor starts so a scan then would miss assets
	const IAssetRegistry& AR = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
	return !AR.IsLoadingAssets();
}

TSharedRef<ITableRow> SAssetAuditPanel::OnGenerateRow(TSharedPtr<FAssetAuditRow> Item, const TSharedRef<STableViewBase>& OwnerTable)
{
	return SNew(SAssetAuditRow, OwnerTable).Item(Item);
}

#undef LOCTEXT_NAMESPACE
