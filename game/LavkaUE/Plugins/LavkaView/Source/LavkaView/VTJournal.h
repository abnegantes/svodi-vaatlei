#pragma once
#include "CoreMinimal.h"
#include "VTBookView.h"

struct FVTJournalEntry {
 FString Id,Title,Art,Label;
 TArray<FVTBookPart> Parts;
};
struct FVTJournal {
 struct FSpread {int32 Chapter,First;};
 struct FHit {FBox2f Rect;int32 Action;};
 bool Open=false,ReleaseGuard=false,OverSpine=false;
 struct FNote {FString Entry,Title,Detail;bool Announced=false;mutable bool Viewed=false;};
 TSet<FString> Known;
 TArray<FNote> Notes;
 double CheckAt=0;
 void Collect(const UVTRunSession& Session);
 void ResolveNote(const UVTRunSession& Session,bool Read,int32 Index=0);
 static constexpr int32 Capacity=6;
 int32 FirstNote=0;
 void ViewedEntry(const FString& Id)const{
  for(const auto& N:Notes)if(N.Entry==Id)N.Viewed=true;
 }
 bool UpdateRow(){
  Notes.RemoveAll([](const FNote& N){return N.Viewed;});
  if(!Notes.IsValidIndex(FirstNote))FirstNote=0;
  bool Sound=false;
  for(int32 I=FirstNote;I<FirstNote+Capacity&&I<Notes.Num();++I){
   if(!Notes[I].Announced){Notes[I].Announced=true;Sound=true;}
  }
  ShowNote=!Notes.IsEmpty();
  return Sound;
 }
 bool ShowNote=false;
 int32 Page=0;
 FString Filter;
 FVector2f Mouse{-1,-1};
 TArray<FSpread> Spreads;
 TArray<FVTJournalEntry> Entries[6];
 TMap<FString,int32> Jump;
 int32 Starts[6]{};
 mutable TArray<FHit> Hits;
 void Build(const TArray<FVTBookPart>& Parts);
 void Activate(int32 Action);
 bool CanOpen(const class ALavkaEye& Eye)const;
 bool Tick(class AVTWorkshopController& PC,class ALavkaEye& Eye,UVTRunSession& Session);
 void Back();
};
