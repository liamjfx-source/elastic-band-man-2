#include "EBMWoodlandGuide.h"

#include "EBMProfileStore.h"
#include "EBMBackpack.h"
#include "EBMWorld.h"
#include "EBMWoodlandRules.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerStart.h"

namespace EBMWoodlandGuide
{
namespace
{
using D = EDestination;
using H = EHint;

D Match(EBMWoodland::Kind Expected, EEBMKind Actual)
{
    using K = EBMWoodland::Kind;
    switch (Expected)
    {
    case K::Tree: return Actual == EEBMKind::Tree ? D::FallenLog : D::None;
    case K::Scrap: return Actual == EEBMKind::Scrap ? D::Scrap : D::None;
    case K::Sawmill: return Actual == EEBMKind::Sawmill ? D::Sawmill : D::None;
    case K::Workbench: return Actual == EEBMKind::Workbench ? D::Bench : D::None;
    case K::Enemy: return Actual == EEBMKind::Enemy ? D::Experiment : D::None;
    case K::Shop: return Actual == EEBMKind::Shop ? D::Shop : D::None;
    default: return D::None;
    }
}

bool Supported(const AEBMCharacter& Player)
{
    for (const auto& Item : Player.Inventory)
        if (!EBMSaveRules::KnownItem(*Item.Key, Item.Key.Len())) return false;
    return true;
}

bool AtRest(const AEBMCharacter& Player)
{
    const auto* Motion = Player.GetCharacterMovement();
    return Motion && Motion->IsMovingOnGround() && Player.GetVelocity().SizeSquared() < 100.0 &&
        Player.Bands > 0 && !Player.GetAttachParentActor() && !Player.bCharging && !Player.bGrappling &&
        Player.Aggro.IsEmpty() && !IsValid(Player.Target.Get()) && !Player.PendingSpecial.IsValid();
}
}

FRuntime::FRuntime(AEBMCharacter& Player)
{
    if (UWorld* World = Player.GetWorld()) Bind(*World);
}

void FRuntime::Bind(UWorld& World)
{
    LastBind = World.GetTimeSeconds();
    Camp.Reset();
    Targets.Reset();
    int32 Starts = 0;
    for (TActorIterator<APlayerStart> It(&World); It; ++It)
    {
        if (!It->ActorHasTag(TEXT("EBM_WOODLAND_013C")) ||
            !It->ActorHasTag(TEXT("EBM_ID=player.start"))) continue;
        Camp = *It;
        ++Starts;
    }
    if (Starts != 1) Camp.Reset();

    // Iterate only bound runtime nodes. Decorative props, arbitrary markers
    // and same-kind actors in another district are never tutorial objectives.
    TArray<AEBMNode*> Nodes;
    for (TActorIterator<AEBMNode> It(&World); It; ++It) Nodes.Add(*It);
    for (const auto& Spec : EBMWoodland::Bindings)
    {
        const FName Id(*FString::Printf(TEXT("EBM_BOUND=%s"), ANSI_TO_TCHAR(Spec.Id)));
        AEBMNode* Found = nullptr;
        for (auto* Node : Nodes)
        {
            if (!Node->ActorHasTag(Id)) continue;
            if (Found) { Found = nullptr; break; }
            Found = Node;
        }
        if (!Found) continue;
        const auto Kind = Match(Spec.Type, Found->Kind);
        if (Kind != D::None) Targets.Add(FTarget{Found, Kind});
    }
}

void FRuntime::FindDestination(AEBMCharacter& Player, double Now)
{
    View.Destination.Reset();
    View.bInReach = View.bClear = false;
    bWaitingForRespawn = false;
    ReadyTime = -1.0;
    const auto Wanted = View.Goal.Destination;
    if (Wanted == D::None) return;
    if (Wanted == D::Camp)
    {
        if (Camp.IsValid()) View.Destination = Camp.Get();
        return;
    }

    const FVector Origin = Player.GetActorLocation();
    double Closest = TNumericLimits<double>::Max();
    const bool Enemy = Wanted == D::Experiment;
    const auto* Fighting = Player.Target.Get();
    for (const auto& Candidate : Targets)
    {
        auto* Node = Candidate.Node.Get();
        if (Candidate.Destination != Wanted || !Node || Node->GetWorld() != Player.GetWorld()) continue;
        if (Enemy && IsValid(Fighting) && Fighting->Kind == EEBMKind::Enemy && Fighting != Node) continue;
        if (Node->bDepleted)
        {
            if (Node->RespawnAt > Now && (ReadyTime < 0 || Node->RespawnAt < ReadyTime))
                ReadyTime = Node->RespawnAt;
            continue;
        }
        if (Node->GetActorLocation().ContainsNaN()) continue;
        const double Dist = FVector::DistSquared(Origin, Node->GetActorLocation());
        if (Dist < Closest)
        {
            Closest = Dist;
            View.Destination = Node;
        }
    }
    auto* Node = Cast<AEBMNode>(View.Destination.Get());
    if (!Node)
    {
        bWaitingForRespawn = ReadyTime > Now;
        return;
    }
    const FVector Point = Node->GetActorLocation();
    const double Range = EBMProgression::AttackRangeCm(Player.Level(EEBMSkill::Elasticity));
    View.bInReach = Enemy ? (Closest <= Range * Range && Node->WithinHome(Origin)) :
        (FVector::Dist2D(Origin, Point) <= 280.0 && FMath::Abs(Point.Z - Origin.Z) <= 280.0);
    if (View.bInReach)
    {
        FCollisionQueryParams Params;
        Params.AddIgnoredActor(&Player);
        FHitResult Hit;
        View.bClear = !Player.GetWorld()->LineTraceSingleByChannel(Hit, Origin, Point, ECC_Visibility, Params)
            || Hit.GetActor() == Node;
    }
}

void FRuntime::Refresh(AEBMCharacter& Player, const FProgress& Progress, const EBMProfiles::FCard& Slot,
                       bool bCanShow, bool bForce)
{
    UWorld* World = Player.GetWorld();
    if (!World) { View.bVisible = View.bTracking = false; return; }
    const double Now = World->GetTimeSeconds();
    const bool Visible = Progress.bVisible && bCanShow;
    const auto Changes = (Progress.Earned ^ View.Book.Earned) & EBMAdventure::All;
    if (!bForce && !bInitial && !Changes && Visible == bLastVisible &&
        bCanShow == bLastCanShow && Now < NextUpdate) return;
    bLastCanShow = bCanShow;
    NextUpdate = Now + .125;
    const auto NewBits = Changes & Progress.Earned;
    if (!bInitial && NewBits && Visible && bLastVisible)
    {
        for (int32 I = 0; I < static_cast<int32>(Lesson::Count); ++I)
        {
            const auto Step = static_cast<Lesson>(I);
            if (NewBits & EBMAdventure::Bit(Step)) View.Milestone = LessonTitle(Step);
        }
        CelebrateUntil = Now + 2.6;
    }
    if (!Visible || Now > CelebrateUntil) View.Milestone.Reset();
    const bool JustShown = Visible && !bLastVisible;
    View.bAxeEquipped = Progress.bAxeEquipped;
    View.Book.Earned = Progress.Earned;
    View.bVisible = Visible;
    bLastVisible = Visible;
    // Observe the actual awards. A new pawn or a restored profile starts
    // with a fresh baseline, even if it already has high levels.
    bool HasXP = false;
    if (Now > LevelUntil || !Visible) View.LevelUp.Reset();
    for (int32 I = 0; I < EBMProgression::SkillCount; ++I)
    {
        const int64 XP = Player.XP.IsValidIndex(I) ? Player.XP[I] : 0;
        const int32 Level = EBMProgression::LevelForXp(XP);
        HasXP |= XP > 0;
        if (!bInitial && Visible && LastLevels[I] > 0 && Level > LastLevels[I])
        {
            View.LevelUp = FString::Printf(TEXT("%s  %d   %s"), EBMBackpack::SkillName(I), Level,
                *EBMBackpack::Benefit(I, Level));
            LevelUntil = Now + 4.0;
        }
        LastLevels[I] = Level;
    }
    bInitial = false;
    if (!Visible && !bForce && Training.Tracking == EBMBackpack::EPin::None)
    {
        View.bTracking = false;
        return;
    }
    const auto Stock = EBMBackpack::ReadStock(Player);
    Training.Observe(Stock.Bag);
    View.PinLine = EBMBackpack::PlanLine(Stock, Training.Tracking);
    View.bTracking = bCanShow && !View.PinLine.IsEmpty();
    if (!Visible && !bForce) { ++View.Revision; return; }

    FSituation State;
    State.Book = View.Book;
    State.Bag = Stock.Bag;
    State.bHurt = Player.Bands > 0 && Player.Bands < Player.MaxBands();
    State.bInCombat = !Player.Aggro.IsEmpty();
    State.bFighting = IsValid(Player.Target.Get()) && Player.Target->Kind == EEBMKind::Enemy &&
        !Player.Target->bDepleted;
    State.bWritable = Slot.Writable();
    State.bSupportedPack = Supported(Player);
    State.bAtCamp = Camp.IsValid() && FVector::Dist(Player.GetActorLocation(), Camp->GetActorLocation()) <= 300.;
    State.bAtRest = AtRest(Player);
    View.Goal = NextGoal(State);
    // A new exercise after Save should never lead straight into discarding it.
    if (Training.Dirty() && (View.Goal.Hint == H::ReturnToCamp || View.Goal.Hint == H::Reload))
    {
        View.Goal = {Lesson::Save, !State.bWritable ? H::ReadOnly :
            !State.bSupportedPack ? H::UnsupportedPack : !State.bAtRest ? H::Settle : H::Save};
    }
    // Consuming a recipe can leave zero-count keys in the native inventory.
    // The suggestion must use the same positive stacks as the Items page.
    bool HasStack = false;
    for (const auto& Pair : Player.Inventory)
    {
        if (Pair.Value > 0) { HasStack = true; break; }
    }
    View.Practice = Training.Suggest(View.Book, HasStack, HasXP, State.Bag.AtRisk,
        State.bInCombat || State.bFighting, View.Goal.Hint == H::Heal);
    View.PackPrompt.Reset();
    if (View.Practice != EBMBackpack::EDrill::Count)
        View.PackPrompt = FString(TEXT("Backpack   /   ")) + EBMBackpack::DrillPrompt(View.Practice);
    if (View.Goal.Hint == H::Finished && (!View.bComplete || JustShown)) FinishedUntil = Now + 7.0;
    View.bComplete = View.Goal.Hint == H::Finished;
    if (View.bComplete && Now > FinishedUntil) View.bVisible = false;
    FindDestination(Player, Now);
    if (View.Goal.Destination != D::None && !View.Destination.IsValid() &&
        !bWaitingForRespawn && Now - LastBind >= 4.0)
    {
        Bind(*World);
        FindDestination(Player, Now);
    }
    Describe(Player, State, Progress);
    View.Direction.Reset();
    if (const auto* Actor = View.Destination.Get())
    {
        const float Metres = static_cast<float>(FVector::Dist(Player.GetActorLocation(), Actor->GetActorLocation()) / 100.);
        if (View.bInReach) View.Direction = View.bClear ? TEXT("In reach") : TEXT("Blocked");
        else if (Metres >= 1000.f) View.Direction = FString::Printf(TEXT("%.1f km"), Metres / 1000.f);
        else View.Direction = FString::Printf(TEXT("%.0f m"), FMath::Max(1.f, Metres));
    }
    ++View.Revision;
}

const TCHAR* LessonTitle(Lesson Step)
{
    static const TCHAR* const Names[] = {
        TEXT("Explore camp"), TEXT("Elastic launch"), TEXT("Gather a log"),
        TEXT("Collect three scraps"), TEXT("Mill the log"), TEXT("Craft a basic axe"),
        TEXT("Equip your axe"), TEXT("Land a hit"), TEXT("Win a fight"),
        TEXT("Secure your loot"), TEXT("Mend your bands"), TEXT("Save progress"),
        TEXT("Reload at camp")
    };
    static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(Lesson::Count));
    return Step < Lesson::Count ? Names[static_cast<int32>(Step)] : TEXT("Woodland complete");
}

