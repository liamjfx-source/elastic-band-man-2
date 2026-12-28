#include "FS01Trip.h"
#include "FS01.h"
#include "Camera/CameraActor.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/AssetManager.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UObject/Package.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace FS01Read
{
using FObject = TSharedPtr<FJsonObject>;
using FList = TArray<TSharedPtr<FJsonValue>>;

static bool XYZ(const FList& Values, FVector& Out)
{
    if (Values.Num()!=3) return false;
    for (int32 K=0; K<3; ++K)
    {
        double Value;
        if (!Values[K].IsValid() || !Values[K]->TryGetNumber(Value) ||
            !FMath::IsFinite(Value) || FMath::Abs(Value)>2000000.0) return false;
        Out[K]=Value;
    }
    return true;
}

static bool Point(const FObject& Obj, const TCHAR* Key, FVector& Out)
{
    const FList* Array = nullptr;
    return Obj && Obj->TryGetArrayField(Key, Array) && Array && XYZ(*Array,Out);
}

static bool Poly(const FList& Values, TArray<FVector>& Out)
{
    if (Values.Num()<2 || Values.Num()>4096) return false;
    for (auto& Entry : Values)
    {
        const FList* Array = nullptr;
        FVector V;
        if (!Entry || !Entry->TryGetArray(Array) || !Array || !XYZ(*Array,V)) return false;
        if (Out.IsEmpty() || !Out.Last().Equals(V,.01)) Out.Add(V);
    }
    return Out.Num()>1;
}

static bool Path(const FObject& Obj, FFS01Motion& Motion)
{
    if (!Point(Obj,TEXT("pivot"),Motion.Pivot)) return false;
    Motion.Type=Obj->GetStringField(TEXT("kind"));
    Motion.Period=Obj->GetNumberField(TEXT("period"));
    if (Motion.Period<1.0 || Motion.Period>3600.0) return false;
    if (Motion.Type==TEXT("wheel")) return true;
    if (Motion.Type==TEXT("gondola")) return Point(Obj,TEXT("center"),Motion.Center);
    if (Motion.Type!=TEXT("route") || !Poly(Obj->GetArrayField(TEXT("line")),Motion.Points)) return false;
    Motion.bLoop=Obj->GetBoolField(TEXT("loop"));
    Motion.Offset=Obj->GetNumberField(TEXT("phase"));
    if (Motion.Offset<0 || Motion.Offset>=1) return false;
    if (Motion.bLoop && !Motion.Points.Last().Equals(Motion.Points[0],.01))
        Motion.Points.Add(FVector(Motion.Points[0]));
    Motion.Distances.Add(0.);
    for (int32 K=1; K<Motion.Points.Num(); ++K)
    {
        const double S=Motion.Distances.Last()+FVector::Dist(Motion.Points[K-1],Motion.Points[K]);
        Motion.Distances.Add(S);
    }
    return Motion.Distances.Last()>100.;
}

static bool ReadGuide(FFS01Trip& Trip, FObject& Root)
{
    const FString File=FPaths::ProjectContentDir()/TEXT("FourShores/Guide/Pilot.json");
    FString Json;
    if (!FFileHelper::LoadFileToString(Json,*File) || Json.Len()>4000000 ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Root) || !Root ||
        Root->GetIntegerField(TEXT("version"))!=1 ||
        Root->GetStringField(TEXT("map"))!=TEXT("/Game/FourShores/Maps/FS01")) return false;
    const FObject Start=Root->GetObjectField(TEXT("spawn"));
    FVector Rotation;
    if (!Point(Root,TEXT("refuge"),Trip.Refuge) || !Point(Start,TEXT("at"),Trip.Home) ||
        !Point(Start,TEXT("rotation"),Rotation)) return false;
    Trip.HomeLook=FRotator(Rotation.X,Rotation.Y,Rotation.Z);

    for (const auto& Shore : Root->GetObjectField(TEXT("coasts"))->Values)
    {
        auto& Line=Trip.Lines.AddDefaulted_GetRef();
        Line.Name=Shore.Key;
        Line.Mode=TEXT("shore");
        if (!Poly(Shore.Value->AsArray(),Line.Points)) return false;
        Line.Points.Add(FVector(Line.Points[0]));
    }
    for (const auto& Value : Root->GetArrayField(TEXT("roads")))
    {
        const FObject Obj=Value->AsObject();
        if (!Obj) return false;
        auto& Line=Trip.Lines.AddDefaulted_GetRef();
        Line.Name=Obj->GetStringField(TEXT("name"));
        Line.Mode=Obj->GetStringField(TEXT("mode"));
        if (!Poly(Obj->GetArrayField(TEXT("line")),Line.Points)) return false;
    }
    for (const auto& Value : Root->GetArrayField(TEXT("doors")))
    {
        const FObject Obj=Value->AsObject();
        if (!Obj) return false;
        const FString Id=Obj->GetStringField(TEXT("id"));
        if (Trip.Rooms.Contains(Id)) return false;
        FFS01Room& R=Trip.Rooms.Add(Id);
        if (!Point(Obj,TEXT("door"),R.Door)) return false;
        R.Name=Obj->GetStringField(TEXT("name"));
        R.Item=Obj->GetStringField(TEXT("item"));
        R.Price=Obj->GetIntegerField(TEXT("price"));
        R.Activity=Obj->GetStringField(TEXT("activity"));
        R.Hours=Obj->GetStringField(TEXT("hours"));
        if (R.Price<0 || R.Price>1000) return false;
    }
    TSet<FString> StopIds;
    for (const auto& Value : Root->GetArrayField(TEXT("entries")))
    {
        const FObject Obj=Value->AsObject();
        auto& Stop=Trip.Stops.AddDefaulted_GetRef();
        if (!Point(Obj,TEXT("at"),Stop.Point)) return false;
        Stop.Id=Obj->GetStringField(TEXT("id"));
        Stop.Kind=Obj->GetStringField(TEXT("kind"));
        Stop.Caption=Obj->GetStringField(TEXT("label"));
        Stop.Radius=Obj->GetNumberField(TEXT("radius"));
        if (Stop.Radius<20 || Stop.Radius>1000 || StopIds.Contains(Stop.Id)) return false;
        StopIds.Add(Stop.Id);
        if (Stop.Kind==TEXT("ferry") || Stop.Kind==TEXT("lift"))
        {
            const FObject Payload=Obj->GetObjectField(TEXT("payload"));
            if (!Point(Payload,TEXT("landing"),Stop.Landing)) return false;
            Stop.Heading=Payload->GetNumberField(TEXT("yaw"));
            if (Stop.Kind==TEXT("lift"))
            {
                Stop.Data=Payload->GetStringField(TEXT("site"));
                const bool Down=Payload->GetBoolField(TEXT("lower"));
                if (Stop.Id!=Stop.Data+(Down?TEXT("Down"):TEXT("Up")) ||
                    (Down ? Stop.Landing.Z!=-3050. : Stop.Landing.Z!=633.)) return false;
            }
        }
        else Stop.Data=Obj->GetStringField(TEXT("payload"));
        if (Stop.Kind==TEXT("shop") && !Trip.Rooms.Contains(Stop.Id)) return false;
    }
    for (const auto& Value : Root->GetArrayField(TEXT("markers")))
    {
        const FObject Obj=Value->AsObject();
        auto& Pin=Trip.Pins.AddDefaulted_GetRef();
        if (!Point(Obj,TEXT("ue_xyz_cm"),Pin.Point)) return false;
        Pin.Id=Obj->GetStringField(TEXT("id"));
        Pin.Name=Obj->GetStringField(TEXT("name"));
    }
    for (const auto& Value : Root->GetArrayField(TEXT("near")))
    {
        const FObject Obj=Value->AsObject();
        auto& Cell=Trip.Details.AddDefaulted_GetRef();
        FVector Lo,Hi;
        if (!Point(Obj,TEXT("at"),Cell.Pivot) || !Point(Obj,TEXT("lo"),Lo) ||
            !Point(Obj,TEXT("hi"),Hi) || Lo.X>Hi.X || Lo.Y>Hi.Y || Lo.Z>Hi.Z) return false;
        Cell.Bounds=FBox(Lo,Hi);
        const FString Name=Obj->GetStringField(TEXT("asset"));
        const FString Prefix=TEXT("/Game/FourShores/Nearby/SM_FS_");
        const FString Index=Name.Mid(Prefix.Len(),4);
        if (Index.Len()!=4 || !Index.IsNumeric() || Name!=Prefix+Index+TEXT(".SM_FS_")+Index) return false;
        Cell.Path=FSoftObjectPath(Name);
    }
    for (const auto& Value : Root->GetArrayField(TEXT("vistas")))
    {
        const int32 I=Trip.CameraLabels.Add(Value->AsObject()->GetStringField(TEXT("name")));
        if (Trip.CameraLabels[I].StartsWith(TEXT("Aerial"))) Trip.Aerial=I;
        FString Follow;
        if (Value->AsObject()->TryGetStringField(TEXT("follow"),Follow))
        {
            auto& Camera=Trip.Mounts.AddDefaulted_GetRef();
            Camera.Target=Follow;
            Camera.Index=I;
            FVector Relative;
            if (!Point(Value->AsObject(),TEXT("relative"),Camera.Offset) ||
                !Point(Value->AsObject(),TEXT("rotation"),Relative)) return false;
            Camera.Look=FRotator(Relative.X,Relative.Y,Relative.Z).Quaternion();
        }
    }
    Trip.Cameras.SetNum(Trip.CameraLabels.Num());
    if (Trip.Aerial==INDEX_NONE || Trip.Rooms.Num()!=60 || Trip.Pins.Num()!=52 ||
        Trip.Stops.Num()!=87 || Trip.Details.Num()>128 || Trip.Lines.Num()!=116) return false;
    Trip.Book={TEXT("wood"),TEXT("sawmill"),TEXT("ToBellford"),TEXT("D14"),TEXT("D01"),TEXT("D02"),
               TEXT("D13"),TEXT("square"),TEXT("mags"),TEXT("canal"),TEXT("arcade"),TEXT("D60"),
               TEXT("gate1"),TEXT("ToIsland"),TEXT("camp")};
    for (int32 I=1; I<=8; ++I)
    {
        const FString Site=FString::Printf(TEXT("C%02d"),I);
        const auto* Down=Trip.Stop(Site+TEXT("Down"));
        const auto* Up=Trip.Stop(Site+TEXT("Up"));
        if (!Up || !Down || Up->Kind!=TEXT("lift") || Down->Kind!=TEXT("lift") ||
            FVector::Dist(Up->Landing,Down->Point)>400. || FVector::Dist(Down->Landing,Up->Point)>400.) return false;
        Trip.Book.Add(Down->Id);
    }
    for (const auto& Name : Trip.Book) if (!StopIds.Contains(Name)) return false;
    for (const auto& Pair : Trip.Rooms)
        if (!Trip.Book.Contains(Pair.Key)) Trip.Book.Add(Pair.Key);
    return true;
}
} // namespace FS01Read

