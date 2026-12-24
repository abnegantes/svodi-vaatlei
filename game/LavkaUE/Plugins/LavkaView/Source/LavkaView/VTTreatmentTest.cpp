#include "VTRunSession.h"
#include "VTVisitFixture.h"
#if WITH_EDITOR
#include "Engine/GameInstance.h"
#include "HAL/IConsoleManager.h"

#include "VTTreatmentDecor.h"
#include "VTDialogueLayout.h"

static bool VTCheckLloysFirstDay(){
 auto* S=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 S->CreateNewRun();
 if(!S->TryCompleteIntro())return false;
 for(int32 I=0;I<2;++I){
  if(!S->AdvanceReception(30)||!S->TryInviteVisitor())return false;
  const auto* V=S->Visits().Current();
  if(!V||!*V->Greeting||!*V->Request||!*V->News||!*V->Farewell||!*V->CuredFarewell||
     V->LineFor(3,true)==V->LineFor(3,false)||!S->TryEndVisit())return false;
 }
 if(!S->AdvanceReception(30)||!S->TryInviteVisitor()||!S->IsGuestDialogue())return false;
 const auto* G=S->CurrentTreatment();
 const auto* V=S->Visits().Current();
 if(!G||G->VisitId!=TEXT("L1")||G->IsPatient()||!V||!*V->Greeting||!*V->Request||!*V->News||
    !*V->Farewell||V->LineFor(3,true)!=V->Farewell||S->OpenAthanor()||S->CanOpenTreatment()||
    S->OpenTreatment()||!S->InspectionView().Rows.IsEmpty())return false;
 for(const int32 W:{1074,1600}){
  const FVTDialogueLayout L(W,900,true);
  if(L.Rows!=3||L.Step(0,1)!=2||L.Step(2,-1)!=0||L.Step(3,1)!=L.BackIndex)return false;
  for(int32 I=0;I<3;++I)
   if(L.Hit({L.X+10,L.Y+(I+.5f)*L.RowHeight})!=(I==0?0:I+1))return false;
 }
 return S->SetTalking(false)&&S->SetTalking(true)&&S->IsGuestDialogue()&&S->TryEndVisit()&&
  G->Status==EVTVisitStatus::Completed&&!G->bCountedAsSuccess&&S->GetCuredPatients()==0&&
  S->Visits().Phase==FVTVisitQueue::EPhase::Free&&S->CanRest();
}
static FAutoConsoleCommand VTLloysTest(TEXT("vt.TestLloys"),TEXT("First day guest, menu and end of reception"),
 FConsoleCommandDelegate::CreateLambda([](){
  if(VTCheckLloysFirstDay()){UE_LOG(LogTemp,Display,TEXT("VT_LLOYS_OK"));}
  else {UE_LOG(LogTemp,Error,TEXT("VT_LLOYS_FAILED"));}
 }));

