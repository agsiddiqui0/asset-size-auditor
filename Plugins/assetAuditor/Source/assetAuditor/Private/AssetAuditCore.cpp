#include "AssetAuditCore.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Modules/ModuleManager.h"
#include "Engine/AssetManager.h"
#include "Engine/PrimaryAssetLabel.h"

FString FAssetAuditRow::GetChunkText() const
{
	return ChunkIds.IsEmpty() ? TEXT("0") : FString::JoinBy(ChunkIds, TEXT("+"), [](int32 Id) { return FString::FromInt(Id); });
}

TArray<FAssetAuditRow> FAssetAuditor::Scan(const FName& ContentPath, int64 OversizeThresholdBytes, bool bHardOnly)
{
	TArray<FAssetAuditRow> Rows;

	//Get every asset in ContentPath (includes subfolders)
	IAssetRegistry& AR = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();

	TArray<FAssetData> Assets;
	AR.GetAssetsByPath(ContentPath, Assets, /*bRecursive*/ true);

	SizeCache.Reset();
	Rows.Reserve(Assets.Num());

	//Refresh chunk rules so new or edited labels are picked up
	UAssetManager& AssetManager = UAssetManager::Get();
	AssetManager.UpdateManagementDatabase(EUpdateManagementDatabaseFlags::ForceRefresh);

	//Find chunk labels since they reference assets w/o using them
	TArray<FAssetData> LabelAssets;
	AR.GetAssetsByClass(UPrimaryAssetLabel::StaticClass()->GetClassPathName(), LabelAssets);

	TSet<FName> LabelPackages;
	for (const FAssetData& Label : LabelAssets)
	{
		LabelPackages.Add(Label.PackageName);
	}

	for (const FAssetData& Asset : Assets)
	{
		FAssetAuditRow& Row = Rows.AddDefaulted_GetRef();
		Row.PackageName = Asset.PackageName;
		Row.AssetName   = Asset.AssetName.ToString();
		Row.ClassName   = Asset.AssetClassPath.GetAssetName().ToString();

		Row.DiskSizeBytes = GetDiskSize(Asset.PackageName);

		//Add up the size of this asset + everything it uses (fresh visited set for each asset)
		TSet<FName> Visited;
		CollectDependencies(Asset.PackageName, Visited, bHardOnly);

		Row.DependencyCount = Visited.Num() - 1; //don't count the asset itself
		for (const FName& Pkg : Visited)
		{
			Row.TotalSizeBytes += GetDiskSize(Pkg);
		}

		//Flag assets bigger than threshold
		Row.bOversized = Row.DiskSizeBytes > OversizeThresholdBytes;

		//If package has no referencers, then it might be unused (can still be loaded by path)
		TArray<FName> Referencers;
		AR.GetReferencers(Asset.PackageName, Referencers);

		//Ignore labels since they don't count as a use and a label isn't unused itself
		Referencers.RemoveAll([&LabelPackages](const FName& Ref) { return LabelPackages.Contains(Ref); });
		Row.bPossiblyUnused = Referencers.IsEmpty() && !LabelPackages.Contains(Asset.PackageName);

		//Get chunk(s) current asset would be packaged in
		AssetManager.GetPackageChunkIds(Asset.PackageName, nullptr, Asset.GetChunkIDs(), Row.ChunkIds);
		Row.ChunkIds.Sort();
	}

	return Rows;
}

int64 FAssetAuditor::GetDiskSize(const FName& PackageName) const
{
	if (const int64* Cached = SizeCache.Find(PackageName))
	{
		return *Cached;
	}

	IAssetRegistry& AR = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();

	//Use 0 if there's no data (i.e., the package was never saved)
	TOptional<FAssetPackageData> PackageData = AR.GetAssetPackageDataCopy(PackageName);
	const int64 Size = PackageData.IsSet() ? PackageData->DiskSize : 0;

	SizeCache.Add(PackageName, Size);
	return Size;
}

void FAssetAuditor::CollectDependencies(const FName& Root, TSet<FName>& OutVisited, bool bHardOnly) const
{
	IAssetRegistry& AR = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();

	//Default: count every reference (including soft and editor-only references)
	//If bHardOnly is True, only count references that are both hard (load with the asset) and used in the game (not editor-only)
	UE::AssetRegistry::FDependencyQuery Query;
	if (bHardOnly)
	{
		Query = UE::AssetRegistry::FDependencyQuery(UE::AssetRegistry::EDependencyQuery::Hard | UE::AssetRegistry::EDependencyQuery::Game);
	}

	TQueue<FName> Queue;
	Queue.Enqueue(Root);
	OutVisited.Add(Root);

	FName Pkg;
	TArray<FName> Deps;
	while (Queue.Dequeue(Pkg))
	{
		Deps.Reset();
		AR.GetDependencies(Pkg, Deps, UE::AssetRegistry::EDependencyCategory::Package, Query);

		for (const FName& Dep : Deps)
		{
			//Skip /Script packages (they have no disk size since they're not asset files)
			if (Dep.ToString().StartsWith(TEXT("/Script/")))
			{
				continue;
			}

			//Only queue new packages (ensures nothing is counted twice)
			bool bAlreadyVisited = false;
			OutVisited.Add(Dep, &bAlreadyVisited);
			if (!bAlreadyVisited)
			{
				Queue.Enqueue(Dep);
			}
		}
	}
}
