#include "LavkaView.h"
#include "VTSound.h"
#include "VTMainMenu.h"
#include "VTVisitFixture.h"
#include "VTAthanorEffects.h"
#include "VTTreatmentDecor.h"
#include "Layout/Clipping.h"
#include "VTConfirmButtons.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Misc/Paths.h"
#include "InputCoreTypes.h"

#include "VTAthanorFrame.h"
#include "Engine/Texture2D.h"
#include "Algo/Find.h"
#include "Framework/Application/IInputProcessor.h"

static constexpr const TCHAR* VTHeatNames[]={TEXT("I"),TEXT("II"),TEXT("III")};

static void LoadTableLayer(FSlateBrush& Brush,const TCHAR* Key){
  if(Brush.GetResourceObject())return;
  const FString Path=FString::Printf(TEXT("/Game/VT/UI/Athanor/T_VT_Athanor_%s.T_VT_Athanor_%s"),Key,Key);
  auto* Texture=LoadObject<UTexture2D>(nullptr,*Path);
  if(!Texture)UE_LOG(LogTemp,Error,TEXT("Missing Athanor layer %s. Run Prepare-Opening.command"),Key);
  Brush.DrawAs=ESlateBrushDrawType::Image;
  Brush.SetResourceObject(Texture);
}
static void LoadTableNavigation(FSlateBrush& Desk,TArray<FSlateBrush>& Buttons){
 auto Load=[](FSlateBrush& Brush,const TCHAR* Folder,const TCHAR* Name){
  if(Brush.GetResourceObject())return;
  const FString Path=FString::Printf(TEXT("/Game/VT/UI/%s/T_VT_%s.T_VT_%s"),Folder,Name,Name);
  Brush.DrawAs=ESlateBrushDrawType::Image;
  Brush.SetResourceObject(LoadObject<UTexture2D>(nullptr,*Path));
 };
 Load(Desk,TEXT("Treatment/Background"),TEXT("Treatment_Desk"));
 Buttons.SetNum(4);
 Load(Buttons[0],TEXT("Buttons"),TEXT("Treatment_Copper_RU_Normal"));
 Load(Buttons[1],TEXT("Buttons"),TEXT("Treatment_Copper_RU_Pressed"));
 Load(Buttons[2],TEXT("Buttons"),TEXT("Athanor_Copper_RU_Normal"));
 Load(Buttons[3],TEXT("Buttons"),TEXT("Athanor_Copper_RU_Pressed"));
}
static void LoadTreatmentHelp(FSlateBrush& Button,FSlateBrush& Record){
 auto Load=[](FSlateBrush& Brush,const TCHAR* Key){
  if(Brush.GetResourceObject())return;
  const auto Path=FString::Printf(TEXT("/Game/VT/UI/Treatment/Panels/T_VT_Treatment_%s.T_VT_Treatment_%s"),Key,Key);
  Brush.DrawAs=ESlateBrushDrawType::Image;
  Brush.SetResourceObject(LoadObject<UTexture2D>(nullptr,*Path));
 };
 Load(Button,TEXT("Rules"));
 Load(Record,TEXT("Result"));
}
void UVTWorkshopRoot::PrepareAthanor(const UVTRunSession& Session){
 LoadTableNavigation(TreatmentDesk,TableNavButtons);
 if(Session.Visits().InTreatment()||Session.CanOpenTreatment()){
  FVTTreatmentDecor::PrepareFigure(TreatmentFigure);
  LoadTreatmentHelp(TreatmentRulesButton,TreatmentRecord);
  TreatmentContinue.Load(TEXT("Continue"));
  PrepareTreatmentPanels(Session.CurrentTreatment()->Mizva);
 }
 auto Shared=[](FSlateBrush& Brush,const TCHAR* Key){
  if(Brush.GetResourceObject())return;
  const auto Path=FString::Printf(TEXT("/Game/VT/UI/Treatment/Background/T_VT_Treatment_%s.T_VT_Treatment_%s"),Key,Key);
  Brush.DrawAs=ESlateBrushDrawType::Image;
  Brush.SetResourceObject(LoadObject<UTexture2D>(nullptr,*Path));
 };
 Shared(TableEdge,TEXT("TableEdge"));
 Shared(TableShelf,TEXT("Shelf"));
 Shared(TablePatientLink,TEXT("PatientLink"));
 LoadTableLayer(AthanorLid,TEXT("Lid"));
 LoadTableLayer(AthanorDesk,TEXT("Desk"));
 LoadTableLayer(BowlEmpty,TEXT("BowlEmpty"));
 LoadTableLayer(BowlFull,TEXT("BowlFull"));
 LoadTableLayer(AthanorWheel,TEXT("Wheel"));
 LoadTableLayer(AthanorHeat,TEXT("HeatIdle"));
 AthanorPressed.SetNum(UE_ARRAY_COUNT(VTHeatNames));
 AthanorCompounds.SetNum(UE_ARRAY_COUNT(VTHeatNames));
 for(int32 I=0;I<AthanorPressed.Num();++I){
  LoadTableLayer(AthanorPressed[I],*FString::Printf(TEXT("Heat%s"),VTHeatNames[I]));
  LoadTableLayer(AthanorCompounds[I],*FString::Printf(TEXT("Compound%s"),VTHeatNames[I]));
 }
 AthanorVessels.SetNum(UE_ARRAY_COUNT(VTReagentRows));
 AthanorTags.SetNum(UE_ARRAY_COUNT(VTReagentRows));
 for(int32 I=0;I<AthanorVessels.Num();++I){
  const auto& Row=VTReagentRows[I];
  if(!Session.IsReagentUnlocked(Row.Reagent))continue;
  LoadTableLayer(AthanorVessels[I],*FString::Printf(TEXT("Reagent_%s"),Row.Key));
  LoadTableLayer(AthanorTags[I],*FString::Printf(TEXT("Tag_%s"),Row.Key));
 }
}

void ALavkaEye::OpenPatientTreatment(){
 if(!bReception||Change!=EChange::None||!RunSession||!InDialogue()||!RunSession->OpenTreatment())return;
 Inspection.Refresh(*RunSession);
 if(auto* Audio=VTSound(this))Audio->SetDialogue(false);
 VTPlay(this,EVTSound::Click);
 if(auto* PC=Cast<AVTWorkshopController>(GetController()))
  if(PC->RootWidget)PC->RootWidget->PrepareAthanor(*RunSession);
 Placement={};
 TreatmentHelp={};
 if(InTreatment()&&!TreatmentRulesSeen){
  TreatmentHelp.Consume(FVTTreatmentHelp::Show);
  TreatmentRulesSeen=true;
 }
 FeedbackPulse=0.f;
 TablePan={};
 Motion={};
 SelectedProbe.Invalidate();
 CancelPointer();
 GuestDown=BackHovered=false;
 ReplyDown=INDEX_NONE;CancelAthanorInput();
 for(float& Value:LidOpen)Value=0;
 ReplyPulse=0;
 UpdateDoors();
}

static bool ApplyTableNavigation(UVTRunSession& Session,int32 Button){
 using Phase=FVTVisitQueue::EPhase;
 if(Button==FAthanorFrame::SwitchButton)
  return Session.Visits().InTreatment()?Session.CloseTreatment(Phase::Athanor):Session.OpenTreatment();
 if(Button==0&&Session.Visits().InTreatment())return Session.CloseTreatment(Phase::Talking);
 return (Button==0||Button==1)&&Session.CloseAthanor(Button==1);
}
void ALavkaEye::NavigateTable(int32 Button){
 if(TablePan.Busy()||!RunSession)return;
 const auto* Patient=InTreatment()?RunSession->CurrentTreatment():nullptr;
 const bool ClosingFeedback=Button==FVTTreatmentHelp::Close&&TreatmentHelp.FeedbackId.IsValid()&&
  Patient&&!Patient->Experiments.IsEmpty()&&Patient->Experiments.Last().RequestId==TreatmentHelp.FeedbackId;
 const int32 OldPage=TreatmentHelp.Page;
 if(InTreatment()&&TreatmentHelp.Consume(Button,Patient?Patient->Experiments.Num():0)){
  if(Button==FVTTreatmentHelp::Journal||Button==FVTTreatmentHelp::Show||(OldPage!=TreatmentHelp.Page&&Button!=FVTTreatmentHelp::Close))
   VTPlay(this,EVTSound::Page);
  else if(Button==FVTTreatmentHelp::Close&&!(ClosingFeedback&&Patient&&Patient->Status==EVTVisitStatus::Lost))
   VTPlay(this,EVTSound::Click);
  if(Patient&&Patient->Status==EVTVisitStatus::Lost&&!Patient->Experiments.IsEmpty()){
   if(ClosingFeedback){
    Placement={};TablePan={};Motion={};FeedbackPulse=0;
    SelectedProbe.Invalidate();
    BeginChange(EChange::Leave);
    CommitChange();
    bSwitched=true;ChangeAge=.32f;Curtain=1.f;
    UpdateDoors();
   }else if(Button==FVTTreatmentHelp::Journal&&TreatmentHelp.FinalReaction){
    TreatmentHelp={};
    TreatmentHelp.Consume(FVTTreatmentHelp::Journal);
   }else if(Button==FVTTreatmentHelp::Close){
    TreatmentHelp.ShowFeedback(Patient->Experiments.Last().RequestId,true);
   }
  }else if(ClosingFeedback)FeedbackPulse=1.f;
  CancelAthanorInput();
  return;
 }
 if(InTreatment()&&Button==FVTTreatmentHelp::ApplyHint){
  if(!Placement.Placed()||!Placement.Matches(RunSession->Athanor())||FlaskInput.Active()||Inspection.View.Rows.IsEmpty()){VTPlay(this,EVTSound::Reject);return;}
  FVTApplyRequest R;
  R.RequestId=FGuid::NewGuid();
  R.VisitToken=Inspection.View.Rows[0].Request.VisitToken;
  R.Slot=Placement.Slot;
  R.FlaskId=Placement.Id;
  R.bMizva=Placement.Target==FVTTreatmentPlacement::ETarget::Mizva;
  if(!R.bMizva){
   if(!Inspection.ShowsSocket())return;
   R.Source=Inspection.Result()->Request.ParameterId;
   if(Placement.NeedsDirection(RunSession->Athanor(),Inspection.Result())){
    if(!VTParameters().IsValidIndex(Placement.Destination)){VTPlay(this,EVTSound::Reject);Placement.bPrompt=true;return;}
    R.Destination=VTParameters()[Placement.Destination].Id;
   }
  }
  const int32 PreviousMizva=RunSession->CurrentTreatment()->Mizva;
  if(RunSession->TryApplyCompound(R)){
   const int32 Level=RunSession->CurrentTreatment()->Mizva;
   if(Level!=PreviousMizva){
    if(auto* PC=Cast<AVTWorkshopController>(GetController()))
     if(PC->RootWidget)PC->RootWidget->PrepareTreatmentPanels(Level);
   }
   Placement={};
   CancelAthanorInput();
   Inspection.Refresh(*RunSession);
   TreatmentHelp.ShowFeedback(R.RequestId,Level==0);
   VTPlay(this,EVTSound::Bubbling);
   const auto& E=RunSession->CurrentTreatment()->Experiments.Last();
   if(!E.Forecast.IsSet()&&E.Mixture.Heat!=1){
    if(Level<PreviousMizva||Level==0||E.ResultId==TEXT("Worse"))VTPlay(this,EVTSound::Fade);
    else if(Level>PreviousMizva||E.ResultId==TEXT("Success")||
       (E.ResultId==TEXT("Partial")&&!E.ConditionId.IsNone()))VTPlay(this,EVTSound::Heal);
   }
  }else VTPlay(this,EVTSound::Reject);
  return;
 }
 if(InTreatment()&&(FVTInspectionSelection::IsArea(Button)||FVTInspectionSelection::Index(Button)!=INDEX_NONE)){
  const int32 Candidate=FVTInspectionSelection::Index(Button);
  if(VTParameters().IsValidIndex(Candidate)&&Placement.NeedsDirection(RunSession->Athanor(),Inspection.Result())){
   if(VTParameters()[Candidate].Area!=Inspection.Area)return;
   VTPlay(this,EVTSound::Click);
   if(Candidate==Inspection.Selected()||Candidate==Placement.Destination)Placement.ResetDirection();
   else {Placement.Destination=Candidate;Placement.bPrompt=false;}
   return;
  }
  const int32 Seen=Patient?Patient->ObservedSymptomIds.Num():0;
  const auto Area=Inspection.Area;
  const int32 PreviousParameter=Inspection.Selected();
  if(Inspection.Select(*RunSession,Button)&&(Area!=Inspection.Area||PreviousParameter!=Inspection.Selected())){
   Placement.ResetDirection();
   Placement.Target=FVTTreatmentPlacement::ETarget::None;
   VTPlay(this,Patient&&Patient->ObservedSymptomIds.Num()>Seen?EVTSound::Finding:EVTSound::Click);
  }
  return;
 }
 if(!ApplyTableNavigation(*RunSession,Button))return;
 if(auto* Audio=VTSound(this))Audio->SetDialogue(InDialogue());
 VTPlay(this,EVTSound::Click);
 if(InTreatment())Inspection.Refresh(*RunSession);
 Placement={};
 TreatmentHelp={};
 FeedbackPulse=0.f;
 if(AtTable()){
  TablePan.Elapsed=0;
  CancelAthanorInput();
  CancelPointer();
  return;
 }
 TablePan={};
 Motion={};
 SelectedProbe.Invalidate();
 CancelAthanorInput();
 ReplyMouse=FVector2D(-1,-1);
 Reply=1;
 CancelPointer();
 UpdateDoors();
}

