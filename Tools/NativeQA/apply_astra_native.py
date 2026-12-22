"""Apply opt-in Astra starter integration to the December native source snapshot.
Run only on a private duplicate, after the PR #19-24 source overlay. Does not
touch assets, maps, default launch flags, or existing keyboard/pad bindings.
All anchors are checked before writing; changed snapshots must be reviewed.
"""
from pathlib import Path
import argparse
import hashlib

def apply(project: Path):
    base = project / "Source/ElasticBandManV2"
    edits = {}
    def change(name, old, new):
        path = base / name
        data = edits.get(path)
        if data is None:
            data = path.read_text(encoding="utf-8-sig")
        if data.count(old) != 1:
            raise RuntimeError(f"Expected exactly one integration anchor in {name}: {old[:70]}")
        edits[path] = data.replace(old, new, 1)
    change("EBMWorld.h", '#include "EBMWorld.generated.h"', '#include "EBMAdventureRules.h"\n#include "EBMWorld.generated.h"')
    change("EBMWorld.h", ' void Notify(const FString& Text);', ''' bool AdventureEnabled() const;
 EBMAdventure::Journal StarterJournal;
 bool bStarterAxe=false,bStarterGuide=true;
 void RecordStarter(EBMAdventure::Lesson L);
 void Notify(const FString& Text);''')
    change("EBMWorld.cpp", '#include "EBMInventory.h"', '#include "EBMInventory.h"\n#include "EBMSaveGame.h"\n#include "Environment/EBMDayNightCycle.h"\n#include "UnrealClient.h"\n#include "HAL/PlatformMisc.h"')
    change("EBMWorld.cpp", 'void AEBMController::BeginPlay(){Super::BeginPlay();bShowMouseCursor=true;SetControlRotation(FRotator(-22,0,0));}', '''void AEBMController::BeginPlay(){Super::BeginPlay();bShowMouseCursor=true;SetControlRotation(FRotator(-22,0,0));
if(FParse::Param(FCommandLine::Get(),TEXT("EBMAstraScreenshot")) && GetWorld()->GetNetMode()==NM_Standalone) {
    FTimerHandle First,Late,Finish;
    GetWorldTimerManager().SetTimer(First,FTimerDelegate::CreateWeakLambda(this,[this]{
        for(TActorIterator<AEBMDayNightCycle> It(GetWorld());It;++It){It->FreezeClock(true);It->SetHour(12.0);break;}
        FScreenshotRequest::RequestScreenshot(false,true);
    }),8.f,false);
    GetWorldTimerManager().SetTimer(Late,FTimerDelegate::CreateWeakLambda(this,[this]{
        for(TActorIterator<AEBMDayNightCycle> It(GetWorld());It;++It){It->SetHour(18.0);break;}
        FTimerHandle Shot;
        GetWorldTimerManager().SetTimer(Shot,FTimerDelegate::CreateWeakLambda(this,[]{FScreenshotRequest::RequestScreenshot(false,true);}),3.f,false);
    }),17.f,false);
    GetWorldTimerManager().SetTimer(Finish,FTimerDelegate::CreateWeakLambda(this,[]{FPlatformMisc::RequestExitWithStatus(false,0);}),26.f,false);
}}''')
    change("EBMWorld.cpp", 'void AEBMCharacter::Notify(const FString& Text)', '''bool AEBMCharacter::AdventureEnabled() const
{
    return HasAuthority() && FParse::Param(FCommandLine::Get(),TEXT("EBMAdventure"));
}
void AEBMCharacter::RecordStarter(EBMAdventure::Lesson L)
{
    if(AdventureEnabled()) StarterJournal.Record(L);
}
void AEBMCharacter::Notify(const FString& Text)''')
    change("EBMWorld.cpp", '        Award(Scrap ? EEBMSkill::Salvaging : EEBMSkill::Gathering, 12);', '''        if(Tree) RecordStarter(EBMAdventure::Lesson::Log);
        if(Scrap && Inventory.FindRef(TEXT("Scrap metal"))>=3) RecordStarter(EBMAdventure::Lesson::Scrap);
        Award(Scrap ? EEBMSkill::Salvaging : EEBMSkill::Gathering, 12);''')
    change("EBMWorld.cpp", '            Inventory.Remove(TEXT("Logs"));', '''            RecordStarter(EBMAdventure::Lesson::Timber);
            Inventory.Remove(TEXT("Logs"));''')
    change("EBMWorld.cpp", '            Inventory.Add(TEXT("Basic axe"), Result.Axes);', '''            Inventory.Add(TEXT("Basic axe"), Result.Axes);
            RecordStarter(EBMAdventure::Lesson::Craft);''')
    change("EBMWorld.cpp", '            AdventureLoot = 0; AdventureBundles = 0;', '''            if(AdventureLoot>0 || AdventureBundles>0) RecordStarter(EBMAdventure::Lesson::Secure);
            AdventureLoot = 0; AdventureBundles = 0;''')
    change("EBMWorld.cpp", '    Target->HP -= Strike.damage;', '''    RecordStarter(EBMAdventure::Lesson::Hit);
    Target->HP -= Strike.damage;''')
    change("EBMWorld.cpp", '        AdventureLoot = EBMCombat::AddLoot(AdventureLoot, Target->Level);', '''        RecordStarter(EBMAdventure::Lesson::Defeat);
        AdventureLoot = EBMCombat::AddLoot(AdventureLoot, Target->Level);''')
    change("EBMWorld.cpp", '    Bands = Result.Bands; AdventureBundles = Result.Unsecured;', '''    RecordStarter(EBMAdventure::Lesson::Heal);
    Bands = Result.Bands; AdventureBundles = Result.Unsecured;''')
    change("EBMWorld.cpp", 'LaunchCharacter(FVector(0,0,480+Charge*380+', 'RecordStarter(EBMAdventure::Lesson::Launch);LaunchCharacter(FVector(0,0,480+Charge*380+')
    change("EBMAimedStretch.cpp", '    Hero.LaunchCharacter(Arc.Velocity,true,true);', '''    Hero.RecordStarter(EBMAdventure::Lesson::Launch);
    Hero.LaunchCharacter(Arc.Velocity,true,true);''')
    change("EBMWorld.cpp", 'else if (IsValid(Target) && Now >= NextAction) { NextAction = Now + 1.f; Act(); }', '''else if (IsValid(Target) && Now >= NextAction) {
    float Seconds=1.f;
    if(AdventureEnabled()) {
        using EBMAdventure::Work;
        switch(Target->Kind) {
        case EEBMKind::Tree: Seconds=float(EBMAdventure::JobSeconds(Work::Logs,Level(EEBMSkill::Gathering),bStarterAxe)); break;
        case EEBMKind::Rock: Seconds=float(EBMAdventure::JobSeconds(Work::Stone,Level(EEBMSkill::Gathering),false)); break;
        case EEBMKind::Scrap: Seconds=float(EBMAdventure::JobSeconds(Work::Scrap,Level(EEBMSkill::Salvaging),false)); break;
        default: break;
        }
    }
    NextAction = Now + Seconds; Act();
}''')
    change("EBMWorld.cpp", 'if(WasInputKeyJustPressed(EKeys::T)||(PadSki&&!bMiniMapExpanded&&!bKeyMarkerSettingsOpen))', '''if(P->AdventureEnabled() && !bMiniMapExpanded && !bKeyMarkerSettingsOpen &&
    !EBMAlpineSkiGear::Mounted(*P) && P->RoofPhase==AEBMCharacter::ERoofPhase::None &&
    !StretchFlightOwner.IsValid() && !StretchOwner.IsValid() && !P->GetAttachParentActor())
{
    using namespace EBMAdventure;
    if(WasInputKeyJustPressed(EKeys::F5)) P->bStarterGuide=!P->bStarterGuide;
    if(WasInputKeyJustPressed(EKeys::F9)) {
        if(ToggleAxe(P->Inventory.FindRef(TEXT("Basic axe")),P->bStarterAxe)) {
            if(P->bStarterAxe) P->RecordStarter(Lesson::Equip);
            P->Notify(P->bStarterAxe?TEXT("Basic axe equipped"):TEXT("Basic axe unequipped"));
        } else P->Notify(TEXT("Craft or obtain an axe first"));
    }
    const bool SaveKey=WasInputKeyJustPressed(EKeys::F6), LoadKey=WasInputKeyJustPressed(EKeys::F7);
    if(SaveKey || LoadKey) {
        bool Supported=true;
        for(const auto& Item : P->Inventory)
            if(!EBMSaveRules::KnownItem(*Item.Key,Item.Key.Len())) { Supported=false; break; }
        if(!Supported) P->Notify(TEXT("This starter save does not include ski or other expansion equipment"));
        else if(SaveKey && LoadKey) P->Notify(TEXT("Use one progress action at a time"));
        else if(SaveKey) {
            const EBMLocalSave::FPreferences State{P->bStarterAxe,P->StarterJournal.ForSave(),P->bStarterGuide,CameraZoomGoal};
            P->StarterJournal.Saved(EBMLocalSave::Save(*P,State));
        } else {
            EBMLocalSave::FPreferences State;
            if(EBMLocalSave::Load(*P,State)) {
                P->bStarterAxe=State.bAxeEquipped; P->bStarterGuide=State.bTutorialEnabled;
                P->StarterJournal.Restored(State.TutorialMilestones);
                CameraZoomGoal=State.CameraZoom;
            }
        }
    }
    if(P->GetCharacterMovement()->IsMovingOnGround() && P->GetVelocity().Size2D()>60.f &&
       (!PadMove.IsNearlyZero()||IsInputKeyDown(EKeys::W)||IsInputKeyDown(EKeys::A)||
        IsInputKeyDown(EKeys::S)||IsInputKeyDown(EKeys::D)||!CompactMove.IsNearlyZero()))
        P->RecordStarter(Lesson::Move);
}
if(WasInputKeyJustPressed(EKeys::T)||(PadSki&&!bMiniMapExpanded&&!bKeyMarkerSettingsOpen))''')
    change("EBMWorld.cpp", '    DrawStretchLandingHint(*PC);', '''    if(P->AdventureEnabled() && P->bStarterGuide && !PC->bMiniMapExpanded &&
        !PC->bKeyMarkerSettingsOpen && W>=900.f && H>=620.f)
    {
        using namespace EBMAdventure;
        const Supplies Bag{P->Inventory.FindRef(TEXT("Logs")), P->Inventory.FindRef(TEXT("Timber")),
            P->Inventory.FindRef(TEXT("Scrap metal")),P->Inventory.FindRef(TEXT("Basic axe")),
            P->AdventureLoot>0||P->AdventureBundles>0,
            P->Inventory.FindRef(TEXT("Healing bundle"))>0||P->AdventureBundles>0};
        static const TCHAR* Steps[]={TEXT("Move around"),TEXT("Charge and release a jump or stretch"),
            TEXT("Gather a log"),TEXT("Collect three scraps"),TEXT("Process logs at the sawmill"),
            TEXT("Craft an axe at the workbench"),TEXT("Equip the axe [F9]"),TEXT("Hit an enemy"),
            TEXT("Defeat an enemy"),TEXT("Secure loot at the shop"),TEXT("Use a healing bundle [H]"),
            TEXT("Save progress at rest [F6]"),TEXT("Load at the camp [F7]"),TEXT("Adventure complete!")};
        DrawRect(FLinearColor(.02f,.065f,.08f,.94f),10,166,350,189);
        DrawText(FString::Printf(TEXT("STARTER ADVENTURE  %d/13"),P->StarterJournal.Completed()),FLinearColor(.45f,1.f,.82f),18,174,Font);
        DrawText(Steps[static_cast<int>(Next(P->StarterJournal,Bag))],FLinearColor::White,18,196,Font);
        DrawText(P->bStarterAxe?TEXT("Axe equipped | F9 unequip"):TEXT("F9 equip axe | F5 hide guide"),FLinearColor::White,18,215,Font);
        DrawText(TEXT("F6 save | F7 load at campsite"),FLinearColor::White,18,233,Font,.88f);
        static const TCHAR* Skills[]={TEXT("Elasticity"),TEXT("Band capacity"),TEXT("Gathering"),TEXT("Salvaging"),TEXT("Crafting"),TEXT("Construction")};
        for(int I=0;I<6;++I) {
            const auto S=Progress(P->XP.IsValidIndex(I)?P->XP[I]:0);
            const float X=18.f+(I%2)*168.f,Y=250.f+(I/2)*30.f;
            DrawText(FString::Printf(TEXT("%s %d"),Skills[I],S.Level),FLinearColor::White,X,Y,Font,.85f);
            DrawRect(FLinearColor(.16f,.23f,.25f),X,Y+15.f,145.f,5.f);
            DrawRect(FLinearColor(.45f,1.f,.82f),X,Y+15.f,145.f*float(double(S.Current)/double(S.Span)),5.f);
        }
    }
    DrawStretchLandingHint(*PC);''')
    change("EBMWoodlandGameMode.cpp", '#include "EBMWorld.h"', '#include "EBMWorld.h"\n#include "Environment/EBMDayNightCycle.h"\n#include "Misc/CommandLine.h"\n#include "Misc/Parse.h"')
    change("EBMWoodlandGameMode.cpp", '    HospitalRecovery=Clinic;', '''    HospitalRecovery=Clinic;
    if(FParse::Param(FCommandLine::Get(),TEXT("EBMDynamicDayNight"))) {
        bool Existing=false;
        for(TActorIterator<AEBMDayNightCycle> It(W);It;++It){Existing=true;break;}
        if(!Existing) W->SpawnActor<AEBMDayNightCycle>();
    }''')
    for path in edits:
        print(path.name, "baseline", hashlib.sha256(path.read_bytes()).hexdigest())
    for path, data in edits.items():
        path.write_text(data, encoding="utf-8", newline="\n")
        print(path.name, "integrated", hashlib.sha256(path.read_bytes()).hexdigest())

if __name__ == "__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--private-candidate",required=True,type=Path)
    apply(parser.parse_args().private_candidate.resolve(strict=True))
