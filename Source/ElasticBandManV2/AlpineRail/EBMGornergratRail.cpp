#include "EBMGornergratRail.h"
#if defined(EBM_RAIL_TRANSFER) && EBM_RAIL_TRANSFER
#include "R48Transfer.h"
#endif

#include "AlpineRun.h"
#include "RailCoach.h"
#include "RailData.h"
#include "RailCamera.h"
#include "RailVista.h"
#include "RailBoards.h"
#include "RailPlatforms.h"
#include "RailEntrance.h"
#include "RailEnds.h"
#include "RailTickets.h"
#include "RailEntry.h"
#include "RailProtection.h"
#include "RailJourneys.h"
#include "RailTimetable.h"
#include "Camera/CameraTypes.h"
#include "Camera/CameraComponent.h"
#include "Components/LightComponent.h"
#include "UObject/UObjectGlobals.h"
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
#include "R48Ground.h"
#include "ProceduralMeshComponent.h"
#include "R48Stock.h"
#include "R48Cab.h"
#include "R48ViewTour.h"
#include "R48RunProfile.h"
#include "R48Controls.h"
#include "R48Film.h"
#include "R48Deck.h"
#include "R48RouteUI.h"
#include "Engine/Texture2D.h"
#include "Misc/App.h"
#include "Engine/GameViewportClient.h"
#include "InputKeyEventArgs.h"
#include "HAL/PlatformTime.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#endif
#if defined(EBM_RAIL_COIL) && EBM_RAIL_COIL
#include "R48Coil.h"
#endif
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/SkyLight.h"
#include "Components/SkyLightComponent.h"
#include "EngineUtils.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/Package.h"
#include "HAL/PlatformMisc.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/UnrealType.h"

DEFINE_LOG_CATEGORY_STATIC(LogEBMR48,Log,All);

namespace EBMNativeR48
{
using namespace EBMAlpine;

#if defined(EBM_RAIL_COIL) && EBM_RAIL_COIL && defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
constexpr bool PrivateTrial=true;
#else
constexpr bool PrivateTrial=false;
#endif
FVector TrialOrigin(){return FVector(0.,0.,EBMRailEntry::height(PrivateTrial));}

bool Allowed(const UWorld* World)
{
    if (!World || World->GetNetMode()!=NM_Standalone) return false;
    const FString Name=World->GetPackage()->GetName();
    return (!PrivateTrial && Name==TEXT("/Game/Alpine/Survey/L_R48_Passenger_01")) ||
        (Name==TEXT("/Engine/Maps/Entry") && FParse::Param(FCommandLine::Get(),TEXT("EBMRailBench")));
}

// Only tests launched with all three opt-ins can close their own game instance.
// Never request exit from an editor, PIE session or manual ride.
void EndScript(const UWorld* World)
{
    if (Allowed(World) && World->WorldType==EWorldType::Game &&
        FParse::Param(FCommandLine::Get(),TEXT("EBMRailExit")) &&
        (FParse::Param(FCommandLine::Get(),TEXT("EBMRailSmoke")) ||
         FParse::Param(FCommandLine::Get(),TEXT("EBMRailFull")) ||
         FParse::Param(FCommandLine::Get(),TEXT("EBMRailMatrix")) ||
         FParse::Param(FCommandLine::Get(),TEXT("EBMRailControls")) ||
         FParse::Param(FCommandLine::Get(),TEXT("EBMRailViews"))))
        FPlatformMisc::RequestExit(false);
}

FVector Point(Position P){return FVector(P.x,P.y,P.z);}
FRotator Angles(Orientation Pose){return FRotator(Pose.pitch,Pose.yaw,0.);}
FString Station(int32 Index)
{
    return Index>=0 && Index<NumStations ? FString(UTF8_TO_TCHAR(Names[Index])) : FString(TEXT("Platform"));
}
AEBMGornergratRail* Find(UWorld* World)
{
    const auto* Mode=World ? World->GetAuthGameMode<AEBMGornergratMode>() : nullptr;
    return Mode ? Mode->Railway.Get() : nullptr;
}
FString Clock(double Seconds)
{
    const int32 Total=FMath::Max(0,FMath::CeilToInt(Seconds-1.e-7));
    return FString::Printf(TEXT("%02d:%02d"),Total/60,Total%60);
}
FLinearColor Colour(uint32 Rgb)
{
    return FLinearColor::FromSRGBColor(FColor(static_cast<uint8>(Rgb>>16),static_cast<uint8>(Rgb>>8),
                                              static_cast<uint8>(Rgb),255));
}
constexpr uint32 RailPaint[] = {
    0x939d9e,0x685a4c,0x4c392e,0x645c55,0x424b4c,0x343d3e,0xa09b90,
    0x635f5b,0x173441,0x75442d,0x50707e,0xe9b332,0xf6fbff
};
constexpr uint32 CarPaint[] = {
    0xcf4919,0xdbe1e0,0x686f70,0x151c22,0x374e59,0xa9b9be,0x22272b,
    0xf7f6ee,0xbc3021,0x22445a,0xe8ece8,0x4a5154,0xffe8c0
};

struct Batch
{
    int32 Part=-1,Style=-1;
    uint32 Swatch=0;
    bool Solid=false;
    TArray<FTransform> Rows;
};

struct ActionBox
{
    FBox2D Bounds;
    ER48Command Action;
};

struct Fare
{
    // Only the isolated pilot has a separate, non-persistent test purse.
    // A native wallet selected explicitly must exist and be an int32.
    int32 TrialPounds=12;
    bool bPlayerWallet=false;
    bool Read(ACharacter& Hero,int32& Amount) const
    {
        if (!bPlayerWallet) { Amount=TrialPounds; return true; }
        const auto* Property=FindFProperty<FIntProperty>(Hero.GetClass(),TEXT("Money"));
        if (!Property) return false;
        Amount=Property->GetPropertyValue_InContainer(&Hero);
        return Amount>=0;
    }
    bool Commit(ACharacter& Hero,int32 Before,int32 After)
    {
        int32 Now=0;
        if (!Read(Hero,Now) || Now!=Before || After<0) return false;
        if (!bPlayerWallet) {TrialPounds=After; return true;}
        auto* Property=FindFProperty<FIntProperty>(Hero.GetClass(),TEXT("Money"));
        if (!Property) return false;
        Property->SetPropertyValue_InContainer(&Hero,After);
        return true;
    }
};

FVector WalkOffset(const Line& Track, int32 Stop, double Along=485., double Lateral=360.)
{
    return Point(Track.station(Stop).platform(Along,Lateral));
}
} // namespace EBMNativeR48

#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
#include "R48RouteUI.inl"
#endif

struct FR48Runtime
{
    EBMAlpine::Line Track;
    EBMAlpine::Service Train;
    EBMNativeR48::Fare Purse;
    EBMRailTickets::HomeTicket Homeward;
    EBMRailCamera::Head Optics;
    EBMRailPlatforms::PassengerCar Car;
    int32 PressDoor=0;
    int PeakIndex=-1;
    bool bVistaReady=false;
    EBMRailVista::Offer VisibleVista,PressVista;
    EBMRailVista::Offer PeakAction() const
    {
        if(!bVistaReady || bRoute || Caution.warning || Caution.stopped)return {};
        return EBMRailVista::offer(Train,Track,PeakIndex);
    }
    void EndPeak()
    {
        if(PeakIndex<0)return;
        PeakIndex=-1;
        Pressed.Reset();
        Buttons.Reset();
    }
    EBMRailProtection::Signal Caution;
    EBMRailTimetable::Audit Timetable;
    int32 ReturnStop=0,PassengerWay=1;
    bool bScenic=false,bCab=false,bSignals=false,bCabStudy=false,bRoute=false,bCompact=false;
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
    TSharedPtr<FR48Stock> Polaris;
    FString ViewFolder,PendingFrame;
    int32 SettledFrames=0;
    R48RunProfile::Run Profile;
    R48Deck::Crossing Crossing;
    R48Deck::Excursion AccessWalk;
#if defined(EBM_RAIL_TRANSFER) && EBM_RAIL_TRANSFER
    bool bExitWalk=false,bRampBlocked=false,bExitQAInput=false;
#endif
    bool bPlatformStudy=false,bRouteStudy=false,bRampStudy=false,bMeasureB=false,bPanorama=false;
    int32 PlatformStep=0,WalkFrames=0;
    bool bWalkMap=false;
    R48RouteUI::Locator PaintedWalk{};
    R48Film::Capture Film;
    TArray<FString> FilmLog;
    struct FInputTrial
    {
        FKey Key;
        bool bDown=false,bUp=false;
        int32 Stage=0,Keyboard=0,Gamepad=0,Panel=0;
        double Time=0.,Stable=0.;
    } Inputs;
    double FrameBoundary=0.;
    bool bPrepared=false;
#endif
#if defined(EBM_RAIL_COIL) && EBM_RAIL_COIL
    FR48CoilSeat Seat;
    EBMRailEntry::Gate Entry;
    static constexpr int32 Views=5;
#else
    static constexpr int32 Views=4;
#endif
    TWeakObjectPtr<USceneComponent> Parts[7];
    TWeakObjectPtr<ACharacter> Passenger;
    TArray<EBMNativeR48::ActionBox> Buttons;
    TOptional<EBMRailTickets::Press> Pressed;
    TWeakObjectPtr<UTextRenderComponent> Destination[EBMAlpine::NumStations];
    TWeakObjectPtr<UTextRenderComponent> Departure[EBMAlpine::NumStations];
    TWeakObjectPtr<UTextRenderComponent> EntranceTimes[EBMAlpine::NumStations];
    EBMRailPlatforms::Notice Notices[EBMAlpine::NumStations]{};
    TWeakObjectPtr<UTextRenderComponent> UphillBoard;
    TWeakObjectPtr<UTextRenderComponent> DownhillBoard;
    TWeakObjectPtr<UTextRenderComponent> InteriorStop[2],InteriorStatus[2];
    EBMRailBoards::Board PreviousBoard{-1,-1,EBMRailBoards::State::Hold};
    FRotator OriginalView=FRotator::ZeroRotator;
    FVector OriginalSpot=FVector::ZeroVector;
    bool bPreviousTick=true,bPreviousCollision=true,bPreviousHidden=false;
    EMovementMode PreviousMode=MOVE_Walking;
    uint8 PreviousCustom=0;
    int32 Selected=5,Platform=-1,LastPlatform=-1,View=0,SignDirection=0;
    bool bReady=false,bQa=false,bAutomatic=false,bMatrix=false,bViews=false,bQaFinished=false;
    bool bControls=false;
    bool Scripted() const {return bQa || bAutomatic || bMatrix || bViews || bControls;}
    int32 QaStep=0,QaPurse=12;
    uint64 QaCalls=0;
    double QaTime=0.,QaWait=0.,RetryTime=0.,Now=0.,MessageUntil=0.;
    FString Message;
    void Tell(const FString& Text,double Duration=4.)
    {
        Message=Text; MessageUntil=Now+Duration;
    }
};

AEBMGornergratRail::AEBMGornergratRail()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickGroup=TG_PostPhysics;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("RailRoot")));
}

