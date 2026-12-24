#include "EBMZermattGondolas.h"
#include "EBMWorld.h"
#include "EBMCoilAnim.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkinnedMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "TimerManager.h"
namespace EBMZermatt {
namespace {
struct FSample{double D;FVector Floor;};
struct FStop{FVector Cabin,Pad,Entry;FRotator Face;TWeakObjectPtr<AActor> Prompt;};
struct FRun{
 FString Key,Name;TArray<FSample> Samples;FStop Stops[2];double Length=0.,Seconds=270.,Elapsed=0.,Door=1.;
 int32 At=0,Dest=1;bool Moving=false;
 TWeakObjectPtr<AActor> Cabin;TWeakObjectPtr<UStaticMeshComponent> L,R;
 TWeakObjectPtr<AEBMCharacter> Hero;TWeakObjectPtr<USkinnedMeshComponent> Seated;
 FTransform HeroLocal;bool WasVisible=true,WasCollision=true;EMovementMode Previous=MOVE_Walking;
 TArray<TWeakObjectPtr<AActor>> Created;
};
TWeakObjectPtr<UWorld> Owner;TArray<TUniquePtr<FRun>> Runs;
UStaticMesh* Cube=nullptr;UStaticMesh* Cylinder=nullptr;UMaterialInterface* Basic=nullptr;
bool Ground(UWorld& W,const FVector& P,FHitResult& Hit){return W.LineTraceSingleByProfile(Hit,P+FVector(0,0,30000),P-FVector(0,0,30000),TEXT("Pawn"),FCollisionQueryParams(SCENE_QUERY_STAT(EBMGondolaPad),true))&&Hit.GetActor()&&Hit.GetActor()->ActorHasTag(TEXT("EBM_ZERMATT_STATIC_TERRAIN"));}
AActor* Piece(UWorld& W,FRun& R,UStaticMesh* Mesh,const FVector& P,const FRotator& Rot,const FVector& Scale,const FLinearColor& Dye,bool Collision=false)
{
 auto* A=W.SpawnActor<AStaticMeshActor>(P,Rot);if(!A||!Mesh)return nullptr;
 R.Created.Add(A);A->Tags.Add(TEXT("EBM_ZERMATT_GONDOLA_CIVIL"));A->SetActorScale3D(Scale);
 auto* C=A->GetStaticMeshComponent();C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);
 C->SetCollisionProfileName(Collision?TEXT("BlockAll"):TEXT("NoCollision"));
 C->SetCollisionEnabled(Collision?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
 if(Basic){auto* M=UMaterialInstanceDynamic::Create(Basic,A);M->SetVectorParameterValue(TEXT("Color"),Dye);C->SetMaterial(0,M);}
 return A;
}
void Beam(UWorld& W,FRun& R,const FVector& A,const FVector& B,double Width,const FLinearColor& C)
{
 const FVector D=B-A;if(D.Size()<1.)return;
 Piece(W,R,Cube,(A+B)*.5,D.Rotation(),FVector(D.Size()/100.,Width/100.,Width/100.),C);
}
void Text(UWorld& W,FRun& R,const FVector& At,const FRotator& Facing,const FString& Label,float Size)
{
 auto* A=W.SpawnActor<AActor>(At,Facing);if(!A)return;R.Created.Add(A);
 auto* C=NewObject<UTextRenderComponent>(A,NAME_None,RF_Transient);A->SetRootComponent(C);C->SetText(FText::FromString(Label));C->SetWorldSize(Size);C->SetHorizontalAlignment(EHTA_Center);C->SetVerticalAlignment(EVRTA_TextCenter);C->SetTextRenderColor(FColor(255,241,205));A->AddInstanceComponent(C);C->RegisterComponent();A->SetActorLocationAndRotation(At,Facing);
}
bool Station(UWorld& W,FRun& R,int Index)
{
 auto& S=R.Stops[Index];const auto& V=R.Samples;S.Cabin=Index?V.Last().Floor:V[0].Floor;
 const FVector Dir=(Index?V.Last().Floor-V[V.Num()-2].Floor:V[1].Floor-V[0].Floor).GetSafeNormal2D();S.Face=Dir.Rotation();
 const FVector Side=FVector(-Dir.Y,Dir.X,0);S.Pad=S.Cabin+Side*395.;
 // Side-mounted 12m platform with a flat boarding edge immediately adjacent to the doors.
 const FVector Outer=S.Cabin+Side*645.;const FVector Roof= S.Pad+FVector(0,0,520);
 FVector Approach;bool Found=false;double Best=1.e20;
 for(const FVector Direction:{Side,Dir,-Dir})
 {
  const FVector Tangent=FVector(-Direction.Y,Direction.X,0);
  const double Edge=FMath::Abs(FVector::DotProduct(Direction,Side))>.9?250.:600.;
  for(double Offset:{0.,-160.,160.})for(double Len:{600.,900.,1400.,2000.,3000.,4400.,6000.})
  {
   const FVector Start=S.Pad+Direction*Edge+Tangent*Offset;
   const FVector End=Start+Direction*Len;FHitResult H;
   if(!Ground(W,End,H))continue;
   const FVector P=H.ImpactPoint+FVector(0,0,4.);const FVector D=Start-P;
   const double Grade=FMath::Abs(D.Z)/D.Size2D();if(Grade>.30)continue;
   bool Safe=true;double Protrude=-1.e20;
   for(int K=1;K<16;++K){const FVector Q=FMath::Lerp(P,Start,K/16.);FHitResult G;if(!Ground(W,Q,G)){Safe=false;break;}Protrude=FMath::Max(Protrude,G.ImpactPoint.Z-Q.Z);if(Protrude>10.){Safe=false;break;}}
   UE_LOG(LogTemp,Display,TEXT("EBM_GONDOLA_RAMP_CANDIDATE %s stop=%d run_m=%.1f grade=%.3f protrude=%.1f safe=%d"),*R.Key,Index,Len/100.,Grade,Protrude,Safe?1:0);
   if(!Safe)continue;
   const double Score=Len+Grade*2000.;if(Score<Best){Best=Score;Approach=P;S.Entry=Start;Found=true;}
  }
 }
 if(!Found){UE_LOG(LogTemp,Warning,TEXT("EBM_GONDOLA_STATION_REJECT %s %d no walkable ramp"),*R.Key,Index);return false;}
 const FLinearColor Deck(.25f,.27f,.29f),Metal(.15f,.17f,.19f),Red(.64f,.02f,.03f);
 if(!Piece(W,R,Cube,S.Pad-FVector(0,0,15.),S.Face,FVector(12.,5.,.30),Deck,true))return false;
 const FVector RampDelta=S.Entry-Approach;const FRotator RampFace=RampDelta.Rotation();const FVector Normal=RampFace.RotateVector(FVector::UpVector);
 if(!Piece(W,R,Cube,(S.Entry+Approach)*.5-Normal*30.,RampFace,FVector(RampDelta.Size()/100.,2.6,.60),Deck,true))return false;
 for(double Along:{-520.,520.})for(double Cross:{-200.,200.}){
   const FVector Foot=S.Pad+Dir*Along+Side*Cross;FHitResult G;FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMGondolaPiers),true);for(auto& A:R.Created)if(A.IsValid())Q.AddIgnoredActor(A.Get());if(!W.LineTraceSingleByProfile(G,Foot+FVector(0,0,100.),Foot-FVector(0,0,2000.),TEXT("Pawn"),Q)||!G.GetActor()||!G.GetActor()->ActorHasTag(TEXT("EBM_ZERMATT_STATIC_TERRAIN")))return false;
   const double H=Foot.Z-G.ImpactPoint.Z;if(H>20.)Piece(W,R,Cube,(Foot+G.ImpactPoint)*.5,FRotator::ZeroRotator,FVector(.65,.65,H/100.),Metal);
   Beam(W,R,Foot,Foot+FVector(0,0,520),24.,Metal);
 }
 Piece(W,R,Cube,Roof,S.Face,FVector(12.4,5.4,.35),Metal);
 Piece(W,R,Cube,Roof+FVector(0,0,20),S.Face,FVector(12.45,5.45,.12),Red);
 for(double Along:{-430.,0.,430.}){auto* A=W.SpawnActor<AActor>(S.Pad+Dir*Along+FVector(0,0,454),FRotator::ZeroRotator);if(A){R.Created.Add(A);auto* L=NewObject<UPointLightComponent>(A,NAME_None,RF_Transient);A->SetRootComponent(L);A->AddInstanceComponent(L);L->SetIntensity(1800);L->SetAttenuationRadius(800);L->SetCastShadows(false);L->RegisterComponent();A->SetActorLocation(S.Pad+Dir*Along+FVector(0,0,454));}}
 Text(W,R,S.Pad+FVector(0,0,468),S.Face+FRotator(0,90,0),R.Name+ (Index?TEXT(" / FURI"):TEXT(" / ZERMATT")),44.f);
 const FVector Marker=S.Pad+FVector(0,0,132);auto* P=Piece(W,R,Cube,Marker,S.Face,FVector(.9,.12,.7),Red,false);if(!P)return false;P->Tags.Add(TEXT("EBM_ZERMATT_GONDOLA_MAP"));P->Tags.Add(Index?TEXT("EBM_ZERMATT_ME1_FURI"):TEXT("EBM_ZERMATT_ME1_BASE"));if(auto* M=P->FindComponentByClass<UStaticMeshComponent>()){M->SetCollisionEnabled(ECollisionEnabled::QueryOnly);M->SetCollisionResponseToAllChannels(ECR_Ignore);M->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);}S.Prompt=P;
 Text(W,R,Marker+Side*12.,S.Face+FRotator(0,90,0),TEXT("E  BOARD"),16.f);
 // Verify flat deck and a standing capsule on the actual exit pad. Ramp requires a physical walk test.
 FHitResult H;const bool Floor=W.LineTraceSingleByProfile(H,S.Pad+FVector(0,0,70),S.Pad-FVector(0,0,80),TEXT("Pawn"),FCollisionQueryParams(SCENE_QUERY_STAT(EBMGondolaPlatform),true))&&H.GetActor()&&H.GetActor()->ActorHasTag(TEXT("EBM_ZERMATT_GONDOLA_CIVIL"))&&FMath::Abs(H.ImpactPoint.Z-S.Pad.Z)<5.;
 const bool Clear=Floor&&!W.OverlapBlockingTestByProfile(S.Pad+FVector(0,0,103),FQuat::Identity,TEXT("Pawn"),FCollisionShape::MakeCapsule(40,89),FCollisionQueryParams(SCENE_QUERY_STAT(EBMGondolaPlatform),true));
 UE_LOG(LogTemp,Display,TEXT("EBM_GONDOLA_STATION %s %d floor=%d clear=%d ramp_m=%.2f grade=%.3f"),*R.Key,Index,Floor?1:0,Clear?1:0,RampDelta.Size()/100.,FMath::Abs(RampDelta.Z)/RampDelta.Size2D());
 return Clear;
}
FTransform Sample(const FRun& R,double D)
{
 D=FMath::Clamp(D,0.,R.Length);int I=1;while(I<R.Samples.Num()-1&&R.Samples[I].D<D)I++;
 const auto& A=R.Samples[I-1];const auto& B=R.Samples[I];const double U=(D-A.D)/FMath::Max(1.,B.D-A.D);
 return FTransform((B.Floor-A.Floor).GetSafeNormal2D().Rotation(),FMath::Lerp(A.Floor,B.Floor,U));
}
bool Cabin(UWorld& W,FRun& R)
{
 const FString Prefix=TEXT("/Game/Generated/ZermattNative/GondolaMEStatic/MatterhornExpressEB2_static/StaticMeshes/ME_");
 const TCHAR* Names[]={TEXT("Floor"),TEXT("Frame"),TEXT("PanoramicGlass"),TEXT("Roof"),TEXT("Seats_L"),TEXT("Seats_R"),TEXT("Carrier"),TEXT("Door_L"),TEXT("Door_R")};
 TArray<UStaticMesh*> Meshes;for(auto* Name:Names){const FString P=Prefix+Name+TEXT(".ME_")+Name;auto* M=LoadObject<UStaticMesh>(nullptr,*P);if(!M)return false;Meshes.Add(M);}
 auto* A=W.SpawnActor<AActor>();if(!A)return false;R.Created.Add(A);R.Cabin=A;auto* Root=NewObject<USceneComponent>(A,NAME_None,RF_Transient);A->SetRootComponent(Root);A->AddInstanceComponent(Root);Root->RegisterComponent();A->SetActorTransform(Sample(R,0.));
 for(int I=0;I<Meshes.Num();++I){auto* C=NewObject<UStaticMeshComponent>(A,NAME_None,RF_Transient);A->AddInstanceComponent(C);C->SetupAttachment(Root);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Meshes[I]);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetGenerateOverlapEvents(false);C->RegisterComponent();if(I==7)R.L=C;if(I==8)R.R=C;}
 if(R.L.IsValid())R.L->SetRelativeLocation(FVector(-67,9,0));if(R.R.IsValid())R.R->SetRelativeLocation(FVector(67,9,0));return true;
}
}
bool InstallGondolas(UWorld& W)
{
 if(W.GetNetMode()!=NM_Standalone||!W.GetPackage()->GetName().Contains(TEXT("/WoodlandScenery/"))||Owner.Get()==&W)return false;
 Runs.Reset();Owner=&W;Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));Basic=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));if(!Cube||!Cylinder||!Basic)return false;
 FString Raw;if(!FFileHelper::LoadFileToString(Raw,*FPaths::Combine(FPaths::ProjectDir(),TEXT("ResortArtStage/GondolaNativeProfiles.json"))))return false;
 TSharedPtr<FJsonObject> Root;if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Raw),Root)||!Root.IsValid())return false;
 for(const auto& V:Root->GetArrayField(TEXT("routes"))){
 const auto J=V->AsObject();if(J->GetStringField(TEXT("key"))!=TEXT("ME1"))continue;
 auto R=MakeUnique<FRun>();R->Key=TEXT("ME1");R->Name=TEXT("MATTERHORN EXPRESS");R->Length=J->GetNumberField(TEXT("length_cm"));const auto& S=J->GetArrayField(TEXT("samples"));
 for(const auto& Row:S){auto A=Row->AsObject();R->Samples.Add({A->GetNumberField(TEXT("distance_cm")),FVector(A->GetNumberField(TEXT("x_cm")),A->GetNumberField(TEXT("y_cm")),A->GetNumberField(TEXT("floor_cm")))});}
 if(R->Samples.Num()<2)return false;
 bool OK=Station(W,*R,0)&&Station(W,*R,1)&&Cabin(W,*R);
 if(!OK){for(auto& A:R->Created)if(A.IsValid())A->Destroy();return false;}
 const FLinearColor Steel(.23f,.27f,.30f),Cable(.06f,.07f,.09f);
 for(const auto& VSupport:J->GetArrayField(TEXT("supports"))){const auto P=VSupport->AsObject();const FVector GroundP(P->GetNumberField(TEXT("x_cm")),P->GetNumberField(TEXT("y_cm")),P->GetNumberField(TEXT("ground_cm")));FVector Top=GroundP;Top.Z=P->GetNumberField(TEXT("grip_cm"));if(P->GetBoolField(TEXT("station")))continue;const double H=Top.Z-GroundP.Z;if(H<=0.||H>4500.){for(auto& A:R->Created)if(A.IsValid())A->Destroy();return false;}Piece(W,*R,Cylinder,(GroundP+Top)*.5,FRotator::ZeroRotator,FVector(.8,.8,H/100.),Steel);const FVector Side=Sample(*R,P->GetNumberField(TEXT("distance_cm"))).GetRotation().RotateVector(FVector(0,1,0));Beam(W,*R,Top-Side*140.,Top+Side*140.,28.,Steel);}
 for(int I=1;I<R->Samples.Num();++I)Beam(W,*R,R->Samples[I-1].Floor+FVector(0,0,381),R->Samples[I].Floor+FVector(0,0,381),6.,Cable);
 UE_LOG(LogTemp,Display,TEXT("EBM_GONDOLA_READY route=%s length_m=%.2f samples=%d stations=2 service integration pending test"),*R->Key,R->Length/100.,R->Samples.Num());Runs.Add(MoveTemp(R));return true;
 }return false;
}
AActor* GondolaPrompt(AEBMController& PC)
{
 if(Owner.Get()!=PC.GetWorld()||!PC.GetPawn())return nullptr;
 for(auto& R:Runs)for(const auto& S:R->Stops)if(S.Prompt.IsValid()&&FVector::Dist(PC.GetPawn()->GetActorLocation(),S.Pad+FVector(0,0,90))<380.)return S.Prompt.Get();
 return nullptr;
}
bool UseGondola(AEBMController& PC)
{
 if(Owner.Get()!=PC.GetWorld())return false;
 auto* H=Cast<AEBMCharacter>(PC.GetPawn());if(!H)return false;
 for(auto& RP:Runs){auto& R=*RP;if(R.Hero.Get()==H){H->Notify(TEXT("Please remain seated until arrival"));return true;}for(int I=0;I<2;++I){
 if(FVector::Dist(H->GetActorLocation(),R.Stops[I].Pad+FVector(0,0,90))>380.)continue;
 if(R.Moving||R.At!=I){H->Notify(TEXT("Cabin on the way. Please wait."));if(!R.Moving){R.Dest=I;R.Elapsed=0.;R.Moving=true;}return true;}
 if(!R.Cabin.IsValid()||!H->GetCharacterMovement()||H->RoofPhase!=AEBMCharacter::ERoofPhase::None||!UEBMCoilAnim::Find(*H))return true;
 if(!UEBMCoilAnim::Find(*H)->Seat(*H,false,R.WasVisible,R.Seated)){H->Notify(TEXT("Seat unavailable"));return true;}
 R.Hero=H;R.WasCollision=H->GetActorEnableCollision();R.Previous=H->GetCharacterMovement()->MovementMode;
 PC.CancelMiniMapTravel();PC.StretchOwner.Reset();PC.StretchFlightOwner.Reset();PC.bShowStretchMarker=false;H->bCharging=false;H->Charge=0;H->EndGrapple();H->GetCharacterMovement()->StopMovementImmediately();H->GetCharacterMovement()->DisableMovement();H->SetBase(static_cast<UPrimitiveComponent*>(nullptr));H->SetActorEnableCollision(false);
 R.HeroLocal=FTransform(FRotator::ZeroRotator,FVector(-83.,24.5,92.1));H->SetActorTransform(R.HeroLocal*R.Cabin->GetActorTransform(),false,nullptr,ETeleportType::TeleportPhysics);H->AttachToActor(R.Cabin.Get(),FAttachmentTransformRules::KeepWorldTransform);
 R.Dest=1-I;R.Elapsed=0.;R.Moving=true;H->Notify(TEXT("Matterhorn Express - enjoy the ride"));UE_LOG(LogTemp,Display,TEXT("EBM_GONDOLA_BOARD at=%d dest=%d seated=%d"),I,R.Dest,R.Seated.IsValid()?1:0);return true;
 }}return false;
}
bool TickGondola(AEBMController& PC,float Dt)
{
 if(Owner.Get()!=PC.GetWorld())return false;bool Riding=false;
 for(auto& RP:Runs){auto& R=*RP;if(!R.Cabin.IsValid())continue;
 if(R.Moving){
 const double Speed=FParse::Param(FCommandLine::Get(),TEXT("EBMZermattGondolaFast20"))?20.:1.;R.Elapsed+=Dt*Speed;
 const double Travel=R.Seconds,Move=FMath::Clamp(R.Elapsed-1.6,0.,Travel);
 double U=Move/Travel;const double Ramp=12./Travel;const double Area=1.-Ramp;
 U=U<Ramp?U*U/(2.*Ramp*Area):U>1.-Ramp?1.-FMath::Square(1.-U)/(2.*Ramp*Area):(U-.5*Ramp)/Area;
 const double Phase=R.At==0?U:1.-U;R.Cabin->SetActorTransform(Sample(R,Phase*R.Length));
 const double Door=R.Elapsed<1.6?1.-R.Elapsed/1.6:R.Elapsed>Travel+1.6?FMath::Clamp((R.Elapsed-Travel-1.6)/1.6,0.,1.):0.;
 if(R.L.IsValid())R.L->SetRelativeLocation(FVector(-67.*Door,9.*Door,0));if(R.R.IsValid())R.R->SetRelativeLocation(FVector(67.*Door,9.*Door,0));
 if(R.Elapsed>=Travel+3.2){
 if(auto* H=R.Hero.Get()){Riding=true;const FVector Exit=R.Stops[R.Dest].Pad+FVector(0,0,H->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+5.);
 FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMGondolaExit),true,H);if(PC.GetWorld()->OverlapBlockingTestByProfile(Exit,FQuat::Identity,TEXT("Pawn"),FCollisionShape::MakeCapsule(H->GetCapsuleComponent()->GetScaledCapsuleRadius(),H->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-.5),Q)){H->Notify(TEXT("Arrival platform blocked"));continue;}
 H->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);H->SetActorLocation(Exit,false,nullptr,ETeleportType::TeleportPhysics);H->SetActorEnableCollision(R.WasCollision);H->GetMesh()->SetVisibility(R.WasVisible,false);if(auto* SM=R.Seated.Get())SM->DestroyComponent();R.Seated.Reset();H->GetCharacterMovement()->SetMovementMode(MOVE_Walking);H->Notify(TEXT("Arrived - enjoy Zermatt"));UE_LOG(LogTemp,Display,TEXT("EBM_GONDOLA_ARRIVE stop=%d same_pawn=%d"),R.Dest,PC.GetPawn()==H?1:0);R.Hero.Reset();}
 R.At=R.Dest;R.Moving=false;
 }}
 Riding|=R.Hero.Get()==PC.GetPawn();
 }return Riding;
}
void BeginGondolaSmoke(UWorld& W)
{
 auto* PC=Cast<AEBMController>(W.GetFirstPlayerController());auto* H=PC?Cast<AEBMCharacter>(PC->GetPawn()):nullptr;
 if(!H||Runs.IsEmpty()||!PC){UE_LOG(LogTemp,Error,TEXT("EBM_GONDOLA_SMOKE no stations"));FPlatformMisc::RequestExitWithStatus(false,90);return;}
 if(H->bHeroPalettePicker&&!H->ApplyHeroPalette(0,false)){FPlatformMisc::RequestExitWithStatus(false,91);return;}
 auto& R=*Runs[0];H->SetActorLocation(R.Stops[0].Pad+FVector(0,0,H->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+5),false,nullptr,ETeleportType::TeleportPhysics);H->GetCharacterMovement()->SetMovementMode(MOVE_Walking);H->GetCharacterMovement()->StopMovementImmediately();
 const int Cash=H->Money;const auto Inv=H->Inventory;auto Pending=MakeShared<FTimerHandle>();auto Started=MakeShared<bool>(false);const double Time=W.GetTimeSeconds();
 W.GetTimerManager().SetTimer(*Pending,FTimerDelegate::CreateLambda([&W,PC,H,Pending,Started,Cash,Inv,Time](){
  if(Runs.IsEmpty()){FPlatformMisc::RequestExitWithStatus(false,92);return;}auto& R=*Runs[0];
  if(!*Started){PC->BuildingInteractPressed();*Started=true;if(R.Hero.Get()!=H||!R.Seated.IsValid()){UE_LOG(LogTemp,Error,TEXT("EBM_GONDOLA_SMOKE board failed"));FPlatformMisc::RequestExitWithStatus(false,93);}return;}
  if(!R.Moving){const bool Good=R.At==1&&PC->GetPawn()==H&&H->Money==Cash&&H->Inventory.OrderIndependentCompareEqual(Inv)&&H->GetActorEnableCollision()&&H->GetMesh()->IsVisible()&&FVector::Dist2D(H->GetActorLocation(),R.Stops[1].Pad)<300.;UE_LOG(LogTemp,Display,TEXT("EBM_GONDOLA_SMOKE pass=%d stop=%d same_pawn=%d money=%d"),Good?1:0,R.At,PC->GetPawn()==H?1:0,H->Money);W.GetTimerManager().ClearTimer(*Pending);FPlatformMisc::RequestExitWithStatus(false,Good?0:94);return;}
  if(W.GetTimeSeconds()-Time>40.){UE_LOG(LogTemp,Error,TEXT("EBM_GONDOLA_SMOKE timed out"));FPlatformMisc::RequestExitWithStatus(false,95);}
 }),.4f,true);
}
}
