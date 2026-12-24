#pragma once
#include "CoreMinimal.h"

// Bit values match graphics-and-assets/ui/athanor/layers.json.
enum class EVTReagent : uint8 { Empty=0, Sb=1, Sal=2, Orp=4, Hg=8, S=16 };
// Rack order is fixed. Unlocking a row never reorders or grants extra vessels.
struct FVTReagentRow {
 EVTReagent Reagent;
 const TCHAR* Key;
 const TCHAR* DisplayName;
 int32 UnlockDay;
 const TCHAR* GrantVisit=nullptr;
 bool RequireVisit=false;
};
inline constexpr FVTReagentRow VTReagentRows[]={
 {EVTReagent::Sal,TEXT("Sal"),TEXT("Соль"),1},
 {EVTReagent::S,TEXT("S"),TEXT("Сера"),1},
 {EVTReagent::Orp,TEXT("Orp"),TEXT("Аурипигмент"),1},
 {EVTReagent::Hg,TEXT("Hg"),TEXT("Ртуть"),2,TEXT("L1")},
 {EVTReagent::Sb,TEXT("Sb"),TEXT("Сурьма"),3,TEXT("L3"),true}
};
struct FVTCupLayout {
 EVTReagent Cups[5]{};
 uint8 MixtureMask()const{
  uint8 Mask=0;
  for(auto R:Cups)Mask|=static_cast<uint8>(R);
  return Mask;
 }
};
struct FVTCompound {
 FVTCupLayout Recipe;
 uint8 Heat=0;
 uint64 Id=0;
 bool bFreeProbe=false;
 bool Filled()const{return Id!=0;}
};

// The draft belongs to one admission. All finished flasks belong to the run.
struct FVTAthanorState {
 static constexpr int32 Center=0;
 static constexpr int32 LastRackSlot=3;
 FName VisitId;
 FVTCupLayout Draft;
 FVTCompound Flasks[LastRackSlot+1]{};
 int32 Residue=0;
 uint64 NextId=1;

 void EndVisit(){
  Draft=FVTCupLayout{};
  VisitId=NAME_None;
 }
 bool SetCup(int32 Index,EVTReagent R){
  if(Index<0||Index>=5||VisitId.IsNone())return false;
  const uint8 Bit=static_cast<uint8>(R);
  if(Bit>16||(Bit&(Bit-1)))return false;
  auto& Cup=Draft.Cups[Index];
  if(Cup==R)return false;
  if(Bit&&(Cup!=EVTReagent::Empty||(Draft.MixtureMask()&Bit)))return false;
  Cup=R;
  return true;
 }
 bool CanRecordResult(int32 Heat,bool Free=false)const{
  if(Free&&Heat!=1)return false;
  if(VisitId.IsNone()||Heat<1||Heat>3||!Draft.MixtureMask()||Flasks[Center].Filled())return false;
  bool HasSpace=false;
  for(int32 I=1;I<=LastRackSlot;++I)HasSpace|=!Flasks[I].Filled();
  return HasSpace&&NextId!=0&&(Heat!=1||Free||Residue<MAX_int32);
 }
 bool RecordResult(int32 Heat,bool Free=false){
  if(!CanRecordResult(Heat,Free))return false;
  Flasks[Center]={Draft,static_cast<uint8>(Heat),NextId++,Free};
  if(Heat==1&&!Free)++Residue;
  Draft=FVTCupLayout{};
  return true;
 }
 bool Store(int32 Slot){return MoveFlask(Center,Slot,Flasks[Center].Id);}
 bool MoveFlask(int32 From,int32 Slot,uint64 ExpectedId){
  if(From<Center||From>LastRackSlot||!ExpectedId||Flasks[From].Id!=ExpectedId)return false;
  if(Slot<1||Slot>LastRackSlot||Flasks[Slot].Filled())return false;
  Flasks[Slot]=Flasks[From];
  Flasks[From]=FVTCompound{};
  return true;
 }
 // A confirmation for an old flask must never discard its replacement.
 bool Discard(int32 Slot,uint64 ConfirmedId){
  if(Slot<Center||Slot>LastRackSlot||!ConfirmedId||Flasks[Slot].Id!=ConfirmedId)return false;
  Flasks[Slot]=FVTCompound{};
  return true;
 }
};
