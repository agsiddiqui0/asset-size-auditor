// Copyright Epic Games, Inc. All Rights Reserved.

#include "assetAuditor.h"
#include "assetAuditorStyle.h"
#include "assetAuditorCommands.h"
#include "LevelEditor.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"
#include "ToolMenus.h"

static const FName assetAuditorTabName("assetAuditor");

#define LOCTEXT_NAMESPACE "FassetAuditorModule"

void FassetAuditorModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
	
	FassetAuditorStyle::Initialize();
	FassetAuditorStyle::ReloadTextures();

	FassetAuditorCommands::Register();
	
	PluginCommands = MakeShareable(new FUICommandList);

	PluginCommands->MapAction(
		FassetAuditorCommands::Get().OpenPluginWindow,
		FExecuteAction::CreateRaw(this, &FassetAuditorModule::PluginButtonClicked),
		FCanExecuteAction());

	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FassetAuditorModule::RegisterMenus));
	
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(assetAuditorTabName, FOnSpawnTab::CreateRaw(this, &FassetAuditorModule::OnSpawnPluginTab))
		.SetDisplayName(LOCTEXT("FassetAuditorTabTitle", "assetAuditor"))
		.SetMenuType(ETabSpawnerMenuType::Hidden);
}

void FassetAuditorModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.

	UToolMenus::UnRegisterStartupCallback(this);

	UToolMenus::UnregisterOwner(this);

	FassetAuditorStyle::Shutdown();

	FassetAuditorCommands::Unregister();

	FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(assetAuditorTabName);
}

TSharedRef<SDockTab> FassetAuditorModule::OnSpawnPluginTab(const FSpawnTabArgs& SpawnTabArgs)
{
	FText WidgetText = FText::Format(
		LOCTEXT("WindowWidgetText", "Add code to {0} in {1} to override this window's contents"),
		FText::FromString(TEXT("FassetAuditorModule::OnSpawnPluginTab")),
		FText::FromString(TEXT("assetAuditor.cpp"))
		);

	return SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		[
			// Put your tab content here!
			SNew(SBox)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(WidgetText)
			]
		];
}

void FassetAuditorModule::PluginButtonClicked()
{
	FGlobalTabmanager::Get()->TryInvokeTab(assetAuditorTabName);
}

void FassetAuditorModule::RegisterMenus()
{
	// Owner will be used for cleanup in call to UToolMenus::UnregisterOwner
	FToolMenuOwnerScoped OwnerScoped(this);

	{
		UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Window");
		{
			FToolMenuSection& Section = Menu->FindOrAddSection("WindowLayout");
			Section.AddMenuEntryWithCommandList(FassetAuditorCommands::Get().OpenPluginWindow, PluginCommands);
		}
	}

	{
		UToolMenu* ToolbarMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.LevelEditorToolBar.PlayToolBar");
		{
			FToolMenuSection& Section = ToolbarMenu->FindOrAddSection("PluginTools");
			{
				FToolMenuEntry& Entry = Section.AddEntry(FToolMenuEntry::InitToolBarButton(FassetAuditorCommands::Get().OpenPluginWindow));
				Entry.SetCommandList(PluginCommands);
			}
		}
	}
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FassetAuditorModule, assetAuditor)