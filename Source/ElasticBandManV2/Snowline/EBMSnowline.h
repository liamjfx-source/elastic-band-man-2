#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/StrongObjectPtr.h"

namespace EBMSnowline
{
// Stack-local to CreateVisuals. Hold strong references while later pieces load.
// The host owns all component classes, transforms, post-bone ticks and cleanup.
struct FSet
{
    TStrongObjectPtr<UStaticMesh> Pieces[2][6];

    bool Load()
    {
        if(!IsInGameThread() || !FParse::Param(FCommandLine::Get(),TEXT("EBMSnowline"))) return false;
        constexpr const TCHAR* Root=TEXT("/Game/Generated/Snowline/S01/");
        constexpr const TCHAR* Name[]={TEXT("Ski"),TEXT("Binding"),TEXT("Shell"),
                                        TEXT("Cuff"),TEXT("Buckle"),TEXT("Pole")};
        const FString Path=FString(Root)+TEXT("M_Snowline.M_Snowline");
        auto* Finish=LoadObject<UMaterialInterface>(nullptr,*Path,nullptr,LOAD_NoWarn);
        if(!IsValid(Finish) || Finish->GetPathName()!=Path)
        {
            UE_LOG(LogTemp,Warning,TEXT("EBM_SNOWLINE S01 finish missing. Retain original kit."));
            return false;
        }
        TStrongObjectPtr<UMaterialInterface> Keep(Finish);
        for(int32 Side=0;Side<2;++Side)
        for(int32 Index=0;Index<6;++Index)
        {
            const FString Tag=FString::Printf(TEXT("SM_%s_%s"),Side?TEXT("R"):TEXT("L"),Name[Index]);
            const FString Key=FString(Root)+Tag+TEXT(".")+Tag;
            auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Key,nullptr,LOAD_NoWarn);
            if(!IsValid(Mesh) || Mesh->GetPathName()!=Key || Mesh->GetMaterial(0)!=Keep.Get() ||
               Mesh->GetBounds().BoxExtent.ContainsNaN() || Mesh->GetBounds().BoxExtent.GetMin()<=0.)
            {
                UE_LOG(LogTemp,Warning,TEXT("EBM_SNOWLINE S01 incompatible %s. Retain original kit."),*Tag);
                return false;
            }
            Pieces[Side][Index].Reset(Mesh);
        }
        return true;
    }
};
}
