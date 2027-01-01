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
#include "Framework/Notifications/NotificationManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Widgets/Input/SCheckBox.h"

#define LOCTEXT_NAMESPACE "SAssetAuditPanel"

namespace AssetAuditColumns
{
	static const FName Name("Name");
	static const FName Class("Class");
	static const FName Size("Size");
	static const FName Deps("Deps");
	static const FName Total("Total");
	static const FName Flags("Flags");
	static const FName Chunk("Chunk");
}

//Helper to wrap text in quotes so commas inside don't split the column
static FString CsvQuote(const FString& Value)
{
	return TEXT("\"") + Value.Replace(TEXT("\""), TEXT("\"\"")) + TEXT("\"");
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
		else if (ColumnName == Chunk)
			{ Text = FText::FromString(Item->GetChunkText()); }

		const bool bFlagged = Item->bOversized || Item->bPossiblyUnused;

		//Color priority: both flags (red) --> oversized only (orange) --> possibly unused only (yellow)
		FSlateColor RowColor = FSlateColor::UseForeground();
		if (Item->bOversized && Item->bPossiblyUnused)
		{
			RowColor = FLinearColor(FColor::FromHex(TEXT("F5253D"))); //Oversized and possibly unused is red
		}
		else if (Item->bOversized)
		{
			RowColor = FLinearColor(FColor::FromHex(TEXT("F57520"))); //Oversized is orange
		}
		else if (Item->bPossiblyUnused)
		{
			RowColor = FLinearColor(FColor::FromHex(TEXT("F0C829"))); //Possibly unused is yellow
		}

		return SNew(SBox)
			.Padding(FMargin(4.f, 2.f))
			[
				SNew(STextBlock)
				.Text(Text)
				.ColorAndOpacity(RowColor)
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
			.VAlign(VAlign_Center)
			.Padding(6.f, 0.f, 0.f, 0.f)
			[
				SNew(SCheckBox)
					.IsEnabled(this, &SAssetAuditPanel::IsScanEnabled)
					.OnCheckStateChanged(this, &SAssetAuditPanel::OnHardOnlyChanged)
					.ToolTipText(LOCTEXT("HardOnlyTooltip", "Only count dependencies that load with the asset in the game (skips soft and editor-only references)"))
					[
						SNew(STextBlock)
							.Text(LOCTEXT("HardOnly", "Hard references only"))
					]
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

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(6.f, 0.f, 0.f, 0.f)
			[
				SNew(SButton)
					.Text(LOCTEXT("ExportButton", "Export CSV"))
					.IsEnabled(this, &SAssetAuditPanel::IsExportEnabled)
					.OnClicked(this, &SAssetAuditPanel::OnExportClicked)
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
				.SortMode(this, &SAssetAuditPanel::GetColumnSortMode, Name)
				.OnSort(this, &SAssetAuditPanel::OnColumnSortModeChanged)
				+ SHeaderRow::Column(Class).DefaultLabel(LOCTEXT("ColClass", "Class")).FillWidth(0.18f)
				.SortMode(this, &SAssetAuditPanel::GetColumnSortMode, Class)
				.OnSort(this, &SAssetAuditPanel::OnColumnSortModeChanged)
				+ SHeaderRow::Column(Size).DefaultLabel(LOCTEXT("ColSize", "Size")).FillWidth(0.12f)
				.SortMode(this, &SAssetAuditPanel::GetColumnSortMode, Size)
				.OnSort(this, &SAssetAuditPanel::OnColumnSortModeChanged)
				+ SHeaderRow::Column(Deps).DefaultLabel(LOCTEXT("ColDeps", "Deps")).FillWidth(0.08f)
				.SortMode(this, &SAssetAuditPanel::GetColumnSortMode, Deps)
				.OnSort(this, &SAssetAuditPanel::OnColumnSortModeChanged)
				+ SHeaderRow::Column(Total).DefaultLabel(LOCTEXT("ColTotal", "Total Size")).FillWidth(0.14f)
				.SortMode(this, &SAssetAuditPanel::GetColumnSortMode, Total)
				.OnSort(this, &SAssetAuditPanel::OnColumnSortModeChanged)
				+ SHeaderRow::Column(Chunk).DefaultLabel(LOCTEXT("ColChunk", "Chunk")).FillWidth(0.08f)
				.SortMode(this, &SAssetAuditPanel::GetColumnSortMode, Chunk)
				.OnSort(this, &SAssetAuditPanel::OnColumnSortModeChanged)
				+ SHeaderRow::Column(Flags).DefaultLabel(LOCTEXT("ColFlags", "Flags")).FillWidth(0.20f) //Flags not sortable since they have neither .SortMode nor .OnSort
			)
		]
	];
}

//Fills in the path and scans it (used by the folder right-click menu)
void SAssetAuditPanel::AuditPath(const FString& Path)
{
	PathBox->SetText(FText::FromString(Path));
	if (IsScanEnabled())
	{
		OnScanClicked();
	}
}

