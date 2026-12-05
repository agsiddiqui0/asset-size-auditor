// Copyright Epic Games, Inc. All Rights Reserved.

#include "assetAuditorCommands.h"

#define LOCTEXT_NAMESPACE "FassetAuditorModule"

void FassetAuditorCommands::RegisterCommands()
{
	UI_COMMAND(OpenPluginWindow, "assetAuditor", "Bring up assetAuditor window", EUserInterfaceActionType::Button, FInputChord());
}

#undef LOCTEXT_NAMESPACE
