// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#include "IsrionRagdollComponent.h"
#include "IsrionRagdollProfile.h"
#include "IsrionRagdollModule.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "PhysicsEngine/PhysicalAnimationComponent.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/BodyInstance.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Engine/World.h"

namespace IsrionRagdollLocals
{
	static const TArray<FName>& GetTrackedVelocityBones()
	{
		static const TArray<FName> Bones = {
			TEXT("pelvis"), TEXT("spine_01"), TEXT("spine_03"), TEXT("spine_05"), TEXT("head"),
			TEXT("upperarm_l"), TEXT("lowerarm_l"), TEXT("hand_l"),
			TEXT("upperarm_r"), TEXT("lowerarm_r"), TEXT("hand_r"),
			TEXT("thigh_l"), TEXT("calf_l"), TEXT("foot_l"),
			TEXT("thigh_r"), TEXT("calf_r"), TEXT("foot_r")
		};
		return Bones;
	}
}

UIsrionRagdollComponent::UIsrionRagdollComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

const UIsrionRagdollProfile* UIsrionRagdollComponent::GetEffectiveProfile() const
{
	return Profile ? Profile.Get() : GetDefault<UIsrionRagdollProfile>();
}

void UIsrionRagdollComponent::BeginPlay()
{
	Super::BeginPlay();
	if (bAutoDiscoverComponents)
	{
		ResolveReferences();
	}
}

void UIsrionRagdollComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (PhysicalAnimComp && PhysicalAnimComp->IsRegistered())
	{
		PhysicalAnimComp->SetSkeletalMeshComponent(nullptr);
	}
	Super::EndPlay(EndPlayReason);
}

void UIsrionRagdollComponent::ResolveReferences()
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	if (ACharacter* Char = Cast<ACharacter>(Owner))
	{
		if (!TargetMesh)
		{
			TargetMesh = Char->GetMesh();
		}
		CachedCapsule = Char->GetCapsuleComponent();
		CachedMovement = Char->GetCharacterMovement();
	}
	else
	{
		if (!TargetMesh)
		{
			TargetMesh = Owner->FindComponentByClass<USkeletalMeshComponent>();
		}
		if (!CachedCapsule)
		{
			CachedCapsule = Owner->FindComponentByClass<UCapsuleComponent>();
		}
		if (!CachedMovement)
		{
			CachedMovement = Owner->FindComponentByClass<UCharacterMovementComponent>();
		}
	}

	if (TargetMesh)
	{
		if (!bHasSavedTransforms)
		{
			SavedMeshRelativeTransform = TargetMesh->GetRelativeTransform();
			SavedMeshCollisionProfile = TargetMesh->GetCollisionProfileName();
			SavedMeshCollisionEnabled = TargetMesh->GetCollisionEnabled();
			if (CachedCapsule)
			{
				SavedCapsuleCollisionEnabled = CachedCapsule->GetCollisionEnabled();
			}
			bHasSavedTransforms = true;
		}

		if (GetEffectiveProfile()->bSyncAttachedHairMeshes)
		{
			TArray<USceneComponent*> ChildComps;
			TargetMesh->GetChildrenComponents(true, ChildComps);
			for (USceneComponent* Child : ChildComps)
			{
				if (USkeletalMeshComponent* ChildSK = Cast<USkeletalMeshComponent>(Child))
				{
					if (ChildSK != TargetMesh && !AttachedFollowerMeshes.Contains(ChildSK))
					{
						AttachedFollowerMeshes.Add(ChildSK);
					}
				}
			}
		}
	}
}

void UIsrionRagdollComponent::EnsurePhysicalAnimationComponent()
{
	AActor* Owner = GetOwner();
	if (!Owner || !TargetMesh)
	{
		return;
	}

	if (!PhysicalAnimComp)
	{
		PhysicalAnimComp = Owner->FindComponentByClass<UPhysicalAnimationComponent>();
	}
	if (!PhysicalAnimComp)
	{
		PhysicalAnimComp = NewObject<UPhysicalAnimationComponent>(Owner, TEXT("IsrionPhysicalAnimation"));
		if (PhysicalAnimComp)
		{
			Owner->AddInstanceComponent(PhysicalAnimComp);
			PhysicalAnimComp->RegisterComponent();
		}
	}
	if (PhysicalAnimComp && PhysicalAnimComp->GetSkeletalMesh() != TargetMesh)
	{
		PhysicalAnimComp->SetSkeletalMeshComponent(TargetMesh);
	}
}

