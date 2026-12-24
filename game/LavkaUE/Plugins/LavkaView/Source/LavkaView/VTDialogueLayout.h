#pragma once
#include "CoreMinimal.h"
#include "VTBackButton.h"

// Keep paint, pointer and scroll geometry in the same 1600 x 900 space.
struct FVTDialogueLayout {
 static constexpr int32 BackIndex=4, VisibleLines=3;
 FBox2f Back,Paper,Track;
 float S,X,Y,RowHeight,Width,Left,Top;
 int32 Rows;
 FVTDialogueLayout(float W,float H,bool Guest=false):Rows(Guest?3:4){
  S=FMath::Min(W/1600.f,H/900.f);
  Left=W*.5f-570*S;
  Top=H-258*S;
  Paper=FBox2f({Left,Top},{Left+1236*S,Top+238*S});
  Back=FBox2f({Left-194*S,H-104*S},{Left-25*S,H-51*S});
  Track=FBox2f({Left+693*S,Top+100*S},{Left+723*S,Top+198*S});
  X=Left+759*S;
  Width=422*S;
  RowHeight=168*S/Rows;
  Y=Top+36*S;
 }
 float Thumb(int32 Count)const{
  return Track.GetSize().Y*FMath::Max(.2f,float(VisibleLines)/FMath::Max(Count,VisibleLines));
 }
 // Guest rows use the same action IDs as the patient menu, skipping treatment.
 int32 Action(int32 Row)const{
  if(Row==Rows)return BackIndex;
  return Rows==3&&Row>0?Row+1:Row;
 }
 int32 Step(int32 Current,int32 Direction)const{
  for(int32 I=0;I<=Rows;++I)
   if(Action(I)==Current)return Action((I+Direction+Rows+1)%(Rows+1));
  return 0;
 }
 int32 Hit(FVector2D P)const{
  if(FVTBackButton::Hit(FVector2f(P),Back))return BackIndex;
  if(P.X<X||P.X>=X+Width||P.Y<Y||P.Y>=Y+Rows*RowHeight||RowHeight<=0)return INDEX_NONE;
  return Action(FMath::Clamp(FMath::FloorToInt((P.Y-Y)/RowHeight),0,Rows-1));
 }
};
