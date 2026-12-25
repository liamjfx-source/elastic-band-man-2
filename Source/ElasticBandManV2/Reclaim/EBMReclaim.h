#pragma once
#include "CoreMinimal.h"

class AEBMCharacter;
class UWorld;
namespace EBMBook {struct FContext;struct FView;}

namespace EBMReclaim
{
inline constexpr const TCHAR* Page=TEXT("reclaim");
inline constexpr const TCHAR* Ore=TEXT("Iron ore");
inline constexpr const TCHAR* Case=TEXT("Old casing");
inline constexpr const TCHAR* Opal=TEXT("River opal");
inline constexpr const TCHAR* Brooch=TEXT("Opal brooch");
inline constexpr const TCHAR* Watch=TEXT("Tide watch");
inline constexpr int32 OpalRate=29;
inline constexpr int32 SourceRate=3;
inline constexpr int32 KitCost=65;
inline constexpr int32 StockCount=5,PlanCount=2,OrderCount=2;

bool Enabled();

// Observes the native Gathered transaction. The listener alone awards
// raw finds. This snapshot is used only for the post-commit notification.
struct FPocket
{
    int32 Iron=0,Shell=0,Stone=0;
    explicit FPocket(const AEBMCharacter& H);
    bool Tell(AEBMCharacter& H,const TCHAR* Item,int32 Count,const TCHAR* Found) const;
};

bool PrivateBench(AEBMCharacter& H);
void Show(const EBMBook::FContext& C,const FString& Topic,EBMBook::FView& V);
FString Use(const EBMBook::FContext& C,const FString& Topic,const FString& Id);
void Pulse(AEBMCharacter& H,int32 Lane,int32 Batches,bool Home);
}

