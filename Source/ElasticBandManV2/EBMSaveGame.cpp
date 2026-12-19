#include "EBMSaveGame.h"
#include "EBMSaveRules.h"
#include "EBMWorld.h"
#include "EBMWoodlandGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerStart.h"
#include "Engine/World.h"
#include "EngineUtils.h"

bool UEBMSaveGame::IsValidSnapshot() const {
    EBMProgression::Xp Values[EBMProgression::SkillCount]{};
    if(XP.Num()!=EBMProgression::SkillCount) return false;
    for(int32 I=0;I<XP.Num();++I) Values[I]=XP[I];
    if(!EBMSaveRules::ValidFields(Schema,Sequence,Values,XP.Num(),Bands,Money,AdventureLoot,AdventureBundles,Special)) return false;
    for(const auto& Pair:Inventory)
        if(Pair.Key.IsEmpty() || Pair.Key.Len()>256 || Pair.Value<=0) return false;
    return true;
}
bool UEBMSaveGame::Matches(const UEBMSaveGame& O) const {
    if(Schema!=O.Schema || Sequence!=O.Sequence || XP!=O.XP || Bands!=O.Bands ||
       Money!=O.Money || AdventureLoot!=O.AdventureLoot || AdventureBundles!=O.AdventureBundles ||
       Special!=O.Special || Inventory.Num()!=O.Inventory.Num()) return false;
    for(const auto& P:Inventory) if(O.Inventory.FindRef(P.Key)!=P.Value) return false;
    return true;
}
namespace {
const TCHAR* Slots[]={TEXT("EBMV2_Woodland_Local_A"),TEXT("EBMV2_Woodland_Local_B")};
struct FSlot {
    UEBMSaveGame* Snapshot=nullptr;
    bool bExists=false;
    bool bUnknown=false;
    int64 Seq() const {return Snapshot ? Snapshot->Sequence : 0;}
};
FSlot Read(int32 I) {
    FSlot S;
    S.bExists=UGameplayStatics::DoesSaveGameExist(Slots[I],0);
    if(!S.bExists) return S;
    USaveGame* Raw=UGameplayStatics::LoadGameFromSlot(Slots[I],0);
    auto* Data=Cast<UEBMSaveGame>(Raw);
    if(Raw && (!Data || Data->Schema!=EBMSaveRules::Version)) {S.bUnknown=true;return S;}
    if(Data && Data->IsValidSnapshot()) S.Snapshot=Data;
    return S;
}
bool CanUse(AEBMCharacter& P) {
    UWorld* W=P.GetWorld();
    if(!W || W->GetNetMode()!=NM_Standalone || !P.HasAuthority() ||
       !W->GetAuthGameMode<AEBMWoodlandGameMode>()) return false;
    return P.Bands>0 && P.Aggro.IsEmpty() && !IsValid(P.Target.Get()) &&
        !P.bGrappling && !P.bCharging && P.GetCharacterMovement()->IsMovingOnGround() &&
        P.GetVelocity().SizeSquared()<100.0;
}
bool AtTent(const AEBMCharacter& P) {
    for(TActorIterator<APlayerStart> It(P.GetWorld());It;++It)
        if(It->ActorHasTag(TEXT("EBM_WOODLAND_013C")) && It->ActorHasTag(TEXT("EBM_ID=player.start")))
            return FVector::Dist(P.GetActorLocation(),It->GetActorLocation())<=300;
    return false;
}
}
void EBMLocalSave::Save(AEBMCharacter& P) {
    if(!CanUse(P)) {P.Notify(TEXT("Save only while resting outside combat in Woodland"));return;}
    const auto A=Read(0),B=Read(1);
    if(A.bUnknown||B.bUnknown) {P.Notify(TEXT("Unknown save format; existing files preserved"));return;}
    if((A.bExists||B.bExists)&&!A.Snapshot&&!B.Snapshot) {
        P.Notify(TEXT("Both save copies unreadable; preserved for recovery"));return;
    }
    const int64 Seq=EBMSaveRules::NextSequence(A.Seq(),B.Seq());
    if(!Seq) {P.Notify(TEXT("Save sequence exhausted"));return;}
    auto* Data=Cast<UEBMSaveGame>(UGameplayStatics::CreateSaveGameObject(UEBMSaveGame::StaticClass()));
    if(!Data) {P.Notify(TEXT("Could not create save"));return;}
    Data->Sequence=Seq;Data->XP=P.XP;Data->Inventory=P.Inventory;Data->Bands=P.Bands;
    Data->Money=P.Money;Data->AdventureLoot=P.AdventureLoot;Data->AdventureBundles=P.AdventureBundles;Data->Special=P.Special;
    if(!Data->IsValidSnapshot()) {P.Notify(TEXT("Invalid player state; old save preserved"));return;}
    const int I=EBMSaveRules::WriteSlot(A.Seq(),B.Seq());
    if(!UGameplayStatics::SaveGameToSlot(Data,Slots[I],0)) {P.Notify(TEXT("Save failed; previous valid copy retained"));return;}
    const auto Check=Read(I);
    if(!Check.Snapshot||!Data->Matches(*Check.Snapshot)) {P.Notify(TEXT("Save verification failed; previous copy retained"));return;}
    P.Notify(TEXT("Progress saved and verified"));
}
void EBMLocalSave::Load(AEBMCharacter& P) {
    if(!CanUse(P)||!AtTent(P)) {P.Notify(TEXT("Return to your tent and rest before loading"));return;}
    const auto A=Read(0),B=Read(1);
    if(A.bUnknown||B.bUnknown) {P.Notify(TEXT("Unknown save format; load refused"));return;}
    const int I=EBMSaveRules::Latest(A.Seq(),B.Seq());
    if(I<0) {P.Notify(TEXT("No valid local save found"));return;}
    const auto* Data=I==0?A.Snapshot:B.Snapshot;
    P.XP=Data->XP;P.Inventory=Data->Inventory;P.Bands=Data->Bands;P.Money=Data->Money;
    P.AdventureLoot=Data->AdventureLoot;P.AdventureBundles=Data->AdventureBundles;P.Special=Data->Special;
    P.Target=nullptr;P.PendingSpecial.Reset();P.Mode=TEXT("Move");P.bRunning=false;
    P.NextAction=0;P.NextCombatAt=P.GetWorld()->GetTimeSeconds()+1;
    P.Notify(TEXT("Local progress loaded; adventure loot remains at risk"));
}