// Board coordinates for drawing. A flask has exactly one visible position.
static FAthanorFrame::FSocket TreatmentFlaskPosition(const FVTTreatmentPlacement& Placement,const FVTFlaskInput& Input,int32 Slot){
 const FVector2f Shift(FVTTablePan::Width,0);
 if(Input.Moving&&Input.Source==Slot)return {Input.Cursor-Shift,112.f};
 if(Placement.Slot==Slot){

  if(Placement.Placed()){
   auto Well=Placement.Socket(Placement.Target);
   Well.Center-=Shift;
   return Well;
  }
 }
 return FVTFlaskInput::Socket(Slot);
}

void ALavkaEye::AthanorPointer(FVector2D P,bool Press,bool Release,bool Right){
 int32 W=0,H=0;
 if(auto* PC=Cast<APlayerController>(GetController()))PC->GetViewportSize(W,H);
 HandleTablePointer(P,Press,Release,Right,W,H);
}
void ALavkaEye::HandleTablePointer(FVector2D P,bool Press,bool Release,bool Right,int32 W,int32 H){
 if(TablePan.Busy())return;
 const FAthanorFrame Frame(W,H);
 if(!RunSession||Frame.Scale<=0||P.X<0||P.Y<0||P.X>=W||P.Y>=H){
  CancelAthanorInput();return;
 }
 const FVector2f Local=(FVector2f(P)-Frame.Origin)/Frame.Scale;
 if(InTreatment()||Motion.Busy()){
  HoverCup=INDEX_NONE;
  FlaskInput.Hover=INDEX_NONE;
  if(InTreatment()&&!TreatmentHelp.Open&&!Inspection.View.Rows.IsEmpty()){
   if(Placement.Pointer(*RunSession,FlaskInput,Inspection.ShowsSocket(),Local,Press,Release,Right)){
    AthanorHover=AthanorDown=FlaskInput.Hover=INDEX_NONE;
    return;
   }
  }
  AthanorHover=InTreatment()?TreatmentHelp.Hit(Local):INDEX_NONE;
  if(InTreatment()&&!TreatmentHelp.Open&&TreatmentHelp.OverApply(Local))AthanorHover=FVTTreatmentHelp::ApplyHint;
  if(InTreatment()&&!TreatmentHelp.Open&&AthanorHover==INDEX_NONE)
   AthanorHover=Inspection.Hit(Local);
  if(!TreatmentHelp.Open&&AthanorHover==INDEX_NONE)
   AthanorHover=Frame.Hit(P,InTreatment(),InTreatment());
  if(Press)AthanorDown=AthanorHover;
  if(Release){
   if(AthanorHover!=INDEX_NONE&&AthanorDown==AthanorHover)NavigateTable(AthanorHover);
   AthanorDown=INDEX_NONE;
  }
  return;
 }
 const bool OverBowl=Frame.OverBowl(Local)&&!AthanorDrag.Armed()&&!FlaskInput.Active();
 if(OverBowl&&!BowlHovered)BowlHoverStart=FPlatformTime::Seconds();
 BowlHovered=OverBowl;
 ProbeHovered=false;
 HoverCup=INDEX_NONE;
 for(int32 I=0;I<5;++I)if(AthanorDrag.Contains(I,Local,.5f)){HoverCup=I;break;}
 if(HoverCup!=LatchedCup)LatchedCup=INDEX_NONE;
 if(!AthanorDrag.Armed()&&FlaskInput.Pointer(*RunSession,Local,Press,Release,Right)){
  HoverCup=AthanorDown=AthanorHover=INDEX_NONE;
  return;
 }
 if(Press)AthanorDrag.Begin(*RunSession,Local);
 if(AthanorDrag.Armed()){
  AthanorDown=AthanorHover=INDEX_NONE;
  AthanorDrag.Update(*RunSession,Local);
  if(Release){
   const bool Invalid=AthanorDrag.Moving&&AthanorDrag.Source==FVTAthanorDrag::Rack&&AthanorDrag.Target==INDEX_NONE;
   const int32 Placed=AthanorDrag.Finish(*RunSession);
   if(Placed!=INDEX_NONE)VTPlay(this,EVTSound::Glass);
   else if(Invalid)VTPlay(this,EVTSound::Reject);
   if(Placed!=INDEX_NONE){LatchedCup=Placed;LidOpen[Placed]=1.f;}
  }
  return;
 }
 AthanorHover=Frame.Hit(P,false,RunSession->CanOpenTreatment());
 if(Frame.OverCoupon(Local)&&RunSession->GetFreeProbeCount()>0)AthanorHover=CouponButton;
 // Drag and discard modes consume input above, before any key can be armed.
 for(int32 I=0;I<3;++I){
  const auto Key=Frame.HeatKey(I);
  if((Local-Key.Center).SizeSquared()>FMath::Square(Key.Diameter*.5f))continue;
  // Inspect the balance even when the recipe is not ready to ignite.
  ProbeHovered=I==0;
  if(Press&&!RunSession->CanIgnite(I+1,I==0?SelectedProbe:FGuid()))VTPlay(this,EVTSound::Reject);
  if(RunSession->CanIgnite(I+1,I==0?SelectedProbe:FGuid())){
   AthanorHover=FirstHeatButton+I;
   break;
  }
 }
 if(Press)AthanorDown=AthanorHover;
 if(Release){
  if(AthanorHover!=INDEX_NONE&&AthanorDown==AthanorHover){
   if(AthanorHover==CouponButton){
    VTPlay(this,EVTSound::Click);
    SelectedProbe=SelectedProbe.IsValid()?FGuid():RunSession->AvailableProbe();
   }else if(AthanorHover>=FirstHeatButton){
    const int32 Heat=AthanorHover-FirstHeatButton+1;
    const FGuid Coupon=Heat==1?SelectedProbe:FGuid();
    if(RunSession->TryIgnite(Heat,Coupon)){
     VTPlay(this,EVTSound::Ignition);
     SelectedProbe.Invalidate();
     if(InAthanor())Motion={Heat,0.f,Coupon.IsValid()};
     CancelAthanorInput();
     for(float& Value:LidOpen)Value=0;
    }
   }else NavigateTable(AthanorHover);
  }
  AthanorDown=INDEX_NONE;
 }
}

void ALavkaEye::AthanorTick(AVTWorkshopController* PC,float Dt){
 if(TablePan.Busy()){TablePan.Advance(Dt);return;}
 auto Key=[PC](FKey K){return PC->Pressed(K)||PC->WasInputKeyJustPressed(K);};
 if(Motion.Busy()){
  // Ignition already committed the flask. Consume the press before hit testing the table.
  const bool Skip=Key(EKeys::LeftMouseButton)||Key(EKeys::RightMouseButton)||Key(EKeys::MiddleMouseButton)||
   Key(EKeys::ThumbMouseButton)||Key(EKeys::ThumbMouseButton2);
  const float Before=Motion.Elapsed;
  const bool Hidden=Motion.Reveal()==0;
  Motion.Elapsed+=Dt;
  // One 1.4 s recording at 0.82 pitch. Align its tail with the flask reveal on all heats.
  const float Start=Motion.Duration()+1.35f-1.48f;
  if(Hidden&&(Skip||Motion.Reveal()>0)){
   if(auto* Audio=VTSound(this))Audio->Brew(false);
   VTPlay(this,EVTSound::Ready);
   if(Motion.Heat==1&&!Motion.FreeProbe)VTPlay(this,EVTSound::Residue);
  }else if(Before<Start&&Motion.Elapsed>=Start){
   if(auto* Audio=VTSound(this))Audio->Brew(true);
  }
  if(Skip||!Motion.Busy())Motion={};
  if(Skip){CancelAthanorInput();return;}
 }
 for(int32 I=0;I<5;++I){
  const bool Open=I==HoverCup&&LatchedCup!=I&&!AthanorDrag.Moving&&RunSession->Athanor().Draft.Cups[I]!=EVTReagent::Empty;
  LidOpen[I]=FMath::Clamp(LidOpen[I]+Dt*(Open?1.f/.19f:-1.f/.215f),0.f,1.f);
 }
 if(!FSlateApplication::Get().IsActive()){CancelAthanorInput();return;}
 if(InTreatment()){
  FeedbackPulse=FMath::Max(0.f,FeedbackPulse-Dt/.72f);
  if(TreatmentHelp.FeedbackId.IsValid()){
   TreatmentHelp.Hover=FVTBackButton::BlendHover(TreatmentHelp.Hover,AthanorHover==FVTTreatmentHelp::Close,Dt);
   if(Key(EKeys::Enter)||Key(EKeys::SpaceBar)){
    NavigateTable(AthanorHover==FVTTreatmentHelp::Journal?FVTTreatmentHelp::Journal:FVTTreatmentHelp::Close);
    return;
   }
  }else TreatmentHelp.Hover=FMath::FInterpConstantTo(TreatmentHelp.Hover,AthanorHover==FVTTreatmentHelp::Show?1.f:0.f,Dt,5.f);
  if(TreatmentHelp.Open&&(Key(EKeys::Escape)||Key(EKeys::BackSpace))){
   NavigateTable(FVTTreatmentHelp::Close);
   return;
  }
  if(TreatmentHelp.ViewingJournal&&(Key(EKeys::Left)||Key(EKeys::Right))){
   NavigateTable(Key(EKeys::Left)?FVTTreatmentHelp::Newer:FVTTreatmentHelp::Older);
   return;
  }
  if((AthanorHover==FVTTreatmentHelp::Show||AthanorHover==FVTTreatmentHelp::Journal)&&(Key(EKeys::Enter)||Key(EKeys::SpaceBar))){
   NavigateTable(AthanorHover);
   return;
  }
 }
 if(Key(EKeys::Escape)||Key(EKeys::BackSpace)){
  if(AthanorDrag.Armed()||FlaskInput.Active())CancelAthanorInput();
  else if(InTreatment()&&Key(EKeys::Escape)&&Placement.Active())Placement.CancelStep();
  else NavigateTable(Key(EKeys::Escape)?(InTreatment()?FAthanorFrame::SwitchButton:1):0);
  return;
 }
 FVector2D P;
 if(FlaskInput.Asking){
  if(Key(EKeys::Tab)||Key(EKeys::Left)||Key(EKeys::Right))FlaskInput.Focus=1-FlaskInput.Focus;
  if(Key(EKeys::Enter)||Key(EKeys::SpaceBar)){
   FlaskInput.Resolve(*RunSession,FlaskInput.Focus);
   Placement.Validate(RunSession->Athanor());return;
  }
 }
 if(!PC->GetMousePosition(P.X,P.Y)){
  if(FlaskInput.Asking)FlaskInput.Down=FlaskInput.Hot=INDEX_NONE;
  else CancelAthanorInput();
  return;
 }
 const bool Press=Key(EKeys::LeftMouseButton);
 const bool Release=PC->Released(EKeys::LeftMouseButton)||PC->WasInputKeyJustReleased(EKeys::LeftMouseButton);
 if((Placement.Down!=FVTTreatmentPlacement::ETarget::None||AthanorDrag.Armed()||(FlaskInput.Active()&&!FlaskInput.Asking))&&!Press&&!Release&&!PC->Held(EKeys::LeftMouseButton)&&!PC->IsInputKeyDown(EKeys::LeftMouseButton)){
  CancelAthanorInput();return;
 }
 AthanorPointer(P,Press,Release,Key(EKeys::RightMouseButton));

}

