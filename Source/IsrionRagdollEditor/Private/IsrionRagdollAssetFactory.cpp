// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#include "IsrionRagdollAssetFactory.h"
#include "IsrionRagdollProfile.h"
#include "IsrionRagdollModule.h"
#include "Engine/SkeletalMesh.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "PhysicsEngine/PhysicsConstraintTemplate.h"
#include "PhysicsEngine/BodyInstance.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"

namespace IsrionRagdollFactoryHelpers
{
	static bool SavePackageToDisk(UPackage* Package, UObject* Asset)
	{
		if (!Package || !Asset)
		{
			return false;
		}
		Package->MarkPackageDirty();
		FAssetRegistryModule::AssetCreated(Asset);
		const FString FileName = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
		return UPackage::SavePackage(Package, Asset, *FileName, SaveArgs);
	}

	static FString ResolveUniqueAssetName(const FString& PackagePath, const FString& BaseName)
	{
		FString Candidate = BaseName;
		int32 Suffix = 1;
		while (FPackageName::DoesPackageExist(FPaths::Combine(PackagePath, Candidate)))
		{
			Candidate = FString::Printf(TEXT("%s_%d"), *BaseName, Suffix++);
		}
		return Candidate;
	}

	// Anatomical mass fraction of total body mass (normalized across present bones)
	static float GetBoneMassWeight(FName BoneName)
	{
		const FString S = BoneName.ToString().ToLower();
		if (S == TEXT("pelvis"))    return 0.160f;
		if (S == TEXT("spine_01"))  return 0.120f;
		if (S == TEXT("spine_03"))  return 0.140f;
		if (S == TEXT("spine_05"))  return 0.140f;
		if (S == TEXT("head"))      return 0.070f;
		if (S == TEXT("thigh_l") || S == TEXT("thigh_r"))       return 0.085f;
		if (S == TEXT("calf_l")  || S == TEXT("calf_r"))        return 0.045f;
		if (S == TEXT("foot_l")  || S == TEXT("foot_r"))        return 0.015f;
		if (S == TEXT("upperarm_l") || S == TEXT("upperarm_r")) return 0.025f;
		if (S == TEXT("lowerarm_l") || S == TEXT("lowerarm_r")) return 0.015f;
		if (S == TEXT("hand_l")     || S == TEXT("hand_r"))     return 0.005f;
		return 0.010f;
	}
}

bool UIsrionRagdollAssetFactory::IsRBANChainBoneName(FName BoneName)
{
	const FString S = BoneName.ToString();
	return S.StartsWith(TEXT("hair_"), ESearchCase::IgnoreCase)
		|| S.StartsWith(TEXT("prop_"), ESearchCase::IgnoreCase)
		|| S.StartsWith(TEXT("skirt_"), ESearchCase::IgnoreCase)
		|| S.StartsWith(TEXT("cloth_"), ESearchCase::IgnoreCase);
}

