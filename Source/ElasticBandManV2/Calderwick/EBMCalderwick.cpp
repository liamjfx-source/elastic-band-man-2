#include "EBMCalderwick.h"
#include "CalderwickVisit.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace Calderwick
{
    static bool Point(const FRow& R,const TCHAR* Key,FVector& Out)
    {
        const TArray<TSharedPtr<FJsonValue>>* V=nullptr;
        if(!R.IsValid()||!R->TryGetArrayField(Key,V)||V->Num()!=3)return false;
        for(int32 I=0;I<3;++I)
        {
            double D=0.;
            if(!(*V)[I]->TryGetNumber(D)||!FMath::IsFinite(D)||FMath::Abs(D)>6000.)return false;
            Out[I]=D;
        }
        return true;
    }

    void FBatch::Submit()
    {
        if(!IsValid(Mesh))return;
        const int32 Count=Mesh->GetInstanceCount();
        if(Count!=Next.Num())
        {
            Mesh->ClearInstances();
            if(!Next.IsEmpty())Mesh->AddInstances(Next,false,false,false);
        }
        else if(Count>0)Mesh->BatchUpdateInstancesTransforms(0,Next,false,true,true);
        Next.Reset();
    }
}

AEBMCalderwick::AEBMCalderwick()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Calderwick")));
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    PrimaryActorTick.TickGroup=TG_PostPhysics;
}

void AEBMCalderwick::BeginPlay()
{
    Super::BeginPlay();
    if(!bDistrictEnabled||GetNetMode()!=NM_Standalone)return;
    if(!GetActorScale3D().Equals(FVector::OneVector,.0001)||
       FMath::Abs(GetActorRotation().Pitch)>.001||FMath::Abs(GetActorRotation().Roll)>.001)return;
    for(TActorIterator<AEBMCalderwick> It(GetWorld());It;++It)
        if(*It!=this&&It->bDistrictEnabled)
        {
            UE_LOG(LogTemp,Error,TEXT("Calderwick has more than one enabled host. Skipping activation."));
            return;
        }
    Visit=MakeShared<FCalderwickVisit>(*this);
    if(!Visit->Begin())
    {
        UE_LOG(LogTemp,Error,TEXT("Calderwick data, models or floor placement incomplete. District disabled."));
        Visit->Close();
        Visit.Reset();
        return;
    }
    SetActorTickEnabled(true);
}

void AEBMCalderwick::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Visit)Visit->Close();
    Visit.Reset();
    Super::EndPlay(Reason);
}

void AEBMCalderwick::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(Visit)Visit->Step(GetWorld()->GetTimeSeconds());
}

bool AEBMCalderwick::TryCityUse(APlayerController* Controller)
{
    if(!IsValid(Controller)||!Controller->GetWorld())return false;
    for(TActorIterator<AEBMCalderwick> It(Controller->GetWorld());It;++It)
        if(It->Visit&&It->Visit->Use(Controller))return true;
    return false;
}

float AEBMCalderwick::InteriorExposure(AActor* Observer,float Existing)
{
    if(!IsValid(Observer)||!Observer->GetWorld())return Existing;
    for(TActorIterator<AEBMCalderwick> It(Observer->GetWorld());It;++It)
    {
        if(!It->Visit)continue;
        if(const auto* Room=It->Visit->RoomAt(Observer->GetActorLocation()))
            return Room->bDeep ? -5.25f : -6.4f;
    }
    return Existing;
}

bool AEBMCalderwick::InsideVault(AActor* Observer)
{
    if(!IsValid(Observer)||!Observer->GetWorld())return false;
    for(TActorIterator<AEBMCalderwick> It(Observer->GetWorld());It;++It)
    {
        if(!It->Visit)continue;
        if(const auto* Room=It->Visit->RoomAt(Observer->GetActorLocation()))return Room->bDeep;
    }
    return false;
}

const Calderwick::FInterior* FCalderwickVisit::RoomAt(FVector Position) const
{
    const FVector P=Local(Position);
    const FIntPoint Cell(FMath::FloorToInt(P.X/64.),FMath::FloorToInt(P.Y/64.));
    if(const auto* Nearby=Rooms.Find(Cell))
    {
        for(const auto& Room:*Nearby)
        {
            const FVector D=P-Room.At;
            if(D.Z<-.08||D.Z>2.*Room.Half.Z)continue;
            const FVector V=D.RotateAngleAxis(-Room.Yaw,FVector::UpVector);
            if(FMath::Abs(V.X)<=Room.Half.X&&FMath::Abs(V.Y)<=Room.Half.Y)
                return &Room;
        }
    }
    return nullptr;
}

