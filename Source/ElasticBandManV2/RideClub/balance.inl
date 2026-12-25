// Included in EBMCoilReach::FDeform. No actor or socket reads on the evaluation thread.
    bool BalanceRide()
    {
        if(!Rig.Hands)return false;
        const auto* Bind=Rig.CurlRest;
        const FVector Spine=Bind[Neck].GetLocation()-Bind[Hips].GetLocation();
        const FVector Width=Bind[ArmR].GetLocation()-Bind[ArmL].GetLocation();
        if(FVector::CrossProduct(Spine,Width).IsNearlyZero())return false;
        const auto Ref=FRotationMatrix::MakeFromZY(Spine,Width).ToQuat();
        const double T=In.ClubLean,W=In.ClubStroke;
        const bool Board=In.ClubDeck,Bike=In.ClubBike;
        const double Twist=Board?.97+.11*W:-.042*W;
        const FVector Across=In.Side*FMath::Cos(Twist)-In.Ahead*FMath::Sin(Twist);
        const FVector Curve=In.Ahead*(Bike?.50:Board?.19:.125)+In.Side*(T*(Bike?.187:.233));
        const auto BodyQ=(FRotationMatrix::MakeFromZY(In.Up+Curve,Across).ToQuat()*Ref.Inverse()).GetNormalized();
        const double Legs=.5*(Rig.Span[LegL]+Rig.Span[KneeL]+Rig.Span[LegR]+Rig.Span[KneeR]);
        const FVector Over=In.ClubFoot[0]-In.Ahead*(Board?20.:8.)+In.Side*3.;
        const FVector Pelvis=Bike?In.ClubSeat:
            Over+In.Up*Legs*((Board?.761:.834)-.068*FMath::Abs(T)-.036*FMath::Abs(W))+In.Side*T*3.;
        for(int32 I=Hips;I<JointCount;++I)
        {
            Result[I].SetLocation(Pelvis+BodyQ.RotateVector(Bind[I].GetLocation()-Bind[Hips].GetLocation()));
            Result[I].SetRotation((BodyQ*Bind[I].GetRotation()).GetNormalized());
        }
        const auto Look=(FRotationMatrix::MakeFromZY(In.Up+Curve*.18,In.Side-In.Ahead*(T*.14+(Board?.18:0.))).ToQuat()*Ref.Inverse()).GetNormalized();
        Result[Head].SetRotation((Look*Bind[Head].GetRotation()).GetNormalized());
        Result[Neck].SetRotation((FQuat::Slerp(BodyQ,Look,.48)*Bind[Neck].GetRotation()).GetNormalized());
        for(int32 I=0;I<2;++I)
        {
            const int32 L=I?LegR:LegL;
            const int32 A=I?ArmR:ArmL;
            const double Sign=I?1.:-1.;
            const FVector Out=In.Side*Sign;
            const FVector Knee=Board?In.Ahead*(I?-.61:.73)+In.Side*.68:In.Ahead+Out*(Bike?.30:.52);
            if(!In.ClubSole[I].IsNormalized() || !Limb(L,In.ClubFoot[I],Knee,1.,1.24) ||
               !Result[L+2].GetLocation().Equals(In.ClubFoot[I],Legs*.023))return false;
            Result[L+2].SetRotation(In.ClubSole[I]);
            if(Board)
            {
                const FVector Reach=Across*Sign*(.76+.08*W)+In.Side*.22-In.Up*(.45-.18*T*Sign);
                const FVector Target=Result[A].GetLocation()+Reach.GetSafeNormal()*(Rig.Span[A]+Rig.Span[A+1])*.876;
                if(!Limb(A,Target,-In.Side-In.Up*.41,1.,1.))return false;
                const FQuat Palm=FRotationMatrix::MakeFromXY(Reach,In.Up*Sign).ToQuat();
                Result[A+2].SetRotation((Palm*Rig.HandBasis[I].Inverse()).GetNormalized());
            }
            else
            {
                if(!In.WorkPalm[I].IsNormalized() || !Limb(A,In.Wrist[I],Out*.81-In.Ahead*.66-In.Up,1.,1.34) ||
                   !Result[A+2].GetLocation().Equals(In.Wrist[I],Legs*.025))return false;
                Result[A+2].SetRotation((In.WorkPalm[I]*Rig.HandBasis[I].Inverse()).GetNormalized());
            }
        }
        return true;
    }
