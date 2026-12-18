#pragma once
#include "EBMProgression.h"
#include "EBMInventory.h"
namespace EBMRecovery {
using Count=EBMInventory::Count;
constexpr Count Fee(int level){return 25+2*EBMProgression::ClampLevel(level);}
constexpr Count Nonnegative(Count n){return n<0?0:n;}
struct DeathResult {Count Money, Paid, LostMoney, LostBundles, Bands;};
constexpr DeathResult OnDeath(Count money,Count loot,Count bundles,int level){
    money=Nonnegative(money); const Count fee=Fee(level); const Count paid=money<fee?money:fee;
    return {money-paid,paid,Nonnegative(loot),Nonnegative(bundles),EBMProgression::MaxBands(level)};
}
struct SecureResult {bool Success; Count Money,Bundles;};
constexpr SecureResult Secure(Count money,Count loot,Count bundles,Count loose){
    if(money<0||loot<0||bundles<0||loose<0||loot>EBMInventory::MaxCount-money||loose>EBMInventory::MaxCount-bundles)return {false,money,bundles};
    return {true,money+loot,bundles+loose};
}
struct HealResult {bool Success; Count Bands,Secured,Unsecured;};
constexpr HealResult Heal(Count bands,Count maximum,Count secured,Count unsecured){
    if(maximum<=0||bands<=0||bands>=maximum||secured<0||unsecured<0||(secured==0&&unsecured==0))return {false,bands,secured,unsecured};
    return {true,bands+(maximum-bands<25?maximum-bands:25),secured-(unsecured==0?1:0),unsecured-(unsecured>0?1:0)};
}
}
