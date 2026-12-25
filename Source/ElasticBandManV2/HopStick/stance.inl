// Within FDeform. Only frame values and the same bound reference rig
// used by the approved Hang and Field Hands poses reach this worker.
    bool Pogo()
    {
        if(!Rig.Hands) return false;
        const auto* Rest=Rig.CurlRest;
        const FVector Spine=Rest[Neck].GetLocation()-Rest[Hips].GetLocation();
        const FVector Across=Rest[ArmR].GetLocation()-Rest[ArmL].GetLocation();
        if(FVector::CrossProduct(Spine,Across).IsNearlyZero()) return false;
        const FQuat Source=FRotationMatrix::MakeFromZY(Spine,Across).ToQuat();
        const FVector Line=In.Up+In.Ahead*(.083+.125*In.HopFold);
        const FQuat Facing=FRotationMatrix::MakeFromZY(Line,In.Side).ToQuat();
        const FQuat Tilt=(Facing*Source.Inverse()).GetNormalized();
        const double Legs=.5*(Rig.Span[LegL]+Rig.Span[KneeL]+Rig.Span[LegR]+Rig.Span[KneeR]);
        const FVector Pivot=(In.HopFoot[0]+In.HopFoot[1])*.5;
        const FVector Seat=Pivot+In.Up*(Legs*(.812-.208*In.HopFold))-In.Ahead*(Legs*(.079+.064*In.HopFold));
        for(int32 I=Hips;I<JointCount;++I)
        {
            Result[I].SetLocation(Seat+Tilt.RotateVector(Rest[I].GetLocation()-Rest[Hips].GetLocation()));
            Result[I].SetRotation((Tilt*Rest[I].GetRotation()).GetNormalized());
        }
        const FQuat Lift(In.Side,-.72*FMath::Atan(.083+.125*In.HopFold));
        Result[Head].SetRotation((Lift*Result[Head].GetRotation()).GetNormalized());
        for(int32 I=0;I<2;++I)
        {
            const int32 L=I?LegR:LegL;
            const int32 A=I?ArmR:ArmL;
            const FVector Out=In.Side*(I?1.:-1.);
            if(!In.HopSole[I].IsNormalized() || !In.WorkPalm[I].IsNormalized() ||
               !Limb(L,In.HopFoot[I],In.Ahead+Out*.68,1.,1.21) ||
               !Limb(A,In.Wrist[I],Out*.85-In.Ahead*.7-In.Up,1.,1.41) ||
               !Result[L+2].GetLocation().Equals(In.HopFoot[I],Legs*.022) ||
               !Result[A+2].GetLocation().Equals(In.Wrist[I],Legs*.025)) return false;
            Result[L+2].SetRotation(In.HopSole[I]);
            Result[A+2].SetRotation((In.WorkPalm[I]*Rig.HandBasis[I].Inverse()).GetNormalized());
        }
        return true;
    }

