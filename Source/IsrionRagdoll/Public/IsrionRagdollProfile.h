// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "IsrionRagdollDataTypes.h"
#include "IsrionRagdollProfile.generated.h"

class UAnimMontage;

/**
 * Профиль настроек поведения рэгдолла в рантайме (Active Collapse, инерция, удары, подъём, автозасыпание).
 */
UCLASS(BlueprintType)
class ISRIONRAGDOLL_API UIsrionRagdollProfile : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skeleton", meta = (DisplayName = "Кость таза (Pelvis)", ToolTip = "Корневая кость симуляции рэгдолла. Симуляция включается СТРОГО ниже этой кости, чтобы root оставался кинематическим."))
	FName PelvisBoneName = TEXT("pelvis");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skeleton", meta = (DisplayName = "Корневая кость (Root)", ToolTip = "Главная кость скелета, которая никогда не должна симулироваться."))
	FName RootBoneName = TEXT("root");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skeleton", meta = (DisplayName = "Кость головы (Head)", ToolTip = "Имя кости головы для отслеживания успокоения и точечных импульсов."))
	FName HeadBoneName = TEXT("head");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skeleton", meta = (DisplayName = "Передняя ось таза в мировом тесте", ToolTip = "Локальная ось таза, смотрящая вперёд персонажа (для определения лежит ли на спине или на животе при подъёме)."))
	TEnumAsByte<EAxis::Type> PelvisForwardLocalAxis = EAxis::Y;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skeleton", meta = (DisplayName = "Инвертировать ось таза", ToolTip = "Отметьте, если у вашего скелета локальная ось вперёд направлена в противоположную сторону."))
	bool bInvertPelvisForwardAxis = false;

	// --- Blend & Active Collapse ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collapse", meta = (DisplayName = "Пресет", ToolTip = "Базовый профиль для быстрой настройки."))
	EIsrionRagdollPreset Preset = EIsrionRagdollPreset::LightFemale_55kg;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collapse", meta = (DisplayName = "Время входа в рэгдолл (сек)", ToolTip = "Длительность плавного нарастания физического веса (0..1) при переходе из анимации.", ClampMin = "0.0", ClampMax = "1.0"))
	float BlendInDuration = 0.14f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collapse", meta = (DisplayName = "Наследовать скорость анимации", ToolTip = "Передаёт телу реальную скорость бега/шага/падения при входе в рэгдолл.", ClampMin = "0.0"))
	bool bInheritAnimationVelocity = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collapse", meta = (DisplayName = "Множитель наследования скорости", ToolTip = "Коэффициент передачи скорости анимации в физику.", ClampMin = "0.0", ClampMax = "2.0"))
	float VelocityInheritanceScale = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collapse", meta = (DisplayName = "Макс. унаследованная скорость (см/с)", ToolTip = "Верхний предел скорости при старте рэгдолла, чтобы персонаж не улетал при резких анимациях.", ClampMin = "50.0", ClampMax = "3000.0"))
	float MaxInheritedSpeedCmPerSec = 900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collapse", meta = (DisplayName = "Использовать Active Collapse", ToolTip = "Включает кратковременный мышечный тонус через Physical Animation, который плавно угасает — падение выглядит естественно, а не как мешок."))
	bool bUseActiveCollapse = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collapse", meta = (DisplayName = "Длительность Active Collapse (сек)", ToolTip = "Время затухания остаточного мышечного тонуса после падения.", ClampMin = "0.05", ClampMax = "2.0"))
	float ActiveCollapseDuration = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collapse", meta = (DisplayName = "Жёсткость тонуса (Orientation)", ToolTip = "Сила удержания углов суставов во время Active Collapse.", ClampMin = "0.0", ClampMax = "3000.0"))
	float ActiveOrientationStrength = 320.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collapse", meta = (DisplayName = "Демпфер тонуса (AngularVel)", ToolTip = "Демпфирование угловой скорости во время Active Collapse.", ClampMin = "0.0", ClampMax = "500.0"))
	float ActiveAngularVelocityStrength = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collapse", meta = (DisplayName = "Макс. крутящий момент тонуса", ToolTip = "Ограничение силы мотора при Active Collapse.", ClampMin = "0.0", ClampMax = "5000.0"))
	float ActiveMaxAngularForce = 800.0f;

	// --- Impulses & Collision ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impulses", meta = (DisplayName = "Профиль коллизии рэгдолла", ToolTip = "Collision Profile для SkeletalMesh в состоянии рэгдолла (обычно 'Ragdoll')."))
	FName RagdollCollisionProfileName = TEXT("Ragdoll");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impulses", meta = (DisplayName = "Макс. скорость от импульса (см/с)", ToolTip = "Защита от улёта персонажа в космос при слишком сильных ударах.", ClampMin = "50.0", ClampMax = "3000.0"))
	float MaxImpulseVelocityCmPerSec = 650.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impulses", meta = (DisplayName = "Радиус распределения удара (см)", ToolTip = "Радиус радиального затухания импульса по соседним костям.", ClampMin = "5.0", ClampMax = "200.0"))
	float HitFalloffRadiusCm = 45.0f;

	// --- Hit Reaction ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Reaction", meta = (DisplayName = "Вес физики при реакции на удар", ToolTip = "Доля физического смешивания (0..1) при вздрагивании от удара без перехода в смерть.", ClampMin = "0.05", ClampMax = "0.95"))
	float HitReactionBlendWeight = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Reaction", meta = (DisplayName = "Удержание удара (сек)", ToolTip = "Сколько длится пик физического отклонения перед возвратом в анимацию.", ClampMin = "0.02", ClampMax = "1.0"))
	float HitReactionHoldDuration = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Reaction", meta = (DisplayName = "Восстановление после удара (сек)", ToolTip = "Время плавного возврата к обычной анимации.", ClampMin = "0.05", ClampMax = "2.0"))
	float HitReactionRecoveryDuration = 0.38f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Reaction", meta = (DisplayName = "Тонус при ударе (Orientation)", ToolTip = "Жёсткость возврата позы во время Hit Reaction.", ClampMin = "50.0", ClampMax = "5000.0"))
	float HitReactionOrientationStrength = 850.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Reaction", meta = (DisplayName = "Демпфер при ударе (AngularVel)", ToolTip = "Демпфирование во время Hit Reaction.", ClampMin = "10.0", ClampMax = "500.0"))
	float HitReactionAngularVelocityStrength = 90.0f;

	// --- RBAN & Chaos Cloth & Hair Coordination ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RBAN & Cloth", meta = (DisplayName = "Синхронизировать отдельные меши волос", ToolTip = "Автоматически держит дочерние SkeletalMesh волос (HairCards) привязанными к голове/телу без рассинхрона."))
	bool bSyncAttachedHairMeshes = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RBAN & Cloth", meta = (DisplayName = "Стабилизировать Chaos Cloth при ударе", ToolTip = "Кратковременно снижает ClothMaxDistanceScale в момент резкого падения, чтобы подол юбки не взрывался."))
	bool bStabilizeChaosClothOnImpact = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RBAN & Cloth", meta = (DisplayName = "Масштаб ткани в момент падения", ToolTip = "Множитель ClothMaxDistanceScale на время падения рэгдолла.", ClampMin = "0.2", ClampMax = "1.2"))
	float RagdollClothMaxDistanceScale = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RBAN & Cloth", meta = (DisplayName = "Сохранять RBAN-цепочки активными", ToolTip = "Не отключает симуляцию сумок, ремешков и прядей волос (RBAN), позволяя им продолжать ложиться по физике."))
	bool bKeepRBANPropsSimulated = true;

	// --- Get-Up Recovery ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Get Up", meta = (DisplayName = "Имя Pose Snapshot", ToolTip = "Имя снимка позы (SavePoseSnapshot), используемого в AnimBP для плавного подъёма с земли."))
	FName GetUpPoseSnapshotName = TEXT("IsrionRagdollSnapshot");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Get Up", meta = (DisplayName = "Время бленда при подъёме (сек)", ToolTip = "Длительность плавного уменьшения PhysicsBlendWeight от 1 к 0 при вставании.", ClampMin = "0.05", ClampMax = "1.5"))
	float GetUpBlendOutDuration = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Get Up", meta = (DisplayName = "Монтаж подъёма со спины", ToolTip = "AnimMontage вставания, когда персонаж лежит на спине (Face Up)."))
	TObjectPtr<UAnimMontage> GetUpFromBackMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Get Up", meta = (DisplayName = "Монтаж подъёма с живота", ToolTip = "AnimMontage вставания, когда персонаж лежит на животе (Face Down)."))
	TObjectPtr<UAnimMontage> GetUpFromFrontMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Get Up", meta = (DisplayName = "Дистанция трассировки пола (см)", ToolTip = "Дальность проверки земли под тазом при выравнивании капсулы персонажа.", ClampMin = "30.0", ClampMax = "500.0"))
	float GroundTraceDistanceCm = 150.0f;

	// --- Auto-Sleep & Optimization ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Optimization", meta = (DisplayName = "Включить автозасыпание (Auto-Sleep)", ToolTip = "Автоматически переводит остановившиеся тела в физический сон для экономии FPS при 10–15+ NPC."))
	bool bEnableAutoSleep = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Optimization", meta = (DisplayName = "Порог линейной скорости сна (см/с)", ToolTip = "Максимальная скорость ключевых костей, при которой тело считается неподвижным.", ClampMin = "0.5", ClampMax = "50.0"))
	float SleepLinearThresholdCmPerSec = 4.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Optimization", meta = (DisplayName = "Порог угловой скорости сна (°/с)", ToolTip = "Максимальное вращение (град/сек) для перехода в сон.", ClampMin = "1.0", ClampMax = "90.0"))
	float SleepAngularThresholdDegPerSec = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Optimization", meta = (DisplayName = "Задержка подтверждения сна (сек)", ToolTip = "Сколько секунд тело должно оставаться неподвижным перед засыпанием.", ClampMin = "0.2", ClampMax = "5.0"))
	float SleepConfirmDuration = 1.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Optimization", meta = (DisplayName = "Замораживать позу после сна", ToolTip = "После засыпания отключает симуляцию и тик скелетного меша (только для финальных трупов без последующего подъёма)."))
	bool bFreezePoseOnSleep = false;

	/** Заполняет рекомендованные значения под выбранный пресет. */
	UFUNCTION(BlueprintCallable, Category = "Isrion Ragdoll", meta = (DisplayName = "Применить настройки пресета"))
	void ApplyPreset(EIsrionRagdollPreset InPreset);
};