bool FCalderwickVisit::Begin()
{
    using namespace Calderwick;
    if(Host.PartNames.Num()!=Host.Parts.Num())return false;
    for(int32 I=0;I<Host.Parts.Num();++I)
    {
        if(!Host.Parts[I]||Models.Contains(Host.PartNames[I]))return false;
        Models.Add(Host.PartNames[I],Host.Parts[I].Get());
    }
    for(const TCHAR* Need : {TEXT("Watch"),TEXT("Armour"),TEXT("Lens"),TEXT("Rotor"),
             TEXT("RigArray"),TEXT("RigCoil"),TEXT("RigHands"),TEXT("RigMortar"),TEXT("RigDirector")})
        if(!Models.Contains(Need))return false;
    for(const TCHAR* Need : {TEXT("Amber"),TEXT("Flash"),TEXT("WarnDisc"),TEXT("HitDisc"),TEXT("Clear"),TEXT("Caustic"),
                TEXT("Melt"),TEXT("Ash"),TEXT("Clast"),TEXT("Spark"),TEXT("Fume")})
    {
        auto* Model=Models.FindRef(Need);
        if(!Model)return false;
        auto* C=NewObject<UInstancedStaticMeshComponent>(&Host);
        Host.AddInstanceComponent(C);
        C->SetupAttachment(Host.GetRootComponent());
        C->SetMobility(EComponentMobility::Movable);
        C->SetStaticMesh(Model);
        C->SetCastShadow(false);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCanEverAffectNavigation(false);
        C->RegisterComponent();
        Batches.FindOrAdd(Need).Mesh=C;
    }
    for(const auto& Item:Models)
    {
        const auto& Name=Item.Key;
        if(Batches.Contains(Name)||Name.StartsWith(TEXT("Rig"))||Name==TEXT("Armour")||Name==TEXT("Watch")||
           Name==TEXT("Lens")||Name==TEXT("Rotor"))continue;
        auto* C=NewObject<UInstancedStaticMeshComponent>(&Host);
        Host.AddInstanceComponent(C);
        C->SetupAttachment(Host.GetRootComponent());
        C->SetMobility(EComponentMobility::Movable);
        C->SetStaticMesh(Item.Value);
        C->SetCastShadow(!Host.bReducedEffects);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCanEverAffectNavigation(false);
        C->RegisterComponent();
        Batches.FindOrAdd(Name).Mesh=C;
    }
    FRow Root;
    auto Reader=TJsonReaderFactory<>::Create(Host.DistrictData);
    if(!FJsonSerializer::Deserialize(Reader,Root)||!Root.IsValid())return false;
    Epoch=Host.GetWorld()->GetTimeSeconds();
    return Read(Root);
}

