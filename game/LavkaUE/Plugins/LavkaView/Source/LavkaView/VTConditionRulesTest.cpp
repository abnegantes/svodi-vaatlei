#include "VTConditionRules.h"
#if WITH_EDITOR
#include "HAL/IConsoleManager.h"

namespace {
bool VTCheckConditionRules(){
 using R=EVTReagent;
 using M=EVTTransferMode;
 TSet<FName> Checked;
 for(const FName Visit:{FName(TEXT("T1")),FName(TEXT("B1")),FName(TEXT("V2")),FName(TEXT("K2")),FName(TEXT("M3")),FName(TEXT("T3"))}){
  const auto State=FVTTreatmentState::BeginVisit(Visit);
  for(auto C:State.Conditions){
   const auto* D=VTConditionFor(C.ConditionId);
   if(!D||D->RequiredDepth.Contains(R::Hg)||D->RequirementsMet(C)||Checked.Contains(C.ConditionId))return false;
   Checked.Add(C.ConditionId);
   if(!VTParameters().ContainsByPredicate([&](const FVTParameter& P){
    return P.Id==C.CurrentParameterId&&P.Area==D->Domain;
   }))return false;
   C.Progress=D->RequiredDepth;
   if(D->TransferMode==M::Required){
    if(D->ValidDestinationIds.Num()!=1||!D->CanTarget(C.CurrentParameterId,D->ValidDestinationIds[0]))return false;
    C.CurrentParameterId=D->ValidDestinationIds[0];
   }
   C.bTransferPerformed=D->TransferMode==M::Required||D->TransferMode==M::RestoreOwn;
   if(!D->RequirementsMet(C)||D->MissingPreparation(C))return false;
   for(const auto& Rule:D->MissingRules){
    FVTConditionState Test(C.ConditionId,D->StartParameterId);
    for(const auto Trigger:Rule.TriggerSubstances){
     if(Trigger==R::Hg)Test.bTransferPerformed=true;
     else Test.Progress.Add(Trigger,1);
    }
    const auto* Missing=D->MissingPreparation(Test);
    if(!Missing||(Rule.Outcome==EVTMissingOutcome::Worse&&Missing->Outcome!=Rule.Outcome))return false;
   }
  }
 }
 if(Checked.Num()!=8||VTConditionFor(NAME_None)||VTConditionFor(TEXT("M3")))return false;
 const auto* Hearing=VTConditionFor(TEXT("T1"));
 const auto* Sight=VTConditionFor(TEXT("T3V"));
 if(!Hearing->IsOverdeep(R::Orp,2)||Hearing->IsOverdeep(R::Orp,1)||!Sight->IsOverdeep(R::S,2)||
    !Hearing->HarmfulSubstances.Contains(R::S)||!Sight->HarmfulSubstances.Contains(R::Sal))return false;
 const auto* Legs=VTConditionFor(TEXT("B1"));
 FVTConditionState B(TEXT("B1"),TEXT("Legs"));
 B.Progress={{R::Sal,1},{R::Orp,1},{R::S,1}};
 if(Legs->RequirementsMet(B)||Legs->MissingPreparation(B))return false;
 B.Progress={{R::Sal,1},{R::Orp,2},{R::S,2}};
 if(!Legs->RequirementsMet(B))return false;
 const auto* Own=VTConditionFor(TEXT("V2"));
 FVTConditionState V(TEXT("V2"),TEXT("Internal"));
 V.Progress.Add(R::Sal,1);
 if(Own->RequirementsMet(V)||!Own->CanTarget(V.CurrentParameterId,NAME_None)||
    Own->CanTarget(V.CurrentParameterId,TEXT("Pain")))return false;
 V.bTransferPerformed=true;
 if(!Own->RequirementsMet(V)||VTConditionFor(TEXT("K2"))->TransferMode!=M::Harmful||
    VTConditionFor(TEXT("M3T"))->TransferMode!=M::Neutral)return false;
 const auto* Memory=VTConditionFor(TEXT("M3D"));
 FVTConditionState Roles(TEXT("M3D"),TEXT("Memory"));
 Roles.Progress={{R::Sb,2},{R::Sal,1},{R::Orp,2}};
 if(!Memory->RequirementsMet(Roles)||Memory->MissingPreparation(Roles))return false;
 Roles.Progress.Remove(R::Orp);
 Roles.bTransferPerformed=true;
 if(!Memory->CanTarget(TEXT("Memory"),TEXT("Emotions"))||Memory->CanTarget(TEXT("Memory"),TEXT("Chest"))||
    Memory->CanTarget(TEXT("Memory"),TEXT("Memory")))return false;
 Roles.CurrentParameterId=TEXT("Emotions");
 if(Memory->RequirementsMet(Roles))return false;
 Roles.CurrentParameterId=TEXT("Sleep");
 if(!Memory->RequirementsMet(Roles)||Memory->MissingPreparation(Roles))return false;
 const auto* Heart=VTConditionFor(TEXT("T3T"));
 FVTConditionState H(TEXT("T3T"),TEXT("Chest"));
 H.Progress={{R::Sal,1},{R::S,2}};
 if(Heart->RequirementsMet(H))return false;
 H.bTransferPerformed=true;
 if(!Heart->RequirementsMet(H))return false;
 H.CurrentParameterId=TEXT("Back");
 return !Heart->RequirementsMet(H);
}
static FAutoConsoleCommand VTConditionRulesTest(TEXT("vt.TestConditionRules"),
 TEXT("Check hidden condition definitions, prerequisites, depth and transfers."),
 FConsoleCommandDelegate::CreateLambda([](){
  if(VTCheckConditionRules()){UE_LOG(LogTemp,Display,TEXT("VT_CONDITION_RULES_OK"));}
  else {UE_LOG(LogTemp,Error,TEXT("VT_CONDITION_RULES_FAILED"));}
 }));
}
#endif
