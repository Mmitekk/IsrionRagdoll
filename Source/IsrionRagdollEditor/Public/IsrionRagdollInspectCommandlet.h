// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "IsrionRagdollInspectCommandlet.generated.h"

/**
 * Автотест и диагностика плагина IsrionRagdoll без запуска GUI редактора:
 * -run=IsrionRagdollInspect -Mesh="/Game/.../SKM_Lucia_Body_WithLegs_Rigged_F78E_B155"
 */
UCLASS()
class ISRIONRAGDOLLEDITOR_API UIsrionRagdollInspectCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UIsrionRagdollInspectCommandlet();
	virtual int32 Main(const FString& Params) override;
};
