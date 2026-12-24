#include "EBMZermattGondolas.h"
#include "EBMWorld.h"
#include "EBMCoilAnim.h"
#include "Engine/World.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/HUD.h"
#include "UnrealClient.h"
#include "CoreGlobals.h"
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
struct FStop{FVector Cabin,Pad,Entry,Approach;FRotator Face;TWeakObjectPtr<AActor> Prompt;};
struct FRun{
 FString Key,Name,From,To;TArray<FSample> Samples;FStop Stops[2];double Length=0.,Seconds=270.,Elapsed=0.,Door=1.;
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
 S.Approach=Approach;const FVector RampDelta=S.Entry-Approach;const FRotator RampFace=RampDelta.Rotation();const FVector Normal=RampFace.RotateVector(FVector::UpVector);
 if(!Piece(W,R,Cube,(S.Entry+Approach)*.5-Normal*30.,RampFace,FVector(RampDelta.Size()/100.,2.6,.60),Deck,true))return false;
 for(double Along:{-520.,520.})for(double Cross:{-200.,200.}){
   const FVector Foot=S.Pad+Dir*Along+Side*Cross;FHitResult G;FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMGondolaPiers),true);for(auto& A:R.Created)if(A.IsValid())Q.AddIgnoredActor(A.Get());if(!W.LineTraceSingleByProfile(G,Foot+FVector(0,0,100.),Foot-FVector(0,0,2000.),TEXT("Pawn"),Q)||!G.GetActor()||!G.GetActor()->ActorHasTag(TEXT("EBM_ZERMATT_STATIC_TERRAIN")))return false;
   const double H=Foot.Z-G.ImpactPoint.Z;if(H>20.)Piece(W,R,Cube,(Foot+G.ImpactPoint)*.5,FRotator::ZeroRotator,FVector(.65,.65,H/100.),Metal);
   Beam(W,R,Foot,Foot+FVector(0,0,520),24.,Metal);
 }
 Piece(W,R,Cube,Roof,S.Face,FVector(12.4,5.4,.35),Metal);
 Piece(W,R,Cube,Roof+FVector(0,0,20),S.Face,FVector(12.45,5.45,.12),Red);
 for(double Along:{-430.,0.,430.}){auto* A=W.SpawnActor<AActor>(S.Pad+Dir*Along+FVector(0,0,454),FRotator::ZeroRotator);if(A){R.Created.Add(A);auto* L=NewObject<UPointLightComponent>(A,NAME_None,RF_Transient);A->SetRootComponent(L);A->AddInstanceComponent(L);L->SetIntensity(1800);L->SetAttenuationRadius(800);L->SetCastShadows(false);L->RegisterComponent();A->SetActorLocation(S.Pad+Dir*Along+FVector(0,0,454));}}
 Text(W,R,S.Pad+FVector(0,0,468),S.Face+FRotator(0,90,0),R.Name+TEXT(" / ")+(Index?R.To:R.From),44.f);
 const FVector Marker=S.Pad+FVector(0,0,132);auto* P=Piece(W,R,Cube,Marker,S.Face,FVector(.9,.12,.7),Red,false);if(!P)return false;P->Tags.Add(TEXT("EBM_ZERMATT_GONDOLA_MAP"));P->Tags.Add(R.Key==TEXT("ME1")?(Index?TEXT("EBM_ZERMATT_ME1_FURI"):TEXT("EBM_ZERMATT_ME1_BASE")):(Index?TEXT("EBM_ZERMATT_Q_RIFFELBERG"):TEXT("EBM_ZERMATT_Q_FURI")));if(auto* M=P->FindComponentByClass<UStaticMeshComponent>()){M->SetCollisionEnabled(ECollisionEnabled::QueryOnly);M->SetCollisionResponseToAllChannels(ECR_Ignore);M->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);}S.Prompt=P;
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
 const bool Q=R.Key==TEXT("Q");const FString RootName=Q?TEXT("Q_"):TEXT("ME_");
 const FString Prefix=Q?TEXT("/Game/Generated/ZermattNative/GondolaQStatic/RiffelbergQ_lettered_static/StaticMeshes/"):TEXT("/Game/Generated/ZermattNative/GondolaMEStatic/MatterhornExpressEB2_static/StaticMeshes/");
 const TCHAR* Names[]={TEXT("Floor"),TEXT("Frame"),TEXT("PanoramicGlass"),TEXT("Roof"),TEXT("Seats_L"),TEXT("Seats_R"),TEXT("Carrier"),TEXT("Door_L"),TEXT("Door_R"),TEXT("Name_Fixed_End_PositiveX"),TEXT("Name_Fixed_End_NegativeX")};
 TArray<UStaticMesh*> Meshes;for(int I=0;I<(Q?11:9);++I){const FString N=RootName+Names[I];const FString P=Prefix+N+TEXT(".")+N;auto* M=LoadObject<UStaticMesh>(nullptr,*P);if(!M)return false;Meshes.Add(M);}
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
 bool Any=false;for(const TCHAR* Wanted:{TEXT("ME1"),TEXT("Q")})for(const auto& V:Root->GetArrayField(TEXT("routes"))){
 const auto J=V->AsObject();if(J->GetStringField(TEXT("key"))!=Wanted)continue;
 auto R=MakeUnique<FRun>();R->Key=Wanted;const bool IsQ=R->Key==TEXT("Q");R->Name=IsQ?TEXT("RIFFELBERG EXPRESS"):TEXT("MATTERHORN EXPRESS");R->From=IsQ?TEXT("FURI"):TEXT("ZERMATT");R->To=IsQ?TEXT("RIFFELBERG"):TEXT("FURI");R->Seconds=IsQ?450.:270.;R->Length=J->GetNumberField(TEXT("length_cm"));const auto& S=J->GetArrayField(TEXT("samples"));
 for(const auto& Row:S){auto A=Row->AsObject();R->Samples.Add({A->GetNumberField(TEXT("distance_cm")),FVector(A->GetNumberField(TEXT("x_cm")),A->GetNumberField(TEXT("y_cm")),A->GetNumberField(TEXT("floor_cm")))});}
 if(R->Samples.Num()<2)return false;
 bool OK=Station(W,*R,0)&&Station(W,*R,1)&&Cabin(W,*R);
 if(!OK){for(auto& A:R->Created)if(A.IsValid())A->Destroy();UE_LOG(LogTemp,Warning,TEXT("EBM_GONDOLA_ROUTE_REJECT %s"),*R->Key);continue;}
 const FLinearColor Steel(.23f,.27f,.30f),Cable(.06f,.07f,.09f);
 for(const auto& VSupport:J->GetArrayField(TEXT("supports"))){const auto P=VSupport->AsObject();const FVector GroundP(P->GetNumberField(TEXT("x_cm")),P->GetNumberField(TEXT("y_cm")),P->GetNumberField(TEXT("ground_cm")));FVector Top=GroundP;Top.Z=P->GetNumberField(TEXT("grip_cm"));if(P->GetBoolField(TEXT("station")))continue;const double H=Top.Z-GroundP.Z;if(H<=0.||H>4500.){for(auto& A:R->Created)if(A.IsValid())A->Destroy();return false;}Piece(W,*R,Cylinder,(GroundP+Top)*.5,FRotator::ZeroRotator,FVector(.8,.8,H/100.),Steel);const FVector Side=Sample(*R,P->GetNumberField(TEXT("distance_cm"))).GetRotation().RotateVector(FVector(0,1,0));Beam(W,*R,Top-Side*140.,Top+Side*140.,28.,Steel);}
 for(int I=1;I<R->Samples.Num();++I)Beam(W,*R,R->Samples[I-1].Floor+FVector(0,0,381),R->Samples[I].Floor+FVector(0,0,381),6.,Cable);
 UE_LOG(LogTemp,Display,TEXT("EBM_GONDOLA_READY route=%s length_m=%.2f samples=%d stations=2 service integration pending test"),*R->Key,R->Length/100.,R->Samples.Num());Runs.Add(MoveTemp(R));Any=true;
 }return Any;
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
 R.Dest=1-I;R.Elapsed=0.;R.Moving=true;H->Notify(R.Name+TEXT(" - enjoy the ride"));UE_LOG(LogTemp,Display,TEXT("EBM_GONDOLA_BOARD at=%d dest=%d seated=%d"),I,R.Dest,R.Seated.IsValid()?1:0);return true;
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
 H->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);H->SetActorLocation(Exit,false,nullptr,ETeleportType::TeleportPhysics);H->SetActorEnableCollision(R.WasCollision);H->GetMesh()->SetVisibility(R.WasVisible,false);if(auto* SM=R.Seated.Get())SM->DestroyComponent();R.Seated.Reset();H->GetCharacterMovement()->SetMovementMode(MOVE_Walking);H->Notify(FString(TEXT("Arrived - "))+(R.Dest?R.To:R.From));UE_LOG(LogTemp,Display,TEXT("EBM_GONDOLA_ARRIVE stop=%d same_pawn=%d"),R.Dest,PC.GetPawn()==H?1:0);R.Hero.Reset();}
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
 const FString Wanted=FParse::Param(FCommandLine::Get(),TEXT("EBMZermattGondolaQSmoke"))?TEXT("Q"):TEXT("ME1");int Index=INDEX_NONE;for(int I=0;I<Runs.Num();++I)if(Runs[I]->Key==Wanted){Index=I;break;}if(Index==INDEX_NONE){UE_LOG(LogTemp,Error,TEXT("EBM_GONDOLA_SMOKE requested route not placed"));FPlatformMisc::RequestExitWithStatus(false,96);return;}auto& R=*Runs[Index];H->SetActorLocation(R.Stops[0].Pad+FVector(0,0,H->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+5),false,nullptr,ETeleportType::TeleportPhysics);H->GetCharacterMovement()->SetMovementMode(MOVE_Walking);H->GetCharacterMovement()->StopMovementImmediately();
 const int Cash=H->Money;const auto Inv=H->Inventory;auto Pending=MakeShared<FTimerHandle>();auto Started=MakeShared<bool>(false);const double Time=W.GetTimeSeconds();
 W.GetTimerManager().SetTimer(*Pending,FTimerDelegate::CreateLambda([&W,PC,H,Pending,Started,Cash,Inv,Time,Index](){
  if(!Runs.IsValidIndex(Index)){FPlatformMisc::RequestExitWithStatus(false,92);return;}auto& R=*Runs[Index];
  if(!*Started){PC->BuildingInteractPressed();*Started=true;if(R.Hero.Get()!=H||!R.Seated.IsValid()){UE_LOG(LogTemp,Error,TEXT("EBM_GONDOLA_SMOKE board failed"));FPlatformMisc::RequestExitWithStatus(false,93);}return;}
  if(!R.Moving){const bool Good=R.At==1&&PC->GetPawn()==H&&H->Money==Cash&&H->Inventory.OrderIndependentCompareEqual(Inv)&&H->GetActorEnableCollision()&&H->GetMesh()->IsVisible()&&FVector::Dist2D(H->GetActorLocation(),R.Stops[1].Pad)<300.;UE_LOG(LogTemp,Display,TEXT("EBM_GONDOLA_SMOKE pass=%d stop=%d same_pawn=%d money=%d"),Good?1:0,R.At,PC->GetPawn()==H?1:0,H->Money);W.GetTimerManager().ClearTimer(*Pending);FPlatformMisc::RequestExitWithStatus(false,Good?0:94);return;}
  if(W.GetTimeSeconds()-Time>40.){UE_LOG(LogTemp,Error,TEXT("EBM_GONDOLA_SMOKE timed out"));FPlatformMisc::RequestExitWithStatus(false,95);}
 }),.4f,true);
}
void BeginGondolaConnectionSmoke(UWorld& W)
{
 auto* PC=Cast<AEBMController>(W.GetFirstPlayerController());auto* H=PC?Cast<AEBMCharacter>(PC->GetPawn()):nullptr;
 FRun* ME=nullptr;FRun* Q=nullptr;for(auto& R:Runs){if(R->Key==TEXT("ME1"))ME=R.Get();if(R->Key==TEXT("Q"))Q=R.Get();}
 if(!H||!ME||!Q){UE_LOG(LogTemp,Error,TEXT("EBM_GONDOLA_CONNECT no routes"));FPlatformMisc::RequestExitWithStatus(false,102);return;}
 if(H->bHeroPalettePicker&&!H->ApplyHeroPalette(0,false)){FPlatformMisc::RequestExitWithStatus(false,103);return;}
 H->SetActorLocation(ME->Stops[0].Approach+FVector(0,0,H->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+4),false,nullptr,ETeleportType::TeleportPhysics);
 H->GetCharacterMovement()->SetMovementMode(MOVE_Walking);H->GetCharacterMovement()->StopMovementImmediately();
 const int Cash=H->Money;const auto Inv=H->Inventory;auto State=MakeShared<int32>(0);auto Handle=MakeShared<FTimerHandle>();auto LastChange=MakeShared<double>(W.GetTimeSeconds());auto Fail=[&W,Handle](int Error){W.GetTimerManager().ClearTimer(*Handle);FPlatformMisc::RequestExitWithStatus(false,Error);};
 W.GetTimerManager().SetTimer(*Handle,FTimerDelegate::CreateLambda([&W,PC,H,ME,Q,Cash,Inv,State,LastChange,Fail](){
    const int Stage=*State;const double Now=W.GetTimeSeconds();if(Now-*LastChange>90.){UE_LOG(LogTemp,Error,TEXT("EBM_GONDOLA_CONNECT timeout stage=%d position=%s"),Stage,*H->GetActorLocation().ToString());Fail(104);return;}
    const auto Next=[&](){++*State;*LastChange=Now;UE_LOG(LogTemp,Display,TEXT("EBM_GONDOLA_CONNECT stage=%d pos=%s"),*State,*H->GetActorLocation().ToString());};
    if(Stage==2||Stage==9){PC->BuildingInteractPressed();auto* R=Stage==2?ME:Q;if(R->Hero.Get()!=H){Fail(105);return;}Next();return;}
    if(Stage==3||Stage==10){auto* R=Stage==3?ME:Q;if(R->Moving)return;if(R->At!=1){Fail(106);return;}if(Stage==10){const bool Good=PC->GetPawn()==H&&H->GetActorEnableCollision()&&H->GetMesh()->IsVisible()&&H->Money==Cash&&H->Inventory.OrderIndependentCompareEqual(Inv);UE_LOG(LogTemp,Display,TEXT("EBM_GONDOLA_CONNECT pass=%d same pawn/wallet/inventory; both rides and walking transfer"),Good?1:0);Fail(Good?0:107);return;}Next();return;}
    FVector Goal;switch(Stage){case 0:Goal=ME->Stops[0].Entry;break;case 1:Goal=ME->Stops[0].Pad;break;case 4:Goal=ME->Stops[1].Entry;break;case 5:Goal=ME->Stops[1].Approach;break;case 6:Goal=Q->Stops[0].Approach;break;case 7:Goal=Q->Stops[0].Entry;break;case 8:Goal=Q->Stops[0].Pad;break;default:Fail(108);return;}
    const FVector Delta=Goal-H->GetActorLocation();if(Delta.Size2D()<60.){Next();return;}
    const FVector Dir=Delta.GetSafeNormal2D();PC->SetControlRotation(Dir.Rotation());H->AddMovementInput(Dir,1.f);
 }),1.f/60.f,true);
}

