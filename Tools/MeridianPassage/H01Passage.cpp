#include "H01Passage.h"
#include "../MeridianFuture/EBMMeridianLighting.h"
#include "../Journey/EBMJourney.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"

// Generated in the private stage. No map, save data or shipping permission here.
#include "H01Plan.inl"

namespace EBMPassage
{
static bool Requested()
{
    static const bool bOn=[]()
    {
        FString Hash;
        const TCHAR* Args=FCommandLine::Get();
        return FParse::Param(Args,TEXT("EBMMeridianTaxis")) &&
            FParse::Value(Args,TEXT("EBMH01Air="),Hash) &&
            Hash.Equals(H01Plan::MapHash,ESearchCase::CaseSensitive);
    }();
    return bOn;
}

static bool Named(const AEBMCharacter& H)
{
    const auto* Run=UEBMJourney::Find(H);
    return EBMJourney::Enabled() && Run && Run->Writable() && Run->Ticket().Session.IsValid() &&
        H.HasAuthority() && H.IsLocallyControlled() && H.GetNetMode()==NM_Standalone;
}

static bool Frame(const AEBMMeridianLighting& L)
{
    static const FTransform Expected(FRotator(0,-90,0),FVector(135600,-27800,0));
    return L.ActorHasTag(TEXT("EBM_FUTURE_BEAMS")) && L.MountsCm.Num()==8082 &&
        L.Channels.Num()==8082 && L.GetActorTransform().Equals(Expected,.05) &&
        L.GetActorScale3D().Equals(FVector::OneVector,.0001);
}

// The one surveyed light rig supplies a read-only world datum. Never start,
// attach to, tick, reconfigure or grant services to a placed city actor.
static AEBMMeridianLighting* Locate(UWorld& W)
{
    if(!W.GetPackage()->GetName().Equals(H01Plan::Package,ESearchCase::CaseSensitive))
        return nullptr;
    const FString Map=FPaths::ProjectContentDir() / (FString(H01Plan::Package).Mid(6)+TEXT(".umap"));
    if(IFileManager::Get().FileSize(*Map)!=H01Plan::MapBytes) return nullptr;
    AEBMMeridianLighting* Datum=nullptr;
    TSet<FName> Art;
    Art.Add(FName(TEXT("EBM_HORIZON_DawnLoom")));
    Art.Add(FName(TEXT("EBM_HORIZON_CloudKoi")));
    Art.Add(FName(TEXT("EBM_HORIZON_PearlCascade")));
    int32 Cells=0,Rooms=0,Shops=0,Structures=0,Fixtures=0;
    for(TActorIterator<AActor> It(&W);It;++It)
    {
        if(It->ActorHasTag(TEXT("EBM_FUTURE_BEAMS")))
        {
            if(Datum) return nullptr;
            Datum=Cast<AEBMMeridianLighting>(*It);
            if(!Datum || !Frame(*Datum)) return nullptr;
        }
        if(It->ActorHasTag(TEXT("EBM_HORIZON_H01")))
        {
            int32 Matched=0;
            for(const FName& Tag:It->Tags) Matched+=Art.Remove(Tag);
            if(Matched!=1 || It->GetActorEnableCollision()) return nullptr;
        }
        Cells+=It->ActorHasTag(TEXT("EBM_MARQUEE_E1"));
        Rooms+=It->ActorHasTag(TEXT("EBM_INTERIOR_STREET"));
        Shops+=It->ActorHasTag(TEXT("EBM_INTERIOR_MAKER"));
        Fixtures+=It->ActorHasTag(TEXT("EBM_INTERIOR_FURNITURE"));
        Structures+=It->ActorHasTag(TEXT("EBM_MERIDIAN_FUTURE"));
        if(It->GetClass()->GetFName()==FName(TEXT("EBMMeridianCity")) || It->IsA<AEBMSkyTaxi>())
            return nullptr;
    }
    return Art.IsEmpty() && Cells==23 && Rooms==138 && Shops==6 && Fixtures==1 && Structures==964
        ? Datum : nullptr;
}

static FString AirPlan()
{
    FString Plan;
    for(const ANSICHAR* Part:H01Plan::Air) Plan.Append(UTF8_TO_TCHAR(Part));
    return Plan;
}
}

bool UEBMSkyTaxiService::Admitted(const AActor* Host)
{
    if(!IsValid(Host) || !EBMPassage::Requested() || Host->GetNetMode()!=NM_Standalone)
        return false;
    auto* W=Host->GetWorld();
    auto* S=W?W->GetSubsystem<UEBMSkyTaxiService>():nullptr;
    const auto* L=Cast<AEBMMeridianLighting>(Host);
    return S && S->Datum.Get()==Host && L && EBMPassage::Frame(*L);
}

bool UEBMSkyTaxiService::Captures(const APlayerController& PC)
{
    const auto* Cab=Find(PC);
    return Cab && (Cab->bReleaseGuard || Busy(PC));
}

