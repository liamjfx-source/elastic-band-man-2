#include "R48Stock.h"

#include "R48StockFormat.h"
#include "R48Finishes.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UObject/UObjectGlobals.h"

namespace
{
FLinearColor StockColour(uint32 Rgb)
{
    return FLinearColor::FromSRGBColor(FColor(static_cast<uint8>(Rgb>>16),
        static_cast<uint8>(Rgb>>8),static_cast<uint8>(Rgb),255));
}

UMaterialInterface* Prepared(const TCHAR* Name)
{
    const FString File=FPaths::Combine(FPaths::ProjectContentDir(),TEXT("RailTrial/Finishes"),
                                         FString(Name)+TEXT(".uasset"));
    if(!FPaths::FileExists(File))return nullptr;
    const FString Path=FString::Printf(TEXT("/Game/RailTrial/Finishes/%s.%s"),Name,Name);
    return LoadObject<UMaterialInterface>(nullptr,*Path);
}
}

bool FR48Stock::Install(AActor& Rail, const EBMAlpine::Line& Line,
                        const TWeakObjectPtr<USceneComponent> (&Parents)[7],
                        UStaticMesh& Cube,UMaterialInterface& Basic)
{
    using namespace EBMRailMotion;
    if(!Guide.fit(Line) || !Illumination.fit(Line))return false;
    bOriginalLights=FParse::Param(FCommandLine::Get(),TEXT("EBMRailOriginalLights"));
    R48StockFormat::Data Model;
    const FString File=FPaths::Combine(FPaths::ProjectContentDir(),TEXT("RailTrial/POLARIS.r48v"));
    TArray<uint8> Buffer;
    if(!FFileHelper::LoadFileToArray(Buffer,*File) ||
       !Model.decode(Buffer.GetData(),static_cast<std::size_t>(Buffer.Num())))return false;
    Buffer.Empty();
    for(int32 I=0;I<Parts;++I)
    {
        auto* Piece=NewObject<UProceduralMeshComponent>(&Rail,NAME_None,RF_Transient);
        Rail.AddInstanceComponent(Piece);
        Piece->SetupAttachment(I<Trucks ? Parents[I].Get() : Rail.GetRootComponent());
        Piece->SetMobility(EComponentMobility::Movable);
        Piece->SetGenerateOverlapEvents(false);
        Piece->SetCanEverAffectNavigation(false);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetCastShadow(true);
        Pieces[I]=Piece;
    }
    UMaterialInterface* Metal=Prepared(TEXT("M_R48_Paint"));
    UMaterialInterface* Glass=Prepared(TEXT("M_R48_Glass"));
    bGlass=Glass!=nullptr;
    const bool bPBR=FParse::Param(FCommandLine::Get(),TEXT("EBMRailPBR"));
    if(bPBR && (!Metal || !Glass))return false;
    TMap<uint32,UMaterialInstanceDynamic*> Colours;
    int32 Slots[Parts]={};
    int32 Drawn=0;
    const TArray<FVector2D> UVs;
    const TArray<FLinearColor> VertexPaint;
    const TArray<FProcMeshTangent> Tangents;
    for(const auto& Section:Model.sections)
    {
        // Never fill the windows with opaque faces in a basic installation.
        if(Section.kind==1 && !Glass)continue;
        auto* Piece=Pieces[Section.part].Get();
        if(!Piece)return false;
        const int32 Slot=Slots[Section.part]++;
        TArray<FVector> Points;
        TArray<FVector> Normals;
        TArray<int32> Indices;
        Points.Reserve(static_cast<int32>(Section.points.size()));
        Normals.Reserve(static_cast<int32>(Section.points.size()));
        Indices.Reserve(static_cast<int32>(Section.indices.size()));
        for(const auto& V:Section.points)
        {
            Points.Emplace(V.x,V.y,V.z);
            Normals.Add(FVector(V.nx,V.ny,V.nz).GetSafeNormal());
        }
        for(const auto Idx:Section.indices)Indices.Add(static_cast<int32>(Idx));
        Piece->CreateMeshSection_LinearColor(Slot,Points,Indices,Normals,UVs,VertexPaint,Tangents,false);
        Drawn+=Indices.Num()/3;
        auto*& Material=Colours.FindOrAdd(Section.paint+(Section.kind<<24));
        if(!Material)
        {
            UMaterialInterface* Parent=Section.kind==1 ? Glass : (Metal ? Metal : &Basic);
            Material=UMaterialInstanceDynamic::Create(Parent,&Rail);
            if(!Material)return false;
            Material->SetVectorParameterValue(TEXT("Color"),StockColour(Section.paint));
            if(bPBR)
            {
                const auto Surface=R48Finishes::lookup(Section.paint,Section.kind);
                // Old constant-only parents have no such named parameters.
                // Decline mixed extracts instead of logging unchanged paint.
                const FName Roughness(TEXT("R48Roughness"));
                const FName Metallic(TEXT("R48Metallic"));
                if(!Surface.Found ||
                   !FMath::IsNearlyEqual(Material->K2_GetScalarParameterValue(Roughness),
                                          Section.kind==1 ? .085f:.37f))return false;
                Material->SetScalarParameterValue(Roughness,Surface.Roughness);
                if(Section.kind!=1)
                {
                    if(!FMath::IsNearlyEqual(Material->K2_GetScalarParameterValue(Metallic),.18f))return false;
                    Material->SetScalarParameterValue(Metallic,Surface.Metallic);
                }
                if(!FMath::IsNearlyEqual(Material->K2_GetScalarParameterValue(Roughness),Surface.Roughness) ||
                   (Section.kind!=1 && !FMath::IsNearlyEqual(
                       Material->K2_GetScalarParameterValue(Metallic),Surface.Metallic)))return false;
            }
            if(Metal && Section.kind!=1)
            {
                const float Gain=bOriginalLights ? 2.1f : EBMRailLamps::glow(Section.paint);
                Material->SetScalarParameterValue(TEXT("Glow"),Section.kind==2 ? Gain:0.f);
            }
        }
        Piece->SetMaterial(Slot,Material);
    }
    for(int32 I=0;I<Parts;++I)
    {
        auto* Piece=Pieces[I].Get();
        if(!Piece || !Slots[I])return false;
        Piece->RegisterComponent();
    }
    if(bPBR)
    {
        if(Colours.Num()!=R48Finishes::Count)return false;
        UE_LOG(LogTemp,Display,TEXT("EBM_R48_SURFACE setup=PBR palette=%d"),Colours.Num());
    }
    // The original 2844d83 light rig is available for a same-camera comparison.
    if (bOriginalLights)
    {
        for(int32 Side=0;Side<2;++Side)
        for(double Station:{210.,485.,1050.})
        {
            auto* Light=NewObject<UPointLightComponent>(&Rail,NAME_None,RF_Transient);
            Rail.AddInstanceComponent(Light);
            Light->SetupAttachment(Parents[Side].Get());
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetRelativeLocation(FVector((Side?-1.:1.)*Station,0.,282.));
            Light->SetLightColor(FLinearColor(1.f,.86f,.69f));
            Light->SetIntensityUnits(ELightUnits::Lumens);
            Light->SetIntensity(Station==485. ? 560.f:385.f);
            Light->SetAttenuationRadius(310.f);
            Light->SetSourceRadius(12.f);
            Light->SetCastShadows(false);
            Light->RegisterComponent();
        }
    }
    else
    {
        // One downward fill between each pair of physical strips. Floor
        // and upholstery receive light without aiming it at the ceiling.
        namespace Lamps=EBMRailLamps;
        for(int32 I=0;I<Lamps::Count;++I)
        {
            auto* Light=NewObject<USpotLightComponent>(&Rail,NAME_None,RF_Transient);
            Rail.AddInstanceComponent(Light);
            Light->SetupAttachment(Parents[Lamps::frame(I)].Get());
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetRelativeLocationAndRotation(FVector(Lamps::along(I),0.,Lamps::Height),
                                                  FRotator(-90.,0.,0.));
            Light->SetLightColor(FLinearColor(1.f,.89f,.77f));
            Light->SetIntensityUnits(ELightUnits::Candelas);
            Light->SetOuterConeAngle(static_cast<float>(Lamps::Outer));
            Light->SetInnerConeAngle(static_cast<float>(Lamps::Inner));
            Light->SetAttenuationRadius(static_cast<float>(Lamps::Radius));
            Light->SetSourceRadius(3.f);
            Light->SetSoftSourceRadius(13.f);
            Light->SetCastShadows(false);
            PreviousCandela[I]=static_cast<float>(Illumination.candela(I,Line.stop.front()));
            Light->SetIntensity(PreviousCandela[I]);
            Light->RegisterComponent();
            Aisle[I]=Light;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("EBM_R48_CABIN setup=%s lights=%d intervals=%d"),
        bOriginalLights?TEXT("Original"):TEXT("Aisle"),bOriginalLights?6:EBMRailLamps::Count,
        static_cast<int32>(Illumination.covers.size()));
    auto* Teeth=NewObject<UInstancedStaticMeshComponent>(&Rail,NAME_None,RF_Transient);
    Rail.AddInstanceComponent(Teeth);
    Teeth->SetupAttachment(Rail.GetRootComponent());
    Teeth->SetMobility(EComponentMobility::Movable);
    Teeth->SetGenerateOverlapEvents(false);
    Teeth->SetCanEverAffectNavigation(false);
    Teeth->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Teeth->SetCastShadow(false);
    Teeth->SetStaticMesh(&Cube);
    auto* Steel=UMaterialInstanceDynamic::Create(Metal ? Metal:&Basic,&Rail);
    if(!Steel)return false;
    Steel->SetVectorParameterValue(TEXT("Color"),StockColour(0xa59d8d));
    Teeth->SetMaterial(0,Steel);
    Teeth->SetCullDistances(4300,5800);
    Teeth->RegisterComponent();
    Rack=Teeth;
    UE_LOG(LogTemp,Display,TEXT("EBM_R48_STOCK unit=3091 groups=%d faces=%d glass=%d paint=%d"),
           Parts,Drawn,bGlass?1:0,Metal?1:0);
    return true;
}

bool FR48Stock::Place(const EBMAlpine::Line& Line,double Distance,double Opening)
{
    using namespace EBMRailMotion;
    if(!Rig.set(Line,Guide,Distance,Opening))return false;
    if (!bOriginalLights)
    {
        for(int32 I=0;I<EBMRailLamps::Count;++I)
        {
            auto* Light=Aisle[I].Get();
            if(!Light)return false;
            const float Output=static_cast<float>(Illumination.candela(I,Distance));
            if (!FMath::IsNearlyEqual(PreviousCandela[I],Output,.001f))
            {
                PreviousCandela[I]=Output;
                Light->SetIntensity(Output);
            }
        }
    }
    // The first seven components inherit car and leaf transforms from the
    // same parents as the original proxy stock and passenger collision.
    for(int32 I=Trucks;I<Parts;++I)
    {
        auto* Target=Pieces[I].Get();
        if(!Target)return false;
        const auto& T=Rig.parts[I];
        const auto& P=T.pose.point;
        const FRotator Rot(T.pose.pitch+T.pitchLocal,T.pose.yaw,0.);
        const FTransform Local(Rot,FVector(P.x,P.y,P.z),FVector(1.,1.,T.heightScale));
        Target->SetRelativeTransform(Local,false,nullptr,ETeleportType::TeleportPhysics);
    }
    // The two interleaved Abt rows share the same fixed phase throughout
    // a reversal or skip. A short moving buffer avoids 150k ticking details.
    if(FMath::Abs(LastRack-Distance)>=1600.)
    {
        auto* Strip=Rack.Get();
        if(!Strip)return false;
        const auto Rows=teeth(Line,Guide,Distance,11500.);
        if(Rows.empty())return false;
        TArray<FTransform> Places;
        Places.Reserve(static_cast<int32>(Rows.size()));
        for(const auto& Tooth:Rows)
        {
            const auto& P=Tooth.centre;
            Places.Emplace(FRotator(Tooth.pitch,Tooth.yaw,0.),FVector(P.x,P.y,P.z),
                           FVector(.034,.022,.048));
        }
        Strip->ClearInstances();
        Strip->AddInstances(Places,false,false,false);
        LastRack=Distance;
    }
    return true;
}
