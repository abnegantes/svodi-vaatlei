#pragma once
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Rendering/DrawElements.h"

// Both dialogs use the same copper circles and the same order: accept, cancel.
template<class GeometryFn,class ButtonFn>
static void VTConfirmButtons(FSlateWindowElementList& List,int32& Layer,GeometryFn Geo,ButtonFn Button,int32 Hot){
 const FLinearColor Cream(1,.79f,.51f);
 auto Box=[&](FVector2f Pos,FVector2f Size,const FSlateBrush& Brush){
  FSlateDrawElement::MakeBox(List,++Layer,Geo(Pos,Size),&Brush,ESlateDrawEffect::None,Brush.TintColor.GetSpecifiedColor());
 };
 static const FSlateRoundedBoxBrush Normal(FLinearColor(.094f,.018f,.013f),37.f,FLinearColor(.46f,.23f,.08f),2.f);
 static const FSlateRoundedBoxBrush Selected(FLinearColor(.22f,.053f,.023f),37.f,FLinearColor(1,.61f,.22f),3.f);
 for(int32 I=0;I<2;++I){
  const auto Pos=Button(I);
  Box(Pos,{74,74},Hot==I?Selected:Normal);
  auto Mark=[&](TArray<FVector2f> Points){
   FSlateDrawElement::MakeLines(List,++Layer,Geo(Pos,{36,36}),Points,ESlateDrawEffect::None,Cream,true,3.f);
  };
  if(I==0)Mark({{4,18},{13,27},{32,7}});
  else{Mark({{7,7},{29,29}});Mark({{7,29},{29,7}});}
 }
}
