#pragma once
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Rendering/DrawElements.h"

// Use the same copper control for standalone close and confirm/cancel pairs.
template<class GeometryFn>
static void VTConfirmControl(FSlateWindowElementList& List,int32& Layer,GeometryFn Geo,FVector2f Pos,bool Accept,bool Hot,float Diameter){
 const FLinearColor Cream(1,.79f,.51f);
 const FSlateRoundedBoxBrush Brush(Hot?FLinearColor(.22f,.053f,.023f):FLinearColor(.094f,.018f,.013f),
  Diameter*.5f,Hot?FLinearColor(1,.61f,.22f):FLinearColor(.46f,.23f,.08f),Hot?3.f:2.f);
 FSlateDrawElement::MakeBox(List,++Layer,Geo(Pos,{Diameter,Diameter}),&Brush,ESlateDrawEffect::None,Brush.TintColor.GetSpecifiedColor());
 const float Scale=Diameter/74.f;
 auto Mark=[&](TArray<FVector2f> Points){
  for(auto& Point:Points)Point*=Scale;
  FSlateDrawElement::MakeLines(List,++Layer,Geo(Pos,{36*Scale,36*Scale}),Points,ESlateDrawEffect::None,Cream,true,3.f*Scale);
 };
 if(Accept)Mark({{4,18},{13,27},{32,7}});
 else{Mark({{7,7},{29,29}});Mark({{7,29},{29,7}});}
}

template<class GeometryFn,class ButtonFn>
static void VTConfirmButtons(FSlateWindowElementList& List,int32& Layer,GeometryFn Geo,ButtonFn Button,int32 Hot){
 for(int32 I=0;I<2;++I)VTConfirmControl(List,Layer,Geo,Button(I),I==0,Hot==I,74.f);
}
