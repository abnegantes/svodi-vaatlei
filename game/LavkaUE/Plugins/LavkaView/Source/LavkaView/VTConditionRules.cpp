#include "VTConditionRules.h"

const FVTConditionRow* VTConditionFor(FName ConditionId){
 using R=EVTReagent;
 using M=EVTTransferMode;
 using O=EVTMissingOutcome;
 using A=EVTDomain;
 using D=EVTDisorder;
 // Справочники/Карты лечебных условий.md, in visit order.
 static const TArray<FVTConditionRow> Definitions={
  {TEXT("T1"),D::Amplification,A::Perception,TEXT("Hearing"),
   {{R::Sal},{R::Orp}},
   {{R::Sal,1},{R::Orp,1}},
   {{R::S,TEXT("T1.Harm.S")}},
   {
    {R::Sal,{R::Orp},O::Worse,TEXT("T1.Missing.Sal")},
    {R::Orp,{},O::Partial,TEXT("T1.Missing.Orp")},
   },M::Move,{},R::Orp},
  {TEXT("B1"),D::Hardening,A::Body,TEXT("Legs"),
   {{R::Sal},{R::Orp},{R::S}},
   {{R::Sal,1},{R::Orp,2},{R::S,2}},
   {{R::Sb,TEXT("B1.Harm.Sb")}},
   {
    {R::Sal,{R::Orp,R::S},O::Worse,TEXT("B1.Missing.Sal")},
    {R::Orp,{R::S},O::Partial,TEXT("B1.Missing.Orp")},
    {R::S,{R::Orp},O::Partial,TEXT("B1.Missing.S")},
   },M::Move,{},R::Empty},
  {TEXT("V2"),D::Displacement,A::Perception,TEXT("Internal"),
   {{R::Sal},{R::Hg}},
   {{R::Sal,1}},
   {{R::S,TEXT("V2.Harm.S")},{R::Sb,TEXT("V2.Harm.Sb")}},
   {
    {R::Sal,{R::Hg},O::Partial,TEXT("V2.Missing.Sal")},
    {R::Hg,{R::Sal},O::Partial,TEXT("V2.Missing.Hg")},
   },M::RestoreOwn,{},R::Empty},
  {TEXT("K2"),D::Damage,A::Body,TEXT("Chest"),
   {{R::Orp},{R::S}},
   {{R::Orp,2},{R::S,2}},
   {{R::Sal,TEXT("K2.Harm.Sal")},{R::Hg,TEXT("K2.Harm.Hg")},{R::Sb,TEXT("K2.Harm.Sb")}},
   {
    {R::Orp,{R::S},O::Partial,TEXT("K2.Missing.Orp")},
    {R::S,{R::Orp},O::Partial,TEXT("K2.Missing.S")},
   },M::Harmful,{},R::Empty},
  {TEXT("M3D"),D::ForeignContent,A::Spirit,TEXT("Memory"),
   {{R::Sb},{R::Sal},{R::Orp,R::Hg}},
   {{R::Sb,2},{R::Sal,1},{R::Orp,2}},
   {{R::S,TEXT("M3D.Harm.S")}},
   {
    {R::Sb,{R::Hg,R::Orp},O::Worse,TEXT("M3D.Missing.Sb")},
    {R::Sal,{R::Orp},O::Worse,TEXT("M3D.Missing.Sal")},
    {R::Hg,{R::Sb},O::Partial,TEXT("M3D.Missing.Hg")},
    {R::Orp,{R::Sb},O::Partial,TEXT("M3D.Missing.Orp")},
   },M::Required,{TEXT("Sleep")},R::Empty},
  {TEXT("M3T"),D::TissueReplacement,A::Body,TEXT("Head"),
   {{R::Sb},{R::Sal},{R::Orp},{R::S}},
   {{R::Sb,2},{R::Sal,1},{R::Orp,2},{R::S,2}},
   {},
   {
    {R::Sb,{R::Orp},O::Worse,TEXT("M3T.Missing.Sb")},
    {R::Sal,{R::Orp,R::S},O::Worse,TEXT("M3T.Missing.Sal")},
    {R::Orp,{R::S},O::Partial,TEXT("M3T.Missing.Orp")},
    {R::S,{R::Orp},O::Partial,TEXT("M3T.Missing.S")},
   },M::Neutral,{},R::Empty},
  {TEXT("T3T"),D::Displacement,A::Body,TEXT("Back"),
   {{R::Sal},{R::Hg},{R::S}},
   {{R::Sal,1},{R::S,2}},
   {{R::Orp,TEXT("T3T.Harm.Orp")},{R::Sb,TEXT("T3T.Harm.Sb")}},
   {
    {R::Sal,{R::Hg},O::Partial,TEXT("T3T.Missing.Sal")},
    {R::Hg,{R::S},O::Worse,TEXT("T3T.Missing.Hg")},
    {R::S,{R::Hg},O::Partial,TEXT("T3T.Missing.S")},
   },M::Required,{TEXT("Chest")},R::Empty},
  {TEXT("T3V"),D::Mixing,A::Perception,TEXT("Vision"),
   {{R::Sb},{R::S}},
   {{R::Sb,1},{R::S,1}},
   {{R::Sal,TEXT("T3V.Harm.Sal")},{R::Orp,TEXT("T3V.Harm.Orp")}},
   {
    {R::Sb,{R::S},O::Worse,TEXT("T3V.Missing.Sb")},
    {R::S,{R::Sb},O::Partial,TEXT("T3V.Missing.S")},
   },M::Move,{},R::S},
 };
 return Definitions.FindByPredicate([ConditionId](const FVTConditionRow& Def){
  return Def.ConditionId==ConditionId;
 });
}

