#include "VTJournal.h"
#if WITH_EDITOR
#include "VTRunSession.h"
#include "Engine/GameInstance.h"
#include "HAL/IConsoleManager.h"

#include "VTVisitFixture.h"
static bool VTBookmarkCheck(bool Skip){
 auto* S=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 S->CreateNewRun();
 FVTJournal J;
 auto CheckReagents=[&](int32 Count){
  J.Build(VTBuildBookView(*S));
  if(J.Entries[2].Num()!=Count)return false;
  for(const auto& Row:VTReagentRows){
   const FString Entry=FString(TEXT("Reagent."))+Row.Key;
   const bool Available=S->IsReagentUnlocked(Row.Reagent);
   if(J.Jump.Contains(Entry)!=Available||S->HasBookPart(Entry+TEXT(".GeneralInfo"))!=Available)return false;
   if(Available&&!J.Entries[2].ContainsByPredicate([&](const FVTJournalEntry& E){
    return E.Id==Entry&&E.Title==Row.DisplayName&&E.Art==Row.Key;
   }))return false;
  }
  return true;
 };
 if(!CheckReagents(3))return false;
 J.Collect(*S);
 if(!J.Notes.IsEmpty()||!S->TryCompleteIntro())return false;
 J.Collect(*S);
 if(J.Notes.Num()!=1||J.Notes[0].Title!=TEXT("Видение · День I"))return false;
 if(!J.UpdateRow()||J.UpdateRow())return false;
 J.Notes.Add({TEXT("Reagent.Sal"),TEXT("Соль"),TEXT("")});
 if(!J.UpdateRow()||J.UpdateRow())return false;
 J.ResolveNote(*S,true,1);
 if(!J.Open||J.Page!=J.Jump.FindChecked(TEXT("Reagent.Sal")))return false;
 J.Back();
 if(J.UpdateRow()||J.Notes.Num()!=1)return false;
 J.ViewedEntry(J.Notes[0].Entry);
 if(J.UpdateRow()||!J.Notes.IsEmpty())return false;
 for(int32 I=0;I<=J.Capacity;++I)J.Notes.Add({FString::FromInt(I),TEXT(""),TEXT("")});
 if(!J.UpdateRow()||J.UpdateRow()||J.Notes.Last().Announced)return false;
 J.FirstNote=J.Capacity;
 if(!J.UpdateRow()||J.UpdateRow())return false;
 J.ResolveNote(*S,false,J.FirstNote);
 if(J.UpdateRow()||J.FirstNote!=0)return false;
 J.Notes.Reset();
 if(S->MarkBookRead(TEXT("Reagent.Hg.GeneralInfo"))||S->MarkBookRead(TEXT("Reagent.Sb.GeneralInfo")))return false;
 if(!Skip){
  for(int I=0;I<3;++I){
   if(!S->AdvanceReception(30)||!S->TryInviteVisitor()||S->IsOnRack(EVTReagent::Hg))return false;
   if(I==2&&(!S->IsGuestDialogue()||!S->SetTalking(false)||S->IsOnRack(EVTReagent::Hg)||!S->SetTalking(true)))return false;
   if(!S->TryEndVisit())return false;
  }
  if(!S->IsOnRack(EVTReagent::Hg)||S->Visits().Day!=1)return false;
  J.Collect(*S);
 }
 auto Night=[&](){return S->TryRest()&&S->TryFinishOfferings()&&S->TryCompleteNightmare();};
 if(Skip&&!Night())return false;
 J.Collect(*S);
 if(!CheckReagents(4)||!S->IsOnRack(EVTReagent::Hg)||J.Notes.IsEmpty()||J.Notes[0].Entry!=TEXT("Reagent.Hg")||S->HasBookPart(TEXT("Reagent.Hg.Description")))return false;
 const auto Phase=S->Visits().Phase;
 J.ResolveNote(*S,true);
 if(!J.Open||J.Page!=J.Jump.FindChecked(TEXT("Reagent.Hg")))return false;
 J.Back();
 if(J.Open||S->Visits().Phase!=Phase)return false;
 if(!Skip&&!Night())return false;
 J.Collect(*S);
 for(const auto& N:J.Notes)if(N.Entry==TEXT("Reagent.Hg"))return false;
 if(!Night()||!CheckReagents(4)||!FVTVisitFixture::Lloys(S)||!CheckReagents(5))return false;
 J.Collect(*S);J.Collect(*S);
 int Gifts=0;
 for(const auto& N:J.Notes)if(N.Entry==TEXT("Reagent.Sb"))++Gifts;
 return Gifts==1&&S->IsOnRack(EVTReagent::Sb);
}
static FAutoConsoleCommand VTBookmarkCommand(TEXT("vt.TestBookmark"),TEXT("Lloys, morning delivery, journal navigation and antimony"),
 FConsoleCommandDelegate::CreateLambda([](){
  if(VTBookmarkCheck(false)&&VTBookmarkCheck(true)){UE_LOG(LogTemp,Display,TEXT("VT_BOOKMARK_OK"));}
  else UE_LOG(LogTemp,Error,TEXT("VT_BOOKMARK_FAILED"));
 }));

static bool VTBookNavigation(){
 auto* S=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 S->CreateNewRun();
 FVTJournal J;
 J.Build(VTBuildBookView(*S));
 if(J.Page||J.Spreads.Num()!=16||J.Entries[2].Num()!=3||J.Entries[4].Num()!=13)return false;
 if(J.Jump.Contains(TEXT("Word.I"))||J.Jump.Contains(TEXT("Visit.T1")))return false;
 J.Open=true;
 J.Activate(J.Jump.FindChecked(TEXT("Lesson.Grounding")));
 if(!S->TryCompleteIntro()||!S->AdvanceReception(30)||!S->TryInviteVisitor()||!S->OpenAthanor()||!S->TrySetCup(2,EVTReagent::Sal))return false;
 J.Build(VTBuildBookView(*S));
 if(!J.Jump.Contains(TEXT("Reagent.Sal"))||J.Page!=J.Jump.FindChecked(TEXT("Lesson.Grounding")))return false;
 J.Activate(J.Jump.FindChecked(TEXT("Visit.T1")));
 if(J.Spreads[J.Page].Chapter!=1||J.Entries[1].Num()!=1)return false;
 J.Activate(0);J.Back();
 if(J.Open||S->Athanor().Draft.MixtureMask()!=2||S->CurrentTreatment()->VisitId!=TEXT("T1"))return false;
 const FVTBookPart All[]={
#include "VTBookCatalog.inl"
 };
 TArray<FVTBookPart> Fixture;Fixture.Append(All,UE_ARRAY_COUNT(All));J.Build(Fixture);J.Open=true;
 TSet<FString> Visits;
 for(const auto& Day:FVTVisitQueue::Visits)for(const auto& Visit:Day){
  const FString Id=FString(TEXT("Visit."))+UTF8_TO_TCHAR(Visit.Id);
  if(Visits.Contains(Id)||!J.Jump.Contains(Id))return false;
  Visits.Add(Id);
  FString Role=UTF8_TO_TCHAR(Visit.Occupation);
  if(Id==TEXT("Visit.T3"))Role+=TEXT(" · Второй визит");
  for(const auto& Part:All)if(Id==Part.Entry){
   if(FString(Part.Title)!=UTF8_TO_TCHAR(Visit.Name)||FString(Part.Art)!=UTF8_TO_TCHAR(Visit.Character)||
      FString(Part.Label)!=Role)return false;
  }
 }
 if(Visits.Num()!=J.Entries[1].Num())return false;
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
