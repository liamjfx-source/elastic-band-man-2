"""Emit a local review patch against the actual expanded Windows source.

Reads only named source files. Never edits a project, runs git or copies
a game. Keep the resulting diff outside GitHub with the private donor.
"""
from pathlib import Path
import argparse
import difflib
import re


def write(folder, out):
    if out.exists() or out.suffix != '.patch':
        raise ValueError('Choose a new local .patch path')
    root = folder / 'Source' / 'ElasticBandManV2'
    if not root.is_dir() or out.resolve().is_relative_to(folder.resolve()):
        raise ValueError('Supply a project root and an output outside that project')
    before = {}
    after = {}
    problems = []

    def get(name):
        if name not in before:
            before[name] = (root/name).read_text(encoding='utf-8-sig')
            after[name] = before[name]
        return after[name]

    def once(name, old, new):
        s = get(name)
        if s.count(old) != 1:
            problems.append(f'{name} needs one unchanged site for {old[:88]}')
        else:
            after[name] = s.replace(old, new, 1)

    def start(name, signature, code):
        # Match only a definition, never a forward declaration or call.
        found = re.findall(re.escape(signature)+r'\s*\{', get(name))
        if len(found) != 1:
            problems.append(f'{name} needs one definition for {signature}')
        else:
            once(name, found[0], found[0]+'\n    '+code+'\n')

    h = 'EBMWorld.h'
    c = 'EBMWorld.cpp'
    if 'EBMCoilRoll::FRoll' in get(h) or 'EBMReach::FHand' in get(h):
        raise ValueError('Use a copy before the separate #127 and #128 host inserts.')
    once(h, '#include "EBMWorld.generated.h"', '''#include "ReachHand/EBMReachHand.h"
#include "CoilRoll/EBMCoilRoll.h"
#include "EBMWorld.generated.h"''')
    once(h, 'void CancelElasticPowers(){Swing.Cancel(*this);WallSpring.Clear();}', '''EBMReach::FHand ReachHand;
 EBMCoilRoll::FRoll CoilRoll;
 void DropHandAndRoll(){ReachHand.Cancel();if(CoilRoll.Busy())CoilRoll.Leave(*this);}
 void CancelElasticPowers(){Swing.Cancel(*this);WallSpring.Clear();DropHandAndRoll();}''')
    once(h, 'static bool CanFreeSwing(AEBMCharacter& H);', '''static bool OnFootBody(AEBMCharacter& H);
 static bool CanFreeSwing(AEBMCharacter& H);
 static bool CanReach(AEBMCharacter& H);
 static bool StandForAction(AEBMCharacter& H);
 static void ReadCoilRoll(AEBMCharacter& H,bool Run,bool Free);''')

    # Preserve the entire local #135 predicate, including newer service clauses.
    once(c, 'bool AEBMController::CanFreeSwing(AEBMCharacter& H)',
         '#include "HandAndRoll/Body.inl"\nbool AEBMController::OnFootBody(AEBMCharacter& H)')
    once(c, 'if(!P || P->Swing.Active()) return;\n    FHitResult Hit;',
         'if(!P || P->Swing.Active() || !StandForAction(*P)) return;\n    FHitResult Hit;')
    once(c, 'if(GetCharacterMovement()->IsMovingOnGround())WallSpring.Clear();',
         '''if(GetCharacterMovement()->IsMovingOnGround())WallSpring.Clear();
    if(ReachHand.Active())ReachHand.Tick(*this,AEBMController::CanReach(*this));
    if(CoilRoll.Busy() && !AEBMController::OnFootBody(*this))CoilRoll.Leave(*this);''')
    start(c, 'void AEBMCharacter::Ping(bool bSpecial)',
          'if(!AEBMController::StandForAction(*this)) return;')
    start(c, 'void AEBMCharacter::Act()',
          'if(!AEBMController::StandForAction(*this)) return;')
    # On a compact touch charge that did not use the keyboard branch the
    # release still has to respect the real standing size.
    start(c, 'void AEBMCharacter::ReleaseJump()',
          'if(bCharging && !AEBMController::StandForAction(*this)){bCharging=false;Charge=0.f;return;}')

    # A short click continues through existing UI and map handling first.
    once(c, 'if(TryClickMiniMap(X,Y))return;if(auto* Rail=',
         '''if(TryClickMiniMap(X,Y))return;
if(auto* Body=Cast<AEBMCharacter>(GetPawn());Body&&!StandForAction(*Body))return;
if(auto* Rail=''')
    once(c, 'if(TryClickWorldActor(Hit.GetActor()))return;P->Select(',
         '''if(TryClickWorldActor(Hit.GetActor()))return;
if(P->ReachHand.Select(*P,O,D,CanReach(*P)))return;
P->Select(''')
    # Preserve #114 car priority and current actor/node/service fallbacks.
    # No blocking hit is needed to select a non-colliding loose band.
    query = 'FCollisionQueryParams Query(SCENE_QUERY_STAT(EBMGamepadInteract),false,&Hero);'
    ray = '''if(DeprojectScreenPositionToWorld(AimX,AimY,Start,Direction)&&
       GetWorld()->LineTraceSingleByChannel(Hit,Start,Start+Direction*15000.,ECC_Visibility,Query)){'''
    once(c, query+'\n    '+ray, query+'''
    if(!StandForAction(Hero)) return;
    const bool BodyRay=DeprojectScreenPositionToWorld(AimX,AimY,Start,Direction);
    const bool BodyHit=BodyRay && GetWorld()->LineTraceSingleByChannel(
        Hit,Start,Start+Direction*15000.,ECC_Visibility,Query);
    if(BodyHit){''')
    once(c, '''if(TryClickWorldActor(Hit.GetActor()))return;
        if(auto* Node=Cast<AEBMNode>(Hit.GetActor())){''', '''if(TryClickWorldActor(Hit.GetActor()))return;
    }
    if(BodyRay && Hero.ReachHand.Select(Hero,Start,Direction,CanReach(Hero)))return;
    if(BodyHit){
        if(auto* Node=Cast<AEBMNode>(Hit.GetActor())){''')

    # Action exclusion belongs to each action. Never return from the
    # player tick here. Movement and looking must work under a low lintel.
    once(c, 'if(PadBack){P->Swing.Cancel(*P);', 'if(PadBack){P->DropHandAndRoll();P->Swing.Cancel(*P);')
    once(c, 'if(PadAttack)GTASelectEnemy(*P,', 'if(PadAttack&&StandForAction(*P))GTASelectEnemy(*P,')
    once(c, 'if(PadUse&&!bMiniMapExpanded&&!bKeyMarkerSettingsOpen){',
         'if(PadUse&&!bMiniMapExpanded&&!bKeyMarkerSettingsOpen&&StandForAction(*P)){')
    once(c, 'const bool bSpringFree=EBMWallSpring::FSpring::Enabled()',
         'const bool bSpringFree=!P->CoilRoll.Busy() && !P->ReachHand.Active() && EBMWallSpring::FSpring::Enabled()')
    once(c, 'if(bJumpEdge && !bWallPress) P->bCharging=true;',
         'if(bJumpEdge && !bWallPress && StandForAction(*P)) P->bCharging=true;')
    once(c, 'if(TouchRole[I]==3)P->bCharging=true;',
         'if(TouchRole[I]==3&&StandForAction(*P))P->bCharging=true;')
    once(c, 'const bool Other=Right||Space||PadUse||PadSki||',
         'const bool Other=P->CoilRoll.Busy()||P->ReachHand.Active()||Right||Space||PadUse||PadSki||')
    move = 'P->AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y),FMath::Clamp(R,-1.f,1.f));'
    once(c, move+'}}', move+'''}
ReadCoilRoll(*P,Run||P->bRunning,
    !Mouse && !Right && !Space && !PadGrapple && !PadUse && !PadSki && !PadStretch &&
    !TouchAim && !PadMap && !bLeftHeld && !bZermattRailPanelHeld &&
    !IsInputKeyDown(EKeys::E) && !IsInputKeyDown(EKeys::F) && !IsInputKeyDown(EKeys::Q) &&
    !(bGTA && (PadAttack || PadPower || PadHeal || PadPack || PadBack)));
}''')