static bool VTCheckInspectionResults(){
 using Phase=FVTVisitQueue::EPhase;
 auto* S=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 S->CreateNewRun();
 if(!S->TryCompleteIntro())return false;
 FVTInspectionSelection UI;
 auto Hit=[&](FVector2f P){return UI.Hit(P*(4.f/3.f));};
 auto Click=[&](FVector2f P){return UI.Select(*S,Hit(P));};
 struct FExpected {FName Visit,Parameter; const TCHAR* State;};
 const FExpected Expected[]={
  {TEXT("T1"),TEXT("Hearing"),TEXT("Усиление")},
  {TEXT("B1"),TEXT("Legs"),TEXT("Уплотнение")},
  {TEXT("V2"),TEXT("Internal"),TEXT("Смещение")},
  {TEXT("K2"),TEXT("Chest"),TEXT("Повреждение")},
  {TEXT("M3"),TEXT("Memory"),TEXT("Чужое содержание")},
  {TEXT("M3"),TEXT("Head"),TEXT("Замена ткани")},
  {TEXT("T3"),TEXT("Back"),TEXT("Смещение")},
  {TEXT("T3"),TEXT("Vision"),TEXT("Смешение")}
 };
 int32 Sockets=0,Checks=0;
 for(int32 Day=0;Day<3;++Day){
  if(Day==2&&!FVTVisitFixture::Lloys(S,true))return false;
  for(int32 Slot=0;Slot<2;++Slot){
   if(!S->AdvanceReception(30)||!S->TryInviteVisitor()||!S->OpenAthanor()||!S->OpenTreatment())return false;
   UI.Refresh(*S);
   const int32 Grace=S->GetGrace(),Mizva=UI.View.Mizva;
   const int32 Residue=S->GetResidue();
   if(UI.Result()||UI.ShowsSocket())return false;
   int32 Counts[3]={};
   for(int32 I=0;I<VTParameters().Num();++I){
    const auto& P=VTParameters()[I];
    const int32 D=static_cast<int32>(P.Area);
    if(!Counts[D]&&(!Click({316.f,209.f+99.f*D})||UI.Result()||UI.ShowsSocket()))return false;
    const auto Target=VTTreatmentAnchors()[I].Plate;
    if(UI.View.Rows[I].bInspected||!UI.View.Rows[I].Findings.IsEmpty()||!UI.View.Rows[I].StateLabel.IsEmpty())return false;
    const FExpected* Match=nullptr;
    for(const auto& E:Expected)if(E.Visit==UI.View.VisitId&&E.Parameter==P.Id)Match=&E;
    if(!Click(Target))return false;
    const auto* Row=UI.Result();
    if(!Row||Row->Request.ParameterId!=P.Id||Row->Findings.Num()!=1||Row->Findings[0].IsEmpty()||
       UI.ShowsSocket()!=(Match!=nullptr)||Row->StateLabel!=(Match?Match->State:TEXT(""))||
       (Row->Findings[0]==TEXT("Без нарушений"))!=(Match==nullptr))return false;
    const FString Note=Row->Findings[0];
    ++Counts[D];
    if(!Click(Target)||!UI.Result()||UI.Result()->Findings.Num()!=1||UI.Result()->Findings[0]!=Note||
       UI.ShowsSocket()!=(Match!=nullptr)||UI.View.Count(P.Area)!=Counts[D])return false;
    ++Checks;
    if(Match)++Sockets;
   }
   if(UI.View.Count(EVTDomain::Body)!=7||UI.View.Count(EVTDomain::Perception)!=9||
      UI.View.Count(EVTDomain::Spirit)!=4||S->GetResidue()!=Residue||UI.View.Mizva!=Mizva||
      S->GetGrace()!=Grace||!S->CurrentTreatment()->Experiments.IsEmpty())return false;
   if(!S->CloseTreatment(Phase::Talking)||!S->TryEndVisit())return false;
  }
  if(Day<2&&(!S->AdvanceReception(30)||!S->TryInviteVisitor()||!S->TryEndVisit()))return false;
  if(Day<2&&(!S->TryRest()||!S->TryFinishOfferings()||!S->TryCompleteNightmare()))return false;
 }
 return Checks==120&&Sockets==8;
}
static FAutoConsoleCommand VTInspectionResultsTest(TEXT("vt.TestInspectionResults"),TEXT("Inspection results and socket visibility across six visits"),
 FConsoleCommandDelegate::CreateLambda([](){
  if(VTCheckInspectionResults()){UE_LOG(LogTemp,Display,TEXT("VT_INSPECTION_RESULTS_OK"));}
  else{UE_LOG(LogTemp,Error,TEXT("VT_INSPECTION_RESULTS_FAILED"));}
 }));

