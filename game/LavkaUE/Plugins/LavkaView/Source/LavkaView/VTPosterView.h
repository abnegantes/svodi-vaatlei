#pragma once
#include "CoreMinimal.h"

// Both hit testing and rendering use viewport pixels. A normalized offset
// preserves the reading position on resize and allows reaching the last line.
struct FVTPosterView {
 float Width,Height,X,Y,Fraction,Radius;
 FVector2D Close;
 FVTPosterView(float W,float H,bool Long){
  const float Aspect=Long?724.f/4896.f:1086.f/1448.f;
  Width=FMath::Min(W*.76f,H*(Long?.68f:.94f*Aspect));
  Height=FMath::Min(.94f*H,Width/Aspect);
  Fraction=FMath::Min(1.f,Height*Aspect/Width);
  X=(W-Width)*.5f; Y=(H-Height)*.5f;
  Radius=FMath::Min(.05f*W,FMath::Clamp(.033f*H,18.f,48.f));
  Close={X+Width+1.12f*Radius,Y+Radius};
 }
 bool Hit(FVector2D P)const{return (P-Close).SizeSquared()<=Radius*Radius;}
 float Scroll(float Current,float Pages)const{
  return Fraction>=.9999f?0.f:FMath::Clamp(Current+Pages*Fraction/(1-Fraction),0.f,1.f);
 }
};
