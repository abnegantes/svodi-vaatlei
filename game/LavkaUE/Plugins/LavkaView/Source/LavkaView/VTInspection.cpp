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
  {TEXT("V2"),TEXT("V2.ForeignSignal"),TEXT("Вацлав чувствует чужой голод, жажду, боль и удушье. Его собственные органы здоровы.")},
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
  if(const auto* S=VTInspectionSymptomFor(C.ConditionId)){
   State.ObservedSymptomIds.Add(S->SymptomId);
   Book.ConfirmInspection(TCHAR_TO_UTF8(*State.VisitId.ToString()),TCHAR_TO_UTF8(*S->SymptomId.ToString()),{});
  }
 }
 // Reveal a domain summary only when its findings have been observed.
 for(const auto& P:VTParameters())if(P.Id==Request.ParameterId){
  bool Ready=true;
  for(const auto& C:State.Conditions){
   const auto* Def=VTConditionFor(C.ConditionId);
   const auto* Sym=VTInspectionSymptomFor(C.ConditionId);
   if(Def&&Def->Domain==P.Area&&(!Sym||!State.ObservedSymptomIds.Contains(Sym->SymptomId)))Ready=false;
  }
  if(Ready)Book.ConfirmInspection(TCHAR_TO_UTF8(*State.VisitId.ToString()),{},
   P.Area==EVTDomain::Body?"Body":P.Area==EVTDomain::Perception?"Perception":"Spirit");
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
   // After a successful transfer, show recovery at both ends of the route.
   if(C.CurrentParameterId!=P.Id){
    const auto* Def=VTConditionFor(C.ConditionId);
    if(!C.bResolved||!Def||Def->StartParameterId!=P.Id)continue;
   }
   if(C.bResolved){
    if(C.ConditionId==TEXT("T1"))
     Row.Findings.Emplace(TEXT("Дальние и внутренние звуки больше не перекрывают обычный слух."));
    else if(C.ConditionId==TEXT("B1"))
     Row.Findings.Emplace(TEXT("Каменная оболочка снята, рост остановлен, живая ткань сохранена."));
    else if(C.ConditionId==TEXT("V2"))
     Row.Findings.Emplace(TEXT("Чужие телесные ощущения исчезли. Вацлав снова ощущает только собственное тело."));
    else if(C.ConditionId==TEXT("K2"))
     Row.Findings.Emplace(TEXT("Полный вдох: стеклянная пыль снята, ткань лёгких выросла заново."));
    else{
     for(int32 I=State.Experiments.Num()-1;I>=0;--I){
      const auto& E=State.Experiments[I];
      if(E.ConditionId==C.ConditionId&&!E.Forecast.IsSet()&&E.ResultId==TEXT("Success")){
       Row.Findings.Add(E.Reaction);
       break;
      }
     }
    }
    continue;
   }
   const auto* S=VTInspectionSymptomFor(C.ConditionId);
   if(S&&State.ObservedSymptomIds.Contains(S->SymptomId)){
    if(const auto* Def=VTConditionFor(C.ConditionId)){
     if(C.CurrentParameterId!=Def->StartParameterId){
      if(C.ConditionId==TEXT("T3T"))Row.Findings.Emplace(TEXT("Здесь прощупывается слабое биение сердца."));
      else if(C.ConditionId==TEXT("M3D"))Row.Findings.Emplace(TEXT("Здесь по-прежнему ощущается присутствие чужих ролей."));
      else Row.Findings.Emplace(TEXT("Сюда переместилось нарушение. Его признаки сохраняются."));
     }else if(C.bTransferPerformed&&Def->TransferMode==EVTTransferMode::RestoreOwn){
      Row.Findings.Emplace(TEXT("Вацлав вновь чувствует только своё тело, но граница ещё неустойчива."));
     }else if((C.ConditionId==TEXT("B1")||C.ConditionId==TEXT("K2"))&&!C.Progress.IsEmpty()){
      // A forecast or a setback must not overwrite previously observed healing.
      for(int32 I=State.Experiments.Num()-1;I>=0;--I){
       const auto& Experience=State.Experiments[I];
       if(Experience.ConditionId==C.ConditionId&&!Experience.Forecast.IsSet()&&
          (Experience.ResultId==TEXT("Partial")||Experience.ResultId==TEXT("InsufficientDepth"))&&
          !Experience.Reaction.IsEmpty()){
        Row.Findings.Add(Experience.Reaction);
        break;
       }
      }
      if(Row.Findings.IsEmpty())Row.Findings.Emplace(S->Observation);
     }else Row.Findings.Emplace(S->Observation);
     Row.StateLabel=VTObservedState(Def->Disorder);
     Row.bMercuryNeedsDestination=Def->NeedsDestination();
    }
   }
  }
  if(Row.Findings.IsEmpty())Row.Findings.Emplace(TEXT("Без нарушений"));
 }
 return View;
}

