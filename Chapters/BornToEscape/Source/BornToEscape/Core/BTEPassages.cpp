#include "BTEEncounters.h"
namespace bte {
double World::support(V q)const{
    auto& t=s.clock;
    switch(s.room()){
    case Room::Fan:return q.x>6.54&&q.x<10.12?-4.:0.;
    case Room::Flood:
        if(t.water>.04)for(int k=0;k<4;++k){
            V box=crates(k,t.water);
            if(footprint(q,box.x,box.y,1.29,1.2))return box.z+.284;
        }
        return t.water*.832;
    case Room::Current:
        if(q.x<3.47||q.x>10.357)return 0.;
        if(footprint(q,6.957,platformY(s),2.22,2.04))return .26;
        return -3.;
    case Room::Lift:
        if(q.x<4.11)return -t.lift;
        if(q.x>=10.83)return 0.;
        return footprint(q,6.596,.311,2.166,3.92)?2.6:-9.;
    case Room::Pursuit:
        if(roof(q))return roofZ(q);
        // The capsule stays on the lip until its footprint clears the wall.
        for(auto& o:solids)if(o.type==Mount::Solid&&o.box.low.z<=-9.99&&
                o.box.high.z>=-2.44&&q.z>=o.box.high.z-.095){
            V nearest{clamp(q.x,o.box.low.x,o.box.high.x),clamp(q.y,o.box.low.y,o.box.high.y),0};
            if(horizontal(q,nearest)<=playerRadius)return o.box.high.z;
        }
        if(footprint(q,canopy.x,canopy.y,3.944,5.32))return canopy.z;
        if(q.x>=37.86&&q.x<43.41&&std::abs(q.y)<3.02)
            return -2.43-.227*std::floor((q.x-37.86)/.165);
        return -10.;
    case Room::Bridge:
        if(q.x<5.04||q.x>12.31||footprint(q,8.29,0,1.995,3.5))return 0.;
        return -4.;
    case Room::Island:return ashore(q)?0.:returnSea;
    default:return 0.;
    }
}
void World::lateLayout(){
    auto r=s.room();auto& p=s.p;auto& c=s.clock;
    if(r>=Room::Press&&r<=Room::Collector){
        if(r==Room::Lift)obstacle(rescueSpool-Z*.412,{.341,.357,.852},Mount::Furniture,true,true,false);
        obstacle({1.61,-3.71,.418},{.782,1.24,.836},Mount::Furniture);
        for(size_t i=0;i<rigs;++i){
            Rig g1=asRig(i);
            if(rigRoom(g1)!=r||sling(g1)||r==Room::Collector)continue;
            V a=anchors(g1).a;
            double floorZ=g1==Rig::Catch?2.6:0.;
            obstacle({a.x+.33,a.y,(a.z+floorZ)*.5},{.42,.46,a.z-floorZ},Mount::Furniture);
        }
    }
    switch(r){
    case Room::Press:
        obstacle(trolley(c.cart)+Z*.426,{1.02,.79,.852},Mount::Dynamic,true,true,false);
        for(int k:{-1,1}){
            double e=pressTravel(s,k<0?Rig::West:Rig::East);
            obstacle({7.739,k*(4.682-4.19*e),1.81},{3.88,.721,3.62},Mount::Dynamic);
        }
        break;
    case Room::Laser:
        for(double k:{-1.,1.})obstacle({8.14,k*4.18,1.37},{3.76,.891,2.74},Mount::Dynamic);
        break;
    case Room::Fan:
        for(double k:{-1.,1.})obstacle({4.82,k*3.92,1.81},{1.8,1.639,3.62},Mount::Dynamic);
        break;
    case Room::Flood:
        cameraBox({1.778,2.478,1.4},{.937,.757,1.06});
        cameraBox({2.087,3.24,1.601},{.356,1.812,.376});
        cameraBox({6.764,3.187,2.18},{.61,1.191,1.071});
        for(double k:{-1.,1.})cameraBox({6.852,3.644+k*.472,2.56},{.32,.32,5.134});
        obstacle(truck(c.cart)+Z*.435,{1.02,.79,.871},Mount::Dynamic,true,true,false);
        obstacle({7.63,0,1.24},{.319,4.023,2.48},Mount::Partition);
        obstacle(supplyTable+V{.32,0,.41},{.65,1.21,.82},Mount::Furniture,true,true,false);
        break;
    case Room::Furnace:
        cameraBox({10.085,-.642,1.205},{4.293,.344,2.41});
        for(int k=0;k<3;++k)obstacle({8.664+k*1.421,1.63,1.14},{1.395,4.413,2.28},Mount::Dynamic);
        break;
    case Room::Archive:
        obstacle(archiveFile+V{.24,0,-.537},{.894,2.82,.96},Mount::Furniture);
        for(int j=0;j<3;++j)for(double k:{-1.,1.})
            obstacle({4.11+3.14*j,k*4.1,1.478},{2.347,.983,2.956},Mount::Furniture);
        break;
    case Room::Collector:
        obstacle({11.194,0,1.378},{2.815,3.23,2.756},Mount::Dynamic);
        if(p.boss.phase!=Boss::Down)
            for(double k:{-1.,1.})obstacle({3.11+1.47*p.boss.stage,k*1.23,.818},
                {1.043,.97,1.636},Mount::Dynamic);
        break;
    case Room::Pursuit:
        // Shafts, rear wall of the launch hall and the descending steps.
        cameraBox({-2.014,0,-4.87},{.717,18.641,10.269});
        if(s.pos.x>31.6){
            for(int i=0;i<34;++i){
                double z=-2.43-.227*i;
                cameraBox({37.9425+i*.165,0,(z-10.957)*.5},{.165,6.04,z+10.957});
            }
        }
        // The four building shells are both street collision and roof landing tests.
        for(auto pair:std::array<std::array<double,4>,4>{{
            {2.18,0.,8.03,7.03},{13.3,0.,4.32,6.32},{24.96,0.,5.86,6.417},{34.42,0.,6.91,5.8}}}){
            double top=roofZ({pair[0],0,0});
            obstacle({pair[0],pair[1],(top-10.)*.5},{pair[2],pair[3],10.+top},Mount::Solid);
        }
        obstacle({18.484,-8.43,-8.274},{4.974,.17,3.454});
        for(double x:{16.02,20.976})obstacle({x,-6.772,-8.274},{.179,3.443,3.454});
        for(double x:{16.738,20.29})obstacle({x,-5.094,-8.311},{1.379,.15,3.376});
        obstacle({18.468,-6.736,-6.45},{5.16,3.502,.186});
        if(c.shutter>.001){
            double openHeight=openingHeight(c);
            obstacle({18.528,slatFront,-10.+.5*(winding+openHeight)},
                     {2.315,.113,winding-openHeight},Mount::Latch);
        }
        obstacle({18.355,-7.845,-9.52},{2.438,.727,.96},Mount::Furniture);
        obstacle({13.456,-2.25,-.124},{1.38,1.254,1.93},Mount::Furniture);
        obstacle({25.896,2.03,.11},{1.387,1.362,2.5},Mount::Furniture);
        break;
    case Room::Bridge:
        obstacle(supplyTable+V{.32,0,.41},{.65,1.21,.82},Mount::Furniture,true,true,false);
        if(!s.down(Camera::Tracker))obstacle({4.94,0,.74},{.422,10.3,1.48},Mount::Latch);
        if(!p.joined)obstacle({15.62,0,1.022},{1.28,10.2,2.043},Mount::Dynamic);
        break;
    case Room::Island:{
        auto& h=p.home;
        for(V tree:grove)obstacle(tree+V{0,-.088,2.155},{1.06,1.056,4.31},Mount::Solid);
        obstacle(benchHome+V{.38,0,-.499},{.86,2.228,.962},Mount::Furniture);
        if(h.roofed){
            for(int k:{-1,1})obstacle(canopyPost(k)+Z*1.203,{.116,.116,2.406},Mount::Solid);
            obstacle({15.778,3.78,2.63},{1.884,2.909,.542},Mount::Solid);
        }
        obstacle({19.18,2.98,.205},{1.458,1.455,.41},Mount::Furniture);
        for(int i:{-1,1})obstacle({17.615,-2.63+i*1.623,1.1},{4.52,.161,2.2});
        obstacle({19.894,-2.63,1.1},{.16,3.271,2.2});
        if(h.chest){
            bool turned=std::abs(std::sin(h.angle))>.5;
            obstacle(h.at+Z*.315,{turned?.705:1.04,turned?1.04:.705,.63},Mount::Furniture);
        }
        break;}
    default:break;
    }
}
void World::lateScene(){
    using K=Kind;auto& p=s.p;auto& t=s.clock;Room r=p.room;
    if(r>=Room::Press&&r<=Room::Collector){
        const bool onBeam=r==Room::Lift&&s.pos.x>=4.11&&s.pos.z>2.;
        node(K::Spool,onBeam?rescueSpool:loadBay,"Refill loops",onBeam?2.76:3.562);
    }
    if(r==Room::Flood||r==Room::Bridge){
        node(K::Drawer,supplyTable-X*(.45*ease(t.drawer))+Z*.728,p.drawer?"Close drawer":"Open ball drawer",3.44);
        if(p.drawer&&t.drawer>.91)node(K::Balls,supplyTable-X*.247+Z*.829,"Take practice balls",3.44);
        if(r==Room::Bridge)node(K::Spool,supplyTable+V{.32,-.33,1.06},"Refill loops",3.45);
    }
    switch(r){
    case Room::Press:
        fittings(Rig::West,3.47);fittings(Rig::East,3.47);
        node(K::Trolley,trolley(t.cart)-X*.481+Z*.951,p.cart?"Pull back the trolley":"Test with trolley",4.985);
        node({K::Catch,Rig::West},pressCatch,"Latch both walls");break;
    case Room::Laser:
        fittings(Rig::Laser,3.33);node(K::Switch,laserSwitch,"Test the rotating grid");break;
    case Room::Fan:
        fittings(Rig::Blower,3.42);
        node(K::Switch,{3.461,-1.306,1.074},"Test the fan from safety");
        node(K::Hook,fanBridge,"Swing over the water",4.774);break;
    case Room::Flood:
        fittings(Rig::Inlet);
        node(K::Photograph,lockerPrint,t.showSketch?"Look at the technician":"Turn over the photograph");
        node(K::Trolley,truck(t.cart)-X*.49+Z*.98,p.cart?"Return trolley":"Roll to the launch stripe",3.65);
        if(t.cart>.994){
            node(K::Lock,truck(1.)+V{-.512,0,.274},p.locked?"Unlock wheels":"Lock wheels",3.26);
            if(p.locked)fittings(Rig::Truck,3.16);
        }
        node(K::Hatch,{10.46,2.64,1.067},"Open the exit hatch",2.542);
        if(t.flood){
            node(K::Drain,{6.56,2.975,2.251},"Turn the drain wheel",2.68);
            for(int i=0;i<4;++i)node({K::Crate,i},crates(i,t.water)+Z*.29,"Climb the floating crate",3.7);
        }
        break;
    case Room::Current:
        fittings(Rig::Platform);
        for(int i=0;i<2;++i)node({K::Hook,i},powerBars[i],"Swing from the brass bar",4.556);
        break;
    case Room::Furnace:
        fittings(Rig::Belt);fittings(Rig::Burner);
        node(K::BeltDoor,furnaceEscape,"Open maintenance route");break;
    case Room::Lift:
        node(K::Brake,{1.79,1.18,1.432-t.lift},p.fuse?"Fit fuse for extra time":"Start the platform");
        node(K::Hook,liftBars[0],"Stretch onto the crossbeam",7.948);
        node({K::Hook,1},liftBars[1],"Pull across to the landing",5.522);
        fittings(Rig::Catch,2.612);break;
    case Room::Archive:
        node(K::File,archiveFile,"Read Experiment 001");
        node(K::Prototype,{7.072,-1.398,1.072},"Try the prototype tension jig");
        node(K::Photograph,deskPrint,t.showSketch?"Look at the technician":"Turn over the photograph");
        node(K::Slide,{3.843,-3.465,1.302},s.onTape()?"Stop the tape":"Listen to the archive spool");
        break;
    case Room::Collector:{
        auto& b=p.boss;auto arm=b.stage?Rig::ClawR:Rig::ClawL;
        if(b.phase==Boss::Down)fittings(Rig::Giant,4.06);
        else if(b.phase==Boss::Snag||b.phase==Boss::Exposed){
            fittings(arm,3.15);
            if(b.phase==Boss::Exposed)node(K::Cable,giantCable[b.stage],"Pull the exposed power plug",3.27);
        }
        break;}
    case Room::Pursuit:
        node(K::Hook,craneHook,"Swing under the crane",5.532);
        node(K::Ladder,gutter,"Grab the gutter",5.212);
        node(K::Shutter,tallyWheel,p.cover?"Lift the shutter":"Pull down the shutter",2.33);
        node(K::Shelter,{18.14,-7.39,-8.954},"Check the canal route");
        break;
    case Room::Bridge:
        fittings(Rig::Rail,3.267);
        if(s.down(Camera::Tracker)){
            for(int i=0;i<2;++i)node({K::Hook,i},railGrab[i],"Swing on the suspension cable",4.62);
        }
        if(p.joined){
            if(!p.met)node(K::Arthur,guide+Z*1.36,"Approach Arthur",3.22);
            else if(!p.waved)node(K::Response,guide+Z*1.034,"Wave back",3.22);
            else if(!p.offer&&s.clock.wave>=15.12)node(K::Accept,guide+Z*1.09,"Accept Arthur's offer",3.22);
            if(p.offer)node(K::Boat,jetty,"Board the fishing boat");
        }
        break;
    case Room::Island:{
        auto& h=p.home;
        if(s.hand.mode==Work::Placing){
            node(K::Place,candidate()+Z*.648,"Place here",3.);break;
        }
        if(s.awningPreview){
            node(K::Plank,canopyPlan,h.timber<4?"Gather four timber":"Build roof for 4 timber");
            node(K::Fold,canopyPlan-Y*.307,"Put plan away");break;
        }
        if(!h.owned)node(K::Deed,deed,"Claim this plot");
        for(int i=0;i<8;++i)if(!(h.harvest&(1<<i)))node({K::Branch,i},woodPile[i]+Z*.246,"Gather timber");
        if(!h.tools)node(K::Tools,benchHome-Y*.768,"Open the toolbox");
        node(K::Light,benchHome+Y*.846+Z*.22,h.lantern?"Put out lantern":"Light lantern");
        if(!h.plan)node(K::Plan,benchHome+Z*.037,"Choose storage blueprint");
        if(h.expanded&&h.rested&&!h.roofed)node(K::Blueprint,canopyPlan,"Preview a workbench roof");
        if(h.plan&&!h.chest)node(K::Build,benchHome-X*.08+Z*.132,h.packed?"Preview chest":"Craft storage chest");
        if(h.chest){
            node(K::Stow,h.at+Z*.662,"Store a piece of timber");
            if(h.stash)node(K::Retrieve,h.at+Z*.656+Y*.206,"Take timber out");
            node(K::Move,h.at+Z*.67-Y*.223,"Move chest");
            if(!h.expanded)node(K::Expand,deed,"Extend your plot");
        }
        node(K::Fire,{19.18,2.98,.471},h.fire?"Douse the fire":"Light the campfire");
        node(K::Bed,sleepHere+Z*.338,"Sleep in the tent",2.17);
        break;}
    default:break;
    }
}
}
