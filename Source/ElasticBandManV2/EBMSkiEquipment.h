#pragma once
#include <limits>

namespace EBMSkiEquipment
{
// These are the exact existing High Ridge shop values. Both regions should
// use this same transaction contract, not maintain separate rental balances.
inline constexpr int HireFee = 4;
inline constexpr int Deposit = 12;
inline constexpr int BuyPrice = 30;
struct Kit {
    int Rented = 0, Owned = 0;
    constexpr bool Valid() const {
        return Rented >= 0 && Rented <= 1 && Owned >= 0 && Owned <= 1 &&
            !(Rented && Owned);
    }
    constexpr bool HasKit() const { return Valid() && (Rented || Owned); }
};
enum class Action { Hire, Purchase, Return };
enum class Result { Success, InvalidState, AlreadyHasKit, ReturnRentalFirst, NoRental, InsufficientFunds, WalletFull };
struct TradeResult {
    Result Status;
    Kit Gear;
    int Money;
};
// Pure proposal: the caller must commit item and money together on the
// authoritative inventory only after actual shop/interaction checks.
constexpr TradeResult Trade(Kit Gear, int Money, Action Operation)
{
    if (!Gear.Valid() || Money < 0) return {Result::InvalidState, Gear, Money};
    if (Operation == Action::Return) {
        if (!Gear.Rented) return {Result::NoRental, Gear, Money};
        if (Money > (std::numeric_limits<int>::max)() - Deposit)
            return {Result::WalletFull, Gear, Money};
        return {Result::Success, {0, 0}, Money + Deposit};
    }
    if (Operation != Action::Hire && Operation != Action::Purchase)
        return {Result::InvalidState, Gear, Money};
    if (Gear.Owned) return {Result::AlreadyHasKit, Gear, Money};
    if (Gear.Rented) return {Operation == Action::Purchase ? Result::ReturnRentalFirst : Result::AlreadyHasKit, Gear, Money};
    const int Cost = Operation == Action::Hire ? HireFee + Deposit : BuyPrice;
    if (Money < Cost) return {Result::InsufficientFunds, Gear, Money};
    return {Result::Success, Operation == Action::Hire ? Kit{1, 0} : Kit{0, 1}, Money - Cost};
}
}
