import pathlib,sys
p=pathlib.Path(sys.argv[1])/"EBMHeroPalette.inl"
s=p.read_text(encoding="utf-8-sig")
a='TEXT("meadow_golf_clubhouse"),TEXT("rivercrest_arcade")};'
b='TEXT("meadow_golf_clubhouse"),TEXT("rivercrest_arcade"),TEXT("cedar_tea_house"),TEXT("stonewatch_lantern_inn"),TEXT("old_terrace_services_canopy")};'
assert s.count(a)==1
s=s.replace(a,b)
a='static const double Yaws[]={-90,180,0,90,180,0,-90,-90,-90,90};'
b='static const double Yaws[]={-90,180,0,90,180,0,-90,-90,-90,90,180,0,180};'
assert s.count(a)==1
s=s.replace(a,b)
assert s.count('if(Step>=20)')==1
s=s.replace('if(Step>=20)','if(Step>=26)').replace('EBM_SIGN_NATIVE_CAMERA_PASS count=10','EBM_SIGN_NATIVE_CAMERA_PASS count=13')
p.write_text(s,encoding="utf-8")
print("Extended 13-location native camera QA")
