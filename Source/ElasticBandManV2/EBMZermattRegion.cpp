#include "EBMZermattRegion.h"
#include "EBMZermattStationHire.h"
#include "EBMZermattValley.h"
#include "EBMZermattGondolaSurvey.h"
#include "EBMZermattGondolas.h"
#include "EBMZermattPistes.h"
#include "AlpineRail/R48SurfaceFormat.h"
#include "AlpineRail/R48Scree.h"
#include "AlpineRail/R48Forest.h"
#include "AlpineRail/EBMGornergratRail.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "PhysicsEngine/BodyInstance.h"
#include "PhysicsEngine/BodySetup.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Camera/CameraActor.h"
#include "Engine/StaticMeshActor.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "EBMWorld.h"
#include "EBMCityCartography.h"
#include "EBMUnifiedAtlas.h"
#include "UnrealClient.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/PlatformMisc.h"

namespace EBMZermatt
{
namespace
{
    // Proposed phase-one seam: exact plan derived from the main river edge
    // and the ODbL mapped R48 river. Vertical datum is provisional.
    constexpr double MinX=-351955., MaxX=407156., MinY=-302000., MaxY=766004.;
    const FVector Offset(13747.75,428600.,121144.66);
    struct FVertex { FVector P,N; FLinearColor C; };
    struct FMesh
    {
        TArray<FVector> P,N;
        TArray<FLinearColor> C;
        TArray<int32> Indices;
        TMap<FIntVector,int32> ByCm;
        int32 Add(const FVertex& V)
        {
            // Deterministic shared edge key: same intersection on adjacent triangles.
            const FIntVector Key(FMath::RoundToInt(V.P.X),FMath::RoundToInt(V.P.Y),FMath::RoundToInt(V.P.Z));
            if (const int32* Existing=ByCm.Find(Key)) return *Existing;
            const int32 I=P.Add(FVector(Key.X,Key.Y,Key.Z));
            N.Add(V.N.GetSafeNormal()); C.Add(V.C); ByCm.Add(Key,I); return I;
        }
    };
    FVertex Convert(const R48Surface::Vertex& V)
    {
        const auto Colour=R48Scree::evaluate(V);
        return {FVector(V.x,V.y,V.z),FVector(V.nx,V.ny,V.nz).GetSafeNormal(),
            FLinearColor::FromSRGBColor(FColor(
                static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(Colour.red),0,255)),
                static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(Colour.green),0,255)),
                static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(Colour.blue),0,255))))};
    }
    FVertex Lerp(const FVertex& A,const FVertex& B,double T)
    {
        return {FMath::Lerp(A.P,B.P,T),FMath::Lerp(A.N,B.N,T),FMath::Lerp(A.C,B.C,static_cast<float>(T))};
    }
    // Polygon clipping retains real slope elevations on the boundary. Never
    // stretch the R48 triangles to fit the current world.
    void Clip(TArray<FVertex,TInlineAllocator<8>>& Poly,int Axis,double Edge,bool KeepGreater)
    {
        if(Poly.IsEmpty())return;
        TArray<FVertex,TInlineAllocator<8>> Out;
        auto Inside=[&](const FVertex& V){return KeepGreater?V.P[Axis]>=Edge:V.P[Axis]<=Edge;};
        for(int32 I=0;I<Poly.Num();++I)
        {
            const FVertex& A=Poly[I];
            const FVertex& B=Poly[(I+1)%Poly.Num()];
            const bool IA=Inside(A), IB=Inside(B);
            if(IA!=IB)
            {
                const double T=(Edge-A.P[Axis])/(B.P[Axis]-A.P[Axis]);
                FVertex V=Lerp(A,B,T);V.P[Axis]=Edge;Out.Add(V);
            }
            if(IB)Out.Add(B);
        }
        Poly=MoveTemp(Out);
    }

    bool Build(FMesh& Out,const R48Surface::Data& Ground,bool Wide)
    {
        Out.P.Reserve(static_cast<int32>(Ground.vertices.size()));
        Out.N.Reserve(Out.P.Max());Out.C.Reserve(Out.P.Max());
        Out.Indices.Reserve(static_cast<int32>(Ground.faces.size()*3));
        const double X0=Wide?-611944.:MinX, X1=Wide?600891.:MaxX;
        const double Y0=Wide?-451421.:MinY, Y1=Wide?896047.:MaxY;
        const double C35=FMath::Cos(FMath::DegreesToRadians(35.));
        const double S35=FMath::Sin(FMath::DegreesToRadians(35.));
        auto Emit=[&](const TArray<FVertex,TInlineAllocator<8>>& Poly)
        {
            if(Poly.Num()<3)return;
            const int32 Root=Out.Add(Poly[0]);
            for(int32 I=1;I+1<Poly.Num();++I)
            {
                const int32 BIdx=Out.Add(Poly[I]),CIdx=Out.Add(Poly[I+1]);
                if(Root==BIdx||BIdx==CIdx||Root==CIdx)continue;
                if(FVector::CrossProduct(Out.P[BIdx]-Out.P[Root],Out.P[CIdx]-Out.P[Root]).SizeSquared()<1.e-6)continue;
                Out.Indices.Add(Root);Out.Indices.Add(BIdx);Out.Indices.Add(CIdx);
            }
        };
        for(const auto& F:Ground.faces)
        {
            const auto& A=Ground.vertices[F.i]; const auto& B=Ground.vertices[F.j]; const auto& C=Ground.vertices[F.k];
            if(std::max({A.x,B.x,C.x})<X0||std::min({A.x,B.x,C.x})>X1||
               std::max({A.y,B.y,C.y})<Y0||std::min({A.y,B.y,C.y})>Y1)continue;
            TArray<FVertex,TInlineAllocator<8>> Poly={Convert(A),Convert(B),Convert(C)};
            Clip(Poly,0,X0,true);Clip(Poly,0,X1,false);Clip(Poly,1,Y0,true);Clip(Poly,1,Y1,false);
            if(!Wide){Emit(Poly);continue;}
            for(FVertex& V:Poly)
            {
                const double X=V.P.X-31752.251453488374, Y=V.P.Y+302000.;
                V.P.X=45500.+X*C35-Y*S35;V.P.Y=126600.+X*S35+Y*C35;
                const double NX=V.N.X,NY=V.N.Y;
                V.N.X=NX*C35-NY*S35;V.N.Y=NX*S35+NY*C35;
            }
            // Partition outside the native main-world rectangle, leaving the
            // complete mapped mountain network in one physical world.
            auto North=Poly;Clip(North,1,126600.,true);Emit(North);
            Clip(Poly,1,126600.,false);Clip(Poly,1,-25800.,true);
            auto West=Poly;Clip(West,0,-120000.,false);Emit(West);
            auto East=Poly;Clip(East,0,240000.,true);Emit(East);
        }
        return Out.P.Num()>10000&&Out.P.Num()<300000&&Out.Indices.Num()>30000&&Out.Indices.Num()%3==0;
    }
}