void UIsrionRagdollComponent::SetState(EIsrionRagdollState NewState)
{
	if (State != NewState)
	{
		State = NewState;
		StateElapsed = 0.0f;
		OnStateChanged.Broadcast(State);
	}
}

bool UIsrionRagdollComponent::IsRagdollActive() const
{
	return State == EIsrionRagdollState::BlendingIn
		|| State == EIsrionRagdollState::ActiveCollapse
		|| State == EIsrionRagdollState::FullRagdoll
		|| State == EIsrionRagdollState::Sleeping
		|| State == EIsrionRagdollState::Frozen
		|| State == EIsrionRagdollState::GettingUp;
}

FVector UIsrionRagdollComponent::GetPelvisWorldLocation() const
{
	if (!TargetMesh)
	{
		return GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
	}
	const FName PelvisName = GetEffectiveProfile()->PelvisBoneName;
	if (TargetMesh->GetBoneIndex(PelvisName) != INDEX_NONE)
	{
		return TargetMesh->GetBoneLocation(PelvisName, EBoneSpaces::WorldSpace);
	}
	return TargetMesh->GetComponentLocation();
}

bool UIsrionRagdollComponent::IsFaceUp() const
{
	if (!TargetMesh)
	{
		return true;
	}
	const UIsrionRagdollProfile* Prof = GetEffectiveProfile();
	const int32 PelvisIdx = TargetMesh->GetBoneIndex(Prof->PelvisBoneName);
	if (PelvisIdx == INDEX_NONE)
	{
		return true;
	}

	const FTransform PelvisTM = TargetMesh->GetBoneTransform(PelvisIdx, FTransform::Identity);
	FVector LocalFwd = FVector::YAxisVector;
	switch (Prof->PelvisForwardLocalAxis)
	{
	case EAxis::X: LocalFwd = FVector::XAxisVector; break;
	case EAxis::Y: LocalFwd = FVector::YAxisVector; break;
	case EAxis::Z: LocalFwd = FVector::ZAxisVector; break;
	default: break;
	}
	if (Prof->bInvertPelvisForwardAxis)
	{
		LocalFwd = -LocalFwd;
	}

	const FVector WorldFront = PelvisTM.TransformVectorNoScale(LocalFwd).GetSafeNormal();
	return WorldFront.Z >= 0.0f;
}

