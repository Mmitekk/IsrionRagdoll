// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "IsrionRagdollDataTypes.h"

class USkeletalMesh;
class UPhysicsAsset;
class USkeletalMeshComponent;

/**
 * Окно настройки, диагностики и живого тестирования рэгдолла (IsrionRagdoll).
 */
class SIsrionRagdollPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIsrionRagdollPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Привязывает панель к открытому SkeletalMesh / PhysicsAsset и (опционально) превью-компоненту редактора. */
	void SetTargetContext(USkeletalMesh* InSKM, UPhysicsAsset* InPA, USkeletalMeshComponent* InPreviewComp);

private:
	FReply OnBuildOrUpgradeClicked();
	FReply OnCreateProfileClicked();
	FReply OnRunDiagnosticsClicked();
	FReply OnDropTestClicked();
	FReply OnHitTestClicked();
	FReply OnResetPreviewClicked();

	void RefreshDiagnostics();
	FString GetSelectedPresetLabel() const;

	TWeakObjectPtr<USkeletalMesh> TargetSKM;
	TWeakObjectPtr<UPhysicsAsset> TargetPA;
	TWeakObjectPtr<USkeletalMeshComponent> PreviewSkelComp;

	FIsrionRagdollPhysicsBuildSettings BuildSettings;
	FIsrionRagdollDiagnosticReport LastReport;
	FString StatusMessage;

	// Live Viewport Hit Test parameters
	float TestImpulseStrength = 18000.0f;
	int32 SelectedHitBoneIdx = 1; // spine_05
	TArray<TSharedPtr<FString>> PresetOptions;
	TArray<TSharedPtr<FString>> HitBoneOptions;
	TSharedPtr<STextBlock> StatusTextBlock;
	TSharedPtr<STextBlock> DiagnosticTextBlock;
};
