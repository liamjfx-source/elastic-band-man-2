// Use at the existing selected counter instead of its old write block.
// No bindings or second interaction path. Requires #90 and EBMSnowRide.
#pragma once
#include "EBMSnowRide.h"
#include "../EBMWorld.h"
#include "Engine/World.h"
#if __has_include("../Journey/EBMJourney.h")
#include "../Journey/EBMJourney.h"
#endif

bool EBMSkiGearIsWorn(AEBMCharacter& Hero);

namespace EBMSnow
{
inline bool Checkout(AEBMCharacter& Hero,AActor& Desk)
{
    using namespace EBMSkiEquipment;
    auto* W=Hero.GetWorld();
    if(!IsInGameThread() || !W || W->GetNetMode()!=NM_Standalone ||
       !Hero.HasAuthority() || !Hero.IsLocallyControlled() || !IsValid(&Desk) || Desk.GetWorld()!=W)
        return false;
    const bool Rent=Desk.ActorHasTag(TEXT("EBM_SKI_RENT"));
    const bool Buy=Desk.ActorHasTag(TEXT("EBM_SKI_BUY"));
    const bool GiveBack=Desk.ActorHasTag(TEXT("EBM_SKI_RETURN"));
    if(!Rent && !Buy && !GiveBack) return false;
    auto Stop=[&](const TCHAR* Text){Hero.Notify(Text);return true;};
    if(int32(Rent)+int32(Buy)+int32(GiveBack)!=1 || Desk.IsHidden())
        return Stop(TEXT("This desk is closed."));
    const auto* Move=Hero.GetCharacterMovement();
    if(!Move || !Move->IsMovingOnGround() || Hero.IsHidden() || !Hero.GetActorEnableCollision() ||
       Hero.GetAttachParentActor() || Hero.Bands<=0 || Hero.bWaitingAfterWorldFall ||
       Hero.bGrappling || Hero.bCharging || Hero.RoofPhase!=AEBMCharacter::ERoofPhase::None ||
       Hero.Target || Hero.PendingSpecial.IsValid() || !Hero.Aggro.IsEmpty() ||
       Hero.GetVelocity().SizeSquared2D()>45.*45.)
        return Stop(TEXT("Stand still by the desk after finishing your action."));
    if(EBMSkiGearIsWorn(Hero)) return Stop(TEXT("Pack your skis before using the desk."));
    const FVector At=Desk.GetActorLocation(),From=Hero.GetActorLocation();
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMKitCounter),true,&Hero);
    Q.AddIgnoredActor(&Desk);
    if(At.ContainsNaN() || From.ContainsNaN() || FVector::Dist2D(At,From)>275. ||
       FMath::Abs(At.Z-From.Z)>132. || W->LineTraceTestByChannel(From+FVector(0,0,46),At,ECC_Visibility,Q))
        return Stop(TEXT("Come closer and face the desk."));
    const Action Op=Rent?Action::Hire:Buy?Action::Purchase:Action::Return;
    const TradeResult Quote=Trade(EBMSnow::Kit(Hero),Hero.Money,Op);
    switch(Quote.Status)
    {
        case Result::Success: break;
        case Result::AlreadyHasKit: return Stop(TEXT("You already have a kit. No charge."));
        case Result::ReturnRentalFirst: return Stop(TEXT("Return the rental to get your deposit first."));
        case Result::NoRental: return Stop(TEXT("You have no rental to return."));
        case Result::InsufficientFunds: return Stop(Rent?TEXT("Hire costs \u00a34 plus a \u00a312 deposit."):TEXT("A kit costs \u00a330."));
        case Result::WalletFull: return Stop(TEXT("There is no room for the refund yet."));
        default: return Stop(TEXT("Keep your kit. This trade could not be completed safely."));
    }
    const FString Item=Buy?TEXT("Owned ski kit"):TEXT("Rental ski kit");
#if __has_include("../Journey/EBMJourney.h")
    if(EBMJourney::Enabled())
    {
        EBMJourney::FChange TradeIn(Hero);
        if(GiveBack)
        {
            TradeIn.Use(Item);
            TradeIn.Pay(Deposit);
        }
        else
        {
            TradeIn.Spend(Hero.Money-Quote.Money);
            TradeIn.Give(Item);
        }
        TradeIn.Emit(GiveBack?TEXT("Return"):Rent?TEXT("Hire"):TEXT("Buy"),Item);
        if(!TradeIn.Commit()) return Stop(*TradeIn.Reason());
    }
    else
#endif
    {
        // The accepted #90 decision is made before either field is changed.
        if(GiveBack) Hero.Inventory.Remove(Item);
        else Hero.Inventory.Add(Item,1);
        Hero.Money=Quote.Money;
    }
    if(GiveBack) Stow(Hero);
    return Stop(GiveBack?TEXT("Rental returned. Your \u00a312 deposit is back."):
                Buy?TEXT("Your own kit is in your bag. Save to keep it."):
                    TEXT("Kit hired. Return it at either open desk for \u00a312."));
}
}

