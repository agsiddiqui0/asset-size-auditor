// Core audit logic, kept free of Slate so it can be tested alone.

#pragma once

#include "CoreMinimal.h"

struct FAssetAuditRow
{
	FName   PackageName;
	FString AssetName;
	FString ClassName;
	int64   DiskSizeBytes = 0;     // this package only
	int32   DependencyCount = 0;   // transitive
	int64   TotalSizeBytes = 0;    // this + everything it depends on
	bool    bPossiblyUnused = false;
	bool    bOversized = false;
};

class FAssetAuditor
{
public:
	TArray<FAssetAuditRow> Scan(const FName& ContentPath, int64 OversizeThresholdBytes);

private:
	int64 GetDiskSize(const FName& PackageName) const;
};