bool AEBMGornergratRail::MakeGeometry()
{
    using namespace EBMNativeR48;
    UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Basic=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (!Cube || !Basic) return false;
    auto& R=*Run;
    for (auto& Part:R.Parts)
    {
        auto* Anchor=NewObject<USceneComponent>(this,NAME_None,RF_Transient);
        AddInstanceComponent(Anchor);
        Anchor->SetupAttachment(GetRootComponent());
        Anchor->SetMobility(EComponentMobility::Movable);
        Anchor->RegisterComponent();
        Part=Anchor;
    }
    TMap<int32,Batch> Groups;
    const auto Add=[&Groups](int32 Part, int32 Material, bool bSolid, uint32 Swatch,
                             const FVector& P, const FRotator& Rot, const FVector& Size)
    {
        const int32 Key=100*(Part+1)+Material+(bSolid?50:0);
        auto& G=Groups.FindOrAdd(Key);
        G.Part=Part;
        G.Style=Material;
        G.Swatch=Swatch;
        G.Solid=bSolid;
        G.Rows.Emplace(Rot,P,Size*.01);
    };
    const auto Civil=EBMRailData::buildStructures();
    const auto Stock=EBMCoach::build();
    if (Civil.empty() || Stock.empty()) return false;
    bool bArtist=false;
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
    bArtist=FParse::Param(FCommandLine::Get(),TEXT("EBMRailPolaris"));
    if (bArtist)
    {
        R.Polaris=MakeShared<FR48Stock>();
        if (!R.Polaris->Install(*this,R.Track,R.Parts,*Cube,*Basic)) return false;
        R.bSignals=R.Polaris->HasSignals();
        R.bVistaReady=R.Polaris->UsesGlass() && FParse::Param(FCommandLine::Get(),TEXT("EBMRailPBR"));
    }
#endif
    // Only the prepared detailed trial uses translucent shelter panes.
    // Preserve a basic, opaque palette when generated finishes are absent.
    UMaterialInterface* ShelterGlass=nullptr;
    UMaterialInterface* StationMetal=nullptr;
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
    if(bArtist && FParse::Param(FCommandLine::Get(),TEXT("EBMRailPBR")))
    {
        ShelterGlass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/RailTrial/Finishes/M_R48_Glass.M_R48_Glass"));
        StationMetal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/RailTrial/Finishes/M_R48_Paint.M_R48_Paint"));
        if(!ShelterGlass || !StationMetal)return false;
    }
#endif
    int32 PaneCount=0,EntrancePieces=0;
    int32 Walkable=0;
    for (const auto& Box:Civil)
    {
        const int32 M=static_cast<int32>(Box.finish);
        const bool bWalk=EBMInfra::walkable(Box);
        if (bWalk) ++Walkable;
        const bool bSolid=EBMInfra::blocksWalker(Box);
        const FRotator OrientationInWorld(Box.pitch,Box.yaw,Box.roll);
        FVector Centre(Box.x,Box.y,Box.z);
        double Height=Box.height;
        if (bArtist && Box.finish==EBMInfra::Finish::Rack)
        {
            // Leave the trough below the rotating pinions. The ring of
            // teeth adds crests up to 7 cm at the correct 12 cm pitch.
            Centre+=OrientationInWorld.RotateVector(FVector(0.,0.,2.4))-FVector(0.,0.,4.8);
            Height-=4.8;
        }
        const bool bPane=Box.finish==EBMInfra::Finish::Glass && Box.height>60.;
        if(bPane)++PaneCount;
        Add(-1,bPane?EBMRailEntrance::Glass:M,bSolid,
            bPane && ShelterGlass ? EBMRailEntrance::Glazing:RailPaint[M],
            Centre,OrientationInWorld,FVector(Box.length,Box.width,Height));
    }
    if (Walkable!=12 || PaneCount!=20) return false;
    // Locate every marking on the same sloped plane as the two walkable
    // deck meshes. New trim and paint have no collision or walkable faces.
    for (int32 S=0;S<NumStations;++S)
    {
        namespace Stops=EBMRailPlatforms;
        const auto Pose=R.Track.station(S);
        const EBMRailMotion::Basis Local(Pose);
        const auto Insert=[&](const Stops::Part& Item,double Along)
        {
            const int32 Tint=static_cast<int32>(Item.paint);
            const auto Origin=Local.world({Item.x+Along,Item.y,Item.z});
            Add(-1,30+Tint,false,Stops::Colour[Tint],Point(Origin)+FVector(0.,0.,58.),
                Angles(Pose),FVector(Item.length,Item.width,Item.height));
        };
        for (const auto& Piece:Stops::Sign) Insert(Piece,Stops::platformCentre(S));
        Stops::markings(Pose.pitch,[&](const Stops::Part& Piece){Insert(Piece,0.);});
        namespace Entrance=EBMRailEntrance;
        Entrance::build(Pose,S,[&](const Entrance::Part& Item)
        {
            const int32 Tone=static_cast<int32>(Item.paint);
            const auto At=Entrance::mount(Pose,Item.x,Item.y,Item.z);
            Add(-1,Entrance::Start+Tone,Item.solid,Entrance::Tints[Tone],Point(At),
                FRotator(0.,Pose.yaw,0.),FVector(Item.length,Item.width,Item.height));
            ++EntrancePieces;
        });
    }
    int32 EndPieces=0,EndLights=0,Saddles=0,Clamps=0;
    for (const int32 S : {0,NumStations-1})
    {
        const bool bBuilt=EBMRailEnds::build(R.Track,S,[&](const EBMRailEnds::Part& Item)
        {
            const int32 Tone=static_cast<int32>(Item.paint);
            Add(-1,EBMRailEntrance::Start+Tone,Item.solid,EBMRailEntrance::Tints[Tone],
                Point(Item.pose.point),Angles(Item.pose),Point(Item.size));
            if (Item.role==EBMRailEnds::Role::RedLight) ++EndLights;
            if (Item.role==EBMRailEnds::Role::Shoe) ++Saddles;
            if (Item.role==EBMRailEnds::Role::Clamp) ++Clamps;
            ++EndPieces;
        });
        if (!bBuilt) return false;
    }
    if (EndLights!=4 || Saddles!=4 || Clamps!=4) return false;
    for (const auto& Box:Stock)
    {
        if (bArtist) break;
        const int32 M=static_cast<int32>(Box.finish);
        if (Box.part<0 || Box.part>6) return false;
        Add(Box.part,M,false,CarPaint[M],FVector(Box.x,Box.y,Box.z),
            FRotator(Box.pitch,Box.yaw,Box.roll),FVector(Box.length,Box.width,Box.height));
    }
    for (int32 P=0;P<2;++P)
    {
        const double End=P==0?1.:-1.;
        int32 PaintIndex=20;
        for (const auto& Detail:EBMRailBoards::Panels)
        {
            Add(P,PaintIndex++,false,Detail.rgb,FVector(Detail.x*End,Detail.y*End,Detail.z),
                FRotator::ZeroRotator,FVector(Detail.depth,Detail.width,Detail.height));
        }
    }
    TMap<uint32,UMaterialInstanceDynamic*> Colours;
    for (const auto& Pair:Groups)
    {
        const auto& G=Pair.Value;
        auto* ISM=NewObject<UInstancedStaticMeshComponent>(this,NAME_None,RF_Transient);
        AddInstanceComponent(ISM);
        USceneComponent* Parent=G.Part<0 ? GetRootComponent() : R.Parts[G.Part].Get();
        ISM->SetupAttachment(Parent);
        ISM->SetMobility(EComponentMobility::Movable);
        ISM->SetStaticMesh(Cube);
        ISM->SetCanEverAffectNavigation(false);
        ISM->SetGenerateOverlapEvents(false);
        ISM->SetCollisionEnabled(G.Solid ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
        if (G.Solid) ISM->SetCollisionResponseToAllChannels(ECR_Block);
        namespace Entrance=EBMRailEntrance;
        const bool bPane=G.Part<0 && G.Style==Entrance::Glass;
        const bool bPaint=G.Part<0 && G.Style>=Entrance::Start &&
            G.Style<Entrance::Start+static_cast<int32>(Entrance::Paint::Count);
        const bool bClear=bPane && ShelterGlass;
        UMaterialInterface* MaterialParent=bClear ? ShelterGlass : (bPaint && StationMetal ? StationMetal:Basic);
        const uint32 Key=G.Swatch|(bClear?0x01000000u:bPaint?0x02000000u:0u);
        auto*& Paint=Colours.FindOrAdd(Key);
        if (!Paint)
        {
            Paint=UMaterialInstanceDynamic::Create(MaterialParent,this);
            if (!Paint) return false;
            Paint->SetVectorParameterValue(TEXT("Color"),Colour(G.Swatch));
            if(bClear)
            {
                Paint->SetScalarParameterValue(TEXT("R48Roughness"),.102f);
                if(!FMath::IsNearlyEqual(Paint->K2_GetScalarParameterValue(TEXT("R48Roughness")),.102f))
                    return false;
            }
            else if(bPaint && StationMetal)
            {
                const auto Tint=static_cast<Entrance::Paint>(G.Style-Entrance::Start);
                const bool bAlloy=Tint==Entrance::Paint::Steel || Tint==Entrance::Paint::Zinc;
                Paint->SetScalarParameterValue(TEXT("R48Metallic"),bAlloy?.68f:.02f);
                Paint->SetScalarParameterValue(TEXT("R48Roughness"),Tint==Entrance::Paint::Snow?.89f:.38f);
                const float Glow=Tint==Entrance::Paint::Lamp?1.65f:Tint==Entrance::Paint::EndRed?2.8f:0.f;
                Paint->SetScalarParameterValue(TEXT("Glow"),Glow);
            }
        }
        ISM->SetMaterial(0,Paint);
        ISM->SetCastShadow(!bClear && (G.Part>=0 || G.Solid || G.Swatch==RailPaint[4]));
        if (G.Part<0) ISM->SetCullDistances(85000,125000);
        ISM->AddInstances(G.Rows,false,false,false);
        ISM->RegisterComponent();
    }
    // Two query-only body envelopes keep pedestrians outside the waiting
    // vehicle while all 1,000+ decorative boxes stay free of body instances.
    for (int32 P=0; P<2; ++P)
    {
        auto* Guard=NewObject<UBoxComponent>(this,NAME_None,RF_Transient);
        AddInstanceComponent(Guard);
        Guard->SetupAttachment(R.Parts[P].Get());
        Guard->SetRelativeLocation(FVector(P==0?827.:-827.,0.,179.));
        Guard->SetBoxExtent(FVector(820.,132.,152.));
        Guard->SetGenerateOverlapEvents(false);
        Guard->SetCanEverAffectNavigation(false);
        Guard->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Guard->SetCollisionResponseToAllChannels(ECR_Ignore);
        Guard->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
        Guard->RegisterComponent();
    }
    const auto Label=[&](USceneComponent* Parent,const FVector& P,const FRotator& Rot,
                         const FString& Text,float Size)
    {
        auto* Nameplate=NewObject<UTextRenderComponent>(this,NAME_None,RF_Transient);
        AddInstanceComponent(Nameplate);
        Nameplate->SetupAttachment(Parent);
        Nameplate->SetRelativeLocationAndRotation(P,Rot);
        Nameplate->SetWorldSize(Size);
        Nameplate->SetHorizontalAlignment(EHTA_Center);
        Nameplate->SetVerticalAlignment(EVRTA_TextCenter);
        Nameplate->SetTextRenderColor(FColor(246,247,234));
        Nameplate->SetText(FText::FromString(Text));
        Nameplate->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Nameplate->RegisterComponent();
        return Nameplate;
    };
    for (int32 S=0;S<EBMAlpine::NumStations;++S)
    {
        const auto Pose=R.Track.station(S);
        namespace Stops=EBMRailPlatforms;
        const EBMRailMotion::Basis Local(Pose);
        const auto Place=[&](double X,double Y,double Z)
        {
            return Point(Local.world({X,Y,Z}))+FVector(0.,0.,58.);
        };
        const FRotator Face(0.,Pose.yaw-90.,-Pose.pitch);
        const auto Row=[&](double Height,float Size)
        {
            auto* Sign=Label(GetRootComponent(),Place(Stops::platformCentre(S),Stops::FaceY,Height),
                             Face,TEXT("R48"),Size);
            Sign->SetCullDistance(11500.f);
            Sign->SetCastShadow(false);
            return Sign;
        };
        R.Destination[S]=Row(Stops::NameZ,19.f);
        R.Departure[S]=Row(Stops::ClockZ,17.f);
        const auto Up=(Angles(Pose).Quaternion()*FRotator(90.,90.,0.).Quaternion()).Rotator();
        for (int32 Side:{-1,1})
        {
            const double X=Side*Stops::Door/std::cos(Pose.pitch/DegPerRad);
            auto* Mark=Label(GetRootComponent(),Place(X,Stops::LetterY,1.05),Up,
                             Side>0?TEXT("A"):TEXT("B"),43.f);
            Mark->SetCullDistance(4800.f);
            Mark->SetCastShadow(false);
        }
        namespace Entrance=EBMRailEntrance;
        const auto Panel=[&](double Sign,double Z,float Height,const FString& Text)
        {
            const auto Pos=Entrance::mount(Pose,Sign*Entrance::TypeX,
                Entrance::Side+Sign*(Entrance::TextFace-Entrance::Side),Z);
            auto* RowText=Label(GetRootComponent(),Point(Pos),FRotator(0.,Pose.yaw+90.*Sign,0.),
                                Text,Height);
            const double Width=FMath::Max(1.,FMath::Abs(static_cast<double>(RowText->GetTextLocalSize().Y)));
            RowText->SetRelativeScale3D(FVector(1.,FMath::Min(1.,Entrance::TypeWidth/Width),1.));
            RowText->SetCullDistance(12500.f);
            RowText->SetCastShadow(false);
            return RowText;
        };
        Panel(1.,Entrance::Title,35.f,Station(S));
        R.EntranceTimes[S]=Panel(1.,Entrance::Detail,20.f,TEXT("R48"));
        const TCHAR* ExitText=TEXT("Ausgang / Exit");
#if defined(EBM_RAIL_TRANSFER) && EBM_RAIL_TRANSFER
        if(S==0 && UR48TransferInstance::Active(GetWorld()))ExitText=TEXT("High Ridge / Exit");
#endif
        Panel(-1.,Entrance::Title,32.f,ExitText);
        Panel(-1.,Entrance::Detail,20.f,FString::Printf(TEXT("%s    %d m"),*Station(S),Entrance::elevation(Pose)));
        for (double X:{-1690.,1690.})
        {
            const auto P=Pose.platform(X,600.,263.);
            Label(GetRootComponent(),Point(P),FRotator(0.,Pose.yaw-90.,-Pose.pitch),
                  Station(S),23.f);
            auto* Rear=Label(GetRootComponent(),Point(Pose.platform(X,611.5,263.)),
                             FRotator(0.,Pose.yaw+90.,Pose.pitch),Station(S),23.f);
            const double Width=FMath::Max(1.,FMath::Abs(static_cast<double>(Rear->GetTextLocalSize().Y)));
            Rear->SetRelativeScale3D(FVector(1.,FMath::Min(1.,174./Width),1.));
            Rear->SetCullDistance(8800.f);
            Rear->SetCastShadow(false);
        }
    }
    for (int32 P=0;P<2;++P)
    {
        const double End=P==0?1.:-1.;
        const auto IntoCar=FRotator(0.,P==0?180.:0.,0.);
        using namespace EBMRailBoards;
        R.InteriorStop[P]=Label(R.Parts[P].Get(),FVector(TextX*End,0.,NameZ),IntoCar,TEXT("R48"),18.f);
        auto* Caption=Label(R.Parts[P].Get(),FVector(TextX*End,0.,StatusZ),IntoCar,TEXT("R48"),10.5f);
        Caption->SetTextRenderColor(FColor(255,197,85));
        R.InteriorStatus[P]=Caption;
    }
    double DisplayX=bArtist?1680.3:1682.8;
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
    if (R.bSignals) DisplayX=R48Cab::TextX;
#endif
    R.UphillBoard=Label(R.Parts[0].Get(),FVector(DisplayX,0.,323.),FRotator::ZeroRotator,TEXT("R48"),10.5f);
    R.DownhillBoard=Label(R.Parts[1].Get(),FVector(-DisplayX,0.,323.),FRotator(0.,180.,0.),TEXT("R48"),10.5f);
    UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_TERMINI stops=2 shoes=%d lamps=%d clamps=%d pieces=%d"),
           Saddles,EndLights,Clamps,EndPieces);
    UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_ENTRANCE stations=6 signs=12 panes=%d clear=%d pieces=%d"),
           PaneCount,ShelterGlass?1:0,EntrancePieces);
    UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_GEOMETRY fixed=%d train=%d batches=%d walkable=%d"),
           static_cast<int32>(Civil.size()),bArtist ? 0:static_cast<int32>(Stock.size()),Groups.Num(),Walkable);
    return true;
}

void AEBMGornergratRail::BeginPlay()
{
    Super::BeginPlay();
    if (!EBMNativeR48::Allowed(GetWorld()) || !GetWorld()->GetAuthGameMode<AEBMGornergratMode>()) return;
    Run=MakeShared<FR48Runtime>();
    auto& R=*Run;
    R.Track=EBMRailData::makeLine();
    R.bQa=FParse::Param(FCommandLine::Get(),TEXT("EBMRailSmoke"));
    R.bAutomatic=FParse::Param(FCommandLine::Get(),TEXT("EBMRailFull"));
    R.bMatrix=FParse::Param(FCommandLine::Get(),TEXT("EBMRailMatrix"));
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
    if (FParse::Param(FCommandLine::Get(),TEXT("EBMRailControls")))
    {
        const TCHAR* Args=FCommandLine::Get();
        if (R.Scripted() || GetWorld()->WorldType!=EWorldType::Game ||
            GetWorld()->GetPackage()->GetName()!=TEXT("/Engine/Maps/Entry") ||
            !FParse::Param(Args,TEXT("EBMRailExit")) || !FParse::Param(Args,TEXT("unattended")) ||
            FParse::Param(Args,TEXT("EBMRailConnect")) || FParse::Param(Args,TEXT("EBMRailViews")) ||
            FParse::Param(Args,TEXT("EBMRailTimetable")))
        {
            UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL invalid controls request"));
            EBMNativeR48::EndScript(GetWorld());
            return;
        }
        R.bControls=true;
        R.Purse.TrialPounds=2*EBMAlpine::Service::Ticket;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("EBMRailTimetable")))
    {
        if (!R.bAutomatic || R.bQa || R.bMatrix || GetWorld()->WorldType!=EWorldType::Game ||
            GetWorld()->GetPackage()->GetName()!=TEXT("/Engine/Maps/Entry") ||
            !FParse::Param(FCommandLine::Get(),TEXT("EBMRailExit")))
        {
            UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL invalid timetable request"));
            EBMNativeR48::EndScript(GetWorld());
            return;
        }
        R.Timetable.enabled=true;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("EBMRailViews")))
    {
        FString Token;
        FGuid Id;
        if (R.Scripted() || GetWorld()->WorldType!=EWorldType::Game ||
            GetWorld()->GetPackage()->GetName()!=TEXT("/Engine/Maps/Entry") ||
            !FParse::Param(FCommandLine::Get(),TEXT("EBMRailExit")) ||
            !FParse::Value(FCommandLine::Get(),TEXT("EBMRailProof="),Token) ||
            !FGuid::ParseExact(Token,EGuidFormats::Digits,Id) || !Id.IsValid())
        {
            UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL invalid isolated view request"));
            EBMNativeR48::EndScript(GetWorld());
            return;
        }
        R.ViewFolder=FPaths::ConvertRelativePathToFull(FPaths::Combine(
            FPaths::ProjectSavedDir(),TEXT("R48"),TEXT("Views"),Id.ToString(EGuidFormats::Digits)));
        if (IFileManager::Get().DirectoryExists(*R.ViewFolder) ||
            !IFileManager::Get().MakeDirectory(*R.ViewFolder,true))
        {
            UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL fresh view folder required"));
            EBMNativeR48::EndScript(GetWorld());
            return;
        }
        R.bViews=true;
        R.bCabStudy=FParse::Param(FCommandLine::Get(),TEXT("EBMRailCabStudy"));
        R.Profile.enabled=FParse::Param(FCommandLine::Get(),TEXT("EBMRailProfile"));
        R.Film.Enabled=FParse::Param(FCommandLine::Get(),TEXT("EBMRailFilm"));
        R.bRampStudy=FParse::Param(FCommandLine::Get(),TEXT("EBMRailRamps"));
        R.bWalkMap=FParse::Param(FCommandLine::Get(),TEXT("EBMRailWalkMap"));
        if (R.bWalkMap && !R.bRampStudy)
        {
            UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL WalkMap requires Ramps"));
            EBMNativeR48::EndScript(GetWorld());
            return;
        }
        R.bPlatformStudy=R.bRampStudy || FParse::Param(FCommandLine::Get(),TEXT("EBMRailPlatforms"));
        R.bRouteStudy=FParse::Param(FCommandLine::Get(),TEXT("EBMRailRouteStudy"));
        const bool bScan=FParse::Param(FCommandLine::Get(),TEXT("EBMRailSeatScan"));
#if defined(EBM_RAIL_COIL) && EBM_RAIL_COIL
        R.bMeasureB=R.bPlatformStudy && bScan && FParse::Param(FCommandLine::Get(),TEXT("EBMRailPolaris")) &&
                      FParse::Param(FCommandLine::Get(),TEXT("EBMRailFitted"));
#endif
        R.bPanorama=FParse::Param(FCommandLine::Get(),TEXT("EBMRailPanorama"));
        if (R.bPanorama && (R.bPlatformStudy || R.bRouteStudy || R.Profile.enabled || R.bCabStudy ||
            R.Film.Enabled || bScan || FParse::Param(FCommandLine::Get(),TEXT("EBMRailConnect")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("unattended")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("EBMRailPolaris")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("EBMRailPBR"))))
        {
            UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL invalid panorama request"));
            EBMNativeR48::EndScript(GetWorld());
            return;
        }
        if ((R.bPlatformStudy || R.bRouteStudy) && (R.Profile.enabled || R.bCabStudy || R.Film.Enabled ||
            (R.bPlatformStudy && R.bRouteStudy) ||
            (bScan && !R.bMeasureB) || FParse::Param(FCommandLine::Get(),TEXT("EBMRailConnect")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("unattended"))))
        {
            UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL invalid platform request"));
            EBMNativeR48::EndScript(GetWorld());
            return;
        }
        if (R.Film.Enabled)
        {
            const TCHAR* Args=FCommandLine::Get();
            if (R.Profile.enabled || R.bCabStudy || FParse::Param(Args,TEXT("EBMRailSeatScan")) ||
                !FParse::Param(Args,TEXT("unattended")) || !FParse::Param(Args,TEXT("EBMRailPolaris")) ||
                !FParse::Param(Args,TEXT("EBMRailPBR")) || !FParse::Param(Args,TEXT("EBMRailForest")) ||
                FParse::Param(Args,TEXT("EBMRailConnect")))
            {
                UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL invalid film request"));
                EBMNativeR48::EndScript(GetWorld());
                return;
            }
            // Only in this one-use, unattended standalone game process.
            FApp::SetFixedDeltaTime(R48Film::Step);
            FApp::SetUseFixedTimeStep(true);
            R.FilmLog.Reserve(R48Film::Total);
        }
    }
