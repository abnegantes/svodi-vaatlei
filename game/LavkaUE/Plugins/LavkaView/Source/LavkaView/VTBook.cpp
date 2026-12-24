#include "VTRunSession.h"
#include "Algo/Find.h"

bool UVTRunSession::HasBookPart(const FString& Part)const{
 // The journal follows permanent unlocks even while a reagent is in a cup.
 if(Part.StartsWith(TEXT("Reagent."))){
  FString Entry,Field;
  if(!Part.Split(TEXT("."),&Entry,&Field,ESearchCase::CaseSensitive,ESearchDir::FromEnd))return false;
  const auto* Row=Algo::FindByPredicate(VTReagentRows,[&](const FVTReagentRow& R){
   return Entry==FString(TEXT("Reagent."))+R.Key;
  });
  if(!Row||!IsReagentUnlocked(Row->Reagent))return false;
 }
 return DialogueParts.Contains(Part)||Book.Visible(TCHAR_TO_UTF8(*Part),[this](int Index){return HasWord(Index);});
}

bool UVTRunSession::MarkBookRead(const FString& Part){
 if(!HasBookPart(Part)||ReadBookParts.Contains(Part))return false;
 ReadBookParts.Add(Part);
 return true;
}

void UVTRunSession::BookDialogue(int32 Line){
 const auto* Patient=CurrentTreatment();
 if(!Patient||Queue.Phase!=FVTVisitQueue::EPhase::Talking)return;
 const auto Id=Patient->VisitId;
 const FString Prefix=TEXT("Visit.")+Id.ToString()+TEXT(".");
 if(Line==0){
  if(Id==TEXT("L1"))DialogueParts.Add(Prefix+TEXT("Delivery"));
  else if(Id==TEXT("R2"))DialogueParts.Add(Prefix+(VisitCompleted(TEXT("T1"))?TEXT("Return"):TEXT("Loss")));
  else if(Patient->IsPatient())DialogueParts.Add(Prefix+TEXT("Request"));
 }else if(Line==3&&Patient->IsPatient()){
  DialogueParts.Remove(Prefix+TEXT("Other"));
  DialogueParts.Add(Prefix+(Patient->FullyTreated()?TEXT("Cured"):TEXT("Other")));
 }
}

const FVTExperimentRecord* UVTRunSession::BookExample(const FString& Part)const{
 return BookExamples.Find(Part);
}

void UVTRunSession::BookExperiment(const FVTExperimentRecord& Record,uint8 Useful){
 using O=FVTBookState::Outcome;
 if(!Useful||Record.Forecast.IsSet()||Record.Mixture.Heat==1||Record.MizvaAfter<=0)return;
 const bool Partial=Record.ResultId==TEXT("Partial")||Record.ResultId==TEXT("InsufficientDepth");
 if(!Partial&&Record.ResultId!=TEXT("Success"))return;
 const auto Outcome=Partial?O::Partial:O::Full;
 const auto& Id=Record.RequestId;
 const auto Mask=Record.Mixture.Recipe.MixtureMask();
 Book.Apply({Id.A,Id.B,Id.C,Id.D},Mask,Useful,Outcome,false);
 // Each authored card describes every listed effect. Never reveal a component
 // that merely repeated completed work or followed the wrong transfer route.
 if(Useful!=Mask||Record.ConditionId.IsNone())return;
 const FString Condition=Record.ConditionId.ToString();
 for(const auto& Row:FVTBookState::Observations){
  if(Row.Mask!=Mask||Row.Condition!=TCHAR_TO_UTF8(*Condition))continue;
  if(Book.ConfirmProperty(Mask,Row.Condition,Row.Property,Outcome,false))
   BookExamples.Add(UTF8_TO_TCHAR(Row.Part.data()),Record);
 }
}

#include "VTBookView.h"
TArray<FVTBookPart> VTBuildBookView(const UVTRunSession& Session){
 static const FVTBookPart Catalog[]={
#include "VTBookCatalog.inl"
 };
 TArray<FVTBookPart> Visible;
 for(const auto& Part:Catalog)if(Session.HasBookPart(Part.Id))Visible.Add(Part);
 return Visible;
}
