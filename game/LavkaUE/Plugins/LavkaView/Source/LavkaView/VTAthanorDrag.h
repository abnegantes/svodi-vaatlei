#pragma once
#include "VTSound.h"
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
  if(Asking)VTPlay(&Session,Choice!=0||Session.TryDiscardCompound(Source,Id)?EVTSound::Click:EVTSound::Reject);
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
   if(Moving&&Source!=Target)VTPlay(&Session,Session.TryMoveCompound(Source,Target,Id)?EVTSound::Glass:EVTSound::Reject);
   Reset();
  }
  return true;
 }
};

// The rack moves with the board. Slot zero belongs to the Athanor alone.
inline int32 TreatmentRackHit(const FVTAthanorState& Table,FVector2f Local){
 const int32 Slot=FVTFlaskInput::Hit(Local-FVector2f(FVTTablePan::Width,0),.5f,1);
 return Slot!=INDEX_NONE&&Table.Flasks[Slot].Filled()?Slot:INDEX_NONE;
}

// A placement reserves a rack identity for the current screen. Only a later
// experiment may consume it. Positions are in the 1920 x 1080 table frame.
struct FVTTreatmentPlacement {
 enum class ETarget : uint8 { None, Condition, Mizva };
 int32 Slot=INDEX_NONE;
 uint64 Id=0;
 ETarget Target=ETarget::None,Down=ETarget::None;
 int32 Destination=INDEX_NONE;
 bool bPrompt=false;
 void ResetDirection(){Destination=INDEX_NONE;bPrompt=false;}
 void CancelStep(){
  if(Destination!=INDEX_NONE||bPrompt)ResetDirection();
  else *this={};
 }
 bool NeedsDirection(const FVTAthanorState& Table,const FVTInspectionRow* Row)const{
  return Target==ETarget::Condition&&Row&&Row->bMercuryNeedsDestination&&Matches(Table)&&
   (Table.Flasks[Slot].Recipe.MixtureMask()&static_cast<uint8>(EVTReagent::Hg));
 }
 FVector2f Cursor{0,0};
 bool Active()const{return Id!=0;}
 bool Placed()const{return Target!=ETarget::None;}
 bool Matches(const FVTAthanorState& Table)const{
  return Slot>=1&&Slot<=FVTAthanorState::LastRackSlot&&Id&&Table.Flasks[Slot].Id==Id;
 }
 static FAthanorFrame::FSocket Socket(ETarget T){
  const bool M=T==ETarget::Mizva;
  return {(M?FVector2f(401,698):FVector2f(FVTTreatmentLayout::Exam+69,227))*(4.f/3.f),(M?86.f:58.f)*(4.f/3.f)};
 }
 ETarget Hit(bool Found)const{
  for(auto T:{ETarget::Mizva,ETarget::Condition}){
   if(T==ETarget::Condition&&!Found)continue;
   const auto S=Socket(T);
   if((Cursor-S.Center).SizeSquared()<=FMath::Square(S.Diameter*.5f))return T;
  }
  return ETarget::None;
 }
 void CancelGesture(){Down=ETarget::None;}
 void Validate(const FVTAthanorState& Table){
  if(Active()&&!Matches(Table))*this={};
 }
 // Keep the original reservation until a valid drop or confirmed discard.
 bool Pointer(UVTRunSession& Session,FVTFlaskInput& Input,bool Found,FVector2f Local,bool Press,bool Release,bool Right){
  const auto& Table=Session.Athanor();
  Validate(Table);
  if(Input.Asking){
   Input.Pointer(Session,Local,Press,Release,false);
   Validate(Table);
   return true;
  }
  Cursor=Local;
  const auto Hot=Hit(Found);
  const FVector2f Board=Local-FVector2f(FVTTablePan::Width,0);
  const int32 Rack=TreatmentRackHit(Table,Local);
  const bool FromWell=Placed()&&Hot==Target;
  Input.Hover=INDEX_NONE;
  if(!Input.Active()){
   if(Rack!=INDEX_NONE&&!(Placed()&&Rack==Slot))Input.Hover=Rack;
   const int32 Source=FromWell?Slot:Input.Hover;
   if(Source!=INDEX_NONE&&(Press||Right)){
    Down=ETarget::None;
    Input.Reset();
    Input.Source=Source;
    Input.Id=Table.Flasks[Source].Id;
    Input.Start=Local;
    if(Right){Input.Asking=true;return true;}
   }
  }
  if(Input.Active()){
   const int32 Source=Input.Source;
   if(Table.Flasks[Source].Id!=Input.Id){Input.Reset();return true;}
   const bool Lifted=Placed()&&Slot==Source;
   Input.Cursor=Local;
   Input.Moving|=(Local-Input.Start).SizeSquared()>=25.f;
   Input.Target=Input.Hit(Board,.56f,1);
   if(!Release)return true;
   if(!Input.Moving||(!Lifted&&Rack==Source)){
    if(!Lifted&&Rack==Source){
     const bool Deselect=Slot==Source&&!Input.Moving;
     *this={};
     if(!Deselect){Slot=Source;Id=Input.Id;}
    }
   }else if(Hot!=ETarget::None){
    if(!Lifted||Target!=Hot)VTPlay(&Session,EVTSound::Glass);
    ResetDirection();Slot=Source;Id=Input.Id;Target=Hot;
   }else if(Input.Target!=INDEX_NONE){
    if(Input.Target==Source||Session.TryMoveCompound(Source,Input.Target,Input.Id)){
     VTPlay(&Session,EVTSound::Glass);
     if(Slot==Source)*this={};
    }else VTPlay(&Session,EVTSound::Reject);
   }else if(Local.X>=0&&Local.X<1920&&Local.Y>=0&&Local.Y<1080){
    Input.Moving=false;
    Input.Asking=true;
    return true;
   }
   Input.Reset();
   return true;
  }
  if(Press&&Active())Down=Hot;
  if(Down==ETarget::None)return false;
  if(Release){
   if(Hot==Down&&Hot!=Target){VTPlay(&Session,EVTSound::Glass);ResetDirection();Target=Hot;}
   Down=ETarget::None;
  }
  return true;
 }
};
