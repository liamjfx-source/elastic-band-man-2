#include "EBMUnifiedAtlas.h"
#include "EBMMiniMapTravel.h"
#include "EBMWorld.h"
#include "EBMCityCartography.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "UnrealClient.h"
#include "HAL/PlatformMisc.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace {
using P=FVector2D;
using Kind=EEBMCityMapKind;
P XY(const FVector& V){return P(V.X,V.Y);}
const FLinearColor Ink(.96,.98,.94),Dark(.035,.060,.068),Gold(1.,.81,.27),Mint(.28,.94,.78),Blue(.035f,.29f,.52f);
FLinearColor FeatureColor(Kind K)
{
 return K==Kind::Building?FLinearColor(.61f,.49f,.35f):K==Kind::Road?FLinearColor(.70f,.67f,.50f):K==Kind::Footpath?FLinearColor(.85f,.78f,.55f):K==Kind::Rail?FLinearColor(.67,.46,.76):Gold;
}
FLinearColor ActualFeatureColor(const FEBMCityMapFeature& F)
{
 const FString C=F.Category.ToString();
 if(C==TEXT("PisteGreen"))return FLinearColor(.28,.80,.37);
 if(C==TEXT("PisteBlue"))return FLinearColor(.24,.59,.95);
 if(C==TEXT("PisteRed"))return FLinearColor(.93,.35,.29);
 if(C==TEXT("PisteBlack"))return FLinearColor(.18,.20,.24);
 if(C==TEXT("WaterChannel"))return Blue;
 if(C==TEXT("SkiLift"))return FLinearColor(.67,.79,.85);
 if(C==TEXT("Coaster"))return FLinearColor(.87,.53,.32);
 return FeatureColor(F.Kind);
}
FLinearColor PinColor(const FEBMCityMapFeature& F)
{
 const FString C=F.Category.ToString(),L=F.Label;
 if(C.Contains(TEXT("Health"))||L.Contains(TEXT("Hospital")))return FLinearColor(1.,.39,.38);
 if(C.Contains(TEXT("Shop"))||C.Contains(TEXT("Fuel")))return FLinearColor(1.,.79,.29);
 if(C.Contains(TEXT("Sport"))||L.Contains(TEXT("Ride"))||L.Contains(TEXT("Ski")))return FLinearColor(.37,.85,1.);
 return Mint;
}
FString ClosestPlace(UWorld* W,P At,double& Dist)
{
 FString Label;Dist=MAX_dbl;
 for(const auto& F:EBMCityCartography::Get(W))if(F.Kind==Kind::Landmark){
   const double D=P::DistSquared(At,XY(F.Center));
   if(D<Dist){Dist=D;Label=F.Label;}
 }
 Dist=FMath::Sqrt(Dist);return Label;
}
}

