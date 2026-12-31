// Local coordinates are artificial. No pad is imported from an earlier map.
void fastApproach(double hz,double delay) {
    const auto dt=1./hz;
    const Box longTrack{{-4000.,-4000.,-40.},{110000.,4000.,6600.}};
    const Bay pad{{47500.,0.,1500.},0.,560.,560.,false};
    City city;
    city.blocks.push_back({{pad.floor-Point{560.,560.,1500.},pad.floor+Point{560.,560.,0.}},2,false});
    Flight car;
    MUST(car.park(start,longTrack,1,city) && car.board(visitor,city));
    car.drive(dt,{},city);
    for(int i=0;i<int(hz*2);++i) car.drive(dt,up,city);
    Intent ease{1.,0.,-1.};
    int reactions=0;
    bool offered=false,helped=false,missed=false;
    for(int i=0;i<int(hz*24) && car.motion().airborne();++i) {
        const auto& state=car.motion();
        auto assist=approachPad(state,pad,ahead);
        if (!offered && assist.cue) {
            MUST(near(state.speed,MaxAir));
            offered=true;
        }
        if (offered && ++reactions>=int(hz*delay)) assist=approachPad(state,pad,ease,missed);
        missed=assist.missed;
        helped=helped || assist.helping;
        const auto before=state.pose.centre;
        car.drive(dt,assist.command,city);
        const auto after=state.pose.centre;
        MUST(std::abs(after.x-before.x)<=dt*MaxAir+.001);
        MUST(std::abs(after.z-before.z)<=dt*MaxLift+1.01);
        MUST(longTrack.holds(state.pose,state.airborne()?FanWidth:GroundWidth));
        if(delay>2. && helped && state.speed<Slow && after.x>pad.floor.x+560.) break;
    }
    MUST(offered && helped);
    if (delay<=2.) {
        MUST(!missed);
        MUST(!car.motion().airborne() && car.motion().underneath==2 && car.motion().aligned);
        MUST(std::abs(car.motion().pose.centre.x-pad.floor.x)<270.);
    } else {
        MUST(missed && !approachPad(car.motion(),pad,{},missed).missed);
        MUST(!approachPad(car.motion(),pad,Intent{1.,.5,-1.},missed).missed);
        MUST(car.motion().airborne() && car.motion().speed<Slow);
        MUST(car.motion().pose.centre.x<pad.floor.x+8500.);
        MUST(car.drive(dt,leave,city).event==Event::None);
    }
}

void assistedApproach() {
    const Intent ease{1.,0.,-1.};
    for (const auto hz : {15.,24.,30.,60.,90.,120.,144.,240.}) {
        for (const auto delay:{.25,1.25,2.5}) fastApproach(hz,delay);
        const double dt=1./hz;
        for (const auto side : {-105.,0.,105.}) for (const auto distance:{8350.,17600.}) {
            const Bay pad{{distance,side,1200.},37.,560.,560.,false};
            Trip trip;
            trip.city.blocks.push_back({{pad.floor-Point{560.,560.,1200.},
                                         pad.floor+Point{560.,560.,0.}},2,false});
            trip.startTrip();
            trip.run(1.4,up,dt);
            trip.run(.6,{},dt);
            bool offered=false, helped=false;
            int reactions=0;
            for(int i=0;i<int(hz*15) && trip.car().airborne();++i) {
                auto fly=approachPad(trip.car(),pad,ahead);
                MUST(!fly.helping && near(fly.command.approachLimit,MaxAir));
                if (fly.cue) offered=true;
                if (offered && ++reactions>=int(hz*.45)) fly=approachPad(trip.car(),pad,ease);
                if (fly.helping) {
                    helped=true;
                    MUST(!fly.command.lift && fly.command.throttle==1. && !fly.command.steer);
                }
                trip.tick(fly.command,dt);
            }
            MUST(offered && helped && trip.landing==1);
            MUST(!trip.car().airborne() && trip.car().underneath==2 && trip.car().aligned);
            MUST(std::abs(trip.car().pose.centre.x-distance)<270.);
            trip.stopAndExit();
        }
    }
    Trip test;
    test.startTrip();
    test.hover();
    auto state=test.car();
    state.speed=MaxAir;
    const Bay distant{{12000.,0.,0.},0.,560.,560.,false};
    MUST(approachPad(state,distant,ease).cue);
    for (const auto& cmd:{up,down,brake,right,back,Intent{1.,1.,-1.},Intent{1.,0.,-1.,true}}) {
        const auto pass=approachPad(state,distant,cmd);
        MUST(!pass.helping && pass.command.lift==cmd.lift && pass.command.steer==cmd.steer);
    }
    for (const auto& floor:{Point{0.,0.,10000.},Point{-700.,0.,0.},Point{3600.,130.,0.}}) {
        Bay other=distant;
        other.floor=floor;
        MUST(!approachPad(state,other,ease).helping);
    }
    auto invalid=ease;
    invalid.approachLimit=-1;
    test.tick(invalid);
    MUST(test.flight.wantsRelease() && test.flight.tip()==Advice::Input);
}