#endif
    EBMAlpine::Pace TravelPace=EBMAlpine::Pace::Timetable;
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
    // A manual choice in the disposable trial only. Keep timing in the
    // service so cutovers inside a frame, forecasts and transfers agree.
    if (FParse::Param(FCommandLine::Get(),TEXT("EBMRailFast5")))
    {
        if (R.Scripted() || R.Timetable.enabled || GetWorld()->WorldType!=EWorldType::Game ||
            GetWorld()->GetPackage()->GetName()!=TEXT("/Engine/Maps/Entry") ||
            FParse::Param(FCommandLine::Get(),TEXT("unattended")) ||
            FParse::Param(FCommandLine::Get(),TEXT("EBMRailExit")))
        {
            UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL Fast5 requires a manual trial"));
            EBMNativeR48::EndScript(GetWorld());
            return;
        }
        TravelPace=EBMAlpine::Pace::Preview5;
    }
#endif
    const bool LineReady=R.Train.start(R.Track,TravelPace);
    if (R.bMatrix) R.Purse.TrialPounds=EBMRailJourneys::Budget;
    R.Purse.bPlayerWallet=!R.Scripted() && !GetWorld()->GetMapName().EndsWith(TEXT("Entry")) &&
        FParse::Param(FCommandLine::Get(),TEXT("EBMRailUseWallet"));
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
    R.Homeward.enabled=!R.Purse.bPlayerWallet &&
        GetWorld()->GetPackage()->GetName()==TEXT("/Engine/Maps/Entry");
#endif
#if defined(EBM_RAIL_TRANSFER) && EBM_RAIL_TRANSFER
    if (FParse::Param(FCommandLine::Get(),TEXT("EBMRailConnect")))
    {
        auto* Link=UR48TransferInstance::Active(GetWorld());
        R.bExitWalk=FParse::Param(FCommandLine::Get(),TEXT("EBMRailWalkExit"));
        if (!Link || R.Purse.bPlayerWallet ||
            (R.bExitWalk && (!R.bQa || R.bMatrix || R.bAutomatic || Link->LoopIndex()>=0 ||
                !FParse::Param(FCommandLine::Get(),TEXT("unattended")) ||
                !FParse::Param(FCommandLine::Get(),TEXT("EBMRailExit")))) ||
            !Link->Arrive(R.Purse.TrialPounds,R.Train,R.bCompact))
        {
            UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL invalid High Ridge transfer"));
            EBMNativeR48::EndScript(GetWorld());
            return;
        }
    }
#endif
    if (!LineReady || R.Train.pace()!=TravelPace || !MakeGeometry())
    {
        UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL geometry or line rejected"));
        EBMNativeR48::EndScript(GetWorld());
        return;
    }
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
    UTexture2D* GeneratedMap=nullptr;
    if (!R48Ground::Install(*this,GeneratedMap))
    {
        UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL trial surface missing or rejected"));
        EBMNativeR48::EndScript(GetWorld());
        return;
    }
    RoutePaper=GeneratedMap;
#endif
    if (TravelPace==EBMAlpine::Pace::Preview5)
    {
        const auto Quote=EBMRailTickets::quote(R.Train,R.Track,0,5);
        UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_FAST5 travel=5 doors=1 ride_seconds=%.3f"),Quote.ride);
    }
    R.bReady=true;
    PlaceTrain();
    UpdateBoards();
    if (!R.bReady) return;
    UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_READY stops=6 length_m=%.2f trial=%d"),
           (R.Track.stop.back()-R.Track.stop.front())*.01, R.Purse.bPlayerWallet ? 0:1);
}

void AEBMGornergratRail::PlaceTrain()
{
    using namespace EBMNativeR48;
    auto& R=*Run;
    const double D=R.Train.distance();
    auto Front=R.Track.coach(D,true);
    auto Back=R.Track.coach(D,false);
    const auto Mid=R.Track.centre(D);
    for (int32 Part=0;Part<7;++Part)
    {
        const auto& Pose=Part==6 ? Mid : (Part==1 || Part>=4 ? Back : Front);
        const double Travel=Part>=2 && Part<6 ? R.Train.door()*(Part%2==0?-90.:90.) : 0.;
        const auto Rot=Angles(Pose);
        const FVector Origin=Point(Pose.point)+Rot.RotateVector(FVector(Travel,0.,0.));
        if (auto* Object=R.Parts[Part].Get())
            Object->SetRelativeLocationAndRotation(Origin,Rot,false,nullptr,ETeleportType::TeleportPhysics);
    }
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
    if (R.Polaris && !R.Polaris->Place(R.Track,D,R.Train.door(),R.Train.way()))
    {
        UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL rolling stock pose at %.3f"),D);
        if (R.Passenger.IsValid()) RestorePassenger(R.OriginalSpot);
        R.bReady=false;
        EndScript(GetWorld());
        return;
    }
#endif
    if (R.SignDirection!=R.Train.way())
    {
        R.SignDirection=R.Train.way();
        const FText Destination=FText::FromString(R.SignDirection>0 ? TEXT("R48 GORNERGRAT") : TEXT("R48 ZERMATT"));
        if (R.UphillBoard.IsValid()) R.UphillBoard->SetText(Destination);
        if (R.DownhillBoard.IsValid()) R.DownhillBoard->SetText(Destination);
    }
}

void AEBMGornergratRail::UpdateBoards()
{
    using namespace EBMNativeR48;
    auto& R=*Run;
    auto Info=EBMRailBoards::read(R.Train);
    if (R.Caution.warning)
    {
        Info.state=EBMRailBoards::State::Hold;
        Info.seconds=0;
    }
    const auto Put=[](UTextRenderComponent* Label,const FText& Text,double Width)
    {
        if (!Label) return;
        Label->SetText(Text);
        const double Length=FMath::Max(1.,FMath::Abs(static_cast<double>(Label->GetTextLocalSize().Y)));
        Label->SetRelativeScale3D(FVector(1.,FMath::Min(1.,Width/Length),1.));
    };
    // The distant platforms have independent rounded arrival times.
    // Refresh only changed labels, even when the onboard clock agrees.
    for (int32 S=0;S<EBMAlpine::NumStations;++S)
    {
        using Stage=EBMRailPlatforms::State;
        const auto Next=EBMRailPlatforms::departure(R.Train,S,R.Caution.warning);
        if (Next==R.Notices[S]) continue;
        auto* Upper=R.Destination[S].Get();
        auto* Lower=R.Departure[S].Get();
        if (!Upper || !Lower) continue;
        if (Next.end!=R.Notices[S].end || R.Notices[S].state==Stage::Unknown)
        {
            const FString Terminus=Next.end<0 ? Station(S) : Station(Next.end);
            Put(Upper,FText::FromString(FString(TEXT("R48    "))+Terminus.ToUpper()),268.);
        }
        FString Detail;
        switch (Next.state)
        {
            case Stage::Due: Detail=FString(TEXT("ARRIVES   "))+Clock(Next.seconds); break;
            case Stage::Boarding: Detail=FString(TEXT("CLOSES   "))+Clock(Next.seconds); break;
            case Stage::Opening: Detail=TEXT("OPENING"); break;
            case Stage::Closing: Detail=TEXT("STAND CLEAR"); break;
            case Stage::Alighting: Detail=TEXT("LET RIDERS OFF"); break;
            case Stage::Held: Detail=TEXT("ON HOLD"); break;
            default: Detail=TEXT("IN SERVICE"); break;
        }
        Lower->SetTextRenderColor(Next.state==Stage::Boarding ? FColor(93,244,207):FColor(255,191,78));
        Put(Lower,FText::FromString(Detail),268.);
        if(auto* RampBoard=R.EntranceTimes[S].Get())
        {
            const FString RouteName=Next.end<0 ? TEXT("R48") : Station(Next.end);
            RampBoard->SetTextRenderColor(Next.state==Stage::Boarding ? FColor(93,244,207):FColor(255,196,91));
            Put(RampBoard,FText::FromString(RouteName+TEXT("   /   ")+Detail),EBMRailEntrance::TypeWidth);
        }
        R.Notices[S]=Next;
    }
    if (Info==R.PreviousBoard) return;
    using Status=EBMRailBoards::State;
    const TCHAR* Caption=Info.state==Status::Hold ? TEXT("HOLDING") :
        Info.state==Status::Next ? TEXT("NEXT") : Info.state==Status::Opening ? TEXT("OPENING") :
        Info.state==Status::Closing ? TEXT("CLOSING") : TEXT("OPEN");
    FString Top=FString(TEXT("R48  /  "))+Caption;
    if (Info.state!=Status::Hold) Top+=FString(TEXT("   "))+Clock(Info.seconds);
    const FText Name=FText::FromString(Station(Info.station));
    const FText Display=FText::FromString(Top);
    for (int32 P=0;P<2;++P)
    {
        if (Info.station!=R.PreviousBoard.station)
            Put(R.InteriorStop[P].Get(),Name,137.);
        Put(R.InteriorStatus[P].Get(),Display,129.);
    }
    R.PreviousBoard=Info;
}

bool AEBMGornergratRail::HasRider() const
{
    return Run && Run->bReady && Run->Train.riding() && Run->Passenger.IsValid();
}

bool AEBMGornergratRail::PlatformSpawn(FVector& Centre,FRotator& Facing) const
{
    if (!Run || !Run->bReady) return false;
    Centre=GetActorLocation()+EBMNativeR48::WalkOffset(Run->Track,0)+FVector(0.,0.,110.);
    Facing=FRotator(0.,Run->Track.station(0).yaw-90.,0.);
    return true;
}

bool AEBMGornergratRail::SafeExit(int32 Stop,FVector& Out,float Gap) const
{
    using namespace EBMNativeR48;
    if (!Run || !Run->bReady || Stop<0 || Stop>=NumStations) return false;
    ACharacter* Hero=Run->Passenger.Get();
    if (!Hero) Hero=UGameplayStatics::GetPlayerCharacter(this,0);
    if (!Hero || !Hero->GetCapsuleComponent() || !Hero->GetCharacterMovement()) return false;
    const auto* Cap=Hero->GetCapsuleComponent();
    const float Half=Cap->GetScaledCapsuleHalfHeight();
    const float Radius=Cap->GetScaledCapsuleRadius();
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(R48Platform),false,Hero);
    const FCollisionShape Shape=FCollisionShape::MakeCapsule(Radius,Half);
    // Both door landings are tested at full capsule size. A hit on a rock,
    // an unloading cell, the train shell or a roof is not an exit.
    const double Preferred=HasRider()?Run->Car.door():EBMRailPlatforms::Door;
    for (double X:{Preferred,-Preferred})
    for (double Y:{360.,425.,310.})
    {
        const FVector Foot=GetActorLocation()+WalkOffset(Run->Track,Stop,X,Y);
        FHitResult Hit;
        if (!GetWorld()->LineTraceSingleByChannel(Hit,Foot+FVector(0.,0.,64.),Foot-FVector(0.,0.,46.),
                                                   ECC_Pawn,Query) ||
            Hit.GetActor()!=this || !Hit.GetComponent() ||
            !Hit.GetComponent()->IsA<UInstancedStaticMeshComponent>() ||
            FMath::Abs(Hit.ImpactPoint.Z-Foot.Z)>4. ||
            !Hero->GetCharacterMovement()->IsWalkable(Hit)) continue;
        const FVector Candidate=Hit.ImpactPoint+FVector(0.,0.,Half+Gap);
        if (GetWorld()->OverlapBlockingTestByChannel(Candidate,FQuat::Identity,ECC_Pawn,Shape,Query)) continue;
        Out=Candidate;
        return true;
    }
    return false;
}

void AEBMGornergratRail::PrepareFirstPlatform()
{
#if defined(EBM_RAIL_COIL) && EBM_RAIL_COIL
    // One placement only, before gameplay. Never clear a fall, death or
    // disabled movement state. No recovery is performed during play.
    if (!Run || !Run->bReady || !Run->Entry.canPlace() || Run->Train.riding() ||
        Run->Train.arrivals()!=0 || Run->Purse.bPlayerWallet ||
        GetWorld()->GetPackage()->GetName()!=TEXT("/Engine/Maps/Entry") ||
        !GetActorLocation().Equals(EBMNativeR48::TrialOrigin(),.01))return;
    auto* Hero=UGameplayStatics::GetPlayerCharacter(this,0);
    auto* PC=Hero?Cast<APlayerController>(Hero->GetController()):nullptr;
    if (!PC || PC->GetPawn()!=Hero || !Hero->GetActorEnableCollision() ||
        !Hero->IsActorTickEnabled() || !Hero->GetCapsuleComponent())return;
    auto* Move=Hero->GetCharacterMovement();
    if(!Move || !Move->IsActive() || (!Move->IsMovingOnGround() && !Move->IsFalling()))return;
    FVector Target;
    if(!SafeExit(0,Target,static_cast<float>(EBMRailEntry::platformGap)))return;
    const auto Facing=FRotator(0.,Run->Track.station(0).yaw-90.,0.);
    Move->StopMovementImmediately();
    Move->ClearAccumulatedForces();
    if (!Hero->SetActorLocationAndRotation(Target,Facing,false,nullptr,ETeleportType::TeleportPhysics) &&
        !Hero->GetActorLocation().Equals(Target,.1))return;
    Run->Entry.placed=true;
    Move->SetMovementMode(MOVE_Walking);
    PC->SetControlRotation(FRotator(-9.,Facing.Yaw,0.));
    PC->SetViewTarget(Hero);
    UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_INITIAL stop=0 root_cm=%.0f gap_cm=%.2f"),
        GetActorLocation().Z,EBMRailEntry::platformGap);