void PreviewGondolaPhotos(UWorld& W)
{
 auto* PC=W.GetFirstPlayerController();FRun* A=nullptr;FRun* B=nullptr;
 for(auto& R:Runs){if(R->Key==TEXT("ME1"))A=R.Get();if(R->Key==TEXT("Q"))B=R.Get();}
 if(!PC||!A||!B){UE_LOG(LogTemp,Error,TEXT("EBM_GONDOLA_PHOTO no real cabins"));FPlatformMisc::RequestExitWithStatus(false,110);return;}
 auto* Camera=W.SpawnActor<ACameraActor>();if(!Camera)return;
 auto* Comp=Camera->GetCameraComponent();Comp->SetFieldOfView(66.f);Comp->PostProcessBlendWeight=1.f;auto& PP=Comp->PostProcessSettings;PP.bOverride_AutoExposureMethod=true;PP.AutoExposureMethod=AEM_Manual;PP.bOverride_AutoExposureApplyPhysicalCameraExposure=true;PP.AutoExposureApplyPhysicalCameraExposure=false;PP.bOverride_AutoExposureBias=true;PP.AutoExposureBias=-10.f;
 const auto Aim=[PC,Camera](const FRun* R){const auto& S=R->Stops[0];const FVector Eye=S.Cabin+S.Face.RotateVector(FVector(-820.,-920.,530.)),Look=S.Cabin+FVector(0,0,165);Camera->SetActorLocationAndRotation(Eye,(Look-Eye).Rotation());PC->SetViewTarget(Camera);};
 Aim(A);PC->bShowMouseCursor=false;if(auto* HUD=PC->GetHUD())HUD->bShowHUD=false;const double Start=FPlatformTime::Seconds();const uint64 Frame=GFrameCounter;
 FTimerHandle One;W.GetTimerManager().SetTimer(One,FTimerDelegate::CreateLambda([&W,PC,Camera,B,Aim,Start,Frame](){
 PC->SetViewTarget(Camera);FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("ZermattMatterhornExpressNative.png")),false,false);
 const double Sec=FPlatformTime::Seconds()-Start;UE_LOG(LogTemp,Display,TEXT("EBM_GONDOLA_PHOTO_ME frames_per_sec=%.2f elapsed=%.2f"),double(GFrameCounter-Frame)/FMath::Max(0.1,Sec),Sec);
 FTimerHandle Move;W.GetTimerManager().SetTimer(Move,FTimerDelegate::CreateLambda([&W,PC,Camera,B,Aim](){
 Aim(B);FTimerHandle Two;W.GetTimerManager().SetTimer(Two,FTimerDelegate::CreateLambda([&W,PC,Camera](){
 PC->SetViewTarget(Camera);FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("ZermattRiffelbergExpressNative.png")),false,false);FTimerHandle Exit;W.GetTimerManager().SetTimer(Exit,FTimerDelegate::CreateLambda([](){FPlatformMisc::RequestExit(false);}),3.f,false);
 }),7.f,false);
 }),3.f,false);
 }),12.f,false);
}

}
