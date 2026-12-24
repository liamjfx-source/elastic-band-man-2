#include "EBMZermattGondolaSurvey.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
namespace EBMZermatt {
bool SurveyGondolaClearance(UWorld& W)
{
 if(W.GetNetMode()!=NM_Standalone||!W.GetPackage()->GetName().Contains(TEXT("/WoodlandScenery/")))return false;
 FString Source;if(!FFileHelper::LoadFileToString(Source,*FPaths::Combine(FPaths::ProjectDir(),TEXT("ValleySource/GondolaTerrainSurvey.json"))))return false;
 TSharedPtr<FJsonObject> Root;const auto Reader=TJsonReaderFactory<>::Create(Source);if(!FJsonSerializer::Deserialize(Reader,Root)||!Root.IsValid()||Root->GetStringField(TEXT("source_hash"))!=TEXT("ca881be45fa848ed4d3ea371f918a6f32252dc6fea77c72071747062fd194b25"))return false;
 const auto& Routes=Root->GetArrayField(TEXT("routes"));if(Routes.Num()!=10)return false;
 FCollisionQueryParams All(SCENE_QUERY_STAT(EBMGondolaObstruction),true),Ground(SCENE_QUERY_STAT(EBMGondolaGround),true);
 for(TActorIterator<AActor> It(&W);It;++It){if(!It->ActorHasTag(TEXT("EBM_ZERMATT_STATIC_TERRAIN")))Ground.AddIgnoredActor(*It);}
 FString CSV=TEXT("key,kind,chain_cm,x_cm,y_cm,expected_z_cm,terrain_z_cm,max_pawn_hit_z_cm,hit_actor,ground_match\n");
 int32 Total=0,Good=0,Obstructions=0,Stations=0;
 const auto Vec=[](const TArray<TSharedPtr<FJsonValue>>& A){return FVector(A[0]->AsNumber(),A[1]->AsNumber(),A[2]->AsNumber());};
 auto Probe=[&](const FString& Key,const TCHAR* Kind,double Chain,const FVector& P){
   FHitResult Floor,Hit;const FVector Above=P+FVector(0,0,50000),Below=P-FVector(0,0,15000);
   const bool G=W.LineTraceSingleByProfile(Floor,Above,Below,TEXT("Pawn"),Ground)&&Floor.GetActor()&&Floor.GetActor()->ActorHasTag(TEXT("EBM_ZERMATT_STATIC_TERRAIN"))&&FMath::Abs(Floor.ImpactPoint.Z-P.Z)<12.;
   const bool B=W.LineTraceSingleByProfile(Hit,Above,Below,TEXT("Pawn"),All);const double Higher=B?Hit.ImpactPoint.Z-P.Z:0.;
   const FString Actor=B?GetNameSafe(Hit.GetActor()):TEXT("NONE");Total++;Good+=G?1:0;Obstructions+=B&&Higher>20.?1:0;
   CSV+=FString::Printf(TEXT("%s,%s,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%s,%d\n"),*Key,Kind,Chain,P.X,P.Y,P.Z,G?Floor.ImpactPoint.Z:-1.e9,B?Hit.ImpactPoint.Z:-1.e9,*Actor,G?1:0);
 };
 for(const auto& V:Routes)
 {
  const auto R=V->AsObject();const FString Key=R->GetStringField(TEXT("key"));const auto& S=R->GetArrayField(TEXT("samples"));
  const int32 Start=Total,StartGood=Good,StartObs=Obstructions;
  for(int32 I=0;I<S.Num();++I)
  {
   const auto Row=S[I]->AsObject();const auto& Center=Row->GetArrayField(TEXT("world_center_cm"));if(Center.Num()!=3)return false;
   const FVector P=Vec(Center);
   const auto& A=S[I==S.Num()-1?I-1:I]->AsObject()->GetArrayField(TEXT("world_center_cm"));
   const auto& B=S[FMath::Min(S.Num()-1,I+1)]->AsObject()->GetArrayField(TEXT("world_center_cm"));
   const FVector Delta=Vec(B)-Vec(A);const FVector Side=FVector(-Delta.Y,Delta.X,0).GetSafeNormal();const double D=Row->GetNumberField(TEXT("distance_cm"));
   const auto& H=Row->GetArrayField(TEXT("cross_ground_cm"));if(H.Num()!=3)return false;
   for(int J=-1;J<=1;++J){FVector Q=P+Side*500.*J;Q.Z=H[J+1]->AsNumber();Probe(Key,TEXT("line"),D,Q);}
  }
  for(const auto& VEnd:R->GetArrayField(TEXT("endpoints"))){const auto E=VEnd->AsObject();Stations++;for(const auto& VPoint:E->GetArrayField(TEXT("ground_samples"))){if(!VPoint.IsValid()||VPoint->Type!=EJson::Array||VPoint->AsArray().Num()!=3)return false;Probe(Key,TEXT("station"),-1.,Vec(VPoint->AsArray()));}}
  UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_GONDOLA_SURVEY key=%s ground=%d/%d obstructions=%d (not operational)"),*Key,Good-StartGood,Total-Start,Obstructions-StartObs);
 }
 const bool Saved=FFileHelper::SaveStringToFile(CSV,*FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("ZermattGondolaNativeSurvey.csv")));
 UE_LOG(LogTemp,Display,TEXT("EBM_ZERMATT_GONDOLA_NATIVE_SURVEY probes=%d matched=%d station_pads=%d above_ground_hits=%d saved=%d; service not placed"),Total,Good,Stations,Obstructions,Saved?1:0);
 return Saved&&Good==Total;
}
}
