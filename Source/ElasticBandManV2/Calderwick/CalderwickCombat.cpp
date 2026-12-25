#include "CalderwickVisit.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"

namespace Calderwick
{
    static FVector Turn(const FVector& V,double Angle)
    {
        return V.RotateAngleAxis(Angle,FVector::UpVector);
    }
    static bool Contains(const FStrike& S,const FVector& Pawn)
    {
        const FVector D=Turn(Pawn-S.Centre,-S.Yaw);
        if(D.Z<-.42||D.Z>.86)return false; // Jump a low wave, including the inner rim.
        if(S.bAnnular)
        {
            const double Dist=D.Size2D();
            return Dist>=S.HalfY&&Dist<=S.HalfX;
        }
        return FMath::Abs(D.X)<=S.HalfX&&FMath::Abs(D.Y)<=S.HalfY;
    }
}

bool FCalderwickVisit::Place(Calderwick::FWatch& G,const Calderwick::FRow& Row)
{
    auto* W=Host.GetWorld();
    G.Yaw=Row->GetNumberField(TEXT("yaw"));
    G.Leash=Row->GetNumberField(TEXT("radius"));
    G.bStreet=Row->GetBoolField(TEXT("street"));
    G.Move=Row->GetStringField(TEXT("attack"));
    const bool Boss=G.Move!=TEXT("guard");
    const int32 Level=Row->GetIntegerField(TEXT("level"));
    if(Level<1||Level>1000||G.Leash<=0.||G.Leash>16.)return false;
    const FVector At=World(G.Home);
    FHitResult Floor;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(CalderwickWatchFloor),true,&Host);
    if(!W->LineTraceSingleByProfile(Floor,At+FVector(0,0,65),At-FVector(0,0,48),TEXT("Pawn"),Query)
       ||FMath::Abs(Floor.ImpactPoint.Z-At.Z)>19.||Floor.ImpactNormal.Z<.84)
    {
        UE_LOG(LogTemp,Error,TEXT("Calderwick: missing arena floor for %s"),*Row->GetStringField(TEXT("name")));
        return false;
    }
    const FVector Size=Boss?FVector(121.,121.,205.):FVector(85.,85.,146.);
    const FVector Home=Floor.ImpactPoint+FVector(0.,0.,Size.Z*.5+4.);
    FActorSpawnParameters Args;
    Args.Owner=&Host;
    Args.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;
    AEBMNode* N=W->SpawnActor<AEBMNode>(Home,FRotator(0.,Bearing()+G.Yaw+180.,0.),Args);
    if(!N)return false;
    G.Node=N;
    N->Configure(EEBMKind::Enemy,Row->GetStringField(TEXT("name")),Size,FLinearColor(.25f,.054f,.029f),Level);
    N->SetHome(Home,G.Leash*100.);
    N->Tags.AddUnique(TEXT("EBM_CALDERWICK_COMBAT"));
    // Preserve the target's collision and selection surface. Art follows
    // that exact actor, so death, drops and respawn stay with normal combat.
    N->Shape->SetVisibility(false,false);
    auto Attach=[&](const TCHAR* Key)->UStaticMeshComponent*
    {
        auto* Part=NewObject<UStaticMeshComponent>(N);
        N->AddInstanceComponent(Part);
        Part->SetupAttachment(N->GetRootComponent());
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetAbsolute(false,false,true);
        Part->SetStaticMesh(Models.FindRef(Key));
        Part->SetWorldScale3D(FVector(Boss?1.24:.91));
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->RegisterComponent();
        return Part;
    };
    Attach(TEXT("Watch"));
    if(Boss)Attach(TEXT("Armour"));
    G.Lens=Attach(TEXT("Lens"));
    const TCHAR* Rig=TEXT("Rotor");
    if(G.Move==TEXT("hands"))Rig=TEXT("RigHands");
    else if(G.Move==TEXT("sweep"))Rig=TEXT("RigArray");
    else if(G.Move==TEXT("ring"))Rig=TEXT("RigCoil");
    else if(G.Move==TEXT("salvo"))Rig=TEXT("RigMortar");
    else if(G.Move==TEXT("cross"))Rig=TEXT("RigDirector");
    else if(Boss)return false;
    G.Crown=Attach(Rig);
    return true;
}

void FCalderwickVisit::Leave(AEBMCharacter* H,Calderwick::FWatch& G)
{
    if(auto* N=G.Node.Get())
    {
        if(H)
        {
            H->Aggro.Remove(N);
            if(H->Target.Get()==N)H->Target=nullptr;
            if(H->PendingSpecial.Get()==N)H->PendingSpecial.Reset();
        }
        if(!N->bDepleted)N->ReturnHome();
    }
    G.Warnings.Reset();
    G.Fire=G.Due=G.FlashUntil=0.;
    G.Phase=G.Burst=0;
}