// Intercept Escape before the PIE stop shortcut, while moving an item or confirming removal.
class FVTAthanorEscape final : public IInputProcessor {
 TWeakObjectPtr<AVTWorkshopController> Owner;
public:
 explicit FVTAthanorEscape(AVTWorkshopController* PC):Owner(PC){}
 virtual void Tick(float,FSlateApplication&,TSharedRef<ICursor>)override{}
 virtual bool HandleMouseButtonDownEvent(FSlateApplication&,const FPointerEvent& Event)override{
  if(!Owner.IsValid()||Event.GetEffectingButton()!=EKeys::RightMouseButton)return false;
  auto* Eye=Cast<ALavkaEye>(Owner->GetPawn());
  if(!Eye||!Eye->IsInspecting()||!Owner->RootWidget||Owner->RootWidget->Journal.Open)return false;
  if(!Owner->RootWidget->GetCachedGeometry().IsUnderLocation(Event.GetScreenSpacePosition()))return false;
  Eye->ReturnItem();
  return true;
 }
 virtual bool HandleKeyDownEvent(FSlateApplication&,const FKeyEvent& Event)override{
  if(Event.GetKey()!=EKeys::Escape||!Owner.IsValid())return false;
  if(Owner->RootWidget&&Owner->RootWidget->GuideOpen){Owner->RootWidget->CloseGuide();return true;}
  if(Owner->RootWidget&&Owner->RootWidget->MainMenu&&Owner->RootWidget->MainMenu->SettingsOpen){
   Owner->RootWidget->MainMenu->LeaveSettings();return true;
  }
  if(Owner->RootWidget&&Owner->RootWidget->Journal.Open){
   if(!Event.IsRepeat())Owner->RootWidget->Journal.Back();
   return true;
  }
  if(Owner->RootWidget&&Owner->RootWidget->CancelOfferingDrag())return true;
  auto* Eye=Cast<ALavkaEye>(Owner->GetPawn());
  if(Eye&&Eye->IsInspecting()){Eye->ReturnItem();return true;}
  if(Eye&&Eye->AskingVine()){Eye->CancelVine();return true;}
  if(Eye&&Eye->TablePan.Busy())return true;
  if(Eye&&Eye->InTreatment()){
   if(!Event.IsRepeat()){
    if(Eye->FlaskInput.Active())Eye->CancelAthanorInput();
    else if(!Eye->TreatmentHelp.Open&&Eye->Placement.Active())Eye->Placement.CancelStep();
    else Eye->NavigateTable(Eye->TreatmentHelp.Open?FVTTreatmentHelp::Close:FAthanorFrame::SwitchButton);
   }
   return true;
  }
  if(!Eye||!Eye->InAthanor()||(!Eye->AthanorDrag.Armed()&&!Eye->FlaskInput.Active()))return false;
  Eye->CancelAthanorInput();
  return true;
 }
};

void AVTWorkshopController::WatchAthanorEscape(){
 if(!AthanorEscape&&FSlateApplication::IsInitialized()){
  AthanorEscape=MakeShared<FVTAthanorEscape>(this);
  FSlateApplication::Get().RegisterInputPreProcessor(AthanorEscape,0);
 }
}

void AVTWorkshopController::FlushPressedKeys(){
 if(auto* Eye=Cast<ALavkaEye>(GetPawn())){Eye->CancelVine();Eye->CancelAthanorInput();}
 Super::FlushPressedKeys();
}

