#pragma once
#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Subsystems/WorldSubsystem.h"
#include "VTSound.generated.h"

enum class EVTMusic : uint8 { Title, Workshop, Beyond };

enum class EVTSound : uint8 { Click,Page,Reject,Door,Glass,Ignition,Bubbling,Ready,Finding,Heal,Residue,
 Wind,Fade,Reveal,Open,Close,Vine,
 Prop01,Prop02,Prop03,Prop04,Prop05,Prop06,Prop07,Prop08,Prop09,Prop10,Prop11,Prop12,Prop13,PaperUnroll,PaperRoll,Count };

// Presentation only. Each PIE world owns its own ambience and short-lived voices.
UCLASS()
class UVTSound : public UWorldSubsystem {
 GENERATED_BODY()
 UPROPERTY(Transient) TArray<TObjectPtr<class USoundWave>> Waves;
 TWeakObjectPtr<class UAudioComponent> Pot,Wind,Music,Paper;
 UPROPERTY(Transient) TObjectPtr<class USoundMix> DialogueMix;
 TWeakObjectPtr<UAudioComponent> Speech;
 bool bDialogue=false;
 bool Enabled[3]={true,true,true};
 float WindLevel=0.f;
 EVTMusic CurrentTheme=EVTMusic::Title;
 UAudioComponent* Start(EVTSound Cue,float Pitch=1.f,float Gain=1.f);
public:
 virtual void Initialize(FSubsystemCollectionBase& Collection)override;
 virtual void Deinitialize()override;
 enum Channel { Voices, Score, Ambience };
 bool IsOn(Channel Id)const{return Enabled[Id];}
 void Toggle(Channel Id);
 void SetMusic(EVTMusic Theme);
 void SetWind(float Level);
 void Cue(EVTSound Id,float Pitch=1.f,float Gain=1.f);
 void Brew(bool Begin);
 void SetDialogue(bool Active);
 void StopSpeech();
 void Speak(const class UVTRunSession& Session,int32 Action);
};

inline UVTSound* VTSound(const UObject* Context){
 UWorld* World=Context?Context->GetWorld():nullptr;
 return World?World->GetSubsystem<UVTSound>():nullptr;
}
inline void VTPlay(const UObject* Context,EVTSound Id){
 if(auto* Audio=VTSound(Context))Audio->Cue(Id);
}
