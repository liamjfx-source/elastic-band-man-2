#include "EBMSaveRules.h"
#include "EBMSkiEquipment.h"
#include <cassert>
#include <climits>
#include <iostream>

using namespace EBMSkiEquipment;
static_assert(EBMSaveRules::KnownItem("Rental ski kit", 14));
static_assert(EBMSaveRules::KnownItem(L"Owned ski kit", 13));
static_assert(!EBMSaveRules::KnownItem("Rental ski kits", 15));
static_assert(!EBMSaveRules::KnownItem("owned ski kit", 13));
static_assert(EBMSaveRules::KnownItem("Basic axe", 9));
static_assert(!EBMSaveRules::KnownItem("Unknown", 7));
static_assert(Kit{1,0}.Valid() && Kit{0,1}.Valid() && Kit{0,0}.Valid());
static_assert(!Kit{1,1}.Valid() && !Kit{2,0}.Valid() && !Kit{-1,0}.Valid());
static_assert(Trade({}, 16, Action::Hire).Money == 0);
static_assert(Trade({1,0}, 0, Action::Return).Money == 12);
static_assert(Trade({}, 30, Action::Purchase).Gear.Owned == 1);

int main() {
    int checks = 0;
    for (int r=-1;r<=2;++r) for (int o=-1;o<=2;++o)
    for(int m : {-1,0,1,15,16,17,29,30,31,INT_MAX-12,INT_MAX-11,INT_MAX})
    for(Action a : {Action::Hire,Action::Purchase,Action::Return}) {
        Kit k{r,o};
        auto x = Trade(k,m,a);
        if (x.Status == Result::Success) {
            assert(x.Gear.Valid() && x.Money >= 0);
            if (a == Action::Hire) assert(r==0 && o==0 && x.Gear.Rented==1 && x.Money==m-16);
            if (a == Action::Purchase) assert(r==0 && o==0 && x.Gear.Owned==1 && x.Money==m-30);
            if (a == Action::Return) assert(r==1 && o==0 && x.Gear.Rented==0 && x.Money==m+12);
        } else {
            assert(x.Gear.Rented==r && x.Gear.Owned==o && x.Money==m);
        }
        ++checks;
    }
    auto hired=Trade({}, 50, Action::Hire);
    assert(hired.Status==Result::Success && hired.Money==34);
    // Pass the value through a new region, never reissue or repay.
    Kit carried=hired.Gear;
    auto refused=Trade(carried,hired.Money,Action::Purchase);
    assert(refused.Status==Result::ReturnRentalFirst && refused.Money==34);
    auto returned=Trade(carried,hired.Money,Action::Return);
    assert(returned.Status==Result::Success && returned.Money==46);
    auto twice=Trade(returned.Gear,returned.Money,Action::Return);
    assert(twice.Status==Result::NoRental && twice.Money==46);
    auto owned=Trade(returned.Gear,returned.Money,Action::Purchase);
    assert(owned.Status==Result::Success && owned.Gear.Owned==1 && owned.Money==16);
    auto attemptedReturn=Trade(owned.Gear,owned.Money,Action::Return);
    assert(attemptedReturn.Status==Result::NoRental && attemptedReturn.Gear.Owned==1);
    auto repeat=Trade(owned.Gear,owned.Money,Action::Hire);
    assert(repeat.Status==Result::AlreadyHasKit && repeat.Money==16);
    std::cout << "Ski equipment: " << checks << " transaction state checks plus journey sequence passed\n";
}