#endif
}

void AEBMGornergratRail::MovePassenger()
{
    if (!HasRider()) return;
    auto& R=*Run;
    auto* Hero=R.Passenger.Get();
    const auto Pose=R.Car.frame(R.Track,R.Train.distance());
    const auto Facing=EBMNativeR48::Angles(Pose);
    const FVector Deck=GetActorLocation()+EBMNativeR48::Point(Pose.point)+Facing.RotateVector(FVector(485.,12.,58.));
    const double HH=Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    // Keep the original hero upright in the accessible vestibule. Its capsule
    // also carries the streaming source through the full route.
    Hero->SetActorLocationAndRotation(Deck+FVector(0.,0.,HH),FRotator(0.,Pose.yaw+90.,0.),
                                     false,nullptr,ETeleportType::TeleportPhysics);
}

void AEBMGornergratRail::RestorePassenger(const FVector& Exit)
{
    auto& R=*Run;
#if defined(EBM_RAIL_COIL) && EBM_RAIL_COIL
    if (!R.Seat.Stand())
        UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL seated mesh restoration"));
#endif
    if (auto* Hero=R.Passenger.Get())
    {
        const double Yaw=R.Track.station(R.Train.station()).yaw+90.;
        Hero->SetActorLocationAndRotation(Exit,FRotator(0.,Yaw,0.),false,nullptr,ETeleportType::TeleportPhysics);
        Hero->SetActorHiddenInGame(R.bPreviousHidden);
        Hero->SetActorEnableCollision(R.bPreviousCollision);
        Hero->SetActorTickEnabled(R.bPreviousTick);
        Hero->GetCharacterMovement()->StopMovementImmediately();
        Hero->GetCharacterMovement()->SetMovementMode(R.PreviousMode,R.PreviousCustom);
        if (auto* PC=Cast<APlayerController>(Hero->GetController()))
        {
            PC->SetControlRotation(R.OriginalView);
            PC->SetViewTarget(Hero);
        }
    }
    R.Passenger.Reset();
    R.View=0;
    R.bCab=false;
    R.EndPeak();
    R.Optics.reset();
    R.bScenic=false;
    R.bRoute=false;
    R.Pressed.Reset();
    R.Buttons.Reset();
    R.RetryTime=0.;
}

void AEBMGornergratRail::EndPlay(const EEndPlayReason::Type Reason)
{
    if (HasRider())
    {
        FVector Floor=Run->OriginalSpot;
        if (Run->Train.doorsOpen()) SafeExit(Run->Train.station(),Floor);
        RestorePassenger(Floor);
    }
#if defined(EBM_RAIL_COIL) && EBM_RAIL_COIL
    else if (Run && Run->Train.riding()) Run->Seat.Stand();
#endif
    Run.Reset();
    Super::EndPlay(Reason);
}

int32 AEBMGornergratRail::BoardingSide(ACharacter* Hero) const
{
    if(!Run || !Hero || !Hero->GetCapsuleComponent() || HasRider())return 0;
    const auto Feet=Hero->GetActorLocation()-GetActorLocation()-
        FVector(0.,0.,Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    return EBMRailPlatforms::boardingSide(Run->Track,Run->Platform,{Feet.X,Feet.Y,Feet.Z});
}

bool AEBMGornergratRail::AtReturnGate(ACharacter* Hero) const
{
#if defined(EBM_RAIL_TRANSFER) && EBM_RAIL_TRANSFER
    const auto* Link=UR48TransferInstance::Active(GetWorld());
    if(!Link || !Link->AtRail() || !Run || Run->Purse.bPlayerWallet || Run->Homeward.pausedAt>0 ||
       Run->Train.riding() || HasRider() || !UR48TransferInstance::ReadyToReturn(Hero))return false;
    const auto& Hit=Hero->GetCharacterMovement()->CurrentFloor.HitResult;
    if(Hit.GetActor()!=this)return false;
    const auto Feet=Hero->GetActorLocation()-GetActorLocation()-
        FVector(0.,0.,Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    const auto Choice=EBMRailPlatforms::returnGate(Run->Track,{Feet.X,Feet.Y,Feet.Z},Run->Platform,
        Run->ReturnStop,Cast<UProceduralMeshComponent>(Hit.GetComponent())!=nullptr,
        Cast<UInstancedStaticMeshComponent>(Hit.GetComponent())!=nullptr);
    return Choice!=EBMRailPlatforms::ReturnGate::None;
#else
    (void)Hero;
    return false;
#endif
}

void AEBMGornergratRail::Command(ER48Command Action)
{
    using namespace EBMNativeR48;
    if (!Run || !Run->bReady) return;
    auto& R=*Run;
    auto& T=R.Train;
#if defined(EBM_RAIL_COIL) && EBM_RAIL_COIL
    if (R.Entry.state!=EBMRailEntry::Status::Ready)return;
#endif
    auto* Hero=UGameplayStatics::GetPlayerCharacter(this,0);
    auto* PC=Hero ? Cast<APlayerController>(Hero->GetController()) : nullptr;
    if (!PC || !Hero->GetCharacterMovement() || !Hero->GetCapsuleComponent()) return;
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
    if (Action==ER48Command::Route)
    {
        if (!RoutePaper || (!R.bRoute && (R.Caution.warning || T.requestedExit() ||
            (!HasRider() && !Hero->GetCharacterMovement()->IsMovingOnGround()))))return;
        R.EndPeak();
        R.bRoute=!R.bRoute;
        R.Pressed.Reset();
        R.Buttons.Reset();
        return;
    }
    if (R.bRoute)
    {
        // The chart is a destination picker only. A hidden panel or key
        // cannot charge, skip, recover, transfer, or cancel a ticket.
        const bool Choice=(Action>=ER48Command::ToZermatt && Action<=ER48Command::ToGornergrat) ||
            Action==ER48Command::Next || Action==ER48Command::Previous;
        if (!Choice || R.Platform<0 || HasRider())return;
    }
#endif
    if (Action==ER48Command::TicketPanel)
    {
        if (HasRider()) return;
        R.bCompact=!R.bCompact;
        R.Pressed.Reset();
        R.Buttons.Reset();
        return;
    }
    if (Action==ER48Command::HighRidge)
    {
#if defined(EBM_RAIL_TRANSFER) && EBM_RAIL_TRANSFER
        if (auto* Link=UR48TransferInstance::Active(GetWorld()))
        {
            if ((!R.Scripted() || R.bExitQAInput) && !R.Purse.bPlayerWallet && !Link->InTransit() &&
                (!AtReturnGate(Hero) || !Link->Return(0,T.riding() || HasRider(),Hero,R.Purse.TrialPounds,T,R.bCompact)))
                R.Tell(TEXT("Use the doors or the exit ramp at Zermatt GGB."));
        }
#endif
        return;
    }
#if defined(EBM_RAIL_TRANSFER) && EBM_RAIL_TRANSFER
    if (auto* Link=UR48TransferInstance::Active(GetWorld()); Link && Link->InTransit())return;
#endif
    const auto Reject=[&R](Result Code)
    {
        switch (Code)
        {
        case Result::InsufficientFunds: R.Tell(TEXT("A ticket costs GBP 2. Check your balance.")); break;
        case Result::DoorsShut: R.Tell(TEXT("Wait until the doors are fully open.")); break;
        case Result::Unsafe: R.Tell(TEXT("Please stand clear of the doorway.")); break;
        case Result::BadDestination: R.Tell(TEXT("Choose a different destination.")); break;
        case Result::WrongDirection:
        case Result::WrongStop: R.Tell(TEXT("Choose Wait to catch the service in your direction.")); break;
        default: R.Tell(TEXT("The service is unavailable here.")); break;
        }
    };
    if (HasRider())
    {
        if (Hero!=R.Passenger.Get()) return;
        if (Action==ER48Command::Scenic)
        {
            R.bScenic=!R.bScenic;
            R.Pressed.Reset();
            R.Buttons.Reset();
            return;
        }
        if (Action==ER48Command::Matterhorn)
        {
            const auto Choice=R.PeakAction();
            if (!EBMRailVista::apply(T,R.Track,R.PeakIndex,Choice))return;
            R.Buttons.Reset();
            R.Pressed.Reset();
            if (Choice.action==EBMRailVista::Action::Return)
            {
                R.Tell(TEXT("Back to your view"),1.25);
                return;
            }
            if (Choice.action==EBMRailVista::Action::Seek)
            {
                PlaceTrain();
                if (!R.bReady)return;
                MovePassenger();
                UpdateBoards();
            }
            R.Tell(TEXT("Matterhorn    /    Look around to return"),2.);
            UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_PANORAMA mode=%s section=%d car=%s way=%d target=%d calls=%llu distance=%.1f"),
                   Choice.action==EBMRailVista::Action::Seek?TEXT("seek"):TEXT("watch"),R.PeakIndex,R.Car.second?TEXT("B"):TEXT("A"),T.way(),T.target(),
                   static_cast<unsigned long long>(T.arrivals()),T.distance());
            return;
        }
        if (Action==ER48Command::CentreView || Action==ER48Command::Camera || Action==ER48Command::Cab)
            R.EndPeak();
        if (Action==ER48Command::CentreView)
        {
            R.Optics.reset();
            return;
        }
        if (Action==ER48Command::Cab || (Action==ER48Command::Camera && R.bCab))
        {
            if (!R.bSignals) return;
            R.bCab=!R.bCab;
            R.Optics.reset();
            R.Tell(R.bCab ? TEXT("Front cab    /    Passenger view") : TEXT("Back to passenger view"),1.8);
            return;
        }
        if (Action==ER48Command::Camera)
        {
            R.View=(R.View+1)%FR48Runtime::Views;
            R.Optics.reset();
            R.Tell(R.View==1 ? TEXT("Opposite window") : R.View==2 ? TEXT("Tracking view") : R.View==3 ? TEXT("Aisle view") : R.View==4 ? TEXT("Passenger seat") : TEXT("Window seat"),1.8);
            return;
        }
        if (Action==ER48Command::NextCall)
        {
            const auto Status=T.nextCall();
            if (Status!=Result::Accepted)
            {
                if (T.requestedExit()) R.Tell(TEXT("Your stop. Waiting for a safe exit."));
                else Reject(Status);
                return;
            }
            R.EndPeak();
            R.bScenic=false;
            R.Buttons.Reset();
            R.Pressed.Reset();
            PlaceTrain();
            if (!R.bReady)return;
            MovePassenger();
            R.RetryTime=R.Now+.4;
            R.Tell(Station(T.station())+(T.requestedExit()?TEXT("   /   Your stop"):
                TEXT("   /   E to get off now or stay aboard")),2.5);
            UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_CALL stop=%d target=%d arrivals=%llu door=%.2f speed=%.2f"),
                   T.station(),T.target(),static_cast<unsigned long long>(T.arrivals()),T.door(),T.velocity());
            return;
        }
        if (Action==ER48Command::Skip || Action==ER48Command::Use) R.bScenic=false;
        if (Action==ER48Command::Skip)
        {
            const auto Status=T.skip();
            if (Status!=Result::Accepted) {Reject(Status);return;}
            R.EndPeak();
            PlaceTrain();
            MovePassenger();
            R.RetryTime=R.Now+.4;
            R.Tell(TEXT("Arriving at ")+Station(T.station()),2.);
            UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_SKIP stop=%d arrivals=%llu"),T.station(),
                   static_cast<unsigned long long>(T.arrivals()));
            return;
        }
        if (Action!=ER48Command::Use) return;
        if (!T.doorsOpen()) {Reject(Result::DoorsShut);return;}
        FVector Exit;
        if (!SafeExit(T.station(),Exit))
        {
            R.Tell(TEXT("Platform obstructed. Waiting for a clear landing."),2.);
            R.RetryTime=R.Now+1.;
            return;
        }
        int32 Before=0;
        if (!R.Purse.Read(*Hero,Before)) {R.Tell(TEXT("Wallet unavailable."));return;}
        int32 After=Before;
        auto Trial=T;
        const int32 Previous=T.boardedAt();
        auto Home=R.Homeward;
        const auto ResultCode=Home.leave(Trial,After,true);
        if (ResultCode!=Result::Accepted) {Reject(ResultCode);return;}
        if (!R.Purse.Commit(*Hero,Before,After)) {R.Tell(TEXT("Ticket transaction cancelled."));return;}
        // Match the new platform's tangent so the player keeps looking
        // towards the doors after a change of track bearing.
        R.OriginalView.Yaw+=R.Track.station(T.station()).yaw-R.Track.station(Previous).yaw;
        T=Trial;
        R.Homeward=Home;
        RestorePassenger(Exit);
        R.Platform=T.station();
        R.LastPlatform=R.Platform;
        R.ReturnStop=R.Platform;
        R.Selected=Home.prefer(R.Platform,Previous==R.Platform ? (R.Platform==5 ? 0:5) : Previous,After);
        if (Home.pausedAt>0)
        {
            R.Tell(TEXT("Ticket kept. Continue to Zermatt GGB at no extra cost."));
            UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_CONTINUE held=%d cash=%d"),Home.pausedAt,After);
        }
        else R.Tell(Station(R.Platform)+(Before<After ? TEXT("   |   Ticket refunded") : TEXT("   |   Journey complete")));
        UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_EXIT stop=%d money=%d at=%s"),
               R.Platform,After,*Exit.ToCompactString());
        return;
    }
    if (T.riding()) return;
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
    if (Action==ER48Command::ReturnToPlatform)
    {
        // Local recovery only. The destination is the spawn point or last
        // successful alighting, never the selected ticket or a missed train.
        if (R.Purse.bPlayerWallet || GetWorld()->GetPackage()->GetName()!=TEXT("/Engine/Maps/Entry"))
            return;
        const auto* Health=FindFProperty<FIntProperty>(Hero->GetClass(),TEXT("Bands"));
        const auto* Hostiles=FindFProperty<FArrayProperty>(Hero->GetClass(),TEXT("Aggro"));
        const auto* Walk=Hero->GetCharacterMovement();
        if ((Health && Health->GetPropertyValue_InContainer(Hero)<=0) ||
            (Hostiles && FScriptArrayHelper(Hostiles,Hostiles->ContainerPtrToValuePtr<void>(Hero)).Num()>0) ||
            (!Walk->IsMovingOnGround() && !Walk->IsFalling()) || !Hero->GetActorEnableCollision())
        {
            R.Tell(TEXT("Platform return unavailable in this state."));
            return;
        }
        FVector Safe;
        if (!SafeExit(R.ReturnStop,Safe) ||
            !Hero->SetActorLocation(Safe,false,nullptr,ETeleportType::TeleportPhysics))
        {
            R.Tell(TEXT("No clear landing on the last platform."));
            return;
        }
        Hero->GetCharacterMovement()->StopMovementImmediately();
        Hero->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        PC->SetControlRotation(FRotator(-9.,R.Track.station(R.ReturnStop).yaw-90.,0.));
        R.Platform=-1;
        R.Tell(TEXT("Back at ")+Station(R.ReturnStop)+TEXT(". No fare charged."));
        UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_RECOVER stop=%d money=%d"),
               R.ReturnStop,R.Purse.TrialPounds);
        return;
    }
