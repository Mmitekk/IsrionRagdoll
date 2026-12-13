// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#include "SIsrionRagdollPanel.h"
#include "IsrionRagdollAssetFactory.h"
#include "IsrionRagdollProfile.h"
#include "Engine/SkeletalMesh.h"
#include "Components/SkeletalMeshComponent.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PropertyCustomizationHelpers.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Styling/AppStyle.h"
#include "Misc/PackageName.h"

#define LOCTEXT_NAMESPACE "SIsrionRagdollPanel"

void SIsrionRagdollPanel::Construct(const FArguments& InArgs)
{
	PresetOptions = {
		MakeShared<FString>(TEXT("Лёгкий женский (55 кг)")),
		MakeShared<FString>(TEXT("Стандартный взрослый (75 кг)")),
		MakeShared<FString>(TEXT("Тяжёлый в броне (110 кг)")),
		MakeShared<FString>(TEXT("Подвижный лёгкий (60 кг)")),
		MakeShared<FString>(TEXT("Расслабленный кинематографичный")),
		MakeShared<FString>(TEXT("Жёсткий реалистичный"))
	};

	HitBoneOptions = {
		MakeShared<FString>(TEXT("head")),
		MakeShared<FString>(TEXT("spine_05")),
		MakeShared<FString>(TEXT("pelvis")),
		MakeShared<FString>(TEXT("thigh_l")),
		MakeShared<FString>(TEXT("upperarm_r"))
	};

	BuildSettings.ApplyPresetDefaults(EIsrionRagdollPreset::LightFemale_55kg);
	StatusMessage = TEXT("Выберите SkeletalMesh (или откройте его в редакторе) и нажмите «Создать / Обновить Ragdoll PhysicsAsset».");

	ChildSlot
	[
		SNew(SScrollBox)
		+ SScrollBox::Slot().Padding(10.0f)
		[
			SNew(SVerticalBox)

			// Title
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("Title", "Isrion Ragdoll — Анатомический рэгдолл и RBAN"))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 13))
			]

			// Target Assets
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("TargetSKMLabel", "Целевой SkeletalMesh"))
				.ToolTipText(LOCTEXT("TargetSKMTip", "Скелетный меш, для которого строится или обновляется анатомический PhysicsAsset."))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f, 0.0f, 6.0f)
			[
				SNew(SObjectPropertyEntryBox)
				.AllowedClass(USkeletalMesh::StaticClass())
				.ObjectPath_Lambda([this]() -> FString
				{
					return TargetSKM.IsValid() ? TargetSKM->GetPathName() : FString();
				})
				.OnObjectChanged_Lambda([this](const FAssetData& AssetData)
				{
					USkeletalMesh* NewSKM = Cast<USkeletalMesh>(AssetData.GetAsset());
					SetTargetContext(NewSKM, NewSKM ? NewSKM->GetPhysicsAsset() : nullptr, PreviewSkelComp.Get());
				})
			]

			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("TargetPALabel", "Исходный / текущий PhysicsAsset (опционально)"))
				.ToolTipText(LOCTEXT("TargetPATip", "Если указан PhysicsAsset с RBAN-цепями волос/сумок/юбки, они будут сохранены при генерации."))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f, 0.0f, 8.0f)
			[
				SNew(SObjectPropertyEntryBox)
				.AllowedClass(UPhysicsAsset::StaticClass())
				.ObjectPath_Lambda([this]() -> FString
				{
					return TargetPA.IsValid() ? TargetPA->GetPathName() : FString();
				})
				.OnObjectChanged_Lambda([this](const FAssetData& AssetData)
				{
					TargetPA = Cast<UPhysicsAsset>(AssetData.GetAsset());
					RefreshDiagnostics();
				})
			]

			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f) [ SNew(SSeparator) ]

			// Preset & Mass
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("PresetLabel", "Пресет физики рэгдолла"))
				.ToolTipText(LOCTEXT("PresetTip", "Выбирает сбалансированную массу, демпфирование и угловые лимиты."))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f, 0.0f, 6.0f)
			[
				SNew(SComboBox<TSharedPtr<FString>>)
				.OptionsSource(&PresetOptions)
				.OnGenerateWidget_Lambda([](TSharedPtr<FString> Item)
				{
					return SNew(STextBlock).Text(FText::FromString(*Item));
				})
				.OnSelectionChanged_Lambda([this](TSharedPtr<FString> NewSel, ESelectInfo::Type)
				{
					const int32 Idx = PresetOptions.IndexOfByKey(NewSel);
					if (Idx != INDEX_NONE)
					{
						BuildSettings.ApplyPresetDefaults(static_cast<EIsrionRagdollPreset>(Idx));
					}
				})
				[
					SNew(STextBlock).Text_Lambda([this]() { return FText::FromString(GetSelectedPresetLabel()); })
				]
			]

			// Total Mass slider
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(0.55f).VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(LOCTEXT("MassLabel", "Общая масса (кг)"))
					.ToolTipText(LOCTEXT("MassTip", "Распределяется по анатомическим долям от таза и груди до кистей и стоп."))
				]
				+ SHorizontalBox::Slot().FillWidth(0.45f)
				[
					SNew(SNumericEntryBox<float>)
					.MinValue(25.0f).MaxValue(250.0f).MinSliderValue(30.0f).MaxSliderValue(150.0f).AllowSpin(true)
					.Value_Lambda([this]() { return BuildSettings.TotalMassKg; })
					.OnValueChanged_Lambda([this](float V) { BuildSettings.TotalMassKg = V; })
				]
			]

			// Joint Limit Scale
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(0.55f).VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(LOCTEXT("JointScaleLabel", "Масштаб углов суставов"))
					.ToolTipText(LOCTEXT("JointScaleTip", "1.0 = естественные человеческие углы сгибания; <1.0 — жёстче."))
				]
				+ SHorizontalBox::Slot().FillWidth(0.45f)
				[
					SNew(SNumericEntryBox<float>)
					.MinValue(0.5f).MaxValue(1.35f).MinSliderValue(0.6f).MaxSliderValue(1.25f).AllowSpin(true)
					.Value_Lambda([this]() { return BuildSettings.JointLimitScale; })
					.OnValueChanged_Lambda([this](float V) { BuildSettings.JointLimitScale = V; })
				]
			]

			// Linear & Angular Damping
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(0.55f).VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(LOCTEXT("AngDampLabel", "Угловое демпфирование"))
					.ToolTipText(LOCTEXT("AngDampTip", "Гасит дёрганье и делает падение плавным."))
				]
				+ SHorizontalBox::Slot().FillWidth(0.45f)
				[
					SNew(SNumericEntryBox<float>)
					.MinValue(0.1f).MaxValue(20.0f).MinSliderValue(0.2f).MaxSliderValue(8.0f).AllowSpin(true)
					.Value_Lambda([this]() { return BuildSettings.AngularDamping; })
					.OnValueChanged_Lambda([this](float V) { BuildSettings.AngularDamping = V; })
				]
			]

			// Checkboxes
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 6.0f, 0.0f, 2.0f)
			[
				SNew(SCheckBox)
				.IsChecked_Lambda([this]() { return BuildSettings.bPreserveRBANBodies ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
				.OnCheckStateChanged_Lambda([this](ECheckBoxState S) { BuildSettings.bPreserveRBANBodies = (S == ECheckBoxState::Checked); })
				.ToolTipText(LOCTEXT("KeepRBANTip", "Сохраняет симулируемые цепочки волос, сумок, лент и юбки (hair_*, prop_*, skirt_*)."))
				[
					SNew(STextBlock).Text(LOCTEXT("KeepRBANLabel", "Сохранять RBAN-кости (hair_*/prop_*/skirt_*)"))
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f, 0.0f, 6.0f)
			[
				SNew(SCheckBox)
				.IsChecked_Lambda([this]() { return BuildSettings.bEnableNonAdjacentSelfCollision ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
				.OnCheckStateChanged_Lambda([this](ECheckBoxState S) { BuildSettings.bEnableNonAdjacentSelfCollision = (S == ECheckBoxState::Checked); })
				.ToolTipText(LOCTEXT("SelfColTip", "Включает столкновения несмежных конечностей и торса (руки/ноги не проходят сквозь тело)."))
				[
					SNew(STextBlock).Text(LOCTEXT("SelfColLabel", "Коллизия между конечностями"))
				]
			]

			// Action Buttons
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f)
			[
				SNew(SButton)
				.HAlign(HAlign_Center)
				.ButtonStyle(FAppStyle::Get(), "PrimaryButton")
				.OnClicked(this, &SIsrionRagdollPanel::OnBuildOrUpgradeClicked)
				.ToolTipText(LOCTEXT("BuildPATip", "Создаёт новый калиброванный PhysicsAsset и назначает его выбранному SkeletalMesh (с сохранением RBAN-костей)."))
				[
					SNew(STextBlock).Text(LOCTEXT("BuildPALabel", "Создать / Обновить Ragdoll PhysicsAsset"))
				]
			]

			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(0.5f).Padding(0.0f, 0.0f, 2.0f, 0.0f)
				[
					SNew(SButton)
					.HAlign(HAlign_Center)
					.OnClicked(this, &SIsrionRagdollPanel::OnCreateProfileClicked)
					.ToolTipText(LOCTEXT("CreateProfTip", "Создаёт DataAsset UIsrionRagdollProfile рядом с мешем для компонента персонажа."))
					[
						SNew(STextBlock).Text(LOCTEXT("CreateProfLabel", "Создать профиль (DA)"))
					]
				]
				+ SHorizontalBox::Slot().FillWidth(0.5f).Padding(2.0f, 0.0f, 0.0f, 0.0f)
				[
					SNew(SButton)
					.HAlign(HAlign_Center)
					.OnClicked(this, &SIsrionRagdollPanel::OnRunDiagnosticsClicked)
					.ToolTipText(LOCTEXT("DiagTip", "Проверяет root, констрейнты, массы и RBAN-кости в текущем PhysicsAsset."))
					[
						SNew(STextBlock).Text(LOCTEXT("DiagLabel", "Диагностика"))
					]
				]
			]

			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 6.0f) [ SNew(SSeparator) ]

			// Live Preview Test
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("LiveTestHeader", "Быстрый тест в превью вьюпорта"))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(0.45f).Padding(0.0f, 0.0f, 4.0f, 0.0f)
				[
					SNew(SComboBox<TSharedPtr<FString>>)
					.OptionsSource(&HitBoneOptions)
					.OnGenerateWidget_Lambda([](TSharedPtr<FString> Item) { return SNew(STextBlock).Text(FText::FromString(*Item)); })
					.OnSelectionChanged_Lambda([this](TSharedPtr<FString> NewSel, ESelectInfo::Type)
					{
						const int32 Idx = HitBoneOptions.IndexOfByKey(NewSel);
						if (Idx != INDEX_NONE) { SelectedHitBoneIdx = Idx; }
					})
					[
						SNew(STextBlock).Text_Lambda([this]()
						{
							return HitBoneOptions.IsValidIndex(SelectedHitBoneIdx)
								? FText::FromString(*HitBoneOptions[SelectedHitBoneIdx])
								: FText::FromString(TEXT("spine_05"));
						})
					]
				]
				+ SHorizontalBox::Slot().FillWidth(0.55f)
				[
					SNew(SNumericEntryBox<float>)
					.MinValue(1000.0f).MaxValue(120000.0f).AllowSpin(true)
					.Value_Lambda([this]() { return TestImpulseStrength; })
					.OnValueChanged_Lambda([this](float V) { TestImpulseStrength = V; })
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(0.34f).Padding(0.0f, 0.0f, 2.0f, 0.0f)
				[
					SNew(SButton).HAlign(HAlign_Center).OnClicked(this, &SIsrionRagdollPanel::OnDropTestClicked)
					[
						SNew(STextBlock).Text(LOCTEXT("DropBtn", "Бросить"))
					]
				]
				+ SHorizontalBox::Slot().FillWidth(0.33f).Padding(2.0f, 0.0f)
				[
					SNew(SButton).HAlign(HAlign_Center).OnClicked(this, &SIsrionRagdollPanel::OnHitTestClicked)
					[
						SNew(STextBlock).Text(LOCTEXT("HitBtn", "Импульс"))
					]
				]
				+ SHorizontalBox::Slot().FillWidth(0.33f).Padding(2.0f, 0.0f, 0.0f, 0.0f)
				[
					SNew(SButton).HAlign(HAlign_Center).OnClicked(this, &SIsrionRagdollPanel::OnResetPreviewClicked)
					[
						SNew(STextBlock).Text(LOCTEXT("ResetBtn", "Сброс"))
					]
				]
			]

			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 6.0f) [ SNew(SSeparator) ]

			// Status & Diagnostics output
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f)
			[
				SNew(SBorder)
				.Padding(8.0f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SAssignNew(StatusTextBlock, STextBlock)
						.AutoWrapText(true)
						.Text_Lambda([this]() { return FText::FromString(StatusMessage); })
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 6.0f, 0.0f, 0.0f)
					[
						SAssignNew(DiagnosticTextBlock, STextBlock)
						.AutoWrapText(true)
					]
				]
			]
		]
	];

	RefreshDiagnostics();
}

