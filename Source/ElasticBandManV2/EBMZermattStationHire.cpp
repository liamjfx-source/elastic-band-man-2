#include "EBMZermattStationHire.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/SkeletalMeshActor.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "PhysicsEngine/BodySetup.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
namespace EBMZermatt {
namespace {
FVector Point(double X,double Y,double Z){const double C=FMath::Cos(FMath::DegreesToRadians(35.)),S=FMath::Sin(FMath::DegreesToRadians(35.));X-=31752.251453488374;Y+=302000.;return FVector(45500.+X*C-Y*S,126600.+X*S+Y*C,Z+121144.66);}
AStaticMeshActor* Place(UWorld& W,UStaticMesh* Mesh,const FTransform& T,bool Solid){
 auto* A=W.SpawnActorDeferred<AStaticMeshActor>(AStaticMeshActor::StaticClass(),T,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);if(!A)return nullptr;
 auto* C=A->GetStaticMeshComponent();C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);C->SetMobility(EComponentMobility::Static);C->SetCollisionProfileName(TEXT("BlockAll"));C->SetCollisionEnabled(Solid?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);A->Tags.Add(TEXT("EBM_ZERMATT_HIRE_ART"));UGameplayStatics::FinishSpawningActor(A,T);if(C->GetStaticMesh()!=Mesh){A->Destroy();return nullptr;}return A;
}
}
bool InstallStationHire(UWorld& W)
{
 if(W.GetNetMode()!=NM_Standalone||!W.GetPackage()->GetName().Contains(TEXT("/WoodlandScenery/")))return false;
 for(TActorIterator<AActor> It(&W);It;++It)if(It->ActorHasTag(TEXT("EBM_ZERMATT_HIRE_ART")))return false;
 const TCHAR* Names[]={TEXT("Upper_Survey"),TEXT("Roof_Survey"),TEXT("Ground_Slab"),TEXT("Ceiling"),TEXT("Ground_Front"),TEXT("Upper_Trim"),TEXT("Ground_Walls"),TEXT("Hire_Skis"),TEXT("Hire_Poles"),TEXT("Hire_Boots"),TEXT("Hire_Fitting"),TEXT("Hire_Desk")};
 TArray<UStaticMesh*> M;for(const TCHAR* N:Names){auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Generated/ZermattNative/StationHire/StationHire/StaticMeshes/%s.%s"),N,N));if(!Mesh)return false;M.Add(Mesh);}
 const FVector A=Point(2514.3,-248594.3,-119586.);const FVector B=Point(3562.1,-247870.7,-119586.);const FRotator Facing(0,(B-A).Rotation().Yaw,0);FTransform T(Facing,A);
 const FCollisionQueryParams Ground(SCENE_QUERY_STAT(EBMStationHireGround),true);double Highest=-1.e20,Lowest=1.e20;
 for(double X:{50.,630.,1220.})for(double Y:{-50.,-590.,-1130.}){
   const FVector P=T.TransformPosition(FVector(X,Y,0));FHitResult H;
   if(!W.LineTraceSingleByProfile(H,P+FVector(0,0,5000.),P-FVector(0,0,5000.),TEXT("Pawn"),Ground)||!H.GetActor()||!H.GetActor()->ActorHasTag(TEXT("EBM_ZERMATT_STATIC_TERRAIN"))){UE_LOG(LogTemp,Warning,TEXT("EBM_ZERMATT_HIRE_REJECT site obstruction %s at %s"),*GetNameSafe(H.GetActor()),*P.ToString());return false;}
   Highest=FMath::Max(Highest,H.ImpactPoint.Z);Lowest=FMath::Min(Lowest,H.ImpactPoint.Z);
 }
 const double Raise=FMath::Max(0.,Highest-A.Z+5.);if(Raise>130.||Highest-Lowest>200.){UE_LOG(LogTemp,Warning,TEXT("EBM_ZERMATT_HIRE_REJECT site grade raise=%.2f delta=%.2f"),Raise,Highest-Lowest);return false;}T.AddToTranslation(FVector(0,0,Raise));
 TArray<AActor*> Actors;auto Rollback=[&](){for(auto* X:Actors)if(IsValid(X))X->Destroy();return false;};
 for(int I=0;I<M.Num();++I){const bool Solid=I!=5; if(Solid){auto* Body=M[I]->GetBodySetup();if(!Body)return Rollback();Body->bNeverNeedsCookedCollisionData=false;Body->CollisionTraceFlag=CTF_UseComplexAsSimple;Body->InvalidatePhysicsData();Body->CreatePhysicsMeshes();if(Body->bFailedToCreatePhysicsMeshes)return Rollback();}auto* Part=Place(W,M[I],T,Solid);if(!Part)return Rollback();Actors.Add(Part);if(I==2)Part->Tags.Add(TEXT("EBM_ZERMATT_HIRE_FLOOR"));}
 auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));if(!Cube)return Rollback();
 const FVector Threshold=T.TransformPosition(FVector(477.515,0.,0.));bool Entry=false;
 for(double Run:{250.,400.,600.}){const FVector Outside=T.TransformPosition(FVector(477.515,Run,0));FHitResult H;if(!W.LineTraceSingleByProfile(H,Outside+FVector(0,0,500.),Outside-FVector(0,0,500.),TEXT("Pawn"),Ground))continue;const FVector P=H.ImpactPoint+FVector(0,0,3.);const FVector D=Threshold-P;if(FMath::Abs(D.Z)/D.Size2D()>.35||!H.GetActor()||!H.GetActor()->ActorHasTag(TEXT("EBM_ZERMATT_STATIC_TERRAIN")))continue;const FRotator Face=D.Rotation();const FVector Normal=Face.RotateVector(FVector::UpVector);auto* Apron=Place(W,Cube,FTransform(Face,(P+Threshold)*.5-Normal*45.,FVector(D.Size()/100.,2.1,.9)),true);if(!Apron)continue;Actors.Add(Apron);Apron->Tags.Add(TEXT("EBM_ZERMATT_HIRE_ENTRY"));if(auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/NeighborhoodMarketRealistic/Materials/MI_Supermarket_Asphalt.MI_Supermarket_Asphalt")))Apron->GetStaticMeshComponent()->SetMaterial(0,Mat);Entry=true;break;}
 if(!Entry){UE_LOG(LogTemp,Warning,TEXT("EBM_ZERMATT_HIRE_ENTRY_REJECT no accessible approach"));return Rollback();}
 auto* Basic=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
 // Add genuine visible, ray-clickable trade controls at the desk, not at the mesh origin.
 const struct {double X;const TCHAR* Tag;const TCHAR* Text;} Markers[]={{477.515,TEXT("EBM_SKI_RENT"),TEXT("HIRE GBP 16")},{660.,TEXT("EBM_SKI_BUY"),TEXT("BUY GBP 30")},{830.,TEXT("EBM_SKI_RETURN"),TEXT("RETURN GBP 12")}};
 for(const auto& Mark:Markers){const FVector P=T.TransformPosition(FVector(Mark.X,-852.,119.));const FTransform Local(Facing,P,FVector(1.1,.16,.32));auto* Marker=Place(W,Cube,Local,false);if(!Marker)return Rollback();Actors.Add(Marker);Marker->Tags.Add(Mark.Tag);if(FName(Mark.Tag)==FName(TEXT("EBM_SKI_RENT")))Marker->Tags.Add(TEXT("EBM_ZERMATT_HIRE_MAP"));auto* Mesh=Marker->GetStaticMeshComponent();Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);Mesh->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
   if(Basic){auto* Mat=UMaterialInstanceDynamic::Create(Basic,Marker);Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor(.045,.12,.16,1));Mesh->SetMaterial(0,Mat);}
   auto* Txt=NewObject<UTextRenderComponent>(Marker,NAME_None,RF_Transient);Marker->AddInstanceComponent(Txt);Txt->SetupAttachment(Mesh);Txt->SetAbsolute(false,true,true);Txt->SetWorldLocationAndRotation(P+Facing.RotateVector(FVector(0,11,0)),FRotator(0,Facing.Yaw+90.,0));Txt->SetWorldSize(14.f);Txt->SetHorizontalAlignment(EHTA_Center);Txt->SetVerticalAlignment(EVRTA_TextCenter);Txt->SetTextRenderColor(FColor(255,235,180));Txt->SetText(FText::FromString(Mark.Text));Txt->RegisterComponent();
 }
 // Six warm overhead fittings inside the actual 2.74m-clear ground-floor room.
 auto* Host=W.SpawnActor<AActor>();if(!Host)return Rollback();Actors.Add(Host);Host->Tags.Add(TEXT("EBM_ZERMATT_HIRE_ART"));
 for(double X:{260.,630.,1000.})for(double Y:{-280.,-760.}){auto* L=NewObject<UPointLightComponent>(Host,NAME_None,RF_Transient);Host->AddInstanceComponent(L);L->SetWorldLocation(T.TransformPosition(FVector(X,Y,257.)));L->SetIntensity(1250.);L->SetLightColor(FLinearColor(1,.89,.72));L->SetAttenuationRadius(650.);L->SetCastShadows(false);L->RegisterComponent();}
 // Reuse a compatible animated clerk for testing; the designed desk stays accessible.
 auto* Human=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));auto* Idle=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
 if(Human&&Idle&&Human->GetSkeleton()==Idle->GetSkeleton()){auto* Clerk=W.SpawnActor<ASkeletalMeshActor>(T.TransformPosition(FVector(610.,-1040.,0.)),FRotator(0,Facing.Yaw+90.,0));if(Clerk){Actors.Add(Clerk);Clerk->Tags.Add(TEXT("EBM_ZERMATT_HIRE_CLERK"));Clerk->GetSkeletalMeshComponent()->SetSkeletalMeshAsset(Human);Clerk->GetSkeletalMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);Clerk->GetSkeletalMeshComponent()->PlayAnimation(Idle,true);}}
 int32 Clear=0;for(const FVector L:{FVector(477.515,-10.,0),FVector(477.515,-229.,0),FVector(477.515,-766.,0),FVector(574.,-497.,0),FVector(830.,-766.,0)}){
   const FVector P=T.TransformPosition(L);FHitResult H;const bool Found=W.LineTraceSingleByProfile(H,P+FVector(0,0,180),P-FVector(0,0,60),TEXT("Pawn"),Ground)&&H.GetActor()&&(H.GetActor()->ActorHasTag(TEXT("EBM_ZERMATT_HIRE_FLOOR"))||(FMath::Abs(L.Y)<20.&&H.GetActor()->ActorHasTag(TEXT("EBM_ZERMATT_HIRE_ART"))))&&H.ImpactNormal.Z>.78&&FMath::Abs(H.ImpactPoint.Z-P.Z)<12.;
   const bool Free=Found&&!W.OverlapBlockingTestByProfile(P+FVector(0,0,104.),FQuat::Identity,TEXT("Pawn"),FCollisionShape::MakeCapsule(38.,90.),Ground);Clear+=Free?1:0;
   UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_HIRE_CLEAR p=%s floor=%d clear=%d actor=%s hit_z=%.2f"),*P.ToString(),Found?1:0,Free?1:0,*GetNameSafe(H.GetActor()),H.ImpactPoint.Z);
 }
 UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_HIRE_PLACED parts=%d walkable=%d/5 lift_cm=%.2f anchor=%s yaw=%.2f; trade native QA pending"),M.Num(),Clear,Raise,*T.GetLocation().ToString(),Facing.Yaw);
 if(Clear!=5)return Rollback();
 return true;
}
}