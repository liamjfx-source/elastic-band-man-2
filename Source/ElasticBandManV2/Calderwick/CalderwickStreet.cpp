#include "CalderwickVisit.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#if __has_include("../Environment/EBMDayNightCycle.h")
#include "../Environment/EBMDayNightCycle.h"
#define CALDERWICK_HAS_CLOCK 1
#else
#define CALDERWICK_HAS_CLOCK 0
#endif

namespace Calderwick
{
    bool FStreet::Read(const TArray<TSharedPtr<FJsonValue>>& Points,bool bLoop)
    {
        if(Points.Num()<3||Points.Num()>6000)return false;
        for(auto& V:Points)
        {
            const TArray<TSharedPtr<FJsonValue>>* P=nullptr;
            if(!V->TryGetArray(P)||P->Num()!=2)return false;
            const FVector A((*P)[0]->AsNumber(),(*P)[1]->AsNumber(),0.);
            if(A.ContainsNaN()||A.GetAbsMax()>4000.)return false;
            if(!Path.IsEmpty())
            {
                double Step=FVector::Dist(A,Path.Last());
                if(Step<.02||Step>30.)return false;
                Length+=Step;
            }
            Path.Add(A);
            Distance.Add(Length);
        }
        return Length>5.&&(!bLoop||Path[0].Equals(Path.Last(),.01));
    }

    FVector FStreet::Sample(double S,bool bLoop) const
    {
        const double X=bLoop?FMath::Fmod(S+Length,Length):FMath::Clamp(S,0.,Length);
        int32 A=0,B=Distance.Num()-1;
        while(B>A+1)
        {
            const int32 M=(A+B)/2;
            if(Distance[M]>X)B=M;
            else A=M;
        }
        return FMath::Lerp(Path[A],Path[B],(X-Distance[A])/(Distance[B]-Distance[A]));
    }
}

void FCalderwickVisit::MotorPose(Calderwick::FMotor& Car) const
{
    const auto& Lane=Streets[Car.Street];
    const FVector D=Lane.Sample(Car.S+2.8)-Lane.Sample(Car.S-2.8);
    Car.Forward=D.GetSafeNormal()*double(Car.Direction);
    Car.Pos=Lane.Sample(Car.S)+FVector(Car.Forward.Y,-Car.Forward.X,0.)*(Lane.Half*.5);
}

bool FCalderwickVisit::ReadCivic(const Calderwick::FRow& R)
{
    using namespace Calderwick;
    const TArray<TSharedPtr<FJsonValue>>* Routes=nullptr;
    const TArray<TSharedPtr<FJsonValue>>* Walks=nullptr;
    if(!R->TryGetArrayField(TEXT("traffic"),Routes)||!R->TryGetArrayField(TEXT("walks"),Walks))return false;
    const TArray<TSharedPtr<FJsonValue>>* Workers=nullptr;
    if(!R->TryGetArrayField(TEXT("staff"),Workers)||Workers->Num()!=12)return false;
    for(const auto& Value:*Workers)
    {
        const auto& Row=Value->AsObject();
        const auto& Coords=Row->GetArrayField(TEXT("at"));
        const FString Key=Row->GetStringField(TEXT("key"));
        if(Staff.Contains(Key)||Coords.Num()!=3)return false;
        auto& Person=Staff.FindOrAdd(Key);
        Person.Body.Style=Row->GetIntegerField(TEXT("style"));
        Person.Foot=FVector(Coords[0]->AsNumber(),Coords[1]->AsNumber(),Coords[2]->AsNumber());
        Person.Yaw=Row->GetNumberField(TEXT("yaw"));
        Person.After=Row->GetStringField(TEXT("after"));
        if(Person.Body.Style<0||Person.Body.Style>5||Person.Foot.ContainsNaN())return false;
    }
    ClockYaw=R->GetNumberField(TEXT("clockYaw"));
#if CALDERWICK_HAS_CLOCK
    for(TActorIterator<AEBMDayNightCycle> It(Host.GetWorld());It;++It){Clock=*It;break;}
#endif
    FRandomStream Stream(371025);
    for(const auto& Value:*Routes)
    {
        const auto& Row=Value->AsObject();
        FStreet& Road=Streets.AddDefaulted_GetRef();
        if(!Road.Read(Row->GetArrayField(TEXT("path")),true))return false;
        Road.Half=Row->GetNumberField(TEXT("width"));
        for(auto& S:Row->GetArrayField(TEXT("stops")))Road.Stops.Add(S->AsNumber());
        int32 Num=FMath::Clamp(Row->GetIntegerField(TEXT("count")),1,50);
        if(Host.bReducedEffects)Num=(Num+1)/2;
        for(int32 I=0;I<Num;++I)
        {
            auto& Car=Motors.AddDefaulted_GetRef();
            Car.Street=Streets.Num()-1;
            const bool Bus=!Road.Stops.IsEmpty()&&I%8==0;
            Car.Name=Bus ? TEXT("CivicLine") : I%7==2 ? TEXT("WardenVan") :
                I%3==0 ? TEXT("Cab") : I%3==1 ? TEXT("Maroon") : TEXT("PoolCar");
            if(!Models.Contains(Car.Name))return false;
            Car.S=Road.Length*(I+.19)/Num;
            Car.Direction=I%2==0?1:-1;
            Car.HalfLength=Bus?5.44:Car.Name==TEXT("WardenVan")?2.42:2.12;
            Car.Cruise=(Bus?8.7:Stream.FRandRange(7.8f,11.75f));
            MotorPose(Car);
        }
    }
    for(const auto& Lane:*Walks)
    {
        FPedestrian& Person=Citizens.AddDefaulted_GetRef();
        if(!Person.Walk.Read(Lane->AsArray(),false))return false;
        Person.Pace=Stream.FRandRange(1.05f,1.49f);
        Person.Style=Stream.RandRange(0,5);
        Person.S=Stream.FRand()*Person.Walk.Length;
        Person.Direction=Stream.RandRange(0,1)?1:-1;
        Person.Phase=Person.S;
    }
    return !Streets.IsEmpty();
}

