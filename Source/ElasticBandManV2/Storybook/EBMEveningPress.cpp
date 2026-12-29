#if __has_include("../Journey/EBMJourney.h")
#include "EBMStorybook.h"
#include "../EBMWorld.h"

// #102 Below.json and stage.py at 916e4c1115219b8494a95d89da43a303cddfdf8d.
// Archive entries are revealed by the original real interactions, in any order.
namespace EBMBook::Case
{
constexpr const TCHAR* Page=TEXT("press");
constexpr const TCHAR* Ids[]={
    TEXT("market1"),
    TEXT("market2"),
    TEXT("baths1"),
    TEXT("baths2"),
    TEXT("trams1"),
    TEXT("trams2"),
    TEXT("ward1"),
    TEXT("ward2"),
    TEXT("court1"),
    TEXT("court2"),
    TEXT("glass1"),
    TEXT("glass2"),
    TEXT("docks1"),
    TEXT("docks2"),
    TEXT("caldera1"),
    TEXT("caldera2"),
    TEXT("bridge")
};
constexpr const TCHAR* Sites[]={
    TEXT("Cold stores"),
    TEXT("The counting house"),
    TEXT("Filtration works"),
    TEXT("Overflow cistern"),
    TEXT("Parcel tunnels"),
    TEXT("Sealed platform"),
    TEXT("Isolation suites"),
    TEXT("Theatre Nine"),
    TEXT("Evidence vaults"),
    TEXT("Detention block"),
    TEXT("Botanical labs"),
    TEXT("Growth engine"),
    TEXT("Bonded stores"),
    TEXT("The etching line"),
    TEXT("Thermal station"),
    TEXT("Core laboratory"),
    TEXT("Directorate skybridge")
};
constexpr const TCHAR* Lines[]={
    TEXT("Every food crate is weighed twice. The second figure counts missing bands."),
    TEXT("A backdated delivery note lists the laboratory as a hungry household."),
    TEXT("Someone diverted the swimming pool outflow to wash down a hidden floor."),
    TEXT("Pressure recorders show the baths draining at exactly midnight."),
    TEXT("One service still runs after closing. There are no return tickets."),
    TEXT("A timetable marks the secure lift as Platform Zero."),
    TEXT("Every empty bed has the same patient number stitched into its pillow."),
    TEXT("The notes call the patient a person. Someone crossed that out."),
    TEXT("An unsigned recall order describes an escape through a letter box."),
    TEXT("A witness drew a blue, red and yellow figure on the inside of the cell."),
    TEXT("The plants are turning towards a cable under the floor."),
    TEXT("In the margin of a growth chart a researcher wrote, He remembers us."),
    TEXT("Crates of rubber went in. Only metal restraints came out."),
    TEXT("The customs ledger records a furnace below Crown Fell."),
    TEXT("Thermal scans show a room inside the old volcanic vent."),
    TEXT("The last recording ends with a question. What if he chooses to stay free?"),
    TEXT("The director wants the original specimen returned alive.")
};
static_assert(UE_ARRAY_COUNT(Ids)==UE_ARRAY_COUNT(Sites) && UE_ARRAY_COUNT(Sites)==UE_ARRAY_COUNT(Lines));
const TCHAR* const* FileIds(){return Ids;}
int32 Count(){return int32(UE_ARRAY_COUNT(Ids));}
FString Record(int32 I){return FString(TEXT("file."))+Ids[I];}
FString Shutoff(int32 I){return FString(TEXT("valve."))+Ids[I];}

int32 Lookup(const FString& Key)
{
    for(int32 I=0;I<Count();++I) if(Key.Equals(Ids[I],ESearchCase::CaseSensitive)) return I;
    return INDEX_NONE;
}

bool Check(const FEBMProgressPage& P,const EBMJourney::FInventory&)
{
    const bool Printed=P.Read(TEXT("printed"))!=0;
    const bool Souvenir=P.Read(TEXT("copy"))!=0;
    if(Souvenir && !Printed) return false;
    int32 N=int32(Printed)+int32(Souvenir)+(P.Read(TEXT("editor"))!=0);
    for(const auto& V:P.Values) if(V.Value!=1) return false;
    for(int32 I=0;I<Count();++I)
    {
        const bool File=P.Read(Record(I))==1;
        if(Printed && !File) return false;
        N+=File;
        if(I<Count()-1) N+=P.Read(Shutoff(I))==1;
    }
    return N==P.Values.Num();
}

FGuid Loaded(const AEBMCharacter* Hero)
{
    auto* Run=IsValid(Hero)?UEBMJourney::Find(*Hero):nullptr;
    return Run?Run->Ticket().Session:FGuid{};
}

void Restore(const AEBMCharacter* Hero,const TMap<FString,FString>& Files,
             TSet<FString>& Evidence,TSet<FString>& Valves,bool& Released)
{
    Evidence.Reset();
    Valves.Reset();
    Released=false;
    auto* Run=IsValid(Hero)?UEBMJourney::Find(*Hero):nullptr;
    if(!Run || Files.Num()!=Count()) return;
    for(int32 I=0;I<Count();++I) if(!Files.Contains(Ids[I])) return;
    for(int32 I=0;I<Count();++I)
    {
        if(Run->Get(Page,Record(I))) Evidence.Add(Ids[I]);
        if(I<Count()-1 && Run->Get(Page,Shutoff(I))) Valves.Add(Ids[I]);
    }
    Released=Evidence.Num()==Count() && Run->Get(Page,TEXT("printed"))!=0;
}

bool Accept(AEBMCharacter& Hero,EEvent Event,const FString& Key)
{
    if(!EBMJourney::Enabled()) return true;
    auto* Run=UEBMJourney::Find(Hero);
    if(!Run)
    {
        Hero.Notify(TEXT("Open your adventure to continue this case."));
        return false;
    }
    FString Field;
    const int32 I=Lookup(Key);
    switch(Event)
    {
        case EEvent::Record: if(I>=0) Field=Record(I);break;
        case EEvent::Valve: if(I>=0 && I<Count()-1) Field=Shutoff(I);break;
        case EEvent::Editor: if(Key==TEXT("press")) Field=TEXT("editor");break;
        case EEvent::Print:
            if(Key==TEXT("press"))
            {
                for(int32 J=0;J<Count();++J) if(!Run->Get(Page,Record(J)))
                {
                    Hero.Notify(TEXT("The press needs the complete set of files."));
                    return false;
                }
                Field=TEXT("printed");
            }
            break;
    }
    if(Field.IsEmpty()){Hero.Notify(TEXT("This archive has changed."));return false;}
    if(Run->Get(Page,Field)) return true;
    EBMJourney::FChange Change(Hero);
    Change.Claim(Page,Field);
    Change.Emit(TEXT("Press"),Field);
    if(Change.Commit()) return true;
    Hero.Notify(Change.Reason());
    return false;
}

FString NextLead(const UEBMJourney& Run)
{
    if(Run.Get(Page,TEXT("printed"))) return TEXT("Read June's edition back at your tent.");
    for(int32 I=0;I<Count();++I)
        if(!Run.Get(Page,Record(I))) return FString::Printf(TEXT("One lead is at %s. Start anywhere you like."),Sites[I]);
    return TEXT("Lose the patrol and take the files to the Evening Press.");
}

void Show(const FContext& C,const FString& Topic,FView& V)
{
    const auto& Run=C.Session;
    const bool Printed=Run.Get(Page,TEXT("printed"))!=0;
    const bool Copy=Run.Get(Page,TEXT("copy"))!=0;
    V.Tag=TEXT("CALDERWICK   /   EVENING PRESS");
    if(Topic==TEXT("copy") && Copy)
    {
        V.Heading=TEXT("Our neighbour has a name");
        V.Text=TEXT("By June. Yesterday we told you a dangerous experiment had escaped. Today we correct that story. A person left a locked room and chose a home.");
        V.Hint=TEXT("In the margin someone has drawn a tent. Keep this page.");
        return;
    }
    const int32 K=Lookup(Topic);
    if(K>=0 && Run.Get(Page,Record(K)))
    {
        V.Heading=Sites[K];
        V.Text=Lines[K];
        V.Detail=K==Count()-1?TEXT("Skybridge call"):
            Run.Get(Page,Shutoff(K))?TEXT("You isolated this vent."):TEXT("Look out for a live vent on this floor.");
        V.Hint=NextLead(Run);
        return;
    }
    V.Heading=Printed?TEXT("The early edition"):TEXT("Who wants you back?");
    V.Text=Printed?TEXT("The patrol feed is down. June has saved a folded copy of the paper for you."):
        Run.Get(Page,TEXT("editor"))?TEXT("June wants two files per complex, plus a call from the skybridge. No boss has to come first."):
        TEXT("The Evening Press is looking for evidence. You can talk to June or find the files yourself.");
    int32 Found=0,Safe=0;
    if(Copy) V.Link(TEXT("copy"),TEXT("Read your signed newspaper"));
    else if(Printed && C.At(EStation::Tent)) V.Offer(TEXT("collect"),TEXT("Open June's parcel and take the \u00a322 fee"),true);
    for(int32 I=0;I<Count();++I)
    {
        if(Run.Get(Page,Record(I))) {++Found;V.Link(Ids[I],Sites[I]);}
        if(I<Count()-1 && Run.Get(Page,Shutoff(I))) ++Safe;
    }
    V.Hint=Copy?TEXT("June's story and your files are yours to keep."):Printed?C.Route(EStation::Tent):NextLead(Run);
    V.Detail=FString::Printf(TEXT("%d / %d files     %d / %d valves shut"),Found,Count(),Safe,Count()-1);
}

FString Use(const FContext& C,const FString& Topic,const FString& Id)
{
    if(!Topic.IsEmpty() || Id!=TEXT("collect") || !C.At(EStation::Tent) ||
       !C.Session.Get(Page,TEXT("printed"))) return TEXT("Find June's parcel at your tent.");
    EBMJourney::FChange Change(C.Hero);
    Change.Claim(Page,TEXT("copy"));
    Change.Pay(22);
    Change.Emit(TEXT("Mission"),TEXT("Evening Press"));
    return Change.Commit()?FString(TEXT("June paid you \u00a322. Your signed edition is in this book.")):Change.Reason();
}

static EBMJourney::FRegistration Rule({Page,1,&Check,nullptr,nullptr});
#if __has_include("../Calderwick/EBMCalderwick.h")
static FRegister Chapter({Page,TEXT("The Evening Press"),20,&Show,&Use});
#endif
}
#endif
