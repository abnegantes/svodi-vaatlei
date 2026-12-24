#include "VTBookView.h"
#include "VTConditionRules.h"
#include "VTVisitFixture.h"
#if WITH_EDITOR
#include "HAL/IConsoleManager.h"
#include "VTRunSession.h"
#include "Engine/GameInstance.h"

namespace {
bool VTCheckLostVisit(){
 auto* S=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 S->CreateNewRun();
 if(!S->TryCompleteIntro())return false;
 for(int32 Day=1;Day<3;++Day)
  if(!S->TryRest()||!S->TryFinishOfferings()||!S->TryCompleteNightmare())return false;
 if(!FVTVisitFixture::Lloys(S))return false;
 if(!S->AdvanceReception(30)||!S->TryInviteVisitor()||!S->OpenAthanor())return false;
 for(int32 Slot=1;Slot<=3;++Slot)
  if(!S->TrySetCup(0,EVTReagent::Sb)||!S->TryIgnite(Slot==1?1:2)||!S->TryStoreCompound(Slot))return false;
 if(!S->OpenTreatment())return false;
 const auto View=S->InspectionView();
 const auto* Memory=View.Rows.FindByPredicate([](const FVTInspectionRow& Row){return Row.Request.ParameterId==TEXT("Memory");});
 if(!Memory||!S->TryInspect(Memory->Request))return false;
 const auto* Patient=S->CurrentTreatment();
 const int32 GraceBefore=S->GetGrace(),ResidueBefore=S->GetResidue();
 FVTApplyRequest Request;
 Request.VisitToken=Memory->Request.VisitToken;
 Request.Source=Memory->Request.ParameterId;
 for(int32 Slot=1;Slot<=3;++Slot){
  Request.RequestId=FGuid::NewGuid();
  Request.Slot=Slot;
  Request.FlaskId=S->Athanor().Flasks[Slot].Id;
  if(!S->TryApplyCompound(Request)||S->TryApplyCompound(Request)||Patient->Experiments.Num()!=Slot||
     Patient->Mizva!=3-Slot||Patient->Experiments.Last().ResultId!=TEXT("MizvaBlocked"))return false;
 }
 return Patient->Status==EVTVisitStatus::Lost&&S->GetGrace()==GraceBefore&&S->GetResidue()==ResidueBefore&&
  !S->CloseTreatment(FVTVisitQueue::EPhase::Athanor)&&!S->CloseTreatment(FVTVisitQueue::EPhase::Talking)&&
  S->TryEndVisit()&&!S->TryEndVisit()&&Patient->Status==EVTVisitStatus::Lost&&
  !S->CurrentTreatment()&&S->GetCuredPatients()==0&&S->Visits().Phase==FVTVisitQueue::EPhase::Free;
}

bool VTCheckDirectMizva(){
 using R=EVTReagent;
 // Expected outcomes indexed by the initial and resulting levels.
 const TCHAR* Outcomes[]={
  TEXT("LLLLLL"),TEXT("WNPSSP"),TEXT("WWNSSP"),
  TEXT("WWWNPW"),TEXT("WWWPNW"),TEXT("WWPSSN")
 };
 for(int32 Level=0;Level<=5;++Level){
  for(uint8 Mask=1;Mask<=31;++Mask){
   for(int32 Heat=1;Heat<=3;++Heat){
    const int32 Balance=((Mask&2)!=0)-((Mask&8)!=0);
    const int32 Delta=Balance*(Heat==3?2:1)-((Mask&21)!=0);
    const int32 Expected=Level?FMath::Clamp(Level+Delta,0,5):0;
    const auto Result=VTResolveMizva(Level,Mask,Heat);
    const TCHAR Key=Outcomes[Level][Expected];
    const FName Id=Key=='L'?TEXT("PatientLost"):Key=='N'?TEXT("NoEffect"):Key=='P'?TEXT("Partial"):
     Key=='S'?TEXT("Success"):TEXT("Worse");
    if(Result.After!=Expected||Result.Outcome!=Id)return false;
   }
  }
 }
 auto* S=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 S->CreateNewRun();
 if(!S->TryCompleteIntro())return false;
 for(int32 Day=1;Day<3;++Day)
  if(!S->TryRest()||!S->TryFinishOfferings()||!S->TryCompleteNightmare())return false;
 if(!FVTVisitFixture::Lloys(S))return false;
 if(!S->AdvanceReception(30)||!S->TryInviteVisitor()||!S->OpenAthanor())return false;
 for(int32 Slot=1;Slot<=3;++Slot){
  if(!S->TrySetCup(0,R::Sal)||(Slot==2&&!S->TrySetCup(1,R::Sb))||
     !S->TryIgnite(Slot==1?1:Slot==2?3:2)||!S->TryStoreCompound(Slot))return false;
 }
 if(!S->OpenTreatment())return false;
 const auto View=S->InspectionView();
 if(View.Rows.IsEmpty()||View.Mizva!=2)return false;
 const int32 Residue=S->GetResidue();
 FVTApplyRequest Request;
 Request.VisitToken=View.Rows[0].Request.VisitToken;
 Request.bMizva=true;
 for(int32 Slot=1;Slot<=3;++Slot){
  Request.RequestId=FGuid::NewGuid();
  Request.Slot=Slot;
  Request.FlaskId=S->Athanor().Flasks[Slot].Id;
  Request.Destination=TEXT("Sleep");
  if(S->TryApplyCompound(Request)||S->Athanor().Flasks[Slot].Id!=Request.FlaskId)return false;
  Request.Destination=NAME_None;
  if(!S->TryApplyCompound(Request)||S->TryApplyCompound(Request)||S->Athanor().Flasks[Slot].Filled())return false;
  const auto* State=S->CurrentTreatment();
  if(State->Experiments.Num()!=Slot||State->Mizva!=Slot+1||S->GetResidue()!=Residue||
     S->GetGrace()!=(Slot==1?6:5)||State->bCountedAsSuccess)return false;
  const auto& Entry=State->Experiments.Last();
  if(Entry.MizvaAfter!=State->Mizva||Entry.GraceAfter!=S->GetGrace()||
     Entry.PredictedMizva!=(Slot==1?3:INDEX_NONE)||Entry.ResultId!=(Slot==3?TEXT("Partial"):TEXT("Success")))return false;
  for(const auto& C:State->Conditions)if(C.bResolved||!C.Progress.IsEmpty())return false;
 }
 return true;
}

bool VTCheckConditionRules(){
 if(!VTCheckDirectMizva())return false;
 UE_LOG(LogTemp,Display,TEXT("VT_MIZVA_DIRECT_OK 558"));
 if(!VTCheckLostVisit())return false;
 UE_LOG(LogTemp,Display,TEXT("VT_MIZVA_LOST_OK"));
 for(int32 Level=0;Level<=5;++Level){
  for(uint8 Mask=1;Mask<=31;++Mask){
   const auto Result=VTCheckMizvaGate(Level,Mask);
   const bool Penalty=Level==1||(Level==2&&((Mask&8)||(Mask&1)));
   const FName Expected=Level==0?TEXT("PatientLost"):Penalty||Level==5?TEXT("MizvaBlocked"):TEXT("Applied");
   if(Result.Outcome!=Expected||Result.After!=Level-(Penalty?1:0))return false;
  }
 }
 UE_LOG(LogTemp,Display,TEXT("VT_MIZVA_GATE_OK 186"));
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

#if WITH_EDITOR
namespace {
bool VTCheckForecast(){
 using F=EVTForecast;
 using R=EVTReagent;
 struct FCase {
  const TCHAR* Id;
  int32 Level;
  TArray<R> Recipe;
  F Expected;
  const TCHAR* Destination=nullptr;
 };
 const FCase Cases[]={
  {TEXT("T1"),4,{R::Sal},F::Better},
  {TEXT("T1"),4,{R::Orp},F::Worse},
  {TEXT("T1"),4,{R::Sal,R::Orp},F::Better},
  {TEXT("T1"),4,{R::Sal,R::Orp,R::S},F::Worse},
  {TEXT("T1"),5,{R::Sal},F::Same},
  {TEXT("T1"),1,{R::Sal},F::Worse},
  {TEXT("B1"),4,{R::Sal,R::Orp,R::S},F::Better},
  {TEXT("B1"),4,{R::S},F::Worse},
  {TEXT("V2"),3,{R::Orp},F::Same},
  {TEXT("V2"),3,{R::Hg,R::Sal},F::Better},
  {TEXT("K2"),4,{R::Hg},F::Worse},
  {TEXT("K2"),4,{R::S},F::Better},
  {TEXT("M3D"),2,{R::Sb},F::Worse},
  {TEXT("M3D"),3,{R::Hg},F::Worse,TEXT("Emotions")},
  {TEXT("M3D"),3,{R::Sb,R::Sal,R::Hg},F::Better,TEXT("Sleep")},
  {TEXT("M3T"),3,{R::Hg},F::Same},
  {TEXT("T3T"),3,{R::S},F::Worse},
  {TEXT("T3T"),3,{R::Sal,R::Hg,R::S},F::Better,TEXT("Chest")},
  {TEXT("T3V"),3,{R::S},F::Worse},
  {TEXT("T3V"),3,{R::S,R::Sb},F::Better}
 };
 for(const auto& Example:Cases){
  const auto* Def=VTConditionFor(Example.Id);
  if(!Def)return false;
  FVTConditionState State(Def->ConditionId,Def->StartParameterId);
  uint8 Mask=0;
  for(R Substance:Example.Recipe)Mask|=static_cast<uint8>(Substance);
  const FName Destination=Example.Destination?FName(Example.Destination):NAME_None;
  const auto Result=VTForecastCondition(*Def,State,Example.Level,Mask,Destination);
  if(VTForecastFor(Result,Example.Level,false)!=Example.Expected||State.bResolved||
     State.bTransferPerformed||!State.Progress.IsEmpty()||State.CurrentParameterId!=Def->StartParameterId){
   UE_LOG(LogTemp,Error,TEXT("VT_PROBE_CASE_FAILED %s %d"),Example.Id,int32(Mask));
   return false;
  }
 }
 const auto& Heart=*VTConditionFor(TEXT("T3T"));
 FVTConditionState Started(Heart.ConditionId,Heart.StartParameterId);
 Started.Progress.Add(R::Sal,1);
 auto Move=[&](FName Dest){return VTForecastCondition(Heart,Started,3,static_cast<uint8>(R::Hg),Dest);};
 if(Move(TEXT("Chest")).Outcome!=TEXT("Partial")||Move(TEXT("Legs")).Outcome!=TEXT("NoEffect")||
    Started.bTransferPerformed||Started.CurrentParameterId!=Heart.StartParameterId)return false;
 const auto& Ear=*VTConditionFor(TEXT("T1"));
 FVTConditionState Prior(Ear.ConditionId,Ear.StartParameterId);
 Prior.Progress.Add(R::Sal,1);
 if(VTForecastCondition(Ear,Prior,4,2,NAME_None).Outcome!=TEXT("NoEffect")||
    VTForecastCondition(Ear,Prior,4,4,NAME_None).Outcome!=TEXT("Success")||Prior.Progress.Num()!=1)return false;
 for(int32 M=1;M<=5;++M)for(uint8 Mask=1;Mask<=31;++Mask){
  const auto Result=VTResolveMizva(M,Mask,1);
  auto Distance=[](int32 X){return FMath::Abs(2*X-7);};
  const int32 Delta=Distance(Result.After)-Distance(M);
  if(VTForecastFor(Result,M,true)!=(Delta<0?F::Better:Delta>0?F::Worse:F::Same))return false;
 }
 return true;
}

bool VTCheckProbeSession(){
 using R=EVTReagent;
 auto* S=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 S->CreateNewRun();
 if(!S->TryCompleteIntro()||!S->AdvanceReception(30)||!S->TryInviteVisitor()||!S->OpenAthanor())return false;
 const R Substances[]={R::Sal,R::Orp,R::S};
 const TCHAR* Expected[]={TEXT("Лучше"),TEXT("Хуже"),TEXT("Хуже")};
 for(int32 I=0;I<3;++I)
  if(!S->TrySetCup(0,Substances[I])||!S->TryIgnite(1)||!S->TryStoreCompound(I+1))return false;
 if(!S->OpenTreatment())return false;
 const auto View=S->InspectionView();
 const auto* Ear=View.Rows.FindByPredicate([](const FVTInspectionRow& Row){return Row.Request.ParameterId==TEXT("Hearing");});
 if(!Ear||!S->TryInspect(Ear->Request))return false;
 for(int32 I=0;I<3;++I){
  FVTApplyRequest Req;
  Req.VisitToken=Ear->Request.VisitToken;
  Req.RequestId=FGuid::NewGuid();
  Req.Source=Ear->Request.ParameterId;
  Req.Slot=I+1;
  Req.FlaskId=S->Athanor().Flasks[Req.Slot].Id;
  if(!S->TryApplyCompound(Req)||S->TryApplyCompound(Req)||S->Athanor().Flasks[Req.Slot].Filled())return false;
  const auto& State=*S->CurrentTreatment();
  if(State.Experiments.Num()!=I+1||State.Mizva!=4||State.Status!=EVTVisitStatus::Active||
     State.bCountedAsSuccess||S->GetGrace()!=3||S->GetResidue()!=3||State.Conditions.Num()!=1)return false;
  const auto& C=State.Conditions[0];
  const auto& Entry=State.Experiments.Last();
  if(!C.Progress.IsEmpty()||C.bResolved||C.bTransferPerformed||C.CurrentParameterId!=Req.Source||
     !Entry.Forecast.IsSet()||Entry.OutcomeLabel()!=Expected[I]||Entry.Mixture.Id!=Req.FlaskId)return false;
 }
 return true;
}
static FAutoConsoleCommand VTProbeTest(TEXT("vt.TestProbe"),TEXT("Forecast rules and flask consumption"),
 FConsoleCommandDelegate::CreateLambda([](){
  if(VTCheckForecast()&&VTCheckProbeSession()){UE_LOG(LogTemp,Display,TEXT("VT_PROBE_OK"));}
  else {UE_LOG(LogTemp,Error,TEXT("VT_PROBE_FAILED"));}
 }));
}
#endif

#if WITH_EDITOR
namespace {
using FireReagent=EVTReagent;
static UVTRunSession* VTFirstDayPatient(bool Second){
 auto* S=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 S->CreateNewRun();
 if(!S->TryCompleteIntro())return nullptr;
 if(Second&&(!S->AdvanceReception(30)||!S->TryInviteVisitor()||!S->TryEndVisit()))return nullptr;
 if(!S->AdvanceReception(30)||!S->TryInviteVisitor()||!S->OpenAthanor())return nullptr;
 return S;
}

static bool VTFireApply(UVTRunSession& S,int32 Heat,const TArray<FireReagent>& Recipe,FName Outcome,int32 Index=0,FName Destination=NAME_None){
 if(S.Visits().InTreatment()&&!S.CloseTreatment(FVTVisitQueue::EPhase::Athanor))return false;
 for(int32 I=0;I<Recipe.Num();++I)if(!S.TrySetCup(I,Recipe[I]))return false;
 if(!S.TryIgnite(Heat)||!S.TryStoreCompound(1)||!S.OpenTreatment())return false;
 const auto* Patient=S.CurrentTreatment();
 const FName Source=Index==INDEX_NONE?NAME_None:Patient->Conditions[Index].CurrentParameterId;
 const auto View=S.InspectionView();
 const auto* Row=View.Rows.FindByPredicate([Source](const FVTInspectionRow& Item){return Item.Request.ParameterId==Source;});
 if(View.Rows.IsEmpty()||(!Source.IsNone()&&(!Row||!S.TryInspect(Row->Request))))return false;
 FVTApplyRequest Req;
 Req.VisitToken=View.Rows[0].Request.VisitToken;
 Req.bMizva=Source.IsNone();
 Req.Destination=Destination;
 Req.RequestId=FGuid::NewGuid();
 Req.Slot=1;
 Req.FlaskId=S.Athanor().Flasks[1].Id;
 Req.Source=Source;
 const int32 Count=Patient->Experiments.Num(),Grace=S.GetGrace();
 if(!S.TryApplyCompound(Req)||S.TryApplyCompound(Req)||S.Athanor().Flasks[1].Filled()||
    Patient->Experiments.Num()!=Count+1)return false;
 const auto& Last=Patient->Experiments.Last();
 return Last.ResultId==Outcome&&Last.GraceBefore==Grace&&Last.GraceAfter==S.GetGrace()&&
  S.GetGrace()==Grace-(Outcome==TEXT("Success")?1:0)&&!Last.Forecast.IsSet()&&Last.Mixture.Id==Req.FlaskId;
}

static bool VTCheckBook(){
 using R=FireReagent;
 auto* S=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 S->CreateNewRun();
 const FString First=TEXT("Vision.Day01_Image.Text"),Salt=TEXT("Reagent.Sal.Description");
 const FString Effect=TEXT("Compound.T1.Orp_Sal.Effect");
 if(VTBuildBookView(*S).Num()!=18||S->MarkBookRead(First)||!S->TryCompleteIntro()||
    !S->MarkBookRead(First)||S->MarkBookRead(First)||!S->IsBookRead(First))return false;
 if(!S->AdvanceReception(30)||!S->TryInviteVisitor()||!S->HasBookPart(TEXT("Visit.T1.Meeting")))return false;
 S->BookDialogue(0);
 if(!S->HasBookPart(TEXT("Visit.T1.Request"))||!S->OpenAthanor()||S->HasBookPart(Effect))return false;
 if(!VTFireApply(*S,2,{R::Orp,R::Sal},TEXT("Success"))||!S->HasBookPart(Effect)||
    !S->HasBookPart(TEXT("Visit.T1.T1.Symptom"))||!S->HasBookPart(TEXT("Visit.T1.Perception"))||
    S->HasBookPart(TEXT("Visit.T1.Body"))||S->HasBookPart(Salt))return false;
 const auto* Example=S->BookExample(Effect);
 if(!Example||Example->SourceParameterId!=TEXT("Hearing")||Example->Mixture.Heat!=2)return false;
 if(!S->CloseTreatment(FVTVisitQueue::EPhase::Talking))return false;
 S->BookDialogue(3);
 if(!S->HasBookPart(TEXT("Visit.T1.Cured"))||!S->TryEndVisit()||!S->BookExample(Effect))return false;
 S->CreateNewRun();
 return !S->IsBookRead(First)&&!S->BookExample(Effect)&&VTBuildBookView(*S).Num()==18;
}
static FAutoConsoleCommand VTBookTest(TEXT("vt.TestBook"),TEXT("Journal integration and session reset"),
 FConsoleCommandDelegate::CreateLambda([](){
  if(VTCheckBook()){UE_LOG(LogTemp,Display,TEXT("VT_BOOK_OK"));}
  else {UE_LOG(LogTemp,Error,TEXT("VT_BOOK_FAILED"));}
 }));

static bool VTStrongFire(){
 using R=FireReagent;
 auto* B=VTFirstDayPatient(true);
 if(!B||!VTFireApply(*B,3,{R::Sal,R::Orp,R::S},TEXT("Success")))return false;
 const auto& Legs=B->CurrentTreatment()->Conditions[0];
 if(!Legs.bResolved||Legs.Progress.FindRef(R::Sal)!=1||Legs.Progress.FindRef(R::Orp)!=2||
    Legs.Progress.FindRef(R::S)!=2||B->GetGrace()!=2||B->CurrentTreatment()->Mizva!=4)return false;
 auto* T=VTFirstDayPatient(false);
 if(!T||!VTFireApply(*T,3,{R::Sal,R::Orp},TEXT("Worse"))||T->CurrentTreatment()->Mizva!=3||
    !T->CurrentTreatment()->Conditions[0].Progress.IsEmpty())return false;
 if(!VTFireApply(*T,3,{R::Sal},TEXT("Partial"))||!VTFireApply(*T,3,{R::S,R::Orp},TEXT("Worse")))return false;
 const auto& Ear=T->CurrentTreatment()->Conditions[0];
 if(Ear.bResolved||Ear.Progress.Num()!=1||Ear.Progress.FindRef(R::Sal)!=1||T->CurrentTreatment()->Mizva!=2)return false;
 auto M=FVTTreatmentState::BeginVisit(TEXT("M3"));
 auto Apply=[](FVTConditionState& C,uint8 Mask){
  return VTResolveCondition(*VTConditionFor(C.ConditionId),C,3,Mask,NAME_None,3);
 };
 if(Apply(M.Conditions[0],1|2|4).Outcome!=TEXT("Success")||!M.Conditions[0].bResolved||
    M.Conditions[1].bResolved||!M.Conditions[1].Progress.IsEmpty()||
    Apply(M.Conditions[0],1|2|4).Outcome!=TEXT("NoEffect"))return false;
 if(Apply(M.Conditions[1],1|2|4|16).Outcome!=TEXT("Success"))return false;
 auto Sight=FVTTreatmentState::BeginVisit(TEXT("T3")).Conditions[1];
 return Apply(Sight,1|16).Outcome==TEXT("Worse")&&Sight.Progress.IsEmpty();
}
static FAutoConsoleCommand VTStrongTest(TEXT("vt.TestStrongFire"),TEXT("Strong treatment and excess depth"),
 FConsoleCommandDelegate::CreateLambda([](){
  if(VTStrongFire()){UE_LOG(LogTemp,Display,TEXT("VT_STRONG_FIRE_OK"));}
  else {UE_LOG(LogTemp,Error,TEXT("VT_STRONG_FIRE_FAILED"));}
 }));
}
#endif

#if WITH_EDITOR
namespace {
static UVTRunSession* VTDayTwoPatient(int32 Slot){
 auto* S=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 S->CreateNewRun();
 if(!S->TryCompleteIntro()||!S->TryRest()||!S->TryFinishOfferings()||!S->TryCompleteNightmare())return nullptr;
 for(int32 I=0;I<=Slot;++I){
  if(!S->AdvanceReception(30)||!S->TryInviteVisitor()||(I<Slot&&!S->TryEndVisit()))return nullptr;
 }
 const auto* Visit=S->Visits().Current();
 if(!Visit||!*Visit->Greeting||!*Visit->Request||!*Visit->News||!*Visit->Farewell||!*Visit->CuredFarewell)return nullptr;
 return S->OpenAthanor()?S:nullptr;
}
static bool VTCheckVaclav(){
 using R=FireReagent;
 auto* S=VTDayTwoPatient(0);
 if(!S)return false;
 const auto* V=S->CurrentTreatment();
 if(!V||V->VisitId!=TEXT("V2")||V->Mizva!=3||V->Conditions.Num()!=1||
    V->Conditions[0].CurrentParameterId!=TEXT("Internal")||V->FullyTreated())return false;
 if(!VTFireApply(*S,2,{R::Hg,R::Sal},TEXT("Success"))||!V->FullyTreated()||
    S->GetGrace()!=1||!V->Experiments.Last().bRestoredOwn||!V->Experiments.Last().DestinationParameterId.IsNone())return false;
 const auto View=S->InspectionView();
 const auto* Row=View.Rows.FindByPredicate([](const FVTInspectionRow& Item){return Item.Request.ParameterId==TEXT("Internal");});
 if(!Row||!Row->StateLabel.IsEmpty()||Row->Findings.Num()!=1||Row->Findings[0]!=V->Experiments.Last().Reaction)return false;
 auto* Staged=VTDayTwoPatient(0);
 if(!Staged||!VTFireApply(*Staged,2,{R::Hg},TEXT("Partial"))||Staged->CurrentTreatment()->Mizva!=2||
    !VTFireApply(*Staged,2,{R::Sal},TEXT("Success"))||!Staged->CurrentTreatment()->Conditions[0].bResolved||
    Staged->CurrentTreatment()->FullyTreated())return false;
 auto* Bound=VTDayTwoPatient(0);
 return Bound&&VTFireApply(*Bound,2,{R::Sal},TEXT("Partial"))&&
  VTFireApply(*Bound,2,{R::Hg},TEXT("Success"))&&Bound->CurrentTreatment()->FullyTreated();
}
static FAutoConsoleCommand VTVaclavTest(TEXT("vt.TestVaclav"),TEXT("Day two, restore own perception"),
 FConsoleCommandDelegate::CreateLambda([](){
  if(VTCheckVaclav()){UE_LOG(LogTemp,Display,TEXT("VT_VACLAV_OK"));}
  else {UE_LOG(LogTemp,Error,TEXT("VT_VACLAV_FAILED"));}
 }));

static bool VTCheckKaspar(){
 using R=FireReagent;
 auto* S=VTDayTwoPatient(1);
 if(!S)return false;
 const auto* K=S->CurrentTreatment();
 const TArray<R> Recipe={R::Orp,R::S};
 if(!K||K->VisitId!=TEXT("K2")||K->Mizva!=4||K->Conditions.Num()!=1||
    K->Conditions[0].CurrentParameterId!=TEXT("Chest")||!K->Experiments.IsEmpty())return false;
 auto Chest=[&](const TCHAR* Label,const TCHAR* Fragment){
  const auto View=S->InspectionView();
  for(const auto& Row:View.Rows)if(Row.Request.ParameterId==TEXT("Chest"))
   return Row.StateLabel==Label&&Row.Findings.Num()==1&&Row.Findings[0].Contains(Fragment);
  return false;
 };
 if(!VTFireApply(*S,2,Recipe,TEXT("InsufficientDepth"))||K->FullyTreated()||
    !Chest(TEXT("Повреждение"),TEXT("хруст"))||
    !VTFireApply(*S,2,{R::Hg},TEXT("Worse"))||K->Mizva!=3||!Chest(TEXT("Повреждение"),TEXT("хруст"))||
    !VTFireApply(*S,2,Recipe,TEXT("Success"))||!K->FullyTreated()||!Chest(TEXT(""),TEXT("Полный вдох")))return false;
 auto* Strong=VTDayTwoPatient(1);
 return Strong&&VTFireApply(*Strong,3,Recipe,TEXT("Success"))&&Strong->GetGrace()==2&&
  Strong->CurrentTreatment()->FullyTreated()&&Strong->CurrentTreatment()->Mizva==4;
}
static FAutoConsoleCommand VTKasparTest(TEXT("vt.TestKaspar"),TEXT("Day two, lung damage and recovery"),
 FConsoleCommandDelegate::CreateLambda([](){
  if(VTCheckKaspar()){UE_LOG(LogTemp,Display,TEXT("VT_KASPAR_OK"));}
  else {UE_LOG(LogTemp,Error,TEXT("VT_KASPAR_FAILED"));}
 }));

static bool VTPrepareTomas(UVTRunSession* S,EVTVisitStatus Outcome){
 using R=FireReagent;
 using Status=EVTVisitStatus;
 S->CreateNewRun();
 if(!S->TryCompleteIntro())return false;
 if(Outcome!=Status::Skipped){
  if(!S->AdvanceReception(30)||!S->TryInviteVisitor())return false;
  if(Outcome!=Status::Released){
   if(!S->OpenAthanor())return false;
   if(Outcome==Status::Completed){
    if(!VTFireApply(*S,2,{R::Sal,R::Orp},TEXT("Success")))return false;
   }else{
    if(!S->TrySetCup(0,R::Sal)||!S->TryIgnite(2)||!S->TryStoreCompound(2))return false;
    const auto SaltId=S->Athanor().Flasks[2].Id;
    for(int32 I=0;I<3;++I)
     if(!VTFireApply(*S,2,{R::S},TEXT("Worse")))return false;
    const auto Token=S->InspectionView().Rows[0].Request.VisitToken;
    if(!VTFireApply(*S,2,{R::S},TEXT("MizvaBlocked")))return false;
    FVTApplyRequest Salt;
    Salt.VisitToken=Token;
    Salt.RequestId=FGuid::NewGuid();
    Salt.bMizva=true;Salt.Slot=2;Salt.FlaskId=SaltId;
    if(S->TryApplyCompound(Salt)||S->Athanor().Flasks[2].Id!=SaltId||
       S->CurrentTreatment()->Mizva!=0||S->CurrentTreatment()->Experiments.Num()!=4)return false;
   }
   if(Outcome!=Status::Lost&&!S->CloseTreatment(FVTVisitQueue::EPhase::Talking))return false;
  }
  if(!S->TryEndVisit()||S->TreatmentFor(TEXT("T1"))->Status!=Outcome)return false;
 }
 return true;
}

static bool VTCheckRuta(EVTVisitStatus Outcome){
 using Status=EVTVisitStatus;
 auto* S=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 if(!VTPrepareTomas(S,Outcome))return false;
 if(!S->TryRest()||!S->TryFinishOfferings()||!S->TryCompleteNightmare())return false;
 for(int32 I=0;I<3;++I)
  if(!S->AdvanceReception(30)||!S->TryInviteVisitor()||(I<2&&!S->TryEndVisit()))return false;
 const auto* V=S->CurrentDialogue();
 if(!V||S->CurrentTreatment()->VisitId!=TEXT("R2")||!S->IsGuestDialogue()||S->OpenAthanor()||
    S->OpenTreatment()||!S->InspectionView().Rows.IsEmpty())return false;
 const bool A=Outcome==Status::Completed;
 const FString Greeting(UTF8_TO_TCHAR(V->Greeting));
 const FString Request(UTF8_TO_TCHAR(V->Request));
 const FString News(UTF8_TO_TCHAR(V->News));
 const FString Goodbye(UTF8_TO_TCHAR(V->Farewell));
 if(!Greeting.Contains(A?TEXT("Эюса"):TEXT("погиб"))||!Request.Contains(A?TEXT("мужа"):TEXT("винить"))||
    !News.Contains(A?TEXT("издеваетесь"):TEXT("всхлип"))||!Goodbye.Contains(A?TEXT("достойный"):TEXT("наш дом")))return false;
 const int32 Count=S->GetCuredPatients();
 return S->SetTalking(false)&&S->SetTalking(true)&&S->CurrentDialogue()==V&&S->TryEndVisit()&&
  S->CanRest()&&S->GetCuredPatients()==Count;
}
static FAutoConsoleCommand VTRutaTest(TEXT("vt.TestRuta"),TEXT("Both Ruta dialogues across all first visit outcomes"),
 FConsoleCommandDelegate::CreateLambda([](){
  using Status=EVTVisitStatus;
  for(auto Outcome:{Status::Completed,Status::Released,Status::Lost,Status::Skipped}){
   if(!VTCheckRuta(Outcome)){UE_LOG(LogTemp,Error,TEXT("VT_RUTA_FAILED %d"),int32(Outcome));return;}
  }
  UE_LOG(LogTemp,Display,TEXT("VT_RUTA_OK"));
 }));

static bool VTCheckDualTreatment(UVTRunSession* S,bool Tomas){
  using R=FireReagent;
  const auto* P=S->CurrentTreatment();
  if(P->Mizva!=2||P->Conditions.Num()!=2||!P->Experiments.IsEmpty()||!P->InspectedParameterIds.IsEmpty())return false;
  if(!VTFireApply(*S,2,{R::Sal},TEXT("Success"),INDEX_NONE)||P->Mizva!=3)return false;
  const FName Destination=Tomas?TEXT("Chest"):TEXT("Sleep");
  const TArray<R> First=Tomas?TArray<R>{R::Sal,R::Hg,R::S}:TArray<R>{R::Sb,R::Sal,R::Hg};
  const TArray<R> Second=Tomas?TArray<R>{R::Sb,R::S}:TArray<R>{R::Sb,R::Sal,R::Orp,R::S};
  const FName Origin=P->Conditions[0].CurrentParameterId;
  if(!VTFireApply(*S,3,First,TEXT("Success"),0,Destination)||P->FullyTreated()||
     !VTFireApply(*S,Tomas?2:3,Second,TEXT("Success"),1)||!P->FullyTreated())return false;
  for(FName Id:{Origin,Destination,P->Conditions[1].CurrentParameterId}){
   const auto View=S->InspectionView();
   if(View.Rows.IsEmpty()||!S->TryInspect({View.Rows[0].Request.VisitToken,Id}))return false;
   const auto Result=S->InspectionView();
   const auto* Row=Result.Rows.FindByPredicate([Id](const FVTInspectionRow& Item){return Item.Request.ParameterId==Id;});
   if(!Row||!Row->StateLabel.IsEmpty()||Row->Findings.IsEmpty()||Row->Findings[0].IsEmpty())return false;
  }
  return true;
}

static bool VTCheckRestart(UVTRunSession* S){
 S->CreateNewRun();
 const auto& Q=S->Visits();
 const auto& Table=S->Athanor();
 if(Q.Day!=1||Q.Slot||Q.Knocks||Q.Seconds!=0||Q.Phase!=FVTVisitQueue::EPhase::Waiting||
    !S->IsDreaming()||S->GetCuredPatients()||S->GetEnding()!=EVTEnding::None||
    S->GetGrace()||S->GroundUsesLeft()!=1||S->GetResidue()||S->GetFreeProbeCount()||
    S->GetTomorrowProbeCount()||S->IsReagentUnlocked(EVTReagent::Sb)||
    !Table.VisitId.IsNone()||Table.Draft.MixtureMask()||Table.NextId!=1)return false;
 for(const auto& Flask:Table.Flasks)if(Flask.Filled())return false;
 for(const auto& Day:Q.Visits)
  for(const auto& Visit:Day)if(S->TreatmentFor(FName(UTF8_TO_TCHAR(Visit.Id))))return false;
 for(int32 I=0;I<UVTRunSession::WordCount;++I)if(S->HasWord(I))return false;
 return S->TryCompleteIntro()&&S->AdvanceReception(30)&&S->TryInviteVisitor()&&
  S->CurrentTreatment()&&S->CurrentTreatment()->VisitId==TEXT("T1")&&S->CurrentTreatment()->Experiments.IsEmpty();
}

static TMap<FString,FVTExperimentRecord> VTPreviewExamples;
static bool VTCheckRunScore(int32 Target,bool Detach,bool Preview=false){
 using R=FireReagent;
 using Phase=FVTVisitQueue::EPhase;
 auto* S=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 S->CreateNewRun();
 if(!S->TryCompleteIntro())return false;
 int32 Count=0;
 for(int32 Day=1;Day<=3;++Day){
  while(S->Visits().Current()){
   if(!S->AdvanceReception(30)||!S->TryInviteVisitor())return false;
   const auto* State=S->CurrentTreatment();
   const bool Cure=State->IsPatient()&&Count<Target;
   const FName Id=State->VisitId;
   if(Detach&&Id==TEXT("T3")){
    // Five successes already qualify for an ordinary ending. Reach 15 by brewing.
    if(Count!=5||!S->OpenAthanor())return false;
    while(S->GetGrace()<15){
     if(!S->TrySetCup(0,R::Sal)||!S->TryIgnite(1))return false;
     if(S->GetGrace()<15&&!S->TryDiscardCompound(0,S->Athanor().Flasks[0].Id))return false;
    }
    return S->GetEnding()==EVTEnding::Detachment&&!S->TryRest()&&!S->TryEndVisit()&&S->GetCuredPatients()==5&&VTCheckRestart(S);
   }
   if(Cure){
    if(!S->OpenAthanor())return false;
    bool Success=false;
    if(Id==TEXT("T1"))Success=VTFireApply(*S,2,{R::Sal,R::Orp},TEXT("Success"));
    else if(Id==TEXT("B1"))Success=VTFireApply(*S,3,{R::Sal,R::Orp,R::S},TEXT("Success"));
    else if(Id==TEXT("V2"))Success=VTFireApply(*S,2,{R::Sal,R::Hg},TEXT("Success"));
    else if(Id==TEXT("K2"))Success=VTFireApply(*S,3,{R::Orp,R::S},TEXT("Success"));
    else if(Day==3)Success=VTCheckDualTreatment(S,Id==TEXT("T3"));
    if(!Success||!State->FullyTreated()||!S->CloseTreatment(Phase::Talking)||
       !S->SetTalking(false)||!S->SetTalking(true))return false;
   }
   if(S->GetCuredPatients()!=Count||State->bCountedAsSuccess||!S->TryEndVisit()||S->TryEndVisit())return false;
   if(Cure)++Count;
   if(Target==6&&!Detach){
    if(S->HasBookPart(TEXT("Reagent.Sal.Description"))!=(Count>=3))return false;
    if(S->HasBookPart(TEXT("Reagent.Orp.Description"))!=(Count>=4))return false;
    if(Id==TEXT("L3")&&!S->HasBookPart(TEXT("Visit.L3.Sample")))return false;
   }
   if(S->GetCuredPatients()!=Count||State->bCountedAsSuccess!=Cure)return false;
  }
  if(S->GetEnding()!=EVTEnding::None||!S->TryRest())return false;
  if(Day<3&&(!S->TryFinishOfferings()||!S->TryCompleteNightmare()))return false;
 }
 const auto Expected=Target==6?EVTEnding::FirstChapter:Target>=3?EVTEnding::IncompleteSequence:EVTEnding::NoAnswer;
 if(Detach||Count!=Target||S->GetCuredPatients()!=Target||S->GetEnding()!=Expected||S->TryRest())return false;
 if(Target==6){
  for(const auto& Row:FVTBookState::Observations)
   if(Row.Mask){
    FString Id=UTF8_TO_TCHAR(Row.Part.data());
    auto* Found=S->BookExample(Id);
    if(!Found)return false;
    if(Preview)VTPreviewExamples.Add(Id,*Found);
   }
 }
 return VTCheckRestart(S);
}

static FAutoConsoleCommand VTRunScoreTest(TEXT("vt.TestRunScore"),TEXT("Score all visit totals and priority of Detachment"),
 FConsoleCommandDelegate::CreateLambda([](){
  for(int32 Count=0;Count<=6;++Count){
   if(!VTCheckRunScore(Count,false)){UE_LOG(LogTemp,Error,TEXT("VT_RUN_SCORE_FAILED %d"),Count);return;}
  }
  if(!VTCheckRunScore(5,true)){UE_LOG(LogTemp,Error,TEXT("VT_RUN_SCORE_FAILED detachment"));return;}
  UE_LOG(LogTemp,Display,TEXT("VT_RUN_SCORE_OK totals=0..6 detachment=5 restarts=8"));
 }));

static bool VTCheckDayThree(EVTVisitStatus Outcome){
 auto Fail=[](int32 Line){
  UE_LOG(LogTemp,Error,TEXT("Day three check failed at %d"),Line);
  return false;
 };
 using R=FireReagent;
 using Phase=FVTVisitQueue::EPhase;
 auto* S=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 if(!VTPrepareTomas(S,Outcome))return Fail(__LINE__);
 // Skip day two entirely. Ruta is not a prerequisite for the return.
 for(int32 Day=1;Day<3;++Day)
  if(!S->TryRest()||!S->TryFinishOfferings()||!S->TryCompleteNightmare())return Fail(__LINE__);
 auto Admit=[&](FName Id){
  if(!S->AdvanceReception(30)||!S->TryInviteVisitor())return Fail(__LINE__);
  const auto* V=S->CurrentDialogue();
  return V&&S->CurrentTreatment()->VisitId==Id&&*V->Greeting&&*V->Request&&*V->News&&*V->Farewell&&
   (S->IsGuestDialogue()||(*V->CuredFarewell&&V->LineFor(3,true)!=V->LineFor(3,false)));
 };
 if(S->IsReagentUnlocked(R::Sb)||!Admit(TEXT("L3"))||!S->IsGuestDialogue()||S->OpenAthanor()||
    !S->SetTalking(false)||S->IsReagentUnlocked(R::Sb)||!S->SetTalking(true)||S->IsReagentUnlocked(R::Sb)||
    !S->TryEndVisit()||S->TryEndVisit()||!S->IsReagentUnlocked(R::Sb))return Fail(__LINE__);
 if(!Admit(TEXT("M3"))||!S->OpenAthanor()||!S->IsOnRack(R::Sb))return Fail(__LINE__);
 auto CheckPatient=[&](bool Tomas){
  if(!VTCheckDualTreatment(S,Tomas))return Fail(__LINE__);
  return S->CloseTreatment(Phase::Talking)&&S->TryEndVisit();
 };
 if(!CheckPatient(false))return Fail(__LINE__);
 if(Outcome==EVTVisitStatus::Completed){
  if(!Admit(TEXT("T3"))||!S->OpenAthanor()||!CheckPatient(true)||
     S->TreatmentFor(TEXT("T1"))->Experiments.Num()!=1)return Fail(__LINE__);
 }else{
  const auto* Skipped=S->TreatmentFor(TEXT("T3"));
  if(!Skipped||Skipped->Status!=EVTVisitStatus::Skipped||!Skipped->Experiments.IsEmpty())return Fail(__LINE__);
 }
 if(!S->TreatmentFor(TEXT("T1"))||S->TreatmentFor(TEXT("T1"))->Status!=Outcome)return Fail(__LINE__);
 return S->GetCuredPatients()==(Outcome==EVTVisitStatus::Completed?3:1)&&
  S->Visits().Phase==Phase::Free&&!S->Visits().Current()&&!S->AdvanceReception(120)&&
  S->TryRest()&&S->Visits().Phase==Phase::Finished;
}
static FAutoConsoleCommand VTDayThreeTest(TEXT("vt.TestDayThree"),TEXT("L3 gift, M3 and conditional T3"),
 FConsoleCommandDelegate::CreateLambda([](){
  using Status=EVTVisitStatus;
  for(auto Outcome:{Status::Completed,Status::Released,Status::Lost,Status::Skipped}){
   if(!VTCheckDayThree(Outcome)){UE_LOG(LogTemp,Error,TEXT("VT_DAY_THREE_FAILED %d"),int32(Outcome));return;}
  }
  UE_LOG(LogTemp,Display,TEXT("VT_DAY_THREE_OK"));
 }));

static bool VTFirstDayTomas(){
 using R=FireReagent;
 auto* S=VTFirstDayPatient(false);
 if(!S||!S->Visits().Current()||!*S->Visits().Current()->Request)return false;
 const auto* T=S->CurrentTreatment();
 if(!T||T->VisitId!=TEXT("T1")||T->Mizva!=4||T->Conditions.Num()!=1||
    T->Conditions[0].CurrentParameterId!=TEXT("Hearing")||!T->Experiments.IsEmpty())return false;
 if(!VTFireApply(*S,2,{R::S},TEXT("Worse"))||T->Mizva!=3||
    !T->ObservedSymptomIds.Contains(TEXT("T1.Noise"))||
    !VTFireApply(*S,2,{R::Sal,R::Orp},TEXT("Success")))return false;
 const auto View=S->InspectionView();
 const auto* Ear=View.Rows.FindByPredicate([](const FVTInspectionRow& Row){return Row.Request.ParameterId==TEXT("Hearing");});
 return Ear&&Ear->StateLabel.IsEmpty()&&Ear->Findings.Num()==1&&Ear->Findings[0].Contains(TEXT("обычный слух"))&&
  T->FullyTreated()&&T->Mizva==3&&S->GetGrace()==3&&T->Experiments.Last().Reaction.Contains(TEXT("Управляемый"));
}
static FAutoConsoleCommand VTFirstDayTomasTest(TEXT("vt.TestTomas"),TEXT("Day one hearing and recovery"),
 FConsoleCommandDelegate::CreateLambda([](){
  if(VTFirstDayTomas()){UE_LOG(LogTemp,Display,TEXT("VT_TOMAS_OK"));}
  else {UE_LOG(LogTemp,Error,TEXT("VT_TOMAS_FAILED"));}
 }));

static bool VTFirstDayBiruta(){
 using R=FireReagent;
 auto* S=VTFirstDayPatient(true);
 if(!S||!S->Visits().Current()||!*S->Visits().Current()->Request)return false;
 const auto* B=S->CurrentTreatment();
 if(!B||B->VisitId!=TEXT("B1")||B->Mizva!=4||B->Conditions.Num()!=1||
    B->Conditions[0].CurrentParameterId!=TEXT("Legs")||!B->Experiments.IsEmpty())return false;
 const TArray<R> Recipe={R::Sal,R::Orp,R::S};
 auto CheckLegs=[&](const TCHAR* Label,const TCHAR* Fragment){
  const auto View=S->InspectionView();
  for(const auto& Row:View.Rows)if(Row.Request.ParameterId==TEXT("Legs"))
   return Row.StateLabel==Label&&Row.Findings.Num()==1&&Row.Findings[0].Contains(Fragment);
  return false;
 };
 if(!VTFireApply(*S,2,Recipe,TEXT("InsufficientDepth"))||
    !CheckLegs(TEXT("Уплотнение"),TEXT("растрескалась"))||
    !S->CloseTreatment(FVTVisitQueue::EPhase::Talking)||!S->OpenAthanor()||!S->OpenTreatment()||
    !CheckLegs(TEXT("Уплотнение"),TEXT("растрескалась"))||
    !VTFireApply(*S,2,Recipe,TEXT("Success"))||!CheckLegs(TEXT(""),TEXT("живая ткань сохранена"))||
    B->Mizva!=4||B->Experiments.Num()!=2||S->GetGrace()!=3)return false;
 auto* Strong=VTFirstDayPatient(true);
 return Strong&&VTFireApply(*Strong,3,Recipe,TEXT("Success"))&&Strong->GetGrace()==2&&
  Strong->CurrentTreatment()->FullyTreated()&&Strong->CurrentTreatment()->Mizva==4;
}
static FAutoConsoleCommand VTFirstDayBirutaTest(TEXT("vt.TestBiruta"),TEXT("Day one legs and staged recovery"),
 FConsoleCommandDelegate::CreateLambda([](){
  if(VTFirstDayBiruta()){UE_LOG(LogTemp,Display,TEXT("VT_BIRUTA_OK"));}
  else {UE_LOG(LogTemp,Error,TEXT("VT_BIRUTA_FAILED"));}
 }));

static bool VTMediumFire(){
 using R=FireReagent;
 auto* T=VTFirstDayPatient(false);
 if(!T||!VTFireApply(*T,2,{R::Sal},TEXT("Partial")))return false;
 const auto* Visit=T->CurrentTreatment();
 if(Visit->Conditions[0].Progress.FindRef(R::Sal)!=1||Visit->Conditions[0].bResolved||
    !T->CloseTreatment(FVTVisitQueue::EPhase::Talking)||!T->SetTalking(false)||!T->SetTalking(true)||
    !T->OpenAthanor()||!VTFireApply(*T,2,{R::Orp},TEXT("Success"))||
    !Visit->Conditions[0].bResolved||T->GetGrace()!=3||Visit->Experiments.Num()!=2)return false;
 const auto View=T->InspectionView();
 const auto* Row=View.Rows.FindByPredicate([](const FVTInspectionRow& Item){return Item.Request.ParameterId==TEXT("Hearing");});
 if(!Row||!Row->StateLabel.IsEmpty()||!Row->bInspected)return false;
 auto* Single=VTFirstDayPatient(false);
 if(!Single||!VTFireApply(*Single,2,{R::Orp,R::Sal},TEXT("Success"))||Single->GetGrace()!=1)return false;
 auto* B=VTFirstDayPatient(true);
 const TArray<R> Recipe={R::Sal,R::Orp,R::S};
 if(!B||!VTFireApply(*B,2,Recipe,TEXT("InsufficientDepth")))return false;
 const auto& Legs=B->CurrentTreatment()->Conditions[0];
 if(Legs.bResolved||B->GetGrace()!=2||Legs.Progress.FindRef(R::Sal)!=1||
    Legs.Progress.FindRef(R::Orp)!=1||Legs.Progress.FindRef(R::S)!=1)return false;
 if(!VTFireApply(*B,2,Recipe,TEXT("Success"))||B->GetGrace()!=3||!Legs.bResolved||
    Legs.Progress.FindRef(R::Sal)!=1||Legs.Progress.FindRef(R::Orp)!=2||Legs.Progress.FindRef(R::S)!=2)return false;
 auto* Mixed=VTFirstDayPatient(true);
 if(!Mixed||!VTFireApply(*Mixed,2,{R::Sal},TEXT("Partial"))||
    !VTFireApply(*Mixed,2,{R::Sal},TEXT("NoEffect"))||
    !VTFireApply(*Mixed,3,{R::S,R::Orp},TEXT("Success"))||Mixed->GetGrace()!=6)return false;
 auto* Harm=VTFirstDayPatient(false);
 if(!Harm||!VTFireApply(*Harm,2,{R::Orp},TEXT("Worse"))||Harm->CurrentTreatment()->Mizva!=3||
    !VTFireApply(*Harm,2,{R::Sal,R::Orp},TEXT("Success")))return false;
 auto Sight=FVTTreatmentState::BeginVisit(TEXT("T3")).Conditions[1];
 return VTResolveCondition(*VTConditionFor(Sight.ConditionId),Sight,3,1|16,NAME_None,2).Outcome==TEXT("Success")&&Sight.bResolved;
}
static FAutoConsoleCommand VTMediumTest(TEXT("vt.TestMediumFire"),TEXT("Medium, staged and mixed treatments"),
 FConsoleCommandDelegate::CreateLambda([](){
  if(VTMediumFire()){UE_LOG(LogTemp,Display,TEXT("VT_MEDIUM_FIRE_OK"));}
  else {UE_LOG(LogTemp,Error,TEXT("VT_MEDIUM_FIRE_FAILED"));}
 }));
}
#endif

#if WITH_EDITOR
namespace {
bool VTCheckMercuryModes(){
 using R=EVTReagent;
 constexpr uint8 Hg=static_cast<uint8>(R::Hg),Salt=static_cast<uint8>(R::Sal);
 auto Run=[](FVTConditionState& State,int32 Level,uint8 Mask,FName Target,int32 Heat=2){
  return VTResolveCondition(*VTConditionFor(State.ConditionId),State,Level,Mask,Target,Heat);
 };
 for(const auto Id:{TEXT("T1"),TEXT("B1"),TEXT("V2"),TEXT("K2"),TEXT("M3D"),TEXT("M3T"),TEXT("T3T"),TEXT("T3V")}){
  const auto* Def=VTConditionFor(Id);
  if(!Def||Def->AcceptsRoute(Def->StartParameterId,Hg,Def->StartParameterId)||
     Def->AcceptsRoute(Def->StartParameterId,Hg,TEXT("Unknown"))||
     Def->AcceptsRoute(Def->StartParameterId,Hg,NAME_None)==Def->NeedsDestination())return false;
  for(const auto& P:VTParameters()){
   const bool Expected=Def->NeedsDestination()&&P.Area==Def->Domain&&P.Id!=Def->StartParameterId;
   if(Def->AcceptsRoute(Def->StartParameterId,Hg,P.Id)!=Expected||
      Def->AcceptsRoute(Def->StartParameterId,Salt,P.Id))return false;
  }
 }
 for(const int32 Heat:{2,3}){
  auto Sight=FVTTreatmentState::BeginVisit(TEXT("T3")).Conditions[1];
  const auto Moved=Run(Sight,4,Hg,TEXT("Hearing"),Heat);
  if(Moved.Outcome!=TEXT("NoEffect")||Moved.After!=3||Sight.CurrentParameterId!=TEXT("Hearing")||
     !Sight.Progress.IsEmpty()||!Sight.bTransferPerformed)return false;
  auto V=FVTTreatmentState::BeginVisit(TEXT("V2")).Conditions[0];
  const auto Restored=Run(V,3,Hg,NAME_None,Heat);
  if(Restored.After!=2||!V.bTransferPerformed||V.CurrentParameterId!=TEXT("Internal")||V.bResolved||
     !V.Progress.IsEmpty()||Run(V,2,Salt,NAME_None).Outcome!=TEXT("Success"))return false;
  auto K=FVTTreatmentState::BeginVisit(TEXT("K2")).Conditions[0];
  if(Run(K,4,Hg|Salt|16,NAME_None,Heat).After!=3||!K.Progress.IsEmpty()||K.bTransferPerformed)return false;
  auto Face=FVTTreatmentState::BeginVisit(TEXT("M3")).Conditions[1];
  if(Run(Face,3,Hg,NAME_None,Heat).After!=3||Face.bTransferPerformed||!Face.Progress.IsEmpty())return false;
 }
 auto Heart=FVTTreatmentState::BeginVisit(TEXT("T3")).Conditions[0];
 if(Run(Heart,3,Salt|Hg,TEXT("Chest")).Outcome!=TEXT("Partial")||
    Heart.CurrentParameterId!=TEXT("Chest")||Heart.Progress.FindRef(R::Sal)!=1)return false;
 if(Run(Heart,3,Hg,TEXT("Legs")).After!=3||Heart.CurrentParameterId!=TEXT("Legs"))return false;
 if(Run(Heart,3,16,NAME_None,3).Outcome==TEXT("Success")||Heart.bResolved)return false;
 if(Run(Heart,3,Hg,TEXT("Chest")).Outcome!=TEXT("Success")||!Heart.bResolved||
    Heart.Progress.Contains(R::Hg))return false;
 auto Roles=FVTTreatmentState::BeginVisit(TEXT("M3")).Conditions[0];
 if(Run(Roles,3,1|Salt|Hg,TEXT("Emotions"),3).Outcome!=TEXT("Partial")||Roles.bResolved)return false;
 auto Alternative=Roles;
 if(Run(Alternative,3,4,NAME_None,3).Outcome!=TEXT("Success"))return false;
 if(Run(Roles,3,Hg|16,TEXT("Sleep")).Outcome!=TEXT("Worse")||Roles.CurrentParameterId!=TEXT("Emotions"))return false;
 return Run(Roles,3,Hg,TEXT("Sleep")).Outcome==TEXT("Success")&&Roles.bResolved;
}

bool VTCheckMercurySession(){
 using R=EVTReagent;
 using Phase=FVTVisitQueue::EPhase;
 auto* S=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 S->CreateNewRun();
 if(!S->TryCompleteIntro())return false;
 for(int32 Day=1;Day<3;++Day)
  if(!S->TryRest()||!S->TryFinishOfferings()||!S->TryCompleteNightmare())return false;
 if(!FVTVisitFixture::Lloys(S))return false;
 if(!S->AdvanceReception(30)||!S->TryInviteVisitor()||!S->OpenAthanor())return false;
 const auto* Patient=S->CurrentTreatment();
 auto Make=[&](int32 Heat,const TArray<R>& Recipe){
  if(S->Visits().InTreatment()&&!S->CloseTreatment(Phase::Athanor))return false;
  for(int32 I=0;I<Recipe.Num();++I)if(!S->TrySetCup(I,Recipe[I]))return false;
  return S->TryIgnite(Heat)&&S->TryStoreCompound(1)&&S->OpenTreatment();
 };
 auto Examine=[&](FName Id){
  const auto View=S->InspectionView();
  for(const auto& Row:View.Rows)if(Row.Request.ParameterId==Id)return S->TryInspect(Row.Request);
  return false;
 };
 auto Apply=[&](FName From,FName To,bool Valid=true){
  FVTApplyRequest Req;
  Req.VisitToken=S->InspectionView().Rows[0].Request.VisitToken;
  Req.RequestId=FGuid::NewGuid();
  Req.Source=From;Req.Destination=To;Req.bMizva=From.IsNone();
  Req.Slot=1;Req.FlaskId=S->Athanor().Flasks[1].Id;
  const int32 Count=Patient->Experiments.Num(),Grace=S->GetGrace(),Mizva=Patient->Mizva;
  if(S->TryApplyCompound(Req)!=Valid)return false;
  if(!Valid)return Patient->Experiments.Num()==Count&&S->GetGrace()==Grace&&Patient->Mizva==Mizva&&
   S->Athanor().Flasks[1].Id==Req.FlaskId;
  return Patient->Experiments.Num()==Count+1&&!S->Athanor().Flasks[1].Filled();
 };
 if(!Make(2,{R::Sal})||!Apply(NAME_None,NAME_None)||Patient->Mizva!=3)return false;
 const FName Memory(TEXT("Memory")),Sleep(TEXT("Sleep")),Emotions(TEXT("Emotions"));
 if(!Make(1,{R::Sb,R::Sal,R::Hg})||!Examine(Memory)||!Apply(Memory,Sleep)||
    Patient->Experiments.Last().ParameterAfter!=Memory||Patient->Conditions[0].bTransferPerformed)return false;
 if(!Make(3,{R::Sb,R::Sal,R::Hg})||!Apply(Memory,NAME_None,false)||!Apply(Memory,Memory,false)||
    !Apply(Memory,TEXT("Chest"),false)||!Apply(Memory,TEXT("Missing"),false)||!Apply(Memory,Emotions))return false;
 if(Patient->Experiments.Last().ParameterAfter!=Emotions||Patient->Conditions[0].bResolved||
    Patient->InspectedParameterIds.Contains(Emotions)||Patient->Mizva!=3)return false;
 if(!S->CloseTreatment(Phase::Talking)||!S->OpenAthanor()||!Make(2,{R::Hg})||
    !Apply(Memory,Sleep,false)||!Examine(Emotions))return false;
 const auto View=S->InspectionView();
 for(const auto& Row:View.Rows){
  if(Row.Request.ParameterId==Memory&&!Row.StateLabel.IsEmpty())return false;
  if(Row.Request.ParameterId==Emotions&&(!Row.bMercuryNeedsDestination||Row.StateLabel.IsEmpty()||
     Row.Findings.IsEmpty()||Row.Findings[0].Contains(TEXT("памяти"))))return false;
 }
 if(!Apply(Emotions,Sleep)||!Patient->Conditions[0].bResolved||Patient->Conditions[1].bResolved||
    Patient->Experiments[2].ParameterAfter!=Emotions||Patient->Experiments.Last().ParameterAfter!=Sleep)return false;
 if(Patient->Mizva!=3||S->GetGrace()!=6||Patient->Experiments.Num()!=4)return false;
 const auto& History=Patient->Experiments;
 if(!History[1].Reaction.IsEmpty()||!History[2].Reaction.Contains(TEXT("Эмоции"))||
    !History[3].Reaction.Contains(TEXT("Собственная память")))return false;
 if(!Make(3,{R::Sb,R::Sal,R::Orp,R::S})||!Examine(TEXT("Head"))||!Apply(TEXT("Head"),NAME_None))return false;
 if(!Patient->Conditions[0].bResolved||!Patient->Conditions[1].bResolved||Patient->Mizva!=3||
    S->GetGrace()!=8||History.Num()!=5||!History.Last().Reaction.Contains(TEXT("Собственное лицо"))||
    History.Last().GraceBefore!=9||History.Last().GraceAfter!=8||
    !History[2].Reaction.Contains(TEXT("Эмоции")))return false;
 UE_LOG(LogTemp,Display,TEXT("VT_FEEDBACK_MIKLASH_OK"));
 return true;
}
static FAutoConsoleCommand VTMercuryTest(TEXT("vt.TestMercury"),TEXT("Mercury modes, routing and visit persistence"),
 FConsoleCommandDelegate::CreateLambda([](){
  if(VTCheckMercuryModes()){UE_LOG(LogTemp,Display,TEXT("VT_MERCURY_MODES_OK"));}
  else {UE_LOG(LogTemp,Error,TEXT("VT_MERCURY_MODES_FAILED"));}
  if(VTCheckMercurySession()){UE_LOG(LogTemp,Display,TEXT("VT_MERCURY_SESSION_OK"));}
  else {UE_LOG(LogTemp,Error,TEXT("VT_MERCURY_SESSION_FAILED"));}
 }));
}
#endif

#if WITH_EDITOR
void VTJournalPreviewExamples(){VTCheckRunScore(6,false,true);}
const FVTExperimentRecord* VTJournalPreviewRecord(const FString& Id){return VTPreviewExamples.Find(Id);}
#endif
