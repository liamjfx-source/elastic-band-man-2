#include "EBMDeepTime.h"
#if __has_include("../Workshop/EBMWorkshop.h") && __has_include("../FieldHands/EBMFieldHands.h") && __has_include("../Reclaim/EBMReclaim.h")
#include "EBMFossils.h"
#include "../Reclaim/EBMReclaim.h"
#include "../FieldHands/EBMFieldHands.h"

namespace EBMDig
{
using EBMBook::EStation;
using EBMBook::FContext;
using EBMBook::FView;

static const TCHAR* Describe(const FString& Name)
{
    return Name==Personal?TEXT("A pick and spade with bright handles. Get one more item on the last layer of each dig."):nullptr;
}

static bool Needs(const EBMJourney::FInventory& Bag){return Bag.FindRef(Personal)>0;}

static bool Valid(const FEBMProgressPage& P,const EBMJourney::FInventory& Bag)
{
    const int64 Kit=P.Read(TEXT("kit")),Packed=P.Read(TEXT("packed")),Display=P.Read(TEXT("case"));
    if((Kit!=1 && Kit!=2) || Bag.FindRef(Personal)!=int32(Kit==2) || Packed>1 || Display>1) return false;
    int32 Fields=1+int32(Packed>0)+int32(Display>0);
    for(const auto& S:Sites)
    {
        const int64 Row=P.Read(S.Row),Due=P.Read(S.Due),Fossil=P.Read(S.Fossil);
        if(Row>=Layers || Fossil>1 || Due>253402300799LL ||
           (Due && (Row || !Fossil)) || (Display && !Fossil)) return false;
        Fields+=int32(Row>0)+int32(Due>0)+int32(Fossil>0);
    }
    return Fields==P.Values.Num();
}

bool Excavate(AEBMCharacter& H,UEBMJourney& Run,int32 Index,AEBMNode& N,FString& Message)
{
    Message=TEXT("That site changed. Pick the marker again.");
    if(Index<0 || Index>=Count || !Field(Run) || UEBMJourney::Find(H)!=&Run ||
       H.Target.Get()!=&N || N.bDepleted || !EBMReclaim::Enabled()) return false;
    const auto& S=Sites[Index];
    const bool Salvage=S.Source==EEBMKind::Scrap;
    const int32 Row=Depth(Run,S);
    if(Wait(Run,S) || Row<0 || Row>=Layers || N.HP!=Layers-Row ||
       N.Kind!=(Salvage?EEBMKind::Scrap:EEBMKind::Rock)) return false;
    EBMJourney::FChange T(H);
    if(!T.Ready() || T.Get(Page,S.Row)!=Row) return false;
    const bool Last=Row+1==Layers;
    const bool NewFind=Last && !T.Get(Page,S.Fossil);
    const int32 Units=1+int32(Last && T.Get(Page,TEXT("kit"))==2);
    const int32 Ore=T.Items(EBMReclaim::Ore),Shell=T.Items(EBMReclaim::Case),Opal=T.Items(EBMReclaim::Opal);
    T.Set(Page,S.Row,Last?0:Row+1);
    T.Set(Page,S.Due,Last?TimeNow()+RestSeconds:0);
    if(NewFind) T.Claim(Page,S.Fossil);
    T.Give(S.Material,Units);
    T.Train(Salvage?EEBMSkill::Salvaging:EEBMSkill::Gathering,12);
    // Reclaim observes this one fact while the target still has a live layer.
    T.Emit(TEXT("Gather"),S.Material,Units);
    if(!T.Commit()){Message=T.Reason();return false;}
    Message=FString::Printf(TEXT("+%d %s"),Units,S.Material);
    for(const auto& Pair:{TPair<const TCHAR*,int32>(EBMReclaim::Ore,Ore),
                          TPair<const TCHAR*,int32>(EBMReclaim::Case,Shell),
                          TPair<const TCHAR*,int32>(EBMReclaim::Opal,Opal)})
    {
        const int32 Delta=H.Inventory.FindRef(Pair.Key)-Pair.Value;
        if(Delta>0) Message+=FString::Printf(TEXT("   +%d %s"),Delta,Pair.Key);
    }
    if(NewFind)
    {
        Message+=FString::Printf(TEXT("   %s!   %d / %d"),S.Find,Found(Run),Count);
        if(Found(Run)==Count) Message+=TEXT("   Take 1 Timber to the bench.");
    }
    else if(Last) Message+=TEXT("   Look here again in 48 seconds.");
    return true;
}

static FString Guide(const FContext& C,int32 Index)
{
    const auto& S=Sites[Index];
    if(!Field(C.Session)) return TEXT("Unpack your tools to see the sites.");
    const int32 Left=Wait(C.Session,S);
    if(Left) return FString::Printf(TEXT("New layer in %d seconds."),Left);
    const auto* Dig=C.Hero.FindComponentByClass<UEBMDeepTime>();
    const auto* Target=Dig?Dig->Marker(Index):nullptr;
    if(!IsValid(Target)) return FString::Printf(TEXT("Looking for safe ground by %s. Check back outside the book."),S.Where);
    const FVector V=Target->GetActorLocation()-C.Hero.GetActorLocation();
    if(V.Size2D()<=230.) return TEXT("Stand one step away. Select the striped patch and keep still.");
    const double Angle=FMath::UnwindDegrees(V.Rotation().Yaw-C.Hero.GetActorRotation().Yaw);
    const TCHAR* Side=FMath::Abs(Angle)<28.?TEXT("ahead"):FMath::Abs(Angle)>148.?TEXT("behind you"):
                      Angle<0.?TEXT("to your left"):TEXT("to your right");
    return FString::Printf(TEXT("By %s, %.0f m %s as your hero stands."),S.Where,.01*V.Size2D(),Side);
}

static void Show(const FContext& C,const FString& Topic,FView& V)
{
    const auto& Run=C.Session;
    const bool Bench=C.At(EStation::Bench);
    const bool Done=Run.Get(Page,TEXT("case"))!=0;
    const int32 Kit=int32(Run.Get(Page,TEXT("kit")));
    V.Tag=TEXT("WOODLAND   /   FOSSIL CLUB");
    V.Hint=C.Route(EStation::Bench);
    if(!Kit)
    {
        V.Heading=TEXT("When the forest was a sea");
        V.Text=TEXT("A stone fell open at the workshop. Inside was a tiny spiral. Can you find three traces of the old world?");
        V.Detail=TEXT("Borrow a pick and spade for free at the workbench. Keep them for as long as you like.");
        if(Bench) V.Offer(TEXT("borrow"),TEXT("Borrow the tools"));
        return;
    }
    for(int32 I=0;I<Count;++I)
    {
        const auto& S=Sites[I];
        if(Topic!=S.Row) continue;
        V.Heading=Run.Get(Page,S.Fossil)?S.Find:S.Label;
        V.Text=Run.Get(Page,S.Fossil)?S.Detail:TEXT("Follow the coloured stripes. The bottom layer hides a fossil. You can leave and come back.");
        V.Hint=Guide(C,I);
        V.Detail=FString::Printf(TEXT("%s   /   %s   /   %d of 3 layers cleared"),S.Label,S.Material,Depth(Run,S));
        if(Wait(Run,S)) V.Detail=TEXT("This patch is empty for a little while. Your fossil is safe.");
        return;
    }
    const int32 Total=Found(Run);
    const bool Away=Run.Get(Page,TEXT("packed"))!=0;
    V.Heading=Done?TEXT("A museum in a box"):FString::Printf(TEXT("Fossils   %d / %d"),Total,Count);
    V.Text=Done?TEXT("Shell, leaf and wing. Your little exhibit tells the story of the woods. You earned \u00a318."):
        Total==Count?TEXT("Make a display case at the bench with 1 Timber. The club will pay you \u00a318."):
        Away?TEXT("Your tools are packed. You can read about your fossils here."):
        TEXT("Pick a site for directions. Stand by the striped patch and select it to dig through three layers.");
    V.Detail=Kit==2?TEXT("Your tools give one extra piece on the last layer."):
        TEXT("Upgrade at the bench with 1 Metal, 1 Timber and 1 Scrap metal for an extra piece on each last layer.");
    if(Bench && Total==Count && !Done) V.Offer(TEXT("build"),TEXT("Make the case   /   1 Timber"),true);
    for(const auto& S:Sites)
    {
        const bool Has=Run.Get(Page,S.Fossil)>0;
        V.Link(S.Row,FString(S.Label)+TEXT("   /   ")+(Has?S.Find:TEXT("?")));
    }
    if(Bench && Kit==1) V.Offer(TEXT("own"),TEXT("Make your own tools"),true);
    V.Offer(Away?TEXT("show"):TEXT("pack"),Away?TEXT("Unpack the tools"):TEXT("Pack up all three sites"));
}

static FString Use(const FContext& C,const FString& Topic,const FString& Id)
{
    if(!Topic.IsEmpty() || !EBMBook::Ready(C.Hero) || !C.Hero.FindComponentByClass<UEBMDeepTime>())
        return TEXT("Stand still and open the club again.");
    EBMJourney::FChange T(C.Hero);
    if(!T.Ready()) return T.Reason();
    const int64 Kit=T.Get(Page,TEXT("kit"));
    const bool Away=T.Get(Page,TEXT("packed"))>0;
    FString Note;
    if(Kit && Id==(Away?TEXT("show"):TEXT("pack")))
    {
        T.Set(Page,TEXT("packed"),Away?0:1);
        Note=Away?TEXT("Look for the striped markers."):TEXT("Tools packed. Your fossils and layers are safe.");
    }
    else if(!C.At(EStation::Bench)) return C.Route(EStation::Bench);
    else if(!Kit && Id==TEXT("borrow"))
    {
        T.Claim(Page,TEXT("kit"));
        Note=TEXT("Borrowed a pick and a spade. Choose a site to get directions.");
    }
    else if(Kit==1 && Id==TEXT("own"))
    {
        T.Use(TEXT("Metal"));
        T.Use(TEXT("Timber"));
        T.Use(TEXT("Scrap metal"));
        T.Give(Personal);
        T.Set(Page,TEXT("kit"),2);
        T.Train(EEBMSkill::Crafting,26);
        T.Emit(TEXT("Craft"),Personal);
        Note=TEXT("Your own pick and spade! Get one more piece on each last layer.");
    }
    else if(Kit && Id==TEXT("build") && Found(C.Session)==Count && !T.Get(Page,TEXT("case")))
    {
        T.Claim(Page,TEXT("case"));
        T.Use(TEXT("Timber"));
        T.Pay(18);
        T.Train(EEBMSkill::Construction,20);
        Note=TEXT("Three fossils on display. The club paid you \u00a318.");
    }
    else return TEXT("Open the club again.");
    if(!T.Commit()) return T.Reason();
    if(Id==TEXT("own") || Id==TEXT("build")) UEBMFieldHands::Crafted(C.Hero);
    return Note;
}

static EBMJourney::FRegistration Rule({Page,1,&Valid,&Describe,nullptr,&Needs});
static EBMBook::FRegister Chapter({Page,TEXT("Deep Time   /   Fossil Club"),136,&Show,&Use});
}
#endif
