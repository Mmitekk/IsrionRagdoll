// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IsrionRagdollDataTypes.h"
#include "IsrionRagdollComponent.generated.h"

class UIsrionRagdollProfile;
class USkeletalMeshComponent;
class UCapsuleComponent;
class UCharacterMovementComponent;
class UPhysicalAnimationComponent;
class UAnimMontage;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnIsrionRagdollStateChanged, EIsrionRagdollState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnIsrionRagdollGetUp, bool, bFaceUp);

/**
 * Runtime-компонент для реалистичного рэгдолла персонажей IsrionAutoRig (с сохранением RBAN-цепочек и Chaos Cloth):
 * - Плавный вход из анимации + наследование скорости
 * - Active Collapse (естественное обмякание с остаточным мышечным тонусом)
 * - Реакция на удары (Hit Reaction) без смерти
 * - Ограниченные импульсы с радиальным затуханием
 * - Автозасыпание (Auto-Sleep) для 10-15+ NPC и подъём (Get-Up) через Pose Snapshot
 */
UCLASS(ClassGroup = (Physics), meta = (BlueprintSpawnableComponent, DisplayName = "Isrion Ragdoll Component"))
class ISRIONRAGDOLL_API UIsrionRagdollComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIsrionRagdollComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// --- Configuration ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Ragdoll", meta = (DisplayName = "Профиль рэгдолла", ToolTip = "DataAsset с параметрами падения, ударов, подъёма и автозасыпания. Если не задан, используются настройки по умолчанию."))
	TObjectPtr<UIsrionRagdollProfile> Profile;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Ragdoll", meta = (DisplayName = "Авто-поиск компонентов", ToolTip = "Автоматически находит SkeletalMesh, CapsuleComponent, CharacterMovement и дочерний меш волос при BeginPlay."))
	bool bAutoDiscoverComponents = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Ragdoll", meta = (DisplayName = "Основной SkeletalMesh", ToolTip = "Целевой скелетный меш тела. Заполняется автоматически, если не указан вручную."))
	TObjectPtr<USkeletalMeshComponent> TargetMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Ragdoll", meta = (DisplayName = "Дочерние меши (волосы/экипировка)", ToolTip = "Отдельные SkeletalMesh (например, SKM_HairCards), которые нужно синхронизировать при падении."))
	TArray<TObjectPtr<USkeletalMeshComponent>> AttachedFollowerMeshes;

	// --- Events ---
	UPROPERTY(BlueprintAssignable, Category = "Isrion Ragdoll|Events")
	FOnIsrionRagdollStateChanged OnStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Isrion Ragdoll|Events")
	FOnIsrionRagdollGetUp OnGetUpStarted;

	UPROPERTY(BlueprintAssignable, Category = "Isrion Ragdoll|Events")
	FOnIsrionRagdollGetUp OnGetUpFinished;

	// --- Blueprint API ---
	/** Включает реалистичный рэгдолл (строго ниже pelvis, сохраняя root кинематическим). */
	UFUNCTION(BlueprintCallable, Category = "Isrion Ragdoll", meta = (DisplayName = "Включить рэгдолл (Enter Ragdoll)"))
	void EnterRagdoll(FVector InitialImpulse = FVector::ZeroVector, FVector HitLocation = FVector::ZeroVector, FName HitBone = NAME_None);

	/** Применяет ограниченный по скорости импульс к рэгдоллу с радиальным распределением. */
	UFUNCTION(BlueprintCallable, Category = "Isrion Ragdoll", meta = (DisplayName = "Применить импульс (Apply Impulse)"))
	void ApplyRagdollImpulse(FVector Impulse, FVector HitLocation = FVector::ZeroVector, FName HitBone = NAME_None, float RadiusCm = -1.0f);

	/** Запускает краткую физическую реакцию на удар без отключения анимации и смерти. */
	UFUNCTION(BlueprintCallable, Category = "Isrion Ragdoll", meta = (DisplayName = "Реакция на удар (Hit Reaction)"))
	void TriggerHitReaction(FName HitBone, FVector HitImpulse, float Intensity = 1.0f);

	/** Поднимает персонажа с земли: определяет положение (спина/живот), сохраняет PoseSnapshot и запускает монтаж подъёма. */
	UFUNCTION(BlueprintCallable, Category = "Isrion Ragdoll", meta = (DisplayName = "Подняться с земли (Trigger Get Up)"))
	bool TriggerGetUp(bool& bOutFaceUp);

	/** Будит спящий рэгдолл для новых импульсов. */
	UFUNCTION(BlueprintCallable, Category = "Isrion Ragdoll", meta = (DisplayName = "Разбудить рэгдолл"))
	void WakeRagdoll();

	/** Принудительно усыпляет физические тела рэгдолла. */
	UFUNCTION(BlueprintCallable, Category = "Isrion Ragdoll", meta = (DisplayName = "Усыпить рэгдолл"))
	void ForceSleepRagdoll();

	/** Полностью сбрасывает рэгдолл обратно к управлению анимацией без монтажа подъёма. */
	UFUNCTION(BlueprintCallable, Category = "Isrion Ragdoll", meta = (DisplayName = "Сбросить в анимацию (Reset)"))
	void ResetToAnimated();

	/** Возвращает текущее состояние рэгдолла. */
	UFUNCTION(BlueprintPure, Category = "Isrion Ragdoll", meta = (DisplayName = "Текущее состояние"))
	EIsrionRagdollState GetRagdollState() const { return State; }

	/** True, если персонаж сейчас находится в рэгдолле или процессе падения/подъёма. */
	UFUNCTION(BlueprintPure, Category = "Isrion Ragdoll", meta = (DisplayName = "Рэгдолл активен"))
	bool IsRagdollActive() const;

	/** Определяет по ориентации таза, лежит ли персонаж лицом вверх (на спине). */
	UFUNCTION(BlueprintPure, Category = "Isrion Ragdoll", meta = (DisplayName = "Лежит лицом вверх"))
	bool IsFaceUp() const;

	/** Текущая мировая позиция кости таза. */
	UFUNCTION(BlueprintPure, Category = "Isrion Ragdoll", meta = (DisplayName = "Позиция таза в мире"))
	FVector GetPelvisWorldLocation() const;

	/** Возвращает действующий профиль (пользовательский или CDO по умолчанию). */
	const UIsrionRagdollProfile* GetEffectiveProfile() const;

	/** Задаёт ссылки вручную (удобно для тестов/командлетов). */
	void ResolveReferences();

