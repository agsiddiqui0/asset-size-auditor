// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Framework/Commands/Commands.h"
#include "assetAuditorStyle.h"

class FassetAuditorCommands : public TCommands<FassetAuditorCommands>
{
public:

	FassetAuditorCommands()
		: TCommands<FassetAuditorCommands>(TEXT("assetAuditor"), NSLOCTEXT("Contexts", "assetAuditor", "assetAuditor Plugin"), NAME_None, FassetAuditorStyle::GetStyleSetName())
	{
	}

	// TCommands<> interface
	virtual void RegisterCommands() override;

public:
	TSharedPtr< FUICommandInfo > OpenPluginWindow;
};