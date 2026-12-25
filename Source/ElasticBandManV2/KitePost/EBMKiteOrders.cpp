#if __has_include("../Meridian/EBMMeridianCity.h") && __has_include("../Workshop/EBMWorkshop.h") && __has_include("../Journey/EBMJourney.h") && __has_include("../Storybook/EBMStorybook.h")
#include "EBMKiteAddresses.h"

namespace EBMPost::Orders
{
using namespace EBMBook;
using namespace EBMJourney;

bool Check(const FEBMProgressPage& P,const FInventory&)
{
    const auto Parcel=P.Read(TEXT("parcel")),Mask=P.Read(TEXT("stamps"));
    if(Parcel<0 || Parcel>Count || Mask<0 || Mask>Full ||
       P.Values.Num()!=(Parcel?1:0)+(Mask?1:0)) return false;
    return !Parcel || !(Mask&(1LL<<(Parcel-1)));
}

static int32 Branch(const FString& Topic)
{
    for(int32 I=0;I<Count;++I) if(Topic==Sites[I].Number) return I;
    return INDEX_NONE;
}

static FString Directions(const FContext& C,UEBMKitePost& Post,int32 I)
{
    FTransform Door,Desk;
    if(!Post.Address(I,Door,Desk)) return TEXT("The city route is unavailable. Your parcel stays safe.");
    if(Post.AtDesk(I)) return TEXT("At the counter. The letter slot is always open.");
    const FVector P=C.Hero.GetActorLocation();
    const bool Inside=Door.InverseTransformPosition(P).X>0. &&
        FMath::Abs(Door.InverseTransformPosition(P).Y)<Sites[I].Width*50. &&
        Door.InverseTransformPosition(P).X<Sites[I].Depth*100. && FMath::Abs(P.Z-Door.GetLocation().Z)<320.;
    const FVector D=(Inside?Desk.GetLocation():Door.GetLocation())-P;
    const double Angle=FMath::UnwindDegrees(D.Rotation().Yaw-C.Hero.GetActorRotation().Yaw);
    return FString::Printf(TEXT("%s   /   %.0f m %s. %s"),Sites[I].Number,D.Size2D()*.01,
        FMath::Abs(Angle)<27.?TEXT("ahead"):FMath::Abs(Angle)>145.?TEXT("behind"):Angle<0.?TEXT("left"):TEXT("right"),
        Inside?TEXT("Face the bird from the front of the desk."):TEXT("Look for the illuminated name above the open door."));
}

static void Show(const FContext& C,const FString& Topic,FView& V)
{
    V.Tag=TEXT("MERIDIAN   /   KITE POST");
    auto* Post=C.Hero.FindComponentByClass<UEBMKitePost>();
    const auto Time=EBMLocalTime::Read(C.Hero.GetWorld());
    const int32 Held=Bag(C.Session),Done=Sent(C.Session),K=Branch(Topic);
    const int32 To=Held>=0?Destination(Held):INDEX_NONE;
    FTransform Door,Desk;
    if(!Post || !Post->Address(0,Door,Desk))
    {
        V.Heading=TEXT("Kite Post");
        V.Text=TEXT("Visit Meridian's street shops when the district opens. Your route and stamps stay in this adventure.");
        return;
    }
    if(K!=INDEX_NONE)
    {
        const auto& B=Sites[K];
        const bool Here=Post->AtDesk(K),Working=Open(B,Time);
        V.Heading=FString(B.Name)+TEXT("   /   ")+B.Station;
        V.Detail=Directions(C,*Post,K);
        V.Hint=FString::Printf(TEXT("%s now   /   %s   /   %s"),*Time.Face(),*Hours(B),Working?TEXT("Open"):TEXT("Slot only"));
        if(K==To)
        {
            V.Text=FString::Printf(TEXT("Bring the %s to this counter. The slot can receive it even after hours. Earn \u00a3%d."),
                Sites[Held].Parcel,Sites[Held].Pay);
            if(Here) V.Offer(TEXT("drop"),TEXT("Post the parcel"));
        }
        else if(Held==K)
        {
            V.Text=FString::Printf(TEXT("Your %s goes to %s near %s. You can also return it here for free."),
                B.Parcel,Sites[To].Name,Sites[To].Station);
            if(Here) V.Offer(TEXT("return"),TEXT("Put this parcel back"),true);
        }
        else if(Done&(1<<K))
        {
            V.Text=FString(Sites[Destination(K)].Sender)+TEXT(" wrote back. ")+B.Reply;
        }
        else
        {
            V.Text=FString(B.Sender)+TEXT("   /   ")+B.Request+FString::Printf(TEXT("   \u00a3%d"),B.Pay);
            if(Here && Working && Held<0)
                V.Offer(TEXT("take"),FString(TEXT("Carry the "))+B.Parcel);
        }
        if(Here && Working)
        {
            const auto* Stock=EBMWorkshop::Product(B.Stock);
            if(Stock && Stock->Buy>0)
                V.Offer(TEXT("buy"),FString::Printf(TEXT("Buy one %s   \u00a3%d"),Stock->Name,Stock->Buy),true);
        }
        return;
    }
    int32 Number=0,Here=INDEX_NONE;
    for(int32 I=0;I<Count;++I)
    {
        if(Done&(1<<I)) ++Number;
        if(Post->AtDesk(I)) Here=I;
    }
    V.Heading=FString::Printf(TEXT("Starling   /   %d of 6 stamps"),Number);
    if(To>=0)
    {
        V.Text=FString::Printf(TEXT("Carrying the %s. Take it to %s near %s. No time limit."),Sites[Held].Parcel,Sites[To].Name,Sites[To].Station);
        V.Detail=Directions(C,*Post,To);
    }
    else if(Done==Full)
    {
        V.Text=TEXT("The neighbours have flown Starling. Watch the shop birds trail their golden kites. You earned an extra \u00a312 for the full set.");
        V.Detail=TEXT("Choose a stamped address to read the reply.");
    }
    else
    {
        V.Text=TEXT("Six shops want to fly a kite together. Visit an open counter, collect a parcel and take it to the next shop. Start anywhere.");
        V.Detail=TEXT("Walk or ride. Delivery is free. Save to keep your parcel. All six stamps earn an extra \u00a312.");
    }
    V.Hint=Time.Face()+TEXT("   /   Shops offer useful supplies too.");
    auto Link=[&](int32 I)
    {
        const auto& B=Sites[I];
        FString State=To==I?TEXT("Deliver"):Held==I?TEXT("Carrying"):Done&(1<<I)?TEXT("Stamp"):Open(B,Time)?TEXT("Open"):TEXT("Closed");
        V.Link(B.Number,FString(I==Here?TEXT("Here  "):TEXT(""))+B.Name+TEXT("   /   ")+State);
    };
    if(Here!=INDEX_NONE) Link(Here);
    if(To!=INDEX_NONE && To!=Here) Link(To);
    for(int32 I=0;I<Count;++I) if(I!=Here && I!=To) Link(I);
}

static FString Use(const FContext& C,const FString& Topic,const FString& Action)
{
    const int32 I=Branch(Topic);
    auto* Post=C.Hero.FindComponentByClass<UEBMKitePost>();
    if(!Ready(C.Hero) || !Post || I==INDEX_NONE || !Post->AtDesk(I))
        return TEXT("Stand at the front of the shop counter.");
    const int32 Held=Bag(C.Session),Done=Sent(C.Session);
    const auto& B=Sites[I];
    FChange Edit(C.Hero);
    if(Action==TEXT("drop") && Held>=0 && Destination(Held)==I && !(Done&(1<<Held)))
    {
        const int32 Next=Done|(1<<Held);
        Edit.Set(Page,TEXT("parcel"),0);
        Edit.Set(Page,TEXT("stamps"),Next);
        const int32 Pay=Sites[Held].Pay+(Next==Full?12:0);
        Edit.Pay(Pay);
        Edit.Emit(TEXT("Delivery"),Sites[Held].Parcel);
        if(Next==Full) Edit.Emit(TEXT("Mission"),TEXT("Starling"));
        return Edit.Commit()?FString::Printf(TEXT("Stamped! You earned \u00a3%d. %s"),Pay,Sites[Held].Reply):Edit.Reason();
    }
    if(Action==TEXT("return") && Held==I)
    {
        Edit.Set(Page,TEXT("parcel"),0);
        return Edit.Commit()?FString(TEXT("Parcel returned. Choose any open job.")):Edit.Reason();
    }
    if(!Open(B,EBMLocalTime::Read(C.Hero.GetWorld()))) return TEXT("The shop is closed. You can still post a parcel.");
    if(Action==TEXT("take") && Held<0 && !(Done&(1<<I)))
    {
        Edit.Set(Page,TEXT("parcel"),I+1);
        return Edit.Commit()?FString::Printf(TEXT("Take the %s to %s."),B.Parcel,Sites[Destination(I)].Name):Edit.Reason();
    }
    if(Action==TEXT("buy"))
    {
        const auto* Stock=EBMWorkshop::Product(B.Stock);
        if(!Stock || Stock->Buy<=0) return TEXT("This item is unavailable.");
        Edit.Spend(Stock->Buy);
        Edit.Give(Stock->Name);
        Edit.Emit(TEXT("Bought"),Stock->Name);
        return Edit.Commit()?FString::Printf(TEXT("%s added to your bag."),Stock->Name):Edit.Reason();
    }
    return TEXT("That order has changed. Check your stamps.");
}

static FRegistration Policy({Page,1,&Check,nullptr,nullptr});
static FRegister Chapter({Page,TEXT("Meridian   /   Kite Post"),102,&Show,&Use});
}
#endif
