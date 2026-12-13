// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#include "IsrionRagdollEditorModule.h"
#include "SIsrionRagdollPanel.h"
#include "IsrionRagdollModule.h"
#include "ContentBrowserModule.h"
#include "ContentBrowserDelegates.h"
#include "Editor.h"
#include "ISkeletalMeshEditorModule.h"
#include "ISkeletalMeshEditor.h"
#include "IPhysicsAssetEditor.h"
#include "IPersonaToolkit.h"
#include "Animation/DebugSkelMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "Framework/Docking/TabManager.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "ToolMenus.h"
#include "Toolkits/AssetEditorToolkit.h"
#include "Toolkits/AssetEditorToolkitMenuContext.h"
#include "Widgets/Docking/SDockTab.h"
#include "WorkspaceMenuStructure.h"
#include "WorkspaceMenuStructureModule.h"
#include "Styling/AppStyle.h"

#define LOCTEXT_NAMESPACE "FIsrionRagdollEditorModule"

DEFINE_LOG_CATEGORY_STATIC(LogIsrionRagdollEditor, Log, All);

const FName FIsrionRagdollEditorModule::RagdollTabName(TEXT("IsrionRagdollTab"));

void FIsrionRagdollEditorModule::StartupModule()
{
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(
		RagdollTabName,
		FOnSpawnTab::CreateRaw(this, &FIsrionRagdollEditorModule::SpawnRagdollTab))
		.SetDisplayName(LOCTEXT("RagdollTabTitle", "Isrion Ragdoll"))
		.SetTooltipText(LOCTEXT("RagdollTabTip", "Настройка анатомического рэгдолла, профилей и диагностики PhysicsAsset"))
		.SetGroup(WorkspaceMenu::GetMenuStructure().GetToolsCategory())
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "ClassIcon.PhysicsAsset"));

	RegisterToolbarExtensions();
	RegisterContentBrowserExtensions();
	UE_LOG(LogIsrionRagdollEditor, Log, TEXT("[IsrionRagdollEditor] Editor Module Started"));
}

void FIsrionRagdollEditorModule::ShutdownModule()
{
	UnregisterToolbarExtensions();

	if (FModuleManager::Get().IsModuleLoaded("ContentBrowser"))
	{
		FContentBrowserModule& ContentBrowserModule = FModuleManager::GetModuleChecked<FContentBrowserModule>("ContentBrowser");
		ContentBrowserModule.GetAllAssetViewContextMenuExtenders().RemoveAll([this](const FContentBrowserMenuExtender_SelectedAssets& Delegate)
		{
			return Delegate.GetHandle() == ContentBrowserExtenderHandle;
		});
	}

	if (FSlateApplication::IsInitialized())
	{
		FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(RagdollTabName);
	}
}

TSharedRef<SDockTab> FIsrionRagdollEditorModule::SpawnRagdollTab(const FSpawnTabArgs& SpawnTabArgs)
{
	TSharedRef<SIsrionRagdollPanel> Panel = SNew(SIsrionRagdollPanel);
	ActivePanel = Panel;
	return SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		[
			Panel
		];
}

void FIsrionRagdollEditorModule::OpenRagdollPanelForContext(USkeletalMesh* InSKM, UPhysicsAsset* InPA, USkeletalMeshComponent* InPreviewComp)
{
	FGlobalTabmanager::Get()->TryInvokeTab(RagdollTabName);
	if (TSharedPtr<SIsrionRagdollPanel> Panel = ActivePanel.Pin())
	{
		Panel->SetTargetContext(InSKM, InPA, InPreviewComp);
	}
}

