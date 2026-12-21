#pragma once
#include "VTAthanorFrame.h"
#include "VTRunSession.h"

// Design coordinates. The session keeps the original location until a valid drop.
struct FVTAthanorDrag {
 static constexpr int32 Rack=5;
 int32 Row=INDEX_NONE;
 int32 Source=INDEX_NONE,Target=INDEX_NONE;
 FVector2f Start{0,0},Cursor{0,0};
 bool Moving=false;
 bool Armed()const{return Source!=INDEX_NONE;}
 void Cancel(){*this=FVTAthanorDrag{};}
 FAthanorFrame::FSocket Socket(int32 I)const{
  if(I==Rack)return {FAthanorFrame::RackCenter(Row),118.f};
  return FAthanorFrame::Cup(I);
 }
 bool Contains(int32 I,FVector2f P,float Factor)const{
  const auto S=Socket(I);
  return (P-S.Center).SizeSquared()<FMath::Square(S.Diameter*Factor);
 }
 static int32 RowOf(EVTReagent R){
  for(int32 I=0;I<Rack;++I)if(VTReagentRows[I].Reagent==R)return I;
  return INDEX_NONE;
 }
 EVTReagent Item()const{return VTReagentRows[Row].Reagent;}
 bool Available(const UVTRunSession& Session,int32 I)const{
  if(!Armed())return false;
  const auto& T=Session.Athanor();
  if(Source==Rack)
   return I>=0&&I<Rack&&T.Draft.Cups[I]==EVTReagent::Empty&&Session.IsOnRack(Item());
  return I==Rack&&T.Draft.Cups[Source]==Item();
 }
 void Begin(const UVTRunSession& Session,FVector2f P){
  Cancel();
  Start=Cursor=P;
  const auto& T=Session.Athanor();
  for(int32 I=0;I<Rack;++I){
   if(Contains(I,P,.5f)){
    Row=RowOf(T.Draft.Cups[I]);
    if(Row!=INDEX_NONE)Source=I;
    return;
   }
  }
  if(T.Flasks[0].Filled()||(T.Flasks[1].Filled()&&T.Flasks[2].Filled()&&T.Flasks[3].Filled()))return;
  for(int32 I=0;I<Rack;++I){
   if((P-FAthanorFrame::RackCenter(I)).SizeSquared()>=59.f*59.f)continue;
   if(Session.IsOnRack(VTReagentRows[I].Reagent)){Row=I;Source=Rack;}
   return;
  }
 }
 void Update(const UVTRunSession& Session,FVector2f P){
  if(!Armed())return;
  Cursor=P;
  if(!Moving&&(P-Start).SizeSquared()<25.f)return;
  Moving=true;
  Target=INDEX_NONE;
  for(int32 I=0;I<=Rack;++I)
   if(Available(Session,I)&&Contains(I,P,.56f)){Target=I;break;}
 }
 int32 Finish(UVTRunSession& Session){
  int32 Placed=INDEX_NONE;
  if(Moving&&Available(Session,Target)){
   if(Source==Rack){if(Session.TrySetCup(Target,Item()))Placed=Target;}
   else Session.TrySetCup(Source,EVTReagent::Empty);
  }
  Cancel();
  return Placed;
 }
};

// Slot zero is the output. Only slots 1..3 can receive a flask.
struct FVTFlaskInput {
 int32 Source=INDEX_NONE,Hover=INDEX_NONE,Target=INDEX_NONE;
 uint64 Id=0;
 FVector2f Start{0,0},Cursor{0,0};
 bool Moving=false,Asking=false;
 int32 Focus=1,Hot=INDEX_NONE,Down=INDEX_NONE;
 bool Active()const{return Id!=0;}
 void Reset(){*this=FVTFlaskInput{};}
 static FAthanorFrame::FSocket Socket(int32 I){
  return I==0?FAthanorFrame::Output():FAthanorFrame::Storage(I-1);
 }
 static FVector2f Button(int32 I){return {900.f+120.f*I,573.f};}
 static int32 Hit(FVector2f P,float Factor,int32 First){
  for(int32 I=First;I<=FVTAthanorState::LastRackSlot;++I){
   const auto S=Socket(I);
   if((P-S.Center).SizeSquared()<FMath::Square(S.Diameter*Factor))return I;
  }
  return INDEX_NONE;
 }
 void Resolve(UVTRunSession& Session,int32 Choice){
  if(Asking&&Choice==0)Session.TryDiscardCompound(Source,Id);
  Reset();
 }
 bool Pointer(UVTRunSession& Session,FVector2f P,bool Press,bool Release,bool Right){
  const auto& T=Session.Athanor();
  if(Active()&&T.Flasks[Source].Id!=Id){Reset();return true;}
  if(Asking){
   Hot=INDEX_NONE;
   for(int32 I=0;I<2;++I)if((P-Button(I)).SizeSquared()<=37.f*37.f)Hot=I;
   if(Press)Down=Hot;
   if(Release){
    if(Hot!=INDEX_NONE&&Down==Hot)Resolve(Session,Hot);
    Down=INDEX_NONE;
   }
   return true;
  }
  if(!Active()){
   Hover=Hit(P,.5f,0);
   if(Hover==INDEX_NONE||!T.Flasks[Hover].Filled()){Hover=INDEX_NONE;return false;}
   if(!Press&&!Right)return true;
   Source=Hover;Id=T.Flasks[Source].Id;Start=P;Hover=INDEX_NONE;
   if(Right){Asking=true;return true;}
  }
  Cursor=P;
  Moving|=(P-Start).SizeSquared()>=25.f;
  Target=Hit(P,.56f,1);
  if(Release){
   if(Moving&&Target==INDEX_NONE){Moving=false;Asking=true;return true;}
   if(Moving)Session.TryMoveCompound(Source,Target,Id);
   Reset();
  }
  return true;
 }
};
