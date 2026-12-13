// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "IsrionRagdollDataTypes.generated.h"

/** Текущее состояние рэгдолл-компонента персонажа. */
UENUM(BlueprintType)
enum class EIsrionRagdollState : uint8
{
	Inactive UMETA(DisplayName = "Неактивен (анимация)", ToolTip = "Персонаж полностью управляется анимацией."),
	BlendingIn UMETA(DisplayName = "Плавный вход", ToolTip = "Идёт плавное смешивание весов физики от анимации к рэгдоллу."),
	ActiveCollapse UMETA(DisplayName = "Активное падение", ToolTip = "Мышечный тонус постепенно ослабевает (Physical Animation), тело падает естественно, а не мешком."),
	FullRagdoll UMETA(DisplayName = "Полный рэгдолл", ToolTip = "Свободная физическая симуляция с анатомическими ограничениями суставов."),
	Sleeping UMETA(DisplayName = "Заснул (оптимизация)", ToolTip = "Тело остановилось и переведено в физический сон (PutAllRigidBodiesToSleep)."),
	Frozen UMETA(DisplayName = "Заморожен", ToolTip = "Физика и тик анимации остановлены для экономии CPU на телах."),
	GettingUp UMETA(DisplayName = "Подъём с земли", ToolTip = "Персонаж поднимается из позы рэгдолла через Pose Snapshot и монтаж."),
	HitReaction UMETA(DisplayName = "Реакция на удар", ToolTip = "Краткий частичный импульс по Physical Animation без смерти персонажа.")
};

/** Пресет физических параметров рэгдолла и генерации PhysicsAsset. */
UENUM(BlueprintType)
enum class EIsrionRagdollPreset : uint8
{
	LightFemale_55kg UMETA(DisplayName = "Лёгкий женский (55 кг)", ToolTip = "Оптимизирован для моделей вроде Люсии: 55 кг, естественная гибкость суставов и умеренное демпфирование."),
	StandardAdult_75kg UMETA(DisplayName = "Стандартный взрослый (75 кг)", ToolTip = "Сбалансированный пресет для обычных NPC-мужчин и стражников (75 кг)."),
	HeavyArmored_110kg UMETA(DisplayName = "Тяжёлый в броне (110 кг)", ToolTip = "Высокая масса, более жёсткие углы и повышенное демпфирование для тяжёлой экипировки."),
	AgileLight_60kg UMETA(DisplayName = "Подвижный лёгкий (60 кг)", ToolTip = "Лёгкий живой отклик с более мягким демпфированием для быстрых персонажей."),
	LimpCinematic UMETA(DisplayName = "Расслабленный кинематографичный", ToolTip = "Мягкий обмякший тонус с минимальным сопротивлением при падении."),
	StiffRealistic UMETA(DisplayName = "Жёсткий реалистичный", ToolTip = "Повышенная стабильность суставов и быстрое затухание лишних колебаний.")
};

