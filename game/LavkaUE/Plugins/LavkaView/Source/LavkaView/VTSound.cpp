#include "VTSound.h"
#include "Misc/PackageName.h"
#include "Misc/ConfigCacheIni.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "TimerManager.h"
#include "VTRunSession.h"
#include "Sound/AudioSettings.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"

namespace {
const TCHAR* const AudioKeys[]={TEXT("Voices"),TEXT("Music"),TEXT("Ambience")};
constexpr auto AudioSection=TEXT("Lavka.Audio");
struct FVTClip {const TCHAR* Name;float Gain;};
constexpr FVTClip Clips[]={
 {TEXT("06_Click"),.48f},{TEXT("07_Page"),.65f},
 {TEXT("08_Error"),.38f},{TEXT("10_Door"),.78f},{TEXT("14_Glass"),.86f},
 {TEXT("15_Ignition"),.53f},{TEXT("16_Bubbling"),.52f},{TEXT("17_Ready"),.76f},
 {TEXT("18_Finding"),.48f},{TEXT("19_Heal"),.54f},{TEXT("21_Residue"),.66f},
 {TEXT("04_Wind"),1.f},{TEXT("20_Fade"),.55f},{TEXT("22_Reveal"),.46f},
 {TEXT("11_Open"),.39f},{TEXT("11_Close"),.39f},{TEXT("13_Vine"),.53f},
 {TEXT("12_Prop01"),1.f},{TEXT("12_Prop02"),1.f},{TEXT("12_Prop03"),1.f},{TEXT("12_Prop04"),1.f},{TEXT("12_Prop05"),1.f},{TEXT("12_Prop06"),1.f},{TEXT("12_Prop07"),1.f},{TEXT("12_Prop08"),1.f},{TEXT("12_Prop09"),1.f},{TEXT("12_Prop10"),1.f},{TEXT("12_Prop11"),1.f},{TEXT("12_Prop12"),1.f},{TEXT("12_Prop13"),1.f},
 {TEXT("PaperUnroll"),.67f},{TEXT("PaperRoll"),.67f}
};
static_assert(UE_ARRAY_COUNT(Clips)==int32(EVTSound::Count));
// A virtualized or suspended mixer can delay fade completion. Retire only
// the old component, even if the player has already started another brew.
void FadeAndRetire(UWorld* World,UAudioComponent* Voice,float Seconds){
 if(!Voice)return;
 Voice->FadeOut(Seconds,0);
 FTimerHandle End;
 World->GetTimerManager().SetTimer(End,FTimerDelegate::CreateWeakLambda(Voice,[Voice](){
  if(Voice->IsPlaying())Voice->Stop();
 }),Seconds+.06f,false);
}
}
void UVTSound::Initialize(FSubsystemCollectionBase& Collection){
 Super::Initialize(Collection);
 if(!GetWorld()->IsGameWorld()||GetWorld()->GetNetMode()==NM_DedicatedServer)return;
 for(int I=0;I<3;++I)GConfig->GetBool(AudioSection,AudioKeys[I],Enabled[I],GGameUserSettingsIni);
 for(const auto& Clip:Clips){
  const FString Path=FString::Printf(TEXT("/Game/VT/Audio/SFX/SW_VT_%s.SW_VT_%s"),Clip.Name,Clip.Name);
  auto* Wave=LoadObject<USoundWave>(nullptr,*Path);
  const auto Id=EVTSound(Waves.Num());
  const bool Loop=Id==EVTSound::Wind;
  if(!Wave||Wave->bLooping!=Loop)UE_LOG(LogTemp,Error,TEXT("VT invalid SFX %s"),*Path);
  Waves.Add(Wave);
 }
}
namespace {
FString VoiceName(const FVTVisit& Visit,int32 Action,bool Cured,bool RutaReturn){
 if(!*Visit.LineFor(Action,Cured))return {};
 const TCHAR* Suffix[]={TEXT("01_Greeting"),TEXT("02_Request"),TEXT("03_News"),TEXT("04_Farewell"),TEXT("05_CuredFarewell")};
 FString Id=UTF8_TO_TCHAR(Visit.Id);
 if(Id==TEXT("R2"))Id+=RutaReturn?TEXT("A"):TEXT("B");
 return FString::Printf(TEXT("VO_%s_%s"),*Id,Suffix[Visit.LineNumber(Action,Cured)-1]);
}
USoundWave* VoiceWave(const FString& Name){
 if(Name.IsEmpty())return nullptr;
 return LoadObject<USoundWave>(nullptr,*FString::Printf(TEXT("/Game/VT/Audio/VO/%s.%s"),*Name,*Name));
}
}
void UVTSound::Toggle(Channel Id){
 Enabled[Id]=!Enabled[Id];
 GConfig->SetBool(AudioSection,AudioKeys[Id],Enabled[Id],GGameUserSettingsIni);
 GConfig->Flush(false,GGameUserSettingsIni);
 if(Id==Voices&&!Enabled[Id])SetDialogue(false);
 if(Id==Score)SetMusic(CurrentTheme);
 if(Id==Ambience)SetWind(WindLevel);
}
void UVTSound::StopSpeech(){
 if(auto* Playing=Speech.Get())Playing->Stop();
 Speech.Reset();
}
void UVTSound::SetDialogue(bool Active){
 Active=Active&&Enabled[Voices];
 if(!Active)StopSpeech();
 if(bDialogue==Active)return;
 if(Active){
  if(!DialogueMix){
   // The VO assets have their own root class, separate from the game's default bus.
   USoundClass* Background=GetDefault<UAudioSettings>()->GetDefaultSoundClass();
   if(!Background)return;
   DialogueMix=NewObject<USoundMix>(this);
   DialogueMix->Duration=-1.f;
   DialogueMix->FadeInTime=.10f;
   DialogueMix->FadeOutTime=.28f;
   auto& Level=DialogueMix->SoundClassEffects.AddDefaulted_GetRef();
   Level.SoundClassObject=Background;
   Level.bApplyToChildren=true;
   Level.VolumeAdjuster=.12f;
  }
  UGameplayStatics::PushSoundMixModifier(this,DialogueMix);
 }else UGameplayStatics::PopSoundMixModifier(this,DialogueMix);
 bDialogue=Active;
}
void UVTSound::Speak(const UVTRunSession& Session,int32 Action){
 StopSpeech();
 if(!Enabled[Voices])return;
 const auto* Visit=Session.CurrentDialogue();
 if(!Visit||Session.Visits().Phase!=FVTVisitQueue::EPhase::Talking)return;
 SetDialogue(true);
 const auto* State=Session.CurrentTreatment();
 // CurrentDialogue substitutes the return branch only for Ruta.
 const FString Name=VoiceName(*Visit,Action,State&&State->FullyTreated(),Visit!=Session.Visits().Current());
 if(auto* Wave=VoiceWave(Name))Speech=UGameplayStatics::SpawnSound2D(this,Wave);
}
void UVTSound::Deinitialize(){
 SetDialogue(false);
 if(Music.IsValid())Music->Stop();
 if(Wind.IsValid())Wind->Stop();
 if(Pot.IsValid())Pot->Stop();
 Waves.Reset();
 Super::Deinitialize();
}
UAudioComponent* UVTSound::Start(EVTSound Id,float Pitch,float Gain){
 const int32 I=int32(Id);
 if(!Waves.IsValidIndex(I)||!Waves[I])return nullptr;
 auto* Voice=UGameplayStatics::SpawnSound2D(GetWorld(),Waves[I],Clips[I].Gain*Gain,Pitch);
 UE_LOG(LogTemp,Verbose,TEXT("VT SFX %s voice=%d"),Clips[I].Name,Voice!=nullptr);
 return Voice;
}
void UVTSound::SetMusic(EVTMusic Theme){
 // Reception, treatment and the athanor share the same music-only ambience.
 CurrentTheme=Theme;
 if(Theme==EVTMusic::Workshop){
  WindLevel=0;
  if(Wind.IsValid())Wind->Stop();
  Wind.Reset();
 }
 if(!Enabled[Score]){if(Music.IsValid())Music->Stop();Music.Reset();return;}
 const TCHAR* Names[]={TEXT("ThePyre"),TEXT("Ambiment"),TEXT("Ossuary1")};
 const FString Name=FString(TEXT("SW_VT_"))+Names[int32(Theme)];
 if(Music.IsValid()&&Music->IsPlaying()&&Music->Sound&&Music->Sound->GetName()==Name)return;
 FadeAndRetire(GetWorld(),Music.Get(),.85f);
 Music.Reset();
 const FString Package=TEXT("/Game/VT/Audio/Music/")+Name;
 if(!FPackageName::DoesPackageExist(Package)){
  UE_LOG(LogTemp,Display,TEXT("VT music pending import: %s"),*Name);
  return;
 }
 auto* Wave=LoadObject<USoundWave>(nullptr,*(Package+TEXT(".")+Name));
 if(!Wave||!Wave->bLooping){UE_LOG(LogTemp,Error,TEXT("VT invalid music %s"),*Name);return;}
 Music=UGameplayStatics::CreateSound2D(this,Wave);
 if(Music.IsValid()){
  Music->FadeIn(1.1f,Theme==EVTMusic::Workshop?.33f:.42f);
  UE_LOG(LogTemp,Display,TEXT("VT music playing %s"),*Name);
 }
}
void UVTSound::SetWind(float Level){
 WindLevel=Level;
 if(!Enabled[Ambience]||Level<=0){if(Wind.IsValid())Wind->Stop();Wind.Reset();return;}
 const int32 I=int32(EVTSound::Wind);
 if(!Waves.IsValidIndex(I)||!Waves[I])return;
 if(!Wind.IsValid()){
  Wind=UGameplayStatics::CreateSound2D(this,Waves[I]);
  if(Wind.IsValid())Wind->FadeIn(.75f,Level);
 }else Wind->AdjustVolume(.75f,Level);
}
void UVTSound::Brew(bool Begin){
 FadeAndRetire(GetWorld(),Pot.Get(),.18f);
 Pot.Reset();
 if(Begin)Pot=Start(EVTSound::Bubbling,.82f);
}
void UVTSound::Cue(EVTSound Id,float Pitch,float Gain){
 if(Id==EVTSound::Wind)return;
 const bool IsPaper=Id==EVTSound::PaperUnroll||Id==EVTSound::PaperRoll;
 if(IsPaper&&Paper.IsValid())Paper->Stop();
 auto* Voice=Start(Id,Pitch,Gain);
 if(IsPaper)Paper=Voice;
 if(Voice&&Id==EVTSound::Bubbling){
  FTimerHandle Handle;
  GetWorld()->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(Voice,[Voice,World=GetWorld()](){
   FadeAndRetire(World,Voice,.16f);
  }),.34f,false);
 }
}

