// Included inside EBMCoilReach::Detail::FDeform. The worker sees only
// bound reference bones and an immutable value pose. The hero's 47 bones,
// mouth and accessories remain on their original hierarchy.
bool Tuck()
{
    if(!FMath::IsFinite(In.CurlScale) || In.CurlScale<=.001 || In.CurlCentre.ContainsNaN() ||
       !FMath::IsFinite(In.CurlAngle) || !FMath::IsFinite(In.Curl)) return false;
    const double Weight=FMath::Clamp(In.Curl,0.,1.);
    const FQuat Spin(In.Side,In.CurlAngle);
    FVector P[JointCount]{};
    auto At=[&](int32 K,double Ahead,double Side,double Up)
    {
        P[K]=In.Ahead*Ahead+In.Side*Side+In.Up*Up;
    };
    // Tuck the chin between the knees. Let the back and shoulders,
    // then folded heels, form the outside of the rolling contact.
    At(Hips,-14.,0.,-20.);
    At(Low,-20.,0.,-14.);
    At(Mid,-23.,0.,-3.);
    At(High,-20.,0.,8.);
    At(Neck,-12.,0.,15.);
    At(Head,-6.,0.,16.);
    for(int32 S=0;S<2;++S)
    {
        const double Sign=S?1.:-1.;
        At(S?CollarR:CollarL,-14.,Sign*2.,14.);
        At(S?ArmR:ArmL,-10.,Sign*13.,14.);
        At(S?ElbowR:ElbowL,4.,Sign*22.,3.);
        At(S?PalmR:PalmL,17.,Sign*13.,-7.);
        At(S?LegR:LegL,-12.,Sign*6.,-20.);
        At(S?KneeR:KneeL,16.,Sign*11.,-2.);
        At(S?SoleR:SoleL,9.,Sign*13.,-22.);
    }
    const auto Child=[](int32 I)->int32
    {
        if(I==Head || I==PalmL || I==PalmR || I==SoleL || I==SoleR) return INDEX_NONE;
        return I+1;
    };
    FTransform Folded[JointCount];
    for(int32 I=Hips;I<JointCount;++I)
    {
        const auto& Rest=Rig.CurlRest[I];
        const int32 Next=Child(I);
        FQuat Rotation;
        FVector Shape;
        if(Next==INDEX_NONE)
        {
            const int32 Parent=Parents[I];
            const FQuat Follow=Folded[Parent].GetRotation()*Rig.CurlRest[Parent].GetRotation().Inverse();
            Rotation=Follow*Rest.GetRotation();
            Shape=Rest.GetScale3D()*(I==Head?.63:.71);
        }
        else
        {
            const FVector Bone=Rig.CurlRest[Next].GetLocation()-Rest.GetLocation();
            const FVector Goal=P[Next]-P[I];
            if(Bone.IsNearlyZero() || Goal.IsNearlyZero()) return false;
            const FQuat Aim=FQuat::FindBetweenVectors(Bone,Goal);
            Rotation=Spin*Aim*Rest.GetRotation();
            Shape=Rest.GetScale3D()*.77;
            const int32 Axis=Rig.LongAxis[I];
            Shape[Axis]=Rest.GetScale3D()[Axis]*Goal.Size()/Bone.Size();
        }
        const FVector Position=In.CurlCentre+Spin.RotateVector(P[I])*In.CurlScale;
        Folded[I]=FTransform(Rotation.GetNormalized(),Position,Shape*In.CurlScale);
        Result[I].Blend(Original[I],Folded[I],Weight);
        Result[I].NormalizeRotation();
        if(!Usable(Result[I])) return false;
    }
    return true;
}