UPhysicsAsset* UIsrionRagdollAssetFactory::BuildOrUpgradeRagdollPhysicsAsset(
	USkeletalMesh* TargetSKM,
	UPhysicsAsset* ExistingPA,
	const FIsrionRagdollPhysicsBuildSettings& Settings,
	const FString& TargetPackagePath,
	const FString& TargetAssetName,
	bool bSaveToDisk,
	bool bAssignToSkeletalMesh,
	FString& OutMessage)
{
	if (!TargetSKM)
	{
		OutMessage = TEXT("Не задан целевой SkeletalMesh.");
		return nullptr;
	}

	const FReferenceSkeleton& RefSkel = TargetSKM->GetRefSkeleton();
	const int32 NumBones = RefSkel.GetNum();
	if (NumBones < 5)
	{
		OutMessage = TEXT("Скелет выбранного SkeletalMesh содержит слишком мало костей.");
		return nullptr;
	}

	// Compute component-space reference transforms
	TArray<FTransform> CompPose;
	CompPose.SetNum(NumBones);
	for (int32 i = 0; i < NumBones; ++i)
	{
		const int32 PIdx = RefSkel.GetParentIndex(i);
		CompPose[i] = (PIdx == INDEX_NONE) ? RefSkel.GetRefBonePose()[i] : (RefSkel.GetRefBonePose()[i] * CompPose[PIdx]);
	}

	// Estimate character height from bounds / skeleton
	float CharHeight = TargetSKM->GetBounds().BoxExtent.Z * 2.0f;
	if (CharHeight < 60.0f || CharHeight > 300.0f)
	{
		float MinZ = FLT_MAX, MaxZ = -FLT_MAX;
		for (const FTransform& T : CompPose)
		{
			MinZ = FMath::Min(MinZ, (float)T.GetLocation().Z);
			MaxZ = FMath::Max(MaxZ, (float)T.GetLocation().Z);
		}
		CharHeight = FMath::Clamp((MaxZ - MinZ) * 1.12f, 100.0f, 240.0f);
	}

	// Capture RBAN bodies, constraints, and disabled collision pairs from ExistingPA before modifying/rebuilding
	struct FPreservedRBANBody
	{
		TObjectPtr<USkeletalBodySetup> TemplateBody;
		int32 OldIndex = INDEX_NONE;
		FName BoneName;
	};
	TArray<FPreservedRBANBody> PreservedBodies;
	TArray<TObjectPtr<UPhysicsConstraintTemplate>> PreservedConstraints;
	TArray<TPair<FName, FName>> PreservedDisabledPairs;

	if (Settings.bPreserveRBANBodies && ExistingPA)
	{
		TSet<FName> PreservedBoneSet;
		for (int32 Idx = 0; Idx < ExistingPA->SkeletalBodySetups.Num(); ++Idx)
		{
			USkeletalBodySetup* OldBody = ExistingPA->SkeletalBodySetups[Idx];
			if (!OldBody)
			{
				continue;
			}
			const bool bIsRBAN = (OldBody->PhysicsType == EPhysicsType::PhysType_Simulated) || IsRBANChainBoneName(OldBody->BoneName);
			if (bIsRBAN && RefSkel.FindBoneIndex(OldBody->BoneName) != INDEX_NONE)
			{
				FPreservedRBANBody Entry;
				Entry.TemplateBody = OldBody;
				Entry.OldIndex = Idx;
				Entry.BoneName = OldBody->BoneName;
				PreservedBodies.Add(Entry);
				PreservedBoneSet.Add(OldBody->BoneName);
			}
		}

		for (UPhysicsConstraintTemplate* OldCS : ExistingPA->ConstraintSetup)
		{
			if (!OldCS)
			{
				continue;
			}
			const FName B1 = OldCS->DefaultInstance.ConstraintBone1;
			const FName B2 = OldCS->DefaultInstance.ConstraintBone2;
			if (PreservedBoneSet.Contains(B1) || PreservedBoneSet.Contains(B2))
			{
				PreservedConstraints.Add(OldCS);
			}
		}

		for (const auto& Pair : ExistingPA->CollisionDisableTable)
		{
			if (!Pair.Value)
			{
				continue;
			}
			const int32 A = Pair.Key.Indices[0];
			const int32 B = Pair.Key.Indices[1];
			if (ExistingPA->SkeletalBodySetups.IsValidIndex(A) && ExistingPA->SkeletalBodySetups.IsValidIndex(B)
				&& ExistingPA->SkeletalBodySetups[A] && ExistingPA->SkeletalBodySetups[B])
			{
				const FName NameA = ExistingPA->SkeletalBodySetups[A]->BoneName;
				const FName NameB = ExistingPA->SkeletalBodySetups[B]->BoneName;
				if (PreservedBoneSet.Contains(NameA) || PreservedBoneSet.Contains(NameB))
				{
					PreservedDisabledPairs.Add(TPair<FName, FName>(NameA, NameB));
				}
			}
		}
	}

	// Decide destination PhysicsAsset: create new or overwrite cleanly
	UPhysicsAsset* PhysAsset = nullptr;
	UPackage* PAPackage = nullptr;
	const bool bUpgradeExistingInPlace = (ExistingPA != nullptr && TargetAssetName.IsEmpty());

	if (bUpgradeExistingInPlace)
	{
		PhysAsset = ExistingPA;
		PAPackage = PhysAsset->GetOutermost();
		PhysAsset->Modify();
		PhysAsset->SkeletalBodySetups.Reset();
		PhysAsset->ConstraintSetup.Reset();
		PhysAsset->CollisionDisableTable.Reset();
	}
	else
	{
		const FString EffectivePkgPath = TargetPackagePath.IsEmpty()
			? FPackageName::GetLongPackagePath(TargetSKM->GetOutermost()->GetName())
			: TargetPackagePath;
		const FString RawName = TargetAssetName.IsEmpty()
			? FString::Printf(TEXT("PA_%s_Ragdoll"), *TargetSKM->GetName())
			: TargetAssetName;
		const FString UniqueName = bSaveToDisk
			? IsrionRagdollFactoryHelpers::ResolveUniqueAssetName(EffectivePkgPath, RawName)
			: RawName;

		PAPackage = bSaveToDisk ? CreatePackage(*FPaths::Combine(EffectivePkgPath, UniqueName)) : GetTransientPackage();
		if (!PAPackage)
		{
			OutMessage = TEXT("Не удалось создать пакет для PhysicsAsset.");
			return nullptr;
		}
		const EObjectFlags Flags = bSaveToDisk ? (RF_Public | RF_Standalone) : RF_Transient;
		PhysAsset = NewObject<UPhysicsAsset>(PAPackage, *UniqueName, Flags);
	}

	if (!PhysAsset)
	{
		OutMessage = TEXT("Не удалось создать или открыть PhysicsAsset.");
		return nullptr;
	}
	PhysAsset->SetPreviewMesh(TargetSKM);

	TMap<FName, int32> BoneToBodyIdx;
	TArray<int32> MainBodyIndices;

	auto ResolveBone = [&](std::initializer_list<const TCHAR*> Candidates) -> FName
	{
		for (const TCHAR* C : Candidates)
		{
			FName N(C);
			if (RefSkel.FindBoneIndex(N) != INDEX_NONE)
			{
				return N;
			}
		}
		return NAME_None;
	};

	auto ConfigureBodyInstance = [&](USkeletalBodySetup* Body)
	{
		Body->PhysicsType = EPhysicsType::PhysType_Default; // Default = Kinematic in RBAN + Simulated in Ragdoll
		Body->CollisionReponse = EBodyCollisionResponse::BodyCollision_Enabled;
		Body->DefaultInstance.LinearDamping = Settings.LinearDamping;
		Body->DefaultInstance.AngularDamping = Settings.AngularDamping;
		Body->DefaultInstance.bEnableGravity = true;
		Body->DefaultInstance.SetMaxDepenetrationVelocity(Settings.MaxDepenetrationVelocity);
		Body->DefaultInstance.SetMassOverride(FMath::Max(0.25f, Settings.TotalMassKg * IsrionRagdollFactoryHelpers::GetBoneMassWeight(Body->BoneName)), true);
	};

	auto AddSphereBody = [&](FName BoneName, float Radius, const FVector& LocalCenter = FVector::ZeroVector) -> int32
	{
		if (BoneName == NAME_None || RefSkel.FindBoneIndex(BoneName) == INDEX_NONE)
		{
			return INDEX_NONE;
		}
		if (const int32* ExistingIdx = BoneToBodyIdx.Find(BoneName))
		{
			return *ExistingIdx;
		}

		USkeletalBodySetup* Body = NewObject<USkeletalBodySetup>(PhysAsset, NAME_None, RF_Transactional);
		Body->BoneName = BoneName;
		ConfigureBodyInstance(Body);

		FKSphereElem Sphere;
		Sphere.Center = LocalCenter;
		Sphere.Radius = FMath::Max(1.5f, Radius);
		Body->AggGeom.SphereElems.Add(Sphere);

		const int32 NewIdx = PhysAsset->SkeletalBodySetups.Add(Body);
		BoneToBodyIdx.Add(BoneName, NewIdx);
		MainBodyIndices.Add(NewIdx);
		return NewIdx;
	};

	auto AddCapsuleBody = [&](FName BoneName, FName EndBoneName, float Radius, float StartFrac = 0.0f, float LengthScale = 0.88f) -> int32
	{
		const int32 StartIdx = RefSkel.FindBoneIndex(BoneName);
		const int32 EndIdx = RefSkel.FindBoneIndex(EndBoneName);
		if (StartIdx == INDEX_NONE)
		{
			return INDEX_NONE;
		}
		if (const int32* ExistingIdx = BoneToBodyIdx.Find(BoneName))
		{
			return *ExistingIdx;
		}
		if (EndIdx == INDEX_NONE)
		{
			return AddSphereBody(BoneName, Radius);
		}

		const FVector StartW = FMath::Lerp(CompPose[StartIdx].GetLocation(), CompPose[EndIdx].GetLocation(), StartFrac);
		const FVector EndW = CompPose[EndIdx].GetLocation();
		const FVector LocalA = CompPose[StartIdx].InverseTransformPosition(StartW);
		const FVector LocalB = CompPose[StartIdx].InverseTransformPosition(EndW);
		const float SegLen = (float)FVector::Dist(LocalA, LocalB);
		if (SegLen < 2.0f)
		{
			return AddSphereBody(BoneName, Radius);
		}

		USkeletalBodySetup* Body = NewObject<USkeletalBodySetup>(PhysAsset, NAME_None, RF_Transactional);
		Body->BoneName = BoneName;
		ConfigureBodyInstance(Body);

		FKSphylElem Cap;
		Cap.Center = 0.5f * (LocalA + LocalB);
		Cap.Radius = FMath::Max(1.4f, Radius);
		Cap.Length = FMath::Max(1.0f, SegLen * LengthScale);
		Cap.Rotation = FQuat::FindBetweenNormals(FVector::UpVector, (LocalB - LocalA).GetSafeNormal()).Rotator();
		Body->AggGeom.SphylElems.Add(Cap);

		const int32 NewIdx = PhysAsset->SkeletalBodySetups.Add(Body);
		BoneToBodyIdx.Add(BoneName, NewIdx);
		MainBodyIndices.Add(NewIdx);
		return NewIdx;
	};

	// Resolve standard UE5 Mannequin / IsrionAutoRig bones
	const FName Pelvis   = ResolveBone({ TEXT("pelvis"), TEXT("Hips") });
	const FName Spine01  = ResolveBone({ TEXT("spine_01"), TEXT("Spine") });
	const FName Spine03  = ResolveBone({ TEXT("spine_03"), TEXT("spine_02"), TEXT("Spine1") });
	const FName Spine05  = ResolveBone({ TEXT("spine_05"), TEXT("spine_04"), TEXT("Spine2") });
	const FName Head     = ResolveBone({ TEXT("head"), TEXT("Head") });

	const FName UpperArmL = ResolveBone({ TEXT("upperarm_l"), TEXT("LeftArm") });
	const FName LowerArmL = ResolveBone({ TEXT("lowerarm_l"), TEXT("LeftForeArm") });
	const FName HandL     = ResolveBone({ TEXT("hand_l"), TEXT("LeftHand") });

	const FName UpperArmR = ResolveBone({ TEXT("upperarm_r"), TEXT("RightArm") });
	const FName LowerArmR = ResolveBone({ TEXT("lowerarm_r"), TEXT("RightForeArm") });
	const FName HandR     = ResolveBone({ TEXT("hand_r"), TEXT("RightHand") });

	const FName ThighL = ResolveBone({ TEXT("thigh_l"), TEXT("LeftUpLeg") });
	const FName CalfL  = ResolveBone({ TEXT("calf_l"), TEXT("LeftLeg") });
	const FName FootL  = ResolveBone({ TEXT("foot_l"), TEXT("LeftFoot") });
	const FName BallL  = ResolveBone({ TEXT("ball_l"), TEXT("LeftToeBase") });

	const FName ThighR = ResolveBone({ TEXT("thigh_r"), TEXT("RightUpLeg") });
	const FName CalfR  = ResolveBone({ TEXT("calf_r"), TEXT("RightLeg") });
	const FName FootR  = ResolveBone({ TEXT("foot_r"), TEXT("RightFoot") });
	const FName BallR  = ResolveBone({ TEXT("ball_r"), TEXT("RightToeBase") });

	// 1. Build 17 anatomical body primitives (strictly NOT root!)
	AddSphereBody(Pelvis,  CharHeight * 0.080f);
	AddSphereBody(Spine01, CharHeight * 0.072f);
	AddSphereBody(Spine03, CharHeight * 0.074f);
	AddSphereBody(Spine05, CharHeight * 0.078f);
	AddSphereBody(Head,    CharHeight * 0.064f);

	AddCapsuleBody(UpperArmL, LowerArmL, CharHeight * 0.036f);
	AddCapsuleBody(UpperArmR, LowerArmR, CharHeight * 0.036f);
	AddCapsuleBody(LowerArmL, HandL,     CharHeight * 0.028f);
	AddCapsuleBody(LowerArmR, HandR,     CharHeight * 0.028f);
	AddSphereBody(HandL, CharHeight * 0.026f);
	AddSphereBody(HandR, CharHeight * 0.026f);

	AddCapsuleBody(ThighL, CalfL, CharHeight * 0.055f, 0.05f, 0.90f);
	AddCapsuleBody(ThighR, CalfR, CharHeight * 0.055f, 0.05f, 0.90f);
	AddCapsuleBody(CalfL,  FootL, CharHeight * 0.043f);
	AddCapsuleBody(CalfR,  FootR, CharHeight * 0.043f);
	AddCapsuleBody(FootL,  BallL, CharHeight * 0.028f);
	AddCapsuleBody(FootR,  BallR, CharHeight * 0.028f);

	// Normalize masses so sum of body masses strictly equals Settings.TotalMassKg
	float RawMassSum = 0.0f;
	for (int32 BodyIdx : MainBodyIndices)
	{
		RawMassSum += PhysAsset->SkeletalBodySetups[BodyIdx]->DefaultInstance.GetMassOverride();
	}
	if (RawMassSum > KINDA_SMALL_NUMBER)
	{
		const float MassScale = Settings.TotalMassKg / RawMassSum;
		for (int32 BodyIdx : MainBodyIndices)
		{
			USkeletalBodySetup* B = PhysAsset->SkeletalBodySetups[BodyIdx];
			B->DefaultInstance.SetMassOverride(FMath::Max(0.25f, B->DefaultInstance.GetMassOverride() * MassScale), true);
		}
	}

	// 2. Build 16 anatomical joint constraints with asymmetric flexion cones
	const float JScale = FMath::Clamp(Settings.JointLimitScale, 0.5f, 1.35f);
	auto BoneLoc = [&](FName BName) -> FVector
	{
		const int32 Idx = RefSkel.FindBoneIndex(BName);
		return (Idx != INDEX_NONE) ? CompPose[Idx].GetLocation() : FVector::ZeroVector;
	};

	FVector LeftAxis = (BoneLoc(ThighL) - BoneLoc(ThighR));
	LeftAxis.Z = 0.0;
	if (!LeftAxis.Normalize()) { LeftAxis = FVector(1.0f, 0.0f, 0.0f); }
	FVector FwdAxis = FVector::CrossProduct(FVector::UpVector, LeftAxis).GetSafeNormal();
	if (FootL != NAME_None && BallL != NAME_None && FVector::DotProduct(BoneLoc(BallL) - BoneLoc(FootL), FwdAxis) < 0.0)
	{
		FwdAxis = -FwdAxis;
	}

	auto AddRagdollConstraint = [&](FName ChildBone, FName ParentBone, const FVector& BoneDirW, const FVector& BendDirW,
		float Swing1Deg, float Swing2Deg, float TwistDeg, float MidBendDeg = 0.0f)
	{
		if (ChildBone == NAME_None || ParentBone == NAME_None) { return; }
		const int32 ChildIdx = RefSkel.FindBoneIndex(ChildBone);
		const int32 ParentIdx = RefSkel.FindBoneIndex(ParentBone);
		if (ChildIdx == INDEX_NONE || ParentIdx == INDEX_NONE) { return; }
		if (!BoneToBodyIdx.Contains(ChildBone) || !BoneToBodyIdx.Contains(ParentBone)) { return; }

		FVector PriW = BoneDirW.GetSafeNormal();
		if (PriW.IsNearlyZero()) { PriW = FVector::UpVector; }
		FVector SecW = (BendDirW - PriW * FVector::DotProduct(BendDirW, PriW)).GetSafeNormal();
		if (SecW.IsNearlyZero())
		{
			SecW = (FMath::Abs(PriW.Z) < 0.9f)
				? FVector::CrossProduct(PriW, FVector::UpVector).GetSafeNormal()
				: FVector::CrossProduct(PriW, FVector::ForwardVector).GetSafeNormal();
		}

		const float ScaledMid = MidBendDeg * JScale;
		const float MidRad = FMath::DegreesToRadians(ScaledMid);
		const FVector Pri2W = (PriW * FMath::Cos(MidRad) + SecW * FMath::Sin(MidRad)).GetSafeNormal();
		const FVector Sec2W = (-PriW * FMath::Sin(MidRad) + SecW * FMath::Cos(MidRad)).GetSafeNormal();

		UPhysicsConstraintTemplate* CS = NewObject<UPhysicsConstraintTemplate>(PhysAsset, NAME_None, RF_Transactional);
		FConstraintInstance& CI = CS->DefaultInstance;
		CI.JointName = ChildBone;
		CI.ConstraintBone1 = ChildBone;
		CI.ConstraintBone2 = ParentBone;

		const FTransform RelTM = CompPose[ChildIdx].GetRelativeTransform(CompPose[ParentIdx]);
		CI.Pos1 = FVector::ZeroVector;
		CI.PriAxis1 = CompPose[ChildIdx].InverseTransformVectorNoScale(PriW).GetSafeNormal();
		CI.SecAxis1 = CompPose[ChildIdx].InverseTransformVectorNoScale(SecW).GetSafeNormal();

		CI.Pos2 = RelTM.GetLocation();
		CI.PriAxis2 = CompPose[ParentIdx].InverseTransformVectorNoScale(Pri2W).GetSafeNormal();
		CI.SecAxis2 = CompPose[ParentIdx].InverseTransformVectorNoScale(Sec2W).GetSafeNormal();

		CI.SetLinearXLimit(ELinearConstraintMotion::LCM_Locked, 0.0f);
		CI.SetLinearYLimit(ELinearConstraintMotion::LCM_Locked, 0.0f);
		CI.SetLinearZLimit(ELinearConstraintMotion::LCM_Locked, 0.0f);

		CI.SetAngularSwing1Limit(EAngularConstraintMotion::ACM_Limited, FMath::Clamp(Swing1Deg * JScale, 2.0f, 88.0f));
		CI.SetAngularSwing2Limit(EAngularConstraintMotion::ACM_Limited, FMath::Clamp(Swing2Deg * JScale, 2.0f, 88.0f));
		CI.SetAngularTwistLimit(EAngularConstraintMotion::ACM_Limited, FMath::Clamp(TwistDeg * JScale, 2.0f, 65.0f));

		CI.ProfileInstance.bDisableCollision = true;
		CI.ProfileInstance.bEnableProjection = true;
		CI.ProfileInstance.ProjectionLinearAlpha = Settings.ProjectionLinearAlpha;
		CI.ProfileInstance.ProjectionAngularAlpha = Settings.ProjectionAngularAlpha;
		CI.ProfileInstance.ProjectionLinearTolerance = 1.5f;
		CI.ProfileInstance.ProjectionAngularTolerance = 8.0f;

		CI.ProfileInstance.AngularDrive.AngularDriveMode = EAngularDriveMode::SLERP;
		CI.ProfileInstance.AngularDrive.SlerpDrive.bEnablePositionDrive = false;
		CI.ProfileInstance.AngularDrive.SlerpDrive.bEnableVelocityDrive = true;
		CI.ProfileInstance.AngularDrive.SlerpDrive.Stiffness = 0.0f;
		CI.ProfileInstance.AngularDrive.SlerpDrive.Damping = FMath::Max(1.0f, Settings.AngularDamping * 1.4f);

#if WITH_EDITOR
		CS->SetDefaultProfile(CI);
#endif
		PhysAsset->ConstraintSetup.Add(CS);
	};

	// Spine & Head chain (handles missing intermediate spine bones gracefully)
	FName LastTorso = Pelvis;
	if (Spine01 != NAME_None && BoneToBodyIdx.Contains(Spine01)) { AddRagdollConstraint(Spine01, LastTorso, FVector::UpVector, FwdAxis, 22.0f, 20.0f, 20.0f, 0.0f); LastTorso = Spine01; }
	if (Spine03 != NAME_None && BoneToBodyIdx.Contains(Spine03)) { AddRagdollConstraint(Spine03, LastTorso, FVector::UpVector, FwdAxis, 20.0f, 18.0f, 20.0f, 0.0f); LastTorso = Spine03; }
	if (Spine05 != NAME_None && BoneToBodyIdx.Contains(Spine05)) { AddRagdollConstraint(Spine05, LastTorso, FVector::UpVector, FwdAxis, 20.0f, 18.0f, 20.0f, 0.0f); LastTorso = Spine05; }
	if (Head != NAME_None && BoneToBodyIdx.Contains(Head))       { AddRagdollConstraint(Head,    LastTorso, FVector::UpVector, FwdAxis, 35.0f, 30.0f, 40.0f, 0.0f); }

	// Arms
	const FVector UpArmLDir = (BoneLoc(LowerArmL) - BoneLoc(UpperArmL)).GetSafeNormal();
	const FVector UpArmRDir = (BoneLoc(LowerArmR) - BoneLoc(UpperArmR)).GetSafeNormal();
	const FVector LoArmLDir = (BoneLoc(HandL) - BoneLoc(LowerArmL)).GetSafeNormal();
	const FVector LoArmRDir = (BoneLoc(HandR) - BoneLoc(LowerArmR)).GetSafeNormal();
	AddRagdollConstraint(UpperArmL, LastTorso, UpArmLDir, FwdAxis, 65.0f, 55.0f, 40.0f, 10.0f);
	AddRagdollConstraint(UpperArmR, LastTorso, UpArmRDir, FwdAxis, 65.0f, 55.0f, 40.0f, 10.0f);
	AddRagdollConstraint(LowerArmL, UpperArmL, LoArmLDir, FwdAxis, 62.0f, 10.0f, 25.0f, 58.0f);
	AddRagdollConstraint(LowerArmR, UpperArmR, LoArmRDir, FwdAxis, 62.0f, 10.0f, 25.0f, 58.0f);
	AddRagdollConstraint(HandL,     LowerArmL, LoArmLDir, FwdAxis, 35.0f, 25.0f, 15.0f, 0.0f);
	AddRagdollConstraint(HandR,     LowerArmR, LoArmRDir, FwdAxis, 35.0f, 25.0f, 15.0f, 0.0f);

	// Legs
	const FVector ThighLDir = (BoneLoc(CalfL) - BoneLoc(ThighL)).GetSafeNormal();
	const FVector ThighRDir = (BoneLoc(CalfR) - BoneLoc(ThighR)).GetSafeNormal();
	const FVector CalfLDir  = (BoneLoc(FootL) - BoneLoc(CalfL)).GetSafeNormal();
	const FVector CalfRDir  = (BoneLoc(FootR) - BoneLoc(CalfR)).GetSafeNormal();
	AddRagdollConstraint(ThighL, Pelvis, ThighLDir,  FwdAxis, 58.0f, 35.0f, 25.0f, 22.0f);
	AddRagdollConstraint(ThighR, Pelvis, ThighRDir,  FwdAxis, 58.0f, 35.0f, 25.0f, 22.0f);
	AddRagdollConstraint(CalfL,  ThighL, CalfLDir,  -FwdAxis, 60.0f,  6.0f,  6.0f, 56.0f);
	AddRagdollConstraint(CalfR,  ThighR, CalfRDir,  -FwdAxis, 60.0f,  6.0f,  6.0f, 56.0f);
	AddRagdollConstraint(FootL,  CalfL,  FwdAxis, FVector::UpVector, 28.0f, 15.0f, 10.0f, 0.0f);
	AddRagdollConstraint(FootR,  CalfR,  FwdAxis, FVector::UpVector, 28.0f, 15.0f, 10.0f, 0.0f);

	// 3. Configure main-body CollisionDisableTable (adjacent constrained pairs disabled; non-adjacent enabled if requested)
	if (!Settings.bEnableNonAdjacentSelfCollision)
	{
		for (int32 i = 0; i < MainBodyIndices.Num(); ++i)
		{
			for (int32 j = i + 1; j < MainBodyIndices.Num(); ++j)
			{
				PhysAsset->DisableCollision(MainBodyIndices[i], MainBodyIndices[j]);
			}
		}
	}
	else
	{
		for (UPhysicsConstraintTemplate* CS : PhysAsset->ConstraintSetup)
		{
			if (!CS) { continue; }
			const int32* Idx1 = BoneToBodyIdx.Find(CS->DefaultInstance.ConstraintBone1);
			const int32* Idx2 = BoneToBodyIdx.Find(CS->DefaultInstance.ConstraintBone2);
			if (Idx1 && Idx2 && *Idx1 != *Idx2)
			{
				PhysAsset->DisableCollision(*Idx1, *Idx2);
			}
		}
		// Disable pelvis <-> spine_03 / thighs <-> pelvis neighbors cleanly
		auto DisableByName = [&](FName A, FName B)
		{
			if (const int32* IA = BoneToBodyIdx.Find(A))
			{
				if (const int32* IB = BoneToBodyIdx.Find(B))
				{
					PhysAsset->DisableCollision(*IA, *IB);
				}
			}
		};
		DisableByName(Pelvis, Spine03);
		DisableByName(Spine01, Spine05);
		DisableByName(UpperArmL, Spine03);
		DisableByName(UpperArmR, Spine03);
	}

	// 4. Restore preserved RBAN bodies, constraints, and disabled collision pairs
	int32 PreservedRBANCount = 0;
	for (const FPreservedRBANBody& Entry : PreservedBodies)
	{
		if (!Entry.TemplateBody || BoneToBodyIdx.Contains(Entry.BoneName))
		{
			continue;
		}
		USkeletalBodySetup* ClonedBody = DuplicateObject<USkeletalBodySetup>(Entry.TemplateBody, PhysAsset);
		if (ClonedBody)
		{
			const int32 NewIdx = PhysAsset->SkeletalBodySetups.Add(ClonedBody);
			BoneToBodyIdx.Add(Entry.BoneName, NewIdx);
			++PreservedRBANCount;
		}
	}
	for (UPhysicsConstraintTemplate* OldCS : PreservedConstraints)
	{
		if (!OldCS) { continue; }
		if (BoneToBodyIdx.Contains(OldCS->DefaultInstance.ConstraintBone1)
			&& BoneToBodyIdx.Contains(OldCS->DefaultInstance.ConstraintBone2))
		{
			if (UPhysicsConstraintTemplate* ClonedCS = DuplicateObject<UPhysicsConstraintTemplate>(OldCS, PhysAsset))
			{
				PhysAsset->ConstraintSetup.Add(ClonedCS);
			}
		}
	}
	for (const TPair<FName, FName>& Pair : PreservedDisabledPairs)
	{
		const int32* IA = BoneToBodyIdx.Find(Pair.Key);
		const int32* IB = BoneToBodyIdx.Find(Pair.Value);
		if (IA && IB && *IA != *IB)
		{
			PhysAsset->DisableCollision(*IA, *IB);
		}
	}

	// 5. Optional PhysicalAnimationProfile ("IsrionActive") for Active Collapse & Hit Reactions
#if WITH_EDITOR
	if (Settings.bCreatePhysicalAnimationProfile)
	{
		const FName ProfileName(TEXT("IsrionActive"));
		if (!PhysAsset->PhysicalAnimationProfiles.Contains(ProfileName))
		{
			PhysAsset->PhysicalAnimationProfiles.Add(ProfileName);
		}
		for (int32 BodyIdx : MainBodyIndices)
		{
			USkeletalBodySetup* B = PhysAsset->SkeletalBodySetups[BodyIdx];
			B->AddPhysicalAnimationProfile(ProfileName);
			if (FPhysicalAnimationProfile* PAProf = B->FindPhysicalAnimationProfile(ProfileName))
			{
				PAProf->PhysicalAnimationData.bIsLocalSimulation = true;
				PAProf->PhysicalAnimationData.OrientationStrength = 340.0f;
				PAProf->PhysicalAnimationData.AngularVelocityStrength = 48.0f;
				PAProf->PhysicalAnimationData.MaxAngularForce = 850.0f;
			}
		}
	}
#endif

	PhysAsset->UpdateBodySetupIndexMap();
	PhysAsset->UpdateBoundsBodiesArray();
	PhysAsset->RefreshPhysicsAssetChange();

	if (bAssignToSkeletalMesh)
	{
		TargetSKM->Modify();
		TargetSKM->SetPhysicsAsset(PhysAsset);
		if (bSaveToDisk)
		{
			IsrionRagdollFactoryHelpers::SavePackageToDisk(TargetSKM->GetOutermost(), TargetSKM);
		}
	}

	if (bSaveToDisk)
	{
		IsrionRagdollFactoryHelpers::SavePackageToDisk(PAPackage, PhysAsset);
	}

	OutMessage = FString::Printf(
		TEXT("Готово: тел=%d (RBAN сохранено=%d), констрейнтов=%d, масса=%.1f кг."),
		PhysAsset->SkeletalBodySetups.Num(), PreservedRBANCount, PhysAsset->ConstraintSetup.Num(), Settings.TotalMassKg);
	return PhysAsset;
}