void UIsrionRagdollComponent::SamplePreRagdollVelocities(float DeltaTime)
{
	if (!TargetMesh || DeltaTime <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	const float InvDt = 1.0f / FMath::Max(DeltaTime, 0.001f);
	for (const FName& BoneName : IsrionRagdollLocals::GetTrackedVelocityBones())
	{
		if (TargetMesh->GetBoneIndex(BoneName) == INDEX_NONE)
		{
			continue;
		}
		const FVector CurPos = TargetMesh->GetBoneLocation(BoneName, EBoneSpaces::WorldSpace);
		if (bHasPrevBoneSample)
		{
			if (const FVector* PrevPos = PrevBoneWorldPositions.Find(BoneName))
			{
				const FVector Vel = (CurPos - *PrevPos) * InvDt;
				EstimatedBoneVelocities.Add(BoneName, Vel);
			}
		}
		PrevBoneWorldPositions.Add(BoneName, CurPos);
	}
	bHasPrevBoneSample = true;
}

void UIsrionRagdollComponent::ApplyInheritedVelocities()
{
	if (!TargetMesh)
	{
		return;
	}
	const UIsrionRagdollProfile* Prof = GetEffectiveProfile();
	if (!Prof->bInheritAnimationVelocity || Prof->VelocityInheritanceScale <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	const FVector FallbackOwnerVel = GetOwner() ? GetOwner()->GetVelocity() : FVector::ZeroVector;
	for (const FName& BoneName : IsrionRagdollLocals::GetTrackedVelocityBones())
	{
		FBodyInstance* BI = TargetMesh->GetBodyInstance(BoneName);
		if (!BI || !BI->IsInstanceSimulatingPhysics())
		{
			continue;
		}
		FVector Vel = EstimatedBoneVelocities.Contains(BoneName) ? EstimatedBoneVelocities[BoneName] : FallbackOwnerVel;
		Vel *= Prof->VelocityInheritanceScale;
		if (Vel.SizeSquared() > FMath::Square(Prof->MaxInheritedSpeedCmPerSec))
		{
			Vel = Vel.GetSafeNormal() * Prof->MaxInheritedSpeedCmPerSec;
		}
		if (!Vel.ContainsNaN() && Vel.SizeSquared() > 1.0f)
		{
			BI->SetLinearVelocity(Vel, false);
		}
	}
}

void UIsrionRagdollComponent::EnterRagdoll(FVector InitialImpulse, FVector HitLocation, FName HitBone)
{
	ResolveReferences();
	if (!TargetMesh)
	{
		UE_LOG(LogIsrionRagdoll, Warning, TEXT("[IsrionRagdoll] EnterRagdoll failed: TargetMesh is null"));
		return;
	}

	const UIsrionRagdollProfile* Prof = GetEffectiveProfile();
	if (TargetMesh->GetBoneIndex(Prof->PelvisBoneName) == INDEX_NONE)
	{
		UE_LOG(LogIsrionRagdoll, Warning, TEXT("[IsrionRagdoll] Pelvis bone '%s' not found on '%s'"),
			*Prof->PelvisBoneName.ToString(), *TargetMesh->GetName());
		return;
	}

	// Cancel any pending GetUp montage
	if (UAnimInstance* AnimInst = TargetMesh->GetAnimInstance())
	{
		if (ActiveGetUpMontage.IsValid())
		{
			AnimInst->Montage_Stop(0.1f, ActiveGetUpMontage.Get());
			ActiveGetUpMontage.Reset();
		}
	}

	// Disable movement & capsule collision so ragdoll doesn't fight the capsule
	if (CachedMovement)
	{
		CachedMovement->StopMovementImmediately();
		CachedMovement->DisableMovement();
		CachedMovement->SetComponentTickEnabled(false);
	}
	if (CachedCapsule)
	{
		CachedCapsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	// Enable Ragdoll collision & simulation strictly BELOW Pelvis (root NEVER simulated!)
	TargetMesh->SetCollisionProfileName(Prof->RagdollCollisionProfileName, true);
	TargetMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	TargetMesh->SetAllBodiesBelowSimulatePhysics(Prof->PelvisBoneName, true, true);
	TargetMesh->WakeAllRigidBodies();

	// Stabilize Chaos Cloth on sudden collapse
	if (Prof->bStabilizeChaosClothOnImpact)
	{
		if (!bHasSavedClothScale)
		{
			SavedClothMaxDistanceScale = TargetMesh->ClothMaxDistanceScale;
			bHasSavedClothScale = true;
		}
		TargetMesh->ClothMaxDistanceScale = FMath::Clamp(SavedClothMaxDistanceScale * Prof->RagdollClothMaxDistanceScale, 0.1f, 1.5f);
	}

	// Keep attached follower meshes (e.g. HairCards) simulating RBAN cleanly
	if (Prof->bSyncAttachedHairMeshes)
	{
		for (USkeletalMeshComponent* Follower : AttachedFollowerMeshes)
		{
			if (Follower)
			{
				Follower->SetComponentTickEnabled(true);
				Follower->bPauseAnims = false;
			}
		}
	}

	ApplyInheritedVelocities();

	const float StartBlend = (Prof->BlendInDuration <= KINDA_SMALL_NUMBER) ? 1.0f : 0.15f;
	TargetMesh->SetAllBodiesBelowPhysicsBlendWeight(Prof->PelvisBoneName, StartBlend, false, true);

	if (Prof->bUseActiveCollapse)
	{
		EnsurePhysicalAnimationComponent();
		if (PhysicalAnimComp)
		{
			FPhysicalAnimationData PhysData;
			PhysData.bIsLocalSimulation = true;
			PhysData.OrientationStrength = Prof->ActiveOrientationStrength;
			PhysData.AngularVelocityStrength = Prof->ActiveAngularVelocityStrength;
			PhysData.MaxAngularForce = Prof->ActiveMaxAngularForce;
			PhysicalAnimComp->ApplyPhysicalAnimationSettingsBelow(Prof->PelvisBoneName, PhysData, true);
			PhysicalAnimComp->SetStrengthMultiplyer(1.0f);
		}
	}

	SleepAccumulatedTime = 0.0f;
	SetState(Prof->BlendInDuration > KINDA_SMALL_NUMBER
		? EIsrionRagdollState::BlendingIn
		: (Prof->bUseActiveCollapse ? EIsrionRagdollState::ActiveCollapse : EIsrionRagdollState::FullRagdoll));

	if (!InitialImpulse.IsNearlyZero())
	{
		ApplyRagdollImpulse(InitialImpulse, HitLocation, HitBone);
	}
}

void UIsrionRagdollComponent::ApplyRagdollImpulse(FVector Impulse, FVector HitLocation, FName HitBone, float RadiusCm)
{
	if (!TargetMesh || Impulse.IsNearlyZero() || Impulse.ContainsNaN())
	{
		return;
	}

	const UIsrionRagdollProfile* Prof = GetEffectiveProfile();
	if (State == EIsrionRagdollState::Sleeping || State == EIsrionRagdollState::Frozen)
	{
		WakeRagdoll();
	}

	const float EffectiveRadius = (RadiusCm > 0.0f) ? RadiusCm : Prof->HitFalloffRadiusCm;
	FName TargetBone = HitBone;
	if (TargetBone == NAME_None && !HitLocation.IsZero())
	{
		FVector ClosestLoc;
		TargetBone = TargetMesh->FindClosestBone(HitLocation, &ClosestLoc);
	}
	if (TargetBone == NAME_None || TargetBone == Prof->RootBoneName)
	{
		TargetBone = Prof->PelvisBoneName;
	}

	const FVector Origin = !HitLocation.IsZero()
		? HitLocation
		: TargetMesh->GetBoneLocation(TargetBone, EBoneSpaces::WorldSpace);

	auto ApplyCappedImpulseToBody = [&](FName BoneName, const FVector& ScaledImpulse)
	{
		FBodyInstance* BI = TargetMesh->GetBodyInstance(BoneName);
		if (!BI || !BI->IsInstanceSimulatingPhysics())
		{
			return;
		}
		const float Mass = FMath::Max(0.5f, BI->GetBodyMass());
		const FVector DeltaV = ScaledImpulse / Mass;
		FVector ClampedImpulse = ScaledImpulse;
		if (DeltaV.Size() > Prof->MaxImpulseVelocityCmPerSec)
		{
			ClampedImpulse = DeltaV.GetSafeNormal() * Prof->MaxImpulseVelocityCmPerSec * Mass;
		}
		if (!ClampedImpulse.ContainsNaN())
		{
			BI->AddImpulse(ClampedImpulse, false);
		}
	};

	// Primary hit bone gets 100% (or distributed radially across nearby bodies)
	bool bAppliedAny = false;
	for (const FName& BoneName : IsrionRagdollLocals::GetTrackedVelocityBones())
	{
		if (TargetMesh->GetBoneIndex(BoneName) == INDEX_NONE)
		{
			continue;
		}
		const FVector BonePos = TargetMesh->GetBoneLocation(BoneName, EBoneSpaces::WorldSpace);
		const float Dist = FVector::Dist(BonePos, Origin);
		if (BoneName == TargetBone || Dist <= EffectiveRadius)
		{
			const float Falloff = (BoneName == TargetBone) ? 1.0f : FMath::Clamp(1.0f - (Dist / FMath::Max(1.0f, EffectiveRadius)), 0.15f, 1.0f);
			ApplyCappedImpulseToBody(BoneName, Impulse * Falloff);
			bAppliedAny = true;
		}
	}

	if (!bAppliedAny)
	{
		ApplyCappedImpulseToBody(TargetBone, Impulse);
	}
}

void UIsrionRagdollComponent::TriggerHitReaction(FName HitBone, FVector HitImpulse, float Intensity)
{
	ResolveReferences();
	if (!TargetMesh || IsRagdollActive())
	{
		if (IsRagdollActive())
		{
			ApplyRagdollImpulse(HitImpulse, FVector::ZeroVector, HitBone);
		}
		return;
	}

	const UIsrionRagdollProfile* Prof = GetEffectiveProfile();
	FName ReactionBone = HitBone;
	if (ReactionBone == NAME_None || ReactionBone == Prof->RootBoneName || TargetMesh->GetBoneIndex(ReactionBone) == INDEX_NONE)
	{
		ReactionBone = TEXT("spine_03");
		if (TargetMesh->GetBoneIndex(ReactionBone) == INDEX_NONE)
		{
			ReactionBone = Prof->PelvisBoneName;
		}
	}
	if (TargetMesh->GetBoneIndex(ReactionBone) == INDEX_NONE)
	{
		return;
	}

	// For hit reactions on living characters, keep pelvis/legs animated and simulate from spine/limb bone
	if (ReactionBone == Prof->PelvisBoneName && TargetMesh->GetBoneIndex(TEXT("spine_01")) != INDEX_NONE)
	{
		ReactionBone = TEXT("spine_01");
	}

	HitReactionRootBone = ReactionBone;
	ActiveHitIntensity = FMath::Clamp(Intensity, 0.1f, 1.5f);

	EnsurePhysicalAnimationComponent();
	if (PhysicalAnimComp)
	{
		FPhysicalAnimationData PhysData;
		PhysData.bIsLocalSimulation = true;
		PhysData.OrientationStrength = Prof->HitReactionOrientationStrength;
		PhysData.AngularVelocityStrength = Prof->HitReactionAngularVelocityStrength;
		PhysData.MaxAngularForce = Prof->ActiveMaxAngularForce * 1.5f;
		PhysicalAnimComp->ApplyPhysicalAnimationSettingsBelow(HitReactionRootBone, PhysData, true);
		PhysicalAnimComp->SetStrengthMultiplyer(1.0f);
	}

	TargetMesh->SetAllBodiesBelowSimulatePhysics(HitReactionRootBone, true, true);
	TargetMesh->SetAllBodiesBelowPhysicsBlendWeight(HitReactionRootBone, FMath::Clamp(Prof->HitReactionBlendWeight * ActiveHitIntensity, 0.05f, 0.95f), false, true);

	if (!HitImpulse.IsNearlyZero())
	{
		ApplyRagdollImpulse(HitImpulse, FVector::ZeroVector, HitBone);
	}

	SetState(EIsrionRagdollState::HitReaction);
}

bool UIsrionRagdollComponent::TriggerGetUp(bool& bOutFaceUp)
{
	ResolveReferences();
	if (!TargetMesh || !IsRagdollActive() || State == EIsrionRagdollState::GettingUp)
	{
		bOutFaceUp = true;
		return false;
	}

	const UIsrionRagdollProfile* Prof = GetEffectiveProfile();
	bOutFaceUp = IsFaceUp();

	// Wake if frozen/sleeping
	if (State == EIsrionRagdollState::Frozen)
	{
		TargetMesh->bPauseAnims = false;
		TargetMesh->SetComponentTickEnabled(true);
	}
	TargetMesh->WakeAllRigidBodies();

	// Snap actor/capsule safely to pelvis + ground trace before restoring capsule
	const FVector PelvisLoc = GetPelvisWorldLocation();
	AActor* Owner = GetOwner();
	if (Owner && CachedCapsule)
	{
		FVector TargetActorLoc = PelvisLoc;
		FHitResult GroundHit;
		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(IsrionRagdollGetUpTrace), false, Owner);
		if (GetWorld() && GetWorld()->LineTraceSingleByChannel(
			GroundHit,
			PelvisLoc + FVector(0.0f, 0.0f, 25.0f),
			PelvisLoc - FVector(0.0f, 0.0f, Prof->GroundTraceDistanceCm),
			ECC_Visibility,
			QueryParams))
		{
			TargetActorLoc.Z = GroundHit.ImpactPoint.Z + CachedCapsule->GetScaledCapsuleHalfHeight();
		}

		// Preserve facing direction from pelvis/head alignment
		FRotator TargetRot = Owner->GetActorRotation();
		if (TargetMesh->GetBoneIndex(Prof->HeadBoneName) != INDEX_NONE)
		{
			const FVector HeadLoc = TargetMesh->GetBoneLocation(Prof->HeadBoneName, EBoneSpaces::WorldSpace);
			FVector BodyAxis = bOutFaceUp ? (PelvisLoc - HeadLoc) : (HeadLoc - PelvisLoc);
			BodyAxis.Z = 0.0f;
			if (BodyAxis.Normalize())
			{
				TargetRot = BodyAxis.Rotation();
			}
		}

		Owner->SetActorLocationAndRotation(TargetActorLoc, TargetRot, false, nullptr, ETeleportType::TeleportPhysics);
	}

	// Capture exact ragdoll pose snapshot for AnimBP PoseSnapshot node
	if (UAnimInstance* AnimInst = TargetMesh->GetAnimInstance())
	{
		AnimInst->SavePoseSnapshot(Prof->GetUpPoseSnapshotName);
	}

	// Turn off full-body physics simulation and restore relative transform / collision
	TargetMesh->SetAllBodiesBelowSimulatePhysics(Prof->PelvisBoneName, false, true);
	RestoreSavedMeshTransformAndCollision();

	if (PhysicalAnimComp)
	{
		PhysicalAnimComp->SetStrengthMultiplyer(0.0f);
	}

	if (CachedMovement)
	{
		CachedMovement->SetComponentTickEnabled(true);
		CachedMovement->SetMovementMode(MOVE_Walking);
	}

	OnGetUpStarted.Broadcast(bOutFaceUp);

	UAnimMontage* ChosenMontage = bOutFaceUp ? Prof->GetUpFromBackMontage.Get() : Prof->GetUpFromFrontMontage.Get();
	if (ChosenMontage)
	{
		if (UAnimInstance* AnimInst = TargetMesh->GetAnimInstance())
		{
			TargetMesh->SetAllBodiesBelowPhysicsBlendWeight(Prof->PelvisBoneName, 1.0f, false, true);
			ActiveGetUpMontage = ChosenMontage;
			AnimInst->Montage_Play(ChosenMontage, 1.0f);
			FOnMontageEnded EndDelegate;
			EndDelegate.BindUObject(this, &UIsrionRagdollComponent::OnGetUpMontageEnded);
			AnimInst->Montage_SetEndDelegate(EndDelegate, ChosenMontage);
			SetState(EIsrionRagdollState::GettingUp);
			return true;
		}
	}

	// No montage configured: still smoothly blend physics weight out over GetUpBlendOutDuration
	TargetMesh->SetAllBodiesBelowPhysicsBlendWeight(Prof->PelvisBoneName, 1.0f, false, true);
	SetState(EIsrionRagdollState::GettingUp);
	return true;
}

void UIsrionRagdollComponent::OnGetUpMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (State == EIsrionRagdollState::GettingUp)
	{
		const UIsrionRagdollProfile* Prof = GetEffectiveProfile();
		if (TargetMesh)
		{
			TargetMesh->SetAllBodiesBelowPhysicsBlendWeight(Prof->PelvisBoneName, 0.0f, false, true);
		}
		ActiveGetUpMontage.Reset();
		SetState(EIsrionRagdollState::Inactive);
		OnGetUpFinished.Broadcast(IsFaceUp());
	}
}

void UIsrionRagdollComponent::WakeRagdoll()
{
	if (!TargetMesh)
	{
		return;
	}
	if (State == EIsrionRagdollState::Frozen)
	{
		TargetMesh->bPauseAnims = false;
		TargetMesh->SetComponentTickEnabled(true);
		const UIsrionRagdollProfile* Prof = GetEffectiveProfile();
		TargetMesh->SetAllBodiesBelowSimulatePhysics(Prof->PelvisBoneName, true, true);
	}
	TargetMesh->WakeAllRigidBodies();
	SleepAccumulatedTime = 0.0f;
	if (State == EIsrionRagdollState::Sleeping || State == EIsrionRagdollState::Frozen)
	{
		SetState(EIsrionRagdollState::FullRagdoll);
	}
}

void UIsrionRagdollComponent::ForceSleepRagdoll()
{
	if (!TargetMesh || !IsRagdollActive())
	{
		return;
	}
	const UIsrionRagdollProfile* Prof = GetEffectiveProfile();
	TargetMesh->PutAllRigidBodiesToSleep();
	if (Prof->bFreezePoseOnSleep)
	{
		TargetMesh->SetAllBodiesBelowSimulatePhysics(Prof->PelvisBoneName, false, true);
		TargetMesh->bPauseAnims = true;
		SetState(EIsrionRagdollState::Frozen);
	}
	else
	{
		SetState(EIsrionRagdollState::Sleeping);
	}
	OnStateChanged.Broadcast(State);
}

void UIsrionRagdollComponent::ResetToAnimated()
{
	ResolveReferences();
	if (!TargetMesh)
	{
		SetState(EIsrionRagdollState::Inactive);
		return;
	}
	const UIsrionRagdollProfile* Prof = GetEffectiveProfile();

	TargetMesh->bPauseAnims = false;
	TargetMesh->SetComponentTickEnabled(true);
	TargetMesh->SetAllBodiesSimulatePhysics(false);
	TargetMesh->SetAllBodiesPhysicsBlendWeight(0.0f, false);
	if (PhysicalAnimComp)
	{
		PhysicalAnimComp->SetStrengthMultiplyer(0.0f);
	}
	RestoreSavedMeshTransformAndCollision();

	if (CachedMovement)
	{
		CachedMovement->SetComponentTickEnabled(true);
		CachedMovement->SetMovementMode(MOVE_Walking);
	}

	ActiveGetUpMontage.Reset();
	SleepAccumulatedTime = 0.0f;
	SetState(EIsrionRagdollState::Inactive);
}

void UIsrionRagdollComponent::RestoreSavedMeshTransformAndCollision()
{
	if (!TargetMesh)
	{
		return;
	}
	if (bHasSavedTransforms)
	{
		TargetMesh->SetRelativeTransform(SavedMeshRelativeTransform, false, nullptr, ETeleportType::TeleportPhysics);
		TargetMesh->SetCollisionProfileName(SavedMeshCollisionProfile, true);
		TargetMesh->SetCollisionEnabled(SavedMeshCollisionEnabled);
		if (CachedCapsule)
		{
			CachedCapsule->SetCollisionEnabled(SavedCapsuleCollisionEnabled);
		}
	}
	if (bHasSavedClothScale)
	{
		TargetMesh->ClothMaxDistanceScale = SavedClothMaxDistanceScale;
	}
}

void UIsrionRagdollComponent::UpdateActorFollowPelvis(float DeltaTime)
{
	AActor* Owner = GetOwner();
	if (!Owner || !TargetMesh || !CachedCapsule)
	{
		return;
	}
	// Keep actor/capsule loosely aligned with pelvis XZ without overwriting world-simulated skeletal mesh position
	const FVector PelvisLoc = GetPelvisWorldLocation();
	const FVector MeshWorldLoc = TargetMesh->GetComponentLocation();
	const FQuat MeshWorldQuat = TargetMesh->GetComponentQuat();

	FVector NewActorLoc = Owner->GetActorLocation();
	NewActorLoc.X = PelvisLoc.X;
	NewActorLoc.Y = PelvisLoc.Y;
	NewActorLoc.Z = PelvisLoc.Z;
	Owner->SetActorLocation(NewActorLoc, false, nullptr, ETeleportType::None);
	TargetMesh->SetWorldLocationAndRotation(MeshWorldLoc, MeshWorldQuat, false, nullptr, ETeleportType::TeleportPhysics);
}

void UIsrionRagdollComponent::UpdateAutoSleep(float DeltaTime)
{
	const UIsrionRagdollProfile* Prof = GetEffectiveProfile();
	if (!Prof->bEnableAutoSleep || !TargetMesh)
	{
		return;
	}

	static const FName SleepCheckBones[] = {
		TEXT("pelvis"), TEXT("spine_03"), TEXT("head"),
		TEXT("hand_l"), TEXT("hand_r"), TEXT("foot_l"), TEXT("foot_r")
	};

	const float LinThreshSq = FMath::Square(Prof->SleepLinearThresholdCmPerSec);
	const float AngThreshRadSq = FMath::Square(FMath::DegreesToRadians(Prof->SleepAngularThresholdDegPerSec));
	bool bAllCalm = true;

	for (const FName& BoneName : SleepCheckBones)
	{
		if (FBodyInstance* BI = TargetMesh->GetBodyInstance(BoneName))
		{
			if (!BI->IsInstanceSimulatingPhysics())
			{
				continue;
			}
			const FVector LinVel = BI->GetUnrealWorldVelocity();
			const FVector AngVel = BI->GetUnrealWorldAngularVelocityInRadians();
			if (LinVel.SizeSquared() > LinThreshSq || AngVel.SizeSquared() > AngThreshRadSq)
			{
				bAllCalm = false;
				break;
			}
		}
	}

	if (bAllCalm)
	{
		SleepAccumulatedTime += DeltaTime;
		if (SleepAccumulatedTime >= Prof->SleepConfirmDuration)
		{
			ForceSleepRagdoll();
		}
	}
	else
	{
		SleepAccumulatedTime = 0.0f;
	}
}

void UIsrionRagdollComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!TargetMesh)
	{
		return;
	}

	const UIsrionRagdollProfile* Prof = GetEffectiveProfile();
	StateElapsed += DeltaTime;

	switch (State)
	{
	case EIsrionRagdollState::Inactive:
		SamplePreRagdollVelocities(DeltaTime);
		break;

	case EIsrionRagdollState::BlendingIn:
	{
		const float Alpha = FMath::Clamp(StateElapsed / FMath::Max(0.01f, Prof->BlendInDuration), 0.15f, 1.0f);
		TargetMesh->SetAllBodiesBelowPhysicsBlendWeight(Prof->PelvisBoneName, Alpha, false, true);
		if (Alpha >= 1.0f - KINDA_SMALL_NUMBER)
		{
			TargetMesh->SetAllBodiesBelowPhysicsBlendWeight(Prof->PelvisBoneName, 1.0f, false, true);
			SetState(Prof->bUseActiveCollapse ? EIsrionRagdollState::ActiveCollapse : EIsrionRagdollState::FullRagdoll);
		}
		break;
	}

	case EIsrionRagdollState::ActiveCollapse:
	{
		const float DecayT = FMath::Clamp(StateElapsed / FMath::Max(0.05f, Prof->ActiveCollapseDuration), 0.0f, 1.0f);
		const float StrengthAlpha = FMath::InterpEaseOut(1.0f, 0.0f, DecayT, 2.0f);
		if (PhysicalAnimComp)
		{
			PhysicalAnimComp->SetStrengthMultiplyer(StrengthAlpha);
		}
		if (DecayT >= 1.0f - KINDA_SMALL_NUMBER)
		{
			if (PhysicalAnimComp)
			{
				PhysicalAnimComp->SetStrengthMultiplyer(0.0f);
			}
			if (bHasSavedClothScale && Prof->bStabilizeChaosClothOnImpact)
			{
				TargetMesh->ClothMaxDistanceScale = SavedClothMaxDistanceScale;
			}
			SetState(EIsrionRagdollState::FullRagdoll);
		}
		break;
	}

	case EIsrionRagdollState::FullRagdoll:
		UpdateAutoSleep(DeltaTime);
		break;

	case EIsrionRagdollState::HitReaction:
	{
		const float Hold = Prof->HitReactionHoldDuration;
		const float Recov = FMath::Max(0.05f, Prof->HitReactionRecoveryDuration);
		if (StateElapsed <= Hold)
		{
			const float W = FMath::Clamp(Prof->HitReactionBlendWeight * ActiveHitIntensity, 0.05f, 0.95f);
			TargetMesh->SetAllBodiesBelowPhysicsBlendWeight(HitReactionRootBone, W, false, true);
		}
		else
		{
			const float T = FMath::Clamp((StateElapsed - Hold) / Recov, 0.0f, 1.0f);
			const float StartW = FMath::Clamp(Prof->HitReactionBlendWeight * ActiveHitIntensity, 0.05f, 0.95f);
			const float W = FMath::Lerp(StartW, 0.0f, T);
			TargetMesh->SetAllBodiesBelowPhysicsBlendWeight(HitReactionRootBone, W, false, true);
			if (T >= 1.0f - KINDA_SMALL_NUMBER)
			{
				TargetMesh->SetAllBodiesBelowSimulatePhysics(HitReactionRootBone, false, true);
				TargetMesh->SetAllBodiesBelowPhysicsBlendWeight(HitReactionRootBone, 0.0f, false, true);
				if (PhysicalAnimComp)
				{
					PhysicalAnimComp->SetStrengthMultiplyer(0.0f);
				}
				SetState(EIsrionRagdollState::Inactive);
			}
		}
		break;
	}

	case EIsrionRagdollState::GettingUp:
	{
		const float T = FMath::Clamp(StateElapsed / FMath::Max(0.05f, Prof->GetUpBlendOutDuration), 0.0f, 1.0f);
		TargetMesh->SetAllBodiesBelowPhysicsBlendWeight(Prof->PelvisBoneName, 1.0f - T, false, true);
		if (T >= 1.0f - KINDA_SMALL_NUMBER && !ActiveGetUpMontage.IsValid())
		{
			TargetMesh->SetAllBodiesBelowPhysicsBlendWeight(Prof->PelvisBoneName, 0.0f, false, true);
			SetState(EIsrionRagdollState::Inactive);
			OnGetUpFinished.Broadcast(IsFaceUp());
		}
		break;
	}

	case EIsrionRagdollState::Sleeping:
	case EIsrionRagdollState::Frozen:
	default:
		break;
	}
}