//Scan Button Logic
FReply SAssetAuditPanel::OnScanClicked()
{
	//Asset Registry paths look like /Game/Characters (w/ no trailing slash)
	FString Path = PathBox->GetText().ToString().TrimStartAndEnd();
	while (Path.Len() > 1 && Path.EndsWith(TEXT("/")))
	{
		Path.LeftChopInline(1);
	}

	TArray<FAssetAuditRow> Results = Auditor.Scan(FName(*Path), OversizeThresholdBytes, bHardOnly);

	Items.Reset(Results.Num());
	for (FAssetAuditRow& Row : Results)
	{
		Items.Add(MakeShared<FAssetAuditRow>(MoveTemp(Row)));
	}

	//Applies the user's current column sort to the new results (default is Total Size, descending)
	SortItems();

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

//Rescan right away so the table always matches the checkbox
void SAssetAuditPanel::OnHardOnlyChanged(ECheckBoxState NewState)
{
	bHardOnly = (NewState == ECheckBoxState::Checked);
	if (Items.Num() > 0)
	{
		OnScanClicked();
	}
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

//CSV Export Button
bool SAssetAuditPanel::IsExportEnabled() const
{
	//Nothing to export until a scan has found assets
	return Items.Num() > 0;
}

FReply SAssetAuditPanel::OnExportClicked()
{
	FString Csv = TEXT("Name,Class,Path,Chunk,SizeBytes,Deps,TotalBytes,Oversized,PossiblyUnused\n");

	for (const TSharedPtr<FAssetAuditRow>& Item : Items)
	{
		Csv += FString::Printf(TEXT("%s,%s,%s,%s,%lld,%d,%lld,%s,%s\n"),
			*CsvQuote(Item->AssetName),
			*CsvQuote(Item->ClassName),
			*CsvQuote(Item->PackageName.ToString()),
			*CsvQuote(Item->GetChunkText()),
			Item->DiskSizeBytes,
			Item->DependencyCount,
			Item->TotalSizeBytes,
			Item->bOversized ? TEXT("Yes") : TEXT("No"),
			Item->bPossiblyUnused ? TEXT("Yes") : TEXT("No"));
	}

	const FString FilePath = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AssetAudit.csv"));
	const bool bSaved = FFileHelper::SaveStringToFile(Csv, *FilePath, FFileHelper::EEncodingOptions::ForceUTF8);

	FNotificationInfo Info(bSaved
		? FText::Format(LOCTEXT("ExportDone", "Exported {0} assets to {1}"), FText::AsNumber(Items.Num()), FText::FromString(FilePath))
		: FText::Format(LOCTEXT("ExportFailed", "Couldn't save {0}. Is it open in another program?"), FText::FromString(FilePath)));
	Info.ExpireDuration = 5.f;

	TSharedPtr<SNotificationItem> Toast = FSlateNotificationManager::Get().AddNotification(Info);
	if (Toast.IsValid())
	{
		Toast->SetCompletionState(bSaved ? SNotificationItem::CS_Success : SNotificationItem::CS_Fail);
	}

	return FReply::Handled();
}

//Sort implementations
EColumnSortMode::Type SAssetAuditPanel::GetColumnSortMode(FName ColumnId) const
{
	//Only the active column shows an arrow
	return ColumnId == SortColumn ? SortMode : EColumnSortMode::None;
}

void SAssetAuditPanel::OnColumnSortModeChanged(EColumnSortPriority::Type Priority, const FName& ColumnId, EColumnSortMode::Type NewMode)
{
	SortColumn = ColumnId;
	SortMode = NewMode;   //the header flips Ascending/Descending
	SortItems();
	ListView->RequestListRefresh();
}

void SAssetAuditPanel::SortItems()
{
	using namespace AssetAuditColumns;
	const bool bAscending = (SortMode == EColumnSortMode::Ascending);

	Items.Sort([this, bAscending](const TSharedPtr<FAssetAuditRow>& A, const TSharedPtr<FAssetAuditRow>& B)
		{
			//Negative if A < B, positive if A > B, 0 if A == B
			int32 Result = 0;
			if (SortColumn == Name) { Result = A->AssetName.Compare(B->AssetName, ESearchCase::IgnoreCase); }
			else if (SortColumn == Class) { Result = A->ClassName.Compare(B->ClassName, ESearchCase::IgnoreCase); }
			else if (SortColumn == Size) { Result = (A->DiskSizeBytes > B->DiskSizeBytes) - (A->DiskSizeBytes < B->DiskSizeBytes); }
			else if (SortColumn == Deps) { Result = A->DependencyCount - B->DependencyCount; }
			else if (SortColumn == Total) { Result = (A->TotalSizeBytes > B->TotalSizeBytes) - (A->TotalSizeBytes < B->TotalSizeBytes); }
			else if (SortColumn == Chunk) { Result = A->GetFirstChunk() - B->GetFirstChunk(); }

			return bAscending ? Result < 0 : Result > 0;
		});
}

#undef LOCTEXT_NAMESPACE
