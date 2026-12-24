import pathlib, sys
p=pathlib.Path(sys.argv[1])/"Source"/"ElasticBandManV2"
def change(name,old,new):
 f=p/name;s=f.read_text(encoding="utf-8-sig")
 if s.count(old)!=1: raise RuntimeError(f"{name}: expected exactly 1 match, got {s.count(old)}")
 f.write_text(s.replace(old,new),encoding="utf-8")
change("EBMWorld.h"," UPROPERTY() TObjectPtr<UAnimSequence> RunClip;"," UPROPERTY() TObjectPtr<UAnimSequence> RunClip;\n bool bOption1Hero=false,bHeroPalettePicker=false;\n int32 HeroPaletteIndex=-1;\n bool ApplyHeroPalette(int32 Index,bool bPersist);\n void InitializeHeroPalette();")
change("EBMWorld.h"," virtual void SetupInputComponent() override;"," virtual void SetupInputComponent() override;\n int32 HeroPaletteFocus=0,HeroSmokePhase=0;\n float HeroSmokeElapsed=0.f;\n bool bHeroPaletteTouchDown=false,bHeroSmokePalette=false,bHeroSmokeMotion=false;\n FVector HeroSmokeStart=FVector::ZeroVector;\n bool TickHeroPalette(AEBMCharacter& Hero);\n void TickOption1Smoke(AEBMCharacter& Hero,float Dt);")
change("EBMWorld.h"," virtual void DrawHUD() override;"," virtual void DrawHUD() override;\n void DrawHeroPalette(const AEBMCharacter& Hero);")
change("EBMWorld.cpp",'#include "EBMAssetShowroom.h"\n#include "EBMWorld.h"','#include "EBMWorld.h"\n#include "EBMAssetShowroom.h"')
change("EBMWorld.cpp",'#include "StreetCar.inl"','#include "StreetCar.inl"\n#include "Kismet/GameplayStatics.h"\n#include "EBMHeroPalette.inl"')
change("EBMWorld.cpp","    // Private desktop-only A/B preview. Ordinary play keeps the tested mesh.","""    if(FParse::Param(FCommandLine::Get(),TEXT("EBMOption1Hero"))){
        auto* Candidate=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Characters/EBMOption1/SK_Option1.SK_Option1"));
        auto* Walk=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/EBMOption1/AN_Option1_Walk.AN_Option1_Walk"));
        auto* Run=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/EBMOption1/AN_Option1_Run.AN_Option1_Run"));
        if(Candidate&&Walk&&Run&&Candidate->GetSkeleton()&&Walk->GetSkeleton()==Candidate->GetSkeleton()&&Run->GetSkeleton()==Candidate->GetSkeleton()){
            const auto Bounds=Candidate->GetBounds();
            const double Height=2.*Bounds.BoxExtent.Z;
            if(Height>0.01&&FMath::IsFinite(Height)){
                bOption1Hero=true;
                GetMesh()->SetSkeletalMesh(Candidate);
                const double Scale=170./Height;
                GetMesh()->SetRelativeScale3D(FVector(Scale));
                GetMesh()->SetRelativeLocation(FVector(0.,0.,-90.-(Bounds.Origin.Z-Bounds.BoxExtent.Z)*Scale));
                Proxy->SetVisibility(false);
                WalkClip=Walk;RunClip=Run;
                InitializeHeroPalette();
                UE_LOG(LogTemp,Display,TEXT("EBM_OPTION1_HERO active height=%.3f scale=%.3f bones=%d"),Height,Scale,GetMesh()->GetNumBones());
                return;
            }
        }
        UE_LOG(LogTemp,Warning,TEXT("EBM_OPTION1_HERO fallback to original: missing or mismatched asset"));
    }
    // Private desktop-only A/B preview. Ordinary play keeps the tested mesh.""")
change("EBMWorld.cpp","void AEBMController::PlayerTick(float Dt){Super::PlayerTick(Dt);","""void AEBMController::PlayerTick(float Dt){Super::PlayerTick(Dt);
if(auto* Hero=Cast<AEBMCharacter>(GetPawn());Hero&&Hero->bOption1Hero){
    TickOption1Smoke(*Hero,Dt);
    if(TickHeroPalette(*Hero))return;
}""")
change("EBMWorld.cpp","if(EBMArcade::Draw(*this,W,H,Font))return;","if(P->bHeroPalettePicker){DrawHeroPalette(*P);return;}\nif(EBMArcade::Draw(*this,W,H,Font))return;")
change("EBMRoofPilot.cpp","void AEBMController::RoofMouseDown()\n{","void AEBMController::RoofMouseDown()\n{\n    if(const auto* P=Cast<AEBMCharacter>(GetPawn());P&&P->bHeroPalettePicker)return;")
change("EBMRoofPilot.cpp","void AEBMController::RoofMouseUp()\n{","void AEBMController::RoofMouseUp()\n{\n    if(const auto* P=Cast<AEBMCharacter>(GetPawn());P&&P->bHeroPalettePicker){bLeftHeld=false;return;}")
change("EBMBuildingInteractions.cpp","void AEBMController::BuildingInteractPressed()\n{","void AEBMController::BuildingInteractPressed()\n{\n    if(const auto* P=Cast<AEBMCharacter>(GetPawn());P&&P->bHeroPalettePicker)return;")
change("EBMSaveGame.h","    UPROPERTY(SaveGame) float CameraZoom = 480.f;","    UPROPERTY(SaveGame) float CameraZoom = 480.f;\n    UPROPERTY(SaveGame) int32 HeroPaletteIndex = -1;")
change("EBMSaveGame.cpp","    if (XP.Num() != EBMProgression::SkillCount) return false;","    if (XP.Num() != EBMProgression::SkillCount || HeroPaletteIndex < -1 || HeroPaletteIndex >= 6) return false;")
change("EBMSaveGame.cpp","        Inventory.Num() != Other.Inventory.Num()) return false;","        HeroPaletteIndex != Other.HeroPaletteIndex || Inventory.Num() != Other.Inventory.Num()) return false;")
change("EBMSaveGame.cpp","    Data->CameraZoom = State.CameraZoom;","    Data->CameraZoom = State.CameraZoom;\n    Data->HeroPaletteIndex = Player.HeroPaletteIndex;")
change("EBMSaveGame.cpp","    OutState = {Data.bAxeEquipped, Data.TutorialMilestones, Data.bTutorialEnabled, Data.CameraZoom};","    OutState = {Data.bAxeEquipped, Data.TutorialMilestones, Data.bTutorialEnabled, Data.CameraZoom};\n    if(Data.HeroPaletteIndex>=0&&Player.bOption1Hero)Player.ApplyHeroPalette(Data.HeroPaletteIndex,true);")
print("Source changes applied to isolated candidate only")