bool FFS01Trip::Open(UWorld& World)
{
    if (World.GetNetMode()!=NM_Standalone ||
        !World.GetOutermost()->GetName().StartsWith(TEXT("/Game/FourShores/Maps/")) ||
        !World.GetOutermost()->GetName().EndsWith(TEXT("FS01"))) return false;
    FS01Read::FObject Root;
    if (!FS01Read::ReadGuide(*this,Root)) return false;
    const auto& Anim=Root->GetObjectField(TEXT("animation"))->Values;
    TSet<FString> Seen;
    for (TActorIterator<AActor> It(&World); It; ++It)
    {
        AActor* A=*It;
        if (!A->ActorHasTag(TEXT("FS01"))) continue;
        if (A->ActorHasTag(TEXT("FS01_Sun"))) Sun=A->FindComponentByClass<UDirectionalLightComponent>();
        else if (A->ActorHasTag(TEXT("FS01_Fill"))) Fill=A->FindComponentByClass<USkyLightComponent>();
        else if (ACameraActor* Camera=Cast<ACameraActor>(A))
        {
            for (int32 I=0; I<Cameras.Num(); ++I)
                if (A->ActorHasTag(FName(*FString::Printf(TEXT("FS01_View_%d"),I)))) Cameras[I]=Camera;
        }
        else if (AStaticMeshActor* Shape=Cast<AStaticMeshActor>(A))
        {
            if (!A->ActorHasTag(TEXT("FS01_Shape"))) continue;
            RegisterShape(*Shape->GetStaticMeshComponent());
            for (const FName& Tag : A->Tags)
            {
                FString Key=Tag.ToString();
                if (!Key.RemoveFromStart(TEXT("FS01_Move_"))) continue;
                const auto* Spec=Anim.Find(Key);
                if (!Spec) return false;
                auto& Ride=Rides.AddDefaulted_GetRef();
                if (!FS01Read::Path((*Spec)->AsObject(),Ride)) return false;
                Ride.Actor=Shape;
                Ride.Key=Key;
                for (auto& Attachment : Mounts)
                    if (Attachment.Target==Key) Attachment.Body=Shape;
                Seen.Add(Key);
            }
        }
    }
    if (!Sun.IsValid() || !Fill.IsValid() || Rides.Num()!=Root->GetIntegerField(TEXT("motion_parts")) ||
        Seen.Num()!=Anim.Num() || Materials.Num()!=5) return false;
    for (const auto& Camera : Cameras) if (!Camera.IsValid()) return false;
    for (const auto& Camera : Mounts) if (!Camera.Body.IsValid()) return false;
    Goal=Book[0];
    return true;
}
void FFS01Motion::Play(double Seconds)
{
    AStaticMeshActor* Body=Actor.Get();
    if (!Body) return;
    const double Phase=FMath::Fmod(Seconds/Period,1.0);
    if (Type!=TEXT("route"))
    {
        const FQuat Spin(FVector::ForwardVector,2.0*UE_DOUBLE_PI*Phase);
        if (Type==TEXT("wheel")) Body->SetActorRotation(Spin,ETeleportType::TeleportPhysics);
        else Body->SetActorLocation(Center+Spin.RotateVector(Pivot-Center),false,nullptr,ETeleportType::TeleportPhysics);
        return;
    }
    // Carriages move in one consist, even when the driver changes ends. An
    // individual ping-pong per car would make the coaches pass through each other.
    const double Length=Distances.Last();
    const double Travel=bLoop ? FMath::Fmod(Phase+Offset,1.0)
        : .05+.90*(.5-.5*FMath::Cos(Phase*2.*UE_DOUBLE_PI))+(Offset-.604);
    const double D=FMath::Clamp(Travel,0.,1.)*Length;
    int32 Lo=0, Hi=Distances.Num()-1;
    while (Hi-Lo>1)
    {
        const int32 Half=(Hi+Lo)/2;
        if (Distances[Half]<=D) Lo=Half;
        else Hi=Half;
    }
    const double Alpha=(D-Distances[Lo])/(Distances[Hi]-Distances[Lo]);
    const FVector P=FMath::Lerp(Points[Lo],Points[Hi],Alpha);
    const int32 Last=Points.Num()-1;
    const int32 Before=Lo>0?Lo-1:(bLoop?Last-1:0);
    const int32 After=Hi<Last?Hi+1:(bLoop?1:Last);
    const FVector T0=(Points[Hi]-Points[Before]).GetSafeNormal();
    const FVector T1=(Points[After]-Points[Lo]).GetSafeNormal();
    const FQuat Along=FMath::Lerp(T0,T1,Alpha).Rotation().Quaternion()*FRotator(0.,-90.,0.).Quaternion();
    Body->SetActorLocationAndRotation(P,Along,false,nullptr,ETeleportType::TeleportPhysics);
}