void FCalderwickVisit::Telegraph(Calderwick::FWatch& G,FVector Pawn,FVector At,double Now)
{
    using namespace Calderwick;
    At.Z=G.Home.Z+.046;
    const FVector Delta=Pawn-At;
    const double Aim=FMath::RadiansToDegrees(FMath::Atan2(Delta.Y,Delta.X));
    const double Radius=G.Phase==1?3.3:G.Phase==2?4.35:5.2;
    const double Span=G.Leash-.45;
    G.Warnings.Reset();
    auto Lane=[&](FVector P,double A,double X,double Y)
    {
        G.Warnings.Add(FStrike{P,A,X,Y,false});
    };
    auto Disc=[&](FVector P,double Outer,double Inner=0.)
    {
        G.Warnings.Add(FStrike{P,0.,Outer,Inner,true});
    };
    // Each pattern is fixed at wind-up. No retargeting at the instant of impact.
    const FVector Deck=G.Home+FVector(0,0,.046);
    FVector X=Pawn;
    X.Z=Deck.Z;
    const double Heading=G.Yaw+G.Burst*37.;
    if(G.Move==TEXT("hands"))
    {
        for(int32 I=0;I<=G.Phase;++I)
        {
            const double A=Heading+I*360./(G.Phase+1.);
            Lane(Deck+Turn(FVector(Span*.5,0,0),A),A,Span*.5,.78);
        }
    }
    else if(G.Move==TEXT("sweep"))
    {
        Lane(At+Turn(FVector(3.,0.,0.),Aim),Aim,5.1,1.+G.Phase*.35);
        if(G.Phase==3)Lane(Deck,Aim+90.,Span,.86);
    }
    else if(G.Move==TEXT("cross"))
    {
        for(int32 I=0;I<2;++I)Lane(Deck,Heading+I*90.,Span,.85+G.Phase*.16);
        if(G.Phase>1)Disc(X,1.5+G.Phase*.35);
    }
    else if(G.Move==TEXT("salvo"))
    {
        Disc(X,1.75+G.Phase*.35);
        for(int32 I=0;I<G.Phase;++I)
            Disc(Deck+Turn(FVector(4.7,0.,0.),Heading+I*120.),2.15);
    }
    else
    {
        // A hollow ring means dive inside or back out. Every other cast
        // reverses the safe space and fills the inner disc.
        if(G.Burst%2)Disc(Deck,Span,Radius*.72);
        else Disc(Deck,Radius);
    }
    ++G.Burst;
    G.CastAt=Now;
    G.Fire=Now+(G.Phase==3?1.65:2.15);
    if(auto* N=G.Node.Get())N->NextAttack=FMath::Max(N->NextAttack,float(G.Fire+.45));
}

void FCalderwickVisit::PaintStrike(const Calderwick::FStrike& S,bool bFire,double Alpha)
{
    using namespace Calderwick;
    const TCHAR* Layer=bFire?TEXT("Flash"):TEXT("Amber");
    const double Height=bFire?.44:.046;
    if(!S.bAnnular)
    {
        Mark(Layer,S.Centre,FVector(2.*S.HalfX,2.*S.HalfY,Height),S.Yaw);
        for(int32 I : {-1,1})
            Mark(TEXT("Flash"),S.Centre+Turn(FVector(0,I*S.HalfY*(1.-Alpha),.037),S.Yaw),
                 FVector(2.*S.HalfX,.075,.058),S.Yaw);
        return;
    }
    const int32 Steps=Host.bReducedEffects?24:48;
    if(S.HalfY<=0.)
        Mark(bFire?TEXT("HitDisc"):TEXT("WarnDisc"),S.Centre,FVector(S.HalfX,S.HalfX,Height));
    const double Progress=FMath::Clamp(Alpha,0.,1.);
    const double Width=S.HalfX-S.HalfY;
    const double Mid=(S.HalfX+S.HalfY)*.5;
    for(int32 I=0;I<Steps;++I)
    {
        const double A=I*360./Steps;
        const FVector U=Turn(FVector::ForwardVector,A);
        if(S.HalfY>0.)
            Mark(Layer,S.Centre+U*Mid,FVector(Width,2.*S.HalfX*FMath::Tan(PI/Steps),Height),A);
        // A high-contrast countdown sweeps inward but never closes over
        // the safe centre of an annular strike.
        if(!bFire&&Progress>.03&&Progress<.97)
        {
            const double Radius=FMath::Lerp(S.HalfX,S.HalfY,Progress);
            Mark(TEXT("Flash"),S.Centre+U*Radius+FVector(0.,0.,.038),
                 FVector(.047,2.*PI*Radius/Steps*1.02,.034),A);
        }
        Mark(TEXT("Flash"),S.Centre+U*S.HalfX+FVector(0.,0.,.042),
             FVector(.085,2.*PI*S.HalfX/Steps*1.025,.064),A);
        if(S.HalfY>0.)
            Mark(TEXT("Flash"),S.Centre+U*S.HalfY+FVector(0,0,.042),
                 FVector(.08,2.*PI*S.HalfY/Steps*1.04,.064),A);
    }
}