private:
	void SetState(EIsrionRagdollState NewState);
	void EnsurePhysicalAnimationComponent();
	void SamplePreRagdollVelocities(float DeltaTime);
	void ApplyInheritedVelocities();
	void UpdateActorFollowPelvis(float DeltaTime);
	void UpdateAutoSleep(float DeltaTime);
	void RestoreSavedMeshTransformAndCollision();
	void OnGetUpMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	UPROPERTY(Transient)
	TObjectPtr<UCapsuleComponent> CachedCapsule;

	UPROPERTY(Transient)
	TObjectPtr<UCharacterMovementComponent> CachedMovement;

	UPROPERTY(Transient)
	TObjectPtr<UPhysicalAnimationComponent> PhysicalAnimComp;

	EIsrionRagdollState State = EIsrionRagdollState::Inactive;
	float StateElapsed = 0.0f;
	float SleepAccumulatedTime = 0.0f;
	float ActiveHitIntensity = 1.0f;

	// Saved pre-ragdoll state for clean Reset / GetUp
	FTransform SavedMeshRelativeTransform = FTransform::Identity;
	FName SavedMeshCollisionProfile = NAME_None;
	ECollisionEnabled::Type SavedMeshCollisionEnabled = ECollisionEnabled::QueryOnly;
	ECollisionEnabled::Type SavedCapsuleCollisionEnabled = ECollisionEnabled::QueryAndPhysics;
	float SavedClothMaxDistanceScale = 1.0f;
	bool bHasSavedClothScale = false;
	bool bHasSavedTransforms = false;

	// Velocity tracking before ragdoll
	TMap<FName, FVector> PrevBoneWorldPositions;
	TMap<FName, FVector> EstimatedBoneVelocities;
	bool bHasPrevBoneSample = false;

	// GetUp blend
	FName HitReactionRootBone = NAME_None;
	TWeakObjectPtr<UAnimMontage> ActiveGetUpMontage;
};
