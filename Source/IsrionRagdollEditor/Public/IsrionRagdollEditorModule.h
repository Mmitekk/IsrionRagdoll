// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class SIsrionRagdollPanel;
class USkeletalMesh;
class UPhysicsAsset;
class USkeletalMeshComponent;
class SDockTab;
class FSpawnTabArgs;

class FIsrionRagdollEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	static const FName RagdollTabName;

	void OpenRagdollPanelForContext(USkeletalMesh* InSKM, UPhysicsAsset* InPA, USkeletalMeshComponent* InPreviewComp);

private:
	TSharedRef<SDockTab> SpawnRagdollTab(const FSpawnTabArgs& SpawnTabArgs);
	void RegisterToolbarExtensions();
	void UnregisterToolbarExtensions();
	void RegisterContentBrowserExtensions();
	void ExtendPhysicsAssetEditorToolbar();

	TWeakPtr<SIsrionRagdollPanel> ActivePanel;
	FDelegateHandle SkelMeshToolbarExtenderHandle;
	FDelegateHandle ToolMenusCallbackHandle;
	FDelegateHandle ContentBrowserExtenderHandle;
};
