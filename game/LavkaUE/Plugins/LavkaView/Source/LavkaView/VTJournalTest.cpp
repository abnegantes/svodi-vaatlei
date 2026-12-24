#include "VTJournal.h"
#if WITH_EDITOR
#include "VTRunSession.h"
#include "Engine/GameInstance.h"
#include "HAL/IConsoleManager.h"

static bool VTBookNavigation(){
 auto* S=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 S->CreateNewRun();
 FVTJournal J;
 J.Build(VTBuildBookView(*S));
 if(J.Page||J.Spreads.Num()!=17||J.Entries[2].Num()!=5||J.Entries[4].Num()!=13)return false;
 if(J.Jump.Contains(TEXT("Word.I"))||J.Jump.Contains(TEXT("Visit.T1")))return false;
 J.Open=true;
 J.Activate(J.Jump.FindChecked(TEXT("Lesson.Grounding")));
 if(!S->TryCompleteIntro()||!S->AdvanceReception(30)||!S->TryInviteVisitor()||!S->OpenAthanor()||!S->TrySetCup(2,EVTReagent::Sal))return false;
 J.Build(VTBuildBookView(*S));
 if(J.Page!=J.Jump.FindChecked(TEXT("Lesson.Grounding")))return false;
 J.Activate(J.Jump.FindChecked(TEXT("Visit.T1")));
 if(J.Spreads[J.Page].Chapter!=1||J.Entries[1].Num()!=1)return false;
 J.Activate(0);J.Back();
 if(J.Open||S->Athanor().Draft.MixtureMask()!=2||S->CurrentTreatment()->VisitId!=TEXT("T1"))return false;
 const FVTBookPart All[]={
#include "VTBookCatalog.inl"
 };
 TArray<FVTBookPart> Fixture;Fixture.Append(All,UE_ARRAY_COUNT(All));J.Build(Fixture);J.Open=true;
 for(int C=0;C<6;C++){
  J.Activate(J.Starts[C]);
  if(J.Spreads[J.Page].Chapter!=C||J.Spreads[J.Page].First!=-1)return false;
  for(auto& E:J.Entries[C]){
   J.Activate(J.Jump.FindChecked(E.Id));
   if(J.Spreads[J.Page].Chapter!=C)return false;
  }
 }
 J.Activate(J.Jump.FindChecked(TEXT("Reagent.Sal")));J.Activate(-10);
 if(J.Filter!=TEXT("Sal"))return false;
 J.Back();if(!J.Open||!J.Filter.IsEmpty())return false;
 J.Activate(0);J.Activate(-2);if(J.Page!=0)return false;
 for(int I=1;I<J.Spreads.Num();I++){J.Activate(-3);if(J.Page!=I)return false;}
 J.Activate(-3);return J.Page==J.Spreads.Num()-1;
}
static FAutoConsoleCommand VTJournalCheck(TEXT("vt.TestBookNavigation"),TEXT("Journal chapters, pages, state retention"),
 FConsoleCommandDelegate::CreateLambda([](){
  if(VTBookNavigation()){UE_LOG(LogTemp,Display,TEXT("VT_BOOK_NAV_OK"));}
  else {UE_LOG(LogTemp,Error,TEXT("VT_BOOK_NAV_FAILED"));}
 }));
#endif
