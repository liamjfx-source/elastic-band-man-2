#include "EBMCalderwickSurvey.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "TimerManager.h"

bool UEBMCalderwickSurvey::ShouldCreateSubsystem(UObject* Outer) const
{
#if UE_BUILD_SHIPPING
    return false;
#else
    const auto* W=Cast<UWorld>(Outer);
    return W&&W->WorldType==EWorldType::Game&&Super::ShouldCreateSubsystem(Outer)&&
           FParse::Param(FCommandLine::Get(),TEXT("EBMCalderwickSurvey"));
#endif
}

void UEBMCalderwickSurvey::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    if(World.GetNetMode()!=NM_Standalone)return;
    // Wait for the native landscape, Zermatt, road and hostile systems.
    World.GetTimerManager().SetTimer(Capture,this,&UEBMCalderwickSurvey::Record,25.f,false);
}

void UEBMCalderwickSurvey::Record()
{
#if !UE_BUILD_SHIPPING
    UWorld* W=GetWorld();
    const FString Folder=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("CalderwickSurvey"));
    const auto Input=FPaths::Combine(Folder,TEXT("probe.json"));
    const auto Output=FPaths::Combine(Folder,TEXT("runtime.json"));
    const FString Package=W->GetOutermost()->GetName();
    FString Raw;
    if(IFileManager::Get().FileExists(*Output)||!FFileHelper::LoadFileToString(Raw,*Input))
    {
        UE_LOG(LogTemp,Warning,TEXT("Calderwick survey needs a fresh probe and an unused output path."));
        return;
    }
    TSharedPtr<FJsonObject> Job;
    const auto Reader=TJsonReaderFactory<>::Create(Raw);
    if(!FJsonSerializer::Deserialize(Reader,Job)||!Job||Job->GetStringField(TEXT("source"))!=Package)
    {
        UE_LOG(LogTemp,Error,TEXT("Calderwick probe belongs to another level. Current %s"),*Package);
        return;
    }
    const auto& Points=Job->GetArrayField(TEXT("probes"));
    if(Points.Num()==0||Points.Num()>10000)return;
    const double Datum=Job->GetNumberField(TEXT("datum"));
    const auto& Bounds=Job->GetArrayField(TEXT("bounds"));
    if(Bounds.Num()!=4||!FMath::IsFinite(Datum))return;
    const auto Result=MakeShared<FJsonObject>();
    Result->SetStringField(TEXT("source"),Package);
    for(const TCHAR* Field : {TEXT("source_sha256"),TEXT("request_sha256"),TEXT("editor_sha256")})
        Result->SetStringField(Field,Job->GetStringField(Field));
    Result->SetNumberField(TEXT("world_seconds"),W->GetTimeSeconds());
    Result->SetNumberField(TEXT("datum"),Datum);
    TArray<TSharedPtr<FJsonValue>> Samples;
    auto SaveActorName=[](AActor* Actor)
    {
        return Actor?Actor->GetActorNameOrLabel():FString(TEXT("No actor"));
    };
    for(const auto& Value:Points)
    {
        const auto& Point=Value->AsArray();
        if(Point.Num()!=3)return;
        const auto Sample=MakeShared<FJsonObject>();
        Sample->SetStringField(TEXT("id"),Point[0]->AsString());
        const double X=Point[1]->AsNumber(), Y=Point[2]->AsNumber();
        if(!FMath::IsFinite(X)||!FMath::IsFinite(Y))return;
        Sample->SetNumberField(TEXT("x"),X);Sample->SetNumberField(TEXT("y"),Y);
        FHitResult Hit;
        bool Found=false;
        for(bool Complex : {false,true})
        {
            FCollisionQueryParams Query(SCENE_QUERY_STAT(CalderwickRuntimeProfile),Complex);
            if(auto* PC=W->GetFirstPlayerController())
                if(APawn* Pawn=PC->GetPawn())Query.AddIgnoredActor(Pawn);
            if(!W->LineTraceSingleByProfile(Hit,FVector(X,Y,Datum+70000.),FVector(X,Y,Datum-18500.),
                                          TEXT("Pawn"),Query)||Hit.bStartPenetrating)continue;
            Sample->SetNumberField(TEXT("z"),(Hit.ImpactPoint.Z-Datum)*.01);
            Sample->SetNumberField(TEXT("normal"),Hit.ImpactNormal.Z);
            Sample->SetStringField(TEXT("label"),SaveActorName(Hit.GetActor()));
            Sample->SetBoolField(TEXT("road"),Hit.GetActor()&&Hit.GetActor()->ActorHasTag(TEXT("EBM_HOSTILE_CITY_ROAD")));
            Sample->SetBoolField(TEXT("walk"),Hit.GetActor()&&Hit.GetActor()->ActorHasTag(TEXT("EBM_HOSTILE_CITY_WALK")));
            Sample->SetBoolField(TEXT("complex"),Complex);
            Found=true;
            break;
        }
        Sample->SetBoolField(TEXT("hit"),Found);
        Samples.Add(MakeShared<FJsonValueObject>(Sample));
    }
    Result->SetArrayField(TEXT("samples"),Samples);
    TArray<TSharedPtr<FJsonValue>> Actors;
    int32 Roads=0,Lifts=0,OldSpawns=0;
    for(TActorIterator<AActor> It(W);It;++It)
    {
        AActor* A=*It;
        Roads+=A->ActorHasTag(TEXT("EBM_HOSTILE_CITY_ROAD"))?1:0;
        Lifts+=A->ActorHasTag(TEXT("EBM_HOSTILE_LAB_LIFT"))?1:0;
        OldSpawns+=A->ActorHasTag(TEXT("EBM_HOSTILE_FREIGHT_ENEMY"))?1:0;
        FVector Centre,Half;
        A->GetActorBounds(false,Centre,Half,true);
        if(Half.GetAbsMax()<1.||Centre.X+Half.X<Bounds[0]->AsNumber()||Centre.Y+Half.Y<Bounds[1]->AsNumber()||
           Centre.X-Half.X>Bounds[2]->AsNumber()||Centre.Y-Half.Y>Bounds[3]->AsNumber())continue;
        const auto Item=MakeShared<FJsonObject>();
        Item->SetStringField(TEXT("label"),SaveActorName(A));
        Item->SetStringField(TEXT("class"),A->GetClass()->GetName());
        Item->SetBoolField(TEXT("collision"),A->GetActorEnableCollision());
        for(int32 I=0;I<3;++I)
        {
            Item->SetNumberField(FString::Printf(TEXT("centre%d"),I),Centre[I]);
            Item->SetNumberField(FString::Printf(TEXT("half%d"),I),Half[I]);
        }
        Actors.Add(MakeShared<FJsonValueObject>(Item));
    }
    Result->SetNumberField(TEXT("old_road_markers"),Roads);
    Result->SetNumberField(TEXT("b1_lifts"),Lifts);
    Result->SetNumberField(TEXT("former_combat_markers"),OldSpawns);
    Result->SetArrayField(TEXT("actors"),Actors);
    FString Document;
    auto Writer=TJsonWriterFactory<>::Create(&Document);
    if(FJsonSerializer::Serialize(Result,Writer)&&
       FFileHelper::SaveStringToFile(Document,*Output,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
                                     &IFileManager::Get(),FILEWRITE_NoReplaceExisting))
        UE_LOG(LogTemp,Display,TEXT("Calderwick profile recorded: %d points, %d actors. Manual clearance pending."),
               Samples.Num(),Actors.Num());
    else UE_LOG(LogTemp,Error,TEXT("Unable to save Calderwick runtime profile."));
#endif
}
