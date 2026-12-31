void corridorChecks() {
    const Point a{0,0,200}, b{2000,0,200};
    const Point line[]{a,b};
    Corridor empty;
    MUST(!empty.clear(a,b,90) && !empty.seal());
    MUST(!empty.route(line,12));
    MUST(!empty.route(line,12,false) && !empty.seal());
    Corridor scene;
    MUST(scene.route(line,42,false));
    MUST(scene.detail({{4500,-250,0},{4700,250,200}}));
    MUST(!scene.clear({},{},10));
    MUST(scene.seal() && !scene.seal());
    MUST(!scene.route(line,42,false));
    MUST(!scene.detail(district));
    MUST(scene.size()==2);
    MUST(!scene.clear({1100,-500,200},{1100,500,200},8));
    MUST(!scene.clear({1100,0,-500},{1100,0,500},8));
    MUST(!scene.clear({-400,50,200},{2100,50,200},8));
    MUST(scene.clear({-400,50.1,200},{2100,50.1,200},8));
    MUST(!scene.clear({-50,0,200},{-50,0,200},8));
    MUST(scene.clear({-51,0,200},{-51,0,200},8));
    MUST(!scene.clear({1100,30,240},{1100,30,240},8));
    MUST(scene.clear({1100,31,240},{1100,31,240},8));
    MUST(!scene.clear({4000,0,0},{5100,0,0},1));
    MUST(scene.clear({4000,0,205},{5100,0,205},3));
    MUST(!scene.clear({4000,0,205},{5100,0,205},5));
    MUST(!scene.clear({4000,0,305},{5100,0,305},0));
    const auto nan=std::numeric_limits<double>::quiet_NaN();
    MUST(!scene.clear({4000,0,nan},{5100,0,305},5));
    MUST(!scene.clear({},{},nan));
    Corridor bad;
    MUST(bad.route(line,10,false));
    MUST(!bad.detail({{1,2,3},{1,3,4}}) && !bad.seal());
    Corridor diagonal;
    const Point triangle[]{a,b,{2000,2000,200}};
    MUST(diagonal.route(triangle,1) && diagonal.seal());
    MUST(!diagonal.clear({1000,1000,200},{1000,1000,200},3));
    MUST(diagonal.clear({1000,900,200},{1000,900,200},3));
    Corridor broad;
    // Compare the partitioned query against independent single-route checks
    // at many headings and heights, including starts and ends in a volume.
    std::vector<Corridor> single;
    for (int i=0;i<96;++i) {
        const double n=i*150.;
        const Point route[]{{n,0,n*.13},{n+105.,6000.,n*.2},{n+300.,1900.,n*.071}};
        single.emplace_back();
        MUST(single.back().route(route,15) && single.back().seal());
        MUST(broad.route(route,15));
    }
    MUST(broad.seal());
    for (int i=0;i<5600;++i) {
        const Point startAt{double(i*781%15713)-450.,double(i*419%6457)-233.,double(i*349%3133)-200.};
        const Point finish=startAt+Pose{{},double(i%360)}.nose()*double(i*37%1480)+Point{0,0,double(i%511)-210.};
        const double radius=double(1+i%87);
        bool clear=true;
        for (const auto& one:single) clear=clear && one.clear(startAt,finish,radius);
        MUST(broad.clear(startAt,finish,radius)==clear);
        MUST(broad.clear(finish,startAt,radius)==clear);
    }
}
