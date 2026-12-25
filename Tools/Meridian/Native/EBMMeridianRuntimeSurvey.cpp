#include "EBMMeridianRuntimeSurvey.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
namespace EBMMeridianQA {
bool Survey(UWorld& W)
{
 if(W.GetNetMode()!=NM_Standalone||!W.GetPackage()->GetName().Contains(TEXT("/WoodlandScenery/")))return false;
 FString Raw;if(!FFileHelper::LoadFileToString(Raw,*FPaths::Combine(FPaths::ProjectDir(),TEXT("MeridianFit01/request.json"))))return false;
 TSharedPtr<FJsonObject> Req;if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Raw),Req)||!Req.IsValid())return false;
 const auto& O=Req->GetArrayField(TEXT("origin_cm"));const FVector Origin(O[0]->AsNumber(),O[1]->AsNumber(),O[2]->AsNumber());const double Yaw=Req->GetNumberField(TEXT("yaw"));
 const double C=FMath::Cos(FMath::DegreesToRadians(Yaw)),S=FMath::Sin(FMath::DegreesToRadians(Yaw));
 auto Point=[&](double X,double Y){return Origin+FVector((X*C-Y*S)*100.,(X*S+Y*C)*100.,0);};
 auto XY=[](const TArray<TSharedPtr<FJsonValue>>& A){return FVector2D(A[0]->AsNumber(),A[1]->AsNumber());};
 FBox City(ForceInit),Approach(ForceInit);for(const auto& V:Req->GetArrayField(TEXT("outline"))){const FVector2D P=XY(V->AsArray());City+=Point(P.X,P.Y);}
 const auto& Rows=Req->GetArrayField(TEXT("approach"));for(const auto& V:Rows){const auto R=V->AsObject();const FVector2D P=XY(R->GetArrayField(TEXT("at")));Approach+=Point(P.X,P.Y);}
 Approach.Min-=FVector(1500,1500,1000000);Approach.Max+=FVector(1500,1500,1000000);City.Min.Z=-1000000;City.Max.Z=1000000;
 auto Result=MakeShared<FJsonObject>();Result->SetStringField(TEXT("source"),W.GetPackage()->GetName());Result->SetNumberField(TEXT("approach_rows"),Rows.Num());
 TArray<TSharedPtr<FJsonValue>> Overlaps;
 auto V3=[](FVector P){TArray<TSharedPtr<FJsonValue>> A;for(double V:{P.X,P.Y,P.Z})A.Add(MakeShared<FJsonValueNumber>(V));return A;};
 int32 CityCount=0,ZCity=0,ZTurn=0,ActorCount=0;
 for(TActorIterator<AActor> It(&W);It;++It){++ActorCount;FVector P,E;It->GetActorBounds(false,P,E);if(E.GetMax()<1.)continue;FBox B(P-E,P+E);const bool InCity=B.Intersect(City),InTurn=B.Intersect(Approach);if(!InCity&&!InTurn)continue;
  bool Z=false;TArray<TSharedPtr<FJsonValue>> Tags;for(auto Tag:It->Tags){Z|=Tag.ToString().StartsWith(TEXT("EBM_ZERMATT_"));Tags.Add(MakeShared<FJsonValueString>(Tag.ToString()));}
  CityCount+=InCity?1:0;ZCity+=InCity&&Z?1:0;ZTurn+=InTurn&&Z?1:0;auto R=MakeShared<FJsonObject>();R->SetStringField(TEXT("name"),It->GetActorNameOrLabel());R->SetStringField(TEXT("kind"),It->GetClass()->GetName());R->SetArrayField(TEXT("centre_cm"),V3(P));R->SetArrayField(TEXT("extents_cm"),V3(E));R->SetArrayField(TEXT("tags"),Tags);R->SetBoolField(TEXT("city"),InCity);R->SetBoolField(TEXT("turn"),InTurn);Overlaps.Add(MakeShared<FJsonValueObject>(R));}
 Result->SetNumberField(TEXT("actors"),ActorCount);Result->SetNumberField(TEXT("city_overlap_count"),CityCount);Result->SetNumberField(TEXT("zermatt_city_overlap"),ZCity);Result->SetNumberField(TEXT("zermatt_approach_overlap"),ZTurn);Result->SetArrayField(TEXT("occupied"),Overlaps);
 const FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMMeridianSurvey),true);auto Trace=[&](FVector P)->TSharedPtr<FJsonValue>{FHitResult H;if(!W.LineTraceSingleByProfile(H,P+FVector(0,0,45000),P-FVector(0,0,45000),TEXT("Pawn"),Q)||!H.GetActor()||H.bStartPenetrating)return MakeShared<FJsonValueNull>();auto R=MakeShared<FJsonObject>();R->SetNumberField(TEXT("z"),(H.ImpactPoint.Z-Origin.Z)/100.);R->SetNumberField(TEXT("normal"),H.ImpactNormal.Z);R->SetStringField(TEXT("label"),H.GetActor()->GetActorNameOrLabel());R->SetStringField(TEXT("actor"),H.GetActor()->GetName());R->SetBoolField(TEXT("complex"),true);return MakeShared<FJsonValueObject>(R);};
 TArray<TSharedPtr<FJsonValue>> Samples,Grid,TurnSearch;int CenterHits=0,GridHits=0;
 for(int I=0;I<Rows.Num();++I){const auto R=Rows[I]->AsObject();const FVector2D P=XY(R->GetArrayField(TEXT("at")));const double Heading=R->GetNumberField(TEXT("heading")),A=FMath::DegreesToRadians(Heading),Width=3.4+.3*I/double(Rows.Num()-1),Verge=Width+9.6*FMath::Clamp(double(I)/4.,.06,1.);const TCHAR* Keys[]={TEXT("left"),TEXT("lane_left"),TEXT("centre"),TEXT("lane_right"),TEXT("right")};const double Off[]={-Verge,-Width,0,Width,Verge};auto Row=MakeShared<FJsonObject>();Row->SetArrayField(TEXT("at"),R->GetArrayField(TEXT("at")));Row->SetNumberField(TEXT("heading"),Heading);
  for(int J=0;J<5;++J){auto Hit=Trace(Point(P.X-Off[J]*FMath::Sin(A),P.Y+Off[J]*FMath::Cos(A)));if(J==2&&Hit->Type!=EJson::Null)CenterHits++;Row->SetField(Keys[J],Hit);}Samples.Add(MakeShared<FJsonValueObject>(Row));}
 for(int X=0;X<=2640;X+=60)for(int Y=-1040;Y<=1040;Y+=60){auto Hit=Trace(Point(X,Y));if(Hit->Type==EJson::Null)continue;GridHits++;auto R=MakeShared<FJsonObject>();R->SetArrayField(TEXT("at"),V3(FVector(X,Y,0)));R->SetField(TEXT("hit"),Hit);Grid.Add(MakeShared<FJsonValueObject>(R));}
 const FVector2D First=XY(Rows[0]->AsObject()->GetArrayField(TEXT("at")));const FVector Junction=Point(First.X,First.Y);
 for(int X=-2000;X<=2000;X+=100)for(int Y=-1500;Y<=1500;Y+=100){const FVector P=Junction+FVector(X,Y,0);auto Hit=Trace(P);if(Hit->Type==EJson::Null)continue;auto R=MakeShared<FJsonObject>();R->SetArrayField(TEXT("world_cm"),V3(P));R->SetField(TEXT("hit"),Hit);TurnSearch.Add(MakeShared<FJsonValueObject>(R));}
 Result->SetArrayField(TEXT("samples"),Samples);Result->SetArrayField(TEXT("grid_hits"),Grid);Result->SetArrayField(TEXT("turn_search"),TurnSearch);
 FString Json;FJsonSerializer::Serialize(Result,TJsonWriterFactory<>::Create(&Json));const bool OK=FFileHelper::SaveStringToFile(Json,*FPaths::Combine(FPaths::ProjectDir(),TEXT("MeridianFit01/native_survey.json")));
 UE_LOG(LogTemp,Display,TEXT("EBM_MERIDIAN_RUNTIME_SURVEY center=%d/%d city_hits=%d city_bounds=%d zermatt_city=%d zermatt_link=%d turn_search=%d saved=%d"),CenterHits,Rows.Num(),GridHits,CityCount,ZCity,ZTurn,TurnSearch.Num(),OK?1:0);
 return OK;
}
bool VerifyGeometry(UWorld& W)
{
    if(!W.GetPackage()->GetName().Contains(TEXT("_Meridian_")))return false;
    auto Load=[](const FString& Name){FString Raw;TSharedPtr<FJsonObject> O;if(FFileHelper::LoadFileToString(Raw,*FPaths::Combine(FPaths::ProjectDir(),Name)))FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Raw),O);return O;};
    auto Site=Load(TEXT("MeridianFit01/site.json")),Req=Load(TEXT("MeridianFit01/request.json"));
    if(!Site.IsValid()||!Req.IsValid())return false;
    const auto& O=Req->GetArrayField(TEXT("origin_cm"));const FVector Origin(O[0]->AsNumber(),O[1]->AsNumber(),O[2]->AsNumber());const double Yaw=Req->GetNumberField(TEXT("yaw")),C=FMath::Cos(FMath::DegreesToRadians(Yaw)),S=FMath::Sin(FMath::DegreesToRadians(Yaw));
    auto P=[&](double X,double Y,double Z){return Origin+FVector((X*C-Y*S)*100.,(X*S+Y*C)*100.,Z*100.);};
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMMeridianGeometry),true);
    int32 Actors=0,Roads=0,Surfaces=0;for(TActorIterator<AActor> It(&W);It;++It){if(It->ActorHasTag(TEXT("EBM_MERIDIAN_2526")))++Actors;if(It->ActorHasTag(TEXT("EBM_MERIDIAN_ROAD")))++Roads;if(It->ActorHasTag(TEXT("EBM_MERIDIAN_GROUND"))||It->ActorHasTag(TEXT("EBM_MERIDIAN_PAVING")))++Surfaces;}
    TArray<FVector> Points;
    const auto& Rows=Site->GetArrayField(TEXT("approach"));for(const auto& V:Rows){const auto R=V->AsObject();const auto& A=R->GetArrayField(TEXT("at"));Points.Add(P(A[0]->AsNumber(),A[1]->AsNumber(),R->GetNumberField(TEXT("road_z"))));}
    // The opening 200 metres of the authored Meridian Way stay almost straight.
    for(int X=5;X<=200;X+=5)Points.Add(P(X,0,0));
    int32 Ground=0,CityGround=0,Clear=0,Blocked=0;double MaxError=0.;FVector Last;bool LastGood=false;
    for(int I=0;I<Points.Num();++I)
    {
        const FVector V=Points[I];FHitResult H;const bool Hit=W.LineTraceSingleByProfile(H,V+FVector(0,0,180),V-FVector(0,0,180),TEXT("Pawn"),Q)&&H.GetActor()&&!H.bStartPenetrating&&H.ImpactNormal.Z>.75;
        const bool Meridian=Hit&&H.GetActor()->ActorHasTag(TEXT("EBM_MERIDIAN_2526"));
        const double Error=Hit?FMath::Abs(H.ImpactPoint.Z-V.Z):10000.;
        MaxError=FMath::Max(MaxError,Error);
        if(Hit&&Error<=35.&&(I==0||Meridian))
        {
            ++Ground;if(I>=Rows.Num())++CityGround;
            const FVector Curr=H.ImpactPoint+FVector(0,0,94);
            if(LastGood){FHitResult Block; if(!W.SweepSingleByProfile(Block,Last,Curr,FQuat::Identity,TEXT("Pawn"),FCollisionShape::MakeCapsule(32,87),Q))++Clear;else{++Blocked;UE_LOG(LogTemp,Warning,TEXT("EBM_MERIDIAN_ROUTE_BLOCK row=%d blocker=%s"),I,*GetNameSafe(Block.GetActor()));}}
            Last=Curr;LastGood=true;
        }
        else{LastGood=false;UE_LOG(LogTemp,Warning,TEXT("EBM_MERIDIAN_ROUTE_GROUND_FAIL row=%d error=%.2f actor=%s"),I,Error,*GetNameSafe(H.GetActor()));}
    }
    const bool Good=Actors>0&&Roads>0&&Surfaces>0&&Ground==Points.Num()&&Clear==Points.Num()-1&&Blocked==0;
    auto Out=MakeShared<FJsonObject>();Out->SetStringField(TEXT("new_map"),W.GetPackage()->GetName());Out->SetNumberField(TEXT("actors"),Actors);Out->SetNumberField(TEXT("roads"),Roads);Out->SetNumberField(TEXT("surfaces"),Surfaces);Out->SetNumberField(TEXT("samples"),Points.Num());Out->SetNumberField(TEXT("ground"),Ground);Out->SetNumberField(TEXT("city_ground"),CityGround);Out->SetNumberField(TEXT("clear_sweeps"),Clear);Out->SetNumberField(TEXT("blocked"),Blocked);Out->SetNumberField(TEXT("max_grade_error_cm"),MaxError);Out->SetBoolField(TEXT("geometry_verified"),Good);
    FString Raw;FJsonSerializer::Serialize(Out,TJsonWriterFactory<>::Create(&Raw));FFileHelper::SaveStringToFile(Raw,*FPaths::Combine(FPaths::ProjectDir(),TEXT("MeridianFit01/native_geometry.json")));
    UE_LOG(LogTemp,Display,TEXT("EBM_MERIDIAN_GEOMETRY actors=%d roads=%d surfaces=%d ground=%d/%d city=%d clear=%d blocked=%d maxdz=%.2f pass=%d"),Actors,Roads,Surfaces,Ground,Points.Num(),CityGround,Clear,Blocked,MaxError,Good?1:0);
    return Good;
}
}
