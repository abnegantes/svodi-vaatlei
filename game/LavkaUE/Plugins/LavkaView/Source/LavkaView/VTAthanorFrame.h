#pragma once
#include "CoreMinimal.h"

// FourLights moves the lab to the right to reveal treatment on the left.
struct FVTTablePan {
 static constexpr float Width=1630.f,Duration=.72f;
 float Elapsed=Duration;
 bool Busy()const{return Elapsed<Duration;}
 void Advance(float Dt){Elapsed=FMath::Clamp(Elapsed+Dt,0.f,Duration);}
 float Offset(bool Treatment)const{
  if(!Busy())return Treatment?Width:0.f;
  if(Elapsed<=0)return Treatment?0.f:Width;
  // CSS cubic-bezier(.55,.02,.22,1), invert the time component.
  auto Curve=[](float T,float A,float B){float U=1-T;return T*(3*U*U*A+3*U*T*B+T*T);};
  float Lo=0,Hi=1;
  for(int I=0;I<16;++I){
   float T=(Lo+Hi)*.5f;
   if(Curve(T,.55f,.22f)<Elapsed/Duration)Lo=T;else Hi=T;
  }
  const float P=Curve((Lo+Hi)*.5f,.02f,1);
  return Width*(Treatment?P:1-P);
 }
};

// Shared 1440 x 810 treatment coordinates for artwork, controls and hit tests.
struct FVTTreatmentLayout {
 static constexpr float Center=696.f, Shift=Center-676.f;
 static constexpr float Area=316.f, Exam=2*Center-(Area+96.f)+123.f;
 static constexpr float AreaShift=Area-128.f, ExamShift=Exam-1027.f;
};

struct FVTTreatmentHelp {
 static constexpr int32 Show=-3,Close=-4,ApplyHint=-5,Journal=-10,Newer=-11,Older=-12;
 static constexpr int32 PageSize=4;
 int32 Page=0;
 bool ViewingJournal=false;
 FGuid FeedbackId;
 static FVector2f Proceed(){return {960,865};}
 static FVector2f ProceedSize(){return {380,120};}
 bool FinalReaction=false;
 static FVector2f Review(){return {960,790};}
 void ShowFeedback(FGuid Id,bool Final=false){*this={};Open=true;FeedbackId=Id;FinalReaction=Final;}
 static int32 LastPage(int32 Count){return FMath::Max(0,Count-1)/PageSize;}
 static FVector2f Turn(int32 Action){return {Action==Newer?703.f:1217.f,914.f};}
 static bool OverApply(FVector2f Local){
  const auto D=Local*.75f-FVector2f(FVTTreatmentLayout::Center,612.5f);
  return FMath::Abs(D.X)<=123&&FMath::Abs(D.Y)<=25.5f;
 }
 bool Open=false;
 float Hover=0;
 static FVector2f Center(){return {516,76};}
 static FVector2f Size(){return {236.f*4/3,50.f*4/3};}
 static FVector2f Dismiss(){return {1218,153};}
 int32 Hit(FVector2f Local)const{
  if(Open){
   if(FeedbackId.IsValid()){
    const auto Link=Local-Review();
    if(FinalReaction&&FMath::Abs(Link.X)<=138&&FMath::Abs(Link.Y)<=24)return Journal;
    const auto D=Local-Proceed();
    return FMath::Abs(D.X)<=170&&FMath::Abs(D.Y)<=46?Close:INDEX_NONE;
   }
   if((Local-Dismiss()).SizeSquared()<=32.f*32.f)return Close;
   if(ViewingJournal)for(int32 Action:{Newer,Older}){
    const auto Offset=Local-Turn(Action);
    if(FMath::Abs(Offset.X)<=105&&FMath::Abs(Offset.Y)<=29)return Action;
   }
   return INDEX_NONE;
  }
  const auto Paper=Local*.75f-FVector2f(FVTTreatmentLayout::Exam,586);
  if(FMath::Abs(Paper.X)<=123&&FMath::Abs(Paper.Y)<=28)return Journal;
  const auto D=Local-Center();
  return FMath::Abs(D.X)<=156&&FMath::Abs(D.Y)<=32?Show:INDEX_NONE;
 }
 bool Consume(int32 Action,int32 Count=0){
  if(Open){
   if(Action==Close)*this={};
   else if(ViewingJournal&&Action==Older)Page=FMath::Min(Page+1,LastPage(Count));
   else if(ViewingJournal&&Action==Newer)Page=FMath::Max(0,Page-1);
   return true;
  }
  if(Action!=Show&&Action!=Journal)return false;
  ViewingJournal=Action==Journal;
  Page=0;
  Open=true;Hover=0;return true;
 }
};