bool FCalderwickVisit::Read(const Calderwick::FRow& Root)
{
    using namespace Calderwick;
    int32 Schema=0;
    if(!Root->TryGetNumberField(TEXT("schema"),Schema)||Schema!=1||
       !Point(Root,TEXT("crater"),Crater))return false;
    for(const TCHAR* Key : {TEXT("ports"),TEXT("units"),TEXT("danger"),TEXT("tools"),TEXT("impact"),TEXT("lava")})
    {
        const TArray<TSharedPtr<FJsonValue>>* Table=nullptr;
        if(!Root->TryGetArrayField(Key,Table)||Table->IsEmpty()||Table->Num()>1024)return false;
        for(const auto& Value:*Table)
        {
            if(!Value.IsValid()||Value->Type!=EJson::Object)return false;
            const auto& R=Value->AsObject();
            FVector P;
            const FString Group(Key);
            if(Group==TEXT("ports"))
            {
                FVector A,B;
                if(!Point(R,TEXT("a"),A)||!Point(R,TEXT("b"),B))return false;
                FString Kind=R->GetStringField(TEXT("kind"));
                Actions.Add(FAction{A,B,Kind,TEXT(""),R->GetStringField(TEXT("toB")),TEXT("")});
                Actions.Add(FAction{B,A,Kind,TEXT(""),R->GetStringField(TEXT("toA")),TEXT("")});
                continue;
            }
            if(!Point(R,TEXT("at"),P))return false;
            if(Group==TEXT("tools"))
            {
                FVector Destination=P;
                if(R->GetStringField(TEXT("action"))==TEXT("bus")&&!Point(R,TEXT("to"),Destination))return false;
                Actions.Add(FAction{P,Destination,R->GetStringField(TEXT("action")),R->GetStringField(TEXT("key")),
                             R->GetStringField(TEXT("caption")),R->GetStringField(TEXT("detail"))});
            }
            else if(Group==TEXT("danger"))
            {
                const auto& Size=R->GetArrayField(TEXT("size"));
                if(Size.Num()!=2)return false;
                Pools.Add(FPool{P,R->GetNumberField(TEXT("yaw")),FVector2D(Size[0]->AsNumber(),Size[1]->AsNumber())*.5,
                    R->GetStringField(TEXT("key")),R->GetIntegerField(TEXT("damage")),
                    R->GetStringField(TEXT("kind"))==TEXT("hot")});
            }
            else if(Group==TEXT("impact"))Vents.Add(P);
            else if(Group==TEXT("lava"))
            {
                LavaBeds.Add(P);
                LavaRadii.Add(R->GetNumberField(TEXT("radius")));
            }
            else
            {
                FWatch& Unit=Guards.AddDefaulted_GetRef();
                Unit.Home=P;
                if(!Place(Unit,R))return false;
            }
        }
    }
    const TArray<TSharedPtr<FJsonValue>>* Interior=nullptr;
    if(!Root->TryGetArrayField(TEXT("rooms"),Interior)||Interior->Num()>1800)return false;
    for(const auto& V:*Interior)
    {
        const auto& Room=V->AsObject();
        FInterior Box;
        FVector Size;
        if(!Point(Room,TEXT("at"),Box.At)||!Point(Room,TEXT("size"),Size)||Size.GetMin()<=0.||
           Size.GetMax()>100.||!Room->TryGetNumberField(TEXT("yaw"),Box.Yaw)||
           !Room->TryGetBoolField(TEXT("deep"),Box.bDeep))return false;
        Box.Half=Size*.5;
        const double R=Box.Half.Size2D();
        for(int32 X=FMath::FloorToInt((Box.At.X-R)/64.);X<=FMath::FloorToInt((Box.At.X+R)/64.);++X)
            for(int32 Y=FMath::FloorToInt((Box.At.Y-R)/64.);Y<=FMath::FloorToInt((Box.At.Y+R)/64.);++Y)
                Rooms.FindOrAdd(FIntPoint(X,Y)).Add(Box);
    }
    const TSharedPtr<FJsonObject>* FileNames=nullptr;
    const TArray<TSharedPtr<FJsonValue>>* Displays=nullptr;
    if(!Root->TryGetObjectField(TEXT("files"),FileNames)||!FileNames||!(*FileNames).IsValid()||
       !Root->TryGetArrayField(TEXT("boards"),Displays)||Displays->Num()!=12)return false;
    for(const auto& A:Actions)if(A.Kind==TEXT("evidence"))
    {
        FString Location;
        if(Files.Contains(A.Key)||!(*FileNames)->TryGetStringField(A.Key,Location)||Location.IsEmpty())return false;
        Files.Add(A.Key,Location);
    }
    if(Files.Num()!=17)return false;
    for(const auto& Record:*Displays)
    {
        const auto& Display=Record->AsObject();
        auto& Board=Boards.AddDefaulted_GetRef();
        if(!Point(Display,TEXT("at"),Board.At)||!Display->TryGetNumberField(TEXT("yaw"),Board.Yaw))return false;
    }
    return Vents.Num()>=3&&!LavaBeds.IsEmpty()&&Point(Root,TEXT("clock"),ClockFace)&&ReadCivic(Root);
}

void FCalderwickVisit::Close()
{
    for(auto& G:Guards)
    {
        Leave(Current.Get(),G);
        if(G.Node.IsValid())G.Node->Destroy();
    }
    Guards.Reset();
    for(auto& Entry:Batches)if(IsValid(Entry.Value.Mesh))Entry.Value.Mesh->DestroyComponent();
    Batches.Reset();
}

void FCalderwickVisit::Mark(const TCHAR* Name,FVector P,FVector Size,double Yaw,double Pitch)
{
    if(auto* B=Batches.Find(Name))
        B->Next.Emplace(FRotator(Pitch,Yaw,0.),P*100.,Size);
}