void UEBMSkyTaxiService::Commission(AEBMCharacter& Hero)
{
    if(!EBMPassage::Requested() || !IsInGameThread()) return;
    auto* W=Hero.GetWorld();
    auto* S=W?W->GetSubsystem<UEBMSkyTaxiService>():nullptr;
    if(!S || S->bAttempted || !W->IsGameWorld() || W->GetNetMode()!=NM_Standalone ||
       W->IsPaused() || !W->HasBegunPlay() || W->GetNumPlayerControllers()!=1 ||
       !W->GetFirstPlayerController() || W->GetFirstPlayerController()->GetPawn()!=&Hero ||
       !EBMPassage::Named(Hero) || !Hero.GetCapsuleComponent() || !Hero.GetMesh() ||
       !Hero.GetMesh()->GetSkeletalMeshAsset() || !Hero.IsActorTickEnabled() ||
       Hero.IsHidden() || !Hero.GetActorEnableCollision() || Hero.GetAttachParentActor()) return;
    S->bAttempted=true;
    auto* Host=EBMPassage::Locate(*W);
    if(!Host)
    {
        UE_LOG(LogTemp,Warning,TEXT("H01 PASSAGE closed: expected the surveyed Horizon package, three landmarks and one city datum"));
        return;
    }
    const TCHAR* Path=TEXT("/Game/Generated/Meridian/EastReachesM02/Vehicle/SM_Rotor.SM_Rotor");
    auto* Rotor=LoadObject<UStaticMesh>(nullptr,Path,nullptr,LOAD_NoWarn);
    if(!Rotor || Rotor->GetPathName()!=Path)
    {
        UE_LOG(LogTemp,Warning,TEXT("H01 PASSAGE closed: original vehicle Rotor missing"));
        return;
    }
    S->Datum=Host;
    // Zero density until the four decorative lanes receive their own review.
    // No world tick or input dispatch can occur between Open and preflight.
    if(!Open(*Host,EBMPassage::AirPlan(),Rotor,0.f))
    {
        S->Datum.Reset();
        UE_LOG(LogTemp,Warning,TEXT("H01 PASSAGE closed: T01 or the six-court plan is unavailable"));
        return;
    }
    auto* Cab=S->Network.Get();
    if(!Cab || Cab->Stops.Num()!=6 || !Cab->Fit(Hero) || !Cab->bCabinSet)
    {
        Close(*Host);
        UE_LOG(LogTemp,Warning,TEXT("H01 PASSAGE closed: Classic Coil requires the three actual cabin sequences"));
        return;
    }
    Cab->Seat->SetSkeletalMesh(nullptr);
    // #202 measured both sides but only the original primary six have a
    // complete directed flight witness. Refuse a silent switch of sides.
    for(int32 I=0;I<6;++I)
    {
        const auto& P=H01Plan::Primary[I];
        const auto& Stand=Cab->Stops[I].Stand;
        if(!Stand.GetLocation().Equals(FVector(P[0],P[1],P[2]),.5) ||
           !Stand.GetRotation().Equals(FRotator(0,P[3],0).Quaternion(),.0001))
        {
            UE_LOG(LogTemp,Warning,TEXT("H01 PASSAGE closed: #202 primary stand %d changed"),I);
            Close(*Host);
            return;
        }
    }
    int32 Count=0;
    for(int32 From=0;From<6;++From)
    {
        for(int32 To=0;To<6;++To)
        {
            if(From==To) continue;
            if(!Cab->Corridor(Hero,From,To))
            {
                UE_LOG(LogTemp,Warning,TEXT("H01 PASSAGE closed: blocked route %s -> %s"),
                    *Cab->Stops[From].Key.ToString(),*Cab->Stops[To].Key.ToString());
                Close(*Host);
                return;
            }
            ++Count;
        }
        const auto& Port=Cab->Stops[From];
        const FVector Exit=Port.Stand.TransformPosition(FVector(0,383,-151));
        UE_LOG(LogTemp,Display,TEXT("H01 PASSAGE %s stand=%s callFoot=%s"),
            *Port.Key.ToString(),*Port.Stand.GetLocation().ToString(),*Exit.ToString());
    }
    UE_LOG(LogTemp,Display,TEXT("H01 PASSAGE air admitted map=%s bays=6 directions=%d altitude=%.0f Moonbus=closed"),
        H01Plan::MapHash,Count,Cab->Altitude);
}

bool EBMPassage::Available(APlayerController& PC,AEBMCharacter& H)
{
    return PC.GetPawn()==&H && PC.IsLocalController() && !PC.IsMoveInputIgnored() &&
        !PC.IsLookInputIgnored() && !H.bCharging && !H.bGrappling && !H.Swing.Active() &&
        !H.bIsCrouched && !H.IsPlayingRootMotion() && AEBMController::CanFreeSwing(H) &&
        Named(H);
}

bool EBMPassage::Use(APlayerController& PC,AEBMCharacter& H)
{
    if(!UEBMSkyTaxiService::Running(PC) || Captured(PC) || !Available(PC,H)) return false;
    return UEBMSkyTaxiService::Command(PC,ESkyCabAction::Call,true);
}

bool EBMPassage::Route(APlayerController& PC,bool Allowed,float Dt)
{
    if(!Requested()) return false;
    auto* H=Cast<AEBMCharacter>(PC.GetPawn());
    if(Allowed && H) UEBMSkyTaxiService::Commission(*H);
    if(!UEBMSkyTaxiService::Running(PC)) return false;
    const bool CanStart=Allowed && H && Available(PC,*H);
    // Always route a current passenger, including while its original pawn is
    // hidden and input-locked. A chooser requires a free on-foot controller.
    if(UEBMSkyTaxiService::Route(PC,CanStart,Dt) || Captured(PC)) return true;
    return CanStart && PC.WasInputKeyJustPressed(EKeys::F) && Use(PC,*H);
}

