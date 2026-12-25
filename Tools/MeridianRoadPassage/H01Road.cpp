#include "H01Road.h"
#include "../EBMWorld.h"
#include "../CityBus/EBMCityBus.h"
#include "../Journey/EBMJourney.h"
#include "../MeridianPassage/H01RoadNode.h"
#include "../MeridianTaxi/EBMSkyTaxi.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "H01RoadPlan.inl"

namespace EBMCoach
{
namespace H01Street
{
static void Read(const FTransform& Frame,TArray<FTransform>& Courts,
                 TSharedPtr<const TArray<FMeridianRoadNode>>& Graph)
{
    for(const auto& Row:H01RoadPlan::Courts)
        Courts.Add(FTransform(FRotator(0,Row[2],0),FVector(Row[0]*100.,Row[1]*100.,0))*Frame);
    auto Nodes=MakeShared<TArray<FMeridianRoadNode>>();
    Nodes->Reserve(UE_ARRAY_COUNT(H01RoadPlan::Rows));
    for(const auto& Row:H01RoadPlan::Rows)
    {
        auto& N=Nodes->AddDefaulted_GetRef();
        N.Point=Frame.TransformPosition(FVector(Row.X*100.,Row.Y*100.,0));
        for(int32 J=0;J<6;++J) N.Next[J]=Row.Next[J];
    }
    Graph=Nodes;
}
}

// A separate non-driving view of the same graph. No cabin, trigger, stops,
// route prices, movement ticks, progression calls or substitute road meshes.
struct FInspection
{
    FLine Check;
    TWeakObjectPtr<AEBMCharacter> Observer;
    FGuid Session;
    FBlock Block;
    TArray<TSharedPtr<FJsonValue>> Rows;
    int32 Pair=0,Passed=0,Travel=0,Fast=0;
    double Distance=0.;
    bool bSkip=false,bStarted=false;
    FTransform Last=FTransform::Identity;
    double Cap=0.;

    bool Begin(AEBMSkyTaxi& Cab,AEBMCharacter& Hero,const TArray<FTransform>& Courts,
               TSharedPtr<const TArray<FMeridianRoadNode>> Graph,const TArray<FSkyCabPort>& Stops)
    {
        const auto* Run=UEBMJourney::Find(Hero);
        const auto* Shape=Hero.GetCapsuleComponent();
        if(!Run || !Run->Writable() || !Shape ||
           !FMath::IsNearlyEqual(Shape->GetScaledCapsuleRadius(),38.f,.1f) ||
           !FMath::IsNearlyEqual(Shape->GetScaledCapsuleHalfHeight(),90.f,.1f)) return false;
        Observer=&Hero;
        Session=Run->Ticket().Session;
        Check.Vehicle=&Cab;
        return Check.Route.Read(Cab.GetActorTransform(),Courts,MoveTemp(Graph),Stops);
    }

    void FinishPair(bool Ok)
    {
        auto Row=MakeShared<FJsonObject>();
        Row->SetNumberField(TEXT("from"),Pair/6);
        Row->SetNumberField(TEXT("to"),Pair%6);
        Row->SetBoolField(TEXT("clear"),Ok);
        Row->SetNumberField(TEXT("length_cm"),Check.Route.Length());
        Row->SetNumberField(TEXT("ride_steps"),Travel);
        Row->SetNumberField(TEXT("skip_steps"),Fast);
        Row->SetNumberField(TEXT("contact_samples"),5.*(Travel+Fast));
        if(Ok) ++Passed;
        else
        {
            const FString Name=GetNameSafe(Block.Floor.Get());
            const FString Point=Block.Point.ToString();
            Row->SetStringField(TEXT("failure"),Block.Why);
            Row->SetStringField(TEXT("world_cm"),Point);
            Row->SetStringField(TEXT("owner"),Name);
            Row->SetNumberField(TEXT("last_safe_cm"),Distance);
            Row->SetBoolField(TEXT("skipping"),bSkip);
            UE_LOG(LogTemp,Warning,TEXT("H01 ROAD HOLD %d -> %d %s world=%s owner=%s after=%.1f cm skip=%d"),
                Pair/6,Pair%6,Block.Why,*Point,*Name,Distance,bSkip);
        }
        Rows.Add(MakeShared<FJsonValueObject>(Row));
        ++Pair;
        bStarted=false;
    }

    void Save()
    {
        const auto Report=MakeShared<FJsonObject>();
        Report->SetNumberField(TEXT("schema"),1);
        Report->SetStringField(TEXT("map_sha256"),H01RoadPlan::MapHash);
        Report->SetStringField(TEXT("manifest_sha256"),H01RoadPlan::ManifestHash);
        Report->SetStringField(TEXT("source_sha256"),H01RoadPlan::Implementation);
        Report->SetStringField(TEXT("graph_sha256"),H01RoadPlan::GraphHash);
        Report->SetNumberField(TEXT("passed"),Passed);
        Report->SetBoolField(TEXT("service_released"),false);
        Report->SetArrayField(TEXT("pairs"),Rows);
        FString Json;
        const auto Writer=TJsonWriterFactory<>::Create(&Json);
        const FString Dir=FPaths::ProjectSavedDir() / TEXT("MeridianPassage");
        const FString Output=Dir / (TEXT("Road_")+FGuid::NewGuid().ToString(EGuidFormats::Digits)+TEXT(".json"));
        const bool Saved=Rows.Num()==30 && FJsonSerializer::Serialize(Report,Writer) &&
            IFileManager::Get().MakeDirectory(*Dir,true) &&
            FFileHelper::SaveStringToFile(Json,*Output,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
                                          &IFileManager::Get(),FILEWRITE_NoReplaceExisting);
        UE_LOG(LogTemp,Display,TEXT("H01 ROAD complete %d/30 saved=%d service_released=0 %s"),Passed,Saved,*Output);
    }

