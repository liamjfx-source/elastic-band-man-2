#include "EBMStreetRide.h"
#include "Engine/StaticMesh.h"

void UEBMRideClub::Draw()
{
    using namespace EBMStreetRide;
    const auto& R=*Rider;
    const auto& S=Kits[R.Type];
    int32 Used=0;
    auto Put=[&](EModel Which,const FVector& At,const FQuat& Axis)
    {
        auto* Part=Parts[Used++].Get();
        auto* Model=Library[int32(Which)].Get();
        if(Part->GetStaticMesh()!=Model) Part->SetStaticMesh(Model);
        Part->SetWorldTransform(FTransform(Axis,At)*R.Frame);
        if(!Part->IsVisible())Part->SetVisibility(true);
    };
    const FQuat Spin(FVector::RightVector,R.Wheel);
    const FVector Front(S.Axle,0.,0.);
    const FVector Height(0.,0.,S.Radius);
    if(R.Type==Board)
    {
        Put(EModel::Deck,FVector::ZeroVector,FQuat::Identity);
        for(const double Side:{-1.,1.})
        {
            const FVector Truck=Front*Side+Height;
            const FQuat Swivel=Side<0.?R.Fork.Inverse():R.Fork;
            Put(EModel::Truck,Truck,Swivel);
            for(const double Y:{-9.5,9.5})
                Put(EModel::Roller,Truck+Swivel.RotateVector(FVector(0.,Y,0.)),Swivel*Spin);
        }
    }
    else
    {
        const bool Step=R.Type==Scooter;
        const bool Small=R.Type==BMX;
        Put(Step?EModel::Step:Small?EModel::Jump:EModel::Trail,FVector::ZeroVector,FQuat::Identity);
        Put(Step?EModel::Stem:Small?EModel::ShortFork:EModel::LongFork,Front,R.Fork);
        const auto Wheel=Step?EModel::Disk:Small?EModel::Rim:EModel::Tyre;
        Put(Wheel,Height-Front,Spin);
        Put(Wheel,Height+Front,R.Fork*Spin);
        if(!Step)
        {
            Put(EModel::Crank,FVector(-5.,0.,S.CrankZ),FQuat(FVector::RightVector,R.Cycle));
            for(const FVector& Pedal:R.Pedals)Put(EModel::Pedal,Pedal,FQuat::Identity);
        }
    }
    for(;Used<Parts.Num();++Used)
        if(Parts[Used]->IsVisible())Parts[Used]->SetVisibility(false);
}
