#include "EBMZermattEdgeWitness.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"

namespace EBMZermattEdgeWitness {
namespace {
using JObject=TSharedPtr<FJsonObject>;
TSharedPtr<FJsonValue> Val(double X){return MakeShared<FJsonValueNumber>(X);}
TArray<TSharedPtr<FJsonValue>> V(const FVector& P){return {Val(P.X),Val(P.Y),Val(P.Z)};}
TArray<TSharedPtr<FJsonValue>> Tags(const AActor& A){
 TArray<TSharedPtr<FJsonValue>> Out;for(const FName& T:A.Tags)Out.Add(MakeShared<FJsonValueString>(T.ToString()));return Out;
}
bool AlpineGround(const AActor& A){return A.ActorHasTag(TEXT("EBM_ZERMATT_STATIC_TERRAIN"));}
bool DonorGround(const AActor& A){
 if(AlpineGround(A))return false;
 if(A.ActorHasTag(TEXT("EBM_TERRAIN_TILE"))||A.ActorHasTag(TEXT("EBM_EAST_Terrain"))||A.ActorHasTag(TEXT("EBM_SOUTHLINK_VERGE"))||A.ActorHasTag(TEXT("EBM_MERIDIAN_GROUND")))return true;
 const FString Label=A.GetActorNameOrLabel();
 return Label.Contains(TEXT("Terrain"))||Label.Contains(TEXT("Landscape"));
}
bool Protected(const AActor& A){
 if(AlpineGround(A))return false;
 for(const FName& Tag:A.Tags){
  const FString S=Tag.ToString();
  if(S.StartsWith(TEXT("EBM_ZERMATT_"))||S.StartsWith(TEXT("EBM_MERIDIAN_"))||S.Contains(TEXT("RAIL"))||S.Contains(TEXT("GONDOLA")))return true;
 }
 return false;
}
JObject ActorRecord(const AActor& A){
 auto O=MakeShared<FJsonObject>();O->SetStringField(TEXT("name"),A.GetName());O->SetStringField(TEXT("label"),A.GetActorNameOrLabel());
 O->SetStringField(TEXT("class"),A.GetClass()->GetName());O->SetArrayField(TEXT("tags"),Tags(A));
 FVector P,S;A.GetActorBounds(false,P,S);O->SetArrayField(TEXT("bounds_center_cm"),V(P));O->SetArrayField(TEXT("bounds_extents_cm"),V(S));
 O->SetArrayField(TEXT("actor_location_cm"),V(A.GetActorLocation()));O->SetArrayField(TEXT("actor_scale"),V(A.GetActorScale3D()));
 O->SetArrayField(TEXT("actor_rotation_degrees"),V(A.GetActorRotation().Euler()));
 if(const auto* C=A.FindComponentByClass<UStaticMeshComponent>()){
  if(const auto* M=C->GetStaticMesh())O->SetStringField(TEXT("mesh"),M->GetPathName());
  O->SetStringField(TEXT("collision_profile"),C->GetCollisionProfileName().ToString());
  O->SetNumberField(TEXT("collision_enabled"),int32(C->GetCollisionEnabled()));
  O->SetArrayField(TEXT("component_location_cm"),V(C->GetComponentLocation()));
  O->SetArrayField(TEXT("component_scale"),V(C->GetComponentScale()));
  O->SetArrayField(TEXT("component_rotation_degrees"),V(C->GetComponentRotation().Euler()));
 }
 return O;
}
TSharedPtr<FJsonValue> Trace(UWorld& W,const FVector& A,const FVector& B,const FCollisionQueryParams& Q,bool Pawn){
 FHitResult H;const bool Hit=Pawn?W.LineTraceSingleByProfile(H,A,B,TEXT("Pawn"),Q):W.LineTraceSingleByChannel(H,A,B,ECC_Visibility,Q);
 if(!Hit||!H.GetActor()||H.bStartPenetrating)return MakeShared<FJsonValueNull>();
 auto O=ActorRecord(*H.GetActor());O->SetArrayField(TEXT("point_cm"),V(H.ImpactPoint));O->SetArrayField(TEXT("normal"),V(H.ImpactNormal));
 if(H.GetComponent())O->SetStringField(TEXT("hit_component"),H.GetComponent()->GetName());
 return MakeShared<FJsonValueObject>(O);
}
}
bool Capture(UWorld& W){
#if UE_BUILD_SHIPPING
 return false;
#else
 if(W.GetNetMode()!=NM_Standalone||!W.GetPackage()->GetName().Contains(TEXT("/WoodlandScenery/"))||
    !FParse::Param(FCommandLine::Get(),TEXT("EBMZermattEdgeSurvey")))return false;
 const FString Folder=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("ZermattEdgeSurvey"));
 const FString In=FPaths::Combine(Folder,TEXT("request.json")),Out=FPaths::Combine(Folder,TEXT("runtime.json"));
 if(IFileManager::Get().FileExists(*Out))return false;
 FString Raw;if(!FFileHelper::LoadFileToString(Raw,*In))return false;
 JObject Req;auto Reader=TJsonReaderFactory<>::Create(Raw);
 if(!FJsonSerializer::Deserialize(Reader,Req)||!Req.IsValid()||
    Req->GetStringField(TEXT("mode"))!=TEXT("read_only_native_witness"))return false;
 FString Source;if(Req->TryGetStringField(TEXT("expected_world_package"),Source)&&Source!=W.GetPackage()->GetName())return false;
 const auto& Probes=Req->GetArrayField(TEXT("probes"));if(Probes.Num()<1||Probes.Num()>10000)return false;
 TArray<TSharedPtr<FJsonValue>> Terrain,ProtectedActors,Results;
 FCollisionQueryParams All(SCENE_QUERY_STAT(EBMZermattEdgeAny),true),New(SCENE_QUERY_STAT(EBMZermattEdgeNew),true),Old(SCENE_QUERY_STAT(EBMZermattEdgeOld),true);
 int32 Count=0,NewCount=0;
 for(TActorIterator<AActor> It(&W);It;++It){
  AActor* A=*It;++Count;const bool N=AlpineGround(*A),D=DonorGround(*A);
  if(N){++NewCount;Terrain.Add(MakeShared<FJsonValueObject>(ActorRecord(*A)));}else New.AddIgnoredActor(A);
  if(D)Terrain.Add(MakeShared<FJsonValueObject>(ActorRecord(*A)));else Old.AddIgnoredActor(A);
  if(Protected(*A))ProtectedActors.Add(MakeShared<FJsonValueObject>(ActorRecord(*A)));
  if(A->IsA<APawn>())All.AddIgnoredActor(A);
 }
 double Expected=55.;Req->TryGetNumberField(TEXT("expected_alpine_tile_count"),Expected);if((Expected!=55.&&Expected!=15.)||NewCount!=int32(Expected)){UE_LOG(LogTemp,Warning,TEXT("EBM_ZERMATT_EDGE_WITNESS expected %d active terrain tiles, got %d; capture not usable"),int32(Expected),NewCount);return false;}
 for(const auto& V0:Probes){
  auto P=V0->AsObject();if(!P.IsValid())return false;
  const double X=P->GetNumberField(TEXT("x_cm")),Y=P->GetNumberField(TEXT("y_cm"));
  if(!FMath::IsFinite(X)||!FMath::IsFinite(Y)||FMath::Abs(X)>2000000.||FMath::Abs(Y)>2000000.)return false;
  const FVector A(X,Y,380000.),B(X,Y,-150000.);auto O=MakeShared<FJsonObject>();
  O->SetStringField(TEXT("station"),P->GetStringField(TEXT("station")));O->SetNumberField(TEXT("offset_cm"),P->GetNumberField(TEXT("offset_cm")));
  O->SetNumberField(TEXT("x_cm"),X);O->SetNumberField(TEXT("y_cm"),Y);
  O->SetField(TEXT("all_pawn"),Trace(W,A,B,All,true));O->SetField(TEXT("all_visibility"),Trace(W,A,B,All,false));
  O->SetField(TEXT("alpine_pawn"),Trace(W,A,B,New,true));O->SetField(TEXT("alpine_visibility"),Trace(W,A,B,New,false));
  O->SetField(TEXT("donor_pawn"),Trace(W,A,B,Old,true));O->SetField(TEXT("donor_visibility"),Trace(W,A,B,Old,false));
  Results.Add(MakeShared<FJsonValueObject>(O));
 }
 auto R=MakeShared<FJsonObject>();R->SetNumberField(TEXT("schema"),1);R->SetStringField(TEXT("source"),W.GetPackage()->GetName());
 R->SetStringField(TEXT("status"),TEXT("read-only native collision witness, no placement or clearance approval"));
 R->SetNumberField(TEXT("actors"),Count);R->SetNumberField(TEXT("alpine_tiles"),NewCount);R->SetArrayField(TEXT("terrain"),Terrain);
 R->SetArrayField(TEXT("protected_actor_bounds"),ProtectedActors);R->SetArrayField(TEXT("samples"),Results);
 if(const auto* PC=W.GetFirstPlayerController())if(const auto* P=PC->GetPawn())R->SetArrayField(TEXT("same_pawn_position_cm"),V(P->GetActorLocation()));
 FString Json;auto Writer=TJsonWriterFactory<>::Create(&Json);if(!FJsonSerializer::Serialize(R.ToSharedRef(),Writer))return false;
 if(!FFileHelper::SaveStringToFile(Json,*Out,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))return false;
 UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_EDGE_WITNESS recorded %d station probes, %d original terrain tiles; no edit"),Results.Num(),NewCount);return true;
#endif
}
}

