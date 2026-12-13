// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#include "IsrionRagdollProfile.h"

void UIsrionRagdollProfile::ApplyPreset(EIsrionRagdollPreset InPreset)
{
	Preset = InPreset;
	switch (InPreset)
	{
	case EIsrionRagdollPreset::LightFemale_55kg:
		BlendInDuration = 0.14f;
		ActiveCollapseDuration = 0.45f;
		ActiveOrientationStrength = 320.0f;
		ActiveAngularVelocityStrength = 45.0f;
		MaxImpulseVelocityCmPerSec = 650.0f;
		break;
	case EIsrionRagdollPreset::StandardAdult_75kg:
		BlendInDuration = 0.12f;
		ActiveCollapseDuration = 0.40f;
		ActiveOrientationStrength = 360.0f;
		ActiveAngularVelocityStrength = 52.0f;
		MaxImpulseVelocityCmPerSec = 680.0f;
		break;
	case EIsrionRagdollPreset::HeavyArmored_110kg:
		BlendInDuration = 0.10f;
		ActiveCollapseDuration = 0.35f;
		ActiveOrientationStrength = 520.0f;
		ActiveAngularVelocityStrength = 75.0f;
		MaxImpulseVelocityCmPerSec = 480.0f;
		break;
	case EIsrionRagdollPreset::AgileLight_60kg:
		BlendInDuration = 0.16f;
		ActiveCollapseDuration = 0.50f;
		ActiveOrientationStrength = 280.0f;
		ActiveAngularVelocityStrength = 40.0f;
		MaxImpulseVelocityCmPerSec = 720.0f;
		break;
	case EIsrionRagdollPreset::LimpCinematic:
		BlendInDuration = 0.08f;
		ActiveCollapseDuration = 0.25f;
		ActiveOrientationStrength = 140.0f;
		ActiveAngularVelocityStrength = 25.0f;
		MaxImpulseVelocityCmPerSec = 750.0f;
		break;
	case EIsrionRagdollPreset::StiffRealistic:
		BlendInDuration = 0.12f;
		ActiveCollapseDuration = 0.55f;
		ActiveOrientationStrength = 450.0f;
		ActiveAngularVelocityStrength = 65.0f;
		MaxImpulseVelocityCmPerSec = 580.0f;
		break;
	}
}