UIsrionRagdollProfile* UIsrionRagdollAssetFactory::CreateRagdollProfileAsset(
	const FString& PackagePath,
	const FString& AssetName,
	EIsrionRagdollPreset Preset,
	FString& OutMessage)
{
	const FString EffectivePkg = PackagePath.IsEmpty() ? TEXT("/Game/AI/Ragdoll") : PackagePath;
	const FString RawName = AssetName.IsEmpty() ? TEXT("DA_IsrionRagdollProfile") : AssetName;
	const FString UniqueName = IsrionRagdollFactoryHelpers::ResolveUniqueAssetName(EffectivePkg, RawName);

	UPackage* Pkg = CreatePackage(*FPaths::Combine(EffectivePkg, UniqueName));
	if (!Pkg)
	{
		OutMessage = TEXT("Не удалось создать пакет для профиля рэгдолла.");
		return nullptr;
	}

	UIsrionRagdollProfile* NewProfile = NewObject<UIsrionRagdollProfile>(Pkg, *UniqueName, RF_Public | RF_Standalone);
	if (!NewProfile)
	{
		OutMessage = TEXT("Не удалось создать UIsrionRagdollProfile.");
		return nullptr;
	}

	NewProfile->ApplyPreset(Preset);
	IsrionRagdollFactoryHelpers::SavePackageToDisk(Pkg, NewProfile);
	OutMessage = FString::Printf(TEXT("Создан профиль: %s"), *NewProfile->GetPathName());
	return NewProfile;
}