void FRuntime::Describe(const AEBMCharacter& Player, const FSituation& State, const FProgress& Progress)
{
    const auto& Bag = State.Bag;
    View.Title = LessonTitle(View.Goal.Step);
    View.Status.Reset();
    View.Detail.Reset();
    View.Instruction.Reset();
    const auto Say = [this](const TCHAR* Short, const TCHAR* Long)
    {
        View.Instruction = Short;
        View.Detail = Long;
    };
    switch (View.Goal.Hint)
    {
    case H::Walk:
        Say(TEXT("Walk a few steps away from the tent."),
            TEXT("Use WASD, the left stick or the movement pad. Drag or use the right stick to look around. Scroll or pinch to zoom. Explore in any order."));
        View.Status = TEXT("WASD   /   Left stick   /   Movement pad");
        break;
    case H::Launch:
        Say(Player.bCharging ? TEXT("Let go to spring into the air.") : TEXT("Hold Jump for a moment, then release."),
            TEXT("Hold Space, A or Jump for half a second on the ground, then release. For aimed stretch, hold V or RT, aim at a clear landing spot and release."));
        View.Status = Player.bCharging ?
            FString::Printf(TEXT("Tension   %d%%"), FMath::Clamp(FMath::RoundToInt(Player.Charge * 100.f), 0, 100))
            : TEXT("Space   /   A   /   Jump");
        break;
    case H::GatherLog:
        Say(TEXT("Get close to a fallen log and select it."),
            TEXT("Click the log, press X or tap Use. Keep still. Open Backpack, select Logs and check your stack. Each log makes two timber."));
        View.Status = FString::Printf(TEXT("Logs   %d"), Bag.Logs);
        break;
    case H::GatherScrap:
        Say(TEXT("Collect metal from the small scrap piles."),
            TEXT("Collect three scraps for the axe. In Backpack, open Skills and select Salvaging. Each scrap earns 12 XP."));
        View.Status = FString::Printf(TEXT("Scrap   %d / 3"), FMath::Min(Bag.Scrap, 3));
        break;
    case H::Process:
        Say(TEXT("Use the sawmill to turn logs into timber."),
            TEXT("Check Recipes in Backpack, then use the mill. It turns every log into two timber. Check Crafting for the XP you earned."));
        View.Status = FString::Printf(TEXT("Logs   %d     Timber   %d"), Bag.Logs, Bag.Timber);
        break;
    case H::Craft:
        Say(TEXT("Use the workbench to make a basic axe."),
            TEXT("Track the basic axe under Backpack, Recipes. Use the workbench with two timber and three scrap metal. Find your new axe in Gear."));
        View.Status = FString::Printf(TEXT("Timber   %d / 2     Scrap   %d / 3"), FMath::Min(Bag.Timber, 2), FMath::Min(Bag.Scrap, 3));
        break;
    case H::Equip:
        if (Progress.bAxeEquipped)
            Say(TEXT("Put the axe away, then equip it again."),
                TEXT("This save already has the axe equipped. Put it away first, then equip it to practise. It stays in your pack."));
        else
            Say(TEXT("Backpack, Gear, Equip axe. Or press F9."),
                TEXT("Open Backpack and pick Gear. Equip the basic axe to gather logs faster. Putting it away keeps it in your pack. F9 also works."));
        View.Status = Progress.bAxeEquipped ? TEXT("Axe equipped") : TEXT("Axe ready in your pack");
        break;
    case H::FirstHit:
        Say(State.bFighting ? TEXT("Stay in reach until a band hits.") : TEXT("Select the Failed Experiment to attack."),
            TEXT("Choose Ready band ping under Gear. Select an enemy in reach. Pings repeat until you move away. Look under Skills for Elasticity and Band capacity XP."));
        break;
    case H::Defeat:
        Say(TEXT("Keep the enemy in reach to win the fight."),
            TEXT("Watch your bands. Normal pings repeat on their own. Q uses special energy. Move away to break off if you need room."));
        break;
    case H::FightAgain:
        View.Title = Bag.AtRisk ? TEXT("Recover a bundle") : TEXT("Find fresh loot");
        Say(TEXT("Defeat the Failed Experiment for more loot."),
            TEXT("Unsecured loot can be lost at the hospital. Fight again to earn valuables and a healing bundle. Your earlier lessons stay complete."));
        break;
    case H::Escape:
        View.Title = TEXT("Break pursuit");
        Say(TEXT("Move away from the enemy until you are safe."),
            TEXT("Leave the fight before selling loot or saving. If you want to finish the fight instead, get in range and select the enemy again."));
        View.Status = TEXT("In combat");
        break;
    case H::Sell:
        Say(TEXT("Take your winnings to the Woodland shop."),
            TEXT("Open Backpack, then Loot. Compare what the shop protects with what hospital recovery costs. Leave combat and use the shop to secure your haul."));
        View.Status = FString::Printf(TEXT("At risk    £%d    /    %d bundles"), Player.AdventureLoot, Player.AdventureBundles);
        break;
    case H::Heal:
        Say(TEXT("Backpack, Gear, Use bundle. Or press H."),
            TEXT("Open Gear to see how many bands you can restore. Use a bundle to heal up to 25. Loose bundles are spent first. H also works."));
        break;
    case H::KeepBundle:
        View.Title = TEXT("Keep a bundle handy");
        Say(TEXT("Full health. Keep the bundle until you need it."),
            TEXT("You cannot waste a bundle at full health. Keep exploring or return to the encounter. When you need healing, press H or open the guide."));
        break;
    case H::ReadOnly:
        View.Title = TEXT("Protected save");
        Say(TEXT("This adventure can only be read."),
            TEXT("Your existing copies are protected. You can explore, but this adventure cannot store more progress. Keep your original files."));
        break;
    case H::UnsupportedPack:
        View.Title = TEXT("Check your pack");
        Say(TEXT("This version cannot save every item in your pack."),
            TEXT("Your files are protected. This starter version supports logs, timber, stone, scrap metal, basic axes and healing bundles."));
        break;
    case H::Settle:
        View.Title = TEXT("Come to a stop");
        Say(TEXT("Finish your action and stand still on the ground."),
            TEXT("Finish gathering or fighting first. Leave your ride and wait until you are standing still before saving or loading."));
        break;
    case H::Save:
        Say(Training.Dirty() ? TEXT("Save your backpack practice from Pause.") : TEXT("Open Pause and choose Save progress."),
            TEXT("Press F6 or choose Save progress. Wait for confirmation. Save again before reloading if you earn anything else."));
        View.Status = TEXT("F6   /   Pause");
        break;
    case H::ReturnToCamp:
        View.Title = TEXT("Return to the tent");
        Say(TEXT("Stand at the starting point beside your tent."),
            TEXT("Follow the marker to where you first woke up. Save again if you have new progress. Reload only when you are ready."));
        break;
    case H::Reload:
        Say(TEXT("Choose Reload at camp and confirm."),
            TEXT("F7 or Reload at camp restores your last save. Unsaved changes are lost. You can also continue this save from the main menu."));
        View.Status = TEXT("F7   /   Pause");
        break;
    case H::Finished:
        Say(TEXT("The woods are yours to explore."),
            TEXT("You have finished all 13 lessons. The guide can be hidden at any time. Keep saving your progress as you explore."));
        View.Status = FString::Printf(TEXT("13 actions    Backpack %d / %d"),
            Training.Completed(), EBMBackpack::DrillCount);
        break;
    }

    if (View.Goal.Hint == H::Heal || View.Goal.Hint == H::KeepBundle)
        View.Status = FString::Printf(TEXT("Bands   %d / %d"), Player.Bands, Player.MaxBands());
    if (const auto* Enemy = Cast<AEBMNode>(View.Destination.Get());
        View.Goal.Destination == D::Experiment && Enemy && View.Goal.Hint != H::KeepBundle)
    {
        View.Status = FString::Printf(TEXT("Enemy   %d / %d     Bands   %d / %d"),
            Enemy->HP, Enemy->MaxHP, Player.Bands, Player.MaxBands());
    }
    if (View.Goal.Destination != D::None && !View.Destination.IsValid())
    {
        if (bWaitingForRespawn)
        {
            View.Instruction = View.Goal.Destination == D::Experiment ?
                TEXT("The Failed Experiment will return shortly.") : TEXT("The next resource will be ready shortly.");
            View.Status = FString::Printf(TEXT("Back in   %d s"), FMath::Max(1,
                FMath::CeilToInt(static_cast<float>(ReadyTime - Player.GetWorld()->GetTimeSeconds()))));
        }
        else View.Status = TEXT("Waiting for the Woodland marker");
    }
    else if (View.bInReach && !View.bClear)
        View.Instruction = TEXT("Something is in the way. Move to a clear side.");
    else if (View.bInReach && View.bClear)
    {
        const bool Selected = IsValid(Player.Target.Get()) && Player.Target.Get() == View.Destination.Get();
        if (Selected && View.Goal.Destination != D::Experiment)
            View.Instruction = TEXT("Stay still while you work.");
        else if (!Selected)
        {
            switch (View.Goal.Destination)
            {
            case D::FallenLog: View.Instruction = TEXT("Click the fallen log, press X or tap Use."); break;
            case D::Scrap: View.Instruction = TEXT("Click the scrap, press X or tap Use."); break;
            case D::Sawmill: View.Instruction = TEXT("Click the mill, press X or tap Use to saw the logs."); break;
            case D::Bench: View.Instruction = TEXT("Click the bench, press X or tap Use to craft."); break;
            case D::Shop: View.Instruction = TEXT("Click the shop, press X or tap Use to secure loot."); break;
            case D::Experiment:
                if (View.Goal.Hint != H::KeepBundle)
                    View.Instruction = TEXT("Select the enemy once. Your bands keep pinging.");
                break;
            default: break;
            }
        }
    }
}
}
