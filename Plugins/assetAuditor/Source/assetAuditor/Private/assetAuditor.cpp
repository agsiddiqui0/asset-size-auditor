// Copyright Epic Games, Inc. All Rights Reserved.

#include "assetAuditor.h"
#include "assetAuditorStyle.h"
#include "assetAuditorCommands.h"
#include "LevelEditor.h"
#include "SAssetAuditPanel.h"
#include "Widgets/Docking/SDockTab.h"
#include "ToolMenus.h"
#include "ContentBrowserMenuContexts.h"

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
		.SetDisplayName(LOCTEXT("FassetAuditorTabTitle", "Asset Auditor"))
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
	//Save panel when the tab opens
	TSharedRef<SAssetAuditPanel> Panel = SNew(SAssetAuditPanel);
	AuditPanel = Panel;

	return SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		[
			Panel
		];
}

void FassetAuditorModule::PluginButtonClicked()
{
	FGlobalTabmanager::Get()->TryInvokeTab(assetAuditorTabName);
}

void FassetAuditorModule::AuditFolder(FString Path)
{
	//Opens the tab or brings it to the front if it's already open
	FGlobalTabmanager::Get()->TryInvokeTab(assetAuditorTabName);
	if (TSharedPtr<SAssetAuditPanel> Panel = AuditPanel.Pin())
	{
		Panel->AuditPath(Path);
	}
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

	//Folder right-click menu in the Content Browser
	{
		UToolMenu* FolderMenu = UToolMenus::Get()->ExtendMenu("ContentBrowser.FolderContextMenu");
		FToolMenuSection& Section = FolderMenu->FindOrAddSection("PathContextBulkOperations");
		Section.AddDynamicEntry("AssetAuditorFolder", FNewToolMenuSectionDelegate::CreateLambda([this](FToolMenuSection& InSection)
			{
				//Only show it when exactly one content folder is selected
				const UContentBrowserFolderContext* Context = InSection.FindContext<UContentBrowserFolderContext>();
				if (Context && Context->NumAssetPaths == 1 && Context->SelectedPackagePaths.Num() == 1)
				{
					InSection.AddMenuEntry(
						"AuditThisFolder",
						LOCTEXT("AuditFolder", "Audit folder"),
						LOCTEXT("AuditFolderTooltip", "Scan this folder in the Asset Auditor"),
						FSlateIcon(),
						FUIAction(FExecuteAction::CreateRaw(this, &FassetAuditorModule::AuditFolder, Context->SelectedPackagePaths[0])));
				}
			}));
	}
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FassetAuditorModule, assetAuditor)