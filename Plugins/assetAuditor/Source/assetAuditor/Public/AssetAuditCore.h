// Audit logic (no UI code, so it can be tested on its own)

#pragma once

#include "CoreMinimal.h"

struct FAssetAuditRow
{
	FName   PackageName;
	FString AssetName;
	FString ClassName;
	int64   DiskSizeBytes = 0;     //this package only
	int32   DependencyCount = 0;   //direct and indirect
	int64   TotalSizeBytes = 0;    //this + all its dependencies
	bool    bPossiblyUnused = false;
	bool    bOversized = false;
	TArray<int32> ChunkIds; //empty = no rule, so chunk 0

	FString GetChunkText() const;
	int32 GetFirstChunk() const { return ChunkIds.IsEmpty() ? 0 : ChunkIds[0]; }
};

class FAssetAuditor
{
public:
	TArray<FAssetAuditRow> Scan(const FName& ContentPath, int64 OversizeThresholdBytes, bool bHardOnly);

private:
	int64 GetDiskSize(const FName& PackageName) const;
	void  CollectDependencies(const FName& Root, TSet<FName>& OutVisited, bool bHardOnly) const; // breadth-first search

	// Saved package sizes (so each one is only looked up once)
	mutable TMap<FName, int64> SizeCache;
};
