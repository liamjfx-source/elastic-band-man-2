// Inside EBMCoilReach::Detail::FDeform, after the existing Limb solver.
// Worker data consists of sampled values and reference transforms only.
    bool Skate()
    {
        const auto* Rest=Rig.CurlRest;
        const FVector Spine=Rest[Neck].GetLocation()-Rest[Hips].GetLocation();
        const FVector Across=Rest[ArmR].GetLocation()-Rest[ArmL].GetLocation();
        if(FVector::CrossProduct(Spine,Across).IsNearlyZero()) return false;
        const FQuat Source=FRotationMatrix::MakeFromZY(Spine,Across).ToQuat();
        const FVector Pitch=In.Up+In.Ahead*In.Lean+In.Side*In.Turn;
        const FVector Roll=In.Side+In.Ahead*(.12*In.Stride);
        const FQuat Target=FRotationMatrix::MakeFromZY(Pitch,Roll).ToQuat();
        const FQuat Tip=(Target*Source.Inverse()).GetNormalized();
        const double LegLength=(Rig.Span[LegL]+Rig.Span[KneeL]+Rig.Span[LegR]+Rig.Span[KneeR])*.5;
        const double Tempo=In.SkateSpeed;
        const double WeightShift=In.Stride*.078+In.Turn*.19;
        const FVector Centre=In.SkatePivot+In.Side*(LegLength*WeightShift)+
            In.Up*(LegLength*(.941-.102*Tempo+.022*Tempo*In.Stride*In.Stride))-
            In.Ahead*(LegLength*.087*Tempo);
        for(int32 I=Hips;I<JointCount;++I)
        {
            Result[I].SetLocation(Centre+Tip.RotateVector(Rest[I].GetLocation()-Rest[Hips].GetLocation()));
            Result[I].SetRotation((Tip*Rest[I].GetRotation()).GetNormalized());
        }
        // Lift the chin against the forward lean. The face and mouth are
        // still the original children. The root and capsule never move.
        const FQuat Lift(In.Side,-.64*FMath::Atan(In.Lean));
        Result[Head].SetRotation((Lift*Result[Head].GetRotation()).GetNormalized());
        for(int32 S=0;S<2;++S)
        {
            const int32 L=S?LegR:LegL,A=S?ArmR:ArmL;
            const double Sign=S?1.:-1.;
            const FVector Out=In.Side*Sign;
            if(!In.SkateSole[S].IsNormalized() ||
               !Limb(L,In.SkateFoot[S],In.Ahead+Out*.27,1.,1.18)) return false;
            if(!Result[L+2].GetLocation().Equals(In.SkateFoot[S],LegLength*.018)) return false;
            Result[L+2].SetRotation(In.SkateSole[S]);

            const double Sweep=Sign*In.Stride;
            const FVector Flare=Out*(.35+.27*Tempo);
            const FVector Fore=In.Ahead*(.18-.65*Sweep);
            const FVector Down=In.Up*(-.81+.32*Tempo-.13*Sweep);
            const double Arm=(Rig.Span[A]+Rig.Span[A+1])*(.82+.13*FMath::Abs(Sweep));
            const FVector Wrist=Result[A].GetLocation()+(Flare+Fore+Down).GetSafeNormal()*Arm;
            if(!Limb(A,Wrist,Out*.37-In.Ahead-In.Up*.41,1.,1.08)) return false;
        }
        return true;
    }