void FCalderwickVisit::Fight(Calderwick::FWatch& G,AEBMCharacter& H,FVector P,double Now)
{
    auto* N=G.Node.Get();
    if(!N)return;
    const FVector Here=Local(N->GetActorLocation());
    const double Height=P.Z-G.Home.Z;
    if(N->bDepleted||N->HP<=0||Height<-.9||Height>6.||!N->WithinHome(H.GetActorLocation()))
    {
        if(G.Phase||H.Aggro.Contains(N)||H.Target.Get()==N)Leave(&H,G);
        return;
    }
    const bool Boss=G.Move!=TEXT("guard");
    const bool Seen=Visible(H,Here,N);
    // Publishing the files breaks passive tracking in civic squares.
    // Retaliation, existing aggro, vaults and tower attacks are untouched.
    if(!(G.bStreet&&bReleased)&&Seen&&Height<2.8&&FVector::Dist2D(Here,P)<(Boss?7.2:4.65))
        H.Aggro.AddUnique(N);
    const bool Alert=H.Aggro.Contains(N);
    if(G.Crown.IsValid())
    {
        const double Dt=G.LastPose<0.?0.:FMath::Clamp(Now-G.LastPose,0.,.15);
        G.LastPose=Now;
        // Integrate the bearing so switching from a patrol to a cast does
        // not teleport the clock hands or the director's crown.
        const double Wind=G.Fire>Now?FMath::Clamp((Now-G.CastAt)/(G.Fire-G.CastAt),0.,1.):0.;
        const double Speed=Boss?(Alert?42.+28.*G.Phase+Wind*157.:18.):(Alert?270.:55.);
        G.Spin=FMath::Fmod(G.Spin+Speed*Dt,360.);
        G.Crown->SetRelativeRotation(FRotator(0.,G.Spin,0.));
    }
    const double Look=Alert?(H.GetActorLocation()-N->GetActorLocation()).Rotation().Yaw:
        Bearing()+G.Yaw+180.+45.*FMath::Sin(Now*.7+G.Home.Y);
    if(G.Lens.IsValid())G.Lens->SetRelativeRotation(FRotator(0.,Look-N->GetActorRotation().Yaw,0.));
    if(!Alert)
    {
        if(G.Phase)Leave(&H,G);
        return;
    }
    if(!Boss){G.Phase=1;return;}
    const int32 Stage=N->HP*100<=N->MaxHP*33?3:N->HP*100<=N->MaxHP*67?2:1;
    if(Stage!=G.Phase)
    {
        G.Phase=Stage;
        if(G.Fire==0.)G.Due=Now+1.35;
        H.Notify(FString::Printf(TEXT("%s   /   Phase %d"),*N->Label,G.Phase));
    }
    if(G.Fire>0.)
    {
        if(Now<G.Fire)
        {
            for(const auto& S:G.Warnings)PaintStrike(S,false,(Now-G.CastAt)/(G.Fire-G.CastAt));
            return;
        }
        bool Hit=false;
        for(const auto& S:G.Warnings)Hit|=Calderwick::Contains(S,P);
        G.Fire=0.;
        G.Due=Now+6.-.85*G.Phase;
        G.FlashUntil=Now+.26;
        if(Hit&&Seen&&Hurt(H,5+4*G.Phase,N->Label,Now))return;
    }
    if(Now<G.FlashUntil)
    {
        for(const auto& S:G.Warnings)PaintStrike(S,true,1.);
    }
    if(Now>=G.Due&&Seen&&Height<2.8)Telegraph(G,P,Here,Now);
}

void FCalderwickVisit::PoolStep(AEBMCharacter& H,FVector P,double Now)
{
    for(const auto& Pool:Pools)
    {
        const FVector D=Calderwick::Turn(P-Pool.At,-Pool.Yaw);
        if(FMath::Abs(D.Z)>10.||D.SizeSquared2D()>FMath::Square(94.))continue;
        const bool Cold=Isolated.Contains(Pool.Key);
        const auto& R=Pool.HalfSize;
        Mark(Cold?TEXT("Clear"):Pool.bHot?TEXT("Melt"):TEXT("Caustic"),
             Pool.At+FVector(0,0,.029),FVector(2.*R.X,2.*R.Y,.042),Pool.Yaw);
        if(!Cold&&D.Z>-.15&&D.Z<.36&&FMath::Abs(D.X)<R.X&&FMath::Abs(D.Y)<R.Y)
        {
            if(Hurt(H,Pool.Damage,Pool.bHot?TEXT("Steam vent"):TEXT("Chemical spill"),Now))return;
        }
    }
}
