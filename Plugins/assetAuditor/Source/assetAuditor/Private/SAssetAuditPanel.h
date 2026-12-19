// The Asset Auditor tab: a path box, a Scan button, and a table of results

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"
#include "AssetAuditCore.h"

class SEditableTextBox;
class STextBlock;

class SAssetAuditPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SAssetAuditPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	FReply OnScanClicked();
	bool IsScanEnabled() const;
	TSharedRef<ITableRow> OnGenerateRow(TSharedPtr<FAssetAuditRow> Item, const TSharedRef<STableViewBase>& OwnerTable);

	FAssetAuditor Auditor;

	//Rows shown in the list view
	TArray<TSharedPtr<FAssetAuditRow>> Items;

	TSharedPtr<SEditableTextBox> PathBox;
	TSharedPtr<STextBlock> StatusText;
	TSharedPtr<SListView<TSharedPtr<FAssetAuditRow>>> ListView;

	int64 OversizeThresholdBytes = 50ll * 1024 * 1024; // 50 MB
};