static bool VTCheckSpiritSelection(){
 using Phase=FVTVisitQueue::EPhase;
 auto* S=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 S->CreateNewRun();
 if(!S->TryCompleteIntro())return false;
 FVTInspectionSelection UI;
 auto Hit=[&](FVector2f P){return UI.Hit(P*(4.f/3.f));};
 auto Click=[&](FVector2f P){return UI.Select(*S,Hit(P));};
 const FName Order[]={TEXT("Sleep"),TEXT("Memory"),TEXT("Attachment"),TEXT("Emotions")};
 for(int32 Day=0;Day<3;++Day){
  if(Day==2&&!FVTVisitFixture::Lloys(S,true))return false;
  for(int32 Slot=0;Slot<2;++Slot){
   if(!S->AdvanceReception(30)||!S->TryInviteVisitor()||!S->OpenAthanor()||!S->OpenTreatment())return false;
   UI.Refresh(*S);
   const int32 Grace=S->GetGrace(),Mizva=UI.View.Mizva;
   if(UI.Area!=EVTDomain::Body||UI.Selected()!=INDEX_NONE||Hit({316,407})!=FVTInspectionSelection::FirstArea+2)return false;
   if(!Click({316,407})||UI.Area!=EVTDomain::Spirit||UI.Selected()!=INDEX_NONE||UI.View.Count(EVTDomain::Spirit))return false;
   int32 Count=0;
   for(FName Id:Order){
    const auto* Anchor=VTTreatmentAnchors().FindByPredicate([&](const FVTTreatmentAnchor& Item){return Item.ParameterId==Id;});
    if(!Anchor)return false;
    const int32 Action=Hit(Anchor->Plate);
    const int32 I=FVTInspectionSelection::Index(Action);
    if(!UI.View.Rows.IsValidIndex(I)||VTParameters()[I].Id!=Id)return false;
    const auto* A=VTTreatmentAnchors().FindByPredicate([&](const FVTTreatmentAnchor& Item){return Item.ParameterId==Id;});
    if(!A||A->IsPair()||Hit(A->Plate)!=Action)return false;
    for(float Delta:{-16.f,0.f,16.f})if(Hit(A->Primary+FVector2f(0,Delta))!=Action)return false;
    const auto& Before=UI.View.Rows[I];
    if(Before.bInspected||!Before.StateLabel.IsEmpty()||!Before.Findings.IsEmpty())return false;
    if(!Click(A->Primary)||!Click(A->Plate)||!UI.Select(*S,Action))return false;
    const auto& Result=UI.View.Rows[I];
    const bool Foreign=UI.View.VisitId==TEXT("M3")&&Id==TEXT("Memory");
    ++Count;
    if(UI.Selected()!=I||UI.View.Count(EVTDomain::Spirit)!=Count||Result.Findings.Num()!=1||
       Result.StateLabel!=(Foreign?TEXT("Чужое содержание"):TEXT("")))return false;
   }
   const int32 Last=UI.Selected();
   if(!Click({316,209})||UI.Selected()!=INDEX_NONE||UI.Select(*S,FVTInspectionSelection::FirstAction+Last)||
      !Click({316,308})||UI.Selected()!=INDEX_NONE||!Click({316,407})||UI.Selected()!=Last)return false;
   if(!S->CloseTreatment(Phase::Athanor)||!S->OpenTreatment()||!S->CloseTreatment(Phase::Talking)||
      !S->OpenAthanor()||!S->OpenTreatment())return false;
   UI.Refresh(*S);
   if(UI.Area!=EVTDomain::Spirit||UI.Selected()!=Last||UI.View.Count(EVTDomain::Body)!=0||
      UI.View.Count(EVTDomain::Perception)!=0||UI.View.Count(EVTDomain::Spirit)!=4||
      UI.View.Mizva!=Mizva||S->GetGrace()!=Grace||!S->CurrentTreatment()->Experiments.IsEmpty())return false;
   if(!S->CloseTreatment(Phase::Talking)||!S->TryEndVisit())return false;
  }
  if(Day<2&&(!S->AdvanceReception(30)||!S->TryInviteVisitor()||!S->TryEndVisit()))return false;
  if(Day<2&&(!S->TryRest()||!S->TryFinishOfferings()||!S->TryCompleteNightmare()))return false;
 }
 return true;
}
static FAutoConsoleCommand VTSpiritSelectionTest(TEXT("vt.TestSpiritSelection"),TEXT("Spirit targets and visit isolation"),
 FConsoleCommandDelegate::CreateLambda([](){
  if(VTCheckSpiritSelection()){UE_LOG(LogTemp,Display,TEXT("VT_SPIRIT_SELECTION_OK"));}
  else{UE_LOG(LogTemp,Error,TEXT("VT_SPIRIT_SELECTION_FAILED"));}
 }));

static bool VTCheckPerceptionSelection(){
 using Phase=FVTVisitQueue::EPhase;
 auto* S=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 S->CreateNewRun();
 if(!S->TryCompleteIntro())return false;
 FVTInspectionSelection UI;
 auto Hit=[&](FVector2f P){return UI.Hit(P*(4.f/3.f));};
 auto Click=[&](FVector2f P){return UI.Select(*S,Hit(P));};
 const TCHAR* Labels[]={TEXT("Усиление"),TEXT(""),TEXT("Смещение"),TEXT(""),TEXT(""),TEXT("Смешение")};
 const FName Targets[]={TEXT("Hearing"),NAME_None,TEXT("Internal"),NAME_None,NAME_None,TEXT("Vision")};
 for(int32 Day=0;Day<3;++Day){
  if(Day==2&&!FVTVisitFixture::Lloys(S,true))return false;
  for(int32 Slot=0;Slot<2;++Slot){
   const int32 Case=Day*2+Slot;
   if(!S->AdvanceReception(30)||!S->TryInviteVisitor()||!S->OpenAthanor()||!S->OpenTreatment())return false;
   UI.Refresh(*S);
   const int32 Grace=S->GetGrace(),Mizva=UI.View.Mizva;
   if(UI.Area!=EVTDomain::Body||UI.Selected()!=INDEX_NONE||Hit({316,407})!=FVTInspectionSelection::FirstArea+2)return false;
   const int32 BodyAction=Hit(VTTreatmentAnchors()[0].Plate);
   if(!UI.Select(*S,BodyAction)||!Click({316,308})||UI.Area!=EVTDomain::Perception||
      UI.Selected()!=INDEX_NONE||UI.Select(*S,BodyAction)||UI.View.Count(EVTDomain::Perception))return false;
   int32 Row=0;
   for(int32 I=0;I<VTParameters().Num();++I){
    const auto& P=VTParameters()[I];
    if(P.Area!=EVTDomain::Perception)continue;
    const auto* A=VTTreatmentAnchors().FindByPredicate([&](const FVTTreatmentAnchor& Item){return Item.ParameterId==P.Id;});
    if(!A)return false;
    const int32 Action=Hit(A->Plate);
    if(!A||FVTInspectionSelection::Index(Action)!=I||Hit(A->Plate)!=Action)return false;
    for(float Delta:{-3.f,0.f,3.f}){
     const FVector2f Offset(0,Delta);
     if(Hit(A->Primary+Offset)!=Action||(A->IsPair()&&Hit(A->Secondary+Offset)!=Action))return false;
    }
    const auto& Before=UI.View.Rows[I];
    if(Before.bInspected||!Before.StateLabel.IsEmpty()||!Before.Findings.IsEmpty())return false;
    if(!Click(A->Primary)||!Click(A->Plate)||!UI.Select(*S,Action)||(A->IsPair()&&!Click(A->Secondary)))return false;
    ++Row;
    const auto& Result=UI.View.Rows[I];
    if(UI.Selected()!=I||UI.View.Count(EVTDomain::Perception)!=Row||Result.Findings.Num()!=1||
       Result.StateLabel!=(P.Id==Targets[Case]?Labels[Case]:TEXT("")))return false;
   }
   const int32 Last=UI.Selected();
   if(Row!=9||!Click({316,209})||UI.Selected()!=0||!Click({316,308})||UI.Selected()!=Last)return false;
   if(!S->CloseTreatment(Phase::Athanor)||!S->OpenTreatment())return false;
   UI.Refresh(*S);
   if(UI.Area!=EVTDomain::Perception||UI.Selected()!=Last||UI.View.Count(EVTDomain::Body)!=1||
      UI.View.Count(EVTDomain::Perception)!=9||UI.View.Count(EVTDomain::Spirit)!=0||
      UI.View.Mizva!=Mizva||S->GetGrace()!=Grace||!S->CurrentTreatment()->Experiments.IsEmpty())return false;
   if(!S->CloseTreatment(Phase::Talking)||!S->TryEndVisit())return false;
  }
  if(Day<2&&(!S->AdvanceReception(30)||!S->TryInviteVisitor()||!S->TryEndVisit()))return false;
  if(Day<2&&(!S->TryRest()||!S->TryFinishOfferings()||!S->TryCompleteNightmare()))return false;
 }
 return true;
}
static FAutoConsoleCommand VTPerceptionSelectionTest(TEXT("vt.TestPerceptionSelection"),TEXT("Perception targets and visit isolation"),
 FConsoleCommandDelegate::CreateLambda([](){
  if(VTCheckPerceptionSelection()){UE_LOG(LogTemp,Display,TEXT("VT_PERCEPTION_SELECTION_OK"));}
  else{UE_LOG(LogTemp,Error,TEXT("VT_PERCEPTION_SELECTION_FAILED"));}
 }));