#if WITH_EDITOR
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "UObject/UObjectIterator.h"

// Run separately from pointer simulations so their voices cannot mask a missing clip.
static FAutoConsoleCommand VTSfxTest(TEXT("vt.TestSfx"),TEXT("Entry -game -MuteAudio: test the mixer without speaker output"),
 FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World){
  if(!World||World->WorldType!=EWorldType::Game||World->GetMapName()!=TEXT("Entry")||!FApp::IsAudioMuted())return;
  auto* Audio=VTSound(World);
  if(!Audio)return;
  auto Count=[](EVTSound Id){
   const FString Name=FString(TEXT("SW_VT_"))+Clips[int32(Id)].Name;
   int32 N=0;
   for(TObjectIterator<UAudioComponent> It;It;++It)
    if(!It->IsTemplate()&&It->IsPlaying()&&It->GetSound()&&It->GetSound()->GetName()==Name)++N;
   return N;
  };
  Audio->SetWind(.46f);
  Audio->SetWind(.14f);
  for(int32 I=0;I<int32(EVTSound::Open);++I){
   const auto Id=EVTSound(I);
   Audio->Cue(Id);
   if(Count(Id)!=1){UE_LOG(LogTemp,Error,TEXT("VT_SFX_FAILED %s"),Clips[I].Name);return;}
  }
  FTimerHandle Check;
  World->GetTimerManager().SetTimer(Check,FTimerDelegate::CreateWeakLambda(Audio,[Audio,Count](){
   if(Count(EVTSound::Wind)!=1||Count(EVTSound::Bubbling)!=0){
    UE_LOG(LogTemp,Error,TEXT("VT_SFX_FAILED ambience or short probe"));return;
   }
   Audio->SetMusic(EVTMusic::Workshop);
   if(Count(EVTSound::Wind)!=0){UE_LOG(LogTemp,Error,TEXT("VT_SFX_FAILED workshop wind"));return;}
   Audio->Brew(true);
   if(Count(EVTSound::Bubbling)!=1){UE_LOG(LogTemp,Error,TEXT("VT_SFX_FAILED brew"));return;}
   Audio->Brew(false);
   FTimerHandle End;
   Audio->GetWorld()->GetTimerManager().SetTimer(End,FTimerDelegate::CreateWeakLambda(Audio,[Count,Audio](){
    if(Count(EVTSound::Bubbling)){UE_LOG(LogTemp,Error,TEXT("VT_SFX_FAILED fade brew=%d"),Count(EVTSound::Bubbling));return;}
    for(int32 I=int32(EVTSound::Open);I<int32(EVTSound::Count);++I){
     Audio->Cue(EVTSound(I));
     if(Count(EVTSound(I))!=1){UE_LOG(LogTemp,Error,TEXT("VT_SFX_FAILED %s"),Clips[I].Name);return;}
    }
    UE_LOG(LogTemp,Display,TEXT("VT_SFX_MIXER_OK clips=%d"),int32(EVTSound::Count));
   }),.85f,false);
  }),.85f,false);
 }));
