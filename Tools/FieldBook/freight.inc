// In the existing native EBMHostileFreightCombat.cpp population loop, after
// the original Node::Configure and before Units.Add(N). Keep the phase owner.
if (IsValid(N) && N->Kind==EEBMKind::Enemy && N->Level==10 &&
    N->Label.Equals(TEXT("Prototype Overseer"), ESearchCase::CaseSensitive))
{
    N->Tags.AddUnique(TEXT("EBM_FIELD_FREIGHT_BOSS"));
}