static bool VTCheckBodySelection(){
 using Phase=FVTVisitQueue::EPhase;
 auto* S=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 S->CreateNewRun();
 if(!S->TryCompleteIntro())return false;
 FVTInspectionSelection UI;
 auto Hit=[&](FVector2f P){return UI.Hit(P*(4.f/3.f));};
 if(Hit({5,5})!=INDEX_NONE||Hit({430,210})!=INDEX_NONE)return false;
 const TCHAR* Expected[]={TEXT(""),TEXT("Уплотнение"),TEXT(""),TEXT("Повреждение"),TEXT("Замена ткани"),TEXT("Смещение")};
 const int32 Target[]={-1,6,-1,1,0,3};
 for(int32 Day=0;Day<3;++Day){
  if(Day==2&&!FVTVisitFixture::Lloys(S,true))return false;
  for(int32 Slot=0;Slot<2;++Slot){
   const int32 Case=Day*2+Slot;
   if(!S->AdvanceReception(30)||!S->TryInviteVisitor()||!S->OpenAthanor()||!S->OpenTreatment())return false;
   if(UI.Select(*S,Hit(VTTreatmentAnchors()[0].Plate)))return false; // stale selection
   UI.Refresh(*S);
   if(UI.Selected()!=INDEX_NONE||UI.View.Count(EVTDomain::Body)!=0)return false;
   const int32 Grace=S->GetGrace(),Mizva=UI.View.Mizva;
   for(int32 I=0;I<7;++I){
    const auto& A=VTTreatmentAnchors()[I];
    const int32 Action=Hit(A.Primary);
    if(FVTInspectionSelection::Index(Action)!=I||Hit(A.Plate)!=Action||Hit(A.Primary)!=Action||
       (A.IsPair()&&Hit(A.Secondary)!=Action))return false;
    const auto& Before=UI.View.Rows[I];
    if(Before.bInspected||!Before.StateLabel.IsEmpty()||!Before.Findings.IsEmpty())return false;
    if(!UI.Select(*S,Action)||!UI.Select(*S,Hit(A.Plate))||!UI.Select(*S,Hit(A.Primary)))return false;
    const auto& Result=UI.View.Rows[I];
    if(UI.Selected()!=I||UI.View.Count(EVTDomain::Body)!=I+1||Result.Findings.Num()!=1||
       Result.StateLabel!=(Target[Case]==I?Expected[Case]:TEXT("")))return false;
   }
   if(!S->CloseTreatment(Phase::Athanor)||UI.Select(*S,Hit(VTTreatmentAnchors()[0].Plate))||!S->OpenTreatment())return false;
   UI.Refresh(*S);
   if(UI.Selected()!=6||UI.View.Count(EVTDomain::Body)!=7||UI.View.Count(EVTDomain::Perception)||
      UI.View.Count(EVTDomain::Spirit)||UI.View.Mizva!=Mizva||S->GetGrace()!=Grace||!S->CurrentTreatment()->Experiments.IsEmpty())return false;
   if(!S->CloseTreatment(Phase::Talking)||!S->TryEndVisit())return false;
  }
  if(Day<2&&(!S->AdvanceReception(30)||!S->TryInviteVisitor()||!S->TryEndVisit()))return false;
  if(Day<2&&(!S->TryRest()||!S->TryFinishOfferings()||!S->TryCompleteNightmare()))return false;
 }
 return true;
}
static FAutoConsoleCommand VTBodySelectionTest(TEXT("vt.TestBodySelection"),TEXT("Body hit targets and observations"),
 FConsoleCommandDelegate::CreateLambda([](){
  if(VTCheckBodySelection()){UE_LOG(LogTemp,Display,TEXT("VT_BODY_SELECTION_OK"));}
  else{UE_LOG(LogTemp,Error,TEXT("VT_BODY_SELECTION_FAILED"));}
 }));

