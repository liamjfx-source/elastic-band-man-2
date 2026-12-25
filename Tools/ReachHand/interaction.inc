// 1. In ClickAt after TryClickWorldActor(Hit.GetActor()) has had its
// normal first chance and before P->Select. Reuse the existing O,D.
if(P->ReachHand.Select(*P,O,D,CanReach(*P))) return;

// 2. In GamepadInteract keep #114's same Start, Direction and Query.
// Replace its deproject-and-trace condition down to and including the
// TryClickWorldActor call with this. Keep the node and proximity fallback
// below it unchanged, including their final closing brace.
const bool bRay=DeprojectScreenPositionToWorld(AimX,AimY,Start,Direction);
const bool bHit=bRay && GetWorld()->LineTraceSingleByChannel(
    Hit,Start,Start+Direction*15000.,ECC_Visibility,Query);
if(bHit)
{
    if(GTALayoutEnabled()) if(auto* Car=Cast<AEBMMeridianCar>(Hit.GetActor()))
    {
        if(!Car->Board(Hero,*this)) Hero.Notify(TEXT("Move closer and stand safely beside the car"));
        return;
    }
    if(TryClickWorldActor(Hit.GetActor())) return;
}
if(bRay && Hero.ReachHand.Select(Hero,Start,Direction,CanReach(Hero))) return;
if(bHit)
{
    // ... continue with #114's existing if(auto* Node=Cast<AEBMNode>...) ...

// 3. In hero Tick, after the current on-foot state and accepted attacks.
if(ReachHand.Active()) ReachHand.Tick(*this,AEBMController::CanReach(*this));

// 4. On the real pawn, before forced travel, menu, ride, attack, recovery,
// profile change or unpossession. Cancel even if the on-foot tick is skipped.
ReachHand.Cancel();