void FCalderwickVisit::Pedestrian(const Calderwick::FPedestrian& W,double Run,FVector Foot,double Yaw,double Gesture)
{
    // Phase is distance-driven. During stance the heel moves backward at
    // the walking speed in body space, keeping it planted in world space.
    const FVector Forward=FRotator(0.,Yaw,0.).Vector();
    const FVector Lateral(-Forward.Y,Forward.X,0.);
    const double Angle=W.Phase*2.*PI;
    const FVector Pelvis=Foot+FVector(0.,0.,.913+.024*Run*FMath::Sin(2.*Angle))
        +Lateral*(.016*Run*FMath::Sin(Angle));
    const FString Style=FString::FromInt(W.Style);
    const FString Body=TEXT("Citizen")+Style;
    const FString Sleeve=TEXT("Coat")+Style;
    const FString Fingers=TEXT("Hand")+Style;
    Mark(*Body,Pelvis,FVector::OneVector,Yaw+Run*4.2*FMath::Sin(Angle));
    auto Link=[&](const TCHAR* Model,FVector A,FVector B)
    {
        const FVector D=B-A;
        const FRotator Aim=D.Rotation();
        Mark(Model,(A+B)*.5,FVector(D.Size()+.025,1.,1.),Aim.Yaw,Aim.Pitch);
    };
    for(int32 Side : {-1,1})
    {
        const double Cycle=FMath::Frac(W.Phase+(Side>0?.5:0.));
        const double Stride=Run*(Cycle<.5?.325-1.3*Cycle:-.325+1.3*(Cycle-.5));
        const double Rise=Cycle<.5?0.:Run*.137*FMath::Sin((Cycle-.5)*2.*PI);
        const FVector Heel=Foot+Side*.11*Lateral+Stride*Forward+FVector(0.,0.,Rise);
        const FVector Ankle=Heel+FVector(0.,0.,.083);
        const FVector Hip=Pelvis+Side*.107*Lateral;
        const FVector Down=(Ankle-Hip).GetSafeNormal();
        const FVector Bend=(Forward-Down*FVector::DotProduct(Down,Forward)).GetSafeNormal();
        const double Reach=FVector::DistSquared(Hip,Ankle);
        const FVector Knee=(Ankle+Hip)*.5+Bend*FMath::Sqrt(FMath::Max(.0,.465*.465-Reach*.25));
        Link(TEXT("Trouser"),Hip,Knee);
        Link(TEXT("Trouser"),Knee,Ankle);
        Mark(TEXT("Boot"),Heel,FVector::OneVector,Yaw);
        const FVector Shoulder=Pelvis+Side*.219*Lateral+FVector(0.,0.,.447);
        const double Swing=Stride*.85;
        FVector Elbow=Shoulder+Side*.044*Lateral-Forward*(.04+Swing*.53)+FVector(0.,0.,-.295);
        FVector Palm=Elbow+Forward*(.125-Swing*.56)+FVector(0.,0.,-.251);
        if(Gesture>0.&&Side>0)
        {
            const double Raise=Gesture*.71;
            Elbow=Shoulder+.045*Lateral+.296*(FMath::Sin(Raise-.13)*Forward-
                          FVector::UpVector*FMath::Cos(Raise-.13));
            const double Reach=Gesture*1.85+.46;
            Palm=Elbow+.28*(Forward*FMath::Sin(Reach)-FVector::UpVector*FMath::Cos(Reach));
        }
        Link(*Sleeve,Shoulder,Elbow);
        Link(*Sleeve,Elbow,Palm);
        Mark(*Fingers,Palm,FVector::OneVector,Yaw,-74.+(Side>0?Gesture*99.:0.));
    }
}

