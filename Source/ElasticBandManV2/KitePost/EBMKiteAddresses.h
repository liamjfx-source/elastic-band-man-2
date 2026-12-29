#pragma once
#include "EBMKitePost.h"
#include "../Workshop/EBMWorkshop.h"
#include "../Workshop/EBMOpeningHours.h"

namespace EBMPost
{
constexpr const TCHAR* Page=TEXT("kitepost");
struct FBranch
{
    const TCHAR* Number;
    const TCHAR* Building;
    const TCHAR* Name;
    const TCHAR* Station;
    const TCHAR* Sender;
    const TCHAR* Parcel;
    const TCHAR* Request;
    const TCHAR* Reply;
    const TCHAR* Stock;
    int32 From,Until,Pay;
    double X,Y,Yaw,Depth,Width;
    FColor Tint;
};

// #104 Meridian.json, variant 0 modulo 4. Counter centres come from
// architecture.open_room, retained in #108 skyline.street_floor.
// The circuit visits every branch. Pick any beginning and either transport.
inline const FBranch Sites[]={
    {TEXT("M0053"),TEXT("01_08"),TEXT("Spool Works"),TEXT("Relay Works"),TEXT("Dev"),
     TEXT("Brass bobbin"),TEXT("I wound a tiny reel for the market kite. Will you take it to Edie?"),
     TEXT("A reel that fits my little paper kite! Now I can draw its pattern."),
     TEXT("metal"),360,1200,8,212.064,28.44,89.629,20.84,21.03,FColor(255,189,60)},
    {TEXT("M0628"),TEXT("03_10"),TEXT("Fold and Fly"),TEXT("Rain Market"),TEXT("Edie"),
     TEXT("Paper wings"),TEXT("Our kite has room for one more wish. Take these wings to the clinic print shop."),
     TEXT("Look at all the wishes on the paper. The waiting room picked a name for our kite."),
     TEXT("fabric"),480,1260,7,679.477,471.204,80.138,23.90,19.25,FColor(252,131,190)},
    {TEXT("M0446"),TEXT("05_05"),TEXT("Small Print"),TEXT("Lumen Clinic"),TEXT("Jo"),
     TEXT("Name plate"),TEXT("We picked Starling. The clock shop can punch this name into the copper."),
     TEXT("Starling it is. I'll cut the little holes for the bells too."),
     TEXT("aid"),1080,420,11,959.687,-462.389,-16.103,29.46,31.62,FColor(86,238,202)},
    {TEXT("M0823"),TEXT("10_08"),TEXT("Second Hand"),TEXT("Pearl Exchange"),TEXT("Wren"),
     TEXT("Copper bells"),TEXT("Each bell is a different size. Could the harbour shop make them a tail?"),
     TEXT("These will ring in a sea breeze. I have just the right sailcloth."),
     TEXT("circuit"),600,1320,8,1820.348,28.479,200.865,29.26,36.29,FColor(191,165,255)},
    {TEXT("M1011"),TEXT("09_11"),TEXT("Sail Loft"),TEXT("Kite Harbour"),TEXT("Els"),
     TEXT("Ribbon tail"),TEXT("One strip from each sail in the harbour. The lens maker can add a star."),
     TEXT("A whole fleet in one tail! I have a bit of sky left over from the telescope."),
     TEXT("rubber"),300,1140,10,1736.951,673.69,-166.668,25.48,27.37,FColor(102,222,255)},
    {TEXT("M1204"),TEXT("13_06"),TEXT("Sky Glass"),TEXT("Helios Observatory"),TEXT("Nia"),
     TEXT("Sky bead"),TEXT("This bead will catch the first light. Please bring it to Dev at Spool Works."),
     TEXT("Thank you. Through that bead the whole street looks upside down!"),
     TEXT("glass"),1020,480,16,2458.557,-229.121,17.684,28.84,29.69,FColor(255,150,73)}
};
constexpr int32 Count=UE_ARRAY_COUNT(Sites);
constexpr int32 Full=(1<<Count)-1;
inline int32 Destination(int32 I) {return (I+1)%Count;}
inline int32 Bag(const UEBMJourney& J) {return int32(J.Get(Page,TEXT("parcel")))-1;}
inline int32 Sent(const UEBMJourney& J) {return int32(J.Get(Page,TEXT("stamps")));}
inline bool Open(const FBranch& B,EBMLocalTime::FReading Clock){return Clock.Open(B.From,B.Until);}
inline FString Hours(const FBranch& B)
{
    return FString::Printf(TEXT("%02d:00 to %02d:00"),B.From/60,B.Until/60);
}
}