    bool Step()
    {
        auto* H=Observer.Get();
        const auto* Run=H?UEBMJourney::Find(*H):nullptr;
        if(!Run || !Run->Writable() || Run->Ticket().Session!=Session ||
           !H->IsLocallyControlled() || !H->IsActorTickEnabled() || !H->GetActorEnableCollision() ||
           H->GetAttachParentActor() || H->IsHidden() || !Check.Vehicle.IsValid() ||
           !UEBMSkyTaxiService::Admitted(Check.Vehicle->GetOwner()))
        {
            UE_LOG(LogTemp,Warning,TEXT("H01 ROAD survey stopped on changed player or world. No receipt."));
            return false;
        }
        for(int32 Work=0;Work<96;++Work)
        {
            if(Pair==36){Save();return false;}
            const int32 From=Pair/6,To=Pair%6;
            if(From==To){++Pair;continue;}
            auto& Route=Check.Route;
            if(!bStarted)
            {
                Travel=Fast=0;
                Distance=0.;
                bSkip=false;
                Block.Sample(Route.Stands[From].GetLocation(),TEXT("no downhill route"));
                if(!Route.Plan(From,To)){FinishPair(false);continue;}
                if(!Check.Passage(*H,Route.Departure,Route.Departure,false,&Block) ||
                   !Check.Passage(*H,Route.Arrival,Route.Arrival,false,&Block))
                    {FinishPair(false);continue;}
                Last=Route.At(0.,Cap);
                bStarted=true;
            }
            // Normal travel samples at most 24 cm per step, 10 cm at turns.
            // The second pass matches #150's actual bounded skip increments.
            const double Delta=bSkip?(Cap<380.?36.:87.):(Cap<380.?10.:24.);
            const double Next=FMath::Min(Route.Length(),Distance+Delta);
            const FTransform Pose=Route.At(Next,Cap);
            if(!Check.Passage(*H,Last,Pose,bSkip,&Block))
                {FinishPair(false);continue;}
            if(bSkip) ++Fast;
            else ++Travel;
            Distance=Next;
            Last=Pose;
            if(Distance<Route.Length()) continue;
            if(bSkip){FinishPair(true);continue;}
            Distance=0.;
            bSkip=true;
            Last=Route.At(0.,Cap);
        }
        return true;
    }
};
}

void AEBMSkyTaxi::StartRoad(AEBMCharacter& Hero)
{
    const TCHAR* Args=FCommandLine::Get();
    const bool bMeasure=FParse::Param(Args,TEXT("EBMH01RoadSurvey"));
    const bool bRequest=FParse::Param(Args,TEXT("EBMMeridianBus"));
    if(!bMeasure && !bRequest) return;
    if(bMeasure)
    {
        // Even contradictory flags must never expose the chooser in a survey.
        bSurveyOnly=true;
        SetActorHiddenInGame(true);
        if(bRequest)
        {
            UE_LOG(LogTemp,Warning,TEXT("H01 ROAD conflicting switches. No survey or passenger service."));
            return;
        }
    }
    else
    {
        FString Ticket;
        if(!H01RoadPlan::Grant[0] || !FParse::Value(Args,TEXT("EBMH01Road="),Ticket) ||
           !Ticket.Equals(H01RoadPlan::Grant,ESearchCase::CaseSensitive))
        {
            UE_LOG(LogTemp,Warning,TEXT("H01 ROAD closed: no reviewed H01 road receipt. Skylark unchanged."));
            return;
        }
    }
    TArray<FTransform> Courts;
    TSharedPtr<const TArray<FMeridianRoadNode>> Graph;
    EBMCoach::H01Street::Read(GetActorTransform(),Courts,Graph);
    if(bMeasure)
    {
        auto Candidate=MakeShared<EBMCoach::FInspection>();
        if(Candidate->Begin(*this,Hero,Courts,MoveTemp(Graph),Stops))
        {
            Inspection=Candidate;
            UE_LOG(LogTemp,Display,TEXT("H01 ROAD inspecting 30 directed routes, passenger controls disabled"));
        }
        else UE_LOG(LogTemp,Warning,TEXT("H01 ROAD survey closed: graph, capsule or session"));
        return;
    }
    const TCHAR* Path=TEXT("/Game/Generated/Meridian/EastReachesM02/Vehicle/SM_Swift.SM_Swift");
    auto* Swift=LoadObject<UStaticMesh>(nullptr,Path,nullptr,LOAD_NoWarn);
    if(!IsValid(Swift) || Swift->GetPathName()!=Path || Bus || !Hull || !Door) return;
    Bus=EBMCoach::FLine::Bind(*this,*Hull.Get(),*Door.Get(),Swift,Courts,MoveTemp(Graph),Stops);
    UE_LOG(LogTemp,Display,TEXT("H01 ROAD B01 admitted=%d six courts quote=1 same passenger owner"),Bus.IsValid());
}

void AEBMSkyTaxi::SurveyRoad()
{
    if(Inspection && Inspection->Step()) return;
    Inspection.Reset();
    SetActorTickEnabled(false);
}