struct FAthanorFrame {
 // Local coordinates in the 1920 x 1080 prototype. Transparent margins are part of each image.
 static FVector2f RackCenter(int32 I){return {1508.f,252.f+138.f*I};}
 static FVector2f TagCenter(int32 I){return {1298.f,RackCenter(I).Y};}
 static FVector2f Core(){return {719.5f,428.f};}
 static FVector2f WheelCenter(){return {Core().X,Core().Y+7.f};}
 static constexpr float WheelSize=670.f*1554.f/1254.f;
 static FVector2f PanelCenter(){return {719.5f,960.f};}
 static FVector2f PanelSize(){return {470.f*2343.f/1983.f,470.f*1153.f/1983.f};}
 struct FSocket {FVector2f Center;float Diameter;};
 static FSocket Cup(int32 I){
  const float A=I*(2.f*PI/5.f);
  return {{Core().X+204.f*FMath::Sin(A),Core().Y-204.f*FMath::Cos(A)},138.f};
 }
 // The 280 px sprite extends past the lower right edge of the design frame.
 static FSocket Bowl(){return {{1804.f,1052.f},280.f};}
 static bool OverBowl(FVector2f Local){
  const auto B=Bowl();
  return Local.X<1920.f&&Local.Y<1080.f&&
   (Local-B.Center+FVector2f(0,B.Diameter*.03f)).SizeSquared()<FMath::Square(B.Diameter*.45f);
 }
 static FSocket Output(){return {Core(),173.f};}
 static FSocket Storage(int32 I){return {{145.f,476.f+165.f*I},142.f};}
 static FVector2f CouponCenter(){return {1180,958};}
 static FVector2f CouponSize(){return {360,76};}
 static bool OverCoupon(FVector2f P){
  const auto D=P-CouponCenter();
  return FMath::Abs(D.X)<=CouponSize().X*.5f&&FMath::Abs(D.Y)<=CouponSize().Y*.5f;
 }
 static FSocket HeatKey(int32 I){return {{593.5f+125.f*I,958.f},112.f};}
 float Scale;
 FVector2f Origin;
 FAthanorFrame(float W,float H):Scale(FMath::Min(W/1920.f,H/1080.f)),
  Origin((W-1920*Scale)*.5f,(H-1080*Scale)*.5f){}
 static FVector2f PatientCenter(){return {174.5f,80};}
 // Negative actions are outside the exit (0..1) and heat (2..4) ranges.
 static constexpr int32 CouponButton=-2;
 static constexpr int32 SwitchButton=-6;
 static_assert(SwitchButton!=CouponButton && SwitchButton!=INDEX_NONE);
 static_assert(SwitchButton!=FVTTreatmentHelp::Journal && CouponButton!=FVTTreatmentHelp::Journal);
 static FVector2f SwitchCenter(bool Treatment){return {Treatment?1775.f:145.f,1007.f};}
 static FVector2f SwitchSize(){return {294,72};}
 int32 Hit(FVector2D P,bool Treatment,bool CanSwitch)const{
  if(Scale<=0)return INDEX_NONE;
  const FVector2f Local=(FVector2f(P)-Origin)/Scale;
  const auto Delta=Local-SwitchCenter(Treatment);
  if(CanSwitch&&FMath::Abs(Delta.X)<=SwitchSize().X*.5f&&FMath::Abs(Delta.Y)<=SwitchSize().Y*.5f)return SwitchButton;
  const auto D=Local-PatientCenter();
  if(FMath::Abs(D.X)<=166.5f&&FMath::Abs(D.Y)<=75.f)return 0;
  return INDEX_NONE;
 }
};
