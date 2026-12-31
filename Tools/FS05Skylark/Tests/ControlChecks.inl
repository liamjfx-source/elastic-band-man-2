// Included by FlightChecks.cpp inside the test namespace.
Finger press(const Layout& l, Button b) {
    for (const auto& z:l.pads) if (z.action==b) {
        const auto& r=z.box;
        return {r.x+r.width*.5,r.y+r.height*.5,true};
    }
    throw std::runtime_error("requested touch zone absent");
}

void layoutChecks() {
    for (Rect safe : {Rect{0,0,288,248},Rect{11,32,360,706},Rect{20,15,980,730},
                      Rect{31,22,1874,1030},Rect{0,0,2160,3840},Rect{0,0,3440,1440}}) {
        const Layout l=Layout::make(safe,true);
        MUST(l.valid);
        for(const auto& z:l.pads) {
            auto p=press(l,z.action);
            MUST(l.at(p.x,p.y)==z.action && z.label()[0]);
            MUST(z.box.width>=44 && z.box.height>=44);
            MUST(safe.contains(z.box.x,z.box.y));
            MUST(safe.contains(z.box.x+z.box.width-.01,z.box.y+z.box.height-.01));
            for(const auto& other:l.pads) if (&other!=&z) {
                auto a=z.box,b=other.box;
                MUST(a.x+a.width<=b.x || a.y+a.height<=b.y ||
                     b.x+b.width<=a.x || b.y+b.height<=a.y);
            }
        }
        Input multi;
        Reader reader;
        reader.read({},l,H);
        multi.touches[2]=press(l,Button::Rise);
        multi.touches[8]=press(l,Button::Forward);
        auto both=reader.read(multi,l,H);
        MUST(both.drive.throttle==1 && both.drive.lift==1 && reader.lit(Button::Rise));
        multi.touches[2]=press(l,Button::Lower);
        auto dragged=reader.read(multi,l,H);
        MUST(dragged.drive.throttle==1 && dragged.drive.lift==0);
        reader.read({},l,H);
        multi={};
        multi.touches[3]={safe.x+safe.width*.5,safe.y+safe.height*.25,true};
        MUST(l.at(multi.touches[3].x,multi.touches[3].y)==Button::View);
        reader.read(multi,l,H);
        multi.touches[3]=press(l,Button::Exit);
        auto pan=reader.read(multi,l,H);
        MUST(!pan.drive.exit && pan.orbitX>5 && pan.device==Device::Touch);
        reader.release();
        MUST(!reader.read(multi,l,H).drive.exit);
        reader.read({},l,H);
        MUST(reader.read(multi,l,H).drive.exit);
        auto changedSafe=safe;
        changedSafe.x+=2;
        MUST(!reader.read(multi,Layout::make(changedSafe,true),H).drive.exit);
    }
    MUST(!Layout::make({0,0,150,52},true).valid);
    Reader reader;
    auto l=Layout::make({0,0,1200,720},true);
    reader.read({},l,H);
    Input pad;
    pad.pad.forward=.138; pad.pad.steer=-.06;
    MUST(reader.read(pad,l,H).drive.neutral());
    pad.pad.steer=-.76; pad.pad.forward=.54;
    auto cmd=reader.read(pad,l,H);
    MUST(near(cmd.drive.throttle,.54) && near(cmd.drive.steer,-.76) && cmd.device==Device::Xbox);
    pad.pad.rise=pad.pad.lower=true;
    cmd=reader.read(pad,l,H);
    MUST(cmd.drive.lift==0 && cmd.drive.brake);
    View look;
    Input view;
    view.mouseX = 60; view.mouseY = 900; view.wheel = 1;
    for (int i=0;i<30;++i) look.update(reader.read(view,l,H),H,true);
    MUST(near(look.pitch,-78) && near(look.length,420));
    for (int i=0;i<120;++i) look.update({},H,true);
    MUST(near(look.yaw,0) && near(look.pitch,-23));
    view.keys.reset=true;
    look.update(reader.read(view,l,H),H,true);
    MUST(near(look.length,720) && near(look.pitch,-14));
}

void deviceTrip(Device device, Rect safe) {
    Trip t;
    t.city.blocks.push_back({{{4650,-1800,0},{11000,1800,2150}},2,true});
    t.parked();
    Reader reader;
    auto foot=Layout::make(safe,false), seat=Layout::make(safe,true);
    reader.read({},foot,H);
    Input boardInput, rise, go, land, exitInput;
    if (device==Device::Touch) {
        boardInput.touches[0]=press(foot,Button::Board);
        rise.touches[1]=press(seat,Button::Rise);
        go.touches[0]=press(seat,Button::Forward);
        land.touches[1]=press(seat,Button::Lower);
        exitInput.touches[4]=press(seat,Button::Exit);
    } else {
        auto stick=[device](Input& input)->Stick& {return device==Device::Xbox ? input.pad : input.keys;};
        stick(boardInput).enter=true;
        stick(rise).rise=true;
        stick(go).forward=1;
        stick(land).lower=true;
        stick(exitInput).exit=true;
    }
    auto entry=reader.read(boardInput,foot,H);
    MUST(entry.board && entry.device==device);
    MUST(!reader.read(boardInput,foot,H).board);
    MUST(t.flight.board(visitor,t.city));
    // Pressing the same control to get in must never step out on the next tick.
    auto step=[&](const Input& in) {
        auto cmd=reader.read(in,seat,H);
        if (t.flight.wantsRelease() && cmd.held) return Decision{};
        return t.tick(cmd.drive);
    };
    for (int j=0;j<15;++j) MUST(step(boardInput).event==Event::None);
    step({});
    for (int i=0;i<120;++i) step(rise);
    for (int i=0;i<60;++i) step({});
    for (int i=0;i<198;++i) step(go);
    for (int i=0;i<200;++i) step(land);
    MUST(t.landing==1 && t.lifting==1 && !t.car().airborne() && t.car().underneath==2);
    step({});
    auto out=step(exitInput);
    MUST(out.event==Event::ExitReady && near(out.dismount.z,2245));
    MUST(t.flight.finishExit(true));
    MUST(!reader.read(boardInput,foot,H).board);
    MUST(!t.car().occupied());
}

void deviceChecks() {
    layoutChecks();
    deviceTrip(Device::Keyboard,{0,0,1920,1080});
    deviceTrip(Device::Xbox,{0,0,1280,720});
    deviceTrip(Device::Touch,{15,40,375,744});
    deviceTrip(Device::Touch,{20,0,1100,780});
    std::cout<<"Logical inputs: keyboard, Xbox, phone and tablet trips passed\n";
}
