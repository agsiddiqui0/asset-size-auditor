// The Asset Auditor tab: a path box, a Scan button, and a table of results

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"
#include "AssetAuditCore.h"
#include "Widgets/Views/SHeaderRow.h"

class SEditableTextBox;
class STextBlock;

class SAssetAuditPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SAssetAuditPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void AuditPath(const FString& Path);

private:
	FReply OnScanClicked();
	FReply OnExportClicked();
	void OnHardOnlyChanged(ECheckBoxState NewState);
	bool IsScanEnabled() const;
	bool IsExportEnabled() const;
	TSharedRef<ITableRow> OnGenerateRow(TSharedPtr<FAssetAuditRow> Item, const TSharedRef<STableViewBase>& OwnerTable);

	EColumnSortMode::Type GetColumnSortMode(FName ColumnId) const;
	void OnColumnSortModeChanged(EColumnSortPriority::Type Priority, const FName& ColumnId, EColumnSortMode::Type NewMode);
	void SortItems();

	FName SortColumn = "Total";
	EColumnSortMode::Type SortMode = EColumnSortMode::Descending;

	FAssetAuditor Auditor;

	//Rows shown in the list view
	TArray<TSharedPtr<FAssetAuditRow>> Items;

	TSharedPtr<SEditableTextBox> PathBox;
	TSharedPtr<STextBlock> StatusText;
	TSharedPtr<SListView<TSharedPtr<FAssetAuditRow>>> ListView;

	bool bHardOnly = false;
	int64 OversizeThresholdBytes = 50ll * 1024 * 1024; // 50 MB
};
