#pragma once
#include "VTAthanorMotion.h"
#include "VTAthanorFrame.h"
#include "Rendering/DrawElements.h"
#include "HAL/IConsoleManager.h"

namespace VTAthanorEffects {
#if WITH_EDITOR
static TAutoConsoleVariable<int32> Pass(TEXT("vt.AthanorFX"),3,
 TEXT("0: mechanism, 1: fire, 2: sparks, 3: steam (cumulative)."));
#endif
inline void Paint(const FVTAthanorMotion& M,const FAthanorFrame& Frame,const FGeometry& G,
 FSlateWindowElementList& List,int32& Layer,const FSlateBrush& Mist,const FSlateBrush& White){
 if(!M.Busy()||M.Tail()>=1.f||!Mist.GetResourceObject())return;
#if WITH_EDITOR
 const int32 Mode=Pass.GetValueOnGameThread();
#else
 constexpr int32 Mode=3;
#endif
 if(Mode<1)return;
 const float Time=M.Elapsed,Tail=M.Tail(),Tau=2.f*PI;
 const float Head=M.Progress()*M.Heat*Tau-PI*.5f;
 const float Fire=FMath::Min(1.f,Time/.18f)*FMath::Max(0.f,1.f-Tail*2.7f);
 auto Polar=[](float A,float R){return FVector2f(FMath::Cos(A)*R,FMath::Sin(A)*R);};
 auto Geo=[&](FVector2f Offset,float R){
  return G.ToPaintGeometry(FVector2f(2*R,2*R),FSlateLayoutTransform(Frame.Scale,
    Frame.Origin+(Frame.Core()+Offset-FVector2f(R,R))*Frame.Scale));
 };
 // Group sprites of each pass on one Slate layer. No particle actors or tick callbacks.
 auto Puff=[&](FVector2f P,float Radius,FLinearColor Color){
  FSlateDrawElement::MakeBox(List,Layer,Geo(P,Radius),&Mist,ESlateDrawEffect::None,Color);
 };
 List.PushClip(FSlateClippingZone(G.ToPaintGeometry({1920.f,1080.f},FSlateLayoutTransform(Frame.Scale,Frame.Origin))));
 if(Fire>0.f){
  ++Layer;
  for(int32 I=0;I<156;++I){
   const float A=I*Tau/156.f;
   Puff(Polar(A,364+2*FMath::Cos(10*A-Time*8)),38+7*FMath::Sin(13*A+Time*17),FLinearColor(1,.123f,.007f,Fire*.37f));
  }
  for(int32 I=0;I<95;++I){
   const float F=I/95.f,A=Head-F*1.95f;
   Puff(Polar(A,365+(2+F*10)*FMath::Sin(14*A+Time*18)),35-19*F,FLinearColor(1,.19f,.01f,Fire*(1-F)*.85f));
  }
  ++Layer;
  const auto Bounds=Geo({0,0},430);
  TArray<FVector2f> Points;
  Points.Reserve(145);
  for(int32 J=0;J<19;++J){
   Points.Reset();
   const float Length=J==0?Tau:J==1?1.55f:.35f+((J*37)%109)/29.f;
   for(int32 I=0;I<=144;++I){
    const float F=I/144.f,A=Head-F*Length;
    const float R=365+(J<2?0.f:(J%7-3)*F*5+FMath::Sin(9*A+J+Time*14)*(3+F*8)+FMath::Sin(26*A+J)*2);
    Points.Add(FVector2f(430,430)+Polar(A,R));
   }
   const FLinearColor Tint=J==0?FLinearColor(1,.45f,.055f,.84f*Fire):J==1?FLinearColor(1,.68f,.13f,.91f*Fire):FLinearColor(1,.12f,.005f,.32f*Fire);
   FSlateDrawElement::MakeLines(List,Layer,Bounds,Points,ESlateDrawEffect::None,Tint,true,J==1?4.f:J==0?2.7f:1.55f);
  }
  ++Layer;
  Puff(Polar(Head,365),16,FLinearColor(1,.87f,.49f,Fire));
 }
 if(Mode>=2){
  // Stable seeds keep trajectories continuous and leave gameplay randomness untouched.
  FRandomStream Seeds(714);
  ++Layer;
  for(int32 I=0;I<185;++I){
   const float B=Seeds.FRand()*Tau,Speed=Seeds.FRand()*66,Delay=Seeds.FRand()*.43f,Size=.3f+Seeds.FRand()*2.7f;
   const float F=Tail>0?FMath::Max(0.f,(Tail-Delay*.45f)/(1-Delay*.45f)):FMath::Frac(Time/.75f+Delay*9);
   const float A=Tail>0?B:Head-F*2.6f-B*.12f;
   const FVector2f Pos=Polar(A,364+Speed*F*(Tail>0?1.08f:.53f))+FVector2f(0,F*F*15);
   const float Alpha=(1-F)*(Tail>0?1.f:Fire);
   Puff(Pos,Size*3,FLinearColor(1,.22f,.01f,.55f*Alpha));
   FSlateDrawElement::MakeBox(List,Layer,Geo(Pos,Size*.63f),&White,ESlateDrawEffect::None,FLinearColor(1,.46f,.065f,Alpha));
  }
 }
 if(Mode>=3){
  ++Layer;
  const float Steam=FMath::Min(1.f,Time/.4f)*(1-Tail);
  for(int32 I=0;I<5;++I)for(int32 J=0;J<34;++J){
   const float F=FMath::Frac(Time/.86f+J/34.f);
   const float A=(I+.5f)*Tau/5.f+M.Spin()-.14f*F;
   const FVector2f Drift(FMath::Sin(float(J*73+I))*6+F*(FMath::Sin(Time*5+I+F*7)*22-22),-F*94);
   Puff(Polar(A-PI*.5f,162)+Drift,7+F*27,FLinearColor(.85f,.81f,.72f,.28f*(1-F)*Steam));
  }
 }
 List.PopClip();
}
}
