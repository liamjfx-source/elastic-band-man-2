#pragma once
#include "../Workshop/EBMWorkshop.h"
#include "../Workshop/EBMOpeningHours.h"
#include "EBMHomeKeys.h"

namespace EBMHomes
{
using namespace EBMBook;
using namespace EBMJourney;
constexpr const TCHAR* Page=TEXT("home");
constexpr const TCHAR* Camp=TEXT("camp");
struct FSite
{
    const TCHAR* Id;
    const TCHAR* Name;
    const TCHAR* Type;
    const TCHAR* Features;
    int32 Price;
};
// These are listing requirements. The native world owner matches a real
// property to an entry. Rows are never offers by themselves.
inline constexpr FSite Sites[]={
    {TEXT("fern"),TEXT("Fern Pitch"),TEXT("Caravan"),TEXT("Compact two-berth with an end kitchen."),2000},
    {TEXT("sail"),TEXT("Sail Loft"),TEXT("Caravan"),TEXT("Twin bunks and a sheltered side deck."),4500},
    {TEXT("dune"),TEXT("Dune View"),TEXT("Caravan"),TEXT("Double unit with a glass-fronted lounge."),7800},
    {TEXT("print"),TEXT("Print Room"),TEXT("Studio"),TEXT("A high ceiling and mezzanine bed."),40000},
    {TEXT("bay"),TEXT("Bay Window"),TEXT("Studio"),TEXT("A deep reading nook above the high street."),53500},
    {TEXT("clay"),TEXT("Clay Yard"),TEXT("Studio"),TEXT("Work space beside a private courtyard."),69200},
    {TEXT("arch"),TEXT("Arch Court"),TEXT("Flat"),TEXT("One bedroom and a small enclosed balcony."),65000},
    {TEXT("loft"),TEXT("Roof Walk"),TEXT("Flat"),TEXT("Two levels tucked into a sloping roof."),92000},
    {TEXT("ferry"),TEXT("Ferry Steps"),TEXT("Flat"),TEXT("Two bedrooms and a wraparound terrace."),118000},
    {TEXT("row"),TEXT("Mill Row"),TEXT("Terrace"),TEXT("Two storeys with a rear yard."),90000},
    {TEXT("corner"),TEXT("Garden End"),TEXT("Terrace"),TEXT("An end terrace with a side gate and shed."),128000},
    {TEXT("gables"),TEXT("Red Gables"),TEXT("Terrace"),TEXT("A third floor and a bay-fronted parlour."),158000},
    {TEXT("lime"),TEXT("Lime Pair"),TEXT("Semi"),TEXT("A through lounge and a shared drive."),150000},
    {TEXT("meadow"),TEXT("Meadow Close"),TEXT("Semi"),TEXT("A broad garden and a sunroom."),210000},
    {TEXT("cedar"),TEXT("Cedar Mews"),TEXT("Semi"),TEXT("Split levels, double-height hall and garage."),279000},
    {TEXT("brook"),TEXT("Brook Corner"),TEXT("Detached"),TEXT("Low bungalow with a garden studio."),250000},
    {TEXT("orchard"),TEXT("Orchard House"),TEXT("Detached"),TEXT("Open courtyard and upstairs study."),358000},
    {TEXT("limekiln"),TEXT("Limekiln Lodge"),TEXT("Detached"),TEXT("A long stone house with an attached workshop."),495000},
    {TEXT("lawn"),TEXT("South Lawn"),TEXT("Executive"),TEXT("A walled garden and roof terrace."),500000},
    {TEXT("heath"),TEXT("High Heath"),TEXT("Executive"),TEXT("A hillside home with a sunken seating room."),725000},
    {TEXT("glade"),TEXT("Glass Glade"),TEXT("Executive"),TEXT("A glazed walkway links two wings."),895000},
    {TEXT("copper"),TEXT("Copper Hall"),TEXT("Mansion"),TEXT("A sweeping stair beside a music room."),1000000},
    {TEXT("lake"),TEXT("Lake House"),TEXT("Mansion"),TEXT("Two courtyards and a private boathouse."),1700000},
    {TEXT("fountain"),TEXT("Fountain Court"),TEXT("Mansion"),TEXT("A grand gallery around a fountain garden."),2990000},
    {TEXT("barn"),TEXT("Stone Barns"),TEXT("Country estate"),TEXT("An old farmhouse with a stable yard."),5000000},
    {TEXT("oaks"),TEXT("Nine Oaks"),TEXT("Country estate"),TEXT("An orchard, a lodge and a long dining hall."),8500000},
    {TEXT("tarn"),TEXT("Tarn Abbey"),TEXT("Country estate"),TEXT("A hilltop house, cloisters and a winter garden."),14900000}
};
struct FCompany
{
    const TCHAR* Id;
    const TCHAR* Name;
    EStation Station;
    int32 Price,Rate;
    int32 Start,End;
};
inline constexpr FCompany Work[]={
    {TEXT("repair"),TEXT("Repair stand"),EStation::Bench,75,3,0,1440},
    {TEXT("joinery"),TEXT("Mill joinery"),EStation::Mill,240,9,360,1140},
    {TEXT("parcels"),TEXT("Parcel counter"),EStation::Shop,450,18,420,1260}
};
inline FString Key(const FString& Site,const TCHAR* Detail){return Site+TEXT(".")+Detail;}
inline const FSite* Listing(const FString& Id)
{
    for(const auto& Row:Sites) if(Id.Equals(Row.Id,ESearchCase::CaseSensitive)) return &Row;
    return nullptr;
}
inline bool Owned(const UEBMJourney& Run,const FString& Site)
{
    return Site==Camp || (Listing(Site) && Run.Get(Page,Key(Site,TEXT("key")))==1);
}
AEBMHomeSite* Address(UWorld* W,const FString& Id);
inline bool Receipted(const UEBMJourney& Run)
{
    const auto* P=Run.Book().Find(TEXT("field"));
    if(P) for(const auto& Pair:P->Values)
        if(Pair.Key.StartsWith(TEXT("kept."),ESearchCase::CaseSensitive) && Pair.Value>0) return true;
    return false;
}
}

