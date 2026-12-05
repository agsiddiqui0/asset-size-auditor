#include "AssetAuditCore.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Modules/ModuleManager.h"

TArray<FAssetAuditRow> FAssetAuditor::Scan(const FName& ContentPath, int64 OversizeThresholdBytes)
{
	TArray<FAssetAuditRow> Rows;

	// Find all assets under ContentPath, recursively.
	IAssetRegistry& AR = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();

	TArray<FAssetData> Assets;
	AR.GetAssetsByPath(ContentPath, Assets, /*bRecursive*/ true);

	Rows.Reserve(Assets.Num());
	for (const FAssetData& Asset : Assets)
	{
		FAssetAuditRow& Row = Rows.AddDefaulted_GetRef();
		Row.PackageName = Asset.PackageName;
		Row.AssetName   = Asset.AssetName.ToString();
		Row.ClassName   = Asset.AssetClassPath.GetAssetName().ToString();

		Row.DiskSizeBytes  = GetDiskSize(Asset.PackageName);
		Row.TotalSizeBytes = Row.DiskSizeBytes;
	}

	return Rows;
}

int64 FAssetAuditor::GetDiskSize(const FName& PackageName) const
{
	IAssetRegistry& AR = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();

	// Unset if the package has no data (e.g. never saved).
	TOptional<FAssetPackageData> PackageData = AR.GetAssetPackageDataCopy(PackageName);
	return PackageData.IsSet() ? PackageData->DiskSize : 0;
}
