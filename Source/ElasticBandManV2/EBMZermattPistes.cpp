#include "EBMZermattPistes.h"
#include "EBMWorld.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Dom/JsonObject.h"
#include "TimerManager.h"
bool EBMTestSkiFit(AEBMCharacter&,AEBMController&);
bool EBMSkiGearIsWorn(AEBMCharacter&);
namespace EBMZermatt {
namespace {
struct FSegment{FVector A,B;};
static TWeakObjectPtr<UWorld> Owner;
static TArray<FSegment> Snow;
static TMap<FIntPoint,TArray<int32>> Bins;
static TArray<FPisteMapSegment> Map;
constexpr double Cell=4000.,Half=570.;
FVector2D Project(double X,double Y){const double C=FMath::Cos(FMath::DegreesToRadians(35.)),S=FMath::Sin(FMath::DegreesToRadians(35.));X-=31752.251453488374;Y+=302000.;return FVector2D(45500.+X*C-Y*S,126600.+X*S+Y*C);}
FIntPoint Bin(const FVector& P){return FIntPoint(FMath::FloorToInt(P.X/Cell),FMath::FloorToInt(P.Y/Cell));}
void Store(const FVector& A,const FVector& B)
{
 const int I=Snow.Add({A,B});const FIntPoint L=Bin(FVector(FMath::Min(A.X,B.X)-Half,FMath::Min(A.Y,B.Y)-Half,0)),H=Bin(FVector(FMath::Max(A.X,B.X)+Half,FMath::Max(A.Y,B.Y)+Half,0));
 for(int X=L.X;X<=H.X;++X)for(int Y=L.Y;Y<=H.Y;++Y)Bins.FindOrAdd(FIntPoint(X,Y)).Add(I);
}
bool Hit(UWorld& W,const FVector2D& P,FHitResult& H,const FCollisionQueryParams& Q)
{
 return W.LineTraceSingleByProfile(H,FVector(P,320000.),FVector(P,-20000.),TEXT("Pawn"),Q)&&H.GetActor()&&H.GetActor()->ActorHasTag(TEXT("EBM_ZERMATT_STATIC_TERRAIN"))&&H.ImpactNormal.Z>.55;
}
void Sign(UWorld& W,const FVector& P,const FVector& D,const FString& Text,FName Category)
{
 FVector Side(-D.Y,D.X,0);const FVector2D XY(P+Side*720.);FHitResult H;if(!Hit(W,XY,H,FCollisionQueryParams(SCENE_QUERY_STAT(EBMPisteSign),true)))return;
 const FVector Post=H.ImpactPoint;
 auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));auto* Basic=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));if(!Cube)return;
 const FRotator Face=(-D).Rotation();
 auto Part=[&](const FVector& L,const FVector& Scale,const FLinearColor& Color){
  auto* A=W.SpawnActor<AStaticMeshActor>(L,Face);if(!A)return;A->Tags.Add(TEXT("EBM_ZERMATT_PISTE_SIGN"));A->SetActorScale3D(Scale);auto* M=A->GetStaticMeshComponent();M->SetMobility(EComponentMobility::Movable);M->SetStaticMesh(Cube);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);if(Basic){auto* B=UMaterialInstanceDynamic::Create(Basic,A);B->SetVectorParameterValue(TEXT("Color"),Color);M->SetMaterial(0,B);}
 };
 Part(Post+FVector(0,0,75),FVector(.08,.08,1.5),FLinearColor(.22,.24,.26));
 const FLinearColor Color=Category==TEXT("PisteBlue")?FLinearColor(.02,.20,.65):Category==TEXT("PisteRed")?FLinearColor(.62,.025,.03):FLinearColor(.025,.03,.035);
 Part(Post+FVector(0,0,145),FVector(.11,1.65,.52),Color);
 auto* A=W.SpawnActor<AActor>();if(!A)return;A->Tags.Add(TEXT("EBM_ZERMATT_PISTE_SIGN"));
 auto* T=NewObject<UTextRenderComponent>(A,NAME_None,RF_Transient);A->SetRootComponent(T);A->AddInstanceComponent(T);T->SetText(FText::FromString(Text));T->SetWorldSize(17);T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);T->SetTextRenderColor(FColor::White);T->RegisterComponent();A->SetActorLocationAndRotation(Post+FVector(0,0,145)-D*7.,Face);
}
}
bool InstallPistes(UWorld& W)
{
 if(W.GetNetMode()!=NM_Standalone||!W.GetPackage()->GetName().Contains(TEXT("/WoodlandScenery/"))||Owner.Get()==&W)return false;
 Owner=&W;Snow.Reset();Bins.Reset();Map.Reset();FString Raw;if(!FFileHelper::LoadFileToString(Raw,*FPaths::Combine(FPaths::ProjectDir(),TEXT("ResortArtStage/route_guides.json"))))return false;
 TSharedPtr<FJsonObject> R;if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Raw),R)||!R.IsValid())return false;
 const TSet<FString> Wanted={TEXT("25"),TEXT("35"),TEXT("36"),TEXT("37"),TEXT("38"),TEXT("39"),TEXT("40"),TEXT("41"),TEXT("42"),TEXT("62")};
 auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/RailTrial/Finishes/M_R48_Slope.M_R48_Slope"));if(!Material)return false;
 FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMPisteGround),true);
 for(TActorIterator<AActor> It(&W);It;++It)if(!It->ActorHasTag(TEXT("EBM_ZERMATT_STATIC_TERRAIN")))Q.AddIgnoredActor(*It);
 const FCollisionQueryParams All(SCENE_QUERY_STAT(EBMPisteObstruction),true);TSet<FString> Installed;int Ways=0,Rows=0,Accepted=0;
 for(const auto& V:R->GetArrayField(TEXT("features")))
 {
  const auto F=V->AsObject();const FString Ref=F->GetStringField(TEXT("ref"));if(F->GetStringField(TEXT("kind"))!=TEXT("downhill")||!Wanted.Contains(Ref))continue;
  const FString Name=F->GetStringField(TEXT("name"));const FString Difficulty=F->GetStringField(TEXT("difficulty"));const FName Category=Difficulty==TEXT("easy")?TEXT("PisteBlue"):Difficulty==TEXT("advanced")?TEXT("PisteBlack"):TEXT("PisteRed");
  const auto& Points=F->GetArrayField(TEXT("xy_cm"));TArray<FVector2D> P;for(const auto& J:Points){const auto A=J->AsArray();if(A.Num()!=2)continue;const FVector2D X=Project(A[0]->AsNumber(),A[1]->AsNumber());if(P.IsEmpty()||FVector2D::Distance(P.Last(),X)>5.)P.Add(X);}if(P.Num()<2)continue;
  TArray<FVector2D> XY;XY.Add(P[0]);for(int I=1;I<P.Num();++I){int N=FMath::Max(1,FMath::CeilToInt((P[I]-P[I-1]).Size()/400.));for(int J=1;J<=N;++J)XY.Add(FMath::Lerp(P[I-1],P[I],double(J)/N));}
  const FVector Origin(XY[0],0);TArray<FVector> Vertices,Normals,Centers;TArray<FVector2D> UV;TArray<FLinearColor> Colors;TArray<FProcMeshTangent> Tangents;TArray<int32> Tri;TArray<bool> Valid;double Running=0.;int Good=0;constexpr int Columns=5;
  for(int I=0;I<XY.Num();++I){
   const FVector2D D=(XY[FMath::Min(I+1,XY.Num()-1)]-XY[FMath::Max(I-1,0)]).GetSafeNormal(),Side(-D.Y,D.X);if(I)Running+=(XY[I]-XY[I-1]).Size();
   FVector Verts[Columns],NS[Columns];bool OK=true;
   for(int J=0;J<Columns;++J){FHitResult G,H;const FVector2D At=XY[I]+Side*Half*(J-2)/2.;if(!Hit(W,At,G,Q)){OK=false;break;}if(J==2&&W.LineTraceSingleByProfile(H,G.ImpactPoint+FVector(0,0,800),G.ImpactPoint-FVector(0,0,20),TEXT("Pawn"),All)&&H.ImpactPoint.Z-G.ImpactPoint.Z>40){OK=false;break;}Verts[J]=G.ImpactPoint+FVector(0,0,3.5);NS[J]=G.ImpactNormal;}
   Valid.Add(OK);Good+=OK?1:0;Centers.Add(OK?Verts[2]-FVector(0,0,3.5):FVector(XY[I],0));
   for(int J=0;J<Columns;++J){Vertices.Add(OK?Verts[J]-Origin:FVector(XY[I],0)-Origin);Normals.Add(OK?NS[J]:FVector::UpVector);UV.Add(FVector2D(Half*(J-2)/200.,Running/100.));Colors.Add(J==0||J==Columns-1?FLinearColor(.70f,.78f,.86f,1):FLinearColor(.91f,.95f,.98f,1));Tangents.Add(FProcMeshTangent(FVector(D.X,D.Y,0),false));}
  }
  int First=INDEX_NONE,Last=INDEX_NONE,Segments=0;double Length=0.;TArray<FSegment> WaySegments;
  for(int I=1;I<XY.Num();++I){if(!Valid[I]||!Valid[I-1])continue;const FVector A=Centers[I-1],B=Centers[I];if(FMath::Abs(B.Z-A.Z)>FVector::Dist2D(A,B)*.8)continue;
   if(First==INDEX_NONE)First=I-1;Last=I;++Segments;Length+=FVector::Dist(A,B);WaySegments.Add({A,B});
   for(int J=0;J<Columns-1;++J){const int L=(I-1)*Columns+J,K=I*Columns+J;Tri.Append({L,K,L+1,L+1,K,K+1});}
  }
  if(Segments<2){UE_LOG(LogTemp,Warning,TEXT("EBM_ZERMATT_PISTE_REJECT ref=%s way=%s valid=%d/%d"),*Ref,*F->GetStringField(TEXT("id")),Good,XY.Num());continue;}
  auto* A=W.SpawnActor<AActor>();if(!A)continue;A->Tags.Add(TEXT("EBM_ZERMATT_PISTE_PREVIEW"));A->Tags.Add(FName(*Ref));auto* Mesh=NewObject<UProceduralMeshComponent>(A,NAME_None,RF_Transient);A->SetRootComponent(Mesh);A->AddInstanceComponent(Mesh);Mesh->RegisterComponent();A->SetActorLocation(Origin);Mesh->CreateMeshSection_LinearColor(0,Vertices,Tri,Normals,UV,Colors,Tangents,false);Mesh->SetMaterial(0,Material);Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Mesh->SetCastShadow(false);
  FVector MapStart=WaySegments[0].A,MapEnd=MapStart;int Span=0;bool StartFlag=true;
  auto Flush=[&](){if(Span){Map.Add({MapStart,MapEnd,Ref,Name,Category,StartFlag});StartFlag=false;Span=0;}};
  for(const auto& S:WaySegments){Store(S.A,S.B);if(Span&&(!S.A.Equals(MapEnd,1.)||Span>=3))Flush();if(!Span)MapStart=S.A;MapEnd=S.B;++Span;}Flush();
  if(First!=INDEX_NONE&&Last>First){const FVector A0=Centers[First],B0=Centers[Last];const FVector Hi=A0.Z>B0.Z?A0:B0;const FVector Direction=(A0.Z>B0.Z?Centers[First+1]-A0:Centers[Last-1]-B0).GetSafeNormal2D();Sign(W,Hi,Direction,Ref+TEXT(" ")+Name,Category);}
  Installed.Add(Ref);++Ways;Rows+=XY.Num();Accepted+=Good;
  UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_PISTE ref=%s way=%s rows=%d/%d length_m=%.1f grade=%s"),*Ref,*F->GetStringField(TEXT("id")),Good,XY.Num(),Length/100.,*Difficulty);
 }
 UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_PISTES_READY refs=%d ways=%d rows=%d/%d segments=%d; no fabricated slope collision"),Installed.Num(),Ways,Accepted,Rows,Snow.Num());return Installed.Num()>0;
}
bool IsPisteSnow(const UWorld* W,const FVector& At)
{
 if(Owner.Get()!=W)return false;const auto* IDs=Bins.Find(Bin(At));if(!IDs)return false;
 const FVector2D P(At);for(int I:*IDs){const auto& S=Snow[I];const FVector2D A(S.A),B(S.B),D=B-A;const double U=FMath::Clamp(FVector2D::DotProduct(P-A,D)/FMath::Max(1.,D.SizeSquared()),0.,1.);if(FVector2D::Distance(P,A+D*U)<Half&&FMath::Abs(At.Z-FMath::Lerp(S.A.Z,S.B.Z,U))<500.)return true;}return false;
}
const TArray<FPisteMapSegment>& PisteMap(const UWorld* W){static const TArray<FPisteMapSegment> Empty;return Owner.Get()==W?Map:Empty;}
void BeginPisteSmoke(UWorld& W)
{
 auto* PC=Cast<AEBMController>(W.GetFirstPlayerController());auto* H=PC?Cast<AEBMCharacter>(PC->GetPawn()):nullptr;if(!H||Snow.IsEmpty()){FPlatformMisc::RequestExitWithStatus(false,97);return;}
 if(H->bHeroPalettePicker&&!H->ApplyHeroPalette(0,false)){FPlatformMisc::RequestExitWithStatus(false,98);return;}
 const FSegment* Chosen=nullptr;for(const auto& S:Snow){const double Grade=FMath::Abs(S.B.Z-S.A.Z)/FMath::Max(1.,FVector::Dist2D(S.A,S.B));if(Grade>.17&&Grade<.35&&S.A.Z>70000&&S.B.Z>70000){Chosen=&S;break;}}
 if(!Chosen){FPlatformMisc::RequestExitWithStatus(false,99);return;}const FVector Start=Chosen->A.Z>Chosen->B.Z?Chosen->A:Chosen->B;
 const FVector End=Chosen->A.Z>Chosen->B.Z?Chosen->B:Chosen->A;const FVector At=Start+FVector(0,0,H->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+4.);
 H->Inventory.Add(TEXT("Owned ski kit"),1);H->SetActorLocation(At,false,nullptr,ETeleportType::TeleportPhysics);PC->SetControlRotation((End-Start).GetSafeNormal2D().Rotation());H->GetCharacterMovement()->SetMovementMode(MOVE_Walking);H->GetCharacterMovement()->StopMovementImmediately();
 auto Pending=MakeShared<FTimerHandle>();auto Phase=MakeShared<int32>(0);W.GetTimerManager().SetTimer(*Pending,FTimerDelegate::CreateLambda([&W,PC,H,Pending,Phase,Start](){
 if((*Phase)++==0){if(!EBMTestSkiFit(*H,*PC)){UE_LOG(LogTemp,Error,TEXT("EBM_ZERMATT_PISTE_SMOKE equip failed"));FPlatformMisc::RequestExitWithStatus(false,100);}return;}
 if(*Phase<12)return;const FVector L=H->GetActorLocation();const double D=FVector::Dist2D(Start,L);const bool Good=EBMSkiGearIsWorn(*H)&&D>300.&&L.Z<Start.Z+H->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-20.;UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_PISTE_SMOKE pass=%d worn=%d moved_cm=%.1f drop_cm=%.1f"),Good?1:0,EBMSkiGearIsWorn(*H)?1:0,D,Start.Z+H->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-L.Z);W.GetTimerManager().ClearTimer(*Pending);FPlatformMisc::RequestExitWithStatus(false,Good?0:101);
 }),.65f,true);
}
}