// Editor fixture only. No gameplay command can grant progress or fabricate a result.
bool VTCheckVisitPersistence(){
 using Phase=FVTVisitQueue::EPhase;
 using R=EVTReagent;
 auto* S=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 S->CreateNewRun();
 if(!S->TryCompleteIntro()||S->OpenTreatment())return false;
 for(int32 Day=1;Day<3;++Day){
  if(!S->TryRest()||!S->TryFinishOfferings()||!S->TryCompleteNightmare())return false;
 }
 if(!FVTVisitFixture::Lloys(S,true)||!S->AdvanceReception(30)||!S->TryInviteVisitor()||
    !S->OpenTreatment()||!S->Visits().InTreatment()||S->OpenAthanor()||
    !S->CloseTreatment(Phase::Athanor))return false;
 auto* Visit=S->Treatments.Find(TEXT("M3"));
 if(!Visit||Visit->Conditions.Num()!=2)return false;
 // Prepare a rack flask, a central flask and a draft in three different locations.
 if(!S->TrySetCup(0,R::Orp)||!S->TryIgnite(2)||!S->TryStoreCompound(1)||
    !S->TrySetCup(2,R::Sal)||!S->TryIgnite(1)||!S->TrySetCup(4,R::S))return false;
 const auto RackId=S->Athanor().Flasks[1].Id;
 const auto CenterId=S->Athanor().Flasks[0].Id;
 if(!S->OpenTreatment()||!S->Visits().InTreatment()||S->OpenTreatment()||
    S->CloseTreatment(Phase::AtCounter)||S->TryGround()||S->TryRest()||S->TryEndVisit()||
    S->TrySetCup(1,R::Sal)||S->TryIgnite(1))return false;
 const auto Initial=S->InspectionView();
 const auto* Memory=Initial.Rows.FindByPredicate([](const FVTInspectionRow& Row){
  return Row.Request.ParameterId==TEXT("Memory");
 });
 if(!Memory||!S->TryInspect(Memory->Request))return false;
 // Simulate prior treatment before exercising the return path.
 Visit->Mizva=3;
 auto& Mind=Visit->Conditions[0];
 Mind.Progress.Add(R::Sb,1);
 Mind.Progress.Add(R::Sal,1);
 Mind.bTransferPerformed=true;
 Mind.CurrentParameterId=TEXT("Sleep");
 auto& Record=Visit->Experiments.AddDefaulted_GetRef();
 const auto Id=FGuid::NewGuid();
 Record.RequestId=Id;
 Record.ConditionId=Mind.ConditionId;
 Record.SourceParameterId=TEXT("Memory");
 Record.DestinationParameterId=TEXT("Sleep");
 Record.ResultId=TEXT("InsufficientDepth");
 Record.Mixture.Id=S->Table.NextId++;
 Record.Mixture.Heat=2;
 Record.Mixture.Recipe.Cups[0]=R::Sal;
 Record.Mixture.Recipe.Cups[1]=R::Sb;
 Record.Mixture.Recipe.Cups[2]=R::Hg;
 Record.MizvaBefore=Record.MizvaAfter=3;
 Record.GraceBefore=Record.GraceAfter=S->GetGrace();
 const int32 Grace=S->GetGrace(),Uses=S->GroundUsesLeft();
 if(!S->CloseTreatment(Phase::Talking)||S->CloseTreatment(Phase::Talking)||!S->SetTalking(false)||
    S->TryInspect(Memory->Request)||!S->TryGround()||S->GetGrace()!=Grace-2||
    S->GroundUsesLeft()!=Uses-1||!S->SetTalking(true)||!S->OpenTreatment())return false;
 if(!S->CloseTreatment(Phase::Athanor)||!S->OpenTreatment())return false;
 const auto* After=S->CurrentTreatment();
 if(After!=Visit||After->Status!=EVTVisitStatus::Active||After->Mizva!=3||
    After->Conditions.Num()!=2||After->Experiments.Num()!=1||
    !After->InspectedParameterIds.Contains(TEXT("Memory"))||
    !After->ObservedSymptomIds.Contains(TEXT("M3D.Roles"))||
    S->InspectionView().Count(EVTDomain::Spirit)!=1||!S->TryInspect(Memory->Request))return false;
 const auto& C=After->Conditions[0];
 const auto& E=After->Experiments[0];
 const auto& Table=S->Athanor();
 if(C.CurrentParameterId!=TEXT("Sleep")||!C.bTransferPerformed||C.bResolved||
    C.Progress.FindRef(R::Sb)!=1||C.Progress.FindRef(R::Sal)!=1||
    !After->Conditions[1].Progress.IsEmpty()||E.RequestId!=Id||E.Mixture.Recipe.Cups[2]!=R::Hg||
    E.ResultId!=TEXT("InsufficientDepth")||E.GraceAfter!=Grace||E.DestinationParameterId!=TEXT("Sleep")||
    Table.Flasks[1].Id!=RackId||Table.Flasks[0].Id!=CenterId||Table.Draft.Cups[4]!=R::S||
    Table.Residue!=1||S->GetGrace()!=Grace-2||S->GetCuredPatients()!=0)return false;
 if(!S->CloseTreatment(Phase::Talking)||!S->TryEndVisit()||!S->AdvanceReception(30)||
    !S->TryInviteVisitor()||!S->OpenTreatment())return false;
 const auto* Next=S->CurrentTreatment();
 if(!Next||Next->VisitId!=TEXT("T3")||Next->Mizva!=2||!Next->Experiments.IsEmpty()||
    !Next->InspectedParameterIds.IsEmpty()||S->TryInspect(Memory->Request)||Table.Draft.MixtureMask()||
    Table.Flasks[1].Id!=RackId||S->TreatmentFor(TEXT("M3"))->Experiments.Num()!=1)return false;
 S->CreateNewRun();
 return !S->CurrentTreatment()&&!S->TreatmentFor(TEXT("M3"))&&!Table.Flasks[1].Filled();
}
static FAutoConsoleCommand VTVisitPersistenceTest(TEXT("vt.TestVisitPersistence"),
 TEXT("Check treatment re-entry, grounding and isolation of consecutive visits."),
 FConsoleCommandDelegate::CreateLambda([](){
  if(VTCheckVisitPersistence()){UE_LOG(LogTemp,Display,TEXT("VT_VISIT_PERSISTENCE_OK"));}
  else {UE_LOG(LogTemp,Error,TEXT("VT_VISIT_PERSISTENCE_FAILED"));}
 }));