void FCalderwickVisit::HighStreet(FVector Pawn,double Now)
{
    if(Pawn.X< -70.||Pawn.X>2740.||FMath::Abs(Pawn.Y)>1160.||Pawn.Z< -9.)
    {
        LastRoadTime=-1.;
        return;
    }
    // Hold the clock at noon until the combined world's authoritative clock
    // is present. No independent clock, directional light or weather owner.
    double Hour=12.;
#if CALDERWICK_HAS_CLOCK
    if(const auto* Cycle=Cast<AEBMDayNightCycle>(Clock.Get()))Hour=Cycle->GetHour();
#endif
    for(int32 Hand=0;Hand<2;++Hand)
    {
        const double T=Hour*(Hand?360.:30.);
        const double Arm=Hand?5.57:4.07;
        const FVector Axis=FVector(-1.,0.,0.).RotateAngleAxis(ClockYaw,FVector::UpVector);
        const FVector Tip=FRotator(90.-T,ClockYaw-90.,0.).Vector();
        const FRotator Aim=Tip.Rotation();
        Mark(TEXT("ClockHand"),ClockFace+Axis*(.055+.088*Hand)+Tip*(Arm*.46),
             FVector(Arm,Hand?.187:.328,.107),Aim.Yaw,Aim.Pitch);
    }
    for(const auto& Pair:Staff)
    {
        const auto& Person=Pair.Value;
        const FVector Delta=Pawn-Person.Foot;
        if(Delta.SizeSquared()>FMath::Square(Host.bReducedEffects?43.:85.))continue;
        const double Age=Now-Person.Spoken;
        const double Gesture=FMath::Clamp(Age/.32,0.,1.)*FMath::Clamp((3.-Age)/.54,0.,1.)*
                               (.84+.16*FMath::Sin(Age*5.6));
        const double Turn=Delta.SizeSquared()<36.?
            FMath::Clamp(FMath::FindDeltaAngleDegrees(Person.Yaw,Delta.Rotation().Yaw),-46.,46.):0.;
        Pedestrian(Person.Body,0.,Person.Foot,Person.Yaw+Turn,Gesture);
    }
    for(const auto& Board:Boards)
    {
        if(FVector::DistSquared(Pawn,Board.At)>FMath::Square(225.))continue;
        if(bReleased)
        {
            // A continuous green line replaces three pulsing broken bars.
            Mark(TEXT("Clear"),Board.At,FVector(.027,2.226,.105),Board.Yaw);
            continue;
        }
        const double Width=.315+.221*(.5+.5*FMath::Sin(Now*2.8));
        for(int32 I=-1;I<=1;++I)
        {
            const FVector Span=FVector(0.,I*.744,0.).RotateAngleAxis(Board.Yaw,FVector::UpVector);
            Mark(TEXT("Melt"),Board.At+Span,FVector(.027,Width,.105),Board.Yaw);
        }
    }
    const double Dt=LastRoadTime<0.?0.:FMath::Clamp(Now-LastRoadTime,0.,.12);
    LastRoadTime=Now;
    // Traffic is kinematic scenery. Vehicles yield on their own left lane
    // and stop for the hero. They never push a character off the pavement.
    for(int32 I=0;I<Motors.Num();++I)
    {
        auto& M=Motors[I];
        const auto& Road=Streets[M.Street];
        double Free=65.;
        auto Yield=[&](FVector Obstacle,double Width,double Extra)
        {
            const FVector Rel=Obstacle-M.Pos;
            if(FMath::Abs(Rel.Z)>3.2||Rel.SizeSquared2D()>65.*65.)return;
            const double Along=FVector::DotProduct(Rel,M.Forward);
            const double Side=FMath::Abs(Rel.X*M.Forward.Y-Rel.Y*M.Forward.X);
            if(Along>0.&&Side<Width)Free=FMath::Min(Free,Along-Extra-M.HalfLength);
        };
        Yield(Pawn,1.82,1.35);
        for(int32 J=0;J<Motors.Num();++J)
        {
            if(I==J)continue;
            const auto& Other=Motors[J];
            if(M.Street==Other.Street&&M.Direction!=Other.Direction)continue;
            const double Alignment=FVector::DotProduct(M.Forward,Other.Forward);
            if(M.Street!=Other.Street&&I<J&&FMath::Abs(Alignment)<.73)continue;
            Yield(Other.Pos,2.54,Other.HalfLength+1.8);
        }
        double ToStop=1.e6;
        if(M.Name==TEXT("CivicLine"))
        {
            for(double Stop:Road.Stops)
            {
                if(FMath::Abs(Stop-M.LastStop)<.5)continue;
                const double Ahead=FMath::Fmod(Stop-M.S+Road.Length,Road.Length);
                if(Ahead<.27)
                {
                    M.LastStop=Stop;
                    M.HoldUntil=Now+6.;
                    M.S=Stop;
                    M.Speed=0.;
                }
                else ToStop=FMath::Min(ToStop,Ahead);
            }
        }
        const double Gap=FMath::Max(0.,FMath::Min(Free,ToStop));
        const double Desired=Now<M.HoldUntil?0.:FMath::Min(M.Cruise,FMath::Sqrt(7.*Gap));
        M.Speed+=FMath::Clamp(Desired-M.Speed,-Dt*5.4,Dt*2.4);
        if(Free<.24)M.Speed=0.;
        M.S=FMath::Fmod(M.S+Road.Length+M.Direction*FMath::Min(Gap,M.Speed*Dt),Road.Length);
        MotorPose(M);
        if((M.Pos-Pawn).SizeSquared2D()<FMath::Square(Host.bReducedEffects?265.:724.))
            Mark(*M.Name,M.Pos+FVector(0.,0.,.021),FVector::OneVector,M.Forward.Rotation().Yaw);
    }

    for(int32 I=0;I<Citizens.Num();++I)
    {
        if(Host.bReducedEffects&&I%2)continue;
        if((Hour<5.5||Hour>22.3)&&I%3!=0)continue;
        auto& Walker=Citizens[I];
        const auto& Road=Walker.Walk;
        const FVector Foot=Road.Sample(Walker.S,false)+FVector(0.,0.,.085);
        if(FVector::DistSquared(Foot,Pawn)>FMath::Square(Host.bReducedEffects?78.:162.))continue;
        const double Ahead=FMath::Clamp(Walker.S+Walker.Direction*.21,0.,Road.Length);
        const FVector Tangent=(Road.Sample(Walker.S+.3,false)-Road.Sample(Walker.S-.3,false)).GetSafeNormal()*double(Walker.Direction);
        const bool Blocked=(Road.Sample(Ahead,false)-Pawn).SizeSquared()<1.18;
        const bool Moving=Now>=Walker.TurnTime&&!Blocked;
        Pedestrian(Walker,Moving?1.:0.,Foot,Tangent.Rotation().Yaw);
        if(!Moving)continue;
        Walker.S+=Dt*Walker.Pace*Walker.Direction;
        Walker.Phase+=Dt*Walker.Pace/1.3;
        if(Walker.S<0.||Walker.S>=Road.Length)
        {
            Walker.S=FMath::Clamp(Walker.S,0.,Road.Length);
            Walker.TurnTime=Now+1.24;
            Walker.Direction*=-1;
        }
    }
}

#undef CALDERWICK_HAS_CLOCK
