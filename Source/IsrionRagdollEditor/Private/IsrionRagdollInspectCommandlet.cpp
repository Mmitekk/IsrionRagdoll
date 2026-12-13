// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#include "IsrionRagdollInspectCommandlet.h"
#include "IsrionRagdollAssetFactory.h"
#include "IsrionRagdollComponent.h"
#include "IsrionRagdollProfile.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Components/SkeletalMeshComponent.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "PhysicsEngine/PhysicsConstraintTemplate.h"
#include "GameFramework/Actor.h"
#include "Misc/Parse.h"

UIsrionRagdollInspectCommandlet::UIsrionRagdollInspectCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

int32 UIsrionRagdollInspectCommandlet::Main(const FString& Params)
{
	FString MeshPath;
	if (!FParse::Value(*Params, TEXT("-Mesh="), MeshPath))
	{
		MeshPath = TEXT("/Game/World/_GENERATED/Tripo_Temp/Lucia/StaticMeshes/Split/SKM_Lucia_Body_WithLegs_Rigged_F78E_B155.SKM_Lucia_Body_WithLegs_Rigged_F78E_B155");
	}
	const bool bSave = FParse::Param(*Params, TEXT("Save"));

	UE_LOG(LogTemp, Display, TEXT("[IsrionRagdollInspect] Loading SkeletalMesh: %s"), *MeshPath);
	USkeletalMesh* SKM = LoadObject<USkeletalMesh>(nullptr, *MeshPath);
	if (!SKM)
	{
		UE_LOG(LogTemp, Error, TEXT("[IsrionRagdollInspect] FAIL: Could not load SkeletalMesh %s"), *MeshPath);
		return 1;
	}

	UPhysicsAsset* OrigPA = SKM->GetPhysicsAsset();
	int32 OrigSimulatedCount = 0;
	if (OrigPA)
	{
		for (USkeletalBodySetup* B : OrigPA->SkeletalBodySetups)
		{
			if (B && (B->PhysicsType == EPhysicsType::PhysType_Simulated || UIsrionRagdollAssetFactory::IsRBANChainBoneName(B->BoneName)))
			{
				++OrigSimulatedCount;
			}
		}
	}
	UE_LOG(LogTemp, Display, TEXT("[IsrionRagdollInspect] Original PA=%s Bodies=%d RBANBodies=%d"),
		OrigPA ? *OrigPA->GetName() : TEXT("None"),
		OrigPA ? OrigPA->SkeletalBodySetups.Num() : 0,
		OrigSimulatedCount);

	FIsrionRagdollPhysicsBuildSettings Settings;
	Settings.ApplyPresetDefaults(EIsrionRagdollPreset::LightFemale_55kg);
	Settings.bPreserveRBANBodies = true;
	Settings.bEnableNonAdjacentSelfCollision = true;
	Settings.bCreatePhysicalAnimationProfile = true;

	FString BuildMsg;
	UPhysicsAsset* BuiltPA = UIsrionRagdollAssetFactory::BuildOrUpgradeRagdollPhysicsAsset(
		SKM,
		OrigPA,
		Settings,
		bSave ? FPackageName::GetLongPackagePath(SKM->GetOutermost()->GetName()) : TEXT("/Temp"),
		FString::Printf(TEXT("PA_%s_RagdollTest"), *SKM->GetName()),
		bSave,
		bSave,
		BuildMsg
	);

	if (!BuiltPA)
	{
		UE_LOG(LogTemp, Error, TEXT("[IsrionRagdollInspect] FAIL: BuildOrUpgradeRagdollPhysicsAsset failed: %s"), *BuildMsg);
		return 2;
	}
	UE_LOG(LogTemp, Display, TEXT("[IsrionRagdollInspect] Build: %s"), *BuildMsg);

	const FIsrionRagdollDiagnosticReport Diag = UIsrionRagdollAssetFactory::DiagnosePhysicsAsset(SKM, BuiltPA);
	UE_LOG(LogTemp, Display, TEXT("[IsrionRagdollInspect] Diag: Valid=%d Bodies=%d Constraints=%d RBAN=%d Mass=%.2fkg RootSim=%d Errors=%d Warnings=%d"),
		Diag.bIsValid ? 1 : 0, Diag.BodyCount, Diag.ConstraintCount, Diag.PreservedRBANBodyCount,
		Diag.TotalMassKg, Diag.bRootIsSimulated ? 1 : 0, Diag.Errors.Num(), Diag.Warnings.Num());

	bool bAllPass = true;
	if (!Diag.bIsValid || Diag.bRootIsSimulated)
	{
		bAllPass = false;
	}
	if (OrigSimulatedCount > 0 && Diag.PreservedRBANBodyCount < OrigSimulatedCount)
	{
		UE_LOG(LogTemp, Error, TEXT("[IsrionRagdollInspect] FAIL: Lost RBAN bodies (%d -> %d)"), OrigSimulatedCount, Diag.PreservedRBANBodyCount);
		bAllPass = false;
	}
	if (FMath::Abs(Diag.TotalMassKg - Settings.TotalMassKg) > 1.5f)
	{
		UE_LOG(LogTemp, Error, TEXT("[IsrionRagdollInspect] FAIL: Mass mismatch %.2f vs %.2f"), Diag.TotalMassKg, Settings.TotalMassKg);
		bAllPass = false;
	}

	// Simulate in a transient Chaos physics world via UIsrionRagdollComponent
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestWorld)
	{
		UE_LOG(LogTemp, Error, TEXT("[IsrionRagdollInspect] FAIL: Could not create transient UWorld"));
		return 3;
	}
	TestWorld->bShouldSimulatePhysics = true;
	TestWorld->InitializeActorsForPlay(FURL());
	TestWorld->BeginPlay();

	FActorSpawnParameters SpawnParams;
	AActor* TestActor = TestWorld->SpawnActor<AActor>(AActor::StaticClass(), FVector(0, 0, 120.0f), FRotator::ZeroRotator, SpawnParams);
	USkeletalMeshComponent* SkelComp = NewObject<USkeletalMeshComponent>(TestActor, TEXT("BodyMesh"));
	TestActor->SetRootComponent(SkelComp);
	SkelComp->SetSkeletalMesh(SKM);
	SkelComp->SetPhysicsAsset(BuiltPA, true);
	SkelComp->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	SkelComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SkelComp->RegisterComponent();
	SkelComp->RefreshBoneTransforms();

	UIsrionRagdollComponent* RagdollComp = NewObject<UIsrionRagdollComponent>(TestActor, TEXT("RagdollComp"));
	RagdollComp->TargetMesh = SkelComp;
	RagdollComp->RegisterComponent();
	RagdollComp->ResolveReferences();
	TestActor->DispatchBeginPlay();

	const FVector StartPelvis = RagdollComp->GetPelvisWorldLocation();
	RagdollComp->EnterRagdoll(FVector(0.0f, 12000.0f, 2000.0f), FVector::ZeroVector, TEXT("spine_05"));
	const bool bActiveAfterEnter = RagdollComp->IsRagdollActive();

	// Check root is NOT simulating
	const FBodyInstance* RootBI = SkelComp->GetBodyInstance(TEXT("root"));
	const bool bRootSimAtRuntime = (RootBI && RootBI->IsInstanceSimulatingPhysics());
	const FBodyInstance* PelvisBI = SkelComp->GetBodyInstance(TEXT("pelvis"));
	const bool bPelvisSimAtRuntime = (PelvisBI && PelvisBI->IsInstanceSimulatingPhysics());

	bool bAnyNaN = false;
	for (int32 Step = 0; Step < 90; ++Step)
	{
		++GFrameCounter;
		TestWorld->Tick(LEVELTICK_All, 1.0f / 60.0f);
		SkelComp->TickComponent(1.0f / 60.0f, LEVELTICK_All, nullptr);
		RagdollComp->TickComponent(1.0f / 60.0f, LEVELTICK_All, nullptr);
		const FVector P = RagdollComp->GetPelvisWorldLocation();
		if (P.ContainsNaN())
		{
			bAnyNaN = true;
			break;
		}
	}
	const FVector EndPelvis = RagdollComp->GetPelvisWorldLocation();
	const bool bMovedUnderGravity = (EndPelvis.Z < StartPelvis.Z - 5.0f) || (FVector::Dist(StartPelvis, EndPelvis) > 5.0f);

	// Test HitReaction & Reset + GetUp
	bool bFaceUp = false;
	const bool bGetUpOk = RagdollComp->TriggerGetUp(bFaceUp);
	RagdollComp->ResetToAnimated();
	const bool bResetClean = (RagdollComp->GetRagdollState() == EIsrionRagdollState::Inactive);

	RagdollComp->TriggerHitReaction(TEXT("spine_05"), FVector(0.0f, 5000.0f, 0.0f), 0.75f);
	const bool bHitStateOk = (RagdollComp->GetRagdollState() == EIsrionRagdollState::HitReaction);
	for (int32 Step = 0; Step < 45; ++Step)
	{
		++GFrameCounter;
		TestWorld->Tick(LEVELTICK_All, 1.0f / 60.0f);
		RagdollComp->TickComponent(1.0f / 60.0f, LEVELTICK_All, nullptr);
	}
	const bool bHitRecovered = (RagdollComp->GetRagdollState() == EIsrionRagdollState::Inactive);

	UE_LOG(LogTemp, Display, TEXT("[IsrionRagdollInspect] Sim: Enter=%d RootSim=%d PelvisSim=%d NaN=%d Moved=%d (dZ=%.2f) GetUp=%d (FaceUp=%d) Reset=%d HitState=%d HitRecov=%d"),
		bActiveAfterEnter ? 1 : 0,
		bRootSimAtRuntime ? 1 : 0,
		bPelvisSimAtRuntime ? 1 : 0,
		bAnyNaN ? 1 : 0,
		bMovedUnderGravity ? 1 : 0,
		EndPelvis.Z - StartPelvis.Z,
		bGetUpOk ? 1 : 0,
		bFaceUp ? 1 : 0,
		bResetClean ? 1 : 0,
		bHitStateOk ? 1 : 0,
		bHitRecovered ? 1 : 0);

	if (!bActiveAfterEnter || bRootSimAtRuntime || !bPelvisSimAtRuntime || bAnyNaN || !bMovedUnderGravity || !bGetUpOk || !bResetClean || !bHitStateOk || !bHitRecovered)
	{
		bAllPass = false;
	}

	TestWorld->DestroyWorld(false);

	if (bAllPass)
	{
		UE_LOG(LogTemp, Display, TEXT("=== ISRION RAGDOLL INSPECT: ALL CHECKS PASS ==="));
		return 0;
	}
	UE_LOG(LogTemp, Error, TEXT("=== ISRION RAGDOLL INSPECT: FAILED ==="));
	return 4;
}
