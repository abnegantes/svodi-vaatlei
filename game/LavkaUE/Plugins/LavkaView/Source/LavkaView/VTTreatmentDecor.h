#pragma once
#include "CoreMinimal.h"
#include "VTInspection.h"
#include "Rendering/DrawElements.h"

// Treatment artwork uses the original 1440 x 810 SVG viewBox.
// Pass a paint geometry with the same scale for the image and the line work.
struct FVTTreatmentAnchor {
 FName ParameterId;
 FVector2f Primary;
 FVector2f Plate;
 float Radius;
 FVector2f Secondary=FVector2f::ZeroVector;
 bool IsPair()const{return Secondary!=FVector2f::ZeroVector;}
};
const TArray<FVTTreatmentAnchor>& VTTreatmentAnchors();

struct FVTInspectionSelection {
 FVTInspectionView View;
 EVTDomain Area=EVTDomain::Body;
 int32 LastSelection[3]={INDEX_NONE,INDEX_NONE,INDEX_NONE};
 int32 Selected()const{return LastSelection[static_cast<int32>(Area)];}
 // Separate action range from the table buttons, heat keys and help.
 static constexpr int32 FirstAction=100;
 static constexpr int32 FirstArea=90;
 static bool IsArea(int32 Action){return Action>=FirstArea&&Action<FirstArea+3;}
 int32 Hit(FVector2f Local)const;
 static int32 Index(int32 Action){
  if(Action<FirstAction||!VTParameters().IsValidIndex(Action-FirstAction))return INDEX_NONE;
  return Action-FirstAction;
 }
 const FVTInspectionRow* Result()const{
  const int32 I=Selected();
  if(!View.Rows.IsValidIndex(I)||!VTParameters().IsValidIndex(I)||VTParameters()[I].Area!=Area)return nullptr;
  const auto& Row=View.Rows[I];
  return Row.bInspected&&!Row.Findings.IsEmpty()&&Row.Request.ParameterId==VTParameters()[I].Id?&Row:nullptr;
 }
 bool ShowsSocket()const{
  const auto* Row=Result();
  return Row&&!Row->StateLabel.IsEmpty();
 }
 void Refresh(const class UVTRunSession& Session);
 bool Select(class UVTRunSession& Session,int32 Action);
};

struct FVTTreatmentDecor {
 FSlateWindowElementList& List;
 const FPaintGeometry& Geometry;
 int32 Layer;
 static void PrepareFigure(TArray<FSlateBrush>& Brushes);
 static void PaintFigure(const FGeometry& G,FSlateWindowElementList& List,int32& Layer,
  const TArray<FSlateBrush>& Brushes,FVector2f Origin,float FrameScale,const FVTInspectionSelection& Selection,int32 Hovered,int32 Destination);
 void Form()const;
 void Section(float CenterX)const;
 void Indicator(const FVTTreatmentAnchor& Anchor,bool Active,bool Source=false,bool Connect=true)const;
private:
 void Line(FVector2f A,FVector2f B,FLinearColor Color,float Width=1.f)const;
 void Ring(FVector2f Center,float Radius,FLinearColor Color,float Width=1.f)const;
};
