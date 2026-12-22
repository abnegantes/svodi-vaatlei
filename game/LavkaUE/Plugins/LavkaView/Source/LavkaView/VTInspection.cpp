#include "VTRunSession.h"
#include "VTConditionRules.h"

namespace {
const TCHAR* VTObservedState(EVTDisorder Disorder){
 switch(Disorder){
  case EVTDisorder::Amplification:return TEXT("Усиление");
  case EVTDisorder::Hardening:return TEXT("Уплотнение");
  case EVTDisorder::Displacement:return TEXT("Смещение");
  case EVTDisorder::Damage:return TEXT("Повреждение");
  case EVTDisorder::ForeignContent:return TEXT("Чужое содержание");
  case EVTDisorder::TissueReplacement:return TEXT("Замена ткани");
  case EVTDisorder::Mixing:return TEXT("Смешение");
 }
 return TEXT("");
}
struct FVTInspectionSymptom {
 FName ConditionId;
 FName SymptomId;
 const TCHAR* Observation;
};

// SC-07. Only the session resolves symptoms, never accept a diagnosis from a widget.
const FVTInspectionSymptom* VTInspectionSymptomFor(FName Id){
 static const FVTInspectionSymptom Symptoms[]={
  {TEXT("T1"),TEXT("T1.Noise"),TEXT("За обычными голосами Томаш слышит далёкие разговоры и шум собственных органов.")},
  {TEXT("B1"),TEXT("B1.Crust"),TEXT("Каменная короста поднимается от обеих стоп. Кожа под ней живая и тёплая.")},
  {TEXT("V2"),TEXT("V2.ForeignSignal"),TEXT("Вацлав чувствует чужой голод, боль и удушье. Его собственные органы здоровы.")},
  {TEXT("K2"),TEXT("K2.Dust"),TEXT("В лёгких хрустит стеклянная пыль. Под ней живая, истончённая ткань не расправляется на вдохе.")},
  {TEXT("M3D"),TEXT("M3D.Roles"),TEXT("В памяти Миклаша всплывают чужие воспоминания. Своё имя он помнит.")},
  {TEXT("M3T"),TEXT("M3T.Masks"),TEXT("Вместе с голосом меняется и лицо. Каждая маска говорит по-своему.")},
  {TEXT("T3T"),TEXT("T3T.Heartbeat"),TEXT("У позвоночника бьётся сердце. Оно цело, но удары слабы.")},
  {TEXT("T3V"),TEXT("T3V.Flashes"),TEXT("Каждый звук вспыхивает перед глазами Томаша пятном света.")}
 };
 for(const auto& S:Symptoms)if(S.ConditionId==Id)return &S;
 return nullptr;
}
}

bool UVTRunSession::CanInspect()const{
 const auto* State=CurrentTreatment();
 return (Queue.InTreatment()||Queue.InAthanor()||Queue.Phase==FVTVisitQueue::EPhase::Talking)&&
  !IsDreaming()&&Grace<MaxGrace&&State&&State->Status==EVTVisitStatus::Active&&State->Mizva>0;
}

bool UVTRunSession::TryInspect(const FVTInspectionRequest& Request){
 if(!CanInspect()||Request.VisitToken!=InspectionVisitToken||
    !VTParameters().ContainsByPredicate([&](const FVTParameter& P){return P.Id==Request.ParameterId;}))return false;
 auto& State=Treatments.FindChecked(Table.VisitId);
 State.InspectedParameterIds.Add(Request.ParameterId);
 for(const auto& C:State.Conditions){
  if(C.bResolved||C.CurrentParameterId!=Request.ParameterId)continue;
  if(const auto* S=VTInspectionSymptomFor(C.ConditionId))State.ObservedSymptomIds.Add(S->SymptomId);
 }
 return true;
}

FVTInspectionView UVTRunSession::InspectionView()const{
 FVTInspectionView View;
 if(!CanInspect())return View;
 const auto& State=*CurrentTreatment();
 View.VisitId=State.VisitId;
 View.Mizva=State.Mizva;
 View.Rows.Reserve(VTParameters().Num());
 for(const auto& P:VTParameters()){
  auto& Row=View.Rows.AddDefaulted_GetRef();
  Row.Request={InspectionVisitToken,P.Id};
  Row.bInspected=State.InspectedParameterIds.Contains(P.Id);
  if(!Row.bInspected)continue;
  for(const auto& C:State.Conditions){
   if(C.bResolved||C.CurrentParameterId!=P.Id)continue;
   const auto* S=VTInspectionSymptomFor(C.ConditionId);
   if(S&&State.ObservedSymptomIds.Contains(S->SymptomId)){
    Row.Findings.Emplace(S->Observation);
    if(const auto* Def=VTConditionFor(C.ConditionId))Row.StateLabel=VTObservedState(Def->Disorder);
   }
  }
  if(Row.Findings.IsEmpty())Row.Findings.Emplace(TEXT("Без нарушений"));
 }
 return View;
}
