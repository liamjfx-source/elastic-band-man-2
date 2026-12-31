// Local coordinates are artificial. No pad is imported from an earlier map.
void siteChecks() {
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
}
