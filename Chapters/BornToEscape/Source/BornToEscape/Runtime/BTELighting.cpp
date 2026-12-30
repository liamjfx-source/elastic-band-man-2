#include "BTEStudio.h"
#include "BTEScenery.h"
#include "BTEUnits.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
template<class LightType>
LightType* Emitter(AActor* Host)
{
    auto* C=NewObject<LightType>(Host);
    C->SetMobility(EComponentMobility::Movable);
    C->SetupAttachment(Host->GetRootComponent());
    C->SetCastShadows(false);
    C->SetIntensityUnits(ELightUnits::Lumens);
    C->SetSourceRadius(13.5f);C->SetSoftSourceRadius(16.f);
    C->RegisterComponent();return C;
}
void Assign(UPointLightComponent* C,const bte::art::Light& L,bool Shadow)
{
    C->SetVisibility(true);
    C->SetWorldLocation(BTEUnits::Point(L.at));
    C->SetAttenuationRadius(float(L.range*100.));
    C->SetLightColor(BTEUnits::Light(L.tint),false);
    C->SetIntensity(float(L.lumens));
    C->SetCastShadows(Shadow);
    if(auto* Spot=Cast<USpotLightComponent>(C))
    {
        Spot->SetWorldRotation(BTEUnits::Normal(L.direction).Rotation());
        Spot->SetOuterConeAngle(float(L.cone));
        Spot->SetInnerConeAngle(float(L.cone*.62));
    }
}
}
void ABTEStudio::Illuminate(const bte::World& Game,const bte::Director& Pad,double Vocal)
{
    using namespace bte;
    const auto& S=Game.state();
    const art::Cue C=art::cueFor(Game,Vocal);
    auto& Q=*Scenery;
    const V Target=Pad.lens.eye;
    const V Focus=S.intro()?Pad.lens.look:origin(S.room())+S.pos+Z;
    const double Dawn=S.room()==Room::Island?1.:S.room()==Room::Crossing?firstLight(S.clock.travel):0.;
    bool Exterior=S.intro()?C.film.set!=Set::Lab:S.room()>=Room::Pursuit&&S.room()<=Room::Island;
    const double Outside=Exterior?1.:S.pose.motion==Motion::Giant?ramp(S.pos.z,3.,8.73):0.;
    Exterior=Outside>.46;
    const float Haze=float(blend(.004,blend(.022,.010,Dawn),Outside));
    if(Q.LastHaze!=Haze||Q.LastSun!=Dawn||Q.LastRoom!=Q.Mode)
    {
        const FLinearColor Moon(.55f,.758f,1.f),Amber(1.f,.682f,.385f);
        if(auto* Sky=Cast<UMaterialInstanceDynamic>(Surfaces[index(art::Finish::Firmament)].Get()))
            Sky->SetScalarParameterValue(TEXT("Sunrise"),float(Dawn));
        KeyLight->SetWorldRotation(FRotator(-31.+Dawn*15.,-118.-Dawn*30.8,0.));
        KeyLight->SetLightColor(FLinearColor::LerpUsingHSV(Moon,Amber,float(Dawn)),false);
        KeyLight->SetIntensity(float(blend(2.1,7.24,Dawn)));
        KeyLight->SetCastShadows(!Game.options.simple);
        SkyFill->SetWorldRotation(FRotator(-35.,13.,0.));
        SkyFill->SetLightColor(Exterior?FLinearColor(.54f,.746f,.98f):FLinearColor(.72f,.888f,.94f),false);
        SkyFill->SetIntensity(float(blend(.88,1.29+1.18*Dawn,Outside)));
        Mist->SetFogDensity(Haze);
        Mist->SetFogHeightFalloff(Exterior?.105f:.22f);
        Mist->SetFogMaxOpacity(float(blend(.36,.855,Outside)));
        Mist->SetStartDistance(Exterior?425.f:210.f);
        Mist->SetFogInscatteringColor(FLinearColor::LerpUsingHSV(
            FLinearColor(.019f,.039f,.071f),FLinearColor(.81f,.57f,.31f),float(Dawn)));
        Mist->SetVolumetricFog(!Game.options.simple&&Exterior);
        Q.LastHaze=Haze;Q.LastSun=Dawn;Q.LastRoom=Q.Mode;
    }
    // Fill the original character in cold shadow. This light has no shadow
    // map, is close to the actor, and never serves as a second world clock.
    const V Body=origin(S.room())+S.pos;
    const V Facing=aim(S.yaw);
    Rim->SetWorldLocation(BTEUnits::Point(Body+Z*2.09-Facing*.74+Y.spun(S.yaw)*.63));
    Rim->SetAttenuationRadius(365.f);Rim->SetSourceRadius(44.f);
    Rim->SetLightColor(FLinearColor(.896f,.96f,1.f),false);
    Rim->SetIntensity(float(164.-104.*Dawn));
    auto& Ratings=Q.Candidates;Ratings.clear();
    auto assess=[&](const auto& Parts){
        for(auto& G:Parts)
        {
            if(G.lights.empty())continue;
            auto Pose=G.animate?G.animate(C):art::Transform{};
            if(Pose.scale<=0.)continue;
            for(auto L:G.lights)
            {
                L.at=Pose.point(L.at);L.direction=Pose.basis.turn(L.direction);
                double D=std::min(distance(L.at,Target),distance(Focus,L.at));
                if(S.intro()&&S.movie>38.55)D=std::min(D,distance(L.at,origin(Set::Bridge)+V{17.,0,2.})+3.);
                if(D>L.range+19.)continue;
                double Weight=(L.shadow?2.:1.)*std::sqrt(L.lumens)/(9.+D*D);
                Ratings.push_back({L,Weight});
            }
        }
    };
    assess(Q.Stage.scene);assess(Q.Changes);
    std::stable_sort(Ratings.begin(),Ratings.end(),[](const auto& A,const auto& B){return A.Merit>B.Merit;});
    int32 Points=0,Cones=0,Shadows=0;
    const int32 Cap=Game.options.simple?4:13;
    for(auto& Rated:Ratings)
    {
        if(Points+Cones>=Cap)break;
        const auto& L=Rated.Lamp;
        bool UseShadow=L.shadow&&!Game.options.simple&&Shadows<1&&distance(L.at,Focus)<8.;
        if(L.direction.len2()>.5)
        {
            if(Cones>=Projectors.Num())Projectors.Add(Emitter<USpotLightComponent>(this));
            Assign(Projectors[Cones++],L,UseShadow);
        }
        else
        {
            if(Points>=LocalLights.Num())LocalLights.Add(Emitter<UPointLightComponent>(this));
            Assign(LocalLights[Points++],L,UseShadow);
        }
        if(UseShadow)++Shadows;
    }
    for(int32 I=Points;I<LocalLights.Num();++I)LocalLights[I]->SetVisibility(false);
    for(int32 I=Cones;I<Projectors.Num();++I)Projectors[I]->SetVisibility(false);
}