void AEBMController::ResetUnifiedAtlas(bool Whole)
{
 AtlasZoom=Whole?1.:12.;
 if(APawn* Hero=GetPawn())AtlasCenter=XY(Hero->GetActorLocation());
 else AtlasCenter=P::ZeroVector;
 bAtlasInitialized=true;
 DevAtlasTarget.Reset();DevAtlasNotice.Reset();
}
void AEBMController::PanUnifiedAtlas(P Delta)
{
 if(!bMiniMapExpanded||EBMAtlas::Legacy())return;
 if(!bAtlasInitialized)ResetUnifiedAtlas();
 int32 W,H;GetViewportSize(W,H);
 const EBMAtlas::FView V(FEBMMiniMapOverview(W,H),GetWorld(),AtlasCenter,AtlasZoom);
 AtlasCenter=V.Center+P(-Delta.X,Delta.Y)/V.Scale;
 AtlasCenter=EBMAtlas::FView(FEBMMiniMapOverview(W,H),GetWorld(),AtlasCenter,AtlasZoom).Center;
}
void AEBMController::ZoomUnifiedAtlas(double Steps,P Pointer)
{
 if(!bMiniMapExpanded||EBMAtlas::Legacy()||FMath::IsNearlyZero(Steps))return;
 if(!bAtlasInitialized)ResetUnifiedAtlas();
 int32 W,H;GetViewportSize(W,H);const FEBMMiniMapOverview O(W,H);
 const EBMAtlas::FView Before(O,GetWorld(),AtlasCenter,AtlasZoom);
 if(!Before.OnMap(Pointer))Pointer=Before.Mid;
 const P Anchored=Before.Unplot(Pointer);
 AtlasZoom=FMath::Clamp(AtlasZoom*FMath::Pow(1.33,FMath::Clamp(Steps,-20.,20.)),1.,45.);
 const EBMAtlas::FView After(O,GetWorld(),Before.Center,AtlasZoom);
 AtlasCenter=After.Center+Anchored-After.Unplot(Pointer);
 AtlasCenter=EBMAtlas::FView(O,GetWorld(),AtlasCenter,AtlasZoom).Center;
}
void AEBMController::ClickUnifiedAtlas(P Click,const FEBMMiniMapOverview& O)
{
 if(!bAtlasInitialized)ResetUnifiedAtlas();
 const EBMAtlas::FView V(O,GetWorld(),AtlasCenter,AtlasZoom);
 if(O.IsClose(Click)){bMiniMapExpanded=false;DevAtlasTarget.Reset();DevAtlasNotice.Reset();return;}
 if(V.OnControl(O,Click,0)){ZoomUnifiedAtlas(1.,V.Mid);return;}
 if(V.OnControl(O,Click,1)){ZoomUnifiedAtlas(-1.,V.Mid);return;}
 if(V.OnControl(O,Click,2)){ResetUnifiedAtlas(true);return;}
 if(V.OnControl(O,Click,3)){ResetUnifiedAtlas();return;}
 if(FEBMDevAtlas::Enabled(GetWorld())&&FEBMDevAtlas::OnButton(O,Click)){
   MiniMapRegionDetail=FEBMDevAtlas::Tab;
   ClickDeveloperAtlas(FEBMDevAtlas::Button(O),O);
   MiniMapRegionDetail=0;
   return;
 }
 if(!V.OnMap(Click))return;
 if(AtlasPin.IsSet()&&P::DistSquared(Click,V.Plot(AtlasPin.GetValue()))<FMath::Square(12.)){
   AtlasPin.Reset();AtlasPinLabel.Reset();DevAtlasTarget.Reset();DevAtlasNotice.Reset();return;
 }
 P WorldAt=V.Unplot(Click);
 const FEBMCityMapFeature* Chosen=nullptr;double Best=FMath::Square(18.);
 for(const auto& F:EBMCityCartography::Get(GetWorld()))if(F.Kind==Kind::Landmark){
   const double D=P::DistSquared(Click,V.Plot(XY(F.Center)));
   if(D<Best){Best=D;Chosen=&F;}
 }
 if(Chosen)WorldAt=XY(Chosen->Center);
 const FEBMDevAtlas D(O,GetWorld());double Elev;
 if(!D.Land(WorldAt,Elev)||D.Water(WorldAt)){DevAtlasTarget.Reset();DevAtlasNotice=TEXT("Choose dry ground.");return;}
 AtlasPin=WorldAt;AtlasPinLabel=Chosen?Chosen->Label:FString(TEXT("Map pin"));
 if(FEBMDevAtlas::Enabled(GetWorld()))DevAtlasTarget=WorldAt;
 DevAtlasNotice.Reset();
 // Pins are visual only. No movement is queued.
}

