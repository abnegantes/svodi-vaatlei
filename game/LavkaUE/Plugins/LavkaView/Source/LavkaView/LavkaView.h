#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Blueprint/UserWidget.h"
#include "VTRunSession.h"
#include "VTBackButton.h"
#include "VTAthanorDrag.h"
#include "VTAthanorMotion.h"
#include "VTAthanorFrame.h"
#include "VTTreatmentDecor.h"
#include "VTJournal.h"
#include "LavkaView.generated.h"
UCLASS()
class UVTWorkshopRoot : public UUserWidget {
 GENERATED_BODY()
public:
 UPROPERTY(Transient) FSlateBrush HintArt;
 FVTJournal Journal;
 bool GuideOpen=false,GuideSeen=false,GuideHot=false,GuideReady=false;
 double GuideStart=0;
 UPROPERTY(Transient) FSlateBrush GuideImage;
 UPROPERTY(Transient) TObjectPtr<class UMediaPlayer> GuidePlayer;
#if PLATFORM_MAC
 TSharedPtr<struct FVTMenuFrames> GuideDecoder;
#endif
 bool TickGuide(class AVTWorkshopController& PC,class ALavkaEye& Eye);
 void CloseGuide();
 int32 PaintGuide(const FGeometry& G,FSlateWindowElementList& List,int32 Layer)const;
 UPROPERTY(Transient) TMap<FName,FSlateBrush> JournalArt;
 void LoadJournal();
 int32 PaintJournal(const FGeometry& G,FSlateWindowElementList& List,int32 Layer,UVTRunSession& Session)const;
 bool InitializeRoot(TSubclassOf<class UVTMainMenu> MenuClass);
 void CloseOpening();
 void ShowEnding(EVTEnding Result);
 void CloseEnding();
 void TickEnding(APlayerController* PC,float Dt);
 UFUNCTION(BlueprintCallable,Category="VT|Ending") bool ActivateEnding();
 void PrepareAthanor(const UVTRunSession& Session);
 UPROPERTY(Transient) TArray<FSlateBrush> AthanorVessels;
 UPROPERTY(Transient) TArray<FSlateBrush> AthanorTags;
 UPROPERTY(Transient) FSlateBrush AthanorDesk;
 UPROPERTY(Transient) FSlateBrush TreatmentDesk;
 UPROPERTY(Transient) TArray<FSlateBrush> TreatmentFigure;
 UPROPERTY(Transient) FSlateBrush TreatmentRulesButton;
 UPROPERTY(Transient) FSlateBrush TreatmentRecord;
 UPROPERTY(Transient) TMap<FName,FSlateBrush> TreatmentPanels;
 UPROPERTY(Transient) FSlateBrush TreatmentMizva;
 void PrepareTreatmentPanels(int32 Level);
 void PaintTreatmentPanels(const FGeometry& G,FSlateWindowElementList& List,int32& Layer,
  const class ALavkaEye& Eye,FVector2f Origin,float FrameScale)const;
 void PaintTreatmentHelp(const FGeometry& G,FSlateWindowElementList& List,int32& Layer,const class ALavkaEye& Eye)const;
 UPROPERTY(Transient) FSlateBrush TableEdge;
 UPROPERTY(Transient) FSlateBrush TableShelf;
 UPROPERTY(Transient) FSlateBrush TablePatientLink;
 UPROPERTY(Transient) TArray<FSlateBrush> TableNavButtons;
 UPROPERTY(Transient) FSlateBrush AthanorWheel;
 UPROPERTY(Transient) FSlateBrush AthanorHeat;
 UPROPERTY(Transient) TArray<FSlateBrush> AthanorPressed;
 UPROPERTY(Transient) TArray<FSlateBrush> AthanorCompounds;
 UPROPERTY(Transient) FSlateBrush AthanorLid;
 UPROPERTY(Transient) FSlateBrush BowlEmpty;
 UPROPERTY(Transient) FSlateBrush BowlFull;
 int32 PaintAthanor(const FGeometry& G,FSlateWindowElementList& List,int32 Layer,const class ALavkaEye* Eye)const;
 int32 PaintEnding(const FGeometry& G,FSlateWindowElementList& List,int32 Layer)const;
 UPROPERTY(Transient) FSlateBrush EndingArt;
 UPROPERTY(Transient) FSlateBrush EndingInk;
 UPROPERTY(Transient) FSlateBrush EndingVignette;
 UPROPERTY(Transient) FVTBackButton ContinueArt;
 UPROPERTY(Transient) FVTBackButton FinishArt;
 UPROPERTY(Transient) FVTBackButton TreatmentContinue;
 EVTEnding ActiveEnding=EVTEnding::None;
 float EndingHover=0;
 bool EndingDown=false;
 double EndingStart=0,InkStart=-1;
 UFUNCTION(BlueprintCallable,Category="VT|Offerings") bool OfferingPointer(FVector2D Position,bool Press,bool Release);
 bool BeginOfferingExit();
 UFUNCTION(BlueprintCallable,Category="VT|Offerings") bool CancelOfferingDrag();
 FVTOfferingRequest DragOffer;
 UPROPERTY(Transient) FSlateBrush WordArt;
 int32 ReadingWord=INDEX_NONE;
 bool WordOutsideDown=false,AltarAsh=false;
 double WordStart=0;
 void OfferToAltar(UVTRunSession& Session,const FVTOfferingRequest& Request);
 FVector2f OfferPos=FVector2f::ZeroVector;
 FString OfferMessage;
 bool bCouponChime=false,bWordChime=false;
 double MessageUntil=0,ProbeStart=-10;
 static constexpr double ProbeDuration=1.35;
 bool IssuingProbe()const{return FPlatformTime::Seconds()-ProbeStart<ProbeDuration;}
 void UpdateOfferings(APlayerController* PC);
 void ShowOfferings(const UVTRunSession& Session);
 int32 PaintOfferings(const FGeometry& G,FSlateWindowElementList& List,int32 Layer,const UVTRunSession& Session)const;
 UPROPERTY(Transient) TArray<FSlateBrush> OfferingArt;
 bool OfferingHover=false,OfferingDown=false,OfferingBowlHover=false;
 float NextLight=0.f,BowlLight=0.f;
 double OfferingStart=0,OfferingExitStart=-1;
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
 void WatchAthanorEscape();
 TSharedPtr<class IInputProcessor> AthanorEscape;
 virtual void FlushPressedKeys() override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 virtual void PlayerTick(float DeltaSeconds) override;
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
 bool AskingVine()const{return VineTarget.IsValid();}
 void CancelVine(){VineTarget.Reset();VineHot=VineDown=INDEX_NONE;}
 void UpdateVine(AVTWorkshopController* PC);
 int32 VineHot=INDEX_NONE;
 void ProcessControls(APlayerController* PC,float Dt);
 void CancelPointer(){Reach.Reset();Highlight(nullptr);DoorHover=EDoor::None;Pending=Drag=RotateHeld=BackHeld=false;PressTarget.Reset();Prompt.Reset();}
 UFUNCTION(BlueprintCallable,Category="Lavka") void Navigate(float Forward,float Right,float Seconds);
 UFUNCTION(BlueprintCallable,Category="Lavka") void TurnView(float Horizontal,float Vertical);
 UFUNCTION(BlueprintCallable,Category="Lavka") AActor* PickAt(FVector2D Pixel);
 UFUNCTION(BlueprintCallable,Category="Lavka") void PointerSample(FVector2D Pixel,bool Pressed,bool Released);
 UFUNCTION(BlueprintPure,Category="Lavka") bool IsInspecting() const { return Display!=nullptr||Poster.GetResourceObject()!=nullptr; }
 UFUNCTION(BlueprintCallable,Category="Lavka") void CloseInspection();
 void ReturnItem();
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 void BeginReception(UVTRunSession* Session);
#if WITH_EDITOR
 bool PreviewTreatment(UVTRunSession* Session);
#endif
 void StopReception();
 bool ReceptionTick(APlayerController* PC,float Dt);
 UFUNCTION(BlueprintPure,Category="VT") int32 ReceptionDay() const { return Visits().Day; }
 UFUNCTION(BlueprintPure,Category="VT") int32 ReceptionSlot() const { return Visits().Slot; }
 UFUNCTION(BlueprintPure,Category="VT") int32 KnockCount() const { return Visits().Knocks; }
 UFUNCTION(BlueprintPure,Category="VT") bool InAthanor()const{return Visits().InAthanor();}
 bool ChangingScene()const{return Change!=EChange::None;}
 bool InTreatment()const{return Visits().InTreatment();}
 bool AtTable()const{return InAthanor()||InTreatment();}
 void NavigateTable(int32 Button);
 const UVTRunSession* AthanorSession()const{return RunSession.Get();}
 void AthanorTick(AVTWorkshopController* PC,float Dt);
 FVTInspectionSelection Inspection;
 bool TreatmentRulesSeen=false;
 FVTTreatmentHelp TreatmentHelp;
 float FeedbackPulse=0.f;
 FVTTablePan TablePan;
 FVTAthanorMotion Motion;
 UFUNCTION(BlueprintPure,Category="VT|Athanor") bool AthanorAnimating()const{return InAthanor()&&Motion.Busy();}
 FVTAthanorDrag AthanorDrag;
 bool ProbeHovered=false;
 FGuid SelectedProbe;
 static constexpr int32 CouponButton=FAthanorFrame::CouponButton;
 bool BowlHovered=false;
 double BowlHoverStart=0.;
 float BowlAlpha()const{
  return BowlHovered?FMath::Clamp(float((FPlatformTime::Seconds()-BowlHoverStart)/.14),0.f,1.f):0.f;
 }
 FVTFlaskInput FlaskInput;
 FVTTreatmentPlacement Placement;
 UFUNCTION(BlueprintPure,Category="VT|Athanor") int32 FlaskRecipe(int32 Slot)const{
  return RunSession&&Slot>=0&&Slot<=FVTAthanorState::LastRackSlot?RunSession->Athanor().Flasks[Slot].Recipe.MixtureMask():0;
 }
 UFUNCTION(BlueprintPure,Category="VT|Athanor") bool ConfirmingDiscard()const{return FlaskInput.Asking;}
 UFUNCTION(BlueprintCallable,Category="VT|Athanor") void AthanorContext(FVector2D Pixel){
  if(InAthanor())AthanorPointer(Pixel,false,false,true);
 }
 int32 LatchedCup=INDEX_NONE,HoverCup=INDEX_NONE;
 float LidOpen[5]{};
 UFUNCTION(BlueprintPure,Category="VT|Athanor") int32 ReagentCupIndex(int32 Row)const{
  if(RunSession&&Row>=0&&Row<5)
   for(int32 I=0;I<5;++I)if(RunSession->Athanor().Draft.Cups[I]==VTReagentRows[Row].Reagent)return I;
  return INDEX_NONE;
 }
 void CancelAthanorInput(){Placement.CancelGesture();ProbeHovered=BowlHovered=false;AthanorDrag.Cancel();FlaskInput.Reset();HoverCup=LatchedCup=INDEX_NONE;AthanorHover=AthanorDown=INDEX_NONE;}
 UFUNCTION(BlueprintPure,Category="VT|Athanor") int32 SaltCupIndex()const{
  return ReagentCupIndex(0);
 }
 static constexpr int32 FirstHeatButton=2;
 int32 HeldHeatIndex()const{return AthanorHover==AthanorDown?AthanorHover-FirstHeatButton:INDEX_NONE;}
 UFUNCTION(BlueprintPure,Category="VT|Athanor") int32 FlaskHeat(int32 Slot)const{
  return RunSession&&Slot>=0&&Slot<=FVTAthanorState::LastRackSlot?RunSession->Athanor().Flasks[Slot].Heat:0;
 }
 int32 AthanorHover=INDEX_NONE;
 UFUNCTION(BlueprintPure,Category="VT") bool InDialogue() const { return Visits().Phase==FVTVisitQueue::EPhase::Talking; }
 UFUNCTION(BlueprintPure,Category="VT") FString InteractionText() const { return Prompt; }
 bool ShowArrivalNotice() const { return Visits().Remind()&&DoorHover!=EDoor::Entry&&DoorHover!=EDoor::Hatch; }
 UPROPERTY(Transient) FVTBackButton DialogueBack;
 UPROPERTY(Transient) FSlateBrush DialoguePaper;
 UPROPERTY(Transient) FSlateBrush DialogueInk;
 int32 SpeechTop=0,SpeechMax=0;
 bool ScrollHeld=false;
 float ScrollGrab=0;
 void ResetSpeech(){SpeechTop=SpeechMax=0;ScrollHeld=false;}
 void ScrollSpeech(int32 Lines){SpeechTop=FMath::Clamp(SpeechTop+Lines,0,SpeechMax);}
 bool IsGuestDialogue()const{return RunSession&&RunSession->IsGuestDialogue();}
 bool BackHovered=false;
 const FVTVisitQueue& Visits()const{
  // Preview and legacy maps may have no active session.
  static const FVTVisitQueue Preview;
  return RunSession?RunSession->Visits():Preview;
 }
 UPROPERTY(Transient) FSlateBrush AthanorPortrait;
 float Curtain=0,DayNotice=0;
 int32 Reply=0;
 float ReplyPulse=0;
 int32 DialogueLine=INDEX_NONE;
 int32 InspectSoundIndex=INDEX_NONE;
 struct FReachMark {TWeakObjectPtr<AActor> Target;FVector2D Anchor,Point;};
 TArray<FReachMark> Reach;
 float ReachRadius=13;
 void UpdateReach(APlayerController* PC);
 AActor* ReachAt(FVector2D P)const;
 UPROPERTY(Transient) FSlateBrush Poster;
 bool LongPoster=false;
 float PosterOffset=0;
 void PosterTick(APlayerController* PC,float Dt);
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
 void OpenPatientTreatment();

 void AthanorPointer(FVector2D P,bool Press,bool Release,bool Right=false);
 void HandleTablePointer(FVector2D P,bool Press,bool Release,bool Right,int32 W,int32 H);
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
 void RestoreRoomForNewRun();
 void InspectTick(APlayerController* PC,float Dt);
 UPROPERTY(Transient) TObjectPtr<class UPointLightComponent> InspectLight;
 TWeakObjectPtr<UStaticMeshComponent> HeldSource;
 bool SourceWasHidden=false,Returning=false;
 FQuat ModelRot=FQuat::Identity;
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
 TWeakObjectPtr<AActor> VineTarget;
 int32 VineDown=INDEX_NONE;
 void VinePointer(FVector2D P,bool Pressed,bool Released);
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