void siteChecks() {
    assistedApproach();
    std::vector<Bay> bays{
        {{0,0,0},27,350,315,true},
        {{0,-2100,0},90,305,400,true},
        {{5000,0,2100},-46,650,500,false}
    };
    using Fault=SiteFault;
    MUST(validate(district,bays)==Fault::Ok);
    MUST(validate({},bays)==Fault::District);
    MUST(validate(district,{})==Fault::Count);
    for (int yaw=-180;yaw<180;++yaw) {
        auto bay=bays.front();
        bay.heading=double(yaw);
        const auto pose=bay.parked();
        MUST(bay.fits(district));
        const auto n=pose.nose(), r=pose.right();
        MUST(bay.contains(bay.floor+n*349+r*314+Point{0,0,-18}));
        MUST(!bay.contains(bay.floor+n*351));
        MUST(!bay.contains(bay.floor-r*316));
        MUST(!bay.contains(bay.floor+Point{0,0,18.01}));
        Bay copy=bay;
        copy.floor=copy.floor+n*699.;
        MUST(bay.intersects(copy) && copy.intersects(bay));
        copy.floor=copy.floor+n*2.;
        MUST(!bay.intersects(copy) && !copy.intersects(bay));
        auto rightSide=bearing(pose,bay.floor+r*3000.+Point{0,0,450});
        MUST(near(rightSide.turn,90.) && near(rightSide.vertical,450.) && near(rightSide.range,3000.));
        MUST(std::string(rightSide.direction())=="Right");
        MUST(std::string(bearing(pose,bay.floor-r*300.).direction())=="Left");
        MUST(std::string(bearing(pose,bay.floor-n*300.).direction())=="Behind");
        MUST(std::string(bearing(pose,bay.floor+n*300.).direction())=="Ahead");
        MUST(std::string(bearing(pose,bay.floor).direction())=="Here");
    }
    auto rejected=[&](std::size_t i, const Bay& replace, Fault fault) {
        auto bad=bays;
        bad[i]=replace;
        MUST(validate(district,bad)==fault);
    };
    rejected(0,bays[1],Fault::Overlap);
    auto destination=bays.back();
    destination.floor.z=0.;
    rejected(2,destination,Fault::Destination);
    destination.floor.z=2100.;
    destination.car=true;
    rejected(2,destination,Fault::Destination);
    auto missing=bays[0];
    missing.car=false;
    rejected(0,missing,Fault::Fleet);
    for (const auto n : {std::numeric_limits<double>::quiet_NaN(),
                         std::numeric_limits<double>::infinity(),-1.,1.,1.e8}) {
        auto bad=bays[2];
        bad.halfWidth=n;
        rejected(2,bad,Fault::Extent);
        bad=bays[2]; bad.halfLength=n;
        rejected(2,bad,Fault::Extent);
    }
    auto stacked=bays;
    stacked.push_back({{0,-2100,2400},90,305,400,false});
    MUST(validate(district,stacked)==Fault::Ok);
    stacked.back().floor.z=36.;
    MUST(validate(district,stacked)==Fault::Overlap);
    for (int yaw=-180;yaw<180;++yaw) {
        const Pose person{{0,0,95},double(yaw)};
        auto parked=[&](Point to) {
            Motion car;
            car.pose.centre=person.centre+to;
            return car;
        };
        WalkGuide nearCar;
        auto busy=parked(person.nose()*100.);
        busy.mode=Mode::Driving;
        nearCar.offer(person,busy);
        nearCar.offer(person,parked({0,0,3000}));
        nearCar.offer(person,parked({0,0,-3000}));
        nearCar.offer(person,parked({45100,0,0}));
        nearCar.offer(person,parked({0,std::numeric_limits<double>::quiet_NaN(),0}));
        MUST(!nearCar.found);
        nearCar.offer(person,parked(person.right()*42000.));
        MUST(nearCar.found && std::string(nearCar.arrow.direction())=="Right");
        nearCar.offer(person,parked(person.nose()*635.+Point{0,0,-12}));
        MUST(near(nearCar.arrow.range,635.) && near(nearCar.arrow.vertical,-12.));
        MUST(std::string(nearCar.arrow.direction())=="Ahead");
        nearCar.offer(person,parked(person.nose()*-735.));
        MUST(near(nearCar.arrow.range,635.) && near(nearCar.car.z,Ride));
    }
}
