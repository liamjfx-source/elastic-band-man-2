// Included inside namespace EBMSwing in the native #136/#142 implementation.
// No repeated contact queries, timers, callbacks, controller commands or sweeps.
bool FWeb::ReadGrip(const AEBMCharacter& H,EBMGripCoach::FReading& Out) const
{
    Out=EBMGripCoach::FReading{};
    if(!Enabled() || Count<1 || Count>2 || bSkippedFrame || !H.bGrappling ||
       !H.Anchor.Equals(Pin[0].World,1.) || Detail::Blocker(H))return false;
    const FVector O=Detail::Chest(H);
    FVector Sum=FVector::ZeroVector;
    for(int32 I=0;I<Count;++I)
    {
        if(!Pin[I].Support.IsValid() || Pin[I].World.ContainsNaN())return false;
        const FVector Line=Pin[I].World-O;
        Out.Span[I]=Line.Size();
        Out.Natural[I]=Rest(I);
        if(!FMath::IsFinite(Out.Span[I]) || Out.Span[I]<52. ||
           !FMath::IsFinite(Out.Natural[I]) || Out.Natural[I]<EBMElastic::MinRope)return false;
        Out.Pull[I]=EBMElastic::Tension(Out.Span[I],Out.Natural[I]);
        Out.Impulse[I]=EBMElastic::ReleaseBoost(Out.Span[I],Out.Natural[I],Detail::Level(H));
        Sum+=Line.GetSafeNormal()*Out.Impulse[I];
    }
    Out.Hands=Count;
    Out.Draw=DrawFraction();
    // This indicates stored stretch only. Actual corridor and speed decisions
    // still occur exclusively on release in the original movement owner.
    Out.bDrawn=Count==2?(Seconds>=.14 && Sum.Size()>=45.):!Sum.IsNearlyZero();
    return true;
}