void SIsrionRagdollPanel::SetTargetContext(USkeletalMesh* InSKM, UPhysicsAsset* InPA, USkeletalMeshComponent* InPreviewComp)
{
	TargetSKM = InSKM;
	TargetPA = InPA ? InPA : (InSKM ? InSKM->GetPhysicsAsset() : nullptr);
	PreviewSkelComp = InPreviewComp;
	RefreshDiagnostics();
}

FString SIsrionRagdollPanel::GetSelectedPresetLabel() const
{
	const int32 Idx = static_cast<int32>(BuildSettings.Preset);
	return PresetOptions.IsValidIndex(Idx) ? *PresetOptions[Idx] : TEXT("Лёгкий женский (55 кг)");
}

void SIsrionRagdollPanel::RefreshDiagnostics()
{
	if (!DiagnosticTextBlock.IsValid())
	{
		return;
	}
	if (!TargetPA.IsValid())
	{
		DiagnosticTextBlock->SetText(LOCTEXT("NoPADiag", "Диагностика: PhysicsAsset не выбран."));
		return;
	}

	LastReport = UIsrionRagdollAssetFactory::DiagnosePhysicsAsset(TargetSKM.Get(), TargetPA.Get());
	FString Text = FString::Printf(
		TEXT("Диагностика [%s]: Тел=%d | Констрейнтов=%d | RBAN=%d | Масса=%.1f кг | Валиден=%s"),
		*TargetPA->GetName(),
		LastReport.BodyCount,
		LastReport.ConstraintCount,
		LastReport.PreservedRBANBodyCount,
		LastReport.TotalMassKg,
		LastReport.bIsValid ? TEXT("ДА") : TEXT("ОШИБКА"));

	for (const FString& Err : LastReport.Errors)
	{
		Text += FString::Printf(TEXT("\n[ОШИБКА] %s"), *Err);
	}
	for (const FString& Warn : LastReport.Warnings)
	{
		Text += FString::Printf(TEXT("\n[ПРЕД] %s"), *Warn);
	}
	DiagnosticTextBlock->SetText(FText::FromString(Text));
}