void FFS01Trip::RegisterShape(UStaticMeshComponent& Mesh)
{
    UMaterialInterface* Source=Mesh.GetMaterial(0);
    if (!Source || !Source->GetPathName().StartsWith(TEXT("/Game/FourShores/Palette/"))) return;
    auto& Weak=Materials.FindOrAdd(Source->GetFName());
    if (!Weak.IsValid())
    {
        // Outer is the resident world. A material must never keep a near-only actor alive.
        Weak=UMaterialInstanceDynamic::Create(Source,Mesh.GetWorld());
        if (Weak.IsValid()) Weak->SetScalarParameterValue(TEXT("FS_Night"),float(Night));
    }
    if (Weak.IsValid()) Mesh.SetMaterial(0,Weak.Get());
}

void FFS01Detail::Unload()
{
    if (Request)
    {
        if (!Request->HasLoadCompleted()) Request->CancelHandle();
        else Request->ReleaseHandle();
        Request.Reset();
    }
    if (AStaticMeshActor* Actor=Display.Get())
    {
        Actor->GetStaticMeshComponent()->SetStaticMesh(nullptr);
        Actor->Destroy();
    }
    Display.Reset();
}

void FFS01Trip::Close()
{
    for (auto& Cell : Details) Cell.Unload();
    bLoaded=false;
}

