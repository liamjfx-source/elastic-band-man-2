"""Apply manual fall recovery to the current private High Ridge baseline."""
from pathlib import Path
import argparse
def prepare(root):
    a=root/'Source/ElasticBandManV2'; out={}
    def replace(n,old,new):
        p=a/n
        x=out.get(p,p.read_text(encoding='utf-8-sig'))
        assert x.count(old)==1,(n,old,x.count(old))
        out[p]=x.replace(old,new)
    replace('EBMWorld.h',' TOptional<FVector> LastStableGround;',' TOptional<FVector> LastStableGround;\n TArray<FVector> StableGroundHistory;')
    replace('EBMWorld.cpp','#include "EngineUtils.h"','#include "EngineUtils.h"\n#include "GameFramework/PlayerStart.h"')
    replace('EBMWorld.cpp','            LastStableGround = GetActorLocation();','''            LastStableGround = GetActorLocation();
            if (StableGroundHistory.IsEmpty() || FVector::DistSquared(StableGroundHistory.Last(),LastStableGround.GetValue())>FMath::Square(120.))
            {
                StableGroundHistory.Add(LastStableGround.GetValue());
                if (StableGroundHistory.Num()>32) StableGroundHistory.RemoveAt(0);
            }''')
    replace('EBMRoofPilot.cpp','    if(!bLeftHeld)return;','''    if(!bLeftHeld)return;
    if(auto* Fallen=Cast<AEBMCharacter>(GetPawn()); Fallen&&Fallen->bWaitingAfterWorldFall)
    {
        int32 W=0,H=0;GetViewportSize(W,H);
        bLeftHeld=false;bLeftOrbit=false;bLeftUI=false;
        if(FMath::Abs(LeftStart.X-W*.5f)<=124. && LeftStart.Y>=H*.53f && LeftStart.Y<=H*.53f+44.f)
        {
            if(!Fallen->ReturnAfterWorldFall()) Fallen->Notify(TEXT("No clear ground found. Try F8 again."));
        }
        return;
    }''')
    p=a/'EBMWorldFall.inl'; x=p.read_text(encoding='utf-8-sig')
    i=x.index('    if (!bWaitingAfterWorldFall || !LastStableGround.IsSet()')
    j=x.index('void AEBMCharacter::StartWorldFallSmoke()',i)
    x=x[:i]+'''    if (!bWaitingAfterWorldFall || !GetWorld()) return false;
    auto* Capsule=GetCapsuleComponent();
    auto* Move=GetCharacterMovement();
    const double Radius=Capsule->GetScaledCapsuleRadius(), Half=Capsule->GetScaledCapsuleHalfHeight();
    const auto Channel=Capsule->GetCollisionObjectType();
    FCollisionQueryParams Params(SCENE_QUERY_STAT(WorldFallReturn),false,this);
    FCollisionResponseParams Response(Capsule->GetCollisionResponseToChannels());
    const FCollisionShape Shape=FCollisionShape::MakeCapsule(Radius,Half);
    const auto TryGround=[&](const FVector& Anchor)->bool
    {
        if(Anchor.ContainsNaN())return false;
        FHitResult Floor;
        if(!GetWorld()->LineTraceSingleByChannel(Floor,Anchor+FVector(0,0,180),Anchor-FVector(0,0,600),Channel,Params,Response)
           || Floor.ImpactNormal.Z<Move->GetWalkableFloorZ() || !Floor.GetComponent()
           || Floor.GetComponent()->Mobility!=EComponentMobility::Static)return false;
        // Require supporting floor under the capsule on all four sides.
        const double R=Radius*.72;
        const FVector Offsets[]={FVector(R,0,0),FVector(-R,0,0),FVector(0,R,0),FVector(0,-R,0)};
        for(const FVector& Offset:Offsets)
        {
            const FVector At=Floor.ImpactPoint+Offset;
            FHitResult Foot;
            if(!GetWorld()->LineTraceSingleByChannel(Foot,At+FVector(0,0,80),At-FVector(0,0,85),Channel,Params,Response)
               || Foot.ImpactNormal.Z<Move->GetWalkableFloorZ() || !Foot.GetComponent()
               || Foot.GetComponent()->Mobility!=EComponentMobility::Static)return false;
        }
        const FVector Safe=Floor.ImpactPoint+FVector(0,0,Half+12);
        if(GetWorld()->OverlapBlockingTestByChannel(Safe,FQuat::Identity,Channel,Shape,Params,Response))return false;
        if(!TeleportTo(Safe,FRotator(0,GetActorRotation().Yaw,0),false,false))return false;
        SetActorEnableCollision(true);
        bWaitingAfterWorldFall=false;
        Move->StopMovementImmediately();
        Move->ClearAccumulatedForces();
        Move->SetMovementMode(MOVE_Falling);
        LastStableGround=GetActorLocation();
        UE_LOG(LogTemp,Display,TEXT("EBM_WORLD_FALL returned by deliberate input at %s"),*GetActorLocation().ToString());
        return true;
    };
    const auto SearchAround=[&](const FVector& Centre)->bool
    {
        if(TryGround(Centre))return true;
        for(const double D:{150.,350.,750.,1500.})
            for(int32 I=0;I<8;++I)
            {
                const double Angle=I*PI/4.;
                if(TryGround(Centre+FVector(FMath::Cos(Angle)*D,FMath::Sin(Angle)*D,0)))return true;
            }
        return false;
    };
    if(LastStableGround.IsSet()&&SearchAround(LastStableGround.GetValue()))return true;
    for(int32 I=StableGroundHistory.Num()-1;I>=0;--I)
        if(TryGround(StableGroundHistory[I]))return true;
    // Verified native rental-counter spawn, scoped to the High Ridge level family.
    if(GetWorld()->GetOutermost()->GetName().Contains(TEXT("AlpineSkiTradeRivercrestResortArcadeHighRidge"))
       &&SearchAround(FVector(4838,59047,2196.59148)))return true;
    for(TActorIterator<APlayerStart> It(GetWorld());It;++It)
        if(SearchAround(It->GetActorLocation()))return true;
    UE_LOG(LogTemp,Warning,TEXT("EBM_WORLD_FALL no safe support found; deliberately held"));
    return false;
}

'''+x[j:]
    # The native smoke now deliberately invalidates the last checkpoint before return,
    # testing the historical fallback, not only the prior happy path.
    x=x.replace('const bool bReturned = ReturnAfterWorldFall()', '''StableGroundHistory.Add(Ground);
            LastStableGround=FVector(400000.,400000.,-40000.);
            const bool bReturned = ReturnAfterWorldFall()''')
    out[p]=x
    return out
if __name__=='__main__':
    ap=argparse.ArgumentParser(); ap.add_argument('candidate',type=Path);ap.add_argument('--apply',action='store_true'); args=ap.parse_args()
    for p,x in prepare(args.candidate).items():
        if args.apply:p.write_text(x,encoding='utf-8')
        print(('WROTE ' if args.apply else 'CHECKED ')+str(p))