#endif
    if (R.Platform<0) {R.Tell(TEXT("Stand on the platform near the train doors."));return;}
    constexpr int32 FirstStop=static_cast<int32>(ER48Command::ToZermatt);
    static_assert(static_cast<int32>(ER48Command::ToGornergrat)-FirstStop+1==NumStations);
    const int32 Picked=static_cast<int32>(Action)-FirstStop;
    if (Picked>=0 && Picked<NumStations)
    {
        if (Picked==R.Platform) {Reject(Result::BadDestination);return;}
        R.Selected=Picked;
        R.MessageUntil=0.;
        return;
    }
    if (Action==ER48Command::Previous || Action==ER48Command::Next)
    {
        const int32 Increment=Action==ER48Command::Next ? 1 : -1;
        do {R.Selected=(R.Selected+NumStations+Increment)%NumStations;} while (R.Selected==R.Platform);
        R.MessageUntil=0.;
        return;
    }
    if (R.Homeward.enabled && (Action==ER48Command::Wait || Action==ER48Command::Use))
    {
        const auto Sale=R.Homeward.offer(R.Platform,R.Selected,R.Purse.TrialPounds);
        if (Sale==EBMRailTickets::Offer::ReturnToStop)
        {
            R.Tell(TEXT("Use Home to continue from ")+Station(R.Homeward.pausedAt)+TEXT("."));
            return;
        }
        if (Sale==EBMRailTickets::Offer::Reserved)
        {
            if (R.Platform>0) R.Selected=0;
            R.Tell(R.Platform==0 ? TEXT("Trial ended. Relaunch for a new purse.") :
                TEXT("Final ticket reserved for Zermatt GGB. Press Q to wait."));
            return;
        }
    }
    if (Action==ER48Command::Wait)
    {
        const auto Status=T.waitFor(R.Platform,R.Selected,true);
        if (Status!=Result::Accepted) {Reject(Status);return;}
        PlaceTrain();
        R.Caution.reset();
        R.Tell(TEXT("Train ready. Board for ")+Station(R.Selected)+TEXT("."),2.);
        return;
    }
    if (Action!=ER48Command::Use) return;
    FVector Landing;
    auto* Movement=Hero->GetCharacterMovement();
    const int32 EntryDoor=BoardingSide(Hero);
    if (!EntryDoor || !Movement->IsMovingOnGround() || !SafeExit(R.Platform,Landing))
    {
        R.Tell(TEXT("Wait for a clear platform and stand on the ground."));
        return;
    }
    const auto* LiveBands=FindFProperty<FIntProperty>(Hero->GetClass(),TEXT("Bands"));
    const auto* Threats=FindFProperty<FArrayProperty>(Hero->GetClass(),TEXT("Aggro"));
    const bool bCombat=Threats &&
        FScriptArrayHelper(Threats,Threats->ContainerPtrToValuePtr<void>(Hero)).Num()>0;
    const bool bFit=!LiveBands || LiveBands->GetPropertyValue_InContainer(Hero)>0;
    int32 Before=0;
    if (!R.Purse.Read(*Hero,Before)) {R.Tell(TEXT("Wallet unavailable."));return;}
    int32 After=Before;
    auto Trial=T;
    const auto Status=R.Homeward.board(Trial,R.Platform,R.Selected,After,true,bFit && !bCombat);
    if (Status!=Result::Accepted)
    {
        if (bCombat || !bFit) R.Tell(TEXT("Leave combat and recover before travelling."));
        else Reject(Status);
        return;
    }
    const EBMRailPlatforms::PassengerCar ChosenCar{EntryDoor<0};
#if defined(EBM_RAIL_COIL) && EBM_RAIL_COIL
    if (!R.Seat.Sit(*Hero,R.Parts[ChosenCar.part()].Get(),ChosenCar.second))
    {
        R.Tell(TEXT("Seat unavailable. Your balance is unchanged."));
        UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL approved seat unavailable"));
        return;
    }
#endif
    if (!R.Purse.Commit(*Hero,Before,After))
    {
#if defined(EBM_RAIL_COIL) && EBM_RAIL_COIL
        R.Seat.Stand();
#endif
        R.Tell(TEXT("Ticket transaction cancelled."));
        return;
    }
    T=Trial;
    R.Caution.reset();
    R.Passenger=Hero;
    R.EndPeak();
    R.Car=ChosenCar;
    // The service reverses its scheduled direction when motion stops.
    // Retain the passenger's viewing end through the door opening.
    R.PassengerWay=T.way();
    R.OriginalView=PC->GetControlRotation();
    R.OriginalSpot=Hero->GetActorLocation();
    R.bPreviousTick=Hero->IsActorTickEnabled();
    R.bPreviousHidden=Hero->IsHidden();
    R.bPreviousCollision=Hero->GetActorEnableCollision();
    R.PreviousMode=Movement->MovementMode;
    R.PreviousCustom=Movement->CustomMovementMode;
    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    Hero->SetActorEnableCollision(false);
    Hero->SetActorTickEnabled(false);
    MovePassenger();
    PC->SetViewTarget(this);
    R.Tell(R.Homeward.pausedAt>0 ? FString(TEXT("Return ticket resumed. No extra charge.")) :
        TEXT("Ticket accepted   |   ")+Station(T.target()),3.);
    R.Platform=-1;
    UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_BOARD start=%d target=%d money=%d car=%s"),
           T.station(),T.target(),After,R.Car.second?TEXT("B"):TEXT("A"));
}

void AEBMGornergratRail::RiderInput(double MouseX,double MouseY,double Wheel,double StickX,
                                    double StickY,double ZoomAxis,double Seconds)
{
    if (!HasRider())return;
    using Lens=EBMRailCamera::Head;
    if (MouseX!=0. || MouseY!=0. || Wheel!=0. || Lens::axis(StickX)!=0. ||
        Lens::axis(StickY)!=0. || Lens::axis(ZoomAxis)!=0.)Run->EndPeak();
    Run->Optics.input(Run->bCab ? Lens::Aisle:Run->View,
                       MouseX,MouseY,Wheel,StickX,StickY,ZoomAxis,Seconds);
}

void AEBMGornergratRail::CalcCamera(float DeltaSeconds,FMinimalViewInfo& OutResult)
{
    using namespace EBMNativeR48;
    if (!HasRider()) {Super::CalcCamera(DeltaSeconds,OutResult);return;}
    auto& R=*Run;
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
    if (R.bCabStudy && R.bPrepared && R.QaStep>0 && R.QaStep<EBMRailViews::Count)
    {
        const int32 Code=EBMRailViews::Lamps[R.QaStep].view;
        if (Code==EBMRailViews::Uphill || Code==EBMRailViews::Valley)
        {
            const bool bUpper=Code==EBMRailViews::Uphill;
            const double Sign=bUpper?1.:-1.;
            const auto End=R.Track.coach(R.Train.distance(),bUpper);
            const auto Frame=Angles(End);
            const FVector Origin=GetActorLocation()+Point(End.point);
            OutResult.Location=Origin+Frame.RotateVector(FVector(2320.*Sign,225.*Sign,184.));
            const FVector Centre=Origin+Frame.RotateVector(FVector(1665.*Sign,0.,182.));
            OutResult.Rotation=(Centre-OutResult.Location).Rotation();
            OutResult.FOV=56.f;
            return;
        }
    }
    if (EBMRailVista::watching(R.Train,R.PeakIndex))
    {
        // A level horizon on both rack grades. Retain the previous cab,
        // zoom and seat settings while this temporary view is in use.
        const auto Eye=EBMRailVista::eye(R.Track,R.Train.distance(),R.Car,FR48Runtime::Views==5);
        OutResult.Location=GetActorLocation()+Point(Eye);
        OutResult.Rotation=Point(EBMRailVista::Summit-Eye).Rotation();
        OutResult.Rotation.Pitch-=EBMRailVista::Dip;
        OutResult.FOV=static_cast<float>(EBMRailVista::Field);
        return;
    }
    if (R.bCab && R.bSignals)
    {
        const int32 Way=R.PassengerWay;
        const auto Lead=R.Track.coach(R.Train.distance(),Way>0);
        const auto Frame=Angles(Lead);
        const FRotator Sight(R48Cab::pitch(R.Optics.pitch()),
            (Way>0?0.:180.)+R48Cab::yaw(R.Optics.yaw()),0.);
        OutResult.Location=GetActorLocation()+Point(Lead.point)+Frame.RotateVector(Point(R48Cab::eye(Way)));
        OutResult.Rotation=(Frame.Quaternion()*Sight.Quaternion()).Rotator();
        OutResult.FOV=static_cast<float>(R.Optics.fov(EBMRailCamera::Head::Aisle));
        // Grade the cab only. Preserve the daylight camera and the same
        // lamps, tunnel geometry, interior materials and all other views.
        const float Coverage=R.Polaris.IsValid() ? R.Polaris->CabCoverage(R.Train.distance(),Way):0.f;
        OutResult.PostProcessBlendWeight=Coverage;
        if (Coverage>0.f)
        {
            auto& Grade=OutResult.PostProcessSettings;
            Grade.bOverride_AutoExposureBias=true;
            Grade.AutoExposureBias=R48Cab::CabEv;
            Grade.bOverride_BloomIntensity=true;
            Grade.BloomIntensity=R48Cab::CabBloom;
            Grade.bOverride_ColorContrast=true;
            Grade.ColorContrast.W=R48Cab::CabContrast;
        }
        return;
    }
#endif
    const auto Pose=R.Car.frame(R.Track,R.Train.distance());
    const auto Body=Angles(Pose);
    const auto At=[&](const FVector& Local)
    {
        return GetActorLocation()+Point(Pose.point)+Body.RotateVector(Local);
    };
    const double Side=R.View==1?-1.:1.;
    OutResult.Location=At(Point(EBMRailCamera::Head::window(Side,FR48Runtime::Views==5)));
    // If a tunnel prevents an external view, use a neutral window camera.
    // Never apply chase orbit angles or distance to an interior fallback.
    const bool bWindow=R.View<EBMRailCamera::Head::Chase;
    const FRotator Head(-2.+(bWindow?R.Optics.pitch():0.),Side*88.+(bWindow?R.Optics.yaw():0.),0.);
    OutResult.Rotation=(Body.Quaternion()*Head.Quaternion()).Rotator();
    OutResult.FOV=bWindow?static_cast<float>(R.Optics.fov(R.View)):87.f;
    if (R.View==EBMRailCamera::Head::Aisle)
    {
        OutResult.Location=At(FVector(545.,0.,217.));
        const FRotator AlongAisle(-4.+R.Optics.pitch(),R.Optics.yaw(),0.);
        OutResult.Rotation=(Body.Quaternion()*AlongAisle.Quaternion()).Rotator();
        OutResult.FOV=static_cast<float>(R.Optics.fov(R.View));
        return;
    }
#if defined(EBM_RAIL_COIL) && EBM_RAIL_COIL
    if (R.View==EBMRailCamera::Head::Seat)
    {
        const bool bFitted=R.Seat.Fitted();
        const auto Eye=EBMRailCamera::Head::seatEye(bFitted);
        OutResult.Location=At(Point(Eye));
        FRotator Look=Point(R.Optics.seatFocus(bFitted)-Eye).Rotation();
        Look.Yaw+=R.Optics.yaw();
        Look.Pitch+=R.Optics.pitch();
        OutResult.Rotation=(Body.Quaternion()*Look.Quaternion()).Rotator();
        OutResult.AspectRatio=static_cast<float>(EBMRailCamera::Head::seatAspect);
        OutResult.AspectRatioAxisConstraint=EAspectRatioAxisConstraint::AspectRatio_MaintainYFOV;
        OutResult.FOV=static_cast<float>(R.Optics.fov(R.View));
        return;
    }
#endif
    if (R.View!=2) return;
    const auto Mid=R.Track.centre(R.Train.distance());
    const FVector Focus=GetActorLocation()+Point(Mid.point)+FVector(0.,0.,200.);
    const FVector Wish=Focus+Angles(Mid).RotateVector(Point(R.Optics.offset(R.PassengerWay)));
    FCollisionQueryParams Q(SCENE_QUERY_STAT(R48View),false,R.Passenger.Get());
    FHitResult Hit;
    FVector Camera=Wish;
    if (GetWorld()->SweepSingleByChannel(Hit,Focus,Wish,FQuat::Identity,ECC_Camera,
                                         FCollisionShape::MakeSphere(24.f),Q))
    {
        if (Hit.bStartPenetrating || Hit.Distance<520.f) return;
        Camera=Hit.Location+Hit.Normal*12.;
        // In a shallow, nearly end-on view the wall may be beyond the
        // joint but still inside one of the two cars. Check both halves.
        for (bool bFront:{false,true})
        {
            const auto Car=R.Track.coach(R.Train.distance(),bFront);
            const auto Local=Angles(Car).UnrotateVector(Camera-GetActorLocation()-Point(Car.point));
            const double Along=Local.X*(bFront?1.:-1.);
            if (Along>=-70. && Along<=1810. && FMath::Abs(Local.Y)<184. &&
                Local.Z>-60. && Local.Z<542.) return;
        }
    }
    OutResult.Location=Camera;
    OutResult.Rotation=(Focus-Camera).Rotation();
    OutResult.FOV=static_cast<float>(R.Optics.fov(R.View));
}

void AEBMGornergratRail::Tick(float DeltaSeconds)
{
    using namespace EBMNativeR48;
    Super::Tick(DeltaSeconds);
    if (!Run || !Run->bReady || DeltaSeconds<=0.f || !FMath::IsFinite(DeltaSeconds)) return;
    auto& R=*Run;
    auto& T=R.Train;
    auto* Hero=UGameplayStatics::GetPlayerCharacter(this,0);
    R.Now+=DeltaSeconds;
    if (HasRider()) R.Optics.advance(DeltaSeconds);
    if (!Hero || !Hero->GetCharacterMovement() || !Hero->GetCapsuleComponent())
    {
        if (R.Scripted() && R.Now>15. && !R.bQaFinished)
        {
            R.bQaFinished=true;
            UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL no possessed character"));
            EndScript(GetWorld());
        }
        return;
    }
    if (T.riding() && Hero!=R.Passenger.Get())
    {
        // Never carry a replacement pawn under somebody else's ticket.
        if (R.Passenger.IsValid()) RestorePassenger(R.OriginalSpot);
#if defined(EBM_RAIL_COIL) && EBM_RAIL_COIL
        else R.Seat.Stand();
#endif
        R.Passenger.Reset();
        R.bRoute=false;
        R.Pressed.Reset();
        R.Buttons.Reset();
        R.Caution.reset();
        R.ReturnStop=0;
        R.Homeward.pausedAt=-1;
        R.EndPeak();
        T.start(R.Track,T.pace());
        PlaceTrain();
        R.Tell(TEXT("Service reset after player change."));
        return;
    }
#if defined(EBM_RAIL_COIL) && EBM_RAIL_COIL
    if(R.Entry.canPlace())PrepareFirstPlatform();
#endif
    R.Platform=-1;
    bool bObstructed=false;
    if (!T.riding())
    {
        const FVector Feet=Hero->GetActorLocation()-GetActorLocation()-FVector(0.,0.,Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
        for (int32 S=0;S<NumStations;++S)
        {
            const auto Pose=R.Track.station(S);
            const FVector Local=FRotator(0.,Pose.yaw,0.).UnrotateVector(Feet-Point(Pose.point));
            if (FMath::Abs(Local.X)>2110. || FMath::Abs(Local.Y)>705.) continue;
            const double Dz=Local.Z-58.-Local.X*std::tan(Pose.pitch/DegPerRad);
            if (S==T.station() && EBMRailPlatforms::obstructs(Local.X,Local.Y,Dz)) bObstructed=true;
            if (!EBMRailPlatforms::eligible(Local.X,Local.Y,Dz) ||
                !Hero->GetCharacterMovement()->IsMovingOnGround()) continue;
            R.Platform=S;
            if (S!=R.LastPlatform || R.Selected==S)
            {
                R.LastPlatform=S;
                R.Selected=R.Homeward.prefer(S,S==NumStations-1 ? 0 : NumStations-1,R.Purse.TrialPounds);
            }
            break;
        }
    }
#if defined(EBM_RAIL_COIL) && EBM_RAIL_COIL
    if(R.Entry.state!=EBMRailEntry::Status::Ready)
    {
        if(R.Entry.state==EBMRailEntry::Status::Failed)return;
        auto* PC=Cast<APlayerController>(Hero->GetController());
        const auto* Move=Hero->GetCharacterMovement();
        const auto& Floor=Move->CurrentFloor;
        const bool bSupported=Floor.IsWalkableFloor() && Floor.HitResult.GetActor()==this &&
            Floor.HitResult.GetComponent() && Floor.HitResult.GetComponent()->IsA<UInstancedStaticMeshComponent>();
        const EBMRailEntry::Evidence Contact{R.Entry.placed,PC && PC->GetPawn()==Hero,
            R.Platform==0,Move->IsMovingOnGround(),Hero->GetActorEnableCollision(),bSupported,
            PC && PC->GetViewTarget()==Hero,FR48CoilSeat::Ready(*Hero)};
        const auto Status=R.Entry.sample(DeltaSeconds,Contact);
        if(Status==EBMRailEntry::Status::Pending)return;
        if(Status==EBMRailEntry::Status::Failed)
        {
            UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL entry placed=%d pc=%d station=%d moving=%d collision=%d floor=%d view=%d coil=%d z_cm=%.2f"),
                Contact.placed?1:0,Contact.controller?1:0,R.Platform,static_cast<int32>(Move->MovementMode),
                Contact.collision?1:0,Contact.support?1:0,Contact.camera?1:0,Contact.character?1:0,
                Hero->GetActorLocation().Z);
            R.bQaFinished=true;
            R.bReady=false;
            EndScript(GetWorld());
            return;
        }
        UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_GROUNDED stop=0 stable=%d platform=1 coil=1"),
            R.Entry.stable);
        // Exclude warm-up and shader hitches from service time.
        return;
    }