bool InstallRegionPreview(UWorld& World)
{
    if(World.GetNetMode()!=NM_Standalone||!World.GetPackage()->GetName().Contains(TEXT("/WoodlandScenery/")))return false;
    for(TActorIterator<AActor> It(&World);It;++It)
        if(It->ActorHasTag(TEXT("EBM_ZERMATT_PREVIEW")))return false;
    const FString File=FPaths::Combine(FPaths::ProjectContentDir(),TEXT("RailTrial/R48Ground.r48"));
    TArray<uint8> Raw; R48Surface::Data Data;
    if(!FFileHelper::LoadFileToArray(Raw,*File)||Raw.Num()!=12982088||
       !Data.decode(Raw.GetData(),static_cast<std::size_t>(Raw.Num()))||
       Data.vertices.size()!=249966||Data.faces.size()!=498922)return false;
    const bool Wide=FParse::Param(FCommandLine::Get(),TEXT("EBMZermattWideJoin"));
    const FVector Placement=Wide?FVector(0.,0.,Offset.Z):Offset;
    FMesh Mesh;
    if(!Build(Mesh,Data,Wide))return false;
    if(Wide && FParse::Param(FCommandLine::Get(),TEXT("EBMZermattTerrainSmoke")))
    {
        const FVector2D Q(-10471.77,146018.75);
        int32 Found=0;double Z=0.;
        for(int32 I=0;I<Mesh.Indices.Num();I+=3)
        {
            const FVector A=Mesh.P[Mesh.Indices[I]],B=Mesh.P[Mesh.Indices[I+1]],C=Mesh.P[Mesh.Indices[I+2]];
            const double Den=(B.Y-C.Y)*(A.X-C.X)+(C.X-B.X)*(A.Y-C.Y);
            if(FMath::Abs(Den)<1.e-6)continue;
            const double U=((B.Y-C.Y)*(Q.X-C.X)+(C.X-B.X)*(Q.Y-C.Y))/Den;
            const double V=((C.Y-A.Y)*(Q.X-C.X)+(A.X-C.X)*(Q.Y-C.Y))/Den;
            if(U>=-1.e-8&&V>=-1.e-8&&U+V<=1.+1.e-8){++Found;Z=U*A.Z+V*B.Z+(1.-U-V)*C.Z+Placement.Z;}
        }
        UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_ANALYTIC ground_faces=%d z=%.2f expected=1580.66"),Found,Z);
    }
    auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/RailTrial/Finishes/M_R48_Slope.M_R48_Slope"));
    if(!Material)return false;
    auto* Host=World.SpawnActor<AActor>();
    if(!Host)return false;
    auto* Root=NewObject<USceneComponent>(Host,NAME_None,RF_Transient);
    Host->AddInstanceComponent(Root); Host->SetRootComponent(Root);
    Root->SetRelativeLocation(Placement); Root->SetMobility(EComponentMobility::Static); Root->RegisterComponent();
    if(!Host->GetActorLocation().Equals(Placement,.01)){Host->Destroy();return false;}
    Host->Tags.Add(TEXT("EBM_ZERMATT_PREVIEW"));
    TArray<AActor*> TileActors;
    auto Rollback=[&](){for(auto* A:TileActors)if(IsValid(A))A->Destroy();Host->Destroy();};
    auto InstallTile=[&](const FMesh& M,const FVector& Local)
    {
        auto* Tile=Wide?World.SpawnActor<AActor>():Host;
        if(!Tile)return false;
        if(Wide){TileActors.Add(Tile);Tile->Tags.Add(TEXT("EBM_ZERMATT_PREVIEW"));}
        auto* Ground=NewObject<UProceduralMeshComponent>(Tile,NAME_None,RF_Transient);
        Tile->AddInstanceComponent(Ground);
        if(Wide)
        {
            Tile->SetRootComponent(Ground);
            Ground->SetRelativeLocation(Placement+Local);
        }
        else
        {
            Ground->SetupAttachment(Root);Ground->SetRelativeLocation(Local);
        }
        Ground->SetMobility(EComponentMobility::Static);
        Ground->bUseAsyncCooking=false;Ground->bUseComplexAsSimpleCollision=true;
        Ground->SetGenerateOverlapEvents(false);Ground->SetCanEverAffectNavigation(false);
        Ground->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Ground->SetCollisionResponseToAllChannels(ECR_Block);Ground->SetCastShadow(true);
        // Register at final transform before cooking; the original game had
        // broadphase bodies at an earlier transform when cooked off-world.
        Ground->RegisterComponent();Ground->UpdateComponentToWorld();
        Ground->CreateMeshSection_LinearColor(0,M.P,M.Indices,M.N,TArray<FVector2D>(),
            M.C,TArray<FProcMeshTangent>(),true);
        Ground->SetMaterial(0,Material);
        Ground->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Ground->RecreatePhysicsState();
        if(auto* Body=Ground->GetBodyInstance())
        {
            if(!Body->IsValidBodyInstance())return false;
            Body->SetBodyTransform(Ground->GetComponentTransform(),ETeleportType::TeleportPhysics,true);
            if(!Body->GetUnrealWorldTransform().GetLocation().Equals(Ground->GetComponentLocation(),1.))return false;
        }
        else return false;
        return Ground->GetComponentLocation().Equals(Placement+Local,0.1);
    };
    int32 Tiles=1;
    if(!Wide)
    {
        if(!InstallTile(Mesh,FVector::ZeroVector)){Rollback();return false;}
    }
    else
    {
        // Keep Chaos meshes close to their own local origins, and limit
        // individual collision BVH bounds at the 17 km region scale.
        constexpr double TileSize=100000.;
        TMap<FIntPoint,FMesh> LocalMeshes;
        for(int32 I=0;I<Mesh.Indices.Num();I+=3)
        {
            const int32 A=Mesh.Indices[I],B=Mesh.Indices[I+1],C=Mesh.Indices[I+2];
            const FVector Mid=(Mesh.P[A]+Mesh.P[B]+Mesh.P[C])/3.;
            const FIntPoint Key(FMath::FloorToInt(Mid.X/TileSize),FMath::FloorToInt(Mid.Y/TileSize));
            const FVector Local((Key.X+.5)*TileSize,(Key.Y+.5)*TileSize,0.);
            auto& T=LocalMeshes.FindOrAdd(Key);
            for(int32 J:{A,B,C})T.Indices.Add(T.Add({Mesh.P[J]-Local,Mesh.N[J],Mesh.C[J]}));
        }
        Tiles=LocalMeshes.Num();
        for(auto& Pair:LocalMeshes)
        {
            const FVector Local((Pair.Key.X+.5)*TileSize,(Pair.Key.Y+.5)*TileSize,0.);
            if(!InstallTile(Pair.Value,Local)){Rollback();return false;}
        }
    }
    UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_TERRAIN_TILES count=%d"),Tiles);
    UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_TERRAIN_PREVIEW vertices=%d triangles=%d ground_offset=%s"),Mesh.P.Num(),Mesh.Indices.Num()/3,*Placement.ToString());
    if(FParse::Param(FCommandLine::Get(),TEXT("EBMZermattTerrainSmoke")))
    {
        World.GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateLambda([Host,&World,Wide]()
        {
            const FVector Stations[]={{10788.75,174611.,1580.66},{7565.75,331113.,18163.42},
                {52717.75,384244.,62411.9},{58454.75,517787.,99349.71},{137892.75,610590.,122737.41},
                {268299.75,622531.,150015.67},{-39544.25,276148.,4685.53},{-120645.25,420681.,26992.48}};
            const FVector WideStations[]={{-10471.77,146018.75,1580.66},{-102877.76,272369.05,18163.42},
                {-96366.09,341789.54,62411.9},{-168263.74,454472.17,99349.71},{-156421.55,576055.7,122737.41},
                {-56447.47,660635.58,150015.67},{-109941.38,200323.17,4685.53},{-259276.15,272200.05,26992.48}};
            int32 Hits=0;
            for(int32 I=0;I<UE_ARRAY_COUNT(Stations);++I)
            {
                const FVector& P=Wide?WideStations[I]:Stations[I]; FHitResult Hit;
                const bool Good=World.LineTraceSingleByChannel(Hit,P+FVector(0,0,30000.),P-FVector(0,0,30000.),ECC_Visibility,
                    FCollisionQueryParams(SCENE_QUERY_STAT(EBMZermattFooting),true))&&Hit.GetActor()&&Hit.GetActor()->ActorHasTag(TEXT("EBM_ZERMATT_PREVIEW"))&&
                    FMath::Abs(Hit.ImpactPoint.Z-P.Z)<15.;
                Hits+=Good?1:0;
                UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_STATION_GROUND %d ok=%d actual=%.2f expected=%.2f slope_up=%.3f"),
                    I,Good?1:0,Hit.ImpactPoint.Z,P.Z,Hit.ImpactNormal.Z);
                if(I==0)
                {
                    UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_TRACE_HIT actor=%s component=%s point=%s transform=%s face=%d"),
                        *GetNameSafe(Hit.GetActor()),*GetNameSafe(Hit.GetComponent()),*Hit.ImpactPoint.ToString(),
                        Hit.GetComponent()?*Hit.GetComponent()->GetComponentLocation().ToString():TEXT("none"),Hit.FaceIndex);
                    TArray<UProceduralMeshComponent*> Parts; for(TActorIterator<AActor> It(&World);It;++It) if(It->ActorHasTag(TEXT("EBM_ZERMATT_PREVIEW"))){TArray<UProceduralMeshComponent*> A;It->GetComponents(A);Parts.Append(A);}
                    for(auto* Part:Parts)
                    {
                        const FVector O=Part->Bounds.Origin,E=Part->Bounds.BoxExtent;
                        if(FMath::Abs(O.X-P.X)>E.X||FMath::Abs(O.Y-P.Y)>E.Y)continue;
                        FHitResult Direct;
                        const bool Yes=Part->LineTraceComponent(Direct,P+FVector(0,0,100000.),P-FVector(0,0,100000.),
                            FCollisionQueryParams(SCENE_QUERY_STAT(EBMZermattFooting),true));
                        UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_DIRECT name=%s origin=%s local=%s hit=%d z=%.2f"),
                            *Part->GetName(),*Part->GetComponentLocation().ToString(),*Part->GetRelativeLocation().ToString(),Yes?1:0,Direct.ImpactPoint.Z);
                    }
                }
            }
            int32 Pairs=0;
            for(double X:{Wide?39325.11:42204.84,Wide?48157.92:46552.26})
            {
                FHitResult A,B;
                const bool OA=World.LineTraceSingleByChannel(A,FVector(X,126500.,50000.),FVector(X,126500.,-50000.),ECC_Visibility,
                    FCollisionQueryParams(SCENE_QUERY_STAT(EBMZermattFooting),true));
                const bool OB=World.LineTraceSingleByChannel(B,FVector(X,126700.,50000.),FVector(X,126700.,-50000.),ECC_Visibility,
                    FCollisionQueryParams(SCENE_QUERY_STAT(EBMZermattFooting),true));
                const bool Found=OA&&OB&&A.GetActor()&&B.GetActor()&&!A.GetActor()->ActorHasTag(TEXT("EBM_ZERMATT_PREVIEW"))&&B.GetActor()->ActorHasTag(TEXT("EBM_ZERMATT_PREVIEW"));
                Pairs+=Found?1:0;
                UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_SEAM_BANK x=%.2f both=%d main_z=%.2f region_z=%.2f difference=%.2f"),
                    X,Found?1:0,A.ImpactPoint.Z,B.ImpactPoint.Z,B.ImpactPoint.Z-A.ImpactPoint.Z);
            }
            UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_TERRAIN_SMOKE stations=%d/8 seam_trace_pairs=%d/2; not traversability or service success"),Hits,Pairs);
            if(FParse::Param(FCommandLine::Get(),TEXT("EBMZermattTerrainSmokeExit")))FPlatformMisc::RequestExit(false);
        }));
    }

    // No atmosphere, fog, sky capture or changes to the existing town.
    // Do not set EBM_TERRAIN_TILE or activate developer teleport before surveyed seam.
    return true;
}
namespace
{
#include "EBMZermattWalkRoutes.inl"
void SurveyWalk(UWorld& World,const FCollisionQueryParams& GroundQuery)
{
    FString Csv=TEXT("route,index,x_cm,y_cm,z_cm,ground,clear,slope_up\n");
    const FVector2D* Routes[]={ZWalkRoute0,ZWalkRoute1};
    const int32 Counts[]={UE_ARRAY_COUNT(ZWalkRoute0),UE_ARRAY_COUNT(ZWalkRoute1)};
    for(int32 R=0;R<2;++R)
    {
        int32 Samples=0,Missing=0,Blocked=0,Steep=0;
        for(int32 I=0;I<Counts[R]-1;++I)
        {
            const FVector2D A=Routes[R][I],B=Routes[R][I+1];
            const int32 Count=FMath::Max(1,FMath::CeilToInt((B-A).Size()/200.));
            for(int32 S=0;S<Count+(I==Counts[R]-2?1:0);++S)
            {
                const FVector2D P=FMath::Lerp(A,B,double(S)/Count);
                FHitResult H; const bool Good=World.LineTraceSingleByProfile(H,FVector(P,260000.),FVector(P,-100000.),TEXT("Pawn"),GroundQuery);
                const FVector Center=H.ImpactPoint+FVector(0,0,105.);
                const bool Clear=Good&&!World.OverlapBlockingTestByProfile(Center,FQuat::Identity,TEXT("Pawn"),FCollisionShape::MakeCapsule(38.,90.),FCollisionQueryParams(SCENE_QUERY_STAT(EBMZermattWalkClear),false));
                const bool Flat=Good&&H.ImpactNormal.Z>=.707;
                Missing+=Good?0:1;Blocked+=Clear?0:1;Steep+=Flat?0:1;
                Csv+=FString::Printf(TEXT("%d,%d,%.2f,%.2f,%.2f,%d,%d,%.4f\n"),R,Samples++,P.X,P.Y,H.ImpactPoint.Z,Good?1:0,Clear?1:0,H.ImpactNormal.Z);
            }
        }
        UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_STREET_SURVEY route=%d samples=%d missing=%d blocked=%d steep=%d; not a constructed street"),R,Samples,Missing,Blocked,Steep);
    }
    FFileHelper::SaveStringToFile(Csv,*FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("ZermattStreetSurvey.csv")));
}
}
static bool InstallStreetSurfaces(UWorld& World,const FCollisionQueryParams& GroundQuery)
{
    auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/NeighborhoodMarketRealistic/Materials/MI_Supermarket_Asphalt.MI_Supermarket_Asphalt"));
    if(!Mat)return false;
    const FVector2D* Routes[]={ZWalkRoute0,ZWalkRoute1};const int32 Counts[]={UE_ARRAY_COUNT(ZWalkRoute0),UE_ARRAY_COUNT(ZWalkRoute1)};
    AActor* Host=World.SpawnActor<AActor>();if(!Host)return false;Host->Tags.Add(TEXT("EBM_ZERMATT_STREETS_PREVIEW"));
    auto* Root=NewObject<USceneComponent>(Host,NAME_None,RF_Transient);Host->AddInstanceComponent(Root);Host->SetRootComponent(Root);Root->RegisterComponent();
    for(int32 R=0;R<2;++R)
    {
        TArray<FVector2D> XY;XY.Add(Routes[R][0]);
        for(int32 I=0;I<Counts[R]-1;++I)
        {
            const FVector2D A=Routes[R][I],B=Routes[R][I+1];const int32 N=FMath::Max(1,FMath::CeilToInt((B-A).Size()/75.));
            for(int32 S=1;S<=N;++S)XY.Add(FMath::Lerp(A,B,double(S)/N));
        }
        const FVector Origin(XY[0],0.);TArray<FVector> V,Nrm;TArray<int32> Ind;TArray<FVector2D> UV;TArray<FLinearColor> Colors;TArray<FProcMeshTangent> Tan;TArray<bool> RowOK;
        const FCollisionQueryParams All(SCENE_QUERY_STAT(EBMZermattStreetEdge),false);
        double Running=0.;int32 Invalid=0;constexpr int32 NumCols=5;
        for(int32 I=0;I<XY.Num();++I)
        {
            const FVector2D Dir=(XY[FMath::Min(I+1,XY.Num()-1)]-XY[FMath::Max(I-1,0)]).GetSafeNormal();const FVector2D Across(-Dir.Y,Dir.X);
            if(I>0)Running+=(XY[I]-XY[I-1]).Size();double Width=180.;bool Row=false;
            FVector Samples[NumCols];FVector Normals[NumCols];
            for(double Half:{180.,140.,100.,70.})
            {
                bool Valid=true;
                for(int32 C=0;C<NumCols;++C)
                {
                    const FVector2D P=XY[I]+Across*Half*(C-2)/2.;FHitResult H;
                    const bool Hit=World.LineTraceSingleByProfile(H,FVector(P,260000.),FVector(P,-100000.),TEXT("Pawn"),GroundQuery);
                    if(!Hit||H.ImpactNormal.Z<.707){Valid=false;break;}
                    if(World.OverlapBlockingTestByProfile(H.ImpactPoint+FVector(0,0,105.),FQuat::Identity,TEXT("Pawn"),FCollisionShape::MakeCapsule(25.,90.),All)){Valid=false;break;}
                    Samples[C]=H.ImpactPoint+FVector(0,0,3.);Normals[C]=H.ImpactNormal;
                }
                if(Valid){Width=Half;Row=true;break;}
            }
            RowOK.Add(Row);if(!Row)++Invalid;
            for(int32 C=0;C<NumCols;++C)
            {
                V.Add(Row?Samples[C]-Origin:FVector(XY[I],0.)-Origin);Nrm.Add(Row?Normals[C]:FVector::UpVector);UV.Add(FVector2D(Width*(C-2)/200.,Running/100.));Colors.Add(FLinearColor::White);Tan.Add(FProcMeshTangent(FVector(Dir,0),false));
            }
            if(I>0&&RowOK[I]&&RowOK[I-1])for(int32 C=0;C<NumCols-1;++C)
            {
                const int32 A=(I-1)*NumCols+C,B=A+1,D=I*NumCols+C,E=D+1;Ind.Append({A,D,B,B,D,E});
            }
        }
        if(Ind.IsEmpty()){Host->Destroy();return false;}
        auto* M=NewObject<UProceduralMeshComponent>(Host,NAME_None,RF_Transient);Host->AddInstanceComponent(M);M->SetupAttachment(Root);M->SetRelativeLocation(Origin);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetCastShadow(false);M->CreateMeshSection_LinearColor(0,V,Ind,Nrm,UV,Colors,Tan,false);M->SetMaterial(0,Mat);M->RegisterComponent();
        UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_STREET_VISUAL route=%d rows=%d rejected=%d triangles=%d; underlying native terrain collision"),R,XY.Num(),Invalid,Ind.Num()/3);
    }
    return true;
}
static bool InstallEastApron(UWorld& World,const FCollisionQueryParams& Query)
{
    // Candidate only: choose a grade from real native ground, no hard-coded elevation.
    const double Seam=126600.;
    FVector A,B;bool Found=false;
    double SelectedWidth=0.;
    for(double X:{48157.92,48050.,48250.,47950.,48350.,47850.,48450.,47750.,48550.})
    { if(Found)break; for(double Half:{100.,200.,300.,400.,600.,1000.,1500.,2000.})
    {
        FHitResult H0,H1;
        if(!World.LineTraceSingleByProfile(H0,FVector(X,Seam-Half,50000.),FVector(X,Seam-Half,-50000.),TEXT("Pawn"),Query)||
           !World.LineTraceSingleByProfile(H1,FVector(X,Seam+Half,50000.),FVector(X,Seam+Half,-50000.),TEXT("Pawn"),Query))continue;
        if(!H0.GetActor()||!H1.GetActor()||H0.GetActor()->ActorHasTag(TEXT("EBM_ZERMATT_STATIC_TERRAIN"))||!H1.GetActor()->ActorHasTag(TEXT("EBM_ZERMATT_STATIC_TERRAIN")))continue;
        A=H0.ImpactPoint+FVector(0,0,5.);B=H1.ImpactPoint+FVector(0,0,5.);
        if(FMath::Abs(B.Z-A.Z)/(2.*Half)>.36)continue;
        const FVector BaseA=A,BaseB=B;
        for(double Lift:{0.,10.,20.,30.}) for(double Width:{95.,70.})
        { if(Found)break; A=BaseA+FVector(0,0,Lift);B=BaseB+FVector(0,0,Lift);bool Valid=true;double MaxGap=0;
        for(int32 K=0;K<=16;++K) for(double Side:{-Width,0.,Width})
        {
            const FVector P=FMath::Lerp(A,B,K/16.)+FVector(Side,0,0);FHitResult H;
            if(!World.LineTraceSingleByProfile(H,P+FVector(0,0,5000.),P-FVector(0,0,5000.),TEXT("Pawn"),Query)||H.ImpactPoint.Z>P.Z+10.||P.Z-H.ImpactPoint.Z>150.){Valid=false;break;}
            MaxGap=FMath::Max(MaxGap,P.Z-H.ImpactPoint.Z);
        }
        UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_APRON_CAND half=%.0f old=%.2f new=%.2f max_gap=%.2f valid=%d"),Half,A.Z,B.Z,MaxGap,Valid?1:0);
        if(Valid){Found=true;SelectedWidth=Width*2.+20.;break;}
        } if(Found)break;
    }
    }
    if(!Found){UE_LOG(LogTemp,Warning,TEXT("EBM_ZERMATT_APRON_REJECT no safe grade"));return false;}
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/NeighborhoodMarketRealistic/Materials/MI_Supermarket_Asphalt.MI_Supermarket_Asphalt"));
    if(!Mesh||!Mat)return false;
    const FVector Delta=B-A;const FRotator Rotation=Delta.Rotation();const FVector Normal=Rotation.RotateVector(FVector::UpVector);
    const FTransform T(Rotation,(A+B)*.5-Normal*80.,FVector(Delta.Size()/100.,SelectedWidth/100.,1.6));
    auto* Ramp=World.SpawnActorDeferred<AStaticMeshActor>(AStaticMeshActor::StaticClass(),T,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);if(!Ramp)return false;
    auto* C=Ramp->GetStaticMeshComponent();C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);C->SetMaterial(0,Mat);C->SetMobility(EComponentMobility::Static);C->SetCollisionProfileName(TEXT("BlockAll"));C->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Ramp->Tags.Add(TEXT("EBM_ZERMATT_APRON_PREVIEW"));UGameplayStatics::FinishSpawningActor(Ramp,T);
    if(C->GetStaticMesh()!=Mesh){Ramp->Destroy();return false;}
    int32 Good=0; const FCollisionQueryParams Actual(SCENE_QUERY_STAT(EBMZermattRamp),true);
    for(int32 K=0;K<=20;++K)
    {
        const FVector P=FMath::Lerp(A,B,K/20.);FHitResult H;
        const bool Hit=World.LineTraceSingleByProfile(H,P+FVector(0,0,1000.),P-FVector(0,0,1000.),TEXT("Pawn"),Actual);
        const bool Walkable=Hit&&H.ImpactNormal.Z>.9&&FMath::Abs(H.ImpactPoint.Z-P.Z)<20.;
        Good+=Walkable?1:0;
    }
    UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_APRON_SMOKE %d/21 grade=%.4f length_cm=%.2f; physical walk pending"),Good,FMath::Abs(Delta.Z)/FVector2D(Delta.X,Delta.Y).Size(),Delta.Size());
    if(Good!=21){Ramp->Destroy();return false;}
    return true;
}
static void BeginSeamWalkSmoke(UWorld& World)
{
    auto* PC=World.GetFirstPlayerController();auto* Hero=PC?Cast<AEBMCharacter>(PC->GetPawn()):nullptr;AActor* Ramp=nullptr;
    for(TActorIterator<AActor> It(&World);It;++It)if(It->ActorHasTag(TEXT("EBM_ZERMATT_APRON_PREVIEW"))){Ramp=*It;break;}
    if(!Hero||!Ramp||!Hero->GetCharacterMovement()||!Hero->GetCapsuleComponent()){UE_LOG(LogTemp,Error,TEXT("EBM_ZERMATT_WALK_FAIL missing pawn or ramp"));FPlatformMisc::RequestExitWithStatus(false,70);return;}
    const FVector A=Ramp->GetActorTransform().TransformPosition(FVector(-50,0,50));const FVector B=Ramp->GetActorTransform().TransformPosition(FVector(50,0,50));const FVector Dir=(B-A).GetSafeNormal2D();
    const FVector Old=A-Dir*220.,New=B+Dir*220.;UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_WALK_INIT A=%s B=%s old=%s new=%s ramp_scale=%s"),*A.ToString(),*B.ToString(),*Old.ToString(),*New.ToString(),*Ramp->GetActorScale3D().ToString());const FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMZermattWalkStart),true,Hero);FHitResult Ground;
    if(!World.LineTraceSingleByProfile(Ground,Old+FVector(0,0,2000.),Old-FVector(0,0,2000.),TEXT("Pawn"),Q)){FPlatformMisc::RequestExitWithStatus(false,71);return;}
    const double Half=Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();const FVector Start=Ground.ImpactPoint+FVector(0,0,Half+3.);
    if(World.OverlapBlockingTestByProfile(Start,FQuat::Identity,TEXT("Pawn"),FCollisionShape::MakeCapsule(Hero->GetCapsuleComponent()->GetScaledCapsuleRadius(),Half),Q)||!Hero->SetActorLocation(Start,false,nullptr,ETeleportType::TeleportPhysics)){FPlatformMisc::RequestExitWithStatus(false,72);return;}
    auto* Move=Hero->GetCharacterMovement();Move->StopMovementImmediately();Move->SetMovementMode(MOVE_Walking);
    struct FWalk{FTimerHandle Timer;double Begin=0.;int32 Stage=0,RampSteps=0,NewSteps=0,OldSteps=0,Diagnostic=0;int32 Money=0;TMap<FString,int32> Inventory;TWeakObjectPtr<AEBMCharacter> Pawn;};
    auto Data=MakeShared<FWalk>();Data->Begin=World.GetTimeSeconds();Data->Money=Hero->Money;Data->Inventory=Hero->Inventory;Data->Pawn=Hero;
    World.GetTimerManager().SetTimer(Data->Timer,FTimerDelegate::CreateLambda([&World,Data,Old,New,Dir]()
    {
        const auto* Controller=World.GetFirstPlayerController();auto* P=Data->Pawn.Get();const bool Same=P&&Controller&&Controller->GetPawn()==P;
        bool Fail=!Same||World.GetTimeSeconds()-Data->Begin>25.||P->bWaitingAfterWorldFall;
        if(!Fail)
        {
            auto* C=P->GetCharacterMovement();const auto Floor=C->CurrentFloor.HitResult.GetActor();
            if(C->IsMovingOnGround()&&Floor)
            {
                if(Floor->ActorHasTag(TEXT("EBM_ZERMATT_APRON_PREVIEW")))++Data->RampSteps;
                else if(Floor->ActorHasTag(TEXT("EBM_ZERMATT_STATIC_TERRAIN")))++Data->NewSteps;
                else ++Data->OldSteps;
            }
            const FVector Pos=P->GetActorLocation();
            if(++Data->Diagnostic%100==0)
            {
                FHitResult H; const auto* Cap=P->GetCapsuleComponent();const FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMZermattWalkObstruction),false,P);
                const bool Obstruction=World.SweepSingleByProfile(H,Pos+FVector(0,0,3.),Pos+FVector(0,0,3.)+(Data->Stage==0?Dir:-Dir)*150.,FQuat::Identity,TEXT("Pawn"),FCollisionShape::MakeCapsule(Cap->GetScaledCapsuleRadius(),Cap->GetScaledCapsuleHalfHeight()-2.),Q);
                UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_WALK_DIAG loc=%s vel=%s floor=%s obstruction=%d actor=%s point=%s normal=%s"),*Pos.ToString(),*C->Velocity.ToString(),*GetNameSafe(Floor),Obstruction?1:0,*GetNameSafe(H.GetActor()),*H.ImpactPoint.ToString(),*H.ImpactNormal.ToString());
            }
            const double Along=FVector::DotProduct(Pos-Old,Dir);const double Distance=FVector::DotProduct(New-Old,Dir);
            if(Data->Stage==0&&Along>=Distance-30.&&Data->NewSteps>0){Data->Stage=1;UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_WALK_OUTBOUND same_pawn=1 location=%s"),*Pos.ToString());}
            if(Data->Stage==1&&Along<=30.&&Data->OldSteps>0)
            {
                const bool Preserved=P->Money==Data->Money&&P->Inventory.OrderIndependentCompareEqual(Data->Inventory);
                const bool Good=Data->RampSteps>0&&Data->NewSteps>0&&Data->OldSteps>0&&Preserved;
                C->StopMovementImmediately();World.GetTimerManager().ClearTimer(Data->Timer);
                UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_WALK_ROUNDTRIP pass=%d ramp=%d new=%d old=%d wallet_inventory_unchanged=%d"),Good?1:0,Data->RampSteps,Data->NewSteps,Data->OldSteps,Preserved?1:0);FPlatformMisc::RequestExitWithStatus(false,Good?0:73);return;
            }
            P->AddMovementInput(Data->Stage==0?Dir:-Dir,1.f,true);
            Fail|=Pos.Z<-1000.||FVector::Dist2D(Pos,Old)>2500.;
        }
        if(Fail){World.GetTimerManager().ClearTimer(Data->Timer);UE_LOG(LogTemp,Error,TEXT("EBM_ZERMATT_WALK_FAIL stage=%d ramp=%d new=%d old=%d location=%s"),Data->Stage,Data->RampSteps,Data->NewSteps,Data->OldSteps,P?*P->GetActorLocation().ToString():TEXT("no pawn"));FPlatformMisc::RequestExitWithStatus(false,74);}
    }),.02f,true);
}
static void BeginRailJourneySmoke(UWorld& World)
{
    auto* Rail=AEBMGornergratRail::IntegratedRail(&World);auto* PC=World.GetFirstPlayerController();auto* Hero=PC?Cast<AEBMCharacter>(PC->GetPawn()):nullptr;FVector Start;FRotator Facing;
    if(!Rail||!Hero||!Rail->PlatformSpawn(Start,Facing)){UE_LOG(LogTemp,Error,TEXT("EBM_ZERMATT_RAIL_JOURNEY no service/player/platform"));FPlatformMisc::RequestExitWithStatus(false,75);return;}
    if(Hero->bHeroPalettePicker&&!Hero->ApplyHeroPalette(0,false)){FPlatformMisc::RequestExitWithStatus(false,81);return;}
    // Test-local funding only; the live service charges the normal character wallet.
    Hero->Money=20;const TMap<FString,int32> Bag=Hero->Inventory;
    Hero->GetCharacterMovement()->StopMovementImmediately();Hero->SetActorLocationAndRotation(Start,Facing,false,nullptr,ETeleportType::TeleportPhysics);Hero->GetCharacterMovement()->SetMovementMode(MOVE_Walking);PC->SetControlRotation(Facing);
    struct FJourney{FTimerHandle Timer;double Begin=0.,StageSince=0.;int32 Stage=0;FVector Boarded;double Furthest=0;};
    auto Data=MakeShared<FJourney>();Data->Begin=Data->StageSince=World.GetTimeSeconds();
    World.GetTimerManager().SetTimer(Data->Timer,FTimerDelegate::CreateLambda([&World,Data,Rail,Hero,PC,Bag]()
    {
        if(!IsValid(Rail)||!IsValid(Hero)||!IsValid(PC)||PC->GetPawn()!=Hero){World.GetTimerManager().ClearTimer(Data->Timer);FPlatformMisc::RequestExitWithStatus(false,76);return;}
        const double Now=World.GetTimeSeconds();const int32 Platform=Rail->PlatformIndex();
        if(Data->Stage==0&&Platform==0&&Hero->GetCharacterMovement()->IsMovingOnGround())
        {
            Rail->Command(ER48Command::ToFindelbach);Rail->Command(ER48Command::Wait);if(auto* Controller=Cast<AEBMController>(PC))Controller->BuildingInteractPressed();
            if(Rail->HasRider()){Data->Stage=1;Data->StageSince=Now;Data->Boarded=Hero->GetActorLocation();UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_RAIL_JOURNEY_BOARD money=%d"),Hero->Money);}
        }
        else if(Data->Stage==1&&Rail->HasRider())
        {
            Data->Furthest=FMath::Max(Data->Furthest,FVector::Dist(Data->Boarded,Hero->GetActorLocation()));
            if(Rail->DoorsAtDestination()){if(auto* Controller=Cast<AEBMController>(PC))Controller->BuildingInteractPressed();if(!Rail->HasRider()){Data->Stage=2;Data->StageSince=Now;}}
        }
        else if(Data->Stage==2&&Now-Data->StageSince>1.)
        {
            const bool Good=Platform==1&&Hero->Money==18&&Hero->Inventory.OrderIndependentCompareEqual(Bag)&&Hero->GetCharacterMovement()->IsMovingOnGround()&&Hero->GetActorEnableCollision()&&PC->GetViewTarget()==Hero&&Data->Furthest>50000.;
            UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_RAIL_JOURNEY pass=%d platform=%d moved_cm=%.0f money=%d same_pawn=1"),Good?1:0,Platform,Data->Furthest,Hero->Money);World.GetTimerManager().ClearTimer(Data->Timer);FPlatformMisc::RequestExitWithStatus(false,Good?0:77);return;
        }
        if(Now-Data->Begin>180.||((Data->Stage==0||Data->Stage==2)&&Now-Data->StageSince>25.))
        {
            UE_LOG(LogTemp,Error,TEXT("EBM_ZERMATT_RAIL_JOURNEY timeout stage=%d platform=%d money=%d moved_cm=%.0f location=%s"),Data->Stage,Platform,Hero->Money,Data->Furthest,*Hero->GetActorLocation().ToString());World.GetTimerManager().ClearTimer(Data->Timer);FPlatformMisc::RequestExitWithStatus(false,78);return;
        }
    }),.25f,true);
}
static void BeginAtlasSmoke(UWorld& World)
{
    auto* PC=Cast<AEBMController>(World.GetFirstPlayerController());auto* Hero=PC?Cast<AEBMCharacter>(PC->GetPawn()):nullptr;
    if(!PC||!Hero){FPlatformMisc::RequestExitWithStatus(false,79);return;}
    if(Hero->bHeroPalettePicker&&!Hero->ApplyHeroPalette(0,false)){FPlatformMisc::RequestExitWithStatus(false,82);return;}
    FTimerHandle First;World.GetTimerManager().SetTimer(First,FTimerDelegate::CreateLambda([&World,PC,Hero]()
    {
        int32 Buildings=0,Rail=0,Streets=0,Stations=0;for(const auto& F:EBMCityCartography::Get(&World)){
            Buildings+=F.Category==FName(TEXT("ZermattSurvey"));Rail+=F.Category==FName(TEXT("ZermattRail"));Streets+=F.Category==FName(TEXT("ZermattWalk"));Stations+=F.Category==FName(TEXT("Transport"))&&F.Kind==EEBMCityMapKind::Landmark&&F.Center.Y>126600.;}
        int32 W=0,H=0;PC->GetViewportSize(W,H);if(W<300||H<300){W=1280;H=720;}
        const FEBMMiniMapOverview O(W,H);const FVector2D Target(40539.25,129072.84);const int32 Money=Hero->Money;const auto Bag=Hero->Inventory;
        PC->ResetUnifiedAtlas(false);PC->AtlasCenter=Target;PC->AtlasZoom=30.;PC->bMiniMapExpanded=true;
        const EBMAtlas::FView V(O,&World,PC->AtlasCenter,PC->AtlasZoom);PC->ClickUnifiedAtlas(V.Plot(Target),O);
        const bool Selected=PC->DevAtlasTarget.IsSet()&&FVector2D::Distance(PC->DevAtlasTarget.GetValue(),Target)<100.;
        if(Selected)PC->ClickUnifiedAtlas(FEBMDevAtlas::Button(O),O);
        const bool Good=Buildings==1283&&Rail>100&&Streets>=130&&Stations>=6&&Selected&&FVector::Dist2D(Hero->GetActorLocation(),FVector(Target,0.))<310.&&Hero->Money==Money&&Hero->Inventory.OrderIndependentCompareEqual(Bag);
        UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_ATLAS_SMOKE pass=%d buildings=%d railway=%d streets=%d stops=%d selected=%d player=%s"),Good?1:0,Buildings,Rail,Streets,Stations,Selected?1:0,*Hero->GetActorLocation().ToString());
        if(!Good){UE_LOG(LogTemp,Error,TEXT("EBM_ZERMATT_ATLAS_NOTICE %s"),*PC->DevAtlasNotice);FPlatformMisc::RequestExitWithStatus(false,80);return;}
        PC->ResetUnifiedAtlas(true);PC->bMiniMapExpanded=true;
        FTimerHandle Shot;World.GetTimerManager().SetTimer(Shot,FTimerDelegate::CreateLambda([&World,PC]()
        {
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("ZermattWorldAtlas.png")),false,false);
            FTimerHandle Local;World.GetTimerManager().SetTimer(Local,FTimerDelegate::CreateLambda([&World,PC](){PC->AtlasCenter=FVector2D(-10471.77,146018.75);PC->AtlasZoom=30.;FTimerHandle Shot2;World.GetTimerManager().SetTimer(Shot2,FTimerDelegate::CreateLambda([&World](){FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("ZermattTownAtlas.png")),false,false);FTimerHandle Exit;World.GetTimerManager().SetTimer(Exit,FTimerDelegate::CreateLambda([](){FPlatformMisc::RequestExitWithStatus(false,0);}),3.f,false);}),3.f,false);}),3.f,false);
        }),3.f,false);
    }),2.f,false);
}
static void BeginHireTradeSmoke(UWorld& World)
{
    auto* PC=Cast<AEBMController>(World.GetFirstPlayerController());auto* Hero=PC?Cast<AEBMCharacter>(PC->GetPawn()):nullptr;
    const FName Tags[]={TEXT("EBM_SKI_RENT"),TEXT("EBM_SKI_RETURN"),TEXT("EBM_SKI_BUY")};TArray<TWeakObjectPtr<AActor>> Counters;Counters.SetNum(3);
    for(TActorIterator<AActor> It(&World);It;++It)if(It->ActorHasTag(TEXT("EBM_ZERMATT_HIRE_ART")))for(int I=0;I<3;++I)if(It->ActorHasTag(Tags[I]))Counters[I]=*It;
    if(!Hero||!PC||!Counters[0].IsValid()||!Counters[1].IsValid()||!Counters[2].IsValid()){UE_LOG(LogTemp,Error,TEXT("EBM_ZERMATT_HIRE_TRADE no shop counters"));FPlatformMisc::RequestExitWithStatus(false,83);return;}
    if(Hero->bHeroPalettePicker&&!Hero->ApplyHeroPalette(0,false)){FPlatformMisc::RequestExitWithStatus(false,84);return;}
    Hero->Money=100;auto State=MakeShared<int32>(0);auto Pending=MakeShared<FTimerHandle>();
    World.GetTimerManager().SetTimer(*Pending,FTimerDelegate::CreateLambda([&World,PC,Hero,Counters,State,Pending]()
    {
        const int32 Stage=*State/2;const bool Use=(*State)%2==1;auto* Counter=Counters[Stage].Get();if(!Counter){FPlatformMisc::RequestExitWithStatus(false,85);return;}
        if(!Use){
            const FVector P=Counter->GetActorLocation()+Counter->GetActorRightVector()*130.;FHitResult H;const FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMZermattHireStand),true,Hero);
            if(!World.LineTraceSingleByProfile(H,P+FVector(0,0,120),P-FVector(0,0,180),TEXT("Pawn"),Q)||!H.GetActor()||!H.GetActor()->ActorHasTag(TEXT("EBM_ZERMATT_HIRE_FLOOR"))){UE_LOG(LogTemp,Error,TEXT("EBM_ZERMATT_HIRE_TRADE floor unavailable stage=%d"),Stage);FPlatformMisc::RequestExitWithStatus(false,86);return;}
            const FVector At=H.ImpactPoint+FVector(0,0,Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+3.);Hero->SetActorLocation(At,false,nullptr,ETeleportType::TeleportPhysics);PC->SetControlRotation((Counter->GetActorLocation()-At).Rotation());Hero->GetCharacterMovement()->StopMovementImmediately();Hero->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        }else{
            PC->BuildingInteractPressed();const int32 Rent=Hero->Inventory.FindRef(TEXT("Rental ski kit")),Own=Hero->Inventory.FindRef(TEXT("Owned ski kit"));const int32 Expected[]={84,96,66};const bool Good=Hero->Money==Expected[Stage]&&Rent==(Stage==0?1:0)&&Own==(Stage==2?1:0);
            UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_HIRE_TRADE step=%d ok=%d money=%d rented=%d owned=%d"),Stage,Good?1:0,Hero->Money,Rent,Own);
            if(!Good||Stage==2){World.GetTimerManager().ClearTimer(*Pending);FPlatformMisc::RequestExitWithStatus(false,Good?0:87);return;}
        }
        ++*State;
    }),.65f,true);
}
static bool InstallForestPreview(UWorld& World)
{
    auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));if(!Material)return false;
    const double C=FMath::Cos(FMath::DegreesToRadians(35.)),S=FMath::Sin(FMath::DegreesToRadians(35.));
    const FTransform T(FRotator(0,35.,0),FVector(45500.-31752.251453488374*C-302000.*S,126600.-31752.251453488374*S+302000.*C,121144.66));
    AActor* Host=World.SpawnActor<AActor>();if(!Host)return false;Host->Tags.Add(TEXT("EBM_ZERMATT_FOREST_PREVIEW"));
    auto* Root=NewObject<USceneComponent>(Host,NAME_None,RF_Transient);Host->AddInstanceComponent(Root);Host->SetRootComponent(Root);Root->RegisterComponent();Host->SetActorTransform(T);Root->SetMobility(EComponentMobility::Static);
    if(!R48Forest::Install(*Host,Material)){Host->Destroy();return false;}return true;
}
static void PreviewPhoto(UWorld& World)
{
    auto* PC=World.GetFirstPlayerController();if(!PC)return;
    const FVector At(-1500.,145000.,9500.),Target(-17500.,152000.,2300.);
    auto* Camera=World.SpawnActor<ACameraActor>(At,(Target-At).Rotation());if(!Camera)return;
    auto* CC=Camera->GetCameraComponent();CC->SetFieldOfView(72.f);CC->PostProcessBlendWeight=1.f;
    auto& PP=CC->PostProcessSettings;PP.bOverride_AutoExposureMethod=true;PP.AutoExposureMethod=AEM_Manual;
    PP.bOverride_AutoExposureApplyPhysicalCameraExposure=true;PP.AutoExposureApplyPhysicalCameraExposure=false;
    PP.bOverride_AutoExposureBias=true;PP.AutoExposureBias=-10.f;
    PC->SetViewTarget(Camera);PC->bShowMouseCursor=false;PC->SetControlRotation(Camera->GetActorRotation());
    if(auto* HUD=PC->GetHUD())HUD->bShowHUD=false;
    FTimerHandle H;World.GetTimerManager().SetTimer(H,FTimerDelegate::CreateLambda([&World,PC,Camera]()
    {
        if(!IsValid(PC)||!IsValid(Camera))return;
        PC->SetViewTarget(Camera);
        if(PC->PlayerCameraManager)UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_CAMERA at=%s rotation=%s target=%s"),*PC->PlayerCameraManager->GetCameraLocation().ToString(),*PC->PlayerCameraManager->GetCameraRotation().ToString(),*GetNameSafe(PC->GetViewTarget()));
        const FString Path=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("ZermattNativeTownPreviewTown.png"));
        FScreenshotRequest::RequestScreenshot(Path,false,false);
        UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_PHOTO_REQUESTED"));
        FTimerHandle Follow;World.GetTimerManager().SetTimer(Follow,FTimerDelegate::CreateLambda([&World,PC,Camera](){Camera->GetCameraComponent()->PostProcessSettings.AutoExposureBias=-10.f;const FVector Far(37500.,129000.,32000.),Look(-85000.,230000.,12000.);Camera->SetActorLocationAndRotation(Far,(Look-Far).Rotation());PC->SetViewTarget(Camera); FTimerHandle Next;World.GetTimerManager().SetTimer(Next,FTimerDelegate::CreateLambda([&World](){FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("ZermattNativeTownPreviewValley.png")),false,false);FTimerHandle Exit;World.GetTimerManager().SetTimer(Exit,FTimerDelegate::CreateLambda([](){FPlatformMisc::RequestExit(false);}),3.f,false);}),3.f,false);}),3.f,false);
    }),12.f,false);
}
void VerifyStaticPreview(UWorld& World)
{
    if(World.GetNetMode()!=NM_Standalone||!World.GetPackage()->GetName().Contains(TEXT("/WoodlandScenery/")))return;
    World.GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateLambda([&World]()
    {
        int32 GroundActors=0,TownActors=0,Hits=0;
        FCollisionQueryParams GroundQuery(SCENE_QUERY_STAT(EBMZermattFooting),true);
        for(TActorIterator<AActor> It(&World);It;++It)
        {
            GroundActors+=It->ActorHasTag(TEXT("EBM_ZERMATT_STATIC_TERRAIN"))?1:0;
            if(It->ActorHasTag(TEXT("EBM_ZERMATT_STATIC_TOWN"))){++TownActors; GroundQuery.AddIgnoredActor(*It);}
            if(It->ActorHasTag(TEXT("EBM_ZERMATT_RAIL_CIVIL_PREVIEW"))||It->ActorHasTag(TEXT("EBM_ZERMATT_RAIL_SERVICE_PREVIEW")))GroundQuery.AddIgnoredActor(*It);
        }
        const FVector Stations[]={{-10471.77,146018.75,1580.66},{-102877.76,272369.05,18163.42},
            {-96366.09,341789.54,62411.9},{-168263.74,454472.17,99349.71},{-156421.55,576055.7,122737.41},
            {-56447.47,660635.58,150015.67},{-109941.38,200323.17,4685.53},{-259276.15,272200.05,26992.48}};
        for(int32 I=0;I<UE_ARRAY_COUNT(Stations);++I)
        {
            const FVector& P=Stations[I];FHitResult Hit;
            const bool Good=World.LineTraceSingleByProfile(Hit,P+FVector(0,0,30000.),P-FVector(0,0,30000.),TEXT("Pawn"),
                GroundQuery)&&Hit.GetActor()&&
                Hit.GetActor()->ActorHasTag(TEXT("EBM_ZERMATT_STATIC_TERRAIN"))&&FMath::Abs(Hit.ImpactPoint.Z-P.Z)<15.;
            const auto Query=FCollisionQueryParams(SCENE_QUERY_STAT(EBMZermattStaticDiag),true);
            FHitResult V; const bool Vis=World.LineTraceSingleByChannel(V,P+FVector(0,0,30000.),P-FVector(0,0,30000.),ECC_Visibility,Query);
            for(TActorIterator<AActor> It(&World);It;++It) if(It->ActorHasTag(TEXT("EBM_ZERMATT_STATIC_TERRAIN")))
            {
                auto* C=It->FindComponentByClass<UStaticMeshComponent>(); if(!C||!C->GetStaticMesh())continue;
                const auto B=C->Bounds; if(FMath::Abs(B.Origin.X-P.X)>B.BoxExtent.X||FMath::Abs(B.Origin.Y-P.Y)>B.BoxExtent.Y)continue;
                const auto* BS=C->GetStaticMesh()->GetBodySetup();FHitResult D; const bool Dir=C->LineTraceComponent(D,P+FVector(0,0,30000.),P-FVector(0,0,30000.),Query);
                UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_STATIC_DIAG idx=%d mesh=%s origin=%s body=%d flag=%d enabled=%d vis=%d vis_z=%.2f direct=%d direct_z=%.2f pawn_response=%d"),I,*GetNameSafe(C->GetStaticMesh()),*C->GetComponentLocation().ToString(),C->GetBodyInstance()&&C->GetBodyInstance()->IsValidBodyInstance()?1:0,BS?(int32)BS->CollisionTraceFlag.GetValue():-1,(int32)C->GetCollisionEnabled(),Vis?1:0,V.ImpactPoint.Z,Dir?1:0,D.ImpactPoint.Z,(int32)C->GetCollisionResponseToChannel(ECC_Pawn));
            }
            Hits+=Good?1:0;
            UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_STATIC_GAME_TRACE %d ok=%d actual=%.2f expected=%.2f actor=%s"),I,Good?1:0,
                Hit.ImpactPoint.Z,P.Z,*GetNameSafe(Hit.GetActor()));
        }
        for(double X:{39325.11,48157.92})
        {
            FHitResult A,B;
            const bool OA=World.LineTraceSingleByProfile(A,FVector(X,126500.,50000.),FVector(X,126500.,-50000.),TEXT("Pawn"),GroundQuery);
            const bool OB=World.LineTraceSingleByProfile(B,FVector(X,126700.,50000.),FVector(X,126700.,-50000.),TEXT("Pawn"),GroundQuery);
            UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_STATIC_SEAM x=%.2f old=%d new=%d old_z=%.2f new_z=%.2f delta=%.2f"),X,OA?1:0,OB?1:0,A.ImpactPoint.Z,B.ImpactPoint.Z,B.ImpactPoint.Z-A.ImpactPoint.Z);
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("EBMZermattApronPreview")))InstallEastApron(World,GroundQuery);
        if(FParse::Param(FCommandLine::Get(),TEXT("EBMZermattValleyPreview")))InstallValleyVisuals(World);
        else if(FParse::Param(FCommandLine::Get(),TEXT("EBMZermattStreetPreview")))InstallStreetSurfaces(World,GroundQuery);
        if(FParse::Param(FCommandLine::Get(),TEXT("EBMZermattStreetSurvey")))SurveyWalk(World,GroundQuery);
        if(FParse::Param(FCommandLine::Get(),TEXT("EBMZermattForestPreview")))InstallForestPreview(World);
        if(FParse::Param(FCommandLine::Get(),TEXT("EBMZermattHirePreview")))InstallStationHire(World);
        if(FParse::Param(FCommandLine::Get(),TEXT("EBMZermattGondolaSurvey")))SurveyGondolaClearance(World);
        if(FParse::Param(FCommandLine::Get(),TEXT("EBMZermattGondolaPreview")))InstallGondolas(World);
        if(FParse::Param(FCommandLine::Get(),TEXT("EBMZermattGondolaSmoke")))BeginGondolaSmoke(World);
        if(FParse::Param(FCommandLine::Get(),TEXT("EBMZermattGondolaConnectionSmoke")))BeginGondolaConnectionSmoke(World);
        if(FParse::Param(FCommandLine::Get(),TEXT("EBMZermattGondolaPhoto")))PreviewGondolaPhotos(World);
        if(FParse::Param(FCommandLine::Get(),TEXT("EBMZermattPistePreview")))InstallPistes(World);
        if(FParse::Param(FCommandLine::Get(),TEXT("EBMZermattPisteSmoke")))BeginPisteSmoke(World);
        if(FParse::Param(FCommandLine::Get(),TEXT("EBMZermattPhoto")))PreviewPhoto(World);
        if(FParse::Param(FCommandLine::Get(),TEXT("EBMZermattWalkSmoke")))BeginSeamWalkSmoke(World);
        else if(FParse::Param(FCommandLine::Get(),TEXT("EBMZermattRailJourneySmoke")))BeginRailJourneySmoke(World);
        else if(FParse::Param(FCommandLine::Get(),TEXT("EBMZermattAtlasSmoke")))BeginAtlasSmoke(World);
        else if(FParse::Param(FCommandLine::Get(),TEXT("EBMZermattHireSmoke")))BeginHireTradeSmoke(World);
        UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_STATIC_GAME_SMOKE %d/8 terrain=%d town=%d; service not enabled"),Hits,GroundActors,TownActors);
        if(FParse::Param(FCommandLine::Get(),TEXT("EBMZermattStaticSmokeExit")))FPlatformMisc::RequestExit(false);
    }));
}
}