FVTTreatmentState FVTTreatmentState::BeginVisit(FName Id){
 FVTTreatmentState State;
 State.VisitId=Id;
 State.Status=EVTVisitStatus::Active;
 auto Add=[&](FName Key){
  const auto* Def=VTConditionFor(Key);
  check(Def);
  State.Conditions.Emplace(Key,Def->StartParameterId);
 };
 if(Id==TEXT("T1")||Id==TEXT("B1")||Id==TEXT("K2")){
  State.Mizva=4;
  Add(Id);
 }else if(Id==TEXT("V2")){
  State.Mizva=3;
  Add(Id);
 }else if(Id==TEXT("M3")){
  State.Mizva=2;
  Add(TEXT("M3D"));
  Add(TEXT("M3T"));
 }else if(Id==TEXT("T3")){
  State.Mizva=2;
  Add(TEXT("T3T"));
  Add(TEXT("T3V"));
 }
 return State;
}

bool FVTConditionRow::NeedsDestination()const{
 return TransferMode==EVTTransferMode::Move||TransferMode==EVTTransferMode::Required;
}

bool FVTConditionRow::CanTarget(FName Current,FName Destination)const{
 if(!NeedsDestination())return Destination.IsNone();
 // Wrong destinations within the domain are legal experiments.
 return Current!=Destination&&VTParameters().ContainsByPredicate([&](const FVTParameter& P){
  return P.Area==Domain&&P.Id==Destination;
 });
}

bool FVTConditionRow::RequirementsMet(const FVTConditionState& Candidate)const{
 if(Candidate.ConditionId!=ConditionId)return false;
 for(const auto& Group:RequirementGroups){
  const bool Ready=Group.ContainsByPredicate([&](EVTReagent R){
   if(R==EVTReagent::Hg){
    return Candidate.bTransferPerformed&&(TransferMode==EVTTransferMode::RestoreOwn||
     (TransferMode==EVTTransferMode::Required&&ValidDestinationIds.Contains(Candidate.CurrentParameterId)));
   }
   return Candidate.Progress.FindRef(R)>=RequiredDepth.FindChecked(R);
  });
  if(!Ready)return false;
 }
 return true;
}

const FVTMissingRule* FVTConditionRow::MissingPreparation(const FVTConditionState& Candidate)const{
 if(Candidate.ConditionId!=ConditionId)return nullptr;
 auto Started=[&](EVTReagent R){
  return R==EVTReagent::Hg?Candidate.bTransferPerformed:Candidate.Progress.FindRef(R)>0;
 };
 const FVTMissingRule* Partial=nullptr;
 for(const auto& Rule:MissingRules){
  // Starting either alternative satisfies the preparation check for the group.
  const auto* Group=RequirementGroups.FindByPredicate([&](const TArray<EVTReagent>& G){
   return G.Contains(Rule.RequiredSubstance);
  });
  if(Group&&Group->ContainsByPredicate(Started))continue;
  if(!Rule.TriggerSubstances.IsEmpty()&&!Rule.TriggerSubstances.ContainsByPredicate(Started))continue;
  if(Rule.Outcome==EVTMissingOutcome::Worse)return &Rule;
  if(!Partial)Partial=&Rule;
 }
 return Partial;
}

bool FVTConditionRow::IsOverdeep(EVTReagent Substance,int32 Depth)const{
 return Substance!=EVTReagent::Empty&&Substance==OverdeepSubstance&&Depth>RequiredDepth.FindChecked(Substance);
}