FReply SIsrionRagdollPanel::OnBuildOrUpgradeClicked()
{
	if (!TargetSKM.IsValid())
	{
		StatusMessage = TEXT("Сначала выберите SkeletalMesh.");
		return FReply::Handled();
	}

	const FString PkgPath = FPackageName::GetLongPackagePath(TargetSKM->GetOutermost()->GetName());
	const FString PAName = FString::Printf(TEXT("PA_%s_Ragdoll"), *TargetSKM->GetName());
	FString Msg;
	UPhysicsAsset* CreatedPA = UIsrionRagdollAssetFactory::BuildOrUpgradeRagdollPhysicsAsset(
		TargetSKM.Get(),
		TargetPA.Get(),
		BuildSettings,
		PkgPath,
		PAName,
		true,
		true,
		Msg
	);
	StatusMessage = Msg;
	if (CreatedPA)
	{
		TargetPA = CreatedPA;
		if (PreviewSkelComp.IsValid())
		{
			PreviewSkelComp->SetPhysicsAsset(CreatedPA, true);
		}
	}
	RefreshDiagnostics();
	return FReply::Handled();
}

FReply SIsrionRagdollPanel::OnCreateProfileClicked()
{
	const FString PkgPath = TargetSKM.IsValid()
		? FPackageName::GetLongPackagePath(TargetSKM->GetOutermost()->GetName())
		: TEXT("/Game/AI/Ragdoll");
	const FString ProfName = TargetSKM.IsValid()
		? FString::Printf(TEXT("DA_%s_RagdollProfile"), *TargetSKM->GetName())
		: TEXT("DA_IsrionRagdollProfile");

	FString Msg;
	UIsrionRagdollAssetFactory::CreateRagdollProfileAsset(PkgPath, ProfName, BuildSettings.Preset, Msg);
	StatusMessage = Msg;
	return FReply::Handled();
}

