#pragma once
#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Subsystems/WorldSubsystem.h"
#include "VTSound.generated.h"

enum class EVTSound : uint8 { Fire,Click,Page,Reject,Door,Glass,Ignition,Bubbling,Ready,Finding,Heal,Residue,Count };

// Presentation only. Each PIE world owns its own ambience and short-lived voices.
UCLASS()
class UVTSound : public UWorldSubsystem {
 GENERATED_BODY()
 UPROPERTY(Transient) TArray<TObjectPtr<class USoundWave>> Waves;
 TWeakObjectPtr<class UAudioComponent> Hearth,Pot;
 UAudioComponent* Start(EVTSound Cue,float Pitch=1.f);
public:
 virtual void Initialize(FSubsystemCollectionBase& Collection)override;
 virtual void Deinitialize()override;
 void SetFire(float Level,float Seconds);
 void Cue(EVTSound Id);
 void Brew(bool Begin);
};

inline UVTSound* VTSound(const UObject* Context){
 UWorld* World=Context?Context->GetWorld():nullptr;
 return World?World->GetSubsystem<UVTSound>():nullptr;
}
inline void VTPlay(const UObject* Context,EVTSound Id){
 if(auto* Audio=VTSound(Context))Audio->Cue(Id);
}
inline void VTFire(const UObject* Context,float Level,float Seconds=.42f){
 if(auto* Audio=VTSound(Context))Audio->SetFire(Level,Seconds);
}