int32 UVTWorkshopRoot::PaintAthanor(const FGeometry& G,FSlateWindowElementList& List,int32 Layer,const ALavkaEye* Eye)const{
 const FVector2f Extent(G.GetLocalSize());
 FAthanorFrame Frame(Extent.X,Extent.Y);
 if(Frame.Scale<=0)return Layer;
 const auto& MotionState=Eye->Motion;
 const float Spin=MotionState.Spin();
 const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
 FSlateDrawElement::MakeBox(List,++Layer,G.ToPaintGeometry(),White,ESlateDrawEffect::None,FLinearColor(.009f,.006f,.005f));
 static const auto Font=MakeShared<FCompositeFont>(NAME_None,FPaths::ProjectContentDir()/TEXT("VT/UI/Fonts/FF_VT_CormorantGaramond_SemiBold.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
 const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
 auto Geo=[&](FVector2f Center,FVector2f Size){
  return G.ToPaintGeometry(Size,FSlateLayoutTransform(Frame.Scale,Frame.Origin+(Center-Size*.5f)*Frame.Scale));
 };
 auto Label=[&](FVector2f Center,const FString& Str,int32 Pt,FLinearColor Tint){
  const FSlateFontInfo Face(Font,Pt);
  const FVector2f Size(Measure->Measure(Str,Face));
  FSlateDrawElement::MakeText(List,++Layer,Geo(Center,Size),Str,Face,ESlateDrawEffect::None,Tint);
 };
 const FLinearColor Cream(1,.79f,.51f),Copper(.72f,.33f,.12f);
 const auto FixedOrigin=Frame.Origin;
 const float TableOffset=Eye->TablePan.Offset(Eye->InTreatment());
 List.PushClip(FSlateClippingZone(Geo({960,540},{1920,1080})));
 Frame.Origin.X+=TableOffset*Frame.Scale;
 auto DrawPortrait=[&](){
  Frame.Origin=FixedOrigin;
  const float Light=Eye->AthanorHover==0?1.38f:1.f;
  const FLinearColor PortraitTint(Light,Light,Light);
  const FVector2f Lift(0,Eye->AthanorHover==0?-3.f:0.f);
  if(TablePatientLink.GetResourceObject())
   FSlateDrawElement::MakeBox(List,++Layer,Geo(FVector2f(175,80)+Lift,{334,150}),&TablePatientLink,ESlateDrawEffect::None,PortraitTint);
  else Label({232,78},TEXT("К пациенту"),26,Cream);
  if(Eye->AthanorPortrait.GetResourceObject())
   FSlateDrawElement::MakeBox(List,++Layer,Geo(FVector2f(82,78)+Lift,{90,90}),&Eye->AthanorPortrait,ESlateDrawEffect::None,PortraitTint);

 };
 auto DrawSwitch=[&](bool Treatment){
  const bool Hot=Eye->AthanorHover==Frame.SwitchButton;
  const int32 Index=(Treatment?2:0)+(Hot?1:0);
  const auto Pos=Frame.SwitchCenter(false); // The rail travels with the desk.
  if(TableNavButtons.IsValidIndex(Index)&&TableNavButtons[Index].GetResourceObject())
   FSlateDrawElement::MakeBox(List,++Layer,Geo(Pos,Frame.SwitchSize()),&TableNavButtons[Index],ESlateDrawEffect::None,FLinearColor::White);
  else Label(Pos,Treatment?TEXT("К Атанору"):TEXT("К лечению"),29,Hot?FLinearColor::White:Cream);
 };
 // The two boards overlap by 290 design pixels. Blend their wood under the rail.
 if(TreatmentDesk.GetResourceObject()){
  // The engraved circle is baked into the wood. Stretch only the plain left strip.
  constexpr float Cut=480.f,Shift=FVTTreatmentLayout::Shift*(4.f/3.f);
  auto Wood=[&](float X,float Width,float U0,float U1){
   FSlateBrush Part=TreatmentDesk;
   Part.SetUVRegion(FBox2f({U0,0.f},{U1,1.f}));
   FSlateDrawElement::MakeBox(List,++Layer,Geo({X+Width*.5f-FVTTablePan::Width,540},{Width,1080}),&Part,ESlateDrawEffect::None,FLinearColor::White);
  };
  Wood(0,Cut+Shift,0,Cut/1920.f);
  Wood(Cut+Shift,1920-Cut-Shift,Cut/1920.f,1.f-Shift/1920.f);
 }
 if(TableOffset>0){
  const FVector2f TreatmentOrigin=Frame.Origin-FVector2f(FVTTablePan::Width*Frame.Scale,0);
  // Reuse the bound edge from the Athanor. Reverse U and feather only the surrounding wood.
  if(AthanorDesk.GetResourceObject()){
   TArray<FSlateVertex> Vertices;
   TArray<SlateIndex> Indices;
   for(float Y:{300.f,327.f,926.f,953.f}){
    for(float X:{0.f,172.f,207.f}){
     const auto Pos=TreatmentOrigin+FVector2f(X,Y-FVTBookSpine::Lift)*Frame.Scale;
     const uint8 Alpha=(Y==300.f||Y==953.f||X==207.f)?0:255;
     const int32 I=Vertices.Num();
     Vertices.Add(FSlateVertex::Make(G.GetAccumulatedRenderTransform(),Pos,FVector2f(1-X/1920.f,Y/1080.f),FColor(255,255,255,Alpha)));
     if(I>=3&&I%3)for(int32 Delta:{4,3,1,1,3,0})Indices.Add(I-Delta);
    }
   }
   const auto Handle=FSlateApplication::Get().GetRenderer()->GetResourceHandle(AthanorDesk,{1920,1080},Frame.Scale);
   FSlateDrawElement::MakeCustomVerts(List,++Layer,Handle,Vertices,Indices,nullptr,0,0);
  }
  FVTTreatmentDecor::PaintFigure(G,List,Layer,TreatmentFigure,TreatmentOrigin,Frame.Scale,Eye->Inspection,FVTInspectionSelection::Index(Eye->AthanorHover),Eye->Placement.Destination);
  PaintTreatmentPanels(G,List,Layer,*Eye,TreatmentOrigin,Frame.Scale);
 }
 if(TableEdge.GetResourceObject()){
  TArray<FSlateVertex> V;
  for(float X:{0.f,260.f,352.f})for(float Y:{0.f,1080.f}){
   const auto P=Frame.Origin+FVector2f(X,Y)*Frame.Scale;
   V.Add(FSlateVertex::Make(G.GetAccumulatedRenderTransform(),P,FVector2f(X/352.f,Y/1080.f),FColor(255,255,255,X==0?0:255)));
  }
  const TArray<SlateIndex> Triangles={0,2,1,1,2,3,2,4,3,3,4,5};
  const auto Handle=FSlateApplication::Get().GetRenderer()->GetResourceHandle(TableEdge,{352,1080},Frame.Scale);
  FSlateDrawElement::MakeCustomVerts(List,++Layer,Handle,V,Triangles,nullptr,0,0);
 }
 if(AthanorDesk.GetResourceObject()&&TableOffset<FVTTablePan::Width){
  // Exclude the obsolete portrait and shelf baked into the original board.
  FSlateBrush Board=AthanorDesk;
  Board.SetUVRegion(FBox2f({352.f/1920.f,0.f},{1.f,1.f}));
  FSlateDrawElement::MakeBox(List,++Layer,Geo({1136,540},{1568,1080}),&Board,ESlateDrawEffect::None,FLinearColor::White);
  if(const auto* Session=Eye->AthanorSession()){
   const bool PendingResidue=MotionState.OnWheel()&&MotionState.Heat==1&&!MotionState.FreeProbe;
   const int32 Count=Session->GetResidue()-(PendingResidue?1:0);
   const auto& BowlBrush=Count>0?BowlFull:BowlEmpty;
   if(BowlBrush.GetResourceObject()){
    const auto Bowl=Frame.Bowl();
    const float Alpha=Eye->BowlAlpha();
    const float Light=FMath::Lerp(.83f,1.28f,Alpha);
    List.PushClip(FSlateClippingZone(Geo({960,540},{1920,1080})));
    FSlateDrawElement::MakeBox(List,++Layer,Geo(Bowl.Center,{Bowl.Diameter,Bowl.Diameter}),&BowlBrush,ESlateDrawEffect::None,FLinearColor(Light,Light,Light));
    List.PopClip();
    if(Alpha>0){
     static const FSlateRoundedBoxBrush CountPanel(FLinearColor::White,9.f,FLinearColor(.49f,.25f,.095f),1.6f);
     const FString Text=FString::Printf(TEXT("Остатки: %d"),Count);
     const float Width=Measure->Measure(Text,FSlateFontInfo(Font,22)).X+54.f;
     const FVector2f Mid(1662.f-Width*.5f,1005.f);
     FSlateDrawElement::MakeBox(List,++Layer,Geo(Mid,{Width,70}),&CountPanel,ESlateDrawEffect::None,FLinearColor(.018f,.011f,.012f,Alpha));
     Label(Mid,Text,22,FLinearColor(1,.73f,.37f,Alpha));
    }
   }
   for(int32 I=0;I<AthanorVessels.Num();++I){
    const auto R=VTReagentRows[I].Reagent;
    if(!Session->IsReagentUnlocked(R))continue;
    if(AthanorTags[I].GetResourceObject())
     FSlateDrawElement::MakeBox(List,++Layer,Geo(Frame.TagCenter(I),{256,112}),&AthanorTags[I],ESlateDrawEffect::None,FLinearColor::White);
    if(MotionState.OnWheel()&&(Session->Athanor().Flasks[0].Recipe.MixtureMask()&static_cast<uint8>(R)))continue;
    if(!(I==Eye->AthanorDrag.Row&&Eye->AthanorDrag.Moving)&&Session->IsOnRack(R)&&AthanorVessels[I].GetResourceObject())
     FSlateDrawElement::MakeBox(List,++Layer,Geo(Frame.RackCenter(I),{118,118}),&AthanorVessels[I],ESlateDrawEffect::None,FLinearColor::White);
   }
  }
  const int32 Pressed=MotionState.OnWheel()?MotionState.Heat-1:Eye->HeldHeatIndex();
  const auto& Panel=AthanorPressed.IsValidIndex(Pressed)?AthanorPressed[Pressed]:AthanorHeat;
  if(Panel.GetResourceObject())
   FSlateDrawElement::MakeBox(List,++Layer,Geo(Frame.PanelCenter(),Frame.PanelSize()),&Panel,ESlateDrawEffect::None,FLinearColor::White);
  if(Eye->AthanorHover>=ALavkaEye::FirstHeatButton&&Pressed==INDEX_NONE){
   const auto Button=Frame.HeatKey(Eye->AthanorHover-ALavkaEye::FirstHeatButton);
   static const FSlateRoundedBoxBrush Glow(FLinearColor::White,56.f,FLinearColor(1,.53f,.12f,.62f),2.f);
   FSlateDrawElement::MakeBox(List,++Layer,Geo(Button.Center,{112,112}),&Glow,ESlateDrawEffect::None,FLinearColor(1,.42f,.08f,.13f));
  }
  if(AthanorWheel.GetResourceObject())
   FSlateDrawElement::MakeRotatedBox(List,++Layer,Geo(Frame.Core()+MotionState.Rotate(Frame.WheelCenter()-Frame.Core()),{Frame.WheelSize,Frame.WheelSize}),&AthanorWheel,ESlateDrawEffect::None,Spin);
 }
 const auto Rail=Frame.Storage(1).Center;
 if(TableShelf.GetResourceObject()){
  const FVector2f Size(280,616);
  FSlateDrawElement::MakeBox(List,++Layer,Geo(Rail+FVector2f(0,14),Size),&TableShelf,ESlateDrawEffect::None,FLinearColor(0,0,0,.5f));
  FSlateDrawElement::MakeBox(List,++Layer,Geo(Rail+FVector2f(0,6),Size),&TableShelf,ESlateDrawEffect::None,FLinearColor::White);
 }
 Label({Rail.X,317},TEXT("Готовые составы"),17,Cream);
 for(float Side:{-1.f,1.f})
  FSlateDrawElement::MakeBox(List,++Layer,Geo({Rail.X+Side*49,340},{80,1}),White,ESlateDrawEffect::None,Copper);
 FSlateDrawElement::MakeRotatedBox(List,++Layer,Geo({Rail.X,340},{6,6}),White,ESlateDrawEffect::None,PI*.25f,TOptional<FVector2f>(),FSlateDrawElement::RelativeToElement,Cream);
 if(!Eye->TablePan.Busy()){
  if(Eye->InTreatment())DrawSwitch(true);
  else{
   if(const auto* Session=Eye->AthanorSession();Session&&Session->CanOpenTreatment()&&!MotionState.Busy())DrawSwitch(false);
  }
 }
 if(const auto* Session=Eye->AthanorSession();Session){
  const auto& Input=Eye->FlaskInput;
  const auto& Table=Session->Athanor();
  auto DrawFlask=[&](int32 SlotIndex,FVector2f Pos,float Size,FLinearColor Tint){
   const int32 Index=Table.Flasks[SlotIndex].Heat-1;
   if(!AthanorCompounds.IsValidIndex(Index))return;
   FSlateDrawElement::MakeBox(List,++Layer,Geo(Pos,{Size,Size}),&AthanorCompounds[Index],ESlateDrawEffect::None,Tint);
  };
  static const FSlateRoundedBoxBrush PanelBrush(FLinearColor(.018f,.011f,.012f,.985f),9.f,FLinearColor(.49f,.25f,.095f),1.6f);
  auto DrawDiscard=[&](){
   if(!Input.Asking)return;
   auto Box=[&](FVector2f Pos,FVector2f Size,const FSlateBrush& Brush){
    FSlateDrawElement::MakeBox(List,++Layer,Geo(Pos,Size),&Brush,ESlateDrawEffect::None,Brush.TintColor.GetSpecifiedColor());
   };
    FSlateDrawElement::MakeBox(List,++Layer,G.ToPaintGeometry(),White,ESlateDrawEffect::None,FLinearColor(.003f,.002f,.003f,.65f));
    Box({960,540},{684,234},PanelBrush);
    Label({960,485},TEXT("Вы хотите удалить готовый состав?"),26,Cream);
    VTConfirmButtons(List,Layer,Geo,[&](int32 I){return Input.Button(I);},Input.Hot==INDEX_NONE?Input.Focus:Input.Hot);
  };
  auto DrawFlaskHint=[&](bool OnRight){
   if(Input.Hover==INDEX_NONE||Eye->TablePan.Busy()||Eye->TreatmentHelp.Open)return;
   const auto& Flask=Table.Flasks[Input.Hover];
   const auto Slot=Input.Socket(Input.Hover);
   const uint8 Mask=Flask.Recipe.MixtureMask();
   TArray<FString> Lines;
   FString Line;
   const FSlateFontInfo Face(Font,19);
   for(int32 I=0;I<5;++I){
    if(!(Mask&static_cast<uint8>(VTReagentRows[I].Reagent)))continue;
    const FString Next=Line.IsEmpty()?FString(VTReagentRows[I].DisplayName):Line+TEXT(" · ")+VTReagentRows[I].DisplayName;
    if(Measure->Measure(Next,Face).X>336){Lines.Add(Line);Line=VTReagentRows[I].DisplayName;}
    else Line=Next;
   }
   Lines.Add(Line);
   const float Height=112.f+34.f*(Lines.Num()-1);
   const FVector2f Mid=Slot.Center+FVector2f((Slot.Diameter*.5f+213.f)*(OnRight?-1.f:1.f),0);
   FSlateDrawElement::MakeBox(List,++Layer,Geo(Mid,{392,Height}),&PanelBrush,ESlateDrawEffect::None,PanelBrush.TintColor.GetSpecifiedColor());
   const auto Top=Mid-FVector2f(0,Height*.5f);
   Label(Top+FVector2f(0,30),FString::Printf(TEXT("Состав · Огонь %s"),VTHeatNames[Flask.Heat-1]),20,FLinearColor(1,.57f,.23f));
   FSlateDrawElement::MakeBox(List,++Layer,Geo(Top+FVector2f(0,55),{326,1}),White,ESlateDrawEffect::None,Copper);
   for(int32 I=0;I<Lines.Num();++I)Label(Top+FVector2f(0,80+34*I),Lines[I],19,Cream);
  };
  auto Highlight=[&](FAthanorFrame::FSocket Socket,bool Hot){
    TArray<FVector2f> Ring;
    Ring.Reserve(65);
    const float Radius=Socket.Diameter*.5f;
    for(int32 J=0;J<=64;++J){
     const float Angle=J*(2.f*PI/64.f);
     Ring.Add(FVector2f(1+FMath::Cos(Angle),1+FMath::Sin(Angle))*Radius);
    }
    const auto Shape=Geo(Socket.Center,{Socket.Diameter,Socket.Diameter});
    auto Stroke=[&](float Width,FLinearColor Tint){
     FSlateDrawElement::MakeLines(List,++Layer,Shape,Ring,ESlateDrawEffect::None,Tint,true,Width);
    };
    Stroke(Hot?22.f:15.f,FLinearColor(1,.32f,.045f,Hot?.19f:.09f));
    Stroke(Hot?10.f:7.f,FLinearColor(1,.44f,.09f,Hot?.42f:.21f));
    Stroke(Hot?3.5f:2.f,Hot?FLinearColor(1,.85f,.47f):FLinearColor(1,.55f,.19f,.8f));
  };
  const bool AtTreatment=TableOffset>=FVTTablePan::Width;
  const auto& Placement=Eye->Placement;
  const bool HasPlacement=AtTreatment&&Placement.Matches(Table);
  for(int32 I=AtTreatment?1:0;I<=FVTAthanorState::LastRackSlot;++I){
   if(HasPlacement&&Placement.Slot==I)continue;
   if(!Table.Flasks[I].Filled()||(Input.Moving&&Input.Source==I))continue;
   const auto Slot=Input.Socket(I);
   const float Alpha=I==0?MotionState.Reveal():1.f;
   if(Alpha>0)DrawFlask(I,Slot.Center,Slot.Diameter*(.65f+.35f*Alpha),FLinearColor(1,1,1,Alpha));
  }
  if(AtTreatment){
   if(HasPlacement){
    using Target=FVTTreatmentPlacement::ETarget;
    const FVector2f Shift(FVTTablePan::Width,0);
    const bool Found=Eye->Inspection.ShowsSocket();
    const auto Hot=Placement.Hit(Found);
    // Stroke only. A tinted rounded box filled the sockets and obscured their contents.
    auto Outline=[&](FAthanorFrame::FSocket S,bool Over){
     S.Center-=Shift;
     S.Diameter+=6.f;
     Highlight(S,Over);
    };
    if(!Placement.Placed()&&!Input.Moving){
     Highlight(Input.Socket(Placement.Slot),false);
    }
    for(auto T:{Target::Condition,Target::Mizva}){
     if(T==Target::Condition&&!Found)continue;
     if(!Input.Moving&&(!Placement.Placed()||Hot==T))Outline(Placement.Socket(T),Hot==T);
    }
    if(!Input.Moving||Input.Source!=Placement.Slot){
     const auto Visible=TreatmentFlaskPosition(Placement,Input,Placement.Slot);
     DrawFlask(Placement.Slot,Visible.Center,Visible.Diameter,FLinearColor::White);
    }
   }
   if(Input.Moving){
    for(int32 I=1;I<=FVTAthanorState::LastRackSlot;++I)
     if(I==Input.Source||!Table.Flasks[I].Filled())Highlight(Input.Socket(I),Input.Target==I);
    using Target=FVTTreatmentPlacement::ETarget;
    const bool Found=Eye->Inspection.ShowsSocket();
    for(auto T:{Target::Condition,Target::Mizva}){
     if(T==Target::Condition&&!Found)continue;
     auto Well=Placement.Socket(T);
     Well.Center.X-=FVTTablePan::Width;
     Highlight(Well,Placement.Hit(Found)==T);
    }
    const auto Ghost=TreatmentFlaskPosition(Placement,Input,Input.Source);
    DrawFlask(Input.Source,Ghost.Center,Ghost.Diameter,FLinearColor::White);
   }
   DrawFlaskHint(true);
   DrawPortrait();
   DrawDiscard();
   List.PopClip();
   return Layer;
  }
  const auto& Recipe=MotionState.OnWheel()?Table.Flasks[0].Recipe:Table.Draft;
  const auto& Drag=Eye->AthanorDrag;
  auto Vessel=[&](int32 Row,FVector2f CenterPos,float D){
   FSlateDrawElement::MakeBox(List,++Layer,Geo(CenterPos,{D,D}),&AthanorVessels[Row],ESlateDrawEffect::None,FLinearColor::White);
  };
  for(int32 I=0;I<5;++I){
   const int32 Row=FVTAthanorDrag::RowOf(Recipe.Cups[I]);
   if(!AthanorVessels.IsValidIndex(Row)||!AthanorVessels[Row].GetResourceObject()||(Drag.Moving&&Drag.Source==I))continue;
   auto Cup=Frame.Cup(I);
   Cup.Center=Frame.Core()+MotionState.Rotate(Cup.Center-Frame.Core());
   if(MotionState.Return()>0)continue;
   FSlateDrawElement::MakeRotatedBox(List,++Layer,Geo(Cup.Center,{Cup.Diameter,Cup.Diameter}),&AthanorVessels[Row],ESlateDrawEffect::None,Spin);
   if(!AthanorLid.GetResourceObject())continue;
   // Clip each sliding half to the round cup by sampling a circular segment.
   const float T=MotionState.Busy()?MotionState.Open():Eye->LidOpen[I];
   const float Shift=53.f*T*T*(3.f-2.f*T);
   const float Radius=Cup.Diameter*.5f;
   const float Arc=FMath::Acos(Shift/Radius);
   const float Angle=Spin+I*(2.f*PI/5.f);
   const FVector2f Axis(FMath::Cos(Angle),FMath::Sin(Angle)),Side(-Axis.Y,Axis.X);
   TArray<FSlateVertex> Vertices;
   TArray<SlateIndex> Indices;
   Vertices.Reserve(66);Indices.Reserve(186);
   for(float Sign:{-1.f,1.f}){
    const int32 Base=Vertices.Num();
    for(int32 J=0;J<=32;++J){
     const float A=Arc*(J/16.f-1.f);
     const float X=Sign*Radius*FMath::Cos(A),Y=Radius*FMath::Sin(A);
     const FVector2f Pos=Frame.Origin+(Cup.Center+Axis*X+Side*Y)*Frame.Scale;
     const FVector2f UV(.5f+(X-Sign*Shift)/156.f,.5f+Y/156.f);
     Vertices.Add(FSlateVertex::Make(G.GetAccumulatedRenderTransform(),Pos,UV,FColor::White));
     if(J>=2){Indices.Add(Base);Indices.Add(Base+J-1);Indices.Add(Base+J);}
    }
   }
   const auto Handle=FSlateApplication::Get().GetRenderer()->GetResourceHandle(AthanorLid,{156,156},Frame.Scale);
   FSlateDrawElement::MakeCustomVerts(List,++Layer,Handle,Vertices,Indices,nullptr,0,0);
  }
  VTAthanorEffects::Paint(MotionState,Frame,G,List,Layer,GraceMist,*White);
  if(MotionState.OnWheel()&&MotionState.Return()>0){
   const float Amount=MotionState.Return();
   for(int32 I=0;I<5;++I){
    const int32 Row=FVTAthanorDrag::RowOf(Recipe.Cups[I]);
    if(Row!=INDEX_NONE)Vessel(Row,Frame.Cup(I).Center*(1.f-Amount)+Frame.RackCenter(Row)*Amount,132.f-14.f*Amount);
   }
  }
  if(Input.Moving){
   for(int32 I=1;I<=FVTAthanorState::LastRackSlot;++I)
    if(!Table.Flasks[I].Filled())Highlight(Input.Socket(I),Input.Target==I);
   DrawFlask(Input.Source,Input.Cursor+FVector2f(0,8),141,FLinearColor(0,0,0,.62f));
   DrawFlask(Input.Source,Input.Cursor,137,FLinearColor::White);
  }
  if(Drag.Moving&&AthanorVessels.IsValidIndex(Drag.Row)&&AthanorVessels[Drag.Row].GetResourceObject()){
   for(int32 I=0;I<=FVTAthanorDrag::Rack;++I){
    if(!Drag.Available(*Session,I))continue;
    Highlight(Drag.Socket(I),Drag.Target==I);
   }
   FSlateDrawElement::MakeBox(List,++Layer,Geo(Drag.Cursor+FVector2f(0,8),{141,141}),&AthanorVessels[Drag.Row],ESlateDrawEffect::None,FLinearColor(0,0,0,.62f));
   Vessel(Drag.Row,Drag.Cursor,137.f);
  }
  if(!MotionState.Busy()&&!Input.Active()&&!Drag.Armed()&&Session->GetFreeProbeCount()>0){
   const auto Mid=Frame.CouponCenter();
   const bool Active=Eye->SelectedProbe.IsValid(),Hot=Eye->AthanorHover==ALavkaEye::CouponButton;
   static const FSlateRoundedBoxBrush Toggle(FLinearColor::White,9.f,FLinearColor(.62f,.31f,.10f),1.6f);
   auto Tile=[&](FVector2f Pos,FVector2f Size,FLinearColor Color){
    FSlateDrawElement::MakeBox(List,++Layer,Geo(Pos,Size),&Toggle,ESlateDrawEffect::None,Color);
   };
   Tile(Mid,Frame.CouponSize(),Hot?FLinearColor(.16f,.068f,.026f):FLinearColor(.028f,.014f,.012f));
   Tile(Mid-FVector2f(150,0),{26,26},Active?Cream:FLinearColor(.012f,.008f,.006f));
   Label(Mid+FVector2f(18,0),Active?TEXT("Огонь I бесплатно"):TEXT("Использовать купон"),21,Cream);
  }
  if(Eye->ProbeHovered){
   const FString Text=FString::Printf(TEXT("Бесплатных малых проб: %d"),Session->GetFreeProbeCount());
   const float Width=Measure->Measure(Text,FSlateFontInfo(Font,22)).X+54.f;
   const FVector2f Mid=Frame.HeatKey(0).Center-FVector2f(0,122);
   static const FSlateRoundedBoxBrush Hint(FLinearColor::White,9.f,FLinearColor(.49f,.25f,.095f),1.6f);
   FSlateDrawElement::MakeBox(List,++Layer,Geo(Mid,{Width,70}),&Hint,ESlateDrawEffect::None,FLinearColor(.018f,.011f,.012f,.985f));
   Label(Mid,Text,22,FLinearColor(1,.73f,.37f));
  }
  if(Input.Asking){
   DrawPortrait();
   DrawDiscard();
   List.PopClip();
   return Layer;
  }
  if(Input.Hover!=INDEX_NONE)DrawFlaskHint(false);

 }
 DrawPortrait();
 List.PopClip();
 return Layer;
}

void UVTWorkshopRoot::PaintTreatmentHelp(const FGeometry& G,FSlateWindowElementList& List,int32& Layer,const ALavkaEye& Eye)const{
 const FAthanorFrame Frame(G.GetLocalSize().X,G.GetLocalSize().Y);
 if(Frame.Scale<=0)return;
 const auto& Help=Eye.TreatmentHelp;
 const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
 static const auto Title=MakeShared<FCompositeFont>(NAME_None,FPaths::ProjectContentDir()/TEXT("VT/UI/Fonts/FF_VT_CormorantGaramond_SemiBold.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
 static const auto Body=MakeShared<FCompositeFont>(NAME_None,FPaths::ProjectContentDir()/TEXT("VT/UI/Fonts/FF_VT_PTSerif_Regular.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
 const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
 auto Geo=[&](FVector2f Center,FVector2f Size){
  return G.ToPaintGeometry(Size,FSlateLayoutTransform(Frame.Scale,Frame.Origin+(Center-Size*.5f)*Frame.Scale));
 };
 auto Text=[&](FVector2f Pos,const TCHAR* Str,int32 Pt,FLinearColor Color,float Limit,bool Paragraph=false){
  const FSlateFontInfo Face(Paragraph?Body:Title,Pt);
  const FVector2f Size(Measure->Measure(FString(Str),Face));
  const float Fit=FMath::Min(1.f,Limit/FMath::Max(1.f,Size.X));
  const FVector2f Corner=Frame.Origin+(Pos-Size*(Fit*.5f))*Frame.Scale;
  const auto Layout=G.ToPaintGeometry(Size,FSlateLayoutTransform(Frame.Scale*Fit,Corner));
  FSlateDrawElement::MakeText(List,++Layer,Layout,FString(Str),Face,ESlateDrawEffect::None,Color);
 };
 const FLinearColor Cream=FLinearColor::FromSRGBColor(FColor(248,230,200));
 const FLinearColor Copper=FLinearColor::FromSRGBColor(FColor(237,196,134));
 const float RulesHover=Help.Open?0.f:Help.Hover;
 const float Alpha=.7f+.3f*RulesHover,Light=1.f+.15f*RulesHover;
 if(TreatmentRulesButton.GetResourceObject())
  FSlateDrawElement::MakeBox(List,++Layer,Geo(Help.Center(),Help.Size()),&TreatmentRulesButton,ESlateDrawEffect::None,FLinearColor(Light,Light,Light,Alpha));
 Text({398.67f,76},TEXT("?"),24,Copper.CopyWithNewOpacity(Alpha),30);
 Text({552,76},TEXT("Правила лечения"),21,Cream.CopyWithNewOpacity(Alpha),212);
 if(!Help.Open)return;
 FSlateDrawElement::MakeBox(List,++Layer,G.ToPaintGeometry(),White,ESlateDrawEffect::None,FLinearColor(0,0,0,.68f));
 const auto Panel=Geo({960,540},{1050,1008});
 FSlateDrawElement::MakeBox(List,++Layer,Panel,TreatmentRecord.GetResourceObject()?&TreatmentRecord:White,ESlateDrawEffect::None,
  TreatmentRecord.GetResourceObject()?FLinearColor::White:FLinearColor(.01f,.015f,.02f));
 auto IngredientsFor=[](const FVTExperimentRecord& Entry){
  const uint8 Mask=Entry.Mixture.Recipe.MixtureMask();
  TArray<FString> Ingredients;
  for(int32 J=0;J<UE_ARRAY_COUNT(VTReagentRows);++J)
   if(Mask&static_cast<uint8>(VTReagentRows[J].Reagent))Ingredients.Emplace(VTReagentRows[J].DisplayName);
  return FString::Join(Ingredients,TEXT(" + "));
 };
 auto Reaction=[&](const FString& Str,float Y,int32 Pt,float Width){
  TArray<FString> Words,Lines;
  Str.ParseIntoArrayWS(Words);
  const FSlateFontInfo Face(Body,Pt);
  FString Line;
  for(const FString& Word:Words){
   const FString Next=Line.IsEmpty()?Word:Line+TEXT(" ")+Word;
   if(!Line.IsEmpty()&&Measure->Measure(Next,Face).X>Width){Lines.Add(Line);Line=Word;}
   else Line=Next;
  }
  if(!Line.IsEmpty())Lines.Add(Line);
  const float Step=Pt*1.72f;
  for(int32 I=0;I<Lines.Num();++I)Text({960,Y+(I-(Lines.Num()-1)*.5f)*Step},*Lines[I],Pt,Cream,Width,true);
 };
 if(Help.FeedbackId.IsValid()){
  const auto* Session=Eye.AthanorSession();
  const auto* Patient=Session?Session->CurrentTreatment():nullptr;
  const auto* Visit=Session?Session->Visits().Current():nullptr;
  if(!Visit||!Patient||Patient->Experiments.IsEmpty())return;
  const auto& Entry=Patient->Experiments.Last();
  if(Entry.RequestId!=Help.FeedbackId)return;
  const bool Probe=Entry.Forecast.IsSet();
  const auto& Mix=Entry.Mixture;
  Text({960,151},Probe?TEXT("МАЛАЯ ПРОБА"):TEXT("РЕЗУЛЬТАТ ЛЕЧЕНИЯ"),18,Copper,630,true);
  Text({960,224},*FString::Printf(TEXT("%s   ·   %s"),UTF8_TO_TCHAR(Visit->Name),*Entry.TargetLabel()),34,Cream,775);
  Text({960,292},*FString::Printf(TEXT("%s    ·    Огонь %s"),*IngredientsFor(Entry),VTHeatNames[Mix.Heat-1]),21,Copper,810,true);
  for(float Y:{351.f,610.f})FSlateDrawElement::MakeBox(List,++Layer,Geo({960,Y},{800,1}),White,ESlateDrawEffect::None,Copper.CopyWithNewOpacity(.55f));
  Text({960,Probe?476.f:410.f},*Entry.OutcomeLabel(),Probe?48:36,Cream,810);
  if(!Probe)Reaction(Entry.Reaction,518,21,795);
  const int32 Delta=Entry.MizvaAfter-Entry.MizvaBefore;
  const FString ChangeText=Delta?FString::Printf(TEXT("Мизва %d → %d  (%+d)   ·   %s"),Entry.MizvaBefore,Entry.MizvaAfter,Delta,
    Delta>0?TEXT("повысилась"):TEXT("снизилась")):FString::Printf(TEXT("Мизва %d   ·   без изменений"),Entry.MizvaAfter);
  Text({960,668},*ChangeText,23,Cream,810,true);
  Text({960,732},*FString::Printf(TEXT("Применение    ·    Благодать %+d    ·    Остатки 0"),Entry.GraceAfter-Entry.GraceBefore),18,Copper,800,true);
  if(Probe)Text({960,776},Mix.bFreeProbe?TEXT("Нагрев по купону    ·    Благодать 0    ·    Остатки 0"):TEXT("Нагрев    ·    Благодать +1    ·    Остатки +1"),16,Cream,790,true);
  if(Help.FinalReaction)
   Text(Help.Review(),TEXT("Наблюдения"),23,Eye.AthanorHover==Help.Journal?Cream:Copper,270);
  TreatmentContinue.PaintContinue(List,Layer,Geo(Help.Proceed(),Help.ProceedSize()),1.f,Help.Hover);
  return;
 }
 Text({960,106},Help.ViewingJournal?TEXT("Ж У Р Н А Л   А Л Х И М И К А"):TEXT("П А М Я Т К А   А Л Х И М И К А"),15,Copper,500);
 Text({960,154},Help.ViewingJournal?TEXT("Наблюдения"):TEXT("Правила лечения"),36,Cream,650);
 const bool Hot=Eye.AthanorHover==Help.Close;
 VTConfirmControl(List,Layer,Geo,Help.Dismiss(),false,Hot,52.f);
 if(Help.ViewingJournal){
  const auto* Session=Eye.AthanorSession();
  const auto* Patient=Session?Session->CurrentTreatment():nullptr;
  const int32 Count=Patient?Patient->Experiments.Num():0;
  if(!Count){
   Text({960,500},TEXT("Опыта ещё не было"),31,Cream,810);
   Text({960,556},TEXT("Здесь появятся записи после применения состава."),19,Copper,810,true);
  }
  for(int32 Row=0;Row<Help.PageSize;++Row){
   const int32 I=Count-1-Help.Page*Help.PageSize-Row;
   if(I<0)break;
   const auto& Entry=Patient->Experiments[I];
   const FString Target=Entry.TargetLabel();
   const TCHAR* Heat=Entry.Mixture.Heat==1?TEXT("I · Малая проба"):Entry.Mixture.Heat==2?TEXT("II · Обычное воздействие"):TEXT("III · Глубокое воздействие");
   const float Y=222+167.f*Row;
   FSlateDrawElement::MakeBox(List,++Layer,Geo({960,Y-34},{850,1}),White,ESlateDrawEffect::None,Copper.CopyWithNewOpacity(.43f));
   Text({960,Y},*FString::Printf(TEXT("Опыт %d    ·    %s"),I+1,Heat),22,Copper,820);
   Text({960,Y+32},*IngredientsFor(Entry),20,Cream,820);
   Text({960,Y+63},*FString::Printf(TEXT("%s    ·    %s    ·    %s"),*Target,*Entry.OutcomeLabel(),*Entry.MizvaLabel()),16,Copper,820,true);
   if(!Entry.Forecast.IsSet())Reaction(Entry.Reaction,Y+105,14,840);
  }
  const int32 Last=Help.LastPage(Count);
  if(Last){
   Text({960,914},*FString::Printf(TEXT("%d / %d"),Help.Page+1,Last+1),20,Cream,160,true);
   for(int32 Action:{Help.Newer,Help.Older}){
    if(Action==Help.Newer?Help.Page==0:Help.Page==Last)continue;
    Text(Help.Turn(Action),Action==Help.Newer?TEXT("← Новее"):TEXT("Ранее →"),23,Eye.AthanorHover==Action?Cream:Copper,203);
   }
  }
  Text({960,981},TEXT("Esc   ·   Закрыть"),17,Copper,380);
  return;
 }
 struct FRule {const TCHAR* Heading;const TCHAR* First;const TCHAR* Second;};
 static const FRule Rules[]={
  {TEXT("01   ·   Осмотр"),TEXT("Выберите область и осмотрите точку на гомункуле."),
   TEXT("Заключение появится в листе осмотра. У нарушения откроется гнездо.")},
  {TEXT("02   ·   Применение"),TEXT("Перенесите колбу в гнездо и нажмите «Применить». Для переноса"),
   TEXT("ртутью выберите другую точку той же области. У Мизвы своё гнездо.")},
  {TEXT("03   ·   Атанор"),TEXT("Разложите вещества по чашам и выберите огонь. Перенесите состав"),
   TEXT("из центра на стойку слева. При лечении она окажется справа.")},
  {TEXT("04   ·   Глубина воздействия"),TEXT("I — малая проба. Пациент не изменится, колба израсходуется."),
   TEXT("II — обычное воздействие. III — глубокое. Проба не предсказывает избыток глубины.")},
  {TEXT("05   ·   Благодать и Мизва"),TEXT("Нагрев даёт +1, +2 или +3 Благодати. При 15 сразу наступает Отрешение."),
   TEXT("Полный успех на II или III снижает её на 1. При Мизве 0 пациент погибает.")},
  {TEXT("06   ·   Пробы и хранение"),TEXT("Проба даёт 1 Остаток. С купоном — ни Остатка, ни Благодати."),
   TEXT("Колбы на стойке сохраняются между визитами.")}
 };
 for(int32 I=0;I<UE_ARRAY_COUNT(Rules);++I){
  const float Y=232+126.f*I;
  FSlateDrawElement::MakeBox(List,++Layer,Geo({960,Y-34},{850,1}),White,ESlateDrawEffect::None,Copper.CopyWithNewOpacity(.43f));
  Text({960,Y},Rules[I].Heading,23,Copper,820);
  Text({960,Y+37},Rules[I].First,18,Cream,860,true);
  Text({960,Y+69},Rules[I].Second,18,Cream,860,true);
 }
 Text({960,981},TEXT("Esc   ·   Закрыть"),17,Copper,380);
}

// Square crops in the original 1200 x 1440 waist-up sprites. Key by character,
// not visit ID, so a returning guest uses the same framing on day three.
void ALavkaEye::CacheAthanorPortrait(const FColor* Pixels,int32 W,int32 H){
 struct FCrop {const char* Key;int32 X,Y,Side;};
 static constexpr FCrop Crops[]={
  {"Tomas",610,353,438}, {"Biruta",600,581,389},
  {"Lloys",600,464,414}, {"Vaclav",600,410,421},
  {"Kaspar",598,263,383}, {"Ruta",604,722,412},
  {"Miklash",609,491,400}
 };
 const auto* Visit=Visits().Current();
 if(!Visit)return;
 const auto* Crop=Algo::FindByPredicate(Crops,[Visit](const FCrop& C){
  return FCStringAnsi::Strcmp(C.Key,Visit->Character)==0;
 });
 if(!Crop)return;
 constexpr int32 Size=192;
 TArray64<uint8> Bytes;
 Bytes.SetNumZeroed(Size*Size*4);
 for(int32 Y=0;Y<Size;++Y){
  const float V=(Y+.5f)/Size-.5f;
  const int32 Sy=FMath::Clamp(int32((Crop->Y+V*Crop->Side)*H/1440.f),0,H-1);
  for(int32 X=0;X<Size;++X){
   const float U=(X+.5f)/Size-.5f;
   const float Alpha=FMath::Clamp((.5f-FMath::Sqrt(U*U+V*V))*Size,0.f,1.f);
   if(Alpha<=0)continue;
   const int32 Sx=FMath::Clamp(int32((Crop->X+U*Crop->Side)*W/1200.f),0,W-1);
   const FColor& Src=Pixels[Sy*W+Sx];
   uint8* Dest=Bytes.GetData()+4*(Y*Size+X);
   Dest[0]=Src.B;Dest[1]=Src.G;Dest[2]=Src.R;
   Dest[3]=FMath::RoundToInt(Src.A*Alpha);
  }
 }
 if(auto* Face=UTexture2D::CreateTransient(Size,Size,PF_B8G8R8A8,NAME_None,Bytes)){
  Face->SRGB=true;
  Face->Filter=TF_Bilinear;
  Face->AddressX=Face->AddressY=TA_Clamp;
  Face->UpdateResource();
  AthanorPortrait.DrawAs=ESlateBrushDrawType::Image;
  AthanorPortrait.SetResourceObject(Face);
 }
}

#if WITH_EDITOR
#include "Engine/GameInstance.h"
#include "HAL/IConsoleManager.h"
bool ALavkaEye::PreviewTreatment(UVTRunSession* Session){
 if(bReception)return false;
 Session->CreateNewRun();
 if(!Session->TryCompleteIntro()||!Session->AdvanceReception(30))return false;
 BeginReception(Session);
 Knock();
 if(!Session->TryInviteVisitor())return false;
 ReplyAt(1);
 if(!TreatmentHelp.Open||!TreatmentRulesSeen)return false;
 NavigateTable(FVTTreatmentHelp::Close);
 if(!InTreatment()||TablePan.Busy()||Inspection.View.Rows.IsEmpty())return false;
 // Exercise the same press/release routing as a mouse, including coupon and flask handling.
 const int32 Probes=Session->GetFreeProbeCount();
 auto Switch=[&](int32 W,int32 H){
  const FAthanorFrame Frame(W,H);
  const bool FromTreatment=InTreatment();
  const FVector2D P(Frame.Origin+Frame.SwitchCenter(FromTreatment)*Frame.Scale);
  HandleTablePointer(P,true,false,false,W,H);
  if(AthanorDown!=FAthanorFrame::SwitchButton||InTreatment()!=FromTreatment)return false;
  HandleTablePointer(P,false,true,false,W,H);
  if(!TablePan.Busy()||InTreatment()==FromTreatment||SelectedProbe.IsValid()||
     Session->GetFreeProbeCount()!=Probes)return false;
  TablePan.Advance(FVTTablePan::Duration);
  return TablePan.Offset(InTreatment())==(InTreatment()?FVTTablePan::Width:0.f);
 };
 if(!Switch(1074,760)||!Switch(1920,1080)||!Switch(2560,1080)||!Switch(1074,760)||!InTreatment()){
  UE_LOG(LogTemp,Error,TEXT("VT_TABLE_POINTER_FAILED"));
  return false;
 }
 UE_LOG(LogTemp,Display,TEXT("VT_TABLE_POINTER_OK"));
 if(FParse::Param(FCommandLine::Get(),TEXT("VTTestPlacement"))){
  auto Test=[&](){
   using Target=FVTTreatmentPlacement::ETarget;
   if(!Switch(1074,760))return false;
   for(int32 I=1;I<=3;++I)
    if(!Session->TrySetCup(0,VTReagentRows[I-1].Reagent)||!Session->TryRecordCompound(I)||!Session->TryStoreCompound(I))return false;
   const auto Before=Session->Athanor();
   const int32 Grace=Session->GetGrace();
   if(!Switch(1074,760))return false;
   const FAthanorFrame Frame(1074,760);
   auto Send=[&](FVector2f P,bool Press,bool Release){
    HandleTablePointer(FVector2D(Frame.Origin+P*Frame.Scale),Press,Release,false,1074,760);
   };
   auto Click=[&](FVector2f P){Send(P,true,false);Send(P,false,true);};
   auto Rack=[](int32 I){return FVector2f(1775,476+165*(I-1));};
   auto DragFlask=[&](int32 I,FVector2f P){
    Send(Rack(I),true,false);Send(P,false,false);Send(P,false,true);
   };
   const FVector2f Well=FVector2f(1172,227)*(4.f/3.f),Mizva=FVector2f(401,698)*(4.f/3.f);
   auto Move=[&](FVector2f From,FVector2f To){
    Send(From,true,false);Send(To,false,false);Send(To,false,true);
   };
   const auto Confirm=FlaskInput.Button(0),Cancel=FlaskInput.Button(1);
   const FVector2f Desk(800,600);
   DragFlask(1,Well);
   if(Placement.Active()||!FlaskInput.Asking)return false;
   Click(Cancel);
   Click(FVector2f(316,308)*(4.f/3.f));
   Click(FVector2f(857,223)*(4.f/3.f));
   if(!Inspection.ShowsSocket())return false;
   FVTJournal Book;
   const int32 Chosen=Inspection.Selected();
   if(!FVTBookSpine::Hit({85,480},true)||FVTBookSpine::Hit({85,870},true)||
      !FVTBookSpine::Hit({1835,592},false)||!Book.CanOpen(*this))return false;
   Book.Build(VTBuildBookView(*Session));Book.Open=true;
   Book.Back();
   if(Book.Open||!InTreatment()||Inspection.Selected()!=Chosen||!Inspection.ShowsSocket())return false;
   UE_LOG(LogTemp,Display,TEXT("VT_TREATMENT_SPINE_OK"));
   for(int32 I=1;I<=3;++I){
    Click(Rack(I));Click(Well);
    if(Placement.Target!=Target::Condition||Placement.Id!=Before.Flasks[I].Id)return false;
    Click(Well);
    if(Placement.Target!=Target::Condition)return false;
    Move(Well,Rack(I%3+1));
    if(Placement.Target!=Target::Condition||FlaskInput.Asking)return false;
    Move(Well,Rack(I));
    if(Placement.Active()||FlaskInput.Asking)return false;
    Click(Rack(I));
    Click(Mizva);
    if(Placement.Target!=Target::Mizva)return false;
    DragFlask(I%3+1,Well);
    if(Placement.Target!=Target::Condition||Placement.Slot!=I%3+1)return false;
    DragFlask(I,Mizva);
    if(Placement.Target!=Target::Mizva||Placement.Slot!=I)return false;
    Click(Mizva);
    if(Placement.Target!=Target::Mizva)return false;
    Move(Mizva,Desk);
    if(!FlaskInput.Asking||FlaskInput.Focus!=1)return false;
    Click(Cancel);
    if(Placement.Target!=Target::Mizva||FlaskInput.Active())return false;
    Move(Mizva,Rack(I));
    if(Placement.Active())return false;
   }
   // Retina screenshot, viewport at (170,354) with horizontal letterboxing.
   auto Pixel=[&](int32 X,int32 Y,bool Press,bool Release){
    HandleTablePointer(FVector2D(X-170,Y-354),Press,Release,false,2148,1520);
   };
   auto VisibleAt=[&](int32 X,int32 Y){
    const FAthanorFrame Screen(2148,1520);
    const auto S=TreatmentFlaskPosition(Placement,FlaskInput,2);
    const auto PixelCenter=Screen.Origin+(S.Center+FVector2f(FVTTablePan::Width,0))*Screen.Scale;
    return (FlaskInput.Moving?FlaskInput.Source==2:Placement.Matches(Session->Athanor())&&Placement.Slot==2)&&
     (PixelCenter-FVector2f(X-170,Y-354)).SizeSquared()<9.f;
   };
   Pixel(2156,1226,true,false);Pixel(2163,1226,false,true);
   if(!VisibleAt(2156,1226))return false;
   Pixel(1918,847,true,false);Pixel(1918,847,false,true);
   if(!VisibleAt(1918,847))return false;
   Pixel(1918,847,true,false);Pixel(1918,847,false,true);
   Pixel(1918,847,true,false);Pixel(1400,1300,false,false);
   if(!VisibleAt(1400,1300))return false;
   Pixel(768,1550,false,true);
   if(!VisibleAt(768,1550))return false;
   Pixel(768,1550,true,false);Pixel(768,1550,false,true);
   DragFlask(1,Well);
   Click(FVector2f(535,216)*(4.f/3.f));
   if(Placement.Placed()||Inspection.ShowsSocket())return false;
   Click(Mizva);
   if(!Placement.Placed()||!Switch(1074,760)||Placement.Active()||!Switch(1074,760))return false;
   for(int32 I=1;I<=3;++I)if(Session->Athanor().Flasks[I].Id!=Before.Flasks[I].Id)return false;
   const auto& Flasks=Session->Athanor().Flasks;
   DragFlask(3,Desk);
   if(!FlaskInput.Asking||!Flasks[3].Filled())return false;
   Click(Confirm);
   if(Flasks[3].Filled()||FlaskInput.Active())return false;
   DragFlask(1,Mizva);
   Move(Mizva,Rack(3));
   if(Placement.Active()||Flasks[1].Filled()||Flasks[3].Id!=Before.Flasks[1].Id)return false;
   DragFlask(3,Rack(1));
   if(Flasks[3].Filled()||Flasks[1].Id!=Before.Flasks[1].Id)return false;
   DragFlask(2,Mizva);
   HandleTablePointer(FVector2D(Frame.Origin+Mizva*Frame.Scale),false,false,true,1074,760);
   if(!FlaskInput.Asking)return false;
   Click(Cancel);
   Move(Mizva,Desk);
   if(!FlaskInput.Asking||!Placement.Placed())return false;
   Click(Confirm);
   if(Flasks[2].Filled()||Placement.Active()||!Switch(1074,760)||Flasks[2].Filled()||!Switch(1074,760))return false;
   if(Session->GetGrace()!=Grace||Session->GetResidue()!=Before.Residue||!Session->CurrentTreatment()->Experiments.IsEmpty())return false;
   const FVector2f Journal=FVector2f(1103,586)*(4.f/3.f);
   Click(Journal);
   if(!TreatmentHelp.ViewingJournal||!TreatmentHelp.Open)return false;
   Click(TreatmentHelp.Dismiss());
   if(TreatmentHelp.Open)return false;
   const FVector2f Apply=FVector2f(696,612.5f)*(4.f/3.f);
   Click(Apply);
   if(!Flasks[1].Filled())return false;
   DragFlask(1,Mizva);
   Click(Journal);
   Click(Apply);
   if(!TreatmentHelp.ViewingJournal||!Placement.Placed()||!Flasks[1].Filled())return false;
   Click(TreatmentHelp.Dismiss());
   Click(Apply);Click(Apply);
   if(!TreatmentHelp.FeedbackId.IsValid())return false;
   Click(Journal);
   if(!TreatmentHelp.FeedbackId.IsValid()||TreatmentHelp.ViewingJournal)return false;
   Click(TreatmentHelp.Proceed());
   if(TreatmentHelp.Open||FeedbackPulse<=0)return false;
   if(Flasks[1].Filled()||Placement.Active()||Session->CurrentTreatment()->Experiments.Num()!=1)return false;
   Click(Journal);
   if(!TreatmentHelp.ViewingJournal||Session->CurrentTreatment()->Experiments.Num()!=1)return false;
   Click(TreatmentHelp.Dismiss());
   if(TreatmentHelp.Open||Session->CurrentTreatment()->Experiments.Num()!=1)return false;
   FVTTreatmentHelp Pages;
   Pages.Consume(Pages.Journal);
   for(int32 I=0;I<3;++I)Pages.Consume(Pages.Hit(Pages.Turn(Pages.Older)),9);
   if(Pages.Page!=2)return false;
   Pages.Consume(Pages.Hit(Pages.Turn(Pages.Newer)),9);
   if(Pages.Page!=1)return false;
   UE_LOG(LogTemp,Display,TEXT("VT_JOURNAL_OK"));
   UE_LOG(LogTemp,Display,TEXT("VT_APPLY_MIZVA_OK"));
   const FGuid FirstExperiment=Session->CurrentTreatment()->Experiments[0].RequestId;
   if(!Switch(1074,760)||!Switch(1074,760))return false;
   Click(Journal);
   const auto& Reopened=Session->CurrentTreatment()->Experiments;
   if(!TreatmentHelp.ViewingJournal||Reopened.Num()!=1||Reopened[0].RequestId!=FirstExperiment)return false;
   Click(TreatmentHelp.Dismiss());
   auto CheckFreshJournal=[&](FName VisitId){
    if(!Session->AdvanceReception(30)||!Session->TryInviteVisitor()||!Session->OpenAthanor())return false;
    NavigateTable(FAthanorFrame::SwitchButton);
    TablePan.Advance(FVTTablePan::Duration);
    if(!InTreatment()||TreatmentHelp.Open)return false;
    Click(Journal);
    const auto* CurrentPatient=Session->CurrentTreatment();
    if(!TreatmentHelp.ViewingJournal||TreatmentHelp.Page!=0||!CurrentPatient||
       CurrentPatient->VisitId!=VisitId||!CurrentPatient->Experiments.IsEmpty())return false;
    Click(TreatmentHelp.Dismiss());
    return !TreatmentHelp.Open;
   };
   auto FinishVisit=[&](){
    return Session->CloseTreatment(FVTVisitQueue::EPhase::Talking)&&Session->TryEndVisit();
   };
   if(!FinishVisit()||!CheckFreshJournal(TEXT("B1"))||!FinishVisit())return false;
   for(int32 Day=1;Day<3;++Day)
    if(!Session->TryRest()||!Session->TryFinishOfferings()||!Session->TryCompleteNightmare())return false;
   if(!FVTVisitFixture::Lloys(Session,true)||!Session->AdvanceReception(30)||!Session->TryInviteVisitor()||!Session->OpenAthanor()||
      !Session->TrySetCup(0,EVTReagent::Hg)||!Session->TryRecordCompound(2)||!Session->TryStoreCompound(1))return false;
   NavigateTable(FAthanorFrame::SwitchButton);
   TablePan.Advance(FVTTablePan::Duration);
   Click(FVector2f(316,407)*(4.f/3.f));
   Click(FVector2f(847,195.4f)*(4.f/3.f));
   DragFlask(1,Well);
   Click(Apply);
   if(!Placement.bPrompt||!Flasks[1].Filled())return false;
   Click(FVector2f(847,339.22f)*(4.f/3.f));
   if(Placement.Destination==INDEX_NONE)return false;
   Placement.CancelStep();
   if(!Placement.Placed()||Placement.Destination!=INDEX_NONE||!Flasks[1].Filled())return false;
   Click(FVector2f(696,233.94f)*(4.f/3.f));
   Click(Apply);
   const auto& History=Session->CurrentTreatment()->Experiments;
   if(Flasks[1].Filled()||History.Num()!=1||History[0].SourceParameterId!=TEXT("Memory")||
      History[0].DestinationParameterId!=TEXT("Sleep")||History[0].ResultId!=TEXT("MizvaBlocked")||
      History[0].MizvaBefore!=2||History[0].MizvaAfter!=1||Inspection.View.Mizva!=1||Inspection.View.Count(EVTDomain::Spirit)!=1)return false;
   if(TreatmentHelp.FeedbackId!=History.Last().RequestId||History.Last().Reaction.IsEmpty())return false;
   Click(TreatmentHelp.Proceed());
   if(TreatmentHelp.Open||History.Num()!=1)return false;
   UE_LOG(LogTemp,Display,TEXT("VT_FEEDBACK_POINTER_OK"));
   // Returning Tomas starts a fresh visit, even though he had an experiment on day one.
   if(!FinishVisit()||!CheckFreshJournal(TEXT("T3")))return false;
   UE_LOG(LogTemp,Display,TEXT("VT_JOURNAL_VISITS_OK T1=1 reopened=1 B1=0 M3=1 T3=0"));
   // SC-20: final reaction -> review journal -> final reaction -> workshop.
   const int32 CountBefore=Session->GetCuredPatients();
   for(int32 I=0;I<2;++I){
    if(!Switch(1074,760)||!Session->TrySetCup(0,EVTReagent::S)||
       !Session->TryRecordCompound(2)||!Session->TryStoreCompound(1)||!Switch(1074,760))return false;
    DragFlask(1,Mizva);
    Click(Apply);
    if(!TreatmentHelp.FeedbackId.IsValid()||TreatmentHelp.FinalReaction!=(I==1))return false;
    if(I==0)Click(TreatmentHelp.Proceed());
   }
   if(Session->CurrentTreatment()->Status!=EVTVisitStatus::Lost)return false;
   Click(TreatmentHelp.Review());
   if(!TreatmentHelp.ViewingJournal||Session->CurrentTreatment()->Experiments.Num()!=2)return false;
   Click(TreatmentHelp.Dismiss());
   if(!TreatmentHelp.FinalReaction||TreatmentHelp.ViewingJournal)return false;
   Click(TreatmentHelp.Proceed());
   if(AtTable()||InDialogue()||TreatmentHelp.Open||Session->CurrentTreatment()||
      Session->Visits().Phase!=FVTVisitQueue::EPhase::Free||Session->GetCuredPatients()!=CountBefore||
      Session->TryEndVisit()||!Session->CanRest())return false;
   UE_LOG(LogTemp,Display,TEXT("VT_LOST_POINTER_OK"));
   return true;
  };
  if(!Test()){UE_LOG(LogTemp,Error,TEXT("VT_PLACEMENT_FAILED"));return false;}
  UE_LOG(LogTemp,Display,TEXT("VT_PLACEMENT_OK"));
 }
 return true;
}
static bool CheckSharedRack(){
 auto* S=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 S->CreateNewRun();
 if(!S->TryCompleteIntro()||!S->AdvanceReception(30)||!S->TryInviteVisitor()||!S->OpenAthanor())return false;
 const auto& Table=S->Athanor();
 const FVector2f Offset(FVTTablePan::Width,0);
 auto Hit=[&](int32 I){return TreatmentRackHit(Table,FVTFlaskInput::Socket(I).Center+Offset);};
 for(int32 I=1;I<=3;++I){
  if(Hit(I)!=INDEX_NONE||!S->TrySetCup(0,VTReagentRows[I-1].Reagent)||!S->TryRecordCompound(I))return false;
  const auto Made=Table.Flasks[0];
  if(!S->OpenTreatment()||Hit(0)!=INDEX_NONE||S->TryStoreCompound(I)||
     !S->CloseTreatment(FVTVisitQueue::EPhase::Athanor)||!S->TryStoreCompound(I)||
     !S->OpenTreatment()||Hit(I)!=I||Table.Flasks[I].Id!=Made.Id||Table.Flasks[I].Heat!=I||
     Table.Flasks[I].Recipe.MixtureMask()!=Made.Recipe.MixtureMask()||S->TryDiscardCompound(0,Made.Id)||
     !S->CloseTreatment(FVTVisitQueue::EPhase::Athanor))return false;
 }
 if(!S->OpenTreatment())return false;
 for(int32 I=1;I<=3;++I)if(Hit(I)!=I||Table.Flasks[I].Heat!=I)return false;
 return TreatmentRackHit(Table,FAthanorFrame::Storage(0).Center)==INDEX_NONE;
}
static bool CheckTableNavigation(){
 if(!CheckSharedRack())return false;
 FSlateBrush HelpButton,Record;
 LoadTreatmentHelp(HelpButton,Record);
 if(!HelpButton.GetResourceObject()||!Record.GetResourceObject())return false;
 FVTTreatmentHelp Help;
 if(Help.Hit(FAthanorFrame::PatientCenter())!=INDEX_NONE||Help.Hit(Help.Center())!=Help.Show)return false;
 if(!Help.Consume(Help.Show)||!Help.Open||Help.Hit(Help.Center())!=INDEX_NONE)return false;
 if(!Help.Consume(FAthanorFrame::SwitchButton)||!Help.Consume(0)||!Help.Open)return false;
 if(!Help.Consume(Help.Hit(Help.Dismiss()))||Help.Open||Help.Consume(0))return false;
 FVTTablePan Pan;
 for(bool ToTreatment:{true,false}){
  Pan.Elapsed=0;
  float Last=Pan.Offset(ToTreatment);
  for(int Step=1;Step<=72;++Step){
   Pan.Advance(.01f);
   float X=Pan.Offset(ToTreatment);
   if(ToTreatment?X<Last:X>Last)return false;
   Last=X;
  }
  Pan.Advance(.01f);
  if(Pan.Busy()||Pan.Offset(ToTreatment)!=(ToTreatment?1630.f:0.f))return false;
  for(int I=0;I<3;++I){
   const auto Center=FAthanorFrame::Storage(I).Center+FVector2f(Pan.Offset(ToTreatment),0);
   if(Center!=FVector2f(ToTreatment?1775.f:145.f,476.f+165.f*I))return false;
  }
 }
 for(const TCHAR* Key:{TEXT("TableEdge"),TEXT("Shelf"),TEXT("PatientLink")}){
  const auto Path=FString::Printf(TEXT("/Game/VT/UI/Treatment/Background/T_VT_Treatment_%s.T_VT_Treatment_%s"),Key,Key);
  if(!LoadObject<UTexture2D>(nullptr,*Path))return false;
 }
 FSlateBrush Desk;
 TArray<FSlateBrush> Buttons;
 LoadTableNavigation(Desk,Buttons);
 if(!Desk.GetResourceObject())return false;
 for(int32 I=0;I<4;++I)
  if(!Buttons[I].GetResourceObject()||Buttons[I].GetResourceObject()==Buttons[I^1].GetResourceObject())return false;
 auto* S=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 S->CreateNewRun();
 if(!S->TryCompleteIntro()||!S->AdvanceReception(30)||!S->TryInviteVisitor()||!S->OpenAthanor())return false;
 const auto* Visit=S->CurrentTreatment();
 if(!Visit||!S->TrySetCup(0,EVTReagent::S)||!S->TryIgnite(1)||!S->TryStoreCompound(1)||!S->TrySetCup(0,EVTReagent::S))return false;
 for(const auto& Frame:{FAthanorFrame(1920,1080),FAthanorFrame(1074,760),FAthanorFrame(2560,1080)}){
  auto Hit=[&](FVector2f P){
   const bool Treatment=S->Visits().InTreatment();
   return Frame.Hit(FVector2D(Frame.Origin+P*Frame.Scale),Treatment,Treatment||S->CanOpenTreatment());
  };
  auto Click=[&](FVector2f P){return ApplyTableNavigation(*S,Hit(P));};
  if(!Click(Frame.SwitchCenter(false))||!S->Visits().InTreatment()||Hit(Frame.SwitchCenter(false))!=INDEX_NONE||
     Hit({378,1007})!=INDEX_NONE||S->TrySetCup(0,EVTReagent::Empty))return false;
  if(!Click(Frame.SwitchCenter(true))||!S->Visits().InAthanor()||!Click(Frame.SwitchCenter(false))||
     !Click(Frame.PatientCenter())||S->Visits().Phase!=FVTVisitQueue::EPhase::Talking)return false;
  if(!S->OpenTreatment()||!S->Visits().InTreatment()||S->OpenTreatment()||
     S->CurrentTreatment()!=Visit||!S->Athanor().Flasks[1].Filled()||
     !Click(Frame.SwitchCenter(true))||!S->Visits().InAthanor())return false;
  if(!Click(Frame.PatientCenter())||!S->OpenAthanor()||Hit({378,1007})!=INDEX_NONE||!ApplyTableNavigation(*S,1)||!S->Visits().AtCounter()||
     !S->SetTalking(true)||!S->OpenAthanor()||!S->Athanor().Flasks[1].Filled()||Visit!=S->CurrentTreatment()||S->Athanor().Draft.Cups[0]!=EVTReagent::S)return false;
 }
 return true;
}
static FAutoConsoleCommand VTTableNavigationTest(TEXT("vt.TestTreatmentNavigation"),TEXT("Check treatment navigation"),
 FConsoleCommandDelegate::CreateLambda([](){
  if(CheckTableNavigation()){UE_LOG(LogTemp,Display,TEXT("VT_NAVIGATION_OK"));}
  else{UE_LOG(LogTemp,Error,TEXT("VT_NAVIGATION_FAILED"));}
 }));
#endif
