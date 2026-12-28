#include "FS01.h"
#include "FS01Trip.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/PlayerController.h"

void AFS01Guide::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !PlayerOwner || !GEngine) return;
    const auto* Visitor=Cast<AFS01Visitor>(PlayerOwner->GetPawn());
    if (!Visitor || !Visitor->Trip) return;
    const FFS01Trip& T=*Visitor->Trip;
    const float W=Canvas->ClipX,H=Canvas->ClipY;
    const float S=FMath::Max(.42f,FMath::Min(W/1320.f,H/760.f));
    auto Ink=[](uint8 R,uint8 G,uint8 B,uint8 A=255){return FLinearColor::FromSRGBColor(FColor(R,G,B,A));};
    const FLinearColor Paper=Ink(244,246,230),Green=Ink(111,239,191),Sun=Ink(255,207,94);
    const FLinearColor Dark=Ink(8,31,51,237),Sea=Ink(21,69,97),Hint=Ink(177,213,221);
    UFont* Font=GEngine->GetMediumFont();
    auto Label=[&](const FString& Copy,float X,float Y,float Size,FLinearColor Colour,float Width=0.f,bool Centre=false)
    {
        float Tw=0,Th=0;
        GetTextSize(Copy,Tw,Th,Font,1.f);
        const float K=Width>0.f?FMath::Min(Size*S,Width/FMath::Max(1.f,Tw)):Size*S;
        DrawText(Copy,Colour,Centre?X-.5f*Tw*K:X,Y,Font,K);
    };
    if (!T.bLoaded)
    {
        DrawRect(Dark,0,0,W,H);
        Label(TEXT("Four Shores   /   Walk paused. Check the candidate guide and map."),W*.5f,H*.47f,1.6f,Paper,W*.9f,true);
        return;
    }
    if (T.bQuiet) return;
    if (T.View!=INDEX_NONE)
    {
        DrawRect(Dark,0,H-48*S,W,48*S);
        Label(T.CameraLabels[T.View],24*S,H-35*S,1.4f,Sun,W*.4f);
        Label(TEXT("Left / Right   change view       N   light       H   hide       G   walk"),W*.46f,H-34*S,1.2f,Paper,W*.53f);
        return;
    }
    const FVector Here=Visitor->GetActorLocation();
    auto Meter=[&](FVector P){return int32(FMath::RoundToInt(FVector::Dist2D(P,Here)/100.));};
    if (T.bMap)
    {
        DrawRect(Dark,0,0,W,H);
        const float MQ=FMath::Min((W-398*S)/264000.f,(H-140*S)/208000.f);
        const float Width=264000*MQ,Height=208000*MQ;
        const float Left=(W-Width-340*S)*.5f,Top=(H-Height)*.5f;
        auto Locate=[&](const FVector& P)
        {
            return FVector2D(Left+(P.Y+132000.)*MQ,Top+(104000.-P.X)*MQ);
        };
        auto Dot=[&](FVector At,float Radius,FLinearColor C)
        {
            const auto Point=Locate(At);
            DrawRect(C,float(Point.X)-Radius*S,float(Point.Y)-Radius*S,Radius*S*2,Radius*S*2);
        };
        DrawRect(Sea,Left,Top,Width,Height);
        Label(TEXT("FOUR SHORES    /    walking atlas"),Left,Top-47*S,1.55f,Paper,Width*.78f);
        Label(TEXT("NORTH   ^"),Left+Width-87*S,Top-40*S,1.f,Sun,85*S);
        // Scanline fills come from the same three coast outlines as the world.
        // Paths remain readable while viewing the directory on a small screen.
        for (const auto& Line : T.Lines)
        {
            if (Line.Mode!=TEXT("shore")) continue;
            const FLinearColor Land=Line.Name==TEXT("Mill Island")?Ink(99,145,80):Ink(52,100,90);
            TArray<float> Xs;
            for (int32 K=0;K<210;++K)
            {
                Xs.Reset();
                const float Y=Top+(K+.5f)*Height/210.f;
                for (int32 I=1; I<Line.Points.Num(); ++I)
                {
                    const FVector2D A=Locate(Line.Points[I-1]),B=Locate(Line.Points[I]);
                    if ((A.Y>Y)!=(B.Y>Y)) Xs.Add(float(A.X+(Y-A.Y)*(B.X-A.X)/(B.Y-A.Y)));
                }
                Xs.Sort();
                for (int32 I=1;I<Xs.Num();I+=2)
                    DrawRect(Land,Xs[I-1],Top+K*Height/210.f,Xs[I]-Xs[I-1],Height/210.f+.7f);
            }
        }
        for (const auto& Line : T.Lines)
        {
            const bool Coast=Line.Mode==TEXT("shore");
            if (Line.Mode==TEXT("air_taxi")) continue;
            const bool Route=Line.Mode.StartsWith(TEXT("road")) || Line.Mode==TEXT("runway");
            const FLinearColor Tint=Coast?Green:Line.Mode==TEXT("passenger_rail")?Sun:
                Line.Mode==TEXT("boat")?Ink(101,207,242):Route?Paper:Ink(133,174,166);
            for (int32 I=1;I<Line.Points.Num();++I)
            {
                const auto A=Locate(Line.Points[I-1]),B=Locate(Line.Points[I]);
                DrawLine(float(A.X),float(A.Y),float(B.X),float(B.Y),Tint,FMath::Max(1.f,S*(Route?2.35f:1.15f)));
            }
        }
        for (const auto& Pin : T.Pins) Dot(Pin.Point,2.2f,Paper);
        for (const auto& Stop : T.Stops)
            if (Stop.Kind==TEXT("stamp")) Dot(Stop.Point,4.8f,T.Stamps.Contains(Stop.Data)?Green:Sun);
        auto District=[&](const TCHAR* Text,double E,double N)
        {
            const auto C=Locate(FVector(N,E,0.));
            DrawRect(Dark,float(C.X)-73*S,float(C.Y)-12*S,146*S,24*S);
            Label(Text,float(C.X),float(C.Y)-9*S,1.07f,Paper,137*S,true);
        };
        District(TEXT("CALDERWICK"),-76400,80600);
        District(TEXT("MERIDIAN SPIRES"),75400,79500);
        District(TEXT("BELLFORD"),-65800,-52600);
        District(TEXT("RIVERCREST"),77400,-63500);
        District(TEXT("MILL ISLAND"),9600,13000);
        const FString& Chosen=T.Book[T.Page];
        const auto* Target=T.Stop(Chosen);
        if (!Target) return;
        Dot(Target->Point,8.f,Dark);
        Dot(Target->Point,6.f,Sun);
        Dot(Here,6.8f,Dark);
        Dot(Here,4.7f,Green);
        const float X=Left+Width+24*S,BW=298*S;
        Label(TEXT("DESTINATIONS"),X,Top,1.36f,Green,BW);
        const int32 First=FMath::Clamp(T.Page-4,0,FMath::Max(0,T.Book.Num()-9));
        for (int32 I=First;I<FMath::Min(First+9,T.Book.Num());++I)
        {
            const auto* Row=T.Stop(T.Book[I]);
            if (!Row) continue;
            const float Y=Top+(46+(I-First)*34)*S;
            if (I==T.Page) DrawRect(Sun,X-6*S,Y-5*S,BW,30*S);
            const FString Prefix=Row->Kind==TEXT("shop")?Row->Id+TEXT("  "):TEXT("");
            Label(Prefix+Row->Caption,X,Y,1.14f,I==T.Page?Dark:Paper,BW-14*S);
        }
        const float Y=Top+Height-206*S;
        Label(FString::Printf(TEXT("%d m    /    straight line"),Meter(Target->Point)),X,Y,1.17f,Sun,BW);
        const auto* Room=T.Rooms.Find(Chosen);
        FString Info=Room?Room->Hours+TEXT("    ")+Room->Item:T.Prompt(int32(Target-T.Stops.GetData()));
        Label(Info,X,Y+25*S,1.08f,Paper,BW);
        Label(FString::Printf(TEXT("Stamps   %d / 4      Bag   %d"),T.Stamps.Num(),T.Purchases.Num()),X,Y+66*S,1.13f,Green,BW);
        Label(TEXT("Left / Right     choose a stop"),X,Y+116*S,1.05f,Hint,BW);
        Label(TEXT("Page Up / Down     jump eight"),X,Y+140*S,1.05f,Hint,BW);
        Label(TEXT("Enter   mark      M   back"),X,Y+169*S,1.19f,Paper,BW);
        Label(TEXT("Mint   you       Gold   destination and stamps       White   landmarks"),Left,Top+Height+18*S,1.16f,Hint,Width);
        return;
    }
    const FVector To=T.GuidePoint()-Here;
    const double Bearing=FMath::DegreesToRadians(To.Rotation().Yaw-PlayerOwner->GetControlRotation().Yaw);
    const FVector2D Dir(FMath::Sin(Bearing),-FMath::Cos(Bearing));
    const FVector2D Across(-Dir.Y,Dir.X);
    const FVector2D Mid(56*S,52*S);
    DrawRect(Dark,22*S,22*S,431*S,65*S);
    const FVector2D Tip=Mid+Dir*(15*S);
    for (int32 K : {-1,1})
    {
        const auto End=Mid-Dir*(10*S)+Across*(K*10*S);
        DrawLine(float(End.X),float(End.Y),float(Tip.X),float(Tip.Y),Sun,3*S);
    }
    Label(T.Destination(),85*S,32*S,1.32f,Paper,352*S);
    Label(FString::Printf(TEXT("%d m direct     M   change destination"),Meter(T.GuidePoint())),85*S,58*S,1.05f,Sun,344*S);
    DrawRect(Dark,W-391*S,22*S,369*S,65*S);
    Label(FString::Printf(TEXT("%d coins     %d logs     %d timber     %d/4 stamps"),
          T.Coins,T.Logs,T.Timber,T.Stamps.Num()),W-379*S,32*S,1.2f,Paper,340*S);
    const FString Bag=(T.Cap.IsEmpty()?FString(TEXT("Visitor")):T.Cap)+TEXT("    ")+T.Shoes+
        (T.bBike?TEXT("   /   Scooter"):TEXT("   /   On foot"));
    Label(Bag,W-379*S,58*S,1.05f,Green,344*S);
    if (T.Seconds<T.Until)
    {
        DrawRect(Dark,W*.5f-389*S,H-166*S,778*S,44*S);
        Label(T.Notice,W*.5f,H-154*S,1.18f,Paper,743*S,true);
    }
    if (T.At!=INDEX_NONE)
    {
        DrawRect(Sun,W*.5f-259*S,H-112*S,518*S,46*S);
        Label(FString(TEXT("E   /   "))+T.Prompt(T.At),W*.5f,H-100*S,1.28f,Dark,488*S,true);
    }
    DrawRect(Dark,0,H-42*S,W,42*S);
    Label(TEXT("WASD   walk      Shift   run      Space   jump      E   use      M   atlas      G   views      N   lighting      H   hide      Home   camp"),
          W*.5f,H-31*S,1.14f,Paper,W*.95f,true);
}
