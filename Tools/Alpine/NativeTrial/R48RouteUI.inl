// Included only in the isolated trial translation unit. The same paint()
// drives the portable layout checks. All coordinates here are screen space.
namespace R48RouteUI
{
struct CanvasPainter
{
    AHUD& Hud;
    UCanvas& Surface;
    UFont& Font;
    UTexture2D& Relief;
    TArray<EBMNativeR48::ActionBox>& Buttons;
    Layout Ui;
    float x(double value) const {return static_cast<float>(Ui.left+value*Ui.k);}
    float y(double value) const {return static_cast<float>(Ui.top+value*Ui.k);}
    float size(double value) const {return static_cast<float>(value*Ui.k);}

    void rect(Area r, Ink c) const
    {
        Hud.DrawRect(EBMNativeR48::Colour(c),x(r.left),y(r.top),size(r.width),size(r.height));
    }
    void disk(Point p,double radius,Ink c) const
    {
        // A handful of horizontal spans form each dot on the small chart.
        const int32 count=FMath::Max(3,FMath::CeilToInt(size(radius)*1.15f));
        const double step=radius*2./count;
        for(int32 j=0;j<count;++j)
        {
            const double offset=(j+.5)*step-radius;
            const double half=std::sqrt(std::max(0.,radius*radius-offset*offset));
            rect({p.x-half,p.y-radius+j*step,2.*half,step+.1},c);
        }
    }
    void line(Point a,Point b,double weight,Ink c) const
    {
        Hud.DrawLine(x(a.x),y(a.y),x(b.x),y(b.y),EBMNativeR48::Colour(c),FMath::Max(1.f,size(weight)));
    }
    void image(Area r) const
    {
        Hud.DrawTexture(&Relief,x(r.left),y(r.top),size(r.width),size(r.height),
                        0.f,0.f,1.f,1.f,FLinearColor::White,BLEND_Opaque);
    }
    void label(Area r,const Text& copy,Ink c) const
    {
        if(copy.empty())return;
        const FString Name(UTF8_TO_TCHAR(copy.c_str()));
        float TW=0.f,TH=0.f;
        Hud.GetTextSize(Name,TW,TH,&Font,1.f);
        const double scale=Ui.k*std::min(r.height/std::max(1.,static_cast<double>(TH)),
                                        r.width/std::max(1.,static_cast<double>(TW)));
        const FVector2D start(x(r.left),y(r.top+.5*r.height)-TH*scale*.5);
        Surface.K2_DrawText(&Font,Name,start,FVector2D(scale,scale),EBMNativeR48::Colour(c),0.f,
                            FLinearColor::Transparent,FVector2D::ZeroVector,false,false,false,FLinearColor::Transparent);
    }
    void hit(int code,Area r)
    {
        const auto action=code==Close ? ER48Command::Route :
            static_cast<ER48Command>(static_cast<int32>(ER48Command::ToZermatt)+code);
        Buttons.Add(EBMNativeR48::ActionBox{FBox2D(FVector2D(x(r.left),y(r.top)),
                    FVector2D(x(r.left+r.width),y(r.top+r.height))),action});
    }
};
}
