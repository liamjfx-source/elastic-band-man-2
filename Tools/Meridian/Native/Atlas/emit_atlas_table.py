import json,pathlib,argparse
parser=argparse.ArgumentParser();parser.add_argument("project",type=pathlib.Path);r=parser.parse_args().project.resolve()
d=json.loads((r/'MeridianFit01'/'MeridianAtlasPreview.json').read_text())
f=lambda s:'TEXT('+json.dumps(s,ensure_ascii=False)+')'
v=lambda p:'{'+','.join(f'{x:.3f}' for x in p)+'}'
out=['// Generated from the verified provisional native map receipt.', 'static void MeridianIndex(UWorld& World) {', 'if(World.GetPackage()->GetName()!='+f(d['new_map'])+')return;', 'bool Ground=false,Road=false,Structures=false;', 'for(TActorIterator<AActor> It(&World);It;++It){Ground|=It->ActorHasTag(TEXT("EBM_MERIDIAN_GROUND"));Road|=It->ActorHasTag(TEXT("EBM_MERIDIAN_ROAD"));Structures|=It->ActorHasTag(TEXT("EBM_MERIDIAN_STRUCTURE"));}', 'if(!Ground||!Road||!Structures)return;', 'struct FMeridianRoadRow {FVector A,B; double Half; const TCHAR* Label;};','static const FMeridianRoadRow Roads[]={']
n=0
for x in d['features']:
 if x['kind']!='road':continue
 ps=x['points']; pairs=list(zip(ps,ps[1:]))
 if x.get('closed') and ps[-1]!=ps[0]:pairs.append((ps[-1],ps[0]))
 for a,b in pairs:
  if a[:2]==b[:2]:continue
  out.append('{'+v(a)+','+v(b)+','+str(x['width_cm']/2)+','+f(x['label'])+'},');n+=1
out+=['};','for(const auto& R:Roads)Ribbon(R.A,R.B,R.Half,Kind::Road,R.Label,TEXT("MeridianRoad"));','struct FMeridianBuildingRow {const TCHAR* Label;FVector Corners[4];};','static const FMeridianBuildingRow Buildings[]={']
nb=0
for x in d['features']:
 if x['kind']!='building':continue
 out.append('{'+f(x['label'])+',{'+','.join(v(p) for p in x['points'])+'}},');nb+=1
out+=['};','for(const auto& B:Buildings){auto& E=Entries.AddDefaulted_GetRef();E.Kind=Kind::Building;E.Category=TEXT("MeridianBuilding");E.Label=B.Label;E.Center=FVector::ZeroVector;for(int I=0;I<4;++I){E.Corners[I]=B.Corners[I];E.Center+=E.Corners[I]*.25;}}']
for x in d['features']:
 if x['kind']=='district':out.append('Pin('+f(x['label'])+',TEXT("City"),FVector('+','.join(str(y) for y in x['points'][0])+'));')
out+=['}']
(r/'Source'/'ElasticBandManV2'/'EBMMeridianMapIndexOptimized.inl').write_text('\n'.join(out)+'\n',encoding='utf8')
print('same native indexed rows',n,nb)