bool UVTRunSession::TryApplyCompound(const FVTApplyRequest& R){
 if(!Queue.InTreatment()||!CanInspect()||!R.RequestId.IsValid()||R.VisitToken!=InspectionVisitToken||
    R.Slot<1||R.Slot>FVTAthanorState::LastRackSlot||!R.FlaskId)return false;
 auto& Patient=Treatments.FindChecked(Table.VisitId);
 if(Patient.Experiments.ContainsByPredicate([&](const FVTExperimentRecord& E){return E.RequestId==R.RequestId;}))return false;
 const auto& Flask=Table.Flasks[R.Slot];
 if(Flask.Id!=R.FlaskId||!Flask.Recipe.MixtureMask()||Flask.Heat<1||Flask.Heat>3)return false;
 for(auto Substance:Flask.Recipe.Cups)
  if(Substance!=EVTReagent::Empty&&!IsReagentUnlocked(Substance))return false;
 FName Condition=NAME_None;
 const uint8 Mask=Flask.Recipe.MixtureMask();
 FVTMizvaResult Result;
 FVTConditionState* Disease=nullptr;
 TOptional<FVTConditionState> Pending;
 if(R.bMizva){
  if(!R.Source.IsNone()||!R.Destination.IsNone())return false;
  Result=VTResolveMizva(Patient.Mizva,Mask,Flask.Heat);
 }else{
  if(!Patient.InspectedParameterIds.Contains(R.Source))return false;
  auto* C=Patient.Conditions.FindByPredicate([&](const FVTConditionState& Item){
   return !Item.bResolved&&Item.CurrentParameterId==R.Source;
  });
  if(!C)return false;
  Condition=C->ConditionId;
  const auto* Def=VTConditionFor(Condition);
  if(!Def||!Def->AcceptsRoute(R.Source,Mask,R.Destination))return false;
  if(Flask.Heat==1)Result=VTForecastCondition(*Def,*C,Patient.Mizva,Mask,R.Destination);
  else{
   Disease=C;
   Pending.Emplace(*C);
   Result=VTResolveCondition(*Def,Pending.GetValue(),Patient.Mizva,Mask,R.Destination,Flask.Heat);
  }
 }
 if(Result.Outcome==TEXT("PatientLost")||Result.Outcome==TEXT("InvalidTarget"))return false;
 FVTExperimentRecord Record;
 Record.RequestId=R.RequestId;
 Record.Mixture=Flask;
 Record.ConditionId=Condition;
 Record.SourceParameterId=R.Source;
 Record.DestinationParameterId=R.Destination;
 Record.ParameterAfter=Disease?Pending->CurrentParameterId:R.Source;
 Record.bRestoredOwn=Disease&&R.Destination.IsNone()&&!Disease->bTransferPerformed&&Pending->bTransferPerformed;
 Record.ResultId=Result.Outcome;
 Record.GraceBefore=Grace;
 Record.GraceAfter=Flask.Heat!=1&&Result.Outcome==TEXT("Success")?FMath::Max(0,Grace-1):Grace;
 Record.MizvaBefore=Patient.Mizva;
 Record.MizvaAfter=Flask.Heat==1?Patient.Mizva:Result.After;
 if(Flask.Heat==1){
  Record.PredictedMizva=Result.After;
  Record.Forecast=VTForecastFor(Result,Patient.Mizva,R.bMizva);
 }
 if(Flask.Heat!=1)Record.Reaction=VTReactionFor(Record,Disease,Pending.IsSet()?&Pending.GetValue():nullptr);
 if(!Table.Discard(R.Slot,R.FlaskId))return false;
 uint8 Useful=0;
 if(Disease){
  for(const auto& Pair:Pending->Progress)
   if(Pair.Value>Disease->Progress.FindRef(Pair.Key))Useful|=static_cast<uint8>(Pair.Key);
  const auto* Rule=VTConditionFor(Condition);
  if(Record.bRestoredOwn||(Rule&&Rule->TransferMode==EVTTransferMode::Required&&
     Record.ParameterAfter!=R.Source&&Rule->ValidDestinationIds.Contains(Record.ParameterAfter)))
   Useful|=static_cast<uint8>(EVTReagent::Hg);
  *Disease=MoveTemp(Pending.GetValue());
 }else if(R.bMizva){
  if(Record.MizvaBefore<3&&Record.MizvaAfter>Record.MizvaBefore)Useful=Mask&static_cast<uint8>(EVTReagent::Sal);
  if(Record.MizvaBefore>4&&Record.MizvaAfter<Record.MizvaBefore)Useful=Mask&static_cast<uint8>(EVTReagent::Hg);
 }
 Patient.Mizva=Record.MizvaAfter;
 if(Patient.Mizva==0)Patient.Status=EVTVisitStatus::Lost;
 const int32 NewGrace=Record.GraceAfter;
 Patient.Experiments.Add(MoveTemp(Record));
 BookExperiment(Patient.Experiments.Last(),Useful);
 // Notify listeners only after the history, patient and rack agree.
 if(NewGrace!=Grace)SetGrace(NewGrace);
 return true;
}