#endif
    T.threshold(bObstructed);
    const auto Previous=T.arrivals();
    const auto Before=T.phase();
    // Isolated QA can accelerate everything. Manual preview travel
    // is already accounted for by the service. Do not multiply it here.
    const double Rate=R.bAutomatic && !R.Timetable.enabled && T.riding() ? 60. : 1.;
    // Views leaves the game rendering at full frame rate while the paid
    // timetable is advanced to explicit, repeatable camera samples.
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
    if (R.Profile.enabled)
    {
        R.FrameBoundary=FPlatformTime::Seconds();
        if (R.Profile.recording) R.Profile.tick(T,DeltaSeconds,R.FrameBoundary);
    }
#endif
    if (!R.bViews)
    {
        const auto Where=Hero->GetActorLocation()-GetActorLocation();
        const auto* Capsule=Hero->GetCapsuleComponent();
        const EBMRailProtection::Walker Person{{Where.X,Where.Y,Where.Z},
            Capsule->GetScaledCapsuleRadius(),Capsule->GetScaledCapsuleHalfHeight()};
        const bool bWasStopped=R.Caution.stopped;
        R.Caution.update(T,R.Track,Person,static_cast<double>(DeltaSeconds)*Rate);
        if (bWasStopped!=R.Caution.stopped)
            UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_CAUTION stopped=%d chainage=%.1f"),
                R.Caution.stopped?1:0,T.distance());
    }
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
    if (R.Timetable.active)
    {
        auto& ClockRun=R.Timetable;
        const auto Outcome=ClockRun.tick(T,R.Track,DeltaSeconds,FPlatformTime::Seconds());
        if (Outcome==EBMRailTimetable::Verdict::Failure)
        {
            UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL timetable calls=%d game=%.3f wall=%.3f"),
                ClockRun.legs,ClockRun.elapsed,ClockRun.wall);
            R.bQaFinished=true;
            EndScript(GetWorld());
            return;
        }
        if (Outcome==EBMRailTimetable::Verdict::Arrival)
        {
            UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_TIME id=%d stop=%d game=%.3f wall=%.3f frames=%d peak=%.3f"),
                ClockRun.legs,T.station(),ClockRun.elapsed,ClockRun.wall,ClockRun.frames,ClockRun.peak);
        }
    }
#endif
    if (!EBMRailVista::watching(T,R.PeakIndex))R.EndPeak();
    if (Before!=Phase::Open || T.phase()!=Phase::Open || Previous!=T.arrivals()) PlaceTrain();
    if (!R.bReady) return;
    if (R.bRoute && (R.Caution.warning || T.requestedExit() ||
        (!HasRider() && !Hero->GetCharacterMovement()->IsMovingOnGround())))
    {
        R.bRoute=false;
        R.Pressed.Reset();
        R.Buttons.Reset();
    }
    if (T.arrivals()!=Previous)
    {
        R.bScenic=false;
        UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_OPEN stop=%d arrivals=%llu z_cm=%.1f speed=%.3f"),
               T.station(),static_cast<unsigned long long>(T.arrivals()),R.Track.at(T.distance()).z,T.velocity());
        R.Tell(Station(T.station())+(T.requestedExit() ? TEXT("   |   Your stop") : TEXT("   |   Doors open")),3.);
        R.RetryTime=R.Now+.6;
    }
    if (HasRider())
    {
        MovePassenger();
        if (!R.bViews && T.requestedExit() && R.Now>=R.RetryTime)
        {
            R.RetryTime=R.Now+1.;
            Command(ER48Command::Use);
        }
    }
    if (R.Scripted() && !R.bQaFinished)
    {
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
        if (R.bControls) CheckControls(DeltaSeconds);
        else if (R.bPlatformStudy) CheckPlatforms(DeltaSeconds);
        else if (R.bRouteStudy) CheckRoute(DeltaSeconds);
        else if (R.bPanorama) CheckPanorama(DeltaSeconds);
        else if (R.Film.Enabled) CheckFilm(DeltaSeconds);
        else if (R.Profile.enabled) CheckProfile(DeltaSeconds);
        else if (R.bViews) CheckViews(DeltaSeconds);
        else
#endif
        if (R.bMatrix) CheckJourneys(DeltaSeconds);
        else Smoke(DeltaSeconds);
        if (R.bQaFinished)
        {
#if defined(EBM_RAIL_TRANSFER) && EBM_RAIL_TRANSFER
            if (auto* Link=UR48TransferInstance::Active(GetWorld()); Link && Link->InTransit())return;
#endif
            EndScript(GetWorld());
        }
    }
    if (R.bReady) UpdateBoards();
}

#include "RailJourneys.inl"
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
#include "R48Controls.inl"
#include "R48Film.inl"
#include "R48Deck.inl"
#include "R48ChartViews.inl"
#include "R48Panorama.inl"
#include "R48ViewTour.inl"
#include "R48RunProfile.inl"
#endif

void AEBMGornergratRail::Smoke(float Seconds)
{
    // Exercise the public actions, physical station queries, camera changes
    // and normal exit path. A log is a scripted native test, not a playtest.
    auto& R=*Run;
    auto& T=R.Train;
    R.QaTime+=Seconds;
    R.QaWait+=Seconds;
    const auto Fail=[&R](const TCHAR* Why)
    {
        UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL step=%d reason=%s"),R.QaStep,Why);
        R.bQaFinished=true;
    };
    if (R.QaTime>(R.Timetable.enabled?4150.:(R.bAutomatic?240.:55.))) {Fail(TEXT("timeout"));return;}
    if (T.door()>.0001 && FMath::Abs(T.velocity())>.001) {Fail(TEXT("open while moving"));return;}
    if (R.QaWait<.75) return;
    const auto Next=[&R](){ ++R.QaStep; R.QaWait=0.; };
    switch (R.QaStep)
    {
    case 0:
        if (R.Platform!=0) return;
        for (int32 S=0;S<6;++S)
        {
            FVector Landing;
            if (!SafeExit(S,Landing)) {Fail(TEXT("station landing"));return;}
        }
#if defined(EBM_RAIL_TRANSFER) && EBM_RAIL_TRANSFER
        if (auto* Link=UR48TransferInstance::Active(GetWorld()); Link && Link->LoopIndex()>=0)
        {
            const int32 Visits=Link->LoopIndex();
            if (Visits>2 || R.bCompact!=(Visits%2!=0) ||
                (Visits>0 && (T.phase()!=EBMAlpine::Phase::Moving || T.station()!=0 || T.velocity()<=0.)))
            {Fail(TEXT("lost service between visits"));return;}
            R.QaPurse=12-Visits*4;
            R.QaCalls=static_cast<uint64>(Visits)*20u;
        }
#endif
        if (!R.Timetable.enabled) Command(ER48Command::Wait);
        if (R.Purse.TrialPounds!=R.QaPurse || T.arrivals()!=R.QaCalls)
        {Fail(TEXT("unexpected fare or service before boarding"));return;}
        Command(ER48Command::Use);
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
        if (R.Timetable.enabled && !R.Timetable.arm(T,FPlatformTime::Seconds()))
        {Fail(TEXT("timetable origin"));return;}
#endif
        if (!HasRider() || T.target()!=5 || R.Purse.TrialPounds!=R.QaPurse-2) {Fail(TEXT("uphill boarding"));return;}
        Next(); break;
    case 1:
    case 3:
        if (!R.bAutomatic && T.phase()==EBMAlpine::Phase::Open)
        {
            T.advance(T.remaining()+EBMAlpine::Schedule::DoorTime+20.);
            PlaceTrain();
            MovePassenger();
        }
        if (T.phase()!=EBMAlpine::Phase::Moving || FMath::Abs(T.velocity())<20.) return;
        Command(ER48Command::Use);
        if (!HasRider()) {Fail(TEXT("moving exit"));return;}
        if (const auto* Controller=GetWorld()->GetFirstPlayerController();
            !Controller || Controller->GetViewTarget()!=this || !R.Passenger.IsValid() ||
            R.Passenger->GetActorEnableCollision() || R.Passenger->IsActorTickEnabled())
        {Fail(TEXT("missing passenger or camera handoff"));return;}
#if defined(EBM_RAIL_COIL) && EBM_RAIL_COIL
        if (!R.Seat.Active(R.Parts[R.Car.part()].Get())) {Fail(TEXT("missing animated coil seat"));return;}
#endif
        for (int32 Cycle=0;Cycle<FR48Runtime::Views;++Cycle)
        {
            Command(ER48Command::Camera);
            FMinimalViewInfo ViewSample;
            CalcCamera(Seconds,ViewSample);
            if (R.View!=(Cycle+1)%FR48Runtime::Views || ViewSample.Location.ContainsNaN() ||
                ViewSample.Rotation.ContainsNaN() ||
                FVector::Dist(ViewSample.Location,R.Passenger->GetActorLocation())>4200.)
            {Fail(TEXT("invalid passenger camera"));return;}
            // Exercise the same rider controls as the mouse and stick.
            const int32 Slot=R.View;
            RiderInput(60.,-24.,4.,0.,0.,0.,1./60.);
            R.Optics.advance(.4);
            FMinimalViewInfo Adjusted;
            CalcCamera(Seconds,Adjusted);
            if (Adjusted.Location.ContainsNaN() || Adjusted.Rotation.ContainsNaN() ||
                (Slot<2 && (Adjusted.FOV>=ViewSample.FOV-10.f ||
                            Adjusted.Rotation.Equals(ViewSample.Rotation,.5))))
            {Fail(TEXT("look or zoom"));return;}
            Command(ER48Command::CentreView);
            CalcCamera(Seconds,Adjusted);
            if (!Adjusted.Location.Equals(ViewSample.Location,.1) ||
                !Adjusted.Rotation.Equals(ViewSample.Rotation,.01) ||
                !FMath::IsNearlyEqual(Adjusted.FOV,ViewSample.FOV))
            {Fail(TEXT("camera reset"));return;}
        }
        Command(ER48Command::Scenic);
        if (!R.bScenic || !R.Buttons.IsEmpty()) {Fail(TEXT("hidden controls"));return;}
        Command(ER48Command::Scenic);
        if (R.bScenic || !HasRider()) {Fail(TEXT("panel restore"));return;}
        UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_INTERLOCK moving=1 cameras=%d step=%d"),FR48Runtime::Views,R.QaStep);
        if (!R.bAutomatic) Command(ER48Command::Skip);
        Next(); break;
    case 2:
        if (HasRider() || R.Platform!=5) return;
        if (T.arrivals()!=R.QaCalls+5 || R.Selected!=0 || T.way()!=-1) {Fail(TEXT("terminal reversal"));return;}
        if (!R.Timetable.enabled) Command(ER48Command::Wait);
        Command(ER48Command::Use);
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
        if (R.Timetable.enabled && !R.Timetable.arm(T,FPlatformTime::Seconds()))
        {Fail(TEXT("timetable origin"));return;}
#endif
        if (!HasRider() || T.target()!=0 || R.Purse.TrialPounds!=R.QaPurse-4) {Fail(TEXT("return boarding"));return;}
        Next(); break;
    case 4:
        if (HasRider() || R.Platform!=0) return;
#if defined(EBM_RAIL_TRANSFER) && EBM_RAIL_TRANSFER
        // Alighting can finish before movement refreshes CurrentFloor. Wait
        // for actual ground contact before attempting the level change.
        if (UR48TransferInstance::Active(GetWorld()) &&
            !UR48TransferInstance::ReadyToReturn(UGameplayStatics::GetPlayerCharacter(this,0))) return;
#endif
        if (T.arrivals()!=R.QaCalls+10 || T.way()!=1 || R.Purse.TrialPounds!=R.QaPurse-4) {Fail(TEXT("wrong return"));return;}
        if (auto* Hero=UGameplayStatics::GetPlayerCharacter(this,0))
        {
            const auto* PC=Cast<APlayerController>(Hero->GetController());
#if defined(EBM_RAIL_COIL) && EBM_RAIL_COIL
            if (!FR48CoilSeat::Ready(*Hero))
            {Fail(TEXT("coil walking mesh not restored"));return;}
#endif
            if (!Hero->GetActorEnableCollision() || !Hero->IsActorTickEnabled() ||
                !Hero->GetCharacterMovement()->IsMovingOnGround() || !PC || PC->GetViewTarget()!=Hero)
            {Fail(TEXT("hero state not restored"));return;}
        }
        else {Fail(TEXT("missing hero"));return;}
        if (R.Timetable.enabled && (R.Timetable.active || R.Timetable.legs!=10))
        {Fail(TEXT("incomplete timetable"));return;}
        R.bQaFinished=true;
        UE_LOG(LogEBMR48,Display,TEXT("EBM_R48_PASS mode=%s stops=6 arrivals=10 paid=4 restored=1 seconds=%.2f"),
               R.Timetable.enabled?TEXT("timetable"):(R.bAutomatic?TEXT("accelerated"):TEXT("skip")),R.QaTime);
#if defined(EBM_RAIL_TRANSFER) && EBM_RAIL_TRANSFER
        if (auto* Link=UR48TransferInstance::Active(GetWorld()))
        {
            if (R.bExitWalk)
            {
                R.bQaFinished=false;
                R.SettledFrames=0;
                Next();
                return;
            }
            if (Link->LoopIndex()>=0) Command(ER48Command::TicketPanel);
            if (!Link->Return(R.Platform,T.riding() || HasRider(),
                              UGameplayStatics::GetPlayerCharacter(this,0),R.Purse.TrialPounds,T,R.bCompact))
                Fail(TEXT("connection return refused"));
        }
#endif
        break;
#if defined(EBM_RAIL_TRANSFER) && EBM_RAIL_TRANSFER
    case 5: CheckRampExit(Seconds); break;
#endif
    default: Fail(TEXT("unknown step")); break;
    }
}

AEBMGornergratMode::AEBMGornergratMode()
{
    PlayerControllerClass=AEBMGornergratController::StaticClass();
    HUDClass=AEBMGornergratHUD::StaticClass();
    // Keep this code independent of private header revisions. The approved
    // pawn belongs to the game module and is already registered at runtime.
    DefaultPawnClass=ACharacter::StaticClass();
}

