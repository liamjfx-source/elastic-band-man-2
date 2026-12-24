#include "EBMWoodlandGameMode.h"
#include "EBMWoodlandRules.h"
#include "EBMZermattRegion.h"
#include "EBMZermattStaticRuntime.h"
#include "EBMZermattCivil.h"
#include "AlpineRail/EBMGornergratRail.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "EBMWorld.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"

namespace {
bool ReadTag(const AActor* Actor,const TCHAR* Prefix,FString& Out) {
    bool Found=false;
    for (const FName& Tag : Actor->Tags) {
        const FString Text=Tag.ToString();
        if (!Text.StartsWith(Prefix,ESearchCase::CaseSensitive)) continue;
        if (Found) return false;
        Out=Text.RightChop(FCString::Strlen(Prefix));
        Found=true;
    }
    return Found&&!Out.IsEmpty();
}
struct Appearance { EEBMKind Kind; const TCHAR* Label; FVector Size; FLinearColor Colour; };
Appearance ForKind(EBMWoodland::Kind K) {
    using EBMWoodland::Kind;
    switch(K) {
    case Kind::Tent: return {EEBMKind::Tent,TEXT("Woodland tent"),{60,60,60},{.72f,.44f,.09f}};
    case Kind::Tree: return {EEBMKind::Tree,TEXT("Fallen log - gather"),{110,38,38},{.32f,.18f,.07f}};
    case Kind::Rock: return {EEBMKind::Rock,TEXT("Stone - gather"),{60,60,45},{.35f,.35f,.37f}};
    case Kind::Scrap: return {EEBMKind::Scrap,TEXT("Scrap metal - collect"),{45,45,30},{.12f,.36f,.65f}};
    case Kind::Sawmill: return {EEBMKind::Sawmill,TEXT("Sawmill - process logs"),{60,60,90},{.32f,.18f,.07f}};
    case Kind::Workbench: return {EEBMKind::Workbench,TEXT("Workbench - craft axe"),{60,60,90},{.32f,.18f,.07f}};
    case Kind::Shop: return {EEBMKind::Shop,TEXT("Shop - secure loot"),{60,60,90},{.12f,.36f,.65f}};
    case Kind::Hospital: return {EEBMKind::Hospital,TEXT("Town Hospital - treatment"),{60,60,90},{.9f,.9f,.9f}};
    case Kind::Enemy: return {EEBMKind::Enemy,TEXT("Failed Experiment - Lv 1"),{100,100,180},{.8f,.06f,.04f}};
    }
    return {EEBMKind::Scenery,TEXT("Unknown"),{1,1,1},FLinearColor::Black};
}
}

AEBMWoodlandGameMode::AEBMWoodlandGameMode() {
    DefaultPawnClass=AEBMCharacter::StaticClass();
    PlayerControllerClass=AEBMController::StaticClass();
    HUDClass=AEBMHUD::StaticClass();
}