void FFS01Trip::Stream(UWorld& World,const FVector& Observer,const FVector& Velocity)
{
    // Request only optional furnishings. Floors, services, skyline and signs remain.
    // One in-flight request counts toward both caps, including on rapid camera changes.
    const FVector Ahead=Observer+Velocity.GetClampedToMaxSize(2500.)*2.0;
    TArray<TPair<double,int32>> Wants;
    int32 Live=0,Pending=0,SpawnBudget=2;
    for (int32 I=0; I<Details.Num(); ++I)
    {
        auto& Cell=Details[I];
        const double D=FMath::Min(Cell.Bounds.ComputeSquaredDistanceToPoint(Observer),
                                  Cell.Bounds.ComputeSquaredDistanceToPoint(Ahead));
        if (D>FMath::Square(28500.))
        {
            if (Cell.Request || Cell.Display.IsValid()) Cell.Unload();
            continue;
        }
        if (Cell.bFailed) continue;
        if (Cell.Request && Cell.Request->HasLoadCompleted() && SpawnBudget>0)
        {
            UStaticMesh* Shape=Cast<UStaticMesh>(Cell.Path.ResolveObject());
            if (Shape)
            {
                FActorSpawnParameters Params;
                Params.ObjectFlags|=RF_Transient;
                Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                if (AStaticMeshActor* A=World.SpawnActor<AStaticMeshActor>(Cell.Pivot,FRotator::ZeroRotator,Params))
                {
                    UStaticMeshComponent* Mesh=A->GetStaticMeshComponent();
                    Mesh->SetMobility(EComponentMobility::Movable);
                    Mesh->SetGenerateOverlapEvents(false);
                    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Mesh->SetCastShadow(false);
                    A->SetActorEnableCollision(false);
                    if (Mesh->SetStaticMesh(Shape))
                    {
                        RegisterShape(*Mesh);
                        Cell.Display=A;
                    }
                    else A->Destroy();
                }
            }
            Cell.bFailed=!Cell.Display.IsValid();
            if (Cell.bFailed) UE_LOG(LogTemp,Warning,TEXT("FS01 optional detail unavailable %s"),*Cell.Path.ToString());
            Cell.Request->ReleaseHandle();
            Cell.Request.Reset();
            --SpawnBudget;
        }
        if (Cell.Request) ++Pending;
        if (Cell.Request || Cell.Display.IsValid()) ++Live;
        else if (!Cell.bFailed && D<FMath::Square(19500.)) Wants.Emplace(D,I);
    }
    Wants.Sort([](const TPair<double,int32>& A,const TPair<double,int32>& B){return A.Key<B.Key;});
    for (const auto& Candidate : Wants)
    {
        if (Live>=12 || Pending>=2) break;
        auto& Cell=Details[Candidate.Value];
        Cell.Request=UAssetManager::GetStreamableManager().RequestAsyncLoad(Cell.Path,FStreamableDelegate());
        if (!Cell.Request) { Cell.bFailed=true; continue; }
        ++Live;
        ++Pending;
    }
}

