#pragma once
#include "VTTreatmentState.h"

enum class EVTDomain : uint8 { Body, Perception, Spirit };
struct FVTParameter {
 EVTDomain Area;
 FName Id;
 const TCHAR* Label;
};

// Stable UI order. Mizva is a separate numeric target, never a transfer sector.
inline const TArray<FVTParameter>& VTParameters(){
 using A=EVTDomain;
 static const TArray<FVTParameter> Rows={
  {A::Body,TEXT("Head"),TEXT("Голова")},
  {A::Body,TEXT("Chest"),TEXT("Грудь")},
  {A::Body,TEXT("Abdomen"),TEXT("Живот")},
  {A::Body,TEXT("Back"),TEXT("Спина")},
  {A::Body,TEXT("Skin"),TEXT("Кожа")},
  {A::Body,TEXT("Arms"),TEXT("Руки")},
  {A::Body,TEXT("Legs"),TEXT("Ноги")},
  {A::Perception,TEXT("Vision"),TEXT("Зрение")},
  {A::Perception,TEXT("Hearing"),TEXT("Слух")},
  {A::Perception,TEXT("Smell"),TEXT("Обоняние")},
  {A::Perception,TEXT("Taste"),TEXT("Вкус")},
  {A::Perception,TEXT("Touch"),TEXT("Осязание")},
  {A::Perception,TEXT("Pain"),TEXT("Боль")},
  {A::Perception,TEXT("Temperature"),TEXT("Температура")},
  {A::Perception,TEXT("Balance"),TEXT("Равновесие")},
  {A::Perception,TEXT("Internal"),TEXT("Внутренние ощущения")},
  {A::Spirit,TEXT("Memory"),TEXT("Память")},
  {A::Spirit,TEXT("Sleep"),TEXT("Сон")},
  {A::Spirit,TEXT("Attachment"),TEXT("Привязанность")},
  {A::Spirit,TEXT("Emotions"),TEXT("Эмоции")}
 };
 return Rows;
}

struct FVTInspectionRequest {
 FGuid VisitToken;
 FName ParameterId;
};
struct FVTApplyRequest {
 FGuid RequestId,VisitToken;
 int32 Slot=INDEX_NONE;
 uint64 FlaskId=0;
 bool bMizva=false;
 FName Source,Destination;
};
struct FVTInspectionRow {
 bool bMercuryNeedsDestination=false;
 FVTInspectionRequest Request;
 bool bInspected=false;
 FString StateLabel; // Only the observed disorder, never its recipe.
 TArray<FString> Findings; // Empty until inspected. No recipe, progress or condition IDs.
};
struct FVTInspectionView {
 FName VisitId;
 int32 Mizva=INDEX_NONE;
 TArray<FVTInspectionRow> Rows;
 int32 Count(EVTDomain Area)const{
  int32 N=0;
  for(int32 I=0;I<Rows.Num();++I)
   if(Rows[I].bInspected&&VTParameters()[I].Area==Area)++N;
  return N;
 }
};
