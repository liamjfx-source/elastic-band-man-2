#pragma once
#include "EBMReclaim.h"
#include "../Workshop/EBMWorkshop.h"

class UStaticMeshComponent;
namespace EBMReclaim
{
enum EPart : int32 { Casing,Flywheel,Needle,Tray,Ember,ReadyLight,Number };

struct FDisplay
{
    TSharedPtr<EBMBook::FRegister> Chapter;
    TWeakObjectPtr<AEBMCharacter> Hero;
    TWeakObjectPtr<AActor> Base,Board;
    TWeakObjectPtr<UStaticMeshComponent> Pieces[Number];
    FGuid Session;
    double Scan=0.,Retry=0.,Stamp=-1.;
    int32 Selected=0,Count=0;
    bool AtHome=false,Playing=false;
    FTransform Position=FTransform::Identity;

    void Close();
    bool Alive() const;
    bool Build(AEBMCharacter& H,AActor& Bench,const FTransform& Frame);
    void Step(AEBMCharacter& H,UEBMJourney& Run,double Now);
    void Animate(double Now);
};
}