/** Настройки построения/обновления анатомического PhysicsAsset. */
USTRUCT(BlueprintType)
struct ISRIONRAGDOLL_API FIsrionRagdollPhysicsBuildSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Ragdoll|Build", meta = (DisplayName = "Пресет физики", ToolTip = "Базовый профиль масс, демпфирования и жёсткости суставов."))
	EIsrionRagdollPreset Preset = EIsrionRagdollPreset::LightFemale_55kg;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Ragdoll|Build", meta = (DisplayName = "Общая масса тела (кг)", ToolTip = "Суммарная физическая масса тела персонажа, распределяемая по анатомическим пропорциям костей.", ClampMin = "25.0", ClampMax = "250.0"))
	float TotalMassKg = 55.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Ragdoll|Build", meta = (DisplayName = "Масштаб углов суставов", ToolTip = "Множитель допустимых углов сгибания суставов (1.0 = анатомическая норма, <1.0 = жёстче, >1.0 = свободнее).", ClampMin = "0.5", ClampMax = "1.35"))
	float JointLimitScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Ragdoll|Build", meta = (DisplayName = "Линейное демпфирование", ToolTip = "Сопротивление линейной скорости тел (гасит лишний отскок и дребезг).", ClampMin = "0.0", ClampMax = "10.0"))
	float LinearDamping = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Ragdoll|Build", meta = (DisplayName = "Угловое демпфирование", ToolTip = "Сопротивление вращению в суставах (делает падение естественным, без болтанки как на верёвочках).", ClampMin = "0.1", ClampMax = "20.0"))
	float AngularDamping = 2.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "IsrionRagdoll|Build", meta = (DisplayName = "Проекция позиции суставов", ToolTip = "Сила стабилизации линейного разрыва суставов (ProjectionLinearAlpha) при сильных ударах.", ClampMin = "0.0", ClampMax = "1.0"))
	float ProjectionLinearAlpha = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "IsrionRagdoll|Build", meta = (DisplayName = "Проекция углов суставов", ToolTip = "Сила возврата сустава в пределы конуса (ProjectionAngularAlpha) без резких рывков.", ClampMin = "0.0", ClampMax = "1.0"))
	float ProjectionAngularAlpha = 0.70f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "IsrionRagdoll|Build", meta = (DisplayName = "Макс. скорость выталкивания (см/с)", ToolTip = "Ограничивает скорость расклинивания тел при начальном пересечении (убирает взлёты и подпрыгивания).", ClampMin = "50.0", ClampMax = "2000.0"))
	float MaxDepenetrationVelocity = 350.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "IsrionRagdoll|Build", meta = (DisplayName = "Сохранять RBAN-кости (hair_*/prop_*/skirt_*)", ToolTip = "Переносит существующие симулируемые цепи волос, сумок, лент и юбки из исходного PhysicsAsset без потери их настроек."))
	bool bPreserveRBANBodies = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "IsrionRagdoll|Build", meta = (DisplayName = "Коллизия между конечностями", ToolTip = "Включает столкновения несмежных частей тела (руки↔торс, ноги↔ноги), чтобы тело не складывалось само в себя."))
	bool bEnableNonAdjacentSelfCollision = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "IsrionRagdoll|Build", meta = (DisplayName = "Создать профиль Active Ragdoll", ToolTip = "Добавляет профиль PhysicalAnimation 'IsrionActive' в PhysicsAsset для плавного падения и реакций на удары."))
	bool bCreatePhysicalAnimationProfile = true;

	void ApplyPresetDefaults(EIsrionRagdollPreset InPreset)
	{
		Preset = InPreset;
		switch (InPreset)
		{
		case EIsrionRagdollPreset::LightFemale_55kg:
			TotalMassKg = 55.0f; JointLimitScale = 1.0f; LinearDamping = 0.65f; AngularDamping = 2.4f; MaxDepenetrationVelocity = 350.0f;
			break;
		case EIsrionRagdollPreset::StandardAdult_75kg:
			TotalMassKg = 75.0f; JointLimitScale = 1.0f; LinearDamping = 0.75f; AngularDamping = 2.8f; MaxDepenetrationVelocity = 380.0f;
			break;
		case EIsrionRagdollPreset::HeavyArmored_110kg:
			TotalMassKg = 110.0f; JointLimitScale = 0.85f; LinearDamping = 1.1f; AngularDamping = 4.2f; MaxDepenetrationVelocity = 320.0f;
			break;
		case EIsrionRagdollPreset::AgileLight_60kg:
			TotalMassKg = 60.0f; JointLimitScale = 1.08f; LinearDamping = 0.50f; AngularDamping = 1.9f; MaxDepenetrationVelocity = 400.0f;
			break;
		case EIsrionRagdollPreset::LimpCinematic:
			TotalMassKg = 68.0f; JointLimitScale = 1.12f; LinearDamping = 0.45f; AngularDamping = 1.4f; MaxDepenetrationVelocity = 320.0f;
			break;
		case EIsrionRagdollPreset::StiffRealistic:
			TotalMassKg = 78.0f; JointLimitScale = 0.90f; LinearDamping = 0.95f; AngularDamping = 3.8f; MaxDepenetrationVelocity = 300.0f;
			break;
		}
	}
};

/** Отчёт диагностики PhysicsAsset на корректность для рэгдолла и RBAN. */
USTRUCT(BlueprintType)
struct ISRIONRAGDOLL_API FIsrionRagdollDiagnosticReport
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Diagnostic", meta = (DisplayName = "Валиден"))
	bool bIsValid = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Diagnostic", meta = (DisplayName = "Всего физических тел"))
	int32 BodyCount = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Diagnostic", meta = (DisplayName = "Всего констрейнтов"))
	int32 ConstraintCount = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Diagnostic", meta = (DisplayName = "Сохранено RBAN-тел"))
	int32 PreservedRBANBodyCount = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Diagnostic", meta = (DisplayName = "Суммарная масса (кг)"))
	float TotalMassKg = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Diagnostic", meta = (DisplayName = "Root симулируется (ошибка)"))
	bool bRootIsSimulated = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Diagnostic", meta = (DisplayName = "Предупреждения"))
	TArray<FString> Warnings;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Diagnostic", meta = (DisplayName = "Ошибки"))
	TArray<FString> Errors;
};
