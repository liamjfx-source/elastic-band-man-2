import hashlib,json,re,collections,sys
from pathlib import Path
ROOT=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else Path(__file__).resolve().parent
data=json.loads((ROOT/"ZermattActorSurvey.json").read_text(encoding="utf8"))
# Exact semantic tags, not broad region/area matching. EBM_RIDGE_WALK is intentionally excluded.
SKI_TAGS={"EBM_HIGH_RIDGE_TEN_RUNS","EBM_SKI_HIRE","EBM_ALPINE_DEEP_SNOW","EBM_ALPINE_LONG_PISTE",
"EBM_ALPINE_PISTE_FEATURE","EBM_ALPINE_RUN_FINISH","EBM_ALPINE_RUN_START","EBM_ALPINE_SKI_JUMP_LIP",
"EBM_ALPINE_VILLAGE_LIFT_BASE","EBM_ALPINE_VILLAGE_LIFT_SUMMIT","EBM_HIGH_RIDGE_LINK","EBM_HIGH_RIDGE_SNOWPARK",
"EBM_SKI_RENT","EBM_SKI_RETURN","EBM_SKI_BUY","EBM_SIGN_high_ridge_ski_hire","EBM_SIGN_high_ridge_ski_lodge",
"EBM_SIGN_north_ridge_outfitters"}
VILLAGE_PREFIXES=("High Meadow Chalet ","Larch Chalet ","River View Chalet ","Information Lodge ",
"Alpine Information Lodge ","Hinterdorf Storehouse ","Valley Apartments ","Matterhorn View Inn ",
"White Ridge Chapel ","North Ridge Outfitters ","Larch Bakery ","High Ridge Ski Lodge ","Alpine winter | ",
"Village high street paver ","Village stone retaining band ","Hamlet lane paver ","Street shoulder packed snow ",
"Chapel square seat ","Chapel square terrace ","Alpine lane resting bench ","Lane daylight bounce ",
"Lodge waiting ","Lodge table","Information lodge timber welcome desk","Ski counter task lamp","Hire card terminal sign","Return card ",
"Outfitters card","Snow_VillageWalk","HighRidgeSkiLodge_ShortEntryRamp","Alpine lodge snow cap","Square return notice","Trail information","Valley guides","Village arrival","Continuous 30 cm Alpine roof snow")
SLOPE_PREFIXES=("Long Piste | ","Piste Feature | ","Ridge lift rope","Ridge lift pylon ","Ridge lift cable head",
"Ridge lift station sign","Piste numbered panel","Piste wayfinding pole","Alpine chairlift | static sample",
"Supplemental ski lift | ","Snow Park | ","Marked piste name")
def classify(a):
    label=a["label"]; tags=set(a["tags"]); x,y,z=a["position"]
    protected=any(t.startswith(("EBM_RIVERCREST","EBM_FRANKIE_MONUMENT","EBM_VALLEYPARK","EBM_WOODLAND_013C","EBM_HOSTILE")) for t in tags)
    if protected:return None
    if tags&SKI_TAGS or any(t.startswith(("EBM_EXTRA_LIFT_BASE_","EBM_EXTRA_LIFT_SUMMIT_")) for t in tags):
        return "ski_semantic_tag"
    if -65000<x<25000 and 45000<y<115000 and label.startswith(SLOPE_PREFIXES):
        return "ski_named_structure"
    if -4000<x<8500 and 48000<y<68000 and (label.startswith(VILLAGE_PREFIXES) or ("EBM_DIMENSIONAL_SIGN" in tags and label.startswith(("Dimensional Sign | larch_bakery","Dimensional Sign | matterhorn_view_inn","Dimensional Sign | north_ridge_outfitters","Dimensional Sign | high_ridge_ski_hire","Dimensional Sign | high_ridge_ski_lodge"))) or ("EBM_ILLUMINATED_FASCIA" in tags and label.startswith(("Bakery | ","Outfitters | ")))):
        return "village_named_structure"
    return None
selected=[]
for a in data["actors"]:
    reason=classify(a)
    if reason:
        selected.append({k:a[k] for k in ("name","label","class","tags","position")}|{"reason":reason})
assert len({a["name"] for a in selected})==len(selected)
assert len(selected)>800 and len(selected)<2500, "scope unexpected"
receipt={"schema":1,"map_sha256":data["input_sha256"],"source_actor_count":data["actor_count"],
         "selected_count":len(selected),"selected":selected,"kind":"candidate_retirement_selection",
         "requires_replacement_ready":True,"preserve_main_world":True}
(ROOT/"ZermattRetirementSelection.json").write_text(json.dumps(receipt,indent=2),encoding="utf8")
print("Retirement selection",len(selected),collections.Counter(a["reason"] for a in selected))
print("Protected non-ski survey retained",data["actor_count"]-len(selected))



