// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "IsrionRagdollDataTypes.h"
#include "IsrionRagdollAssetFactory.generated.h"

class USkeletalMesh;
class UPhysicsAsset;
class UIsrionRagdollProfile;

/**
 * Фабрика создания, обновления и диагностики анатомических PhysicsAsset (с сохранением RBAN-костей) и профилей рэгдолла.
 */
UCLASS()
class ISRIONRAGDOLLEDITOR_API UIsrionRagdollAssetFactory : public UObject
{
	GENERATED_BODY()

public:
	/**
	 * Строит или обновляет анатомический PhysicsAsset для SkeletalMesh:
	 * - 17 калиброванных по росту и весу тел (с сохранением PhysicsType = Default для совместимости RBAN + Ragdoll)
	 * - 16 асимметричных анатомических суставов (колени гнутся строго назад, локти — вперёд, без выворотов)
	 * - Массы по сегментам тела, демпфирование, Projection и MaxDepenetrationVelocity
	 * - При bPreserveRBANBodies = true бережно переносит все существующие RBAN-цепочки (hair_*, prop_*, skirt_*, cloth_*)
	 */
	static UPhysicsAsset* BuildOrUpgradeRagdollPhysicsAsset(
		USkeletalMesh* TargetSKM,
		UPhysicsAsset* ExistingPA,
		const FIsrionRagdollPhysicsBuildSettings& Settings,
		const FString& TargetPackagePath,
		const FString& TargetAssetName,
		bool bSaveToDisk,
		bool bAssignToSkeletalMesh,
		FString& OutMessage
	);

	/** Создаёт и сохраняет DataAsset профиля рэгдолла (DA_*_RagdollProfile). */
	static UIsrionRagdollProfile* CreateRagdollProfileAsset(
		const FString& PackagePath,
		const FString& AssetName,
		EIsrionRagdollPreset Preset,
		FString& OutMessage
	);

	/** Проводит полную диагностику PhysicsAsset для рэгдолла и RBAN. */
	static FIsrionRagdollDiagnosticReport DiagnosePhysicsAsset(
		USkeletalMesh* TargetSKM,
		UPhysicsAsset* PhysicsAsset
	);

	/** Проверяет, является ли кость RBAN-цепочкой (волосы, пропы, ленты, юбка). */
	static bool IsRBANChainBoneName(FName BoneName);
};