FVector FCalderwickVisit::Feet(const AEBMCharacter& Hero) const
{
    return Local(Hero.GetActorLocation()-FVector(0,0,Hero.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
}

bool FCalderwickVisit::Visible(AEBMCharacter& Hero,FVector Point,AActor* Target) const
{
    FHitResult Hit;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(CalderwickSight),true,&Hero);
    return !Host.GetWorld()->LineTraceSingleByChannel(Hit,Hero.GetActorLocation(),World(Point),
                                                     ECC_Visibility,Q)||Hit.GetActor()==Target;
}

int32 FCalderwickVisit::Near(AEBMCharacter& Hero) const
{
    const FVector Pawn=Feet(Hero);
    int32 Found=INDEX_NONE;
    double Best=1.e9;
    for(int32 I=0;I<Actions.Num();++I)
    {
        const auto& A=Actions[I];
        const double Dist=FVector::DistSquared(Pawn,A.At);
        if(Dist<Best&&Dist<=A.Reach*A.Reach&&FMath::Abs(Pawn.Z-A.At.Z)<.68
           &&Visible(Hero,A.At+FVector(0,0,1.05)))
        {Found=I;Best=Dist;}
    }
    return Found;
}

bool FCalderwickVisit::MoveTo(AEBMCharacter& Hero,const Calderwick::FAction& A)
{
    // Use a real supported floor on the expected storey. Never drop a player
    // onto a nearby roof or change elevation if a lift is blocked.
    const FVector P=World(A.To);
    FCollisionQueryParams Q(SCENE_QUERY_STAT(CalderwickArrival),true,&Hero);
    FHitResult Ground;
    auto* W=Host.GetWorld();
    if(!W->LineTraceSingleByProfile(Ground,P+FVector(0,0,75),P-FVector(0,0,62),TEXT("Pawn"),Q)
       ||Ground.ImpactNormal.Z<.85||FMath::Abs(Ground.ImpactPoint.Z-P.Z)>25)return false;
    const auto* Cap=Hero.GetCapsuleComponent();
    const FVector Dest=Ground.ImpactPoint+FVector(0,0,Cap->GetScaledCapsuleHalfHeight()+4.);
    if(W->OverlapBlockingTestByProfile(Dest,FQuat::Identity,TEXT("Pawn"),
        FCollisionShape::MakeCapsule(Cap->GetScaledCapsuleRadius(),Cap->GetScaledCapsuleHalfHeight()),Q))return false;
    if(!Hero.TeleportTo(Dest,Hero.GetActorRotation(),false,false))return false;
    for(auto& G:Guards)Leave(&Hero,G);
    Hero.Target=nullptr;
    Hero.PendingSpecial.Reset();
    Hero.GetCharacterMovement()->StopMovementImmediately();
    Hero.GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    Hero.Notify(A.Caption);
    return true;
}

bool FCalderwickVisit::Use(APlayerController* PC)
{
    auto* H=Cast<AEBMCharacter>(PC->GetPawn());
    if(!H||!H->HasAuthority()||H->Bands<=0||!PC->IsLocalController())return false;
    const int32 I=Near(*H);
    if(I==INDEX_NONE)return false;
    const double Now=Host.GetWorld()->GetTimeSeconds();
    if(Now-LastUse<.55)return true;
    LastUse=Now;
    if(!H->GetCharacterMovement()->IsMovingOnGround()||H->bGrappling||H->bCharging||H->GetVelocity().Size2D()>150.)
    {
        H->Notify(TEXT("Stand still on the landing first."));
        return true;
    }
    const auto& A=Actions[I];
    if(A.Kind==TEXT("bus")||A.Kind==TEXT("vend"))
    {
        const bool bRide=A.Kind==TEXT("bus");
        if(!H->Aggro.IsEmpty())H->Notify(TEXT("Get clear of the patrol first."));
        else if(H->Money<2)H->Notify(TEXT("You need \u00a32."));
        else if(bRide ? MoveTo(*H,A) : H->AddItem(TEXT("Healing bundle"),1))
        {
            H->Money-=2;
            H->Notify(A.Detail+TEXT("   /   \u00a32 paid"));
        }
        else H->Notify(TEXT("Service unavailable. No charge."));
    }
    else if(A.Kind==TEXT("speak"))
    {
        if(auto* Person=Staff.Find(A.Key))
        {
            Person->Spoken=Now;
            H->Notify(bReleased?Person->After:A.Detail);
        }
    }
    else if(A.Kind==TEXT("isolate"))
    {
        Isolated.Add(A.Key);
        H->Notify(A.Detail);
    }
    else if(A.Kind==TEXT("evidence"))
    {
        Evidence.Add(A.Key);
        H->Notify(FString::Printf(TEXT("File %d / %d   %s"),Evidence.Num(),Files.Num(),*A.Detail));
    }
    else if(A.Kind==TEXT("record")&&A.Key==TEXT("press"))
    {
        if(Evidence.Num()<Files.Num())
        {
            // Only one lead at a time. The files remain optional and can
            // be recovered in any order without defeating a specific boss.
            for(const auto& Clue:Actions)
            {
                if(Clue.Kind!=TEXT("evidence")||Evidence.Contains(Clue.Key))continue;
                H->Notify(FString::Printf(TEXT("Files %d / %d   |   Look in %s"),
                    Evidence.Num(),Files.Num(),*Files.FindChecked(Clue.Key)));
                break;
            }
        }
        else if(!H->Aggro.IsEmpty())H->Notify(TEXT("Lose the patrol before sending the story."));
        else
        {
            H->Notify(bReleased?TEXT("Edition in circulation. Patrol feed offline."):A.Detail);
            bReleased=true;
        }
    }
    else if(A.Kind==TEXT("record"))H->Notify(A.Detail);
    else if(!H->Aggro.IsEmpty())H->Notify(TEXT("Break pursuit before using this route."));
    else if(!MoveTo(*H,A))H->Notify(TEXT("Landing obstructed. Stay on this floor."));
    NextNotice=Now+4.;
    return true;
}

bool FCalderwickVisit::Hurt(AEBMCharacter& H,int32 Damage,const FString& Cause,double Now)
{
    if(Now<DamageAfter||!H.HasAuthority()||H.Bands<=0)return false;
    DamageAfter=Now+.85;
    H.Bands=FMath::Max(0,H.Bands-Damage);
    H.Notify(FString::Printf(TEXT("%s  |  Lost %d bands"),*Cause,Damage));
    if(!H.Bands){H.Recover();return true;}
    return false;
}

void FCalderwickVisit::Step(double Now)
{
    auto* PC=Host.GetWorld()->GetFirstPlayerController();
    auto* H=PC ? Cast<AEBMCharacter>(PC->GetPawn()):nullptr;
    if(H!=Current.Get())
    {
        for(auto& G:Guards)Leave(Current.Get(),G);
        Prompt=INDEX_NONE;
        Current=H;
        Isolated.Reset();
        Evidence.Reset();
        bReleased=false;
        NextNotice=0.;
    }
    const FVector P=H?Feet(*H):FVector(-1.e5,0,0);
    const bool Inside=P.X>-50.&&P.X<2700.&&FMath::Abs(P.Y)<1100.&&H&&H->Bands>0;
    Host.SetActorTickInterval(Inside?(Host.bReducedEffects ? .05f : 0.f):.35f);
    if(Inside)
    {
        const int32 A=Near(*H);
        if(A!=Prompt&&Now>=NextNotice)
        {
            Prompt=A;
            if(Prompt!=INDEX_NONE)
            {
                const auto& Action=Actions[A];
                const bool ReadBefore=Action.Kind==TEXT("evidence")&&Evidence.Contains(Action.Key);
                const bool Safe=Action.Kind==TEXT("isolate")&&Isolated.Contains(Action.Key);
                if(Safe)H->Notify(TEXT("Vent circuit isolated"));
                else if(ReadBefore)
                    H->Notify(Evidence.Num()==Files.Num()&&!bReleased ? TEXT("All files recovered   /   Visit the Evening Press")
                                                                     : TEXT("Use   /   Read again"));
                else H->Notify(TEXT("Use   /   ")+Action.Caption);
            }
        }
        for(auto& G:Guards)
        {
            if(FVector::DistSquared(G.Home,P)<FMath::Square(48.))Fight(G,*H,P,Now);
            else if(G.Phase||G.Fire>0.||H->Aggro.Contains(G.Node.Get()))Leave(H,G);
        }
        if(FVector::DistSquared(Feet(*H),P)<1.)PoolStep(*H,P,Now);
    }
    else
    {
        if(H)for(auto& G:Guards)if(G.Phase||G.Fire>0.||H->Aggro.Contains(G.Node.Get()))Leave(H,G);
        Prompt=INDEX_NONE;
    }
    // Distant plumes remain visible along the approach. Re-read the pawn's
    // feet because hospital recovery can move it during this same frame.
    Erupt(Inside?H:nullptr,H?Feet(*H):P,Now);
    HighStreet(P,Now);
    for(auto& Entry:Batches)Entry.Value.Submit();
}
