#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Blueprint/UserWidget.h"
#include "LavkaView.generated.h"
UCLASS()
class UVTWorkshopRoot : public UUserWidget {
 GENERATED_BODY()
public:
 bool InitializeRoot(TSubclassOf<class UVTMainMenu> MenuClass);
 void CloseOpening();
 UPROPERTY(Transient,BlueprintReadOnly,Category="VT") TObjectPtr<UVTMainMenu> MainMenu;
 UFUNCTION() void HandleNewGameRequested();
 virtual int32 NativePaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32,const FWidgetStyle&,bool) const override;
};
UCLASS()
class AVTWorkshopController : public APlayerController {
 GENERATED_BODY()
public:
 UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="VT") TObjectPtr<class UInputMappingContext> InputMapping;
 UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="VT") TSubclassOf<UVTWorkshopRoot> RootWidgetClass;
 UPROPERTY(Transient,BlueprintReadOnly,Category="VT") TObjectPtr<UVTWorkshopRoot> RootWidget;
 UPROPERTY(BlueprintReadWrite,Category="VT") bool bUiBlocksWorldInput=false;
 UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="VT") TSubclassOf<class UVTMainMenu> MainMenuClass;
 void RequestNewGame();
 virtual void BeginPlay() override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 virtual void PlayerTick(float DeltaSeconds) override;
 UFUNCTION(BlueprintCallable,Category="VT") void ResetItems();
 bool Pressed(FKey Key)const{return Starts.Contains(Key);}
 bool Released(FKey Key)const{return Ends.Contains(Key);}
 bool Held(FKey Key)const{return Down.Contains(Key);}
private:
 TSet<FKey> Starts,Ends,Down;
 void StartKey(FKey Key){Starts.Add(Key);Down.Add(Key);}
 void EndKey(FKey Key){Ends.Add(Key);Down.Remove(Key);}
};


UCLASS()
class ALavkaMode : public AGameModeBase {
 GENERATED_BODY()
public:
 ALavkaMode();
};
UCLASS()
class ALavkaBarrier : public AActor {
 GENERATED_BODY()
public:
 ALavkaBarrier();
};
UCLASS()
class ALavkaEye : public APawn {
 GENERATED_BODY()
public:
 ALavkaEye();
 virtual void BeginPlay() override;
 virtual void Tick(float DeltaSeconds) override;
 virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& Out) override;
 UFUNCTION(BlueprintCallable,Category="Lavka") void SelectView(int32 Index);
 void ProcessControls(APlayerController* PC,float Dt);
 void CancelPointer(){Pending=Drag=RotateHeld=BackHeld=false;PressTarget.Reset();Prompt.Reset();}
 UFUNCTION(BlueprintCallable,Category="Lavka") void Navigate(float Forward,float Right,float Seconds);
 UFUNCTION(BlueprintCallable,Category="Lavka") void TurnView(float Horizontal,float Vertical);
 UFUNCTION(BlueprintCallable,Category="Lavka") AActor* PickAt(FVector2D Pixel);
 UFUNCTION(BlueprintCallable,Category="Lavka") void PointerSample(FVector2D Pixel,bool Pressed,bool Released);
 UFUNCTION(BlueprintPure,Category="Lavka") bool IsInspecting() const { return Display!=nullptr; }
 UFUNCTION(BlueprintCallable,Category="Lavka") void CloseInspection();
 UFUNCTION(BlueprintCallable,Category="Lavka") void ResetItems();
 FString InspectTitle;
 FString Prompt;
 int32 Active=0;
 float Hint=4.5f;
private:
 UPROPERTY(Transient) TObjectPtr<class UStaticMeshComponent> Display;
 void Inspect(class AStaticMeshActor* Item);
 void PlaceModel();
 void Spin(float Dx,float Dy);
 void InspectPointer(FVector2D P,bool Press,bool Release);
 void InspectTick(APlayerController* PC,float Dt);
 FQuat InitialRot=FQuat::Identity,ModelRot=FQuat::Identity;
 FVector ModelPivot=FVector::ZeroVector,ModelScale=FVector::OneVector;
 bool bHasInspection=false;
 bool RotateHeld=false,BackHeld=false,Low=false;
 float Zoom=1,Reveal=1;
 double Standing=154;
 FTransform Poses[9];
 FRotator Look=FRotator::ZeroRotator;
 struct FAction {
  FTransform Rest;
  float Elapsed=-1.f;
  bool Moved=false;
  bool Herb=false;
  bool InitiallyOpen=false;
  FName Kind;
 };
 TMap<TWeakObjectPtr<AActor>,FAction> Actions;
 TMap<TWeakObjectPtr<AActor>,FTransform> LooseItems;
 TWeakObjectPtr<AActor> PressTarget;
 FVector2D DownAt=FVector2D::ZeroVector;
 FVector HitPoint=FVector::ZeroVector;
 bool Drag=false,Pending=false;
 void Animate(float Dt);
 void Trigger(AActor* Target);
 void SetupActions();
 FVector2D Previous=FVector2D::ZeroVector;
 float Lens(float Aspect) const;
};
UCLASS()
class ALavkaHUD : public AHUD {
 GENERATED_BODY()
public:

 virtual void DrawHUD() override;
};