void FIsrionRagdollEditorModule::RegisterToolbarExtensions()
{
	if (FModuleManager::Get().IsModuleLoaded("SkeletalMeshEditor") || FModuleManager::Get().LoadModule("SkeletalMeshEditor"))
	{
		ISkeletalMeshEditorModule& SkelEditorMod = FModuleManager::GetModuleChecked<ISkeletalMeshEditorModule>("SkeletalMeshEditor");
		ISkeletalMeshEditorModule::FSkeletalMeshEditorToolbarExtender ExtenderDelegate =
			ISkeletalMeshEditorModule::FSkeletalMeshEditorToolbarExtender::CreateLambda(
				[this](const TSharedRef<FUICommandList> CommandList, TSharedRef<ISkeletalMeshEditor> SkelEditor)
				{
					TSharedRef<FExtender> Extender = MakeShared<FExtender>();
					Extender->AddToolBarExtension(
						"Asset",
						EExtensionHook::After,
						CommandList,
						FToolBarExtensionDelegate::CreateLambda([this, WeakEditor = TWeakPtr<ISkeletalMeshEditor>(SkelEditor)](FToolBarBuilder& ToolbarBuilder)
						{
							ToolbarBuilder.AddToolBarButton(
								FUIAction(FExecuteAction::CreateLambda([this, WeakEditor]()
								{
									TSharedPtr<ISkeletalMeshEditor> Ed = WeakEditor.Pin();
									if (!Ed.IsValid()) { return; }
									TSharedRef<IPersonaToolkit> PT = Ed->GetPersonaToolkit();
									USkeletalMesh* SKM = PT->GetMesh();
									UDebugSkelMeshComponent* PreviewComp = PT->GetPreviewMeshComponent();
									OpenRagdollPanelForContext(SKM, SKM ? SKM->GetPhysicsAsset() : nullptr, PreviewComp);
								})),
								NAME_None,
								LOCTEXT("SkelRagdollBtn", "Isrion Ragdoll"),
								LOCTEXT("SkelRagdollTip", "Открыть панель Isrion Ragdoll для создания/обновления анатомического PhysicsAsset с сохранением RBAN"),
								FSlateIcon(FAppStyle::GetAppStyleSetName(), "ClassIcon.PhysicsAsset")
							);
						})
					);
					return Extender;
				}
			);
		SkelMeshToolbarExtenderHandle = ExtenderDelegate.GetHandle();
		SkelEditorMod.GetAllSkeletalMeshEditorToolbarExtenders().Add(ExtenderDelegate);
	}

	ToolMenusCallbackHandle = UToolMenus::RegisterStartupCallback(
		FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FIsrionRagdollEditorModule::ExtendPhysicsAssetEditorToolbar)
	);
	if (UToolMenus::Get()->IsMenuRegistered("AssetEditor.PhysicsAssetEditor.ToolBar"))
	{
		ExtendPhysicsAssetEditorToolbar();
	}
}

void FIsrionRagdollEditorModule::ExtendPhysicsAssetEditorToolbar()
{
	UToolMenu* ToolBar = UToolMenus::Get()->ExtendMenu("AssetEditor.PhysicsAssetEditor.ToolBar");
	if (!ToolBar)
	{
		return;
	}

	FToolMenuSection& Section = ToolBar->FindOrAddSection("IsrionRagdollSection", LOCTEXT("IsrionRagdollSection", "Isrion Ragdoll"));
	FToolUIAction Action;
	Action.ExecuteAction = FToolMenuExecuteAction::CreateLambda([this](const FToolMenuContext& Context)
	{
		UPhysicsAsset* PA = nullptr;
		USkeletalMesh* SKM = nullptr;
		USkeletalMeshComponent* PreviewComp = nullptr;

		if (const UAssetEditorToolkitMenuContext* MenuContext = Context.FindContext<UAssetEditorToolkitMenuContext>())
		{
			for (UObject* Obj : MenuContext->GetEditingObjects())
			{
				if (UPhysicsAsset* FoundPA = Cast<UPhysicsAsset>(Obj))
				{
					PA = FoundPA;
					SKM = FoundPA->GetPreviewMesh();
					break;
				}
			}
			if (TSharedPtr<FAssetEditorToolkit> Toolkit = MenuContext->Toolkit.Pin())
			{
				if (IPhysicsAssetEditor* PAEd = static_cast<IPhysicsAssetEditor*>(Toolkit.Get()))
				{
					TSharedRef<IPersonaToolkit> PT = PAEd->GetPersonaToolkit();
					if (!SKM) { SKM = PT->GetMesh(); }
					PreviewComp = PT->GetPreviewMeshComponent();
				}
			}
		}
		OpenRagdollPanelForContext(SKM, PA, PreviewComp);
	});

	Section.AddEntry(FToolMenuEntry::InitToolBarButton(
		"IsrionRagdollOpenPanel",
		FToolUIActionChoice(Action),
		LOCTEXT("PARagdollBtn", "Isrion Ragdoll"),
		LOCTEXT("PARagdollTip", "Открыть панель Isrion Ragdoll для калибровки рэгдолла и сохранения RBAN"),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "ClassIcon.PhysicsAsset")
	));
}