void AEBMHUD::DrawUnifiedAtlas(const AEBMCharacter& Hero)
{
 auto* PC=Cast<AEBMController>(GetOwningPlayerController());
 if(!Canvas||!PC)return;
 if(!PC->bAtlasInitialized)PC->ResetUnifiedAtlas();
 const FEBMMiniMapOverview O(Canvas->ClipX,Canvas->ClipY);
 const EBMAtlas::FView V(O,GetWorld(),PC->AtlasCenter,PC->AtlasZoom);
 const FEBMDevAtlas Base(O,GetWorld());
 const P Here=XY(Hero.GetActorLocation());
 auto* Font=GEngine->GetSmallFont();
 DrawRect(FLinearColor(.006,.012,.02,.94),0,0,Canvas->ClipX,Canvas->ClipY);
 DrawRect(Mint,O.Left-2,O.Top-2,O.Width+4,O.Height+4);
 DrawRect(Dark,O.Left,O.Top,O.Width,O.Height);
 DrawRect(FLinearColor(.045f,.085f,.10f),V.TL.X,V.TL.Y,V.BR.X-V.TL.X,V.BR.Y-V.TL.Y);
 DrawText(TEXT("BLACKWATER  /  WORLD MAP"),Gold,O.Left+15,O.Top+9,Font,1.02);
 double NearDist;const FString Near=ClosestPlace(GetWorld(),Here,NearDist);
 FString PlaceText=Near.IsEmpty()?FString(TEXT("You are here")):FString::Printf(TEXT("Near %s | %d m"),*Near,static_cast<int32>(FMath::RoundToInt(NearDist/100.)));
 if(O.Width<650.&&PlaceText.Len()>29)PlaceText=PlaceText.Left(26)+TEXT("...");
 DrawText(PlaceText,Ink,O.Left+15,O.Top+29,Font,.91);
 auto Button=[&](P C,const FString& Label,const FLinearColor& Col){
   DrawRect(FLinearColor(.20,.29,.30),C.X-21,C.Y-17,42,34);
   DrawRect(FLinearColor(.08,.14,.16),C.X-20,C.Y-16,40,32);
   float A=0,B=0;GetTextSize(Label,A,B,Font,.9f);DrawText(Label,Col,C.X-A*.5,C.Y-B*.5,Font,.9f);
 };
 Button(O.CloseButton(),TEXT("X"),Ink);Button(V.Control(O,0),TEXT("+"),Mint);Button(V.Control(O,1),TEXT("-"),Mint);
 Button(V.Control(O,2),TEXT("ALL"),Ink);Button(V.Control(O,3),TEXT("ME"),Gold);
 TArray<FCanvasUVTri> Tris;Tris.Reserve(10000);
 auto Quad=[&](P A,P B,P C,P D,FLinearColor Color){
   TArray<P,TInlineAllocator<16>> Poly,Next;Poly.Add(A);Poly.Add(B);Poly.Add(C);Poly.Add(D);
   for(int Side=0;Side<4&&Poly.Num();Side++){
     auto Edge=[&](P Q){switch(Side){case 0:return Q.X-V.TL.X;case 1:return V.BR.X-Q.X;case 2:return Q.Y-V.TL.Y;default:return V.BR.Y-Q.Y;}};
     Next.Reset();P Last=Poly.Last();double G=Edge(Last);
     for(P Q:Poly){const double H=Edge(Q);if((G<0)!=(H<0))Next.Add(Last+(Q-Last)*(G/(G-H)));if(H>=0)Next.Add(Q);Last=Q;G=H;}
     Swap(Poly,Next);
   }
   for(int I=2;I<Poly.Num();++I){
     FCanvasUVTri T{};T.V0_Pos=Poly[0];T.V1_Pos=Poly[I-1];T.V2_Pos=Poly[I];T.V0_Color=T.V1_Color=T.V2_Color=Color;Tris.Add(T);
   }
 };
 auto Tile=[&](double X,double Y,double W,double H,FLinearColor C){Quad(V.Plot(P(X,Y)),V.Plot(P(X+W,Y)),V.Plot(P(X+W,Y+H)),V.Plot(P(X,Y+H)),C);};
 const P Lo=V.Unplot(V.BR),Hi=V.Unplot(V.TL);
 const double X0=Hi.X,X1=Lo.X,Y0=Lo.Y,Y1=Hi.Y;
 using namespace EBMMiniMapTerrain;
 // Adaptive cell size: preserve close-up path/building detail without world-size per-frame raster work.
 for(const FHeightGrid* G:{&HomeGrid,&RidgeGrid,Base.bNorth?&NorthGrid:nullptr,Base.bEast?&EastGrid:nullptr}){
   if(!G)continue;
   const double Step=FMath::Clamp(5./V.Scale,320.,double(G->Step));
   const double A=FMath::Max(double(G->X0),X0),B=FMath::Min(G->X1(),X1),C=FMath::Max(double(G->Y0),Y0),D=FMath::Min(G->Y1(),Y1);
   for(double Y=C;Y<D;Y+=Step)for(double X=A;X<B;X+=Step){
     const double DX=FMath::Min(Step,B-X),DY=FMath::Min(Step,D-Y),H=G->Height(X+DX*.5,Y+DY*.5);
     const double Relief=(G->Height(X+DX,Y+DY)-G->Height(X,Y))/FMath::Max(120.,DX+DY);
     float Snow=FMath::Clamp(float((H-6500.)/3300.),0.f,1.f);
     if(Base.bNorth){
         auto Oval=[&](double CX,double CY,double RX,double RY){return FMath::Sqrt(FMath::Square((X-CX)/RX)+FMath::Square((Y-CY)/RY));};
         const double Weight=FMath::Min3(Oval(-2800,66200,13400,11900),Oval(-19400,73100,22300,14400),Oval(-31900,77000,16000,15600));
         const float Fade=FMath::Clamp(float((1.23-Weight)/.52),0.f,1.f)*FMath::Clamp(float((Y-57500)/2150.),0.f,1.f);
         Snow=FMath::Max(Snow,.88f*Fade);
     }
     const float Sand=G==&EastGrid?FMath::Clamp(float((X-181000.)/26000.),0.f,1.f)*FMath::Clamp(float((73000.-Y)/25000.),0.f,1.f):0.f;
     const float Grain=.5f+.5f*FMath::Sin(float(X*.00081+Y*.00047))*FMath::Cos(float(Y*.00062-X*.00031));
     FLinearColor Color=FMath::Lerp(FLinearColor(.075f,.17f,.085f),FLinearColor(.14f,.25f,.12f),Grain*.7f);
     Color=FMath::Lerp(Color,FLinearColor(.56,.41,.23),Sand);
     Color=FMath::Lerp(Color,FLinearColor(.78,.85,.86),Snow);
     Color*=FMath::Clamp(float(1.+Relief*.48),.72f,1.24f);Color.A=1.;
     Tile(X,Y,DX,DY,Color);
   }
 }
 auto Ribbon=[&](P A,P B,double Half,FLinearColor C){const P D=(B-A).GetSafeNormal(),S(-D.Y*Half,D.X*Half);Quad(V.Plot(A+S),V.Plot(B+S),V.Plot(B-S),V.Plot(A-S),C);};
 Ribbon(P(7600,-6600),P(7600,6600),605.,Blue);
 if(Base.bNorth)for(double Y=6600;Y<126600;Y+=500){
     const double Y2=FMath::Min(126600.,Y+500.);
     auto Half=[](double A){const double Q=FMath::Clamp((A-6600.)/4000.,0.,1.);return .96*(600.+Q*Q*(3.-2.*Q)*(170.+125.*FMath::Sin((A-6600.)/13700.)));};
     const double A=Base.RiverX(Y),B=Base.RiverX(Y2),WA=Half(Y),WB=Half(Y2);
     Quad(V.Plot(P(A-WA,Y)),V.Plot(P(B-WB,Y2)),V.Plot(P(B+WB,Y2)),V.Plot(P(A+WA,Y)),Blue);
 }
 if(Base.bEast){
   const P Lake(168300,65100);
   for(int I=0;I<48;++I){
     auto E=[&](int J){const double T=J*2.*PI/48.;return Lake+P(FMath::Cos(T)*3100,FMath::Sin(T)*2450);};
     Quad(V.Plot(Lake),V.Plot(E(I)),V.Plot(E(I+1)),V.Plot(Lake),Blue);
   }
 }
 const auto& Features=EBMCityCartography::Get(GetWorld());
 for(int Pass=0;Pass<2;Pass++)for(const auto& F:Features){
   if(F.Kind==Kind::Landmark||(F.Kind==Kind::Building)!=(Pass==1))continue;
   const P A=V.Plot(XY(F.Corners[0])),B=V.Plot(XY(F.Corners[1])),C=V.Plot(XY(F.Corners[2])),D=V.Plot(XY(F.Corners[3]));
   const P Mid=(A+B+C+D)*.25;
   auto Out=[&](P Q){return Q+(Q-Mid).GetSafeNormal()*.75;};
   if(F.Kind==Kind::Building){
     Quad(Out(A),Out(B),Out(C),Out(D),FLinearColor(.08f,.11f,.09f));
     Quad(A,B,C,D,ActualFeatureColor(F));
   }else{
     // No dark outline per segment. Slight overlap keeps the stitched network continuous.
     const P Axis=((B+C)-(A+D)).GetSafeNormal();
     const P Side=(A-D).GetSafeNormal();
     const double W=FMath::Max(.0,(1.35-FMath::Min(P::Distance(A,D),P::Distance(B,C)))*.5);
     Quad(A-Axis*.8+Side*W,B+Axis*.8+Side*W,C+Axis*.8-Side*W,D-Axis*.8-Side*W,ActualFeatureColor(F));
   }
 }
 Canvas->K2_DrawTriangle(nullptr,MoveTemp(Tris));
 TArray<FBox2D> Labels;
 auto Dot=[&](P At,FLinearColor Color,double R){DrawRect(Dark,At.X-R-1,At.Y-R-1,2*R+2,2*R+2);DrawRect(Color,At.X-R,At.Y-R,2*R,2*R);};
 auto Label=[&](P At,const FString& Text,FLinearColor Col,float Scale){
   float W=0,H=0;GetTextSize(Text,W,H,Font,Scale);
   P Pos=At+P(8,-H*.5);if(Pos.X+W>V.BR.X-3)Pos.X=At.X-W-8;
   if(!V.OnMap(Pos,2)||!V.OnMap(Pos+P(W,H),2))return;
   const FBox2D Box(Pos-P(2,1),Pos+P(W+2,H+1));
   if(Labels.ContainsByPredicate([&](const FBox2D& R){return R.Intersect(Box);}))return;
   Labels.Add(Box);DrawRect(FLinearColor(.025,.045,.047,.92),Pos.X-2,Pos.Y-1,W+4,H+2);DrawText(Text,Col,Pos.X,Pos.Y,Font,Scale);
 };
 // Player is the uppermost, highest-contrast map element, never hidden by landmark labels.
 P Player=V.Plot(Here);if(V.OnMap(Player,12)){Labels.Emplace(Player-P(34,16),Player+P(48,16));}
 TArray<const FEBMCityMapFeature*> Pins;
 for(const auto& F:Features)if(F.Kind==Kind::Landmark&&V.OnMap(V.Plot(XY(F.Center)),8))Pins.Add(&F);
 Pins.Sort([&](const FEBMCityMapFeature& A,const FEBMCityMapFeature& B){return P::DistSquared(Here,XY(A.Center))<P::DistSquared(Here,XY(B.Center));});
 auto Major=[](const FEBMCityMapFeature& F)->FString{
   const FString& L=F.Label;
   if(L.Contains(TEXT("Hospital")))return TEXT("FRIENDLY CITY");
   if(L==TEXT("High Ridge Ski Lodge"))return TEXT("HIGH RIDGE");
   if(L==TEXT("Rivercrest Adventure Park"))return TEXT("RIVERCREST PARK");
   if(L==TEXT("Rivercrest Splashworks"))return TEXT("SPLASHWORKS");
   if(L==TEXT("Meridian Research Lab"))return TEXT("MERIDIAN SPIRES");
   if(L==TEXT("Copper Dunes"))return TEXT("COPPER DUNES");
   if(L==TEXT("Cedar Lantern Valley"))return TEXT("CEDAR LANTERN");
   if(L==TEXT("Stonewatch"))return TEXT("STONEWATCH");
   if(L==TEXT("Slate Quarry"))return TEXT("SLATE QUARRY");
   if(L==TEXT("Meadow Golf Clubhouse"))return TEXT("MEADOW GOLF");
   if(L.Contains(TEXT("Hostile"))&&(F.Category.ToString().Contains(TEXT("City"))||L.Contains(TEXT("Gate"))))return TEXT("HOSTILE CITY");
   return FString();
 };
 if(PC->AtlasZoom<4.){
   for(const auto* F:Pins){
     const FString Region=Major(*F);if(Region.IsEmpty())continue;
     const P At=V.Plot(XY(F->Center));Dot(At,PinColor(*F),4.);Label(At,Region,Ink,1.08f);
   }
 }else{
   for(const auto* F:Pins){const P At=V.Plot(XY(F->Center));Dot(At,PinColor(*F),3.5);Label(At,F->Label,Ink,1.03f);}
 }
 if(PC->AtlasPin.IsSet()){const P A=V.Plot(PC->AtlasPin.GetValue());if(V.OnMap(A,9)){Dot(A,Mint,5.);Label(A,PC->AtlasPinLabel,Mint,.95);}}
 if(V.OnMap(Player,11)){
   Dot(Player,Gold,6.);DrawRect(Ink,Player.X-2,Player.Y-2,4,4);
   const FVector F=Hero.GetActorForwardVector();const P Dir(F.X,-F.Y);const P Tip=Player+Dir.GetSafeNormal()*13.;
   DrawLine(Player.X,Player.Y,Tip.X,Tip.Y,Ink,2.5);
   DrawText(TEXT("YOU"),Gold,Player.X+10,Player.Y-20,Font,1.05);
 }else{
   DrawText(TEXT("Player off screen: press ME"),Gold,V.TL.X+8,V.TL.Y+9,Font,.9);
 }
 DrawText(TEXT("N"),Ink,V.BR.X-20,V.TL.Y+6,Font,1.);
 DrawLine(V.BR.X-16,V.TL.Y+25,V.BR.X-16,V.TL.Y+45,Ink,2.);
 const double Metres=V.Scale*100.*100.<70?500.:V.Scale*100.*50<60?100.:50.;
 const double Span=Metres*100.*V.Scale;
 if(Span<220){DrawLine(V.TL.X+10,V.BR.Y-14,V.TL.X+10+Span,V.BR.Y-14,Ink,2);DrawText(FString::Printf(TEXT("%.0f m"),Metres),Ink,V.TL.X+10,V.BR.Y-30,Font,.85);}
 double KeyX=O.Left+17.,KeyY=O.Top+O.Height-72.;
 auto Key=[&](const FString& L,FLinearColor C){DrawRect(C,KeyX,KeyY+3,12,9);DrawText(L,Ink,KeyX+16,KeyY,Font,.8);float A=0,B=0;GetTextSize(L,A,B,Font,.8);KeyX+=A+32;};
 Key(TEXT("Buildings"),FeatureColor(Kind::Building));Key(TEXT("Road"),FeatureColor(Kind::Road));Key(TEXT("Path"),FeatureColor(Kind::Footpath));
 if(O.Width<650.){KeyX=O.Left+17.;KeyY+=19.;}
 Key(TEXT("Rail"),FeatureColor(Kind::Rail));Key(TEXT("Water"),Blue);Key(TEXT("Place"),Mint);
 if(O.Width>=650.)Key(TEXT("Ski runs"),FLinearColor(.24,.59,.95));
 FString Bottom=PC->DevAtlasNotice.IsEmpty()?TEXT("ME: find me  |  ALL: whole world  |  Click again to clear pin"):PC->DevAtlasNotice;
 if(O.Width<650)Bottom=TEXT("Drag / zoom / tap to pin");
 DrawText(Bottom,Ink,O.Left+16,O.Top+O.Height-31,Font,.84);
 if(FEBMDevAtlas::Enabled(GetWorld())){
   const P B=FEBMDevAtlas::Button(O);
   DrawRect(FLinearColor(.10,.18,.18),B.X-74.,B.Y-17.,148.,34.);
   DrawText(TEXT("DEV TELEPORT"),PC->DevAtlasTarget.IsSet()?Mint:Ink,B.X-58.,B.Y-9.,Font,.88);
 }
}


