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

bool FVTConditionRow::AcceptsRoute(FName Current,uint8 Mask,FName Destination)const{
 const bool Routed=NeedsDestination()&&(Mask&static_cast<uint8>(EVTReagent::Hg));
 return Routed?CanTarget(Current,Destination):Destination.IsNone();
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

FVTMizvaResult VTCheckMizvaGate(int32 Before,uint8 Mask){
 constexpr uint8 Restricted=static_cast<uint8>(EVTReagent::Hg)|static_cast<uint8>(EVTReagent::Sb);
 if(Before<=0)return {TEXT("PatientLost"),Before};
 if(Before==1||(Before==2&&(Mask&Restricted)))return {TEXT("MizvaBlocked"),Before-1};
 if(Before==5)return {TEXT("MizvaBlocked"),Before};
 return {TEXT("Applied"),Before};
}

FVTMizvaResult VTResolveMizva(int32 Before,uint8 Mask,int32 Heat){
 if(Before<=0)return {TEXT("PatientLost"),Before};
 using R=EVTReagent;
 auto Has=[Mask](R Reagent){return (Mask&static_cast<uint8>(Reagent))!=0;};
 const int32 Depth=Heat==3?2:1; // Small predicts medium.
 const int32 Penalty=(Has(R::Sb)||Has(R::Orp)||Has(R::S))?1:0;
 const int32 After=FMath::Clamp(Before+(Has(R::Sal)?Depth:0)-(Has(R::Hg)?Depth:0)-Penalty,0,5);
 auto Distance=[](int32 Level){return FMath::Abs(Level-FMath::Clamp(Level,3,4));};
 if(After==Before)return {TEXT("NoEffect"),After};
 if(Distance(After)>Distance(Before))return {TEXT("Worse"),After};
 if(Distance(Before)>0&&Distance(After)==0)return {TEXT("Success"),After};
 return {TEXT("Partial"),After};
}

FVTMizvaResult VTForecastCondition(const FVTConditionRow& Def,const FVTConditionState& Before,
 int32 Mizva,uint8 Mask,FName Destination){
 auto Copy=Before;
 return VTResolveCondition(Def,Copy,Mizva,Mask,Destination,1);
}

FVTMizvaResult VTResolveCondition(const FVTConditionRow& Def,FVTConditionState& State,
 int32 Mizva,uint8 Mask,FName Destination,int32 Heat){
 using R=EVTReagent;
 using M=EVTTransferMode;
 if(State.ConditionId!=Def.ConditionId||!Def.AcceptsRoute(State.CurrentParameterId,Mask,Destination))
  return {TEXT("InvalidTarget"),Mizva};
 if(State.bResolved)return {TEXT("NoEffect"),Mizva};
 const auto Gate=VTCheckMizvaGate(Mizva,Mask);
 if(Gate.Outcome!=TEXT("Applied"))return Gate;
 auto Has=[Mask](R Substance){return (Mask&static_cast<uint8>(Substance))!=0;};
 FVTConditionState Candidate=State;
 bool Improved=false;
 // Check excess before clamping. Ordinary operations saturate at the required depth.
 for(const auto& Pair:Def.RequiredDepth){
  if(!Has(Pair.Key))continue;
  const int32 Prior=State.Progress.FindRef(Pair.Key);
  const int32 Proposed=Heat==1?Pair.Value:Prior+(Heat==3?2:1);
  if(Heat!=1&&Def.IsOverdeep(Pair.Key,Proposed))return {TEXT("Worse"),Mizva-1};
  if(Prior>=Pair.Value)continue;
  Candidate.Progress.Add(Pair.Key,FMath::Min(Pair.Value,Proposed));
  Improved=true;
 }
 // One Hg operation per experiment. A move can be real without advancing the cure.
 bool Transfer=false;
 if(Has(R::Hg)){
  switch(Def.TransferMode){
   case M::Required:
   case M::Move:
    Candidate.CurrentParameterId=Destination;
    Transfer=true;
    if(Def.TransferMode==M::Required&&Def.ValidDestinationIds.Contains(Destination))Improved=true;
    break;
   case M::RestoreOwn:
    Transfer=!State.bTransferPerformed;
    Improved|=Transfer;
    break;
   case M::Harmful:return {TEXT("Worse"),Mizva-1};
   case M::Neutral:break;
  }
  if(Transfer)Candidate.bTransferPerformed=true;
 }
 const auto* Missing=Def.MissingPreparation(Candidate);
 for(const auto& Pair:Def.HarmfulSubstances)
  if(Has(Pair.Key))return {TEXT("Worse"),Mizva-1};
 if(Missing&&Missing->Outcome==EVTMissingOutcome::Worse)return {TEXT("Worse"),Mizva-1};
 const bool Unbounded=Transfer&&!Has(R::Sal)&&State.Progress.FindRef(R::Sal)==0;
 const int32 After=Mizva-(Unbounded?1:0);
 Candidate.bResolved=Improved&&Def.RequirementsMet(Candidate);
 FName Outcome=TEXT("NoEffect");
 if(Candidate.bResolved)Outcome=TEXT("Success");
 else if(Improved){
  // If depth alone is missing, completing started operations would resolve the condition.
  auto FullDepth=Candidate;
  for(auto& Pair:FullDepth.Progress)
   if(Pair.Value>0&&Def.RequiredDepth.Contains(Pair.Key))Pair.Value=Def.RequiredDepth.FindChecked(Pair.Key);
  Outcome=Def.RequirementsMet(FullDepth)?TEXT("InsufficientDepth"):TEXT("Partial");
 }
 State=MoveTemp(Candidate);
 return {Outcome,After};
}

EVTForecast VTForecastFor(const FVTMizvaResult& Result,int32 Before,bool Direct){
 if(Result.Outcome==TEXT("Worse"))return EVTForecast::Worse;
 if(Result.Outcome==TEXT("Success")||Result.Outcome==TEXT("Partial")){
  if(Direct&&Before>=3&&Before<=4&&Result.After>=3&&Result.After<=4)return EVTForecast::Same;
  return EVTForecast::Better;
 }
 return Result.After<Before?EVTForecast::Worse:EVTForecast::Same;
}

// Visible lines from the GDD condition cards. Never expose required groups or depth.
FString VTReactionFor(const FVTExperimentRecord& E,const FVTConditionState* Before,const FVTConditionState* After){
 if(E.Forecast.IsSet())return {};
 if(!E.MizvaAfter)return TEXT("Мизва распалась. Пациент потерян.");
 if(E.ResultId==TEXT("MizvaBlocked"))return E.MizvaBefore==5?
  TEXT("Граница слишком плотная. Состав не проник внутрь."):
  TEXT("Мизва не удержала воздействие. Состояние болезни осталось прежним.");
 if(!Before||!After){
  if(E.ResultId==TEXT("Success"))return TEXT("Мизва вернулась в устойчивое состояние.");
  if(E.ResultId==TEXT("Worse"))return TEXT("Мизва отдалилась от равновесия.");
  if(E.MizvaAfter==E.MizvaBefore)return TEXT("Мизва не изменилась.");
  return E.MizvaBefore>=3&&E.MizvaBefore<=4?TEXT("Мизва сохранила равновесие."):TEXT("Мизва приблизилась к равновесию.");
 }
 static const TMap<FName,FString> Lines={
  {TEXT("T1.Present.Sal"),TEXT("Соль очерчивает диапазон обычного слуха.")},
  {TEXT("T1.Present.Orp"),TEXT("Аурипигмент гасит звуки за пределом нормы.")},
  {TEXT("T1.Missing.Orp"),TEXT("Граница проведена, но усиленный слух внутри неё остаётся прежним.")},
  {TEXT("T1.Success"),TEXT("Управляемый острый слух: дальние и внутренние звуки больше не перекрывают обычные.")},
  {TEXT("T1.Transfer.Other"),TEXT("Ртуть переносит обострение в канал «{dest}»: теперь чрезмерно обострён он, а слух стал обычным.")},
  {TEXT("B1.Present.Sal"),TEXT("Соль очерчивает стопы и не пускает реакцию выше.")},
  {TEXT("B1.Present.Orp"),TEXT("Аурипигмент разрушает каменную коросту.")},
  {TEXT("B1.Present.S"),TEXT("Сера ускоряет заживление кожи под ней.")},
  {TEXT("B1.Missing.Orp"),TEXT("Кожа под коростой крепнет, но камень остаётся на стопах.")},
  {TEXT("B1.Missing.S"),TEXT("Короста снята, но кожа под ней ободрана и не заживает.")},
  {TEXT("B1.Success"),TEXT("Живая кожа: каменная оболочка снята, рост остановлен.")},
  {TEXT("B1.Transfer.Other"),TEXT("Ртуть переносит каменную коросту: теперь она растёт на участке «{dest}».")},
  {TEXT("V2.Present.Sal"),TEXT("Соль проводит границу между своими и чужими ощущениями.")},
  {TEXT("V2.Present.Hg"),TEXT("Ртуть уводит чужие сигналы к их владельцам.")},
  {TEXT("V2.Neutral.Orp"),TEXT("Аурипигмент ищет, что уменьшить, но чужие сигналы рождаются не в теле Вацлава: гасить нечего.")},
  {TEXT("V2.Missing.Sal"),TEXT("Сигналы уходят, но без границы возвращаются к вечеру.")},
  {TEXT("V2.Missing.Hg"),TEXT("Граница проведена, но чужие сигналы продолжают биться в неё изнутри: Вацлав чувствует их как давление.")},
  {TEXT("V2.Success"),TEXT("Чужие телесные ощущения исчезли. Вацлав снова ощущает только собственное тело.")},
  {TEXT("K2.Present.Orp"),TEXT("Аурипигмент снимает мёртвый слой стеклянной пыли со всех лёгких.")},
  {TEXT("K2.Present.S"),TEXT("Сера заставляет живую ткань под ним расти и расправляться.")},
  {TEXT("K2.Missing.Orp"),TEXT("Ткань оживает, но под стеклянной коркой ей некуда расти: вдох чуть глубже, лёгкие по-прежнему ломкие.")},
  {TEXT("K2.Missing.S"),TEXT("Пыль снята, но истончённая ткань под ней не восстанавливается: лёгкие чистые, но слабые.")},
  {TEXT("K2.Success"),TEXT("Полный вдох: стеклянная пыль снята, ткань лёгких выросла заново.")},
  {TEXT("M3D.Present.Sb"),TEXT("Сурьма отделяет память Миклаша от чужих ролей.")},
  {TEXT("M3D.Present.Sal"),TEXT("Соль обводит границей собственную память.")},
  {TEXT("M3D.Present.Hg"),TEXT("Ртуть уводит отделённые роли в сон: теперь Миклаш играет их только во снах.")},
  {TEXT("M3D.Present.Orp"),TEXT("Аурипигмент разъедает отделённые чужие роли.")},
  {TEXT("M3D.Missing.Hg"),TEXT("Роли отделены и очерчены, но остаются в памяти: Миклаш слышит их как отдельные голоса.")},
  {TEXT("M3D.Missing.Orp"),TEXT("Роли отделены и очерчены, но остаются в памяти: Миклаш слышит их как отдельные голоса.")},
  {TEXT("M3D.Success"),TEXT("Собственная память: чужие роли отделены и больше не управляют Миклашем наяву.")},
  {TEXT("M3D.Transfer.Sleep"),TEXT("Ртуть уводит отделённые роли в сон: теперь Миклаш играет их только во снах.")},
  {TEXT("M3D.Transfer.Other"),TEXT("Ртуть переносит чужие роли в область «{dest}»: теперь они живут там, но по-прежнему управляют Миклашем наяву.")},
  {TEXT("M3T.Present.Sb"),TEXT("Сурьма разделяет собственное и чужие лица.")},
  {TEXT("M3T.Present.Sal"),TEXT("Соль очерчивает человеческий контур лица.")},
  {TEXT("M3T.Present.Orp"),TEXT("Аурипигмент уничтожает чужие формы.")},
  {TEXT("M3T.Present.S"),TEXT("Сера выращивает собственную ткань.")},
  {TEXT("M3T.Neutral.Hg"),TEXT("Ртуть ищет, что перенести, но чужие формы проросли во всё лицо: отдельно их не сдвинуть.")},
  {TEXT("M3T.Missing.Orp"),TEXT("Собственная ткань растёт, но чужие формы остаются поверх неё.")},
  {TEXT("M3T.Missing.S"),TEXT("Чужие формы уничтожены, но лицо не восстановлено: под ними открытая ткань.")},
  {TEXT("M3T.Success"),TEXT("Собственное лицо: чужие формы удалены, человеческая ткань восстановлена.")},
  {TEXT("T3T.Present.Sal"),TEXT("Соль обводит место сердца в груди и не даёт ему уйти снова.")},
  {TEXT("T3T.Present.Hg"),TEXT("Ртуть возвращает сердце из спины в грудь.")},
  {TEXT("T3T.Present.S"),TEXT("Сера возвращает силу ослабевшим ударам.")},
  {TEXT("T3T.Missing.Sal"),TEXT("Сердце возвращается, но без границы к вечеру снова сползает к позвоночнику.")},
  {TEXT("T3T.Missing.S"),TEXT("Сердце на месте, но бьётся слабо и сбивается.")},
  {TEXT("T3T.Success"),TEXT("Сердце на месте: оно снова в груди и бьётся в полную силу.")},
  {TEXT("T3T.Transfer.Chest"),TEXT("Ртуть возвращает сердце из спины в грудь.")},
  {TEXT("T3T.Transfer.Other"),TEXT("Ртуть переносит сердце в область «{dest}»: теперь оно бьётся там, но не на своём месте.")},
  {TEXT("T3V.Present.Sb"),TEXT("Сурьма отделяет слух от зрения: звуки перестают вспыхивать перед глазами.")},
  {TEXT("T3V.Present.S"),TEXT("Сера возвращает силу собственному зрению.")},
  {TEXT("T3V.Missing.S"),TEXT("Каналы разделены, но собственное зрение остаётся тусклым.")},
  {TEXT("T3V.Success"),TEXT("Разделённые чувства: звук снова слышен, а глаза снова видят.")},
  {TEXT("T3V.Transfer.Other"),TEXT("Ртуть переносит смешение в канал «{dest}»: теперь звуки отпечатываются там, а зрение по-прежнему тусклое.")},
 };
 auto Line=[&](const FString& Suffix){
  return Lines.FindRef(FName(*(E.ConditionId.ToString()+TEXT(".")+Suffix)));
 };
 const auto* Def=VTConditionFor(E.ConditionId);
 if(!Def)return {};
 if(E.ResultId==TEXT("Worse")){
  const auto Deep=Def->OverdeepSubstance;
  if(Deep!=EVTReagent::Empty&&(E.Mixture.Recipe.MixtureMask()&static_cast<uint8>(Deep))&&
     Def->IsOverdeep(Deep,Before->Progress.FindRef(Deep)+(E.Mixture.Heat==3?2:1)))
   return TEXT("Слишком глубокое воздействие вызвало боль и слабость. Прежние улучшения сохранились.");
  return TEXT("Пациент испытывает временную боль и слабость. Прежние улучшения сохранились.");
 }
 if(E.ResultId==TEXT("Success"))return Line(TEXT("Success"));
 if(E.SourceParameterId!=E.ParameterAfter){
  FString Transfer=Line(TEXT("Transfer.")+E.ParameterAfter.ToString());
  if(Transfer.IsEmpty())Transfer=Line(TEXT("Transfer.Other"));
  for(const auto& P:VTParameters())if(P.Id==E.ParameterAfter)Transfer.ReplaceInline(TEXT("{dest}"),P.Label);
  if(!Transfer.IsEmpty())return Transfer;
 }
 if(E.ResultId==TEXT("NoEffect")){
  if(Def->TransferMode==EVTTransferMode::Neutral&&(E.Mixture.Recipe.MixtureMask()&static_cast<uint8>(EVTReagent::Hg)))
   return Line(TEXT("Neutral.Hg"));
  return TEXT("Состояние пациента не изменилось.");
 }
 if(E.ResultId==TEXT("InsufficientDepth")){
  if(E.ConditionId==TEXT("B1"))return TEXT("Каменная короста на стопах растрескалась, но ещё держится.");
  if(E.ConditionId==TEXT("K2"))return TEXT("Вдох стал глубже, но в лёгких всё ещё слышен хруст.");
  if(E.ConditionId==TEXT("M3D"))return TEXT("Голоса чужих ролей стали тише, но Миклаш всё ещё их слышит.");
  if(E.ConditionId==TEXT("M3T"))return TEXT("Черты Миклаша проступают сквозь маски, но лицо ещё меняется.");
  return TEXT("Удары сердца окрепли, но ритм пока неровный.");
 }
 if(const auto* Missing=Def->MissingPreparation(*After)){
  const FString* Text=Lines.Find(Missing->ReactionId);
  if(Text&&After->CurrentParameterId==Def->StartParameterId&&
     (E.ConditionId!=TEXT("M3D")||After->Progress.Contains(EVTReagent::Sal)))return *Text;
 }
 for(const auto& Row:VTReagentRows){
  if(After->Progress.FindRef(Row.Reagent)<=Before->Progress.FindRef(Row.Reagent))continue;
  const auto Effect=Line(FString(TEXT("Present."))+Row.Key);
  if(!Effect.IsEmpty())return Effect;
 }
 return TEXT("Пациенту стало легче, но нарушение сохраняется.");
}