void FIsrionRagdollEditorModule::UnregisterToolbarExtensions()
{
	if (ToolMenusCallbackHandle.IsValid())
	{
		UToolMenus::UnRegisterStartupCallback(ToolMenusCallbackHandle);
		ToolMenusCallbackHandle.Reset();
	}
	if (FModuleManager::Get().IsModuleLoaded("SkeletalMeshEditor") && SkelMeshToolbarExtenderHandle.IsValid())
	{
		ISkeletalMeshEditorModule& SkelEditorMod = FModuleManager::GetModuleChecked<ISkeletalMeshEditorModule>("SkeletalMeshEditor");
		SkelEditorMod.GetAllSkeletalMeshEditorToolbarExtenders().RemoveAll([this](const ISkeletalMeshEditorModule::FSkeletalMeshEditorToolbarExtender& D)
		{
			return D.GetHandle() == SkelMeshToolbarExtenderHandle;
		});
		SkelMeshToolbarExtenderHandle.Reset();
	}
}

void FIsrionRagdollEditorModule::RegisterContentBrowserExtensions()
{
	if (!FModuleManager::Get().IsModuleLoaded("ContentBrowser"))
	{
		return;
	}
	FContentBrowserModule& ContentBrowserModule = FModuleManager::LoadModuleChecked<FContentBrowserModule>("ContentBrowser");
	TArray<FContentBrowserMenuExtender_SelectedAssets>& CBMenuExtenders = ContentBrowserModule.GetAllAssetViewContextMenuExtenders();

	FContentBrowserMenuExtender_SelectedAssets Delegate = FContentBrowserMenuExtender_SelectedAssets::CreateLambda(
		[this](const TArray<FAssetData>& SelectedAssets)
		{
			TSharedRef<FExtender> Extender = MakeShared<FExtender>();
			USkeletalMesh* FoundSKM = nullptr;
			UPhysicsAsset* FoundPA = nullptr;
			for (const FAssetData& AssetData : SelectedAssets)
			{
				if (AssetData.AssetClassPath == USkeletalMesh::StaticClass()->GetClassPathName() && !FoundSKM)
				{
					FoundSKM = Cast<USkeletalMesh>(AssetData.GetAsset());
				}
				else if (AssetData.AssetClassPath == UPhysicsAsset::StaticClass()->GetClassPathName() && !FoundPA)
				{
					FoundPA = Cast<UPhysicsAsset>(AssetData.GetAsset());
				}
			}

			if (FoundSKM || FoundPA)
			{
				Extender->AddMenuExtension(
					"CommonAssetActions",
					EExtensionHook::After,
					nullptr,
					FMenuExtensionDelegate::CreateLambda([this, FoundSKM, FoundPA](FMenuBuilder& MenuBuilder)
					{
						MenuBuilder.BeginSection("IsrionRagdoll", LOCTEXT("CBRagdollSection", "Isrion Ragdoll"));
						MenuBuilder.AddMenuEntry(
							LOCTEXT("CBRagdollOpenLabel", "Isrion Ragdoll — Настроить рэгдолл"),
							LOCTEXT("CBRagdollOpenTip", "Открыть панель Isrion Ragdoll с выбранным SkeletalMesh / PhysicsAsset"),
							FSlateIcon(FAppStyle::GetAppStyleSetName(), "ClassIcon.PhysicsAsset"),
							FUIAction(FExecuteAction::CreateLambda([this, FoundSKM, FoundPA]()
							{
								USkeletalMesh* SKM = FoundSKM ? FoundSKM : (FoundPA ? FoundPA->GetPreviewMesh() : nullptr);
								UPhysicsAsset* PA = FoundPA ? FoundPA : (FoundSKM ? FoundSKM->GetPhysicsAsset() : nullptr);
								OpenRagdollPanelForContext(SKM, PA, nullptr);
							}))
						);
						MenuBuilder.EndSection();
					})
				);
			}
			return Extender;
		}
	);
	ContentBrowserExtenderHandle = Delegate.GetHandle();
	CBMenuExtenders.Add(Delegate);
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FIsrionRagdollEditorModule, IsrionRagdollEditor)