FIsrionRagdollDiagnosticReport UIsrionRagdollAssetFactory::DiagnosePhysicsAsset(
	USkeletalMesh* TargetSKM,
	UPhysicsAsset* PhysicsAsset)
{
	FIsrionRagdollDiagnosticReport Report;
	if (!PhysicsAsset)
	{
		Report.Errors.Add(TEXT("PhysicsAsset не задан."));
		return Report;
	}

	Report.BodyCount = PhysicsAsset->SkeletalBodySetups.Num();
	Report.ConstraintCount = PhysicsAsset->ConstraintSetup.Num();

	int32 MainRagdollBodies = 0;
	for (USkeletalBodySetup* Body : PhysicsAsset->SkeletalBodySetups)
	{
		if (!Body)
		{
			continue;
		}
		if (Body->BoneName == TEXT("root"))
		{
			if (Body->PhysicsType == EPhysicsType::PhysType_Simulated)
			{
				Report.bRootIsSimulated = true;
				Report.Errors.Add(TEXT("Кость 'root' имеет PhysicsType = Simulated! Персонаж будет отрываться от капсулы."));
			}
			else
			{
				Report.Warnings.Add(TEXT("На кости 'root' присутствует тело; рекомендуется убрать тело с root."));
			}
		}

		if (Body->PhysicsType == EPhysicsType::PhysType_Simulated || IsRBANChainBoneName(Body->BoneName))
		{
			++Report.PreservedRBANBodyCount;
		}
		else
		{
			++MainRagdollBodies;
			Report.TotalMassKg += Body->DefaultInstance.bOverrideMass ? Body->DefaultInstance.GetMassOverride() : 5.0f;
		}
	}

	if (MainRagdollBodies < 8)
	{
		Report.Errors.Add(FString::Printf(TEXT("Мало основных тел рэгдолла (%d < 8)."), MainRagdollBodies));
	}
	if (Report.ConstraintCount < 8)
	{
		Report.Errors.Add(FString::Printf(TEXT("Слишком мало суставных ограничений (%d < 8) — тело скомкается!"), Report.ConstraintCount));
	}

	// Verify angular limits aren't all Free
	int32 LockedOrLimitedCount = 0;
	for (UPhysicsConstraintTemplate* CS : PhysicsAsset->ConstraintSetup)
	{
		if (!CS) { continue; }
		const FConstraintProfileProperties& P = CS->DefaultInstance.ProfileInstance;
		if (P.ConeLimit.Swing1Motion != EAngularConstraintMotion::ACM_Free
			|| P.ConeLimit.Swing2Motion != EAngularConstraintMotion::ACM_Free)
		{
			++LockedOrLimitedCount;
		}
	}
	if (LockedOrLimitedCount == 0 && Report.ConstraintCount > 0)
	{
		Report.Errors.Add(TEXT("Все суставы имеют свободные углы (ACM_Free) — отсутствует анатомическое ограничение."));
	}

	if (TargetSKM)
	{
		const FReferenceSkeleton& RefSkel = TargetSKM->GetRefSkeleton();
		for (USkeletalBodySetup* Body : PhysicsAsset->SkeletalBodySetups)
		{
			if (Body && RefSkel.FindBoneIndex(Body->BoneName) == INDEX_NONE)
			{
				Report.Warnings.Add(FString::Printf(TEXT("Кость '%s' из PhysicsAsset отсутствует в скелете %s."),
					*Body->BoneName.ToString(), *TargetSKM->GetName()));
			}
		}
	}

	Report.bIsValid = (Report.Errors.Num() == 0);
	return Report;
}
