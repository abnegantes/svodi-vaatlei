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
 struct FNote {FString Entry,Title,Part;};
 TSet<FString> Known;
 TArray<FNote> Notes;
 double CheckAt=0,Remaining=5,LastTick=0;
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
