#include "EBMSnowBoard.h"

UEBMSnowBoard::UEBMSnowBoard()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bStartWithTickEnabled=false;
    PrimaryComponentTick.bRunOnAnyThread=false;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
    PrimaryComponentTick.EndTickGroup=TG_PostUpdateWork;
}
void UEBMSnowBoard::Follow(UActorComponent& Source,FSimpleDelegate AfterPose)
{
    StopFollowing();
    Body=&Source;
    UpdateParts=MoveTemp(AfterPose);
    AddTickPrerequisiteComponent(&Source);
    SetComponentTickEnabled(true);
}
void UEBMSnowBoard::StopFollowing()
{
    SetComponentTickEnabled(false);
    if(auto* M=Body.Get()) RemoveTickPrerequisiteComponent(M);
    Body.Reset();
    UpdateParts.Unbind();
}
void UEBMSnowBoard::TickComponent(float Dt,ELevelTick Kind,FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Dt,Kind,Tick);
    if(!Body.IsValid() || !UpdateParts.IsBound()){StopFollowing();return;}
    // Allow callback to release itself on mesh change.
    const FSimpleDelegate Work=UpdateParts;
    Work.ExecuteIfBound();
}