# Service boundaries. Keep stow/cancel in the owners as a second line of defence.
    building = 'EBMBuildingInteractions.cpp'
    start(building, 'void AEBMController::BuildingInteractPressed()',
          'if(auto* Body=Cast<AEBMCharacter>(GetPawn()); Body && !StandForAction(*Body)) return;')
    start('EBMAlpineSkiGear.inl', 'bool Toggle(AEBMCharacter& Hero,AEBMController& PC)',
          'if(!AEBMController::StandForAction(Hero)) return true;')
    start('Meridian/EBMMeridianCar.cpp', 'bool AEBMMeridianCar::Board(AEBMCharacter& Player,APlayerController& PC)',
          'if(!AEBMController::StandForAction(Player)) return false;')
    once('StreetCar.inl', 'bool Pressed=PC.bStreetInteractQueued; PC.bStreetInteractQueued=false;',
         '''bool Pressed=PC.bStreetInteractQueued; PC.bStreetInteractQueued=false;
        if(Pressed && P && !Driver.IsValid() && !AEBMController::StandForAction(*P))Pressed=false;''')
    # The rail entry guard precedes seat allocation and the wallet commit.
    rail = 'AlpineRail/EBMGornergratRail.cpp'
    once(rail, 'const int32 EntryDoor=BoardingSide(Hero);', '''if(auto* Body=Cast<AEBMCharacter>(Hero);Body&&!AEBMController::StandForAction(*Body))return;
    const int32 EntryDoor=BoardingSide(Hero);''')
    once('EBMDevAtlas.cpp', 'const FVector2D Requested=DevAtlasTarget.GetValue();bool Safe=',
         '''if(!AEBMController::StandForAction(*Hero))return;
        const FVector2D Requested=DevAtlasTarget.GetValue();bool Safe=''')
    once('StretchTargeting/EBMPingControls.cpp', 'Hero->Swing.Cancel(*Hero);Hero->WallSpring.Update(*Hero,false,false);',
         'Hero->DropHandAndRoll();Hero->Swing.Cancel(*Hero);Hero->WallSpring.Update(*Hero,false,false);')
    once('EBMStartMenuBridge.inl', 'MenuHero->Swing.Cancel(*MenuHero);MenuHero->WallSpring.Update(*MenuHero,false,false);',
         'MenuHero->DropHandAndRoll();MenuHero->Swing.Cancel(*MenuHero);MenuHero->WallSpring.Update(*MenuHero,false,false);')
    once('EBMRoofPilot.cpp', 'if(!FindRoofGrip(Surface,Grip))return false;',
         '''if(!AEBMController::StandForAction(*this))return true;
    if(!FindRoofGrip(Surface,Grip))return false;''')

    # Compact touch may put the jump in the initial role assignment in
    # different whitespace. Only wrap the assignment itself. ReleaseJump,
    # StartGrab and BuildingInteractPressed are independently guarded.
    compact = 'EBMCompactTouch.cpp'
    sites = re.findall(r'\bHero\.bCharging\s*=\s*true\s*;', get(compact))
    if len(sites) == 1:
        once(compact, sites[0], '{if(AEBMController::StandForAction(Hero))Hero.bCharging=true;}')
    elif sites:
        problems.append('EBMCompactTouch.cpp has several jump press sites')
    elif 'Hero.ReleaseJump()' not in get(compact):
        problems.append('EBMCompactTouch.cpp missing #135 jump release')
    else:
        print('Compact charge has a different spelling. Review its press before promotion.')

    if problems:
        raise ValueError('Review these private differences before fitting. No output written.\n'+'\n'.join(problems))
    diffs = []
    for rel in before:
        f = 'Source/ElasticBandManV2/'+rel
        if before[rel]==after[rel]:
            continue
        difference = difflib.unified_diff(before[rel].splitlines(True),
                                         after[rel].splitlines(True),
                                         'a/'+f, 'b/'+f)
        for line in difference:
            if line.endswith('\n'):
                diffs.append(line)
            else:
                diffs.append(line+'\n\\ No newline at end of file\n')
    with out.open('x',encoding='utf-8',newline='\n') as dst:
        dst.writelines(diffs)
    print('Written for private review only', out)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('project', type=Path)
    cli.add_argument('out', type=Path)
    args = cli.parse_args()
    write(args.project, args.out)

