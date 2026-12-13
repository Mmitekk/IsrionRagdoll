// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#include "IsrionRagdollModule.h"

DEFINE_LOG_CATEGORY(LogIsrionRagdoll);

void FIsrionRagdollModule::StartupModule()
{
	UE_LOG(LogIsrionRagdoll, Log, TEXT("[IsrionRagdoll] Runtime Module Started"));
}

void FIsrionRagdollModule::ShutdownModule()
{
	UE_LOG(LogIsrionRagdoll, Log, TEXT("[IsrionRagdoll] Runtime Module Shutdown"));
}

IMPLEMENT_MODULE(FIsrionRagdollModule, IsrionRagdoll)
