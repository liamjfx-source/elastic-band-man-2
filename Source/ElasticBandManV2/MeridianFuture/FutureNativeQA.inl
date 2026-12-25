#include "FutureGalleryPhotos.inl"
// Opt-in native witness. Reads private geometry guide; no changes to gameplay or level.

static void VerifyMeridianFuture(UWorld& World)
{
    FString Raw;
    TSharedPtr<FJsonObject> Guide;
    if(!FFileHelper::LoadFileToString(Raw,*FPaths::Combine(FPaths::ProjectDir(),TEXT("MeridianFit01/future_guide.json"))) ||
       !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Raw),Guide) || !Guide.IsValid())
    {UE_LOG(LogTemp,Error,TEXT("EBM_FUTURE_NATIVE missing guide")); return;}
    const auto& O=Guide->GetArrayField(TEXT("origin_cm"));
    const FVector Datum(O[0]->AsNumber(),O[1]->AsNumber(),O[2]->AsNumber());
    const double Yaw=Guide->GetNumberField(TEXT("yaw"));
    auto WorldPoint=[&](double X,double Y,double Z){return Datum+FRotator(0,Yaw,0).RotateVector(FVector(X,Y,Z)*100.);};
    auto Read=[&](const TArray<TSharedPtr<FJsonValue>>& P){return WorldPoint(P[0]->AsNumber(),P[1]->AsNumber(),P.Num()>2?P[2]->AsNumber():0.);};
    int32 Future=0,Retired=0,OldActive=0,BeamActors=0,Montage=0;
    for(TActorIterator<AActor> It(&World);It;++It)
    {
        if(It->ActorHasTag(TEXT("EBM_MERIDIAN_FUTURE")))++Future;
        if(It->ActorHasTag(TEXT("EBM_MERIDIAN_2526"))&&It->GetActorNameOrLabel().StartsWith(TEXT("Meridian | Block_")))
        {if(It->IsHidden() && !It->GetActorEnableCollision())++Retired;else ++OldActive;}
        if(auto* L=Cast<AEBMMeridianLighting>(*It)){++BeamActors;Montage=L->MountsCm.Num();}
    }
    auto* PC=World.GetFirstPlayerController();
    auto* H=PC?Cast<AEBMCharacter>(PC->GetPawn()):nullptr;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMFutureDoor),true,H);
    auto Ground=[&](const FVector& P,double Height,FVector& Out)
    {
        FHitResult Hit;
        if(!World.LineTraceSingleByProfile(Hit,P+FVector(0,0,Height),P-FVector(0,0,120),TEXT("Pawn"),Q)||
           Hit.bStartPenetrating||Hit.ImpactNormal.Z<.75||!Hit.GetActor())return false;
        if(FMath::Abs(Hit.ImpactPoint.Z-P.Z)>120.)return false;
        Out=Hit.ImpactPoint+FVector(0,0,94.);return true;
    };
    auto Clear=[&](const FVector& A,const FVector& B,FHitResult& Block){
        return !World.SweepSingleByProfile(Block,A,B,FQuat::Identity,TEXT("Pawn"),FCollisionShape::MakeCapsule(38.,90.),Q);};
    int32 Doors=0,Passed=0,Six=0,SixPass=0;
    FVector Visit=FVector::ZeroVector,Direction=FVector::ZeroVector;
    const auto& Rows=Guide->GetArrayField(TEXT("markets"));
    for(const auto& Value:Rows)
    {
        auto Row=Value->AsObject();if(!Row)continue;
        const FString Id=Row->GetStringField(TEXT("id"));
        const bool Shop=Id==TEXT("M0053")||Id==TEXT("M0446")||Id==TEXT("M0628")||Id==TEXT("M0823")||Id==TEXT("M1011")||Id==TEXT("M1204");
        ++Doors;if(Shop)++Six;
        const FVector Door=Read(Row->GetArrayField(TEXT("door")));
        const FVector F=FRotator(0,Yaw+Row->GetNumberField(TEXT("yaw")),0).Vector();
        FVector Outside,Inside;FHitResult Block;
        const bool A=Ground(Door-F*180.,220.,Outside),B=Ground(Door+F*250.,220.,Inside);
        const bool Good=A&&B&&FMath::Abs(Outside.Z-Inside.Z)<35.&&Clear(Outside,Inside,Block);
        if(Good){++Passed;if(Shop){++SixPass;if(Visit.IsZero()){Visit=Outside;Direction=F;}}}
        if(Shop||(!Good&&Doors-Passed<=8))UE_LOG(LogTemp,Display,TEXT("EBM_FUTURE_DOOR %s pass=%d outside=%d inside=%d blocker=%s"),*Id,Good,A,B,*GetNameSafe(Block.GetActor()));
    }
    int32 Helix=0,HelixPass=0,HelixLinks=0,HelixClear=0;
    FVector Prev;bool PrevGood=false;
    const auto& Route=Guide->GetArrayField(TEXT("helix"));
    for(int32 I=0;I<Route.Num();++I)
    {
        const FVector P=Read(Route[I]->AsArray());
        FVector G=FVector::ZeroVector;const bool Good=Ground(P,115.,G)&&FMath::Abs(G.Z-94.-P.Z)<=45.;
        ++Helix;HelixPass+=Good; if(!Good) UE_LOG(LogTemp,Display,TEXT("EBM_FUTURE_HELIX_MISS i=%d p=%s g=%s"),I,*P.ToString(),*G.ToString());
        if(PrevGood&&Good){FHitResult Block;++HelixLinks;HelixClear+=Clear(Prev,G,Block);}
        Prev=G;PrevGood=Good;
    }
    const auto* Walk=Guide->GetObjectField(TEXT("cloud_walk")).Get();
    int32 WalkCount=0,WalkPass=0;
    if(Walk)for(const auto& P:Walk->GetArrayField(TEXT("centres"))){FVector G;++WalkCount;if(Ground(Read(P->AsArray()),115.,G))++WalkPass;}
    UE_LOG(LogTemp,Display,TEXT("EBM_FUTURE_NATIVE new=%d retired=%d old_active=%d beam_owners=%d mounts=%d doors=%d/%d shops=%d/%d helix=%d/%d helix_sweep=%d/%d walk=%d/%d"),Future,Retired,OldActive,BeamActors,Montage,Passed,Doors,SixPass,Six,HelixPass,Helix,HelixClear,HelixLinks,WalkPass,WalkCount);
    if(!PC)return; if(!H||Visit.IsZero()){MeridianFutureGalleryPhotos(World,PC);return;}
    // Actual walking character through one checked shop entrance. No testing teleports in user launcher.
    H->Select(nullptr);H->CancelElasticPowers(); H->ApplyHeroPalette(0,false); PC->ResetIgnoreMoveInput(); PC->ResetIgnoreLookInput();
    H->SetActorLocation(Visit,false,nullptr,ETeleportType::TeleportPhysics);
    H->GetCharacterMovement()->StopMovementImmediately();
    H->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    H->SetActorRotation(Direction.Rotation());PC->SetControlRotation(FRotator(-10.,Direction.Rotation().Yaw+20.,0));
    FTimerHandle Photo;World.GetTimerManager().SetTimer(Photo,FTimerDelegate::CreateLambda([&World,H,PC,Visit,Direction](){
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("MeridianDressedDoor.png")),true,false);
        FTimerHandle Move;World.GetTimerManager().SetTimer(Move,FTimerDelegate::CreateLambda([&World,H,PC,Visit,Direction](){
            if(!IsValid(H)||!IsValid(PC))return;
            H->SetActorRotation(Direction.Rotation());PC->SetControlRotation(FRotator(-8.,Direction.Rotation().Yaw,0));
            const auto Step=MakeShared<FTimerHandle>(); World.GetTimerManager().SetTimer(*Step,FTimerDelegate::CreateLambda([H,Direction](){if(IsValid(H)) H->AddMovementInput(Direction,1.f,true);}),.02f,true);
            FTimerHandle Stop;World.GetTimerManager().SetTimer(Stop,FTimerDelegate::CreateLambda([&World,H,PC,Visit,Direction,Step](){
                World.GetTimerManager().ClearTimer(*Step);
                H->GetCharacterMovement()->StopMovementImmediately();
                const double Moved=FVector::DotProduct(H->GetActorLocation()-Visit,Direction);
                UE_LOG(LogTemp,Display,TEXT("EBM_FUTURE_PLAYER_WALK moved=%.1f pass=%d"),Moved,Moved>300.);
                PC->SetControlRotation(FRotator(-13.,Direction.Rotation().Yaw+32.,0));
                FTimerHandle Snapshot;World.GetTimerManager().SetTimer(Snapshot,FTimerDelegate::CreateLambda([&World,PC](){
                    FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("MeridianDressedInterior.png")),true,false);
                    FTimerHandle Exit;World.GetTimerManager().SetTimer(Exit,FTimerDelegate::CreateLambda([&World,PC](){MeridianFutureGalleryPhotos(World,PC);}),2.f,false);
                }),1.f,false);
            }),1.45f,false);
        }),2.f,false);
    }),3.f,false);
}
