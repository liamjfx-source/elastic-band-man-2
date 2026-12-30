#include "BTEGame.h"
#include "BTEFlow.h"
#include "BTEUnits.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "CanvasItem.h"
#include "Math/Color.h"

void ABTEOverlay::Disc(float X,float Y,float Radius,const FLinearColor& Colour)
{
    if(Radius<=0.f)return;
    const int32 Steps=Radius<6?4:Radius<20?8:14;
    float Cell=Radius/Steps;
    for(int32 I=0;I<Steps;++I)
    {
        float Yoff=(I+.5f)*Cell;
        float Half=FMath::Sqrt(FMath::Max(0.f,Radius*Radius-Yoff*Yoff));
        DrawRect(Colour,X-Half,Y+I*Cell,2.f*Half,Cell+.25f);
        DrawRect(Colour,X-Half,Y-(I+1)*Cell,2.f*Half,Cell+.25f);
    }
}
void ABTEOverlay::Fill(float X,float Y,float W,float H,float Radius,const FLinearColor& C)
{
    if(W<=0.f||H<=0.f)return;
    auto R=FMath::Min(Radius,FMath::Min(W,H)*.5f);
    if(R<1.){DrawRect(C,X,Y,W,H);return;}
    DrawRect(C,X,Y+R,W,H-2.f*R);
    for(int32 I=0;I<5;++I)
    {
        float Len=R/5.f,Off=(I+.5f)*Len;
        float Cut=R-FMath::Sqrt(FMath::Max(0.f,R*R-Off*Off));
        DrawRect(C,X+Cut,Y+R-(I+1)*Len,W-2.f*Cut,Len+.08f);
        DrawRect(C,X+Cut,Y+H-R+I*Len,W-2.f*Cut,Len+.08f);
    }
}
void ABTEOverlay::DrawHUD()
{
    Super::DrawHUD();
    auto* PC=Cast<ABTEPlayer>(GetOwningPlayerController());
    if(!PC||!PC->Session||!Canvas||!GEngine)return;
    const auto& List=PC->Session->Layout;
    float Unit=float(List.units);
    for(const auto& Item:List.graphics)
    {
        auto P=Item.box;
        FLinearColor C=BTEUnits::Light(Item.rgb);C.A=float(Item.a);
        const float X=float(P.x)*Unit,Y=float(P.y)*Unit,W=float(P.w)*Unit,H=float(P.h)*Unit;
        float R=float(Item.r)*Unit;
        switch(Item.kind)
        {
        case bte::ui::Ink::Box:Fill(X,Y,W,H,R,C);break;
        case bte::ui::Ink::Dot:Disc(X,Y,W,C);break;
        case bte::ui::Ink::Line:DrawLine(X,Y,W,H,C,R);break;
        case bte::ui::Ink::Ring:
        {
            float LastX=X+W,LastY=Y;
            int32 Segments=W>30.f?36:20;
            for(int32 K=1;K<=Segments;++K)
            {
                const float A=2.f*UE_PI*float(K)/float(Segments);
                float NextX=X+W*FMath::Cos(A),NextY=Y+W*FMath::Sin(A);
                DrawLine(LastX,LastY,NextX,NextY,C,R);
                LastX=NextX;LastY=NextY;
            }
            break;
        }
        case bte::ui::Ink::Type:
        {
            FString Text=BTEUnits::Text(Item.words);
            auto* Font=Item.bold?GEngine->GetLargeFont():GEngine->GetMediumFont();
            if(!Font)Font=GEngine->GetLargeFont();
            if(!Font)break;
            float SW=0,SH=0;
            GetTextSize(Text,SW,SH,Font,1.f);
            if(SW<=0||SH<=0)break;
            float Scale=FMath::Min(W/SW,H/SH);
            float Bias=Item.align==bte::ui::Align::Middle?.5f:Item.align==bte::ui::Align::Right?1.f:0.f;
            FCanvasTextItem Line(FVector2D(X-SW*Scale*Bias,Y+.5f*(H-SH*Scale)),FText::FromString(Text),Font,C);
            Line.Scale=FVector2D(Scale,Scale);
            if(C.GetLuminance()>.3f)Line.EnableShadow(FLinearColor(0,0,0,.58f));
            Canvas->DrawItem(Line);
            break;
        }
        }
    }
}