void AEBMController::TickUnifiedAtlasSmoke(AEBMCharacter& Hero)
{
 if(MiniMapTestPhase>=3||GetWorld()->GetTimeSeconds()<1.8||!Hero.GetCharacterMovement()->IsMovingOnGround())return;
 const double Now=GetWorld()->GetTimeSeconds();
 int32 W=0,H=0;GetViewportSize(W,H);const FEBMMiniMapOverview O(W,H);
 auto Fail=[&](const TCHAR* Why){MiniMapTestPhase=3;UE_LOG(LogTemp,Error,TEXT("EBM_UNIFIED_ATLAS_FAIL %s"),Why);FPlatformMisc::RequestExitWithStatus(false,44);};
 if(MiniMapTestPhase==0){
    MiniMapTestStart=Hero.GetActorLocation();
    const FEBMMiniMapView Local(W,H,GetControlRotation().Yaw,false);
    ClickAt(Local.Centre.X,Local.Centre.Y);
    if(!bMiniMapExpanded||!bAtlasInitialized){Fail(TEXT("disc click"));return;}
    const EBMAtlas::FView V(O,GetWorld(),AtlasCenter,AtlasZoom);
    const P Test=V.Plot(XY(MiniMapTestStart));
    if(P::DistSquared(V.Unplot(Test),XY(MiniMapTestStart))>.01){Fail(TEXT("transform"));return;}
    const double ZoomBefore=AtlasZoom;
    ZoomUnifiedAtlas(1.,Test);if(AtlasZoom<=ZoomBefore){Fail(TEXT("zoom"));return;}
    const P Old=AtlasCenter;PanUnifiedAtlas(P(40,30));
    if(P::DistSquared(Old,AtlasCenter)<1.){Fail(TEXT("pan"));return;}
    ResetUnifiedAtlas();const EBMAtlas::FView Again(O,GetWorld(),AtlasCenter,AtlasZoom);
    const P Select=Again.Plot(XY(MiniMapTestStart));
    ClickAt(Select.X,Select.Y);
    if(!AtlasPin.IsSet()||MiniMapWaypoints.Num()!=0||FVector::Dist2D(Hero.GetActorLocation(),MiniMapTestStart)>20.){Fail(TEXT("pin must not move"));return;}
    UE_LOG(LogTemp,Display,TEXT("EBM_UNIFIED_ATLAS_LOCAL features=%d zoom=%.2f"),EBMCityCartography::Get(GetWorld()).Num(),AtlasZoom);
    FScreenshotRequest::RequestScreenshot(TEXT("UnifiedAtlasClose"),true,true);
    MiniMapTestPhase=1;MiniMapTestEnd=Now+.8;return;
 }
 if(MiniMapTestPhase==1&&Now>=MiniMapTestEnd){
    ResetUnifiedAtlas(true);
    if(AtlasZoom!=1.||!bMiniMapExpanded){Fail(TEXT("whole map"));return;}
    FScreenshotRequest::RequestScreenshot(TEXT("UnifiedAtlasWorld"),true,true);
    MiniMapTestPhase=2;MiniMapTestEnd=Now+.8;return;
 }
 if(MiniMapTestPhase==2&&Now>=MiniMapTestEnd){
    const P C=O.CloseButton();ClickAt(C.X,C.Y);
    if(bMiniMapExpanded||FVector::Dist2D(Hero.GetActorLocation(),MiniMapTestStart)>20.||!MiniMapWaypoints.IsEmpty()){Fail(TEXT("close"));return;}
    FScreenshotRequest::RequestScreenshot(TEXT("UnifiedAtlasMini"),true,true);
    MiniMapTestPhase=3;
    UE_LOG(LogTemp,Display,TEXT("EBM_UNIFIED_ATLAS_PASS disc zoom pan pin no_walk whole close"));
 }
}



