from pathlib import Path
import sys
p=Path(sys.argv[1]).resolve()
f=p/'EBMCoilAnim.h'
s=f.read_text(encoding='utf-8-sig')
anchor='    void Drive(AEBMCharacter& Hero, float Dt, bool bSki);'
assert s.count(anchor)==1
s=s.replace(anchor,anchor+'\n    FName GetSmokeState() const { return Current; }\n    int32 GetSmokeClipCount() const { return Clips.Num(); }')
f.write_text(s,encoding='utf-8')
f=p/'EBMHeroPalette.inl';s=f.read_text(encoding='utf-8-sig')
a='  bool Mats=true;for(int32 I=0;I<6;++I)Mats &= EBMHeroPalette::Material(I)!=nullptr;'
b='  const bool Coil=UEBMCoilAnim::Find(Hero)!=nullptr;\n  bool Mats=true;for(int32 I=0;I<6;++I){auto* M=Coil?LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Characters/ClassicCoil/M_%s.M_%s"),EBMHeroPalette::Names[I],EBMHeroPalette::Names[I])):EBMHeroPalette::Material(I);Mats &= M!=nullptr;}'
assert s.count(a)==1;s=s.replace(a,b)
a='  const bool Chosen=Hero.ApplyHeroPalette(1,true);'
b='  bool Chosen=true;for(int32 I=0;I<6;++I)Chosen &= Hero.ApplyHeroPalette(I,true);\n  Chosen &= Hero.ApplyHeroPalette(1,true);'
assert s.count(a)==1;s=s.replace(a,b)
a='  bHeroSmokeMotion=A&&A->GetCurrentAsset()==Hero.WalkClip&&FVector::Dist2D(HeroSmokeStart,Hero.GetActorLocation())>50.;'
b='  auto* Coil=UEBMCoilAnim::Find(Hero);\n  const bool Anim=Coil?(Coil->GetSmokeState()==FName(TEXT("Walk"))||Coil->GetSmokeState()==FName(TEXT("Run"))):(A&&A->GetCurrentAsset()==Hero.WalkClip);\n  bHeroSmokeMotion=Anim&&FVector::Dist2D(HeroSmokeStart,Hero.GetActorLocation())>50.;'
assert s.count(a)==1;s=s.replace(a,b)
a='  const bool Mesh=Hero.bOption1Hero&&Hero.GetMesh()->GetSkeletalMeshAsset()&&Hero.GetMesh()->GetSkeletalMeshAsset()->GetName()==TEXT("SK_Option1");'
b='  const bool ExpectedCoil=FParse::Param(FCommandLine::Get(),TEXT("EBMClassicCoil"));\n  auto* Coil=UEBMCoilAnim::Find(Hero);\n  const bool Mesh=Hero.bOption1Hero&&Hero.GetMesh()->GetSkeletalMeshAsset()&&Hero.GetMesh()->GetSkeletalMeshAsset()->GetName()==(ExpectedCoil?TEXT("SK_Coil"):TEXT("SK_Option1"))&&(!ExpectedCoil||Coil);'
assert s.count(a)==1;s=s.replace(a,b)
a='  const bool Passed=Mesh&&Clips&&bHeroSmokeMotion&&bHeroSmokePalette;'
b='  const bool Passed=Mesh&&Clips&&bHeroSmokeMotion&&bHeroSmokePalette&&(!ExpectedCoil||(Coil&&Coil->GetSmokeClipCount()==15));'
assert s.count(a)==1;s=s.replace(a,b)
a='  UE_LOG(LogTemp,Display,TEXT("EBM_OPTION1_SMOKE_%s mesh=%d clips=%d palette=%d movement=%d"),Passed?TEXT("PASS"):TEXT("FAIL"),Mesh,Clips,bHeroSmokePalette,bHeroSmokeMotion);'
b='  UE_LOG(LogTemp,Display,TEXT("EBM_%s_SMOKE_%s mesh=%d clips=%d palette=%d movement=%d"),ExpectedCoil?TEXT("COIL"):TEXT("OPTION1"),Passed?TEXT("PASS"):TEXT("FAIL"),Mesh,Clips,bHeroSmokePalette,bHeroSmokeMotion);'
assert s.count(a)==1;s=s.replace(a,b)
f.write_text(s,encoding='utf-8')
print("Coil smoke adapter staged; private save slot preserved")