void AEBMGornergratMode::RestartPlayer(AController* NewPlayer)
{
    if (!NewPlayer || !EBMNativeR48::Allowed(GetWorld())) return;
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL && !defined(EBM_RAIL_COIL)
    // Asset-independent first-person trial only. Production requires the
    // existing game character and never substitutes a different hero.
    UClass* HeroClass=ACharacter::StaticClass();
#else
    UClass* HeroClass=FindObject<UClass>(nullptr,TEXT("/Script/ElasticBandManV2.EBMCharacter"));
#endif
    if (!HeroClass || !HeroClass->IsChildOf(ACharacter::StaticClass()))
    {
        UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL missing approved EBMCharacter class"));
        return;
    }
    DefaultPawnClass=HeroClass;
    const auto Track=EBMRailData::makeLine();
    if (!Track.ready) return;
    FVector Centre=EBMNativeR48::WalkOffset(Track,0);
    const auto* Template=HeroClass->GetDefaultObject<ACharacter>();
    if(!Template || !Template->GetCapsuleComponent())return;
    Centre.Z=EBMRailEntry::spawn(Centre.Z,Template->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(),
                                  EBMNativeR48::PrivateTrial);
    const FRotator Facing(0.,Track.station(0).yaw-90.,0.);
    RestartPlayerAtTransform(NewPlayer,FTransform(Facing,Centre));
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL && !defined(EBM_RAIL_COIL)
    if (ACharacter* Walker=Cast<ACharacter>(NewPlayer->GetPawn()))
    {
        auto* Eyes=NewObject<UCameraComponent>(Walker,NAME_None,RF_Transient);
        Walker->AddInstanceComponent(Eyes);
        Eyes->SetupAttachment(Walker->GetRootComponent());
        Eyes->SetRelativeLocation(FVector(0.,0.,69.));
        Eyes->SetFieldOfView(82.f);
        Eyes->bUsePawnControlRotation=true;
        Eyes->RegisterComponent();
        Eyes->Activate();
        Walker->GetCharacterMovement()->MaxWalkSpeed=360.f;
        Walker->GetCharacterMovement()->JumpZVelocity=430.f;
    }
#endif
    NewPlayer->SetControlRotation(FRotator(-9.,Facing.Yaw,0.));
}

void AEBMGornergratMode::StartPlay()
{
    auto* World=GetWorld();
    if (EBMNativeR48::Allowed(World))
    {
        Railway=World->SpawnActor<AEBMGornergratRail>(EBMNativeR48::TrialOrigin(),FRotator::ZeroRotator);
        // Empty Entry is a bench for the service. Preserve authored lighting
        // whenever the loaded level already has a directional source.
        if (!TActorIterator<ADirectionalLight>(World))
        {
            auto* Sun=World->SpawnActor<ADirectionalLight>(FVector(0.,0.,900.),FRotator(-38.,-52.,0.));
            if (Sun && Sun->GetLightComponent())
            {
                Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
                Sun->GetLightComponent()->SetIntensity(5.f);
            }
        }
        if (!TActorIterator<ASkyLight>(World))
        {
            auto* Sky=World->SpawnActor<ASkyLight>(EBMNativeR48::TrialOrigin()+FVector(0.,0.,900.),FRotator::ZeroRotator);
            if (Sky && Sky->GetLightComponent())
            {
                Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
                Sky->GetLightComponent()->SetIntensity(1.f);
                Sky->GetLightComponent()->RecaptureSky();
            }
        }
    }
    else UE_LOG(LogEBMR48,Error,TEXT("EBM_R48_FAIL refusing activation outside the isolated rail trial"));
    Super::StartPlay();
    if (EBMNativeR48::Allowed(World))
    {
        if (auto* PC=World->GetFirstPlayerController(); PC && !PC->GetPawn())
            RestartPlayer(PC);
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
        // Spawn collision, terrain and platforms have registered. Confirm
        // the very first private character landing before its first tick.
        if(Railway)Railway->PrepareFirstPlatform();
        // The runtime terrain and atmosphere now exist.
        for (TActorIterator<ASkyLight> It(World);It;++It)
            if (auto* SkyComponent=It->GetLightComponent()) SkyComponent->RecaptureSky();
#endif
    }
}

void AEBMGornergratController::BeginPlay()
{
    Super::BeginPlay();
    bShowMouseCursor=true;
    FInputModeGameAndUI Mode;
    Mode.SetHideCursorDuringCapture(false);
    SetInputMode(Mode);
}

void AEBMGornergratController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    auto* Rail=EBMNativeR48::Find(GetWorld());
    auto* Hero=Cast<ACharacter>(GetPawn());
    if (!Rail || !Hero || !IsLocalController() || UGameplayStatics::IsGamePaused(this)) return;
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
    // Observe the same pressed and released edges that reach this game's
    // bindings. InputKey's return value alone does not establish delivery.
    if (Rail->Run && (Rail->Run->bControls || Rail->Run->bRouteStudy))
    {
        auto& Proof=Rail->Run->Inputs;
        if (Proof.Stage==1 && WasInputKeyJustPressed(Proof.Key)) Proof.bDown=true;
        if (Proof.Stage==2 && WasInputKeyJustReleased(Proof.Key)) Proof.bUp=true;
    }
    if (Rail->Run)
    {
        const bool Gate=Rail->AtReturnGate(Hero);
        const auto Choice=EBMRailTickets::menuAction(Rail->Run->bRoute,Gate,
            Rail->RoutePaper!=nullptr && !Rail->Run->Caution.warning && !Rail->Run->Train.requestedExit(),
            WasInputKeyJustPressed(EKeys::M) || WasInputKeyJustPressed(EKeys::Gamepad_Special_Left),
            WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right),WasInputKeyJustPressed(EKeys::T));
        if (Choice!=EBMRailTickets::MenuAction::None)
        {
            Rail->Command(Choice==EBMRailTickets::MenuAction::Transfer?ER48Command::HighRidge:ER48Command::Route);
            return;
        }
    }
#endif
    if (WasInputKeyJustPressed(EKeys::Left) || WasInputKeyJustPressed(EKeys::Gamepad_DPad_Left))
        Rail->Command(ER48Command::Previous);
    if (WasInputKeyJustPressed(EKeys::Right) || WasInputKeyJustPressed(EKeys::Gamepad_DPad_Right))
        Rail->Command(ER48Command::Next);
    if (Rail->HasRider() &&
        (WasInputKeyJustPressed(EKeys::N) || WasInputKeyJustPressed(EKeys::Gamepad_DPad_Up)))
    {
        // A single key frame cannot advance two stops or step off early.
        Rail->Command(ER48Command::NextCall);
        return;
    }
    if (WasInputKeyJustPressed(EKeys::Q) || WasInputKeyJustPressed(EKeys::Gamepad_DPad_Up))
        Rail->Command(ER48Command::Wait);
    if (WasInputKeyJustPressed(EKeys::E) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left))
        Rail->Command(ER48Command::Use);
    if (WasInputKeyJustPressed(EKeys::K) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top))
        Rail->Command(ER48Command::Skip);
    if (WasInputKeyJustPressed(EKeys::C) || WasInputKeyJustPressed(EKeys::Gamepad_RightShoulder))
        Rail->Command(ER48Command::Camera);
    float MX=0.f,MY=0.f;
    bool bTouching=false;
    GetInputTouchState(ETouchIndex::Touch1,MX,MY,bTouching);
    if (bTouching)
    {
        if (!bWasTouching) Rail->PressPanel(MX,MY);
        LastContact=FVector2D(MX,MY);
    }
    else if (bWasTouching) Rail->ReleasePanel(static_cast<float>(LastContact.X),static_cast<float>(LastContact.Y));
    else if (GetMousePosition(MX,MY))
    {
        if (WasInputKeyJustPressed(EKeys::LeftMouseButton)) Rail->PressPanel(MX,MY);
        if (WasInputKeyJustReleased(EKeys::LeftMouseButton)) Rail->ReleasePanel(MX,MY);
    }
    bWasTouching=bTouching;
    if (Rail->Run && Rail->Run->bRoute) return;
    float DX=0.f,DY=0.f;
    if (IsInputKeyDown(EKeys::RightMouseButton)) GetInputMouseDelta(DX,DY);
    if (Rail->HasRider())
    {
        if (WasInputKeyJustPressed(EKeys::V) || WasInputKeyJustPressed(EKeys::Gamepad_DPad_Down))
            Rail->Command(ER48Command::Cab);
        if (WasInputKeyJustPressed(EKeys::H) || WasInputKeyJustPressed(EKeys::Gamepad_LeftShoulder))
            Rail->Command(ER48Command::Scenic);
        if (WasInputKeyJustPressed(EKeys::F) || WasInputKeyJustPressed(EKeys::Gamepad_RightThumbstick))
            Rail->Command(ER48Command::CentreView);
        else
            Rail->RiderInput(DX,DY,GetInputAnalogKeyState(EKeys::MouseWheelAxis),
                GetInputAnalogKeyState(EKeys::Gamepad_RightX),GetInputAnalogKeyState(EKeys::Gamepad_RightY),
                GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)-
                    GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis),DeltaSeconds);
        return;
    }
    if (WasInputKeyJustPressed(EKeys::H) || WasInputKeyJustPressed(EKeys::Gamepad_LeftShoulder))
        Rail->Command(ER48Command::TicketPanel);
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
    if (WasInputKeyJustPressed(EKeys::Home) || WasInputKeyJustPressed(EKeys::Gamepad_DPad_Down))
        Rail->Command(ER48Command::ReturnToPlatform);
#endif
    // Scoped rail-trial locomotion only. Existing EBM controller is untouched.
    FRotator View=GetControlRotation();
    View.Yaw+=DX*.23+120.*GetInputAnalogKeyState(EKeys::Gamepad_RightX)*DeltaSeconds;
    View.Pitch=FMath::Clamp(FRotator::NormalizeAxis(View.Pitch)-DY*.23+
                             95.*GetInputAnalogKeyState(EKeys::Gamepad_RightY)*DeltaSeconds,-75.,60.);
    SetControlRotation(View);
    if (auto* Arm=Hero->FindComponentByClass<USpringArmComponent>())
    {
        const float Scroll=GetInputAnalogKeyState(EKeys::MouseWheelAxis);
        if (!FMath::IsNearlyZero(Scroll))
            Arm->TargetArmLength=FMath::Clamp(Arm->TargetArmLength-Scroll*50.f,100.f,850.f);
    }
    const FRotator Flat(0.,View.Yaw,0.);
    const float Forward=(IsInputKeyDown(EKeys::W)?1.f:0.f)-(IsInputKeyDown(EKeys::S)?1.f:0.f)
                        +GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
    const float Side=(IsInputKeyDown(EKeys::D)?1.f:0.f)-(IsInputKeyDown(EKeys::A)?1.f:0.f)
                     +GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
    Hero->AddMovementInput(Flat.Vector(),Forward);
    Hero->AddMovementInput(Flat.RotateVector(FVector::RightVector),Side);
    if (WasInputKeyJustPressed(EKeys::SpaceBar) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom))
        Hero->Jump();
    if (WasInputKeyJustReleased(EKeys::SpaceBar) || WasInputKeyJustReleased(EKeys::Gamepad_FaceButton_Bottom))
        Hero->StopJumping();
}

void AEBMGornergratHUD::DrawHUD()
{
    Super::DrawHUD();
    if (auto* S=EBMNativeR48::Find(GetWorld())) S->DrawPanel(Canvas,this);
}

void AEBMGornergratRail::PressPanel(float X,float Y)
{
    if (!Run) return;
    Run->Pressed.Reset();
    for (const auto& B:Run->Buttons)
    {
        if (!B.Bounds.IsInside(FVector2D(X,Y))) continue;
        Run->PressVista=Run->VisibleVista;
        Run->PressDoor=BoardingSide(UGameplayStatics::GetPlayerCharacter(this,0));
        Run->Pressed=EBMRailTickets::Press{static_cast<unsigned>(B.Action),Run->Platform,
            Run->Selected,Run->Train.riding(),Run->Train.arrivals()};
        return;
    }
}

void AEBMGornergratRail::ReleasePanel(float X,float Y)
{
    if (!Run || !Run->Pressed.IsSet()) return;
    const auto Previous=Run->Pressed.GetValue();
    Run->Pressed.Reset();
    for (const auto& B:Run->Buttons)
    {
        if (B.Bounds.IsInside(FVector2D(X,Y)) &&
            (B.Action!=ER48Command::Matterhorn || (Run->PressVista.matches(Run->VisibleVista) &&
                Run->PressVista.matches(Run->PeakAction()))) &&
            (B.Action!=ER48Command::Use || Run->PressDoor==BoardingSide(UGameplayStatics::GetPlayerCharacter(this,0))) &&
            Previous.matches(static_cast<unsigned>(B.Action),Run->Platform,Run->Selected,Run->Train))
        {
            Command(B.Action);
            return;
        }
    }
}

