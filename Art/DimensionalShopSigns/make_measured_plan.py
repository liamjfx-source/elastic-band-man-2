import json,pathlib,math,sys
p=pathlib.Path(sys.argv[1])
survey=json.loads((p/"NativeSignSurvey.json").read_text())
detail={q["id"]:q for q in json.loads((p/"NativeSignMountDetail.json").read_text())}
catalog={q["id"]:q for q in json.loads((p/"catalog.json").read_text())}
spec={
"old_terrace_shop":("shop.fascia",-1,["shop"]),
"old_terrace_services":("South Link | Painted storefront fascia",170.173,["South Link | Store front sign"]),
"larch_bakery":("Larch Bakery original signboard",2265,["Larch Bakery sign"]),
"riverside_coffee":("Riverside Coffee sign housing",78,["Riverside Coffee original storefront name","Riverside Coffee illuminated sign"]),
"north_ridge_outfitters":("North Ridge Outfitters original signboard",2257,["North Ridge Outfitters sign"]),
"matterhorn_view_inn":("Matterhorn View Inn original signboard",2310,["Matterhorn View Inn sign"]),
"high_ridge_ski_hire":("Hire entry header",2096.592,["Hire shop sign"]),
"high_ridge_ski_lodge":("High Ridge Ski Lodge continuous lintel",2422.383,["High Ridge Ski Lodge doorway header"]),
"meadow_golf_clubhouse":("Meadow Golf Clubhouse continuous lintel",928.020,["Meadow Golf Clubhouse doorway header"]),
"rivercrest_arcade":("Arcade marquee lightbox",1136.637,["Rivercrest Arcade marquee","Rivercrest Arcade subline"])
}
rows=[]
for key,(label,floor,old) in spec.items():
    d=catalog[key]; q=detail[key]
    candidates=[a for a in q["near"] if a["label"]==label]
    assert candidates,key
    c=candidates[0]
    assert all(a["origin"]==c["origin"] and a["extent"]==c["extent"] for a in candidates),key
    yaw=q["sign"]["rot"][1]; normal=(math.cos(math.radians(yaw)),math.sin(math.radians(yaw)))
    o=c["origin"]; e=c["extent"]
    w=2*(e[0] if abs(normal[1])>.9 else e[1]); h=2*e[2]
    scale=min(w/(d["width"]*100),h/(d["height"]*100),1.5)*.94
    clearance=o[2]-d["height"]*100*scale/2-floor
    if scale<.25 or clearance<230:print("HOLD",key,scale,clearance);continue
    plane=(o[0]+normal[0]*(abs(normal[0])*e[0]+abs(normal[1])*e[1]),o[1]+normal[1]*(abs(normal[0])*e[0]+abs(normal[1])*e[1]),o[2])
    rows.append(dict(id=key,support_label=label,expected_support_center_cm=o,expected_support_extent_cm=e,scale=scale,measured_support_width_cm=w,measured_support_height_cm=h,measured_clearance_cm=clearance,replace_text_labels=old,location_cm=list(plane),rotation_deg=[0,yaw,0],measured_lights=[],mount_proof="measured_building_support_and_floor_bounds"))
    print(key,round(scale,3),round(clearance,1),plane)
(p/"MeasuredPlacements.json").write_text(json.dumps({"map":survey["map"],"approved_measured":True,"placements":rows,"hold":["cedar_tea_house (low roof lintel)","stonewatch_lantern_inn (projecting bracket not validated)"]},indent=2))