void AEBMWoodlandGameMode::StartPlay() {
    Super::StartPlay();
    UWorld* W=GetWorld();
    if (!W) return;
    if(FParse::Param(FCommandLine::Get(),TEXT("EBMZermattStaticRuntime"))) { const bool Installed=EBMZermatt::InstallStaticTiles(*W,FParse::Param(FCommandLine::Get(),TEXT("EBMZermattTownPreview"))); if(Installed&&FParse::Param(FCommandLine::Get(),TEXT("EBMZermattRailService")))
        {
            const double C=FMath::Cos(FMath::DegreesToRadians(35.)),S=FMath::Sin(FMath::DegreesToRadians(35.));
            const FVector Origin(45500.-31752.251453488374*C-302000.*S,126600.-31752.251453488374*S+302000.*C,121144.66);
            auto* Rail=W->SpawnActor<AEBMGornergratRail>(Origin,FRotator(0,35.,0));
            if(Rail)Rail->Tags.Add(TEXT("EBM_ZERMATT_RAIL_SERVICE_PREVIEW"));
            UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_RAIL_SERVICE ready=%d origin=%s"),Rail&&Rail->ServiceReady()?1:0,*Origin.ToString());
        }else if(Installed&&FParse::Param(FCommandLine::Get(),TEXT("EBMZermattCivilPreview"))) EBMZermatt::InstallRailCivil(*W,true); }
    if(FParse::Param(FCommandLine::Get(),TEXT("EBMZermattStaticSmoke"))) EBMZermatt::VerifyStaticPreview(*W);
    if(FParse::Param(FCommandLine::Get(),TEXT("EBMZermattTerrainPreview")) && !EBMZermatt::InstallRegionPreview(*W)) UE_LOG(LogTemp,Error,TEXT("EBM_ZERMATT_TERRAIN_PREVIEW rejected"));
    auto Fail=[W](const TCHAR* Reason) {
        UE_LOG(LogTemp,Error,TEXT("Woodland runtime binding failed: %s"),Reason);
        if (auto* PC=W->GetFirstPlayerController())
            if (auto* Player=Cast<AEBMCharacter>(PC->GetPawn()))
                Player->Notify(TEXT("Woodland setup incomplete; see Unreal log"));
    };
    // Refuse an old prototype or any pre-existing gameplay nodes. No duplicate spawns.
    for (TActorIterator<AEBMNode> It(W);It;++It) {
        Fail(TEXT("Unexpected pre-existing gameplay node")); return;
    }
    TMap<FName, AActor*> ById;
    FString Fingerprint;
    int32 Starts=0;
    for (TActorIterator<AActor> It(W);It;++It) {
        AActor* Actor=*It;
        if (Actor->IsA<APlayerStart>()) ++Starts;
        if (!Actor->ActorHasTag(TEXT("EBM_WOODLAND_013C"))) continue;
        FString Id,Hash,MarkerRole;
        if (!ReadTag(Actor,TEXT("EBM_ID="),Id)||!ReadTag(Actor,TEXT("EBM_LAYOUT="),Hash)||
            !ReadTag(Actor,TEXT("EBM_ROLE="),MarkerRole)||Hash.Len()!=64||Actor->GetActorLocation().ContainsNaN()||
            ById.Contains(FName(*Id))||(!Fingerprint.IsEmpty()&&Hash!=Fingerprint)) {
            Fail(TEXT("Invalid, duplicate or mixed-fingerprint marker"));return;
        }
        Fingerprint=Hash;
        ById.Add(FName(*Id),Actor);
    }
    auto Find=[&ById](const char* Id,const char* MarkerRole)->AActor* {
        AActor* A=ById.FindRef(FName(ANSI_TO_TCHAR(Id)));
        FString ActualRole;
        return IsValid(A)&&ReadTag(A,TEXT("EBM_ROLE="),ActualRole)&&ActualRole==ANSI_TO_TCHAR(MarkerRole)?A:nullptr;
    };
    // Validate everything before spawning anything. Keep all marker IDs stable.
    if (Starts!=1||!Cast<APlayerStart>(Find(EBMWoodland::StartId,"player_start"))) {
        Fail(TEXT("Expected exactly one generated player start"));return;
    }
    ATargetPoint* Clinic=Cast<ATargetPoint>(Find(EBMWoodland::RecoveryId,"recovery"));
    if (!Clinic||!Clinic->ActorHasTag(TEXT("EBM_BUILDING=F111"))) {
        Fail(TEXT("Missing F111 recovery point"));return;
    }
    for (const auto& Spec:EBMWoodland::Bindings) {
        ATargetPoint* Marker=Cast<ATargetPoint>(Find(Spec.Id,Spec.Role));
        if (!Marker) { Fail(TEXT("Required interaction marker missing or wrong role"));return; }
        if (Spec.Quantity>0) {
            FString Count,Resource;
            const TCHAR* Expected=Spec.Type==EBMWoodland::Kind::Tree?TEXT("logs"):
                Spec.Type==EBMWoodland::Kind::Rock?TEXT("stone"):TEXT("scrap");
            if (!ReadTag(Marker,TEXT("EBM_QUANTITY="),Count)||Count!=TEXT("1")||
                !ReadTag(Marker,TEXT("EBM_RESOURCE="),Resource)||Resource!=Expected) {
                Fail(TEXT("Resource marker quantity or kind mismatch"));return;
            }
        }
    }
    TArray<AEBMNode*> Spawned;
    for (const auto& Spec:EBMWoodland::Bindings) {
        const AActor* Marker=Find(Spec.Id,Spec.Role);
        const auto Visual=ForKind(Spec.Type);
        const FVector Pos=Marker->GetActorLocation()+FVector(0,0,Visual.Size.Z/2);
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        AEBMNode* N=W->SpawnActor<AEBMNode>(Pos,Marker->GetActorRotation(),Params);
        if (!N) {
            for (AEBMNode* Made:Spawned) if (IsValid(Made)) Made->Destroy();
            Fail(TEXT("Interaction actor spawn failed; rolled back spawned nodes"));return;
        }
        Spawned.Add(N);
        N->Configure(Visual.Kind,Visual.Label,Visual.Size,Visual.Colour,1);
        N->Tags.Add(FName(*FString::Printf(TEXT("EBM_BOUND=%s"),ANSI_TO_TCHAR(Spec.Id))));
        if (Spec.Quantity>0) N->MaxHP=N->HP=Spec.Quantity;
        if (Visual.Kind==EEBMKind::Enemy) {
            N->SetHome(Pos,EBMWoodland::LeashCm);
        } else {
            // Click/tap hit-testable, never an additional physical wall in a safe approach.
            N->Shape->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            N->Shape->SetCollisionResponseToAllChannels(ECR_Ignore);
            N->Shape->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        }
    }
    HospitalRecovery=Clinic;
    UE_LOG(LogTemp,Display,TEXT("Woodland bound %d interaction nodes, F111 recovery, fingerprint %s"),Spawned.Num(),*Fingerprint);
    if (auto* PC=W->GetFirstPlayerController())
        if (auto* Player=Cast<AEBMCharacter>(PC->GetPawn()))
            Player->Notify(TEXT("Welcome to the woodland. Gather a log and three scrap for your first axe."));
}

bool AEBMWoodlandGameMode::TryRecover(AEBMCharacter* Player) const {
    if (!IsValid(Player)||!IsValid(HospitalRecovery.Get())) return false;
    const double HalfHeight=Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const FVector Pos=HospitalRecovery->GetActorLocation()+FVector(0,0,HalfHeight+6);
    return Player->TeleportTo(Pos,FRotator(0,HospitalRecovery->GetActorRotation().Yaw,0),false,false);
}
