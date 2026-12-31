#include "BTEEncounters.h"
namespace bte {
Tip World::lateTip()const{
    using K=Kind;
    const auto& c=s.clock;const auto& p=s.p;
    switch(p.room){
    case Room::Press:
        if(!s.safe(Rig::West)||!s.safe(Rig::East)){
            if(p.cart)return {"Pull the trolley back.",K::Trolley,"Wait for both walls to open."};
            if(!s.safe(Rig::West))return bindTip(Rig::West,"Tie the left red release to its own ring.");
            return bindTip(Rig::East,"One wall is still loose. Tie the right release.");
        }
        if(!p.cart&&!s.mech(Rig::West).stops)return {"Try the plate with the trolley.",K::Trolley,"Stay beside it and watch both pistons."};
        return {"Pass the trolley. Lock the safety catch.",{K::Catch,Rig::West},"The green catch is on the far right."};
    case Room::Laser:
        if(!s.safe(Rig::Laser))return bindTip(Rig::Laser,"The release controls the rotating grid.");
        return {"Walk through the striped gap.",{},"Line up with the opening on the left."};
    case Room::Fan:
        if(!s.safe(Rig::Blower))return bindTip(Rig::Blower,"A straight run slips. Pass the loop over the wheel.");
        return {"Use the overhead bar at the water.",K::Hook,"Stand by the edge and look up."};
    case Room::Flood:
        if(c.flood)return {"Climb the crates. Turn the drain.",K::Drain,"The rising boxes can lift you to a new loop."};
        if(!s.safe(Rig::Inlet))return bindTip(Rig::Inlet,"Hold the inlet shut before trying the hatch.");
        if(!s.down(Camera::Coolant)){
            if(!p.cart)return {"Roll the trolley to the stripe.",K::Trolley,"Its two handles make a launcher."};
            if(!p.locked)return {"Lock the wheels.",K::Lock,"The brake is under the rear handle."};
            return shotTip(Rig::Truck);
        }
        return {"Go around the screen and open the hatch.",K::Hatch,"There's a secret photo by the drawer."};
    case Room::Current:
        if(!s.safe(Rig::Platform))return bindTip(Rig::Platform,"Hold the central landing still.");
        return {"Swing to the next dry platform.",{K::Hook,c.hop?1:0},"Use the second bar from the central island."};
    case Room::Furnace:
        if(!s.safe(Rig::Belt))return bindTip(Rig::Belt,"Hold the conveyor release.");
        if(!s.safe(Rig::Burner))return bindTip(Rig::Burner,"Hold the burner control too.");
        return {"Take the left maintenance route.",K::BeltDoor,"Look for the striped side hatch."};
    case Room::Lift:
        if(!p.spare&&!c.hop&&!c.falling)return {"Take a loop for the emergency catch.",K::Spool,"Use the striped reel."};
        if(!c.hop&&s.pos.x<4.11)return {"Reach up to the first beam.",K::Hook,"There's a spare loop on the beam too."};
        if(!s.safe(Rig::Catch))return bindTip(Rig::Catch,"Use the frame to hold the emergency catch.");
        return {"Pull across to the landing.",{K::Hook,1},"Use the far beam above the cage."};
    case Room::Archive:
        return {"Find the Experiment 001 file.",K::File,"Follow the green desk lamp. Check the photograph."};
    case Room::Collector:{
        auto& b=p.boss;
        if(b.phase==Boss::Down){
            if(!tied(p,Rig::Giant))return bindTip(Rig::Giant,"Stretch a loop between its two enormous arms.");
            if(s.hand.mode==Work::Drawing)return {"Pull to the top. Release for the roof!",{},"Aim at the open skylight."};
            return {s.hand.mode==Work::Loaded?"Pull back.":"Stand in the giant sling.",{K::Sling,Rig::Giant},"Both giant arms are safe now."};
        }
        auto dangerCue=threat(s);
        if(dangerCue.net)
            return {dangerCue.shape==Threat::Stripes?"Net following you. Get ready!":"Net locked. Step out!",
                    {},"Stay out of the corners or hide behind a shield."};
        if(b.phase==Boss::Snag){
            if(tied(p,wristRig(b.stage)))return {"The loop is holding.",{},"Watch the plug cover."};
            return bindTip(wristRig(b.stage),"Tie the wrist to the floor ring first.");
        }
        if(b.phase==Boss::Exposed)return {"Pull the power plug.",K::Cable,"The plug is beside the tied wrist."};
        if(b.phase==Boss::Reach||b.phase==Boss::Grab){
            if(dangerCue.shape==Threat::Jaws)
                return {"Claw closing. Stay clear!",{},"Stay outside the jaws until the claw stops."};
            if(dangerCue.shape==Threat::Corners)
                return {dangerCue.linked?"Socket locked. Step clear!":"Claw locked. Move away!",{},
                        "The corners show where it will grab."};
            return {dangerCue.linked?"Hold here until the corners appear.":"Lead the claw into the floor ring.",{},
                    "Stand in the ring. Wait for corners. Step out."};
        }
        return {"Watch the net. Find the floor ring.",{},"After the net, lead the claw to the ring."};}
    case Room::Pursuit:
        if(p.cover&&streetShelter(s.pos))return {"Wait for the drone. Open the shutter.",K::Shutter,"The canal continues towards the bridge."};
        if(s.pos.z<-7.)return {"Take the canal path towards the lights.",{},"A workshop with a shutter is a safe hiding place."};
        if(s.pos.x<6.5)return {"Follow three torch sweeps. Swing under the crane.",K::Hook,"There is a street route below."};
        if(s.pos.x<16.)return {"Jump towards the striped awning.",{},"It will bounce you towards a copper drainpipe."};
        if(s.pos.x<22.28)return {"Catch the gutter.",K::Ladder,"Use the drainpipe as you bounce up."};
        return {"Head for the bridge lights.",{},"Stretch across the gap. The stairs lead down."};
    case Room::Bridge:
        if(!s.down(Camera::Tracker))return shotTip(Rig::Rail);
        if(!p.joined)return {"Swing across both cables.",{K::Hook,c.hop?1:0},"Pause on the middle platform."};
        if(!p.met)return {"Walk through the crowd to Arthur.",K::Arthur,"Look for the yellow waterproof."};
        if(!p.waved)return {"Wave back.",K::Response,"It's the wave from the lab."};
        if(!p.offer&&c.wave<15.12)return {"Arthur's invitation",{},"Listen or explore. Arthur will wait."};
        if(!p.offer)return {"Accept the offer when you're ready.",K::Accept,"Arthur will wait."};
        return {"Board Arthur's fishing boat.",K::Boat,"Walk towards the jetty."};
    case Room::Crossing:return {"A new beginning",{},""};
    case Room::Island:{
        auto& h=p.home;
        if(!h.owned)return {"Claim your plot.",K::Deed,"Follow the jetty to Arthur's sign."};
        if(s.hand.mode==Work::Placing)return {"Choose a clear space. Place the chest.",K::Place,"Rotate it, or cancel to keep your kit."};
        if(s.awningPreview)return {"Build the roof or put the plan away.",K::Plank,"Four timber. Walk away to keep your wood."};
        if(h.rested){
            if(!h.expanded)return {"Home at last",{},"Explore, or extend your plot at the sign for three timber."};
            if(!h.roofed)return {"Home at last",{},"The workbench has a new roof plan. It takes four timber."};
            return {"Home at last",{},"You can move your chest, light the lantern or rest here."};
        }
        if((!h.chest&&!h.packed&&h.timber<3)||(h.chest&&!h.stash&&!h.timber)){
            int best=0;double nearest=1.e5;
            for(int i=0;i<8;++i)if(!(h.harvest&(1<<i))&&distance(woodPile[i],s.pos)<nearest){
                nearest=distance(woodPile[i],s.pos);best=i;
            }
            return {"Pick up fallen timber.",{K::Branch,best},"A bundle gives you two pieces."};
        }
        if(!h.tools)return {"Open the toolbox on the bench.",K::Tools,"Find the red box."};
        if(!h.plan)return {"Choose the chest blueprint.",K::Plan,"Look at the drawing beside the tools."};
        if(!h.chest)return {h.packed?"Set out your chest.":"Build the storage chest.",K::Build,"Three timber makes one chest."};
        if(!h.stash)return {"Put one timber in the chest.",K::Stow,"Use the lid."};
        if(!h.rested)return {"Sleep in your tent.",K::Bed,"Your home is ready."};
        return {"Home at last",{},"Explore or expand your plot at the sign."};}
    default:return {};
    }
}
}
