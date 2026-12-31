#include "BTEStudio.h"
#include "BTEScenery.h"
#include "BTEUnits.h"
#include "Components/SceneComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "CineCameraActor.h"
#include "CineCameraComponent.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "MovieSceneSequencePlayer.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace
{
using namespace bte::art;
const TCHAR* const Coatings[]={
    TEXT("Steel"),TEXT("Brass"),TEXT("Paint"),TEXT("Lacquer"),TEXT("Rubber"),TEXT("Timber"),
    TEXT("Brick"),TEXT("Slate"),TEXT("Tile"),TEXT("Cloth"),TEXT("Skin"),TEXT("Paper"),
    TEXT("Foliage"),TEXT("Frost"),TEXT("Glass"),TEXT("Glow"),TEXT("Bulb"),TEXT("Beam"),
    TEXT("Foam"),TEXT("Water"),TEXT("TV"),TEXT("Snow"),TEXT("Firmament")
};
static_assert(UE_ARRAY_COUNT(Coatings)==finishes);
FTransform Pose(Transform T)
{
    auto R=FRotationMatrix::MakeFromXY(BTEUnits::Normal(T.basis.x),BTEUnits::Normal(T.basis.y));
    return FTransform(R.ToQuat(),BTEUnits::Point(T.at),FVector(T.scale));
}
UProceduralMeshComponent* Surface(AActor* Owner)
{
    auto* C=NewObject<UProceduralMeshComponent>(Owner);
    C->SetMobility(EComponentMobility::Movable);
    C->SetupAttachment(Owner->GetRootComponent());
    C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->bUseAsyncCooking=false;
    return C;
}
void Write(UProceduralMeshComponent& Surface,const Group& G,
           const TArray<TObjectPtr<UMaterialInterface>>& Mats)
{
    int32 Index=0;
    // Use the packed mesh-section route. It accepts the original sRGB bytes
    // with an explicit conversion to linear vertex colours and one UV stream.
    for(const auto& [Style,MeshData]:G.sections)
    {
        if(MeshData.indices.empty())continue;
        FProcMeshSection Section;
        Section.bEnableCollision=false;
        Section.ProcVertexBuffer.Reserve(int32(MeshData.vertices.size()));
        for(const auto& Src:MeshData.vertices)
        {
            FProcMeshVertex Vertex;
            Vertex.Position=BTEUnits::Point(Src.p);
            Vertex.Normal=BTEUnits::Normal(Src.n);
            Vertex.Tangent=FProcMeshTangent(BTEUnits::Normal(Src.t),true);
            Vertex.UV0=FVector2D(Src.u,Src.v);
            Vertex.Color=BTEUnits::Light(Src.rgb).ToFColor(false);
            Section.SectionLocalBox+=Vertex.Position;
            Section.ProcVertexBuffer.Add(Vertex);
        }
        Section.ProcIndexBuffer.Reserve(int32(MeshData.indices.size()));
        for(size_t J=0;J+2<MeshData.indices.size();J+=3)
        {
            Section.ProcIndexBuffer.Add(MeshData.indices[J]);
            Section.ProcIndexBuffer.Add(MeshData.indices[J+2]);
            Section.ProcIndexBuffer.Add(MeshData.indices[J+1]);
        }
        Surface.SetProcMeshSection(Index,Section);
        if(Surface.GetMaterial(Index)!=Mats[bte::index(Style)].Get())
            Surface.SetMaterial(Index,Mats[bte::index(Style)].Get());
        ++Index;
    }
    for(int32 I=Index;I<Surface.GetNumSections();++I)
    {
        const auto* Old=Surface.GetProcMeshSection(I);
        if(Old&&!Old->ProcVertexBuffer.IsEmpty())Surface.ClearMeshSection(I);
    }
    Surface.SetCastShadow(G.casts);
    Surface.SetVisibility(Index>0);
    if(!Surface.IsRegistered())Surface.RegisterComponent();
}
void FilmLens(const bte::Lens& L,FTransform& T,float& Angle)
{
    T=FTransform(BTEUnits::Normal(L.look-L.eye).Rotation(),BTEUnits::Point(L.eye));
    Angle=float(L.fov);
}
}
ABTEStudio::ABTEStudio()
{
    PrimaryActorTick.bCanEverTick=false;
    auto* Root=CreateDefaultSubobject<USceneComponent>(TEXT("ChapterStage"));
    SetRootComponent(Root);
    Feed=CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("OutsideBroadcast"));
    Feed->SetupAttachment(Root);
    Feed->bCaptureEveryFrame=false;Feed->bCaptureOnMovement=false;
    Feed->bAlwaysPersistRenderingState=false;
    Feed->CaptureSource=ESceneCaptureSource::SCS_SceneColorHDR;
    Rim=CreateDefaultSubobject<UPointLightComponent>(TEXT("RubberEdge"));Rim->SetupAttachment(Root);
    Rim->SetMobility(EComponentMobility::Movable);Rim->SetCastShadows(false);
    Rim->SetIntensityUnits(ELightUnits::Lumens);
    KeyLight=CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("MoonToDawn"));
    SkyFill=CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Bounce"));
    for(auto* Directional:{KeyLight.Get(),SkyFill.Get()})
    {
        Directional->SetupAttachment(Root);
        Directional->SetMobility(EComponentMobility::Movable);
    }
    SkyFill->SetCastShadows(false);
    Mist=CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("HarbourMist"));
    Mist->SetupAttachment(Root);Mist->SetMobility(EComponentMobility::Movable);
}
bool ABTEStudio::Prepare(FString& Error)
{
    Scenery=MakeShared<FBTEScenery>();
    for(const auto* Name:Coatings)
    {
        auto Path=FString::Printf(TEXT("/Game/BornToEscape/Surfaces/M_%s.M_%s"),Name,Name);
        auto* Mat=LoadObject<UMaterialInterface>(nullptr,*Path);
        if(!Mat){Error=TEXT("Missing chapter material ")+Path;return false;}
        Surfaces.Add(Mat);
    }
    auto* Horizon=UMaterialInstanceDynamic::Create(Surfaces[bte::index(Finish::Firmament)].Get(),this);
    if(!Horizon){Error=TEXT("Cannot attach the chapter sky.");return false;}
    Surfaces[bte::index(Finish::Firmament)]=Horizon;
    Picture=NewObject<UTextureRenderTarget2D>(this);
    Picture->ClearColor=FLinearColor(.013f,.02f,.019f);
    Picture->RenderTargetFormat=RTF_RGBA16f;
    Picture->InitAutoFormat(896,504);Picture->UpdateResourceImmediate(true);
    Feed->TextureTarget=Picture;
    auto* TV=UMaterialInstanceDynamic::Create(Surfaces[bte::index(Finish::TV)].Get(),this);
    if(!TV){Error=TEXT("Cannot create the laboratory monitor.");return false;}
    TV->SetTextureParameterValue(TEXT("Broadcast"),Picture);
    Surfaces[bte::index(Finish::TV)]=TV;
    for(TActorIterator<ACineCameraActor> It(GetWorld());It;++It)
    {
        if(It->ActorHasTag(TEXT("BTE_Director")))
        {
            if(Cinema){Error=TEXT("More than one tagged broadcast camera.");return false;}
            Cinema=*It;
        }
    }
    auto* Reel=LoadObject<ULevelSequence>(nullptr,
        TEXT("/Game/BornToEscape/Cinema/LS_FollowTheLights.LS_FollowTheLights"));
    if(!Reel||!Cinema){Error=TEXT("Missing the isolated film or its tagged camera.");return false;}
    FMovieSceneSequencePlaybackSettings Settings;
    Settings.bAutoPlay=false;Settings.bDisableCameraCuts=true;
    ALevelSequenceActor* PlayerActor=nullptr;
    Film=ULevelSequencePlayer::CreateLevelSequencePlayer(GetWorld(),Reel,Settings,PlayerActor);
    if(!Film||!PlayerActor){Error=TEXT("Could not bind the broadcast sequence.");return false;}
    return true;
}
void ABTEStudio::StopFilm()
{
    if(Film)Film->Stop();
    if(Scenery)Scenery->bInMovie=false;
}
bool ABTEStudio::Shoot(const bte::World& W,const bte::Director& Pad,FString& Error)
{
    auto& S=W.state();
    FilmLens(Pad.lens,CameraPose,Angle);
    if(!S.intro())
    {
        if(Scenery->bInMovie)StopFilm();
        return true;
    }
    Scenery->bInMovie=true;
    const int32 Frame=FMath::Clamp(FMath::FloorToInt32(S.movie*100.+1.e-6),0,4499);
    // Only the sequence evaluates the physical camera. The controller projects
    // its result, preserving skip/finish parity and a reduced-motion override.
    Film->SetPlaybackPosition(FMovieSceneSequencePlaybackParams(
        FFrameTime(FFrameNumber(Frame)),EUpdatePositionMethod::Jump));
    if(!W.options.lowerMotion)
    {
        auto* Lens=Cinema->GetCineCameraComponent();
        CameraPose=Cinema->GetActorTransform();Angle=Lens->GetHorizontalFieldOfView();
        const auto Expected=bte::worldLens(bte::frame(Frame*.01));
        if(CameraPose.ContainsNaN()||!FMath::IsFinite(Angle)||
           FVector::Dist(CameraPose.GetLocation(),BTEUnits::Point(Expected.eye))>100.*bte::lensToleranceMetres||
           FVector::DotProduct(CameraPose.GetRotation().GetForwardVector(),
              BTEUnits::Normal((Expected.look-Expected.eye).unit()))<bte::headingToleranceDot||
           FMath::Abs(CameraPose.Rotator().Roll)>bte::rollToleranceDeg||
           FMath::Abs(Angle-Expected.fov)>bte::fovToleranceDeg)
        {
            Error=FString::Printf(TEXT("Check the Sequencer binding at frame %d."),Frame);
            return false;
        }
    }
    if(S.movie>=38.56&&S.movie-Scenery->LastCapture>=(W.options.simple?.079:.033))
    {
        const auto News=S.movie<bte::returnToReporter ?
            bte::worldLens(bte::frame(38.699,W.options.lowerMotion)):bte::broadcastLens;
        Feed->SetWorldLocationAndRotation(BTEUnits::Point(News.eye),BTEUnits::Normal(News.look-News.eye).Rotation());
        Feed->FOVAngle=float(News.fov);Feed->CaptureScene();Scenery->LastCapture=S.movie;
    }
    return true;
}
bool ABTEStudio::Present(const bte::World& W,const bte::Director& Pad,double Vocal,float Dt,FString& Error)
{
    const auto& S=W.state();
    auto& Prep=*Scenery;
    const int32 Code=S.intro()?-2:bte::index(bte::art::Production::setFor(S.room()));
    int32 Quality=W.options.simple?1:2;
    if(Code!=Prep.Mode||Quality!=Prep.Quality)
    {
        // Release old CPU mesh arrays before the successor starts allocating.
        // Render-thread resource retirement is asynchronous. Never force GC.
        for(auto& Item:Fixed)if(Item)
        {
            Item->UnregisterComponent();
            Item->ClearAllMeshSections();
            Item->DestroyComponent();
        }
        for(auto& Item:Contact)if(Item)
        {
            Item->ClearAllMeshSections();
            Item->SetVisibility(false);
        }
        Prep.Changes.clear();Prep.Previous.clear();
        Prep.LastCapture=-100.;
        Fixed.Reset();Prep.Mode=Code;Prep.Quality=Quality;
        Prep.LastRoom=-99;
        auto& Set=Prep.Stage;
        if(S.intro())Set.prologue(Quality);else Set.build(S.room(),Quality);
        auto Budget=budget(Set.scene);
        if(!withinLimits(Budget,Quality))
        {
            Error=TEXT("Chapter geometry outside the review budget.");return false;
        }
        for(auto& Part:Set.scene)
        {
            auto* Item=Surface(this);
            Write(*Item,Part,Surfaces);Fixed.Add(Item);
            Part.sections.clear(); // local mesh arrays are now owned by the render components
        }
        UE_LOG(LogTemp,Display,TEXT("BTE MOUNT %d quality %d groups %d indices %llu sections %llu lamps %llu"),
               Code,Quality,Fixed.Num(),static_cast<unsigned long long>(3*Budget.triangles),
               static_cast<unsigned long long>(Budget.batches),static_cast<unsigned long long>(Budget.lights));
    }
    auto Cue=bte::art::cueFor(W,Vocal);
    for(int32 I=0;I<Fixed.Num();++I)
    {
        const auto& G=Prep.Stage.scene[size_t(I)];
        if(!G.animate)continue;
        auto T=G.animate(Cue);auto& Item=Fixed[I];
        if(T.scale>0.)
        {
            Item->SetWorldTransform(Pose(T));
            if(!Item->IsVisible())Item->SetVisibility(true);
        }
        else if(Item->IsVisible())Item->SetVisibility(false);
    }
    Prep.Previous.swap(Prep.Changes);
    Prep.Stage.moving(W,Prep.Changes,Quality);
    if(!withinLimits(budget(Prep.Changes),Quality,true))
    {
        Error=TEXT("Chapter live mesh budget exceeded.");return false;
    }
    int32 Count=int32(Prep.Changes.size());
    while(Contact.Num()<Count)Contact.Add(Surface(this));
    for(int32 I=0;I<Count;++I)
    {
        const auto& G=Prep.Changes[size_t(I)];
        auto T=G.animate?G.animate(Cue):Transform{};
        auto* Item=Contact[I].Get();
        Item->SetWorldTransform(T.scale>0.?Pose(T):FTransform::Identity);
        const auto* Old=size_t(I)<Prep.Previous.size()?&Prep.Previous[size_t(I)]:nullptr;
        const auto Plan=contactUpload(Item->IsRegistered()?Old:nullptr,G);
        if(Plan.replace)Write(*Item,G,Surfaces);
        else if(Plan.vertices)
        {
            int32 Slot=0;
            for(const auto& [Style,MeshData]:G.sections)
            {
                if(Plan.changed(Style))Prep.Uploads.Send(*Item,Slot,MeshData);
                ++Slot;
            }
        }
        const bool Visible=T.scale>0.&&!G.sections.empty();
        if(Item->IsVisible()!=Visible)Item->SetVisibility(Visible);
    }
    for(int32 I=Count;I<Contact.Num();++I)Contact[I]->SetVisibility(false);
    Illuminate(W,Pad,Vocal);
    if(!Shoot(W,Pad,Error))return false;
    (void)Dt;
    return true;
}