void FFS01Trip::Update(UWorld& World,const FVector& Observer,const FVector& Velocity,float Dt)
{
    Seconds+=Dt;
    Night=FMath::FInterpConstantTo(Night,bEve?1.:0.,double(Dt),.42);
    if (FMath::Abs(Night-LastLook)>.006 || (LastLook!=Night && (Night==1. || Night==0.)))
    {
        LastLook=Night;
        if (Sun.IsValid())
        {
            Sun->SetIntensity(float(3.65-2.94*Night));
            Sun->SetLightColor(FMath::Lerp(FLinearColor(1.f,.942f,.842f),
                                          FLinearColor(.48f,.67f,1.f),float(Night)));
        }
        if (Fill.IsValid()) Fill->SetIntensity(float(.81-.39*Night));
        for (auto& Entry : Materials)
            if (Entry.Value.IsValid()) Entry.Value->SetScalarParameterValue(TEXT("FS_Night"),float(Night));
    }
    if (Seconds>=NextDetail)
    {
        Stream(World,Observer,Velocity);
        NextDetail=Seconds+.16;
    }
    for (auto& Ride : Rides) Ride.Play(Seconds);
    for (const auto& Camera : Mounts)
    {
        if (Camera.Index!=View || !Camera.Body.IsValid() || !Cameras[View].IsValid()) continue;
        const auto& Xf=Camera.Body->GetActorTransform();
        Cameras[View]->SetActorLocationAndRotation(Xf.TransformPosition(Camera.Offset),
            Xf.GetRotation()*Camera.Look,false,nullptr,ETeleportType::TeleportPhysics);
    }
}