#endif

#if WITH_EDITOR
#include "Engine/GameInstance.h"
#include "AudioDevice.h"
#include "AudioThread.h"

// Run on Entry with -MuteAudio -EnableSound. Read actual mixer levels, not config values.
static void VTCheckVoiceLevels(UWorld* World,USoundClass* SpeechClass,float Expected){
 auto Device=World->GetAudioDevice();
 auto* Background=GetDefault<UAudioSettings>()->GetDefaultSoundClass();
 FAudioThread::RunCommandOnAudioThread([Device,SpeechClass,Background,Expected]() mutable {
  if(!Device)return;
  auto* Bed=Device->GetSoundClassCurrentProperties(Background);
  auto* Line=Device->GetSoundClassCurrentProperties(SpeechClass);
  if(!Bed||!Line||!FMath::IsNearlyEqual(Bed->Volume,Expected,.01f)||!FMath::IsNearlyEqual(Line->Volume,1.f,.01f)){
   UE_LOG(LogTemp,Error,TEXT("VT_VO_MIX_FAILED background=%.2f voice=%.2f"),Bed?Bed->Volume:-1.f,Line?Line->Volume:-1.f);
  }else UE_LOG(LogTemp,Display,TEXT("VT_VO_MIX_OK background=%.2f voice=%.2f"),Bed->Volume,Line->Volume);
 });
}
static bool VTVoiceTest(UWorld* World,UVTSound* Audio){
 TSet<FString> Names;
 USoundClass* VoiceClass=nullptr;
 for(const auto& Day:FVTVisitQueue::Visits)for(const auto& V:Day){
  for(bool Variant:{false,true})for(int Action:{-1,0,2,3})for(bool Cured:{false,true}){
   const auto Name=VoiceName(V,Action,Cured,Variant);
   if(Names.Contains(Name))continue;
   auto* Wave=VoiceWave(Name);
   if(!Wave||Wave->bLooping||Wave->Duration<=0||!Wave->GetSoundClass())return false;
   if(VoiceClass&&Wave->GetSoundClass()!=VoiceClass)return false;
   VoiceClass=Wave->GetSoundClass();
   Names.Add(Name);
  }
 }
 if(Names.Num()!=46||VoiceClass==GetDefault<UAudioSettings>()->GetDefaultSoundClass())return false;
 auto* Session=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 Session->CreateNewRun();
 if(!Session->TryCompleteIntro()||!Session->AdvanceReception(30)||!Session->TryInviteVisitor())return false;
 auto Only=[&](FString Expected){
  int32 N=0;
  for(TObjectIterator<UAudioComponent> I;I;++I){
   if(I->IsTemplate()||I->GetWorld()!=World||!I->IsPlaying()||!I->GetSound()||I->GetSound()->GetSoundClass()!=VoiceClass)continue;
   if(I->GetSound()->GetName()!=Expected)return false;
   ++N;
  }
  return N==(Expected.IsEmpty()?0:1);
 };
 Audio->Speak(*Session,-1);
 if(!Only(TEXT("VO_T1_01_Greeting")))return false;
 Audio->Speak(*Session,0);
 if(!Only(TEXT("VO_T1_02_Request")))return false;
 Audio->StopSpeech();
 if(!Only(TEXT("")))return false;
 Audio->Speak(*Session,2);
 if(!Only(TEXT("VO_T1_03_News")))return false;
 Audio->SetDialogue(false);
 if(!Only(TEXT("")))return false;
 Audio->SetDialogue(true);
 Audio->SetDialogue(true);
 FTimerHandle Wait;
 World->GetTimerManager().SetTimer(Wait,FTimerDelegate::CreateWeakLambda(Audio,[World,Audio,VoiceClass](){
  VTCheckVoiceLevels(World,VoiceClass,.12f);
  Audio->SetDialogue(false);
  FTimerHandle After;
  World->GetTimerManager().SetTimer(After,FTimerDelegate::CreateWeakLambda(Audio,[World,VoiceClass](){
   VTCheckVoiceLevels(World,VoiceClass,1.f);
  }),.8f,false);
 }),.8f,false);
 return true;
}
static FAutoConsoleCommand VTSpeechTest(TEXT("vt.TestVoice"),TEXT("Check dialogue assets, interruption and ducking"),
 FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World){
  if(!World||World->WorldType!=EWorldType::Game||World->GetMapName()!=TEXT("Entry")||!FApp::IsAudioMuted())return;
  auto* Audio=VTSound(World);
  if(Audio&&VTVoiceTest(World,Audio)){UE_LOG(LogTemp,Display,TEXT("VT_VO_OK 46"));}
  else UE_LOG(LogTemp,Error,TEXT("VT_VO_FAILED"));
 }));
#endif
