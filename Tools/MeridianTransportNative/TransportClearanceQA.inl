// Read-only native survey of the original #109 taxi clearance contract.
// Never changes service gates, actors, profiles, collision or player position.
static bool MeridianTransportClearance(UWorld& World)
{
    if(World.GetNetMode()!=NM_Standalone||!World.GetPackage()->GetName().EndsWith(TEXT("_P02_H01")))return false;
    auto* PC=World.GetFirstPlayerController();auto* Hero=PC?Cast<AEBMCharacter>(PC->GetPawn()):nullptr;
    if(!Hero||!Hero->GetCapsuleComponent()||!Hero->GetCharacterMovement())return false;
    FString Raw;TSharedPtr<FJsonObject> Plan;
    if(!FFileHelper::LoadFileToString(Raw,*FPaths::Combine(FPaths::ProjectDir(),TEXT("MeridianFit01/taxi_clearance_plan.json")))||
       !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Raw),Plan)||!Plan.IsValid()||
       Plan->GetIntegerField(TEXT("schema"))!=1||Plan->GetArrayField(TEXT("candidates")).Num()!=12)return false;
    const double H=Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(),R=Hero->GetCapsuleComponent()->GetScaledCapsuleRadius();
    const auto Capsule=FCollisionShape::MakeCapsule(R,H);
    const auto Box=FCollisionShape::MakeBox(FVector(341,341,141));
    FCollisionQueryParams Query(SCENE_QUERY_STAT(EBMTaxiSurvey),false,Hero);
    struct FPort{FString Id;int32 Side=0;bool Primary=false,Lane=false,Pad=false,Exit=false,Stand=false,Up=false,Down=false;FTransform T;FVector ExitPlace=FVector::ZeroVector;};
    TArray<FPort> Ports;
    auto Floor=[&](const FVector& P,FVector& G){
        FHitResult Hit;
        if(!World.LineTraceSingleByChannel(Hit,P+FVector(0,0,35),P-FVector(0,0,52),ECC_Pawn,Query)||
           !Hit.IsValidBlockingHit()||!Hit.GetActor()||!Hit.GetComponent()||Hit.GetActor()->IsA<APawn>()||
           Hit.GetComponent()->IsSimulatingPhysics()||!Hero->GetCharacterMovement()->IsWalkable(Hit)||
           Hit.ImpactNormal.Z<.97||FMath::Abs(Hit.ImpactPoint.Z-P.Z)>9.)return false;
        G=Hit.ImpactPoint;return true;};
    auto Clear=[&](const FVector& A,const FVector& B,FString& Block){
        for(auto Channel:{ECC_Vehicle,ECC_Pawn}){
            if(World.OverlapBlockingTestByChannel(B,FQuat::Identity,Channel,Box,Query)){Block=TEXT("endpoint overlap");return false;}
            FHitResult Hit;if(!A.Equals(B,.01)&&World.SweepSingleByChannel(Hit,A,B,FQuat::Identity,Channel,Box,Query)){
                Block=FString::Printf(TEXT("%s %s"),*GetNameSafe(Hit.GetActor()),*Hit.ImpactPoint.ToString());return false;}}
        Block=TEXT("");return true;};
    const double Alt=Plan->GetNumberField(TEXT("altitude_cm"));
    auto Top=[&](FVector P){P.Z=Alt;return P;};
    auto Out=MakeShared<FJsonObject>();Out->SetStringField(TEXT("map"),World.GetPackage()->GetName());
    Out->SetStringField(TEXT("source_sha256"),Plan->GetStringField(TEXT("source_sha256")));
    Out->SetNumberField(TEXT("capsule_r_cm"),R);Out->SetNumberField(TEXT("capsule_h_cm"),H);
    TArray<TSharedPtr<FJsonValue>> Results,Pairs;
    for(const auto& V:Plan->GetArrayField(TEXT("candidates")))
    {
        const auto Row=V->AsObject();if(!Row)return false;
        auto& P=Ports.AddDefaulted_GetRef();P.Id=Row->GetStringField(TEXT("id"));P.Side=Row->GetIntegerField(TEXT("side"));
        P.Primary=Row->GetBoolField(TEXT("original_primary"));P.Lane=Row->GetBoolField(TEXT("air_lane_clear"));
        const auto& A=Row->GetArrayField(TEXT("world_cm"));if(A.Num()!=3)return false;
        const FVector Stand(A[0]->AsNumber(),A[1]->AsNumber(),A[2]->AsNumber());P.T=FTransform(FRotator(0,Row->GetNumberField(TEXT("yaw_deg")),0),Stand);
        int32 PadHits=0;for(double DX:{-192.,192.})for(double DY:{-109.,109.}){FVector G;PadHits+=Floor(P.T.TransformPosition(FVector(DX,DY,-151)),G);}
        P.Pad=PadHits==4;
        for(double DX:{0.,115.,-115.,173.,-173.})
        {
            FVector Foot;if(!Floor(P.T.TransformPosition(FVector(DX,383,-151)),Foot))continue;
            const FVector Place=Foot+FVector(0,0,H+4);
            if(World.OverlapBlockingTestByChannel(Place,FQuat::Identity,ECC_Pawn,Capsule,Query))continue;
            const FVector Inside=P.T.TransformPosition(FVector(0,96,-151+H+4));
            if(World.SweepTestByChannel(Inside,Place,FQuat::Identity,ECC_Pawn,Capsule,Query))continue;
            bool Safe=true;for(const FVector& Delta:{FVector(R,0,0),FVector(-R,0,0),FVector(0,R,0),FVector(0,-R,0)}){FVector Edge;if(!Floor(Foot+Delta,Edge)){Safe=false;break;}}
            if(Safe){P.Exit=true;P.ExitPlace=Place;break;}
        }
        FString StandBlock,UpBlock,DownBlock;
        P.Stand=Clear(Stand,Stand,StandBlock);P.Up=Clear(Stand,Top(Stand),UpBlock);P.Down=Clear(Top(Stand),Stand,DownBlock);
        auto O=MakeShared<FJsonObject>();O->SetStringField(TEXT("id"),P.Id);O->SetNumberField(TEXT("side"),P.Side);
        O->SetBoolField(TEXT("original_primary"),P.Primary);O->SetBoolField(TEXT("lane_clear"),P.Lane);O->SetNumberField(TEXT("pad_hits"),PadHits);
        O->SetBoolField(TEXT("exit"),P.Exit);O->SetBoolField(TEXT("stand"),P.Stand);O->SetBoolField(TEXT("up"),P.Up);O->SetBoolField(TEXT("down"),P.Down);
        O->SetStringField(TEXT("stand_block"),StandBlock);O->SetStringField(TEXT("up_block"),UpBlock);O->SetStringField(TEXT("down_block"),DownBlock);
        O->SetStringField(TEXT("exit_world"),P.ExitPlace.ToString());Results.Add(MakeShared<FJsonValueObject>(O));
        UE_LOG(LogTemp,Display,TEXT("EBM_TRANSPORT_PAD %s side=%d primary=%d lane=%d pad=%d/4 exit=%d stand=%d up=%d down=%d up_block=%s"),*P.Id,P.Side,P.Primary,P.Lane,PadHits,P.Exit,P.Stand,P.Up,P.Down,*UpBlock);
    }
    int32 GoodPairs=0,AllPairs=0;
    for(const auto& A:Ports)for(const auto& B:Ports)if(A.Primary&&B.Primary&&A.Id!=B.Id)
    {
        FString Block;const bool Horizontal=Clear(Top(A.T.GetLocation()),Top(B.T.GetLocation()),Block);
        const bool Pass=A.Lane&&B.Lane&&A.Pad&&B.Pad&&A.Exit&&B.Exit&&A.Stand&&B.Stand&&A.Up&&B.Down&&Horizontal;
        ++AllPairs;GoodPairs+=Pass;
        auto O=MakeShared<FJsonObject>();O->SetStringField(TEXT("from"),A.Id);O->SetStringField(TEXT("to"),B.Id);O->SetBoolField(TEXT("horizontal"),Horizontal);O->SetBoolField(TEXT("pass"),Pass);O->SetStringField(TEXT("block"),Block);Pairs.Add(MakeShared<FJsonValueObject>(O));
    }
    Out->SetArrayField(TEXT("candidates"),Results);Out->SetArrayField(TEXT("primary_pairs"),Pairs);Out->SetNumberField(TEXT("pairs_passed"),GoodPairs);Out->SetNumberField(TEXT("pairs_total"),AllPairs);
    Out->SetBoolField(TEXT("service_released"),false);
    FString Json;FJsonSerializer::Serialize(Out,TJsonWriterFactory<>::Create(&Json));
    const bool Saved=FFileHelper::SaveStringToFile(Json,*FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("MeridianTaxiClearance.json")));
    UE_LOG(LogTemp,Display,TEXT("EBM_TRANSPORT_TAXI_SURVEY pairs=%d/%d saved=%d service_released=0"),GoodPairs,AllPairs,Saved);
    return Saved;
}
