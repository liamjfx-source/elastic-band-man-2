#pragma once
#include "EBMProgression.h"
#include <cmath>
#include <limits>

// Provisional woodland combat tuning, independent of Unreal for portable checks.
namespace EBMCombat {
constexpr int Clamp(int v,int lo,int hi){return v<lo?lo:(v>hi?hi:v);}
constexpr int AccuracyPercent(int elasticity,int enemyLevel){return Clamp(80+(EBMProgression::ClampLevel(elasticity)-EBMProgression::ClampLevel(enemyLevel))/4,10,95);}
constexpr int CriticalPercent(int elasticity){return Clamp(5+(EBMProgression::ClampLevel(elasticity)-1)/100,5,15);}
constexpr double AttackInterval(int elasticity){return 1.0-0.45*(EBMProgression::ClampLevel(elasticity)-1)/999.0;}
constexpr float SpecialCost=50.0f;
constexpr float EnergyPerSecond=2.0f;
inline float Recharge(float energy,float delta){if(!std::isfinite(energy))energy=0;energy=energy<0?0:(energy>100?100:energy);if(!std::isfinite(delta)||delta<=0)return energy;return delta>=(100-energy)/EnergyPerSecond?100:energy+delta*EnergyPerSecond;}
inline bool SpendSpecial(float& energy){if(!std::isfinite(energy)||energy<SpecialCost||energy>100)return false;energy-=SpecialCost;return true;}
struct Strike {int damage=0; bool critical=false; constexpr int ElasticXp() const{return damage*4;} constexpr int CapacityXp() const{return damage;}};
constexpr Strike Resolve(int elasticity,int enemyLevel,int remainingHP,int hitRoll,int criticalRoll,int damageRoll,bool special){
    if(remainingHP<=0||hitRoll<1||hitRoll>AccuracyPercent(elasticity,enemyLevel))return {};
    const int maxHit=EBMProgression::MaxHit(elasticity);
    if(damageRoll<1||damageRoll>maxHit)return {};
    const bool crit=criticalRoll>=1&&criticalRoll<=CriticalPercent(elasticity);
    const int raw=damageRoll*(special?3:1)*(crit?2:1);
    return {raw<remainingHP?raw:remainingHP,crit};
}
constexpr int AddLoot(int balance,int enemyLevel){const int reward=20+EBMProgression::ClampLevel(enemyLevel)*5;balance=balance<0?0:balance;return balance>(std::numeric_limits<int>::max)()-reward?(std::numeric_limits<int>::max)():balance+reward;}
constexpr int EnemyDamage(int enemyLevel){return EBMProgression::ClampLevel(enemyLevel)/2+2;}
}
