#if __has_include("../MeridianTaxi/EBMSkyTaxi.h") && __has_include("../Journey/EBMJourney.h") && __has_include("../Storybook/EBMStorybook.h")
#include "EBMNightStops.h"

namespace EBMNight::Story
{
bool Check(const FEBMProgressPage& P,const FInventory&)
{
    int32 Fields=0;
    auto Get=[&](const TCHAR* K){const int64 V=P.Read(K);if(V) ++Fields;return V;};
    const int64 Start=Get(TEXT("start")),Lights=Get(TEXT("lit")),Cab=Get(TEXT("ride")),Look=Get(TEXT("look"));
    return Fields==P.Values.Num() && Start==1 && Lights<=Full && Cab<=1 && Look<=2 && (!Look || Lights==Full);
}

FString Way(const FContext& C,const FPlace& Stop)
{
    if(Stop.Here) return Ready(C.Hero)?FString(TEXT("On the chevrons. Ready to connect.")):FString(TEXT("Stand still and finish any other action."));
    const FVector Delta=Stop.Stand.TransformPosition(FVector(0,383,-151))-C.Hero.GetActorLocation();
    const double Yaw=FMath::UnwindDegrees(Delta.Rotation().Yaw-C.Hero.GetActorRotation().Yaw);
    if(Delta.Size2D()<500.) return TEXT("Stand on the taxi chevrons at street level. You can stay on foot.");
    return FString::Printf(TEXT("%.0f m %s. Look for the taxi chevrons."),Delta.Size2D()*.01,
        FMath::Abs(Yaw)<26.?TEXT("ahead"):FMath::Abs(Yaw)>143.?TEXT("behind you"):Yaw<0.?TEXT("left"):TEXT("right"));
}

void Show(const FContext& C,const FString& Topic,FView& V)
{
    const auto& Run=C.Session;
    V.Tag=TEXT("MERIDIAN   /   THE NIGHT LINE");
    auto* Actor=C.Hero.FindComponentByClass<UEBMNightRoute>();
    FPlace Place[Count];
    int32 At=INDEX_NONE,Number=0;
    const int32 Mask=Lit(Run),Look=Finish(Run);
    for(int32 I=0;I<Count;++I)
    {
        if(!Actor || !Actor->Visible(I) || !Read(C.Hero,I,Place[I]))
        {
            V.Heading=TEXT("The night line");
            V.Text=TEXT("The six Meridian stands are unavailable here. Any lights you restored are safe in your book.");
            return;
        }
        if(Place[I].Here) At=I;
        if(Mask&(1<<I)) ++Number;
    }
    const int32 K=Index(FName(*Topic));
    const bool Started=Run.Get(Page,TEXT("start"))!=0;
    if(K!=INDEX_NONE)
    {
        const auto& B=Stops[K];
        V.Heading=FString(B.Shape)+TEXT("   /   ")+Place[K].Name;
        V.Text=B.Story;
        V.Detail=Way(C,Place[K]);
        if(!Started)
        {
            V.Hint=TEXT("Help a young traveller find the way home. Start at any stand.");
            if(At==K) V.Offer(TEXT("help"),TEXT("I'll help"));
        }
        else if(!(Mask&(1<<K)))
        {
            V.Hint=TEXT("Connect the shape here to the city lights.");
            if(At==K) V.Offer(TEXT("lit"),FString(TEXT("Light the "))+B.Shape);
        }
        else V.Hint=Look?TEXT("All six signs are shining."):TEXT("Connected. Choose another shape from the list.");
        return;
    }
    V.Heading=FString::Printf(TEXT("The night line   %d / 6"),Number);
    if(!Started)
        V.Text=TEXT("Ari knows which stop is home, but the towers look alike from the air. Six neighbours have an idea. Give each stop a shape you can spot from the sky.");
    else if(Look)
        V.Text=Look==1?TEXT("Ari followed a golden line to the flower. The last shop was still open. Someone had saved a paper bird for you."):
                       TEXT("Ari spotted a blue line in the rain. At the flower a familiar face was waving from a balcony.");
    else if(Mask==Full)
        V.Text=TEXT("Ari can see every sign! Choose how the lights look at the Market. Either choice earns \u00a318.");
    else V.Text=TEXT("Walk, drive or take an air taxi. Restore the signs in any order. You can stop and return later.");
    V.Hint=Run.Get(Page,TEXT("ride"))?TEXT("Air traveller stamp earned on a real taxi ride."):
                                      TEXT("No fare needed to finish. The air traveller stamp is optional.");
    if(Mask==Full && !Look)
    {
        V.Detail=Way(C,Place[1]);
        if(At==1)
        {
            V.Offer(TEXT("amber"),TEXT("Choose amber and rose"),true);
            V.Offer(TEXT("ocean"),TEXT("Choose ocean and violet"),true);
        }
    }
    auto Link=[&](int32 I)
    {
        V.Link(Stops[I].Id,FString(At==I?TEXT("Here   "):TEXT(""))+
            Stops[I].Shape+TEXT("   /   ")+Place[I].Name+((Mask&(1<<I))?TEXT("   [lit]"):TEXT("")));
    };
    if(At!=INDEX_NONE) Link(At);
    for(int32 I=0;I<Count;++I) if(I!=At) Link(I);
}
FString Use(const FContext& C,const FString& Topic,const FString& Action)
{
    if(!Ready(C.Hero)) return TEXT("Stand on the painted chevrons.");
    const bool End=Action==TEXT("amber") || Action==TEXT("ocean");
    const int32 I=End && Topic.IsEmpty()?1:Index(FName(*Topic));
    FPlace Place;
    const auto* Service=C.Hero.FindComponentByClass<UEBMNightRoute>();
    if(!Service || !Service->Visible(I) || !Read(C.Hero,I,Place) || !Place.Here) return TEXT("Check your stop again.");
    FChange T(C.Hero);
    if(Action==TEXT("help"))
    {
        T.Claim(Page,TEXT("start"));
        return T.Commit()?FString(TEXT("Connect this sign to begin.")):T.Reason();
    }
    const int32 V=Lit(C.Session);
    if(!T.Get(Page,TEXT("start")) || Finish(C.Session)) return TEXT("Check the story again.");
    if(Action==TEXT("lit") && !(V&(1<<I)))
    {
        T.Set(Page,TEXT("lit"),V|(1<<I));
        T.Emit(TEXT("Signal"),Stops[I].Id);
        return T.Commit()?FString(TEXT("Sign connected. Resume to see it shine.")):T.Reason();
    }
    if(!End || !Topic.IsEmpty() || I!=1 || V!=Full) return TEXT("The market needs all six signals.");
    T.Set(Page,TEXT("look"),Action==TEXT("amber")?1:2);
    T.Pay(18);
    T.Emit(TEXT("Mission"),TEXT("Night line"));
    return T.Commit()?FString(TEXT("Ari is home. You earned \u00a318.")):T.Reason();
}
static FRegistration Rule({Page,1,&Check,nullptr,nullptr});
static FRegister Chapter({Page,TEXT("Meridian   /   The night line"),100,&Show,&Use});
}
#endif