FReply SIsrionRagdollPanel::OnRunDiagnosticsClicked()
{
	RefreshDiagnostics();
	StatusMessage = LastReport.bIsValid ? TEXT("Проверка PhysicsAsset пройдена без ошибок.") : TEXT("Обнаружены проблемы в PhysicsAsset — см. отчёт ниже.");
	return FReply::Handled();
}

FReply SIsrionRagdollPanel::OnDropTestClicked()
{
	if (!PreviewSkelComp.IsValid())
	{
		StatusMessage = TEXT("Нет активного превью-вьюпорта (откройте меш в Skeletal Mesh Editor или Physics Asset Editor).");
		return FReply::Handled();
	}
	PreviewSkelComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	PreviewSkelComp->SetAllBodiesBelowSimulatePhysics(TEXT("pelvis"), true, true);
	PreviewSkelComp->SetAllBodiesBelowPhysicsBlendWeight(TEXT("pelvis"), 1.0f, false, true);
	PreviewSkelComp->WakeAllRigidBodies();
	StatusMessage = TEXT("Drop Test запущен ниже pelvis.");
	return FReply::Handled();
}

FReply SIsrionRagdollPanel::OnHitTestClicked()
{
	if (!PreviewSkelComp.IsValid())
	{
		StatusMessage = TEXT("Нет активного превью-вьюпорта.");
		return FReply::Handled();
	}
	OnDropTestClicked();
	const FName BoneName = HitBoneOptions.IsValidIndex(SelectedHitBoneIdx) ? FName(*HitBoneOptions[SelectedHitBoneIdx]) : FName(TEXT("spine_05"));
	PreviewSkelComp->AddImpulse(FVector(0.0f, TestImpulseStrength, TestImpulseStrength * 0.2f), BoneName, false);
	StatusMessage = FString::Printf(TEXT("Применён тестовый импульс к кости %s."), *BoneName.ToString());
	return FReply::Handled();
}

FReply SIsrionRagdollPanel::OnResetPreviewClicked()
{
	if (!PreviewSkelComp.IsValid())
	{
		return FReply::Handled();
	}
	PreviewSkelComp->SetAllBodiesSimulatePhysics(false);
	PreviewSkelComp->SetAllBodiesPhysicsBlendWeight(0.0f, false);
	PreviewSkelComp->ResetAllBodiesSimulatePhysics();
	StatusMessage = TEXT("Превью сброшено в исходную позу.");
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
