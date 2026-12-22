#pragma once
#if WITH_EDITOR
#include "VTRunSession.h"

// Isolated UI and storage tests need a return visit without changing their
// flask IDs or economy. vt.TestDayThree exercises the real first-day treatment.
struct FVTVisitFixture {
 static void ResolveTomas(UVTRunSession* S){S->Treatments.FindChecked(TEXT("T1")).Conditions[0].bResolved=true;}
 static bool Lloys(UVTRunSession* S,bool WithReturn=false){
  if(S->Visits().Day!=3||S->IsReagentUnlocked(EVTReagent::Sb))return false;
  if(WithReturn){
   const FName Id(TEXT("T1"));
   if(!S->Treatments.Contains(Id)||S->Treatments.FindChecked(Id).Status==EVTVisitStatus::Skipped)
    S->Treatments.Add(Id,FVTTreatmentState::BeginVisit(Id));
   S->Treatments.Remove(TEXT("T3"));
   auto& T=S->Treatments.FindChecked(Id);
   T.Status=EVTVisitStatus::Completed;
   T.Mizva=4;
   T.Conditions[0].bResolved=true;
  }
  return S->AdvanceReception(30)&&S->TryInviteVisitor()&&S->IsGuestDialogue()&&
   S->CurrentTreatment()->VisitId==TEXT("L3")&&!S->OpenAthanor()&&
   !S->IsReagentUnlocked(EVTReagent::Sb)&&S->TryEndVisit()&&S->IsReagentUnlocked(EVTReagent::Sb);
 }
};
#endif
