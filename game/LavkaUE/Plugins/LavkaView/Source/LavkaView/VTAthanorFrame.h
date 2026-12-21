#pragma once
#include "CoreMinimal.h"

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
 static FSocket Storage(int32 I){return {{145.f,354.f+165.f*I},142.f};}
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
 static FVector2f Center(int32 I){return I==0?FVector2f(174.5f,80):FVector2f(190,990);}
 int32 Hit(FVector2D P)const{
  if(Scale<=0)return INDEX_NONE;
  const FVector2f Local=(FVector2f(P)-Origin)/Scale;
  for(int32 I=0;I<2;++I){
   const auto D=Local-Center(I);
   if(FMath::Abs(D.X)<=(I==0?166.5f:150.f)&&FMath::Abs(D.Y)<=(I==0?75.f:38.f))return I;
  }
  return INDEX_NONE;
 }
};
