#include "VTSound.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "TimerManager.h"

namespace {
struct FVTClip {const TCHAR* Name;float Gain;};
constexpr FVTClip Clips[]={
 {TEXT("05_Fire"),1.f},{TEXT("06_Click"),.48f},{TEXT("07_Page"),.65f},
 {TEXT("08_Error"),.38f},{TEXT("10_Door"),.78f},{TEXT("14_Glass"),.86f},
 {TEXT("15_Ignition"),.53f},{TEXT("16_Bubbling"),.52f},{TEXT("17_Ready"),.76f},
 {TEXT("18_Finding"),.48f},{TEXT("19_Heal"),.54f},{TEXT("21_Residue"),.66f}
};
static_assert(UE_ARRAY_COUNT(Clips)==int32(EVTSound::Count));
// A virtualized or suspended mixer can delay fade completion. Retire only
// the old component, even if the player has already started another fire.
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
 for(const auto& Clip:Clips){
  const FString Path=FString::Printf(TEXT("/Game/VT/Audio/SFX/SW_VT_%s.SW_VT_%s"),Clip.Name,Clip.Name);
  auto* Wave=LoadObject<USoundWave>(nullptr,*Path);
  if(!Wave||Wave->bLooping!=Waves.IsEmpty())UE_LOG(LogTemp,Error,TEXT("VT invalid SFX %s"),*Path);
  Waves.Add(Wave);
 }
}
void UVTSound::Deinitialize(){
 if(Hearth.IsValid())Hearth->Stop();
 if(Pot.IsValid())Pot->Stop();
 Waves.Reset();
 Super::Deinitialize();
}
UAudioComponent* UVTSound::Start(EVTSound Id,float Pitch){
 const int32 I=int32(Id);
 if(!Waves.IsValidIndex(I)||!Waves[I])return nullptr;
 auto* Voice=UGameplayStatics::SpawnSound2D(GetWorld(),Waves[I],Clips[I].Gain,Pitch);
 UE_LOG(LogTemp,Verbose,TEXT("VT SFX %s voice=%d"),Clips[I].Name,Voice!=nullptr);
 return Voice;
}
void UVTSound::SetFire(float Level,float Seconds){
 if(Level<=0){
  FadeAndRetire(GetWorld(),Hearth.Get(),Seconds);
  Hearth.Reset();
  Brew(false);
  return;
 }
 if(!Hearth.IsValid()){
  if(Waves.IsEmpty()||!Waves[0])return;
  Hearth=UGameplayStatics::CreateSound2D(GetWorld(),Waves[0]);
  if(Hearth.IsValid())Hearth->FadeIn(Seconds,Level);
 }else Hearth->AdjustVolume(Seconds,Level);
}
void UVTSound::Brew(bool Begin){
 FadeAndRetire(GetWorld(),Pot.Get(),.18f);
 Pot.Reset();
 if(Begin)Pot=Start(EVTSound::Bubbling,.82f);
}
void UVTSound::Cue(EVTSound Id){
 if(Id==EVTSound::Fire)return;
 auto* Voice=Start(Id);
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
  Audio->SetFire(.64f,.1f);
  Audio->SetFire(.88f,.1f);
  for(int32 I=0;I<int32(EVTSound::Count);++I){
   const auto Id=EVTSound(I);
   if(I)Audio->Cue(Id);
   if(Count(Id)!=1){UE_LOG(LogTemp,Error,TEXT("VT_SFX_FAILED %s"),Clips[I].Name);return;}
  }
  FTimerHandle Check;
  World->GetTimerManager().SetTimer(Check,FTimerDelegate::CreateWeakLambda(Audio,[Audio,Count](){
   if(Count(EVTSound::Fire)!=1||Count(EVTSound::Bubbling)!=0){
    UE_LOG(LogTemp,Error,TEXT("VT_SFX_FAILED ambience or short probe"));return;
   }
   Audio->Brew(true);
   if(Count(EVTSound::Bubbling)!=1){UE_LOG(LogTemp,Error,TEXT("VT_SFX_FAILED brew"));return;}
   Audio->SetFire(0,.5f);
   FTimerHandle End;
   Audio->GetWorld()->GetTimerManager().SetTimer(End,FTimerDelegate::CreateWeakLambda(Audio,[Count](){
    if(Count(EVTSound::Fire)||Count(EVTSound::Bubbling)){UE_LOG(LogTemp,Error,TEXT("VT_SFX_FAILED fade fire=%d brew=%d"),Count(EVTSound::Fire),Count(EVTSound::Bubbling));return;}
    UE_LOG(LogTemp,Display,TEXT("VT_SFX_MIXER_OK clips=12"));
   }),.85f,false);
  }),.85f,false);
 }));
#endif
