#include "BTESound.h"
#include "BTEUnits.h"
#include "../Core/BTEMix.h"
#include "Components/AudioComponent.h"
#include "GameFramework/Actor.h"
#include "Sound/SoundWave.h"
#include "Sound/SoundAttenuation.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/UObjectGlobals.h"

namespace
{
struct FBTELine {int32 On,Off;FString Words;};
struct FBTETake
{
    TArray<FBTELine> Lines;
    TArray<float> Envelope;
    bool Load(const TCHAR* Captions,const TCHAR* Level,int32 Samples,int32 Entries)
    {
        const auto Dir=FPaths::Combine(FPaths::ProjectContentDir(),TEXT("BornToEscape/Data"));
        TArray<FString> Rows,Volume;
        if(!FFileHelper::LoadFileToStringArray(Rows,*FPaths::Combine(Dir,Captions))||
           !FFileHelper::LoadFileToStringArray(Volume,*FPaths::Combine(Dir,Level)))return false;
        // Some text readers retain the final LF as an extra empty line.
        // Leave embedded blanks and additional rows visible to validation.
        if(Rows.Num()==Entries+1&&Rows.Last().IsEmpty())Rows.Pop();
        if(Volume.Num()==Samples+1&&Volume.Last().IsEmpty())Volume.Pop();
        if(Rows.Num()!=Entries||Volume.Num()!=Samples)return false;
        int32 Last=0;
        for(auto& Row:Rows)
        {
            TArray<FString> Parts;
            Row.ParseIntoArray(Parts,TEXT("\t"),false);
            if(Parts.Num()!=3)return false;
            const int32 On=FCString::Atoi(*Parts[0]),Off=FCString::Atoi(*Parts[1]);
            if(On<Last||Off<=On||Off>Samples*20||Parts[2].IsEmpty())return false;
            Lines.Add(FBTELine{On,Off,Parts[2]});Last=Off;
        }
        for(auto& L:Volume)
        {
            float V=FCString::Atof(*L);
            if(!FMath::IsFinite(V)||V<0||V>1)return false;
            Envelope.Add(V);
        }
        return true;
    }
    FString At(double Seconds)const
    {
        int32 Ms=FMath::FloorToInt32(Seconds*1000.);
        for(auto& L:Lines)if(Ms>=L.On&&Ms<L.Off)return L.Words;
        return FString();
    }
    double Weight(double Seconds)const
    {
        const int32 Frame=FMath::FloorToInt32(Seconds*50.);
        if(!Envelope.IsValidIndex(Frame))return 0.;
        return .61*Envelope[Frame]+.39*Envelope[FMath::Max(0,Frame-1)];
    }
};
UAudioComponent* Station(AActor* Host,bool Spatial)
{
    auto* C=NewObject<UAudioComponent>(Host);
    C->bAutoActivate=false;C->bAutoDestroy=false;
    C->bAllowSpatialization=Spatial;C->bOverrideAttenuation=Spatial;
    if(Spatial)
    {
        C->AttenuationOverrides.bAttenuate=true;
        C->AttenuationOverrides.bSpatialize=true;
        C->AttenuationOverrides.AttenuationShape=EAttenuationShape::Sphere;
        C->AttenuationOverrides.AttenuationShapeExtents=FVector(470.,0,0);
        C->AttenuationOverrides.FalloffDistance=2300.f;
    }
    C->RegisterComponent();return C;
}
}
struct FBTESpeaker
{
    FBTETake News,Arthur,Tape;
    float Current[7]{};
};
bool UBTESound::Prime(AActor* Host,FString& Error)
{
    Speech=MakeShared<FBTESpeaker>();
    if(!Speech->News.Load(TEXT("Reporter.tsv"),TEXT("Voice.tsv"),2250,18)||
       !Speech->Arthur.Load(TEXT("Arthur.tsv"),TEXT("ArthurLevel.tsv"),875,5)||
       !Speech->Tape.Load(TEXT("Tape.tsv"),TEXT("TapeLevel.tsv"),690,7))
    {
        Error=TEXT("Missing or incomplete dialogue. Verify the private data directory.");return false;
    }
    auto LoadWave=[&](const char* Label)->USoundWave*{
        const FString Name=BTEUnits::Text(Label);
        FString Path=FString::Printf(TEXT("/Game/BornToEscape/Sound/A_%s.A_%s"),*Name,*Name);
        auto* Clip=LoadObject<USoundWave>(nullptr,*Path);
        if(!Clip)Error=TEXT("Missing chapter audio ")+Name;
        else Waves.Add(FName(*Name),Clip);
        return Clip;
    };
    auto* News=LoadWave("Reporter");auto* Arthur=LoadWave("Arthur");
    auto* ArchiveVoice=LoadWave("Tape");
    if(!News||!Arthur||!ArchiveVoice||FMath::Abs(ArchiveVoice->GetDuration()-bte::tapeLength)>.04||
       FMath::Abs(News->GetDuration()-45.f)>.04f||FMath::Abs(Arthur->GetDuration()-17.5f)>.04f)
    {
        Error=TEXT("Check the broadcast, invitation and technician's recording.");return false;
    }
    for(int32 I=1;I<=bte::index(bte::Sound::Salute);++I)if(!LoadWave(bte::effects[I]))return false;
    for(auto* Track:bte::stems)
    {
        auto* Sound=LoadWave(Track);if(!Sound)return false;
        auto* Bed=Station(Host,false);
        Bed->SetSound(Sound);Bed->SetVolumeMultiplier(0.f);Beds.Add(Bed);
    }
    for(int32 I=0;I<14;++I)Pool.Add(Station(Host,true));
    Reporter=Station(Host,false);Reporter->SetSound(News);
    Reporter->OnAudioPlaybackPercent.AddDynamic(this,&UBTESound::Progress);
    Fisherman=Station(Host,false);Fisherman->SetSound(Arthur);
    Receiver=Station(Host,false);Receiver->SetSound(News);
    Spool=Station(Host,false);Spool->SetSound(ArchiveVoice);
    Replay=Station(Host,false);Replay->SetSound(ArchiveVoice);
    Receiver->SetLowPassFilterEnabled(true);Receiver->SetLowPassFilterFrequency(3860.f);
    UE_LOG(LogTemp,Display,TEXT("BTE Sound %d assets. News 18 lines, Arthur 5, tape 7."),Waves.Num());
    return true;
}
void UBTESound::Progress(const USoundWave* Wave,float Percent)
{
    if(bWasIntro&&!bPaused&&Wave&&Percent>0.f&&Percent<=1.f)
    {
        const double T=Percent*45.;
        // Some audio backends send a spurious 100 percent during startup.
        if(T>Played&&T<Played+2.5){Played=T;Quiet=0.;}
    }
}
void UBTESound::Begin(const bte::Play& S)
{
    Played=Quiet=0.;bWasIntro=S.intro();
    for(const auto& Bed:Beds)Bed->Play();
    if(bWasIntro)Reporter->Play(float(S.movie));
}
double UBTESound::FilmStep(double Clock,double Delta)
{
    if(bPaused||!bWasIntro)return Delta;
    Quiet+=Delta;
    // Steer over several frames. No wall-clock jump and no backwards camera
    // seek on drivers that report percentages sparsely or do not support them.
    if(Played<=0.||Quiet>.15)return Delta;
    return FMath::Clamp(Delta+(Played+Quiet-Clock-Delta)*.31,0.,Delta*1.5);
}
double UBTESound::Mouth(const bte::Play& S)const
{
    if(!Speech)return 0.;
    if(S.intro())return Speech->News.Weight(S.movie);
    return bte::offering(S)?Speech->Arthur.Weight(S.clock.wave):0.;
}
FString UBTESound::Caption(const bte::Play& S)const
{
    if(!Speech)return {};
    if(S.intro())return Speech->News.At(S.movie);
    if(bte::offering(S))return Speech->Arthur.At(S.clock.wave);
    if(S.onTape())return Speech->Tape.At(S.clock.tapeAt);
    if(S.room()==bte::Room::Workshop&&S.p.radio)return Speech->News.At(RadioClock);
    return {};
}
void UBTESound::Update(bte::World& World,const bte::Director& D,float Dt)
{
    const auto& S=World.state();const auto& Mix=D.menu;
    if(bWasIntro&&!S.intro()){bWasIntro=false;Reporter->Stop();}
    if(bPaused!=S.paused)
    {
        bPaused=S.paused;
        for(const auto& Track:Beds)Track->SetPaused(bPaused);
        for(const auto& Track:Pool)Track->SetPaused(bPaused);
        Reporter->SetPaused(bPaused);Fisherman->SetPaused(bPaused);Receiver->SetPaused(bPaused);
        if(bTape)Spool->SetPaused(bPaused);
    }
    Reporter->SetVolumeMultiplier(float(Mix.voice));
    Fisherman->SetVolumeMultiplier(float(Mix.voice));
    Receiver->SetVolumeMultiplier(float(.69*Mix.voice));
    Spool->SetVolumeMultiplier(float(Mix.voice));Replay->SetVolumeMultiplier(float(Mix.voice));
    const bool Listen=bPaused&&Mix.open&&Mix.replay>=0.;
    if(Listen!=bReplay)
    {
        bReplay=Listen;
        if(Listen)Replay->Play(float(Mix.replay));else Replay->Stop();
    }
    if(bPaused)return;
    const bool InArchive=S.onTape();
    if(InArchive!=bTape)
    {
        bTape=InArchive;
        if(bTape)Spool->Play(float(S.clock.tapeAt));else Spool->Stop();
    }
    auto NextLevels=bte::balance(S).levels();
    for(int32 I=0;I<Beds.Num();++I)
    {
        float& Value=Speech->Current[I];
        Value=FMath::FInterpTo(Value,float(NextLevels[I]*Mix.ambience),Dt,S.intro()?4.6f:2.85f);
        Beds[I]->SetVolumeMultiplier(Value);
    }
    const bool Radio=S.room()==bte::Room::Workshop&&S.p.radio;
    if(Radio!=bRadio)
    {
        bRadio=Radio;RadioClock=0.;
        if(Radio)Receiver->Play();else Receiver->Stop();
    }
    if(bRadio&&((RadioClock+=Dt)>=45.)){Receiver->Play();RadioClock=0.;}
    bool Now=bte::offering(S);
    if(Now!=bOffer)
    {
        bOffer=Now;
        if(Now)Fisherman->Play(float(S.clock.wave));else Fisherman->Stop();
    }
    for(const auto& E:World.events())
    {
        FName Key(*BTEUnits::Text(bte::effects[bte::index(E.sound)]));
        auto* Voice=Pool[Next++%Pool.Num()].Get();
        Next%=Pool.Num();Voice->Stop();Voice->SetSound(Waves.FindChecked(Key).Get());
        Voice->SetWorldLocation(BTEUnits::Point(bte::origin(S.room())+E.p));
        Voice->SetVolumeMultiplier(float(E.level*Mix.effects*((bOffer||bTape)?.29:.85)));
        Voice->Play();
    }
    World.clearEvents();
}
void UBTESound::Stop()
{
    bWasIntro=false;
    for(const auto& Track:Beds)if(IsValid(Track))Track->Stop();
    for(const auto& Track:Pool)if(IsValid(Track))Track->Stop();
    if(IsValid(Reporter))
    {
        Reporter->OnAudioPlaybackPercent.RemoveDynamic(this,&UBTESound::Progress);
        Reporter->Stop();
    }
    if(IsValid(Fisherman))Fisherman->Stop();
    if(IsValid(Receiver))Receiver->Stop();
    if(IsValid(Spool))Spool->Stop();
    if(IsValid(Replay))Replay->Stop();
}