void AEBMGornergratRail::DrawPanel(UCanvas* Surface,AHUD* Painter)
{
    using namespace EBMNativeR48;
    if (!Surface || !Painter || !Run || !Run->bReady || !GEngine) return;
    auto& R=*Run;
    auto& T=R.Train;
    R.Buttons.Reset();
    if (HasRider() && R.bScenic && !R.bRoute) return;
    UFont* Font=GEngine->GetMediumFont();
    if (!Font) return;
    const float W=Surface->ClipX,H=Surface->ClipY;
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
    if (R.bRoute && RoutePaper)
    {
        int32 Money=0;
        auto* Visitor=UGameplayStatics::GetPlayerCharacter(this,0);
        const bool Valid=Visitor && R.Purse.Read(*Visitor,Money);
        Painter->DrawRect(FLinearColor(0.f,.01f,.022f,.74f),0.f,0.f,W,H);
        R48RouteUI::CanvasPainter Art{*Painter,*Surface,*Font,*RoutePaper,R.Buttons,R48RouteUI::Layout(W,H)};
        R48RouteUI::Visit Page{R.Platform,R.Selected,Valid?Money:-1,R.Caution.warning,R.Homeward};
        if (Visitor && Visitor->GetCapsuleComponent() && R.Platform<0 && !T.riding())
        {
            const FVector Feet=Visitor->GetActorLocation()-GetActorLocation()-
                FVector(0.,0.,Visitor->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
            Page.pedestrian={{Feet.X,Feet.Y,Feet.Z},Visitor->GetControlRotation().Yaw,true};
        }
        R.PaintedWalk=R48RouteUI::paint(Art,Art.Ui,R.Track,T,Page);
        return;
    }
#endif
    if (W<=0.f || H<=0.f) return;
    using Strip=EBMRailTickets::WalkPanel;
    const bool Narrow=W<720.f,Compact=R.bCompact && !HasRider();
    const double Ui=Compact ? Strip::scale(W,H):FMath::Clamp(FMath::Min(W/(Narrow?385.:950.),H/545.),.54,1.65);
    const double Width=Compact ? Strip::Width:FMath::Min(Narrow ? 366. : 735.,W/Ui-16.);
    const double L=Compact ? Strip::Margin*Ui:(W-Width*Ui)*.5;
    const double B=Compact ? Strip::Margin*Ui:H-(Narrow?224.:178.)*Ui;
    const FLinearColor Ink=Colour(0x0d2433),White=Colour(0xf4f8f4),Mist=Colour(0xbbd0d4);
    const FLinearColor Teal=Colour(0x6de0d4),Gold=Colour(0xffc253),Panel=Colour(0x1e4051);
    const auto Rect=[&](double X,double Y,double Dx,double Dy,FLinearColor Color)
    {
        Painter->DrawRect(Color,static_cast<float>(L+X*Ui),static_cast<float>(B+Y*Ui),
                          static_cast<float>(Dx*Ui),static_cast<float>(Dy*Ui));
    };
    const auto Label=[&](double X,double Y,const FString& Text,double Size,FLinearColor Color,double MaxW)
    {
        // Measure each line. Long station names must also fit in portrait.
        float TW=0.f,TH=0.f;
        Painter->GetTextSize(Text,TW,TH,Font,1.f);
        const double Scale=Ui*FMath::Min(Size/FMath::Max(1.,static_cast<double>(TH)),
                                        MaxW/FMath::Max(1.,static_cast<double>(TW)));
        Surface->K2_DrawText(Font,Text,FVector2D(L+X*Ui,B+Y*Ui),FVector2D(Scale,Scale),Color,0.f,
            FLinearColor::Transparent,FVector2D::ZeroVector,false,false,false,FLinearColor::Transparent);
    };
    const auto Button=[&](double X,double Y,double Wide,const FString& Title,ER48Command Action,bool bAccent)
    {
        Rect(X,Y,Wide,35.,bAccent ? Gold : Panel);
        Label(X+10.,Y+8.,Title,18.,bAccent?Ink:White,Wide-18.);
        R.Buttons.Add(EBMNativeR48::ActionBox{
            FBox2D(FVector2D(L+Ui*X,B+Ui*Y),FVector2D(L+Ui*(X+Wide),B+Ui*(Y+35.))),Action});
    };
    const bool On=HasRider();
    const bool Near=R.Platform>=0;
    const bool Opening=T.phase()==Phase::Opening;
    const bool Parked=T.doorsOpen() || Opening || T.phase()==Phase::Closing;
    int32 Cash=0;
    auto* Hero=UGameplayStatics::GetPlayerCharacter(this,0);
    const bool Balance=Hero && R.Purse.Read(*Hero,Cash);
    const bool Transfer=AtReturnGate(Hero);
    const auto Offer=R.Homeward.offer(R.Platform,R.Selected,Balance?Cash:-1);
    const bool Resume=Offer==EBMRailTickets::Offer::Continue;
    const bool Reserved=Offer==EBMRailTickets::Offer::Reserved;
    const bool CanPay=Resume || Offer==EBMRailTickets::Offer::Buy;
    const FString End=Station(T.way()>0 ? 5:0);
    const FString State=R.Caution.stopped ? TEXT("Stopped") : R.Caution.warning ? TEXT("Braking") :
                 T.held() ? TEXT("Holding") : T.doorsOpen() ? TEXT("Doors open") :
                 Opening ? TEXT("Opening") : T.phase()==Phase::Closing ? TEXT("Closing") : TEXT("Next stop");
    const auto SelectedTimes=(!On && Near) ? EBMRailTickets::quote(T,R.Track,R.Platform,R.Selected):
        EBMRailTickets::Times{};
    FString Title;
    if (On) Title=FString(R.Car.second?TEXT("Car B  /  "):TEXT("Car A  /  "))+Station(Parked?T.station():T.next())+TEXT("   /   ")+State;
    else if (Near) Title=FString(BoardingSide(Hero)<0?TEXT("B  /  "):TEXT("A  /  "))+Station(R.Platform)+TEXT("  >  ")+Station(R.Selected);
    else if (Transfer) Title=TEXT("Zermatt GGB   /   Exit");
    else Title=Parked ? Station(T.station())+TEXT("   /   ")+State : TEXT("Next stop   ")+Station(T.next());
    FString Hint;
    if (R.Caution.warning) Hint=TEXT("Train approaching. Step clear of the rails.");
    else if (R.MessageUntil>R.Now) Hint=R.Message;
    else if (Transfer && !Near) Hint=TEXT("Free transfer to High Ridge   /   Home for the platform");
    else if (!On && !Near)
    {
        Hint=R.Homeward.enabled ? TEXT("Find a marked door   /   Home returns to the platform") :
            TEXT("Walk to the marked doors   /   WASD to move   /   right-drag to look");
        if (Hero && Hero->GetCapsuleComponent())
        {
            const FVector Feet=Hero->GetActorLocation()-GetActorLocation()-
                FVector(0.,0.,Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
            const auto Goal=EBMRailPlatforms::guideToDoor(R.Track,{Feet.X,Feet.Y,Feet.Z});
            if (Goal.station>=0)
            {
                const double Relative=FRotator::NormalizeAxis(Point(Goal.delta).Rotation().Yaw-
                    Hero->GetControlRotation().Yaw);
                const TCHAR* Guide=FMath::Abs(Relative)<28.?TEXT("ahead"):
                    FMath::Abs(Relative)>148.?TEXT("behind"):Relative>0.?TEXT("right"):TEXT("left");
                const TCHAR* Waypoint=Goal.aim==EBMRailPlatforms::Aim::Ramp ? TEXT("Ramp entrance") :
                    Goal.aim==EBMRailPlatforms::Aim::Platform ? TEXT("Platform") :
                    Goal.side>0?TEXT("Door A"):TEXT("Door B");
                Hint=FString::Printf(TEXT("%s   /   %s   %.1f m %s"),*Station(Goal.station),
                    Waypoint,Goal.metres,Guide);
            }
        }
    }
    else if (!On && Near)
    {
        if (Offer==EBMRailTickets::Offer::ReturnToStop)
            Hint=TEXT("Press Home to use your paid ticket from ")+Station(R.Homeward.pausedAt)+TEXT(".");
        else if ((Reserved || !CanPay) && R.Platform==0 && R.Homeward.enabled && Balance)
            Hint=TEXT("Trial purse spent. Relaunch to start a new journey.");
        else if (Reserved) Hint=TEXT("Last fare reserved. Choose Zermatt GGB for the return.");
        else if (!CanPay) Hint=TEXT("You need GBP 2 for a ticket.");
        else if (!SelectedTimes.available()) Hint=TEXT("Service held. Wait for the platform to clear.");
        else if (Resume) Hint=SelectedTimes.board>0. ? TEXT("Paid return to Zermatt GGB   /   Q to wait") :
            TEXT("Return paid   /   E to continue at no extra cost");
        else if (SelectedTimes.board>0.)
            Hint=TEXT("Board in ")+Clock(SelectedTimes.board)+TEXT("   /   Q skips the wait");
        else
            Hint=TEXT("Doors close in ")+Clock(SelectedTimes.closes)+TEXT("   /   E to board");
    }
    else if (T.held()) Hint=TEXT("Please keep the doorway clear.");
    else if (On && !Parked)
    {
        const double Eta=EBMRailBoards::untilDestination(T,R.Track);
        Hint=TEXT("Next in ")+Clock(T.secondsToNextOpen())+TEXT("   /   ")+Station(T.target());
        if (Eta>=0.) Hint+=TEXT(" in ")+Clock(Eta);
        if (!Narrow) Hint+=FString::Printf(TEXT("   /   %d m"),FMath::RoundToInt32(
            2800.+R.Track.at(T.distance()).z*.01));
    }
    else if (T.doorsOpen()) Hint=TEXT("To ")+End+TEXT("   /   Doors close in ")+Clock(T.remaining());
    else Hint=State+TEXT("   /   Service to ")+End;
    if (Compact)
    {
        const double Dy=Transfer?Strip::WithTransfer:Strip::Height;
        Rect(0.,0.,Width,Dy,Ink);
        Rect(0.,0.,4.,Dy,Gold);
        Label(14.,10.,Title,20.,White,316.);
        if (Balance)
            Label(336.,11.,FString::Printf(TEXT("GBP %d"),Cash),17.,Teal,106.);
        Label(14.,39.,Hint,16.,R.Caution.warning?Gold:Mist,Width-28.);
        const auto Key=[&](EBMRailTickets::Cell Box,const FString& Text,ER48Command A,bool Accent=false)
        {
            Button(Box.left,Box.top,Box.width,Text,A,Accent);
        };
        Key(Strip::Full,TEXT("H  Full"),ER48Command::TicketPanel);
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
        if (RoutePaper) Key(Strip::Map,TEXT("M Map"),ER48Command::Route);
#endif
        if (Near)
        {
            const bool Open=T.serves(R.Platform,R.Selected) && SelectedTimes.available();
            Key(Strip::Prev,TEXT("<"),ER48Command::Previous);
            Key(Strip::Next,TEXT(">"),ER48Command::Next);
            Key(Strip::Wait,TEXT("Q Wait"),ER48Command::Wait,!Open && CanPay);
            Key(Strip::Board,Resume?TEXT("E Continue"):Reserved && R.Platform>0 ? TEXT("E Return") :
                TEXT("E GBP 2"),ER48Command::Use,Open && CanPay);
        }
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
        else Key(Strip::Home,TEXT("Home   Return to ")+Station(R.ReturnStop),
                 ER48Command::ReturnToPlatform,R.Caution.warning);
#endif
        if (Transfer) Key(Strip::Transfer,TEXT("T / B    Transfer to High Ridge"),ER48Command::HighRidge);
        return;
    }
    if (Near && !On)
    {
        const double Top=Narrow?-108.:-64.;
        if (Transfer)
            Button(0.,Top-40.,Width,TEXT("T / B    Transfer to High Ridge"),ER48Command::HighRidge,false);
        Rect(0.,Top,Width,-Top,Ink);
        Rect(0.,Top,5.,-Top,Gold);
        for (int32 S=0; S<NumStations; ++S)
        {
            const auto Tile=EBMRailTickets::stationCell(S,Width,Narrow);
            const bool Here=S==R.Platform,Chosen=S==R.Selected;
            const auto Times=Chosen?SelectedTimes:EBMRailTickets::quote(T,R.Track,R.Platform,S);
            const auto TicketType=R.Homeward.offer(R.Platform,S,Balance?Cash:-1);
            const FString Duration=Here ? FString(TEXT("You are here")) :
                TicketType==EBMRailTickets::Offer::Continue ? FString(TEXT("Paid return")) :
                TicketType==EBMRailTickets::Offer::Reserved ? FString(TEXT("Return only")) :
                Times.available() ? FString(TEXT("Ride "))+Clock(Times.ride) : FString(TEXT("On hold"));
            Rect(Tile.left,Tile.top,Tile.width,Tile.height,Chosen?Teal:Here?Ink:Panel);
            Label(Tile.left+6.,Tile.top+4.,Station(S),16.,Chosen?Ink:Here?Gold:White,Tile.width-12.);
            Label(Tile.left+6.,Tile.top+24.,Duration,14.,Chosen?Ink:Here?Gold:Mist,Tile.width-12.);
            if (!Here)
            {
                const auto Action=static_cast<ER48Command>(static_cast<int32>(ER48Command::ToZermatt)+S);
                R.Buttons.Add(EBMNativeR48::ActionBox{
                    FBox2D(FVector2D(L+Ui*Tile.left,B+Ui*Tile.top),
                        FVector2D(L+Ui*(Tile.left+Tile.width),B+Ui*(Tile.top+Tile.height))),Action});
            }
        }
    }
    const double Height=Narrow?212.:166.;
    Rect(0.,0.,Width,Height,Ink);
    Rect(0.,0.,5.,Height,Gold);
    const TCHAR* RouteTitle=T.pace()==EBMAlpine::Pace::Preview5 ? (On?TEXT("R48   /   5x TRAVEL"):TEXT("R48  /  5x")) :
        (On?TEXT("R48   /   GORNERGRAT BAHN"):TEXT("R48  /  GGB"));
    Label(18.,10.,RouteTitle,16.,Teal,Width*(On?.415:.23)-22.);
    if (!On)
    {
        const double X=Width*.24;
        const double Size=Width*.17;
        Rect(X,4.,Size,25.,Panel);
        Label(X+6.,9.,TEXT("H   Small"),15.,White,Size-12.);
        R.Buttons.Add(ActionBox{
            FBox2D(FVector2D(L+Ui*X,B+Ui*4.),FVector2D(L+Ui*(X+Size),B+Ui*29.)),ER48Command::TicketPanel});
    }
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
    if (RoutePaper)
    {
        const double X=Width*.425;
        const double Size=Width*.153;
        Rect(X,4.,Size,25.,Panel);
        Label(X+6.,9.,TEXT("M    Map"),15.,White,Size-12.);
        R.Buttons.Add(ActionBox{
            FBox2D(FVector2D(L+Ui*X,B+Ui*4.),FVector2D(L+Ui*(X+Size),B+Ui*29.)),ER48Command::Route});
    }
#endif
    if (Balance)
        Label(Width*.6,10.,FString::Printf(TEXT("%s   GBP %d"),R.Purse.bPlayerWallet?TEXT("Wallet"):TEXT("Trial purse"),Cash),
              15.,Mist,Width*.4-14.);
    Label(18.,33.,Title,23.,White,Width*(Narrow?.72:.64)-20.);
    if (On)
        Label(Width*(Narrow?.75:.68),35.,FString::Printf(TEXT("%.1f km/h"),FMath::Abs(T.velocity())*.036),
              17.,Gold,Width*(Narrow?.25:.32)-15.);
    else if (Near) Label(Width*(Narrow?.75:.68),35.,Resume?TEXT("PAID"):TEXT("GBP 2"),17.,Gold,Width*.25-16.);
    const double RailW=Width-44.;
    const double RouteLength=R.Track.stop.back()-R.Track.stop.front();
    const auto Along=[&](double D){return 22.+RailW*(D-R.Track.stop.front())/RouteLength;};
    Rect(22.,70.,RailW,3.,Panel);
    for (int32 S=0; S<NumStations; ++S)
    {
        const double X=Along(R.Track.stop[S]);
        Rect(X-3.,68.,7.,7.,S==(On?T.target():R.Selected) ? Teal:Mist);
    }
    Rect(Along(T.distance())-6.,65.,12.,13.,Gold);
    Label(18.,85.,Hint,16.,Mist,Width-32.);
    if (On)
    {
        R.VisibleVista=R.PeakAction();
        const auto Peak=R.VisibleVista.action;
        const double Space=Width-(R.bSignals?204.:0.);
        if (Peak!=EBMRailVista::Action::None && Space>=103.)
        {
            const TCHAR* Caption=Peak==EBMRailVista::Action::Return ? TEXT("Back to my view") :
                Peak==EBMRailVista::Action::Watch ? TEXT("View Matterhorn") : TEXT("Skip to Matterhorn");
            Button(0.,-40.,FMath::Min(244.,Space),Caption,ER48Command::Matterhorn,
                   Peak==EBMRailVista::Action::Watch);
        }
        if (R.bSignals)
            Button(Width-196.,-40.,196.,R.bCab ? TEXT("V   Passenger view") : TEXT("V   Front cab"),
                   ER48Command::Cab,false);
        const double Each=(Width-53.)/4.;
        const bool bRefund=T.doorsOpen() && T.boardedAt()==T.station();
        Button(16.,112.,Each,bRefund ? (R.Homeward.pausedAt>0?TEXT("E   Step off"):TEXT("E   Refund")) :
               T.doorsOpen()?TEXT("E   Get off"):TEXT("E   Locked"),
               ER48Command::Use,T.doorsOpen());
        Button(23.+Each,112.,Each,TEXT("C   View"),ER48Command::Camera,false);
        Button(30.+2.*Each,112.,Each,Narrow?TEXT("N Next"):TEXT("N   Next stop"),ER48Command::NextCall,false);
        Button(37.+3.*Each,112.,Each,Narrow?TEXT("K Skip"):TEXT("K   Skip ride"),ER48Command::Skip,!T.doorsOpen());
        if (!Narrow) Label(18.,149.,TEXT("Right-drag to look     /     Wheel to zoom     /     F   Centre     /     H   Hide panel"),
                           13.,Mist,Width-34.);
    }
    else if (Near)
    {
        const bool Ready=T.serves(R.Platform,R.Selected) && SelectedTimes.available();
        const double Small=Narrow?(Width-39.)*.5:119.;
        Button(16.,112.,Small,TEXT("<   Previous"),ER48Command::Previous,false);
        Button(23.+Small,112.,Small,TEXT("Next   >"),ER48Command::Next,false);
        const double X=Narrow?16.:30.+2.*Small;
        const double Y=Narrow?156.:112.;
        const double Large=(Width-X-23.)*.5;
        Button(X,Y,Large,TEXT("Q   Wait"),ER48Command::Wait,!Ready && CanPay);
        const TCHAR* ActionText=Resume ? TEXT("E   Continue") :
            Reserved && R.Platform>0 ? TEXT("E   Select return") : TEXT("E   Board");
        Button(X+Large+7.,Y,Large,ActionText,ER48Command::Use,Ready && CanPay);
    }
    else
    {
#if defined(EBM_RAIL_TRIAL) && EBM_RAIL_TRIAL
        if (Transfer)
            Button(0.,-40.,Width,TEXT("T / B    Transfer to High Ridge"),ER48Command::HighRidge,true);
        Button(16.,112.,Width-32.,TEXT("Home   Return to ")+Station(R.ReturnStop),
               ER48Command::ReturnToPlatform,R.Caution.warning);
#else
        Label(18.,116.,TEXT("R48    |    Stand by either pair of sliding doors."),17.,White,Width-33.);
#endif
    }
    if (Narrow && On) Label(18.,163.,TEXT("Right-drag   /   Wheel   /   F   Centre   /   H   Hide"),15.,Teal,Width-35.);
    else if (Narrow && !Near) Label(18.,163.,TEXT("Zermatt   /   Riffelberg   /   Gornergrat"),15.,Teal,Width-35.);
}
