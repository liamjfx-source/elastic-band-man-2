// Include once inside namespace EBMProfiles in the joined native store.
// Use only the existing codec and the actual slot provider for user 0.
namespace Backup
{
static bool Enabled()
{
    return EBMJourney::Enabled() && FParse::Param(FCommandLine::Get(),TEXT("EBMSafeCopy"));
}

static bool StillEmpty(const FCard& Seen)
{
    if(!Seen.Empty() || !Seen.Writable() || Seen.bOlder || Seen.bCopyOnSave ||
       Seen.bNeedsBook || Seen.AdventureId.IsValid()) return false;
    // Open also checks pre-menu progress under the first slot.
    const auto Pair=Open(Seen.Number);
    if(!Pair.Card.Empty() || !Pair.Card.Writable() || !Pair.Card.SameRevision(Seen) ||
       Pair.Files.Choice.LoadIndex>=0 || Pair.Files.Choice.WriteIndex!=0 ||
       Pair.Files.Choice.NextSequence!=1) return false;
    for(int32 I=0;I<2;++I)
    {
        if(Pair.Files.Copies[I].Info.State!=EBMSaveRules::Status::Missing ||
           UGameplayStatics::DoesSaveGameExist(NameFor(Seen.Number,I,true),0) ||
           UGameplayStatics::DoesSaveGameExist(NameFor(Seen.Number,I,false),0)) return false;
    }
    return true;
}

static const UEBMProfileSave* From(const FPair& Pair,const FCard& Seen)
{
    const int32 Best=Pair.Files.Choice.LoadIndex;
    if(!CanKeepBackup(Seen) || !Pair.Card.SameRevision(Seen) || Best<0 || Best>1 ||
       Pair.Files.Choice.WriteIndex>=0 ||
       Pair.Files.Copies[1-Best].Info.State!=EBMSaveRules::Status::Damaged) return nullptr;
    const auto* Good=Cast<UEBMProfileSave>(Pair.Files.Copies[Best].Data.Get());
    return IsValid(Good) && Good->ProfileFormat==EBMJourney::Format &&
        Good->ProfileNumber==Seen.Number && Good->AdventureId==Seen.AdventureId &&
        Good->Sequence==Seen.Sequence && Good->IsValidSnapshot() && Good->ValidProfile()?
        Good:nullptr;
}

static bool AtTitle(AEBMCharacter& H)
{
    auto* W=H.GetWorld();
    return Enabled() && IsValid(W) && !W->bIsTearingDown && W->IsGameWorld() &&
        W->GetNetMode()==NM_Standalone && W->GetAuthGameMode<AEBMWoodlandGameMode>() &&
        UGameplayStatics::IsGamePaused(&H) &&
        UEBMJourney::WorldOf(H) && !UEBMJourney::Find(H);
}
}

bool CanKeepBackup(const FCard& Card)
{
    using EBMSaveRules::Status;
    if(!Backup::Enabled() || !Card.Readable() || Card.Writable() || Card.bOlder ||
       Card.bCopyOnSave || Card.bNeedsBook || !Card.AdventureId.IsValid() ||
       Card.Issue!=EBMSaveRules::Issue::Recovery) return false;
    // Unreadable can be a temporary failure. Unsupported can be a newer
    // adventure. Neither is a reason to invite a player to make a fork.
    for(int32 I=0;I<2;++I)
        if(Card.Copies[I].State==Status::Valid && Card.Copies[I].Sequence==Card.Sequence &&
           Card.Copies[1-I].State==Status::Damaged) return true;
    return false;
}

bool KeepBackup(AEBMCharacter& H,const FCard& Shown,const FCard& Space,FString& Message)
{
    Message.Reset();
    if(!IsInGameThread() || !IsValid(&H) || !Backup::AtTitle(H) || !CanKeepBackup(Shown) ||
       Shown.Number==Space.Number || !Space.Empty() || !Space.Writable())
        return Refuse(Message,TEXT("Choose a readable backup and a different empty space at the title."));
    EBMSafeCopy::FNamedWriter Writer;
    if(!Writer.Held())
        return Refuse(Message,TEXT("Another save is busy. Wait a moment and try again."));

    const auto Original=Open(Shown.Number);
    const auto* Good=Backup::From(Original,Shown);
    if(!Good || !Backup::StillEmpty(Space))
        return Refuse(Message,TEXT("The list changed. Look at the adventures again."));
    const auto Name=MakeUniqueObjectName(GetTransientPackage(),UEBMProfileSave::StaticClass(),
                                        TEXT("EBMOfflineRecovery"));
    TStrongObjectPtr<UEBMProfileSave> Copy(DuplicateObject<UEBMProfileSave>(Good,GetTransientPackage(),Name));
    if(!Copy.IsValid() || !Copy->SameProfile(*Good))
        return Refuse(Message,TEXT("Could not copy every item. Your files are unchanged."));
    // Separate offline identity. Nothing is taken from the current pawn.
    Copy->ProfileNumber=Space.Number;
    Copy->AdventureId=FGuid::NewGuid();
    Copy->Sequence=1;
    Copy->SavedUtcTicks=FDateTime::UtcNow().GetTicks();
    TArray<uint8> Bytes;
    if(!Copy->AdventureId.IsValid() || Copy->AdventureId==Shown.AdventureId ||
       !EBMSaveCodec::Encode(*Copy,Bytes))
        return Refuse(Message,TEXT("The backup needs the matching game version. Nothing was written."));
    const auto Encoded=EBMSaveCodec::Decode(Bytes,false,true);
    const auto* Preview=Cast<UEBMProfileSave>(Encoded.Data.Get());
    if(Encoded.Info.State!=EBMSaveRules::Status::Valid || !Preview || !Copy->SameProfile(*Preview))
        return Refuse(Message,TEXT("Could not check the new adventure. Nothing was written."));

    const auto Current=Open(Shown.Number);
    const auto* Now=Backup::From(Current,Shown);
    if(!Backup::AtTitle(H) || !Now || !Now->SameProfile(*Good) || !Backup::StillEmpty(Space))
        return Refuse(Message,TEXT("The backup or empty space changed. Review the list again."));
    const FString Path=NameFor(Space.Number,0,true);
    // This is the only write. Never delete a failed or uncertain result.
    if(!UGameplayStatics::SaveDataToSlot(Bytes,Path,0))
        return Refuse(Message,TEXT("Could not confirm the new copy. Check the list. The original is still there."));
    const auto Saved=Open(Space.Number);
    const auto* Read=Cast<UEBMProfileSave>(Saved.Files.Copies[0].Data.Get());
    const auto SourceAgain=Open(Shown.Number);
    const auto* Retained=Backup::From(SourceAgain,Shown);
    if(!Saved.Card.Writable() || !Saved.Card.Readable() || Saved.Card.bCopyOnSave ||
       Saved.Card.bOlder || Saved.Files.Choice.LoadIndex!=0 || Saved.Card.Sequence!=1 ||
       Saved.Files.Copies[1].Info.State!=EBMSaveRules::Status::Missing ||
       Saved.Card.AdventureId!=Copy->AdventureId || !Read || !Read->SameProfile(*Copy) ||
       !Retained || !Retained->SameProfile(*Good))
        return Refuse(Message,TEXT("Could not verify both adventures. Keep the files and check the list."));
    Message=FString::Printf(TEXT("Your backup is now in space %d. Choose that adventure to continue."),Space.Number+1);
    return true;
}
