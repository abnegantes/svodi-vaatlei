#pragma once
#include "CoreMinimal.h"
#include "VTBackButton.h"

// Same optical scale as the 1600 x 900 counter layouts. Match the first
// camera's vertical framing on wider displays, keep text clear on narrow ones.
struct FVTDialogueLayout {
 static constexpr int32 BackIndex=4;
 FBox2f Back;
 float S,X,Y,NameY,RowHeight,Width,TextScale;
 FVTDialogueLayout(float W,float H){
  S=H/900.f;
  const float B=H/1080.f;
  Back=FBox2f(FVector2f(60*B,H-125*B),FVector2f(282*B,H-55*B));
  // Ruta-Dialogue: preserve the left margin at 1600x900. Compress only the left column.
  TextScale=FMath::Max(0.f,FMath::Min(S,(W*.5f-222*S)/578.f));
  X=FMath::Max(.025f*W,W*.5f-226*S-413*TextScale);
  RowHeight=62*S;
  // Center the full column between the name and the last reply.
  const float NameToList=116*S;
  NameY=(H-NameToList-3.5f*RowHeight)*.5f;
  Y=NameY+NameToList;
  Width=413*TextScale;
 }
 int32 Hit(FVector2D P)const{
  if(FVTBackButton::Hit(FVector2f(P),Back))return BackIndex;
  if(P.X<X||P.X>=X+Width||P.Y<Y||P.Y>=Y+4*RowHeight||RowHeight<=0)return INDEX_NONE;
  return FMath::FloorToInt((P.Y-Y)/RowHeight);
 }
};