namespace {
bool VTCheckInspection(UVTRunSession* S,FVTInspectionRequest& Previous){
 const auto* State=S->CurrentTreatment();
 const auto Initial=S->InspectionView();
 if(S->TryInspect(Previous))return false;
 if(!State->IsPatient())return Initial.Rows.IsEmpty()&&Initial.Mizva==INDEX_NONE;
 if(Initial.Rows.Num()!=20||Initial.Mizva!=State->Mizva||Initial.VisitId!=State->VisitId)return false;
 Previous=Initial.Rows[0].Request;
 if(S->TryInspect({Previous.VisitToken,TEXT("Mizva")})||S->TryInspect({Previous.VisitToken,TEXT("T1.Noise")}))return false;
 if(!S->OpenAthanor()||!S->TrySetCup(0,EVTReagent::Sal))return false;
 if(State->VisitId==TEXT("T1")&&(!S->TryIgnite(2)||!S->TryStoreCompound(1)||!S->TrySetCup(0,EVTReagent::Sal)))return false;
 const auto Flask=S->Athanor().Flasks[1].Id;
 const int32 Grace=S->GetGrace(),Residue=S->GetResidue();
 for(const auto& Row:Initial.Rows){
  if(Row.bInspected||!Row.Findings.IsEmpty()||!S->TryInspect(Row.Request)||!S->TryInspect(Row.Request))return false;
 }
 if(!S->CloseAthanor(true)||S->TryInspect(Previous)||!S->SetTalking(true))return false;
 const auto After=S->InspectionView();
 if(After.Rows.Num()!=20||After.Count(EVTDomain::Body)!=7||
    After.Count(EVTDomain::Perception)!=9||After.Count(EVTDomain::Spirit)!=4)return false;
 for(const auto& Row:After.Rows){
  const bool Affected=State->Conditions.ContainsByPredicate([&](const FVTConditionState& C){
   return C.CurrentParameterId==Row.Request.ParameterId;
  });
  if(!Row.bInspected||Row.Findings.Num()!=1||Row.Findings[0].IsEmpty()||
     (Row.Findings[0]==TEXT("Без нарушений"))==Affected)return false;
 }
 return State->InspectedParameterIds.Num()==20&&State->ObservedSymptomIds.Num()==State->Conditions.Num()&&
  State->Experiments.IsEmpty()&&State->Mizva==Initial.Mizva&&S->GetGrace()==Grace&&S->GetResidue()==Residue&&
  S->Athanor().Flasks[1].Id==Flask&&S->Athanor().Draft.Cups[0]==EVTReagent::Sal;
}
bool VTCheckTreatmentState(){
 auto* S=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 S->CreateNewRun();
 if(S->CurrentTreatment()||S->TryInviteVisitor()||!S->TryCompleteIntro())return false;
 FVTInspectionRequest Previous;
 constexpr int32 Expected[][3]={{4,4,INDEX_NONE},{3,4,INDEX_NONE},{INDEX_NONE,2,2}};
 for(int32 Day=0;Day<3;++Day){
  for(int32 Slot=0;Slot<3;++Slot){
   if(!S->AdvanceReception(30)||S->CurrentTreatment()||!S->TryInviteVisitor())return false;
   const auto* State=S->CurrentTreatment();
   const int32 Mizva=Expected[Day][Slot];
   if(!State||State->VisitId!=S->Athanor().VisitId||State->Status!=EVTVisitStatus::Active||
      State->Mizva!=Mizva||State->IsPatient()!=(Mizva!=INDEX_NONE)||
      State->Conditions.Num()!=(Mizva==INDEX_NONE?0:Day==2?2:1)||!State->Experiments.IsEmpty()||
      !State->InspectedParameterIds.IsEmpty()||State->bCountedAsSuccess)return false;
   if(!VTCheckInspection(S,Previous))return false;
   const FName Id=State->VisitId;
   if(S->TryInviteVisitor()||S->IsGuestDialogue()!=(Mizva==INDEX_NONE))return false;
   if(Mizva==INDEX_NONE){
    if(S->OpenAthanor()||S->OpenTreatment()||!S->SetTalking(false))return false;
   }else if(!S->OpenAthanor()||S->TryEndVisit()||!S->CloseAthanor(true))return false;
   if(S->CurrentTreatment()!=State||!S->SetTalking(true)||S->CurrentTreatment()!=State)return false;
   if(Id==TEXT("T1"))FVTVisitFixture::ResolveTomas(S);
   if(!S->TryEndVisit()||S->CurrentTreatment()||S->TryEndVisit()||S->GetCuredPatients()!=1)return false;
   const auto* Past=S->TreatmentFor(Id);
   if(!Past||Past->bCountedAsSuccess!=(Id==TEXT("T1"))||Past->Status!=((Mizva==INDEX_NONE||Id==TEXT("T1"))?EVTVisitStatus::Completed:EVTVisitStatus::Released))return false;
  }
  if(Day<2&&(!S->TryRest()||!S->TryFinishOfferings()||!S->TryCompleteNightmare()))return false;
 }
 const auto* First=S->TreatmentFor(TEXT("T1"));
 const auto* Return=S->TreatmentFor(TEXT("T3"));
 if(!First||!Return||First==Return||First->Mizva!=4||Return->Mizva!=2)return false;
 S->CreateNewRun();
 return !S->CurrentTreatment()&&!S->TreatmentFor(TEXT("T1"))&&!S->TreatmentFor(TEXT("M3"))&&!S->TreatmentFor(TEXT("T3"));
}
static FAutoConsoleCommand VTTreatmentStateTest(TEXT("vt.TestTreatmentState"),
 TEXT("Check patient state across nine visits in an isolated run."),
 FConsoleCommandDelegate::CreateLambda([](){
  if(VTCheckTreatmentState()){UE_LOG(LogTemp,Display,TEXT("VT_TREATMENT_STATE_OK"));}
  else {UE_LOG(LogTemp,Error,TEXT("VT_TREATMENT_STATE_FAILED"));}
 }));
}
#endif
