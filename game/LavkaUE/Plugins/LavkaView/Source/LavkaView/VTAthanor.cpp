#include "LavkaView.h"
#include "VTAthanorEffects.h"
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
void UVTWorkshopRoot::PrepareAthanor(const UVTRunSession& Session){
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
 Motion={};
 SelectedProbe.Invalidate();
 CancelPointer();
 GuestDown=BackHovered=false;
 ReplyDown=INDEX_NONE;CancelAthanorInput();
 for(float& Value:LidOpen)Value=0;
 ReplyPulse=0;
 UpdateDoors();
}

void ALavkaEye::CloseAthanor(bool ToWorkshop){
 if(!RunSession||!RunSession->CloseAthanor(ToWorkshop))return;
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
 const FAthanorFrame Frame(W,H);
 if(!RunSession||Frame.Scale<=0||P.X<0||P.Y<0||P.X>=W||P.Y>=H){
  CancelAthanorInput();return;
 }
 const FVector2f Local=(FVector2f(P)-Frame.Origin)/Frame.Scale;
 const bool OverBowl=Frame.OverBowl(Local)&&!AthanorDrag.Armed()&&!FlaskInput.Active();
 if(OverBowl&&!BowlHovered)BowlHoverStart=FPlatformTime::Seconds();
 BowlHovered=OverBowl;
 ProbeHovered=false;
 HoverCup=INDEX_NONE;
 for(int32 I=0;I<5;++I)if(AthanorDrag.Contains(I,Local,.5f)){HoverCup=I;break;}
 if(HoverCup!=LatchedCup)LatchedCup=INDEX_NONE;
 if(Motion.Busy()){
  HoverCup=INDEX_NONE;
  AthanorHover=Frame.Hit(P);
  if(Press)AthanorDown=AthanorHover;
  if(Release){
   if(AthanorHover!=INDEX_NONE&&AthanorDown==AthanorHover)CloseAthanor(AthanorHover==1);
   AthanorDown=INDEX_NONE;
  }
  return;
 }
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
 AthanorHover=Frame.Hit(P);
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
   }else CloseAthanor(AthanorHover==1);
  }
  AthanorDown=INDEX_NONE;
 }
}

void ALavkaEye::AthanorTick(AVTWorkshopController* PC,float Dt){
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
 if(Key(EKeys::Escape)||Key(EKeys::BackSpace)){
  if(AthanorDrag.Armed()||FlaskInput.Active())CancelAthanorInput();
  else CloseAthanor(Key(EKeys::Escape));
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
 const FAthanorFrame Frame(Extent.X,Extent.Y);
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
 if(AthanorDesk.GetResourceObject()){
  FSlateDrawElement::MakeBox(List,++Layer,Geo({960,540},{1920,1080}),&AthanorDesk,ESlateDrawEffect::None,FLinearColor::White);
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
  if(Eye->AthanorPortrait.GetResourceObject())
   FSlateDrawElement::MakeBox(List,++Layer,Geo({82,78},{84,84}),&Eye->AthanorPortrait,ESlateDrawEffect::None,FLinearColor::White);
  if(Eye->AthanorHover==0)
   FSlateDrawElement::MakeBox(List,++Layer,Geo({232,120},{136,2}),White,ESlateDrawEffect::None,Copper);
 }else{
  Label(Frame.Center(0),TEXT("К пациенту"),29,Cream);
 }
 const auto Center=Frame.Center(1);
 const bool Hover=Eye->AthanorHover==1;
 Label(Center,TEXT("В лавку"),29,Hover?FLinearColor::White:Cream);
 FSlateDrawElement::MakeBox(List,++Layer,Geo(Center+FVector2f(0,30),{170,2}),White,ESlateDrawEffect::None,Hover?Cream:Copper);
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
 return Layer;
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
