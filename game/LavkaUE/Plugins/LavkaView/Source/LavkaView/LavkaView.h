#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Blueprint/UserWidget.h"
#include "VTRunSession.h"
#include "VTBackButton.h"
#include "LavkaView.generated.h"
UCLASS()
class UVTWorkshopRoot : public UUserWidget {
 GENERATED_BODY()
public:
 bool InitializeRoot(TSubclassOf<class UVTMainMenu> MenuClass);
 void CloseOpening();
 void ShowEnding(EVTEnding Result);
 void CloseEnding();
 void TickEnding(APlayerController* PC,float Dt);
 UFUNCTION(BlueprintCallable,Category="VT|Ending") bool ActivateEnding();
 void PrepareAthanor();
 UPROPERTY(Transient) FSlateBrush AthanorDesk;
 UPROPERTY(Transient) FSlateBrush AthanorWheel;
 UPROPERTY(Transient) FSlateBrush AthanorHeat;
 int32 PaintAthanor(const FGeometry& G,FSlateWindowElementList& List,int32 Layer,const class ALavkaEye* Eye)const;
 int32 PaintEnding(const FGeometry& G,FSlateWindowElementList& List,int32 Layer)const;
 UPROPERTY(Transient) FSlateBrush EndingArt;
 UPROPERTY(Transient) FSlateBrush EndingInk;
 UPROPERTY(Transient) FSlateBrush EndingVignette;
 UPROPERTY(Transient) FVTBackButton ContinueArt;
 EVTEnding ActiveEnding=EVTEnding::None;
 float EndingHover=0;
 bool EndingDown=false;
 double EndingStart=0,InkStart=-1;
 void ShowVision(const FString& Key);
 void CloseVision();
 bool UpdateVision(APlayerController* PC);
 int32 PaintVision(const FGeometry& G,FSlateWindowElementList& List,int32 Layer)const;
 UPROPERTY(Transient) TObjectPtr<class UMediaPlayer> VisionMovie;
 UPROPERTY(Transient) TObjectPtr<class UMediaTexture> VisionFrames;
 UPROPERTY(Transient) FSlateBrush VisionBackground;
 UPROPERTY(Transient) FSlateBrush VisionCard;
 bool VisionHover=false,VisionDown=false;
 double VisionStart=0;
 UFUNCTION() void RefreshGrace(int32 Value);
 UPROPERTY(Transient) FSlateBrush GraceBrush;
 UPROPERTY(Transient) FSlateBrush PreviousGrace;
 UPROPERTY(Transient) FSlateBrush GraceMist;
 int32 GraceValue=INDEX_NONE;
 bool GraceFalling=false;
 double GraceStart=-10.;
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
 UFUNCTION(BlueprintPure,Category="VT") UVTRunSession* GetRunSession() const;
 void RequestNewGame();
 void ReturnToTitle();
 UFUNCTION(BlueprintCallable,Category="VT|Vision") bool WakeUp();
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
 void CancelPointer(){Highlight(nullptr);DoorHover=EDoor::None;Pending=Drag=RotateHeld=BackHeld=false;PressTarget.Reset();Prompt.Reset();}
 UFUNCTION(BlueprintCallable,Category="Lavka") void Navigate(float Forward,float Right,float Seconds);
 UFUNCTION(BlueprintCallable,Category="Lavka") void TurnView(float Horizontal,float Vertical);
 UFUNCTION(BlueprintCallable,Category="Lavka") AActor* PickAt(FVector2D Pixel);
 UFUNCTION(BlueprintCallable,Category="Lavka") void PointerSample(FVector2D Pixel,bool Pressed,bool Released);
 UFUNCTION(BlueprintPure,Category="Lavka") bool IsInspecting() const { return Display!=nullptr; }
 UFUNCTION(BlueprintCallable,Category="Lavka") void CloseInspection();
 UFUNCTION(BlueprintCallable,Category="Lavka") void ResetItems();
 void BeginReception(UVTRunSession* Session);
 void StopReception();
 bool ReceptionTick(APlayerController* PC,float Dt);
 UFUNCTION(BlueprintPure,Category="VT") int32 ReceptionDay() const { return Visits().Day; }
 UFUNCTION(BlueprintPure,Category="VT") int32 ReceptionSlot() const { return Visits().Slot; }
 UFUNCTION(BlueprintPure,Category="VT") int32 KnockCount() const { return Visits().Knocks; }
 UFUNCTION(BlueprintPure,Category="VT") bool InAthanor()const{return Visits().InAthanor();}
 void AthanorTick(AVTWorkshopController* PC);
 int32 AthanorHover=INDEX_NONE;
 UFUNCTION(BlueprintPure,Category="VT") bool InDialogue() const { return Visits().Phase==FVTVisitQueue::EPhase::Talking; }
 UFUNCTION(BlueprintPure,Category="VT") FString InteractionText() const { return Prompt; }
 bool ShowArrivalNotice() const { return Visits().Remind()&&DoorHover!=EDoor::Entry&&DoorHover!=EDoor::Hatch; }
 UPROPERTY(Transient) FVTBackButton DialogueBack;
 bool BackHovered=false;
 const FVTVisitQueue& Visits()const{
  // Preview and legacy maps may have no active session.
  static const FVTVisitQueue Preview;
  return RunSession?RunSession->Visits():Preview;
 }
 UPROPERTY(Transient) FSlateBrush VisitorBrush;
 UPROPERTY(Transient) FSlateBrush AthanorPortrait;
 float Curtain=0,DayNotice=0;
 int32 Reply=0;
 float ReplyPulse=0;
 FString InspectTitle;
 FString Prompt;

private:
 UPROPERTY(Transient) TObjectPtr<UVTRunSession> RunSession;
 enum class EDoor {None,Rest,Entry,Hatch};
 enum class EChange {None,Rest,Invite,Leave};
 EDoor DoorAt(FVector2D Pixel) const;
 EDoor DoorDown=EDoor::None,DoorHover=EDoor::None;
 EChange Change=EChange::None;
 float ChangeAge=0;
 bool bSwitched=false,bReception=false;
 void BeginChange(EChange Next);
 void CommitChange();
 void UpdateDoors();
 void CloseHatch();
 void Knock();
 void OpenAthanor();
 void CloseAthanor(bool ToWorkshop);
 void AthanorPointer(FVector2D P,bool Press,bool Release);
 int32 AthanorDown=INDEX_NONE;
 void ReplyAt(int32 Index);
 void SetConversation(bool Talking);
 bool GuestAt(FVector2D Pixel)const;
 void CacheAthanorPortrait(const FColor* Pixels,int32 W,int32 H);
 void CacheGuestMask(class UTexture2D* Texture);
 TBitArray<> GuestMask;
 bool GuestDown=false;
 UPROPERTY(Transient) TObjectPtr<class UStaticMeshComponent> CounterGuest;
 int32 ReplyDown=INDEX_NONE;
 FVector2D ReplyMouse=FVector2D(-1,-1);
 UPROPERTY(Transient) TObjectPtr<class UStaticMeshComponent> EntryGlow;
 UPROPERTY(Transient) TObjectPtr<class UStaticMeshComponent> RestGlow;
 UPROPERTY(Transient) TObjectPtr<class UStaticMeshComponent> WindowGuest;
 UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> WindowMaterial;
 UPROPERTY(Transient) TObjectPtr<class UStaticMeshComponent> Display;
 void Inspect(class AStaticMeshActor* Item);
 void PlaceModel();
 void Spin(float Dx,float Dy);
 void InspectPointer(FVector2D P,bool Press,bool Release);
 void InspectTick(APlayerController* PC,float Dt);
 FQuat InitialRot=FQuat::Identity,ModelRot=FQuat::Identity;
 FVector ModelPivot=FVector::ZeroVector,ModelScale=FVector::OneVector;
 UFUNCTION(BlueprintCallable,Category="Lavka") void ToggleCrouch();
 bool RotateHeld=false,BackHeld=false,Low=false;
 float Zoom=1,Reveal=1;
 FTransform Station;
 bool GuestHighlighted=false;
 void Highlight(AActor* Target,bool Guest=false);
 TWeakObjectPtr<UStaticMeshComponent> Highlighted;
 UPROPERTY(Transient) TObjectPtr<class UMaterialInterface> PropGlow;
 UPROPERTY(Transient) TMap<int32,TObjectPtr<class UMaterialInterface>> SavedOverlays;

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
