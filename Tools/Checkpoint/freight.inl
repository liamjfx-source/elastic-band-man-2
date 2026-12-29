// In EBMHostileFreightCombat.cpp at file scope, after the existing includes.
#include "Checkpoint/EBMCheckpoint.h"

// In UEBMHostileFreightCombat::Populate after Node configuration. The
// existing foreach uses AEBMNode* N and FString Name from EnemyName.
// Optional for separate existing temporary silhouettes, before Install:
// PlaceholderPart->ComponentTags.AddUnique(TEXT("EBM_FREIGHT_PLACEHOLDER"));
// Add the following single line immediately BEFORE existing Units.Add(N).
// Preserve the original independent Prototype Overseer block above it.
UEBMCheckpoint::Install(*N,Name);

