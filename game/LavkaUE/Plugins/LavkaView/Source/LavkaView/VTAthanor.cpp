#include "LavkaView.h"
#include "VTAthanorEffects.h"
#include "VTTreatmentDecor.h"
#include "Layout/Clipping.h"
#include "Brushes/SlateRoundedBoxBrush.h"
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
 if(Session.CanOpenTreatment()){
  FVTTreatmentDecor::PrepareFigure(TreatmentFigure);
  LoadTreatmentHelp(TreatmentRulesButton,TreatmentRecord);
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

void ALavkaEye::OpenAthanor(){
 if(!bReception||Change!=EChange::None||!RunSession||!RunSession->OpenAthanor())return;
 if(auto* PC=Cast<AVTWorkshopController>(GetController()))
  if(PC->RootWidget)PC->RootWidget->PrepareAthanor(*RunSession);
 TreatmentHelp={};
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
 if(InTreatment()&&TreatmentHelp.Consume(Button)){
  CancelAthanorInput();
  return;
 }
 if(InTreatment()&&(FVTInspectionSelection::IsArea(Button)||FVTInspectionSelection::Index(Button)!=INDEX_NONE)){
  Inspection.Select(*RunSession,Button);
  return;
 }
 if(!ApplyTableNavigation(*RunSession,Button))return;
 if(InTreatment())Inspection.Refresh(*RunSession);
 TreatmentHelp={};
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
   const int32 Placed=AthanorDrag.Finish(*RunSession);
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
  if(RunSession->CanIgnite(I+1,I==0?SelectedProbe:FGuid())){
   AthanorHover=FirstHeatButton+I;
   break;
  }
 }
 if(Press)AthanorDown=AthanorHover;
 if(Release){
  if(AthanorHover!=INDEX_NONE&&AthanorDown==AthanorHover){
   if(AthanorHover==CouponButton){
    SelectedProbe=SelectedProbe.IsValid()?FGuid():RunSession->AvailableProbe();
   }else if(AthanorHover>=FirstHeatButton){
    const int32 Heat=AthanorHover-FirstHeatButton+1;
    const FGuid Coupon=Heat==1?SelectedProbe:FGuid();
    if(RunSession->TryIgnite(Heat,Coupon)){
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
 if(Motion.Busy()){
  Motion.Elapsed+=Dt;
  if(!Motion.Busy())Motion={};
 }
 for(int32 I=0;I<5;++I){
  const bool Open=I==HoverCup&&LatchedCup!=I&&!AthanorDrag.Moving&&RunSession->Athanor().Draft.Cups[I]!=EVTReagent::Empty;
  LidOpen[I]=FMath::Clamp(LidOpen[I]+Dt*(Open?1.f/.19f:-1.f/.215f),0.f,1.f);
 }
 auto Key=[PC](FKey K){return PC->Pressed(K)||PC->WasInputKeyJustPressed(K);};
 if(!FSlateApplication::Get().IsActive()){CancelAthanorInput();return;}
 if(InTreatment()){
  TreatmentHelp.Hover=FMath::FInterpConstantTo(TreatmentHelp.Hover,AthanorHover==FVTTreatmentHelp::Show?1.f:0.f,Dt,5.f);
  if(TreatmentHelp.Open&&(Key(EKeys::Escape)||Key(EKeys::BackSpace))){
   NavigateTable(FVTTreatmentHelp::Close);
   return;
  }
  if(AthanorHover==FVTTreatmentHelp::Show&&(Key(EKeys::Enter)||Key(EKeys::SpaceBar))){
   NavigateTable(FVTTreatmentHelp::Show);
   return;
  }
 }
 if(Key(EKeys::Escape)||Key(EKeys::BackSpace)){
  if(AthanorDrag.Armed()||FlaskInput.Active())CancelAthanorInput();
  else NavigateTable(Key(EKeys::Escape)?(InTreatment()?FAthanorFrame::SwitchButton:1):0);
  return;
 }
 FVector2D P;
 if(FlaskInput.Asking){
  if(Key(EKeys::Tab)||Key(EKeys::Left)||Key(EKeys::Right))FlaskInput.Focus=1-FlaskInput.Focus;
  if(Key(EKeys::Enter)||Key(EKeys::SpaceBar)){
   FlaskInput.Resolve(*RunSession,FlaskInput.Focus);return;
  }
 }
 if(!PC->GetMousePosition(P.X,P.Y)){
  if(FlaskInput.Asking)FlaskInput.Down=FlaskInput.Hot=INDEX_NONE;
  else CancelAthanorInput();
  return;
 }
 const bool Press=Key(EKeys::LeftMouseButton);
 const bool Release=PC->Released(EKeys::LeftMouseButton)||PC->WasInputKeyJustReleased(EKeys::LeftMouseButton);
 if((AthanorDrag.Armed()||(FlaskInput.Active()&&!FlaskInput.Asking))&&!Press&&!Release&&!PC->IsInputKeyDown(EKeys::LeftMouseButton)){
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
 virtual bool HandleKeyDownEvent(FSlateApplication&,const FKeyEvent& Event)override{
  if(Event.GetKey()!=EKeys::Escape||!Owner.IsValid())return false;
  if(Owner->RootWidget&&Owner->RootWidget->CancelOfferingDrag())return true;
  auto* Eye=Cast<ALavkaEye>(Owner->GetPawn());
  if(Eye&&Eye->TablePan.Busy())return true;
  if(Eye&&Eye->InTreatment()){
   if(!Event.IsRepeat())Eye->NavigateTable(Eye->TreatmentHelp.Open?FVTTreatmentHelp::Close:FAthanorFrame::SwitchButton);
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
 if(auto* Eye=Cast<ALavkaEye>(GetPawn()))Eye->CancelAthanorInput();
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
 if(TreatmentDesk.GetResourceObject())
  FSlateDrawElement::MakeBox(List,++Layer,Geo({960-FVTTablePan::Width,540},{1920,1080}),&TreatmentDesk,ESlateDrawEffect::None,FLinearColor::White);
 if(TableOffset>0){
  const FVector2f TreatmentOrigin=Frame.Origin-FVector2f(FVTTablePan::Width*Frame.Scale,0);
  FVTTreatmentDecor::PaintFigure(G,List,Layer,TreatmentFigure,TreatmentOrigin,Frame.Scale,Eye->Inspection,FVTInspectionSelection::Index(Eye->AthanorHover));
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
   const auto Center=Frame.Center(1);
   const bool Hover=Eye->AthanorHover==1;
   Label(Center,TEXT("В лавку"),22,Hover?FLinearColor::White:Cream);
   FSlateDrawElement::MakeBox(List,++Layer,Geo(Center+FVector2f(0,23),{105,2}),White,ESlateDrawEffect::None,Hover?Cream:Copper);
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
  for(int32 I=0;I<=FVTAthanorState::LastRackSlot;++I){
   if(!Table.Flasks[I].Filled()||(Input.Moving&&Input.Source==I))continue;
   const auto Slot=Input.Socket(I);
   const float Alpha=I==0?MotionState.Reveal():1.f;
   if(Alpha>0)DrawFlask(I,Slot.Center,Slot.Diameter*(.65f+.35f*Alpha),FLinearColor(1,1,1,Alpha));
  }
  if(TableOffset>=FVTTablePan::Width){
   DrawPortrait();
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
  if(Input.Hover!=INDEX_NONE||Input.Asking){
   static const FSlateRoundedBoxBrush PanelBrush(FLinearColor(.018f,.011f,.012f,.985f),9.f,FLinearColor(.49f,.25f,.095f),1.6f);
   auto Box=[&](FVector2f Pos,FVector2f Size,const FSlateBrush& Brush){
    FSlateDrawElement::MakeBox(List,++Layer,Geo(Pos,Size),&Brush,ESlateDrawEffect::None,Brush.TintColor.GetSpecifiedColor());
   };
   if(Input.Asking){
    FSlateDrawElement::MakeBox(List,++Layer,G.ToPaintGeometry(),White,ESlateDrawEffect::None,FLinearColor(.003f,.002f,.003f,.65f));
    Box({960,540},{684,234},PanelBrush);
    Label({960,485},TEXT("Вы хотите удалить готовый состав?"),26,Cream);
    static const FSlateRoundedBoxBrush Normal(FLinearColor(.094f,.018f,.013f),37.f,FLinearColor(.46f,.23f,.08f),2.f);
    static const FSlateRoundedBoxBrush Selected(FLinearColor(.22f,.053f,.023f),37.f,FLinearColor(1,.61f,.22f),3.f);
    for(int32 I=0;I<2;++I){
     const auto Pos=Input.Button(I);
     Box(Pos,{74,74},(Input.Hot==INDEX_NONE?Input.Focus:Input.Hot)==I?Selected:Normal);
     auto Mark=[&](TArray<FVector2f> Points){
      FSlateDrawElement::MakeLines(List,++Layer,Geo(Pos,{36,36}),Points,ESlateDrawEffect::None,Cream,true,3.f);
     };
     if(I==0)Mark({{4,18},{13,27},{32,7}});
     else{Mark({{7,7},{29,29}});Mark({{7,29},{29,7}});}
    }
   }else{
    const auto& Flask=Table.Flasks[Input.Hover];
    const auto Slot=Input.Socket(Input.Hover);
    const TCHAR* Names[]={TEXT("Соль"),TEXT("Сера"),TEXT("Аурипигмент"),TEXT("Ртуть"),TEXT("Сурьма")};
    const uint8 Mask=Flask.Recipe.MixtureMask();
    TArray<FString> Lines;
    FString Line;
    const FSlateFontInfo Face(Font,19);
    for(int32 I=0;I<5;++I){
     if(!(Mask&static_cast<uint8>(VTReagentRows[I].Reagent)))continue;
     const FString Next=Line.IsEmpty()?FString(Names[I]):Line+TEXT(" · ")+Names[I];
     if(Measure->Measure(Next,Face).X>336){Lines.Add(Line);Line=Names[I];}
     else Line=Next;
    }
    Lines.Add(Line);
    const float Height=112.f+34.f*(Lines.Num()-1);
    const FVector2f Mid=Slot.Center+FVector2f(Slot.Diameter*.5f+213.f,0);
    Box(Mid,{392,Height},PanelBrush);
    const auto Top=Mid-FVector2f(0,Height*.5f);
    Label(Top+FVector2f(0,30),FString::Printf(TEXT("Состав · Огонь %s"),VTHeatNames[Flask.Heat-1]),20,FLinearColor(1,.57f,.23f));
    FSlateDrawElement::MakeBox(List,++Layer,Geo(Top+FVector2f(0,55),{326,1}),White,ESlateDrawEffect::None,Copper);
    for(int32 I=0;I<Lines.Num();++I)Label(Top+FVector2f(0,80+34*I),Lines[I],19,Cream);
   }
  }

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
 const float Alpha=.7f+.3f*Help.Hover,Light=1.f+.15f*Help.Hover;
 if(TreatmentRulesButton.GetResourceObject())
  FSlateDrawElement::MakeBox(List,++Layer,Geo(Help.Center(),Help.Size()),&TreatmentRulesButton,ESlateDrawEffect::None,FLinearColor(Light,Light,Light,Alpha));
 Text({398.67f,76},TEXT("?"),24,Copper.CopyWithNewOpacity(Alpha),30);
 Text({552,76},TEXT("Правила лечения"),21,Cream.CopyWithNewOpacity(Alpha),212);
 if(!Help.Open)return;
 FSlateDrawElement::MakeBox(List,++Layer,G.ToPaintGeometry(),White,ESlateDrawEffect::None,FLinearColor(0,0,0,.68f));
 const auto Panel=Geo({960,540},{1050,1008});
 FSlateDrawElement::MakeBox(List,++Layer,Panel,TreatmentRecord.GetResourceObject()?&TreatmentRecord:White,ESlateDrawEffect::None,
  TreatmentRecord.GetResourceObject()?FLinearColor::White:FLinearColor(.01f,.015f,.02f));
 Text({960,106},TEXT("П А М Я Т К А   А Л Х И М И К А"),15,Copper,500);
 Text({960,154},TEXT("Правила лечения"),36,Cream,650);
 const bool Hot=Eye.AthanorHover==Help.Close;
 static const FSlateRoundedBoxBrush CloseRing(FLinearColor(.01f,.015f,.02f),26.f,FLinearColor(.76f,.45f,.19f),1.5f);
 FSlateDrawElement::MakeBox(List,++Layer,Geo(Help.Dismiss(),{52,52}),&CloseRing,ESlateDrawEffect::None,FLinearColor::White);
 Text(Help.Dismiss(),TEXT("×"),25,Hot?FLinearColor::White:Copper,35,true);
 struct FRule {const TCHAR* Heading;const TCHAR* First;const TCHAR* Second;};
 static const FRule Rules[]={
  {TEXT("01   ·   Осмотр"),TEXT("Выберите область и осмотрите точку на фигуре или в списке."),
   TEXT("Заключение появится в листе осмотра. У нарушения откроется гнездо.")},
  {TEXT("02   ·   Применение"),TEXT("Перенесите колбу в гнездо и нажмите «Применить». Для переноса"),
   TEXT("ртутью выберите другую точку Духа. У Мизвы своё гнездо.")},
  {TEXT("03   ·   Атанор"),TEXT("Разложите вещества по чашам и выберите огонь. Перенесите состав"),
   TEXT("из центра на стойку слева. При лечении она окажется справа.")},
  {TEXT("04   ·   Глубина воздействия"),TEXT("I — малая проба. Она даёт прогноз без изменения состояния пациента."),
   TEXT("II — обычное воздействие. III — глубокое. Даже проба расходует колбу.")},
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
 OpenAthanor();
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
 if(!Switch(1074,760)||!Switch(1920,1080)||!Switch(2560,1080)||!InTreatment()){
  UE_LOG(LogTemp,Error,TEXT("VT_TABLE_POINTER_FAILED"));
  return false;
 }
 UE_LOG(LogTemp,Display,TEXT("VT_TABLE_POINTER_OK"));
 return true;
}
static bool CheckTableNavigation(){
 FSlateBrush HelpButton,Record;
 LoadTreatmentHelp(HelpButton,Record);
 if(!HelpButton.GetResourceObject()||!Record.GetResourceObject())return false;
 FVTTreatmentHelp Help;
 if(Help.Hit(FAthanorFrame::Center(0))!=INDEX_NONE||Help.Hit(Help.Center())!=Help.Show)return false;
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
     Hit(Frame.Center(1))!=INDEX_NONE||S->TrySetCup(0,EVTReagent::Empty))return false;
  if(!Click(Frame.SwitchCenter(true))||!S->Visits().InAthanor()||!Click(Frame.SwitchCenter(false))||
     !Click(Frame.Center(0))||S->Visits().Phase!=FVTVisitQueue::EPhase::Talking||!S->OpenAthanor())return false;
  if(!Click(Frame.Center(0))||!S->OpenAthanor()||!Click(Frame.Center(1))||!S->Visits().AtCounter()||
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
