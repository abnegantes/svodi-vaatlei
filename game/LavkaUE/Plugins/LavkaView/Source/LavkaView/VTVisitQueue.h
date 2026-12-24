#pragma once

// One record per visit, including return visits, in the order of the GDD.
struct FVTVisit {
 const char* Id;
 const char* Character;
 const char* Name;
 const char* Occupation;
 const char* Greeting="";
 const char* Request="";
 const char* News="";
 const char* Farewell="";
 const char* CuredFarewell="";
 // Voice files use the same ordinal as the displayed line.
 int LineNumber(int Action,bool Cured)const{
  if(Action==0)return 2;
  if(Action==2)return 3;
  if(Action==3)return Cured&&*CuredFarewell?5:4;
  return 1;
 }
 const char* LineFor(int Action,bool Cured)const{
  const char* Lines[]={Greeting,Request,News,Farewell,CuredFarewell};
  return Lines[LineNumber(Action,Cured)-1];
 }
};
struct FVTVisitQueue {
 static const FVTVisit Visits[3][3];
 enum class EPhase {Waiting,Door,Talking,Athanor,Treatment,AtCounter,Free,Offerings,Nightmare,Finished};
 int Day=1, Slot=0, Knocks=0;
 double Seconds=0;
 EPhase Phase=EPhase::Waiting;
 const FVTVisit* Current()const{
  return Slot<3&&Phase!=EPhase::Finished&&Phase!=EPhase::Offerings&&Phase!=EPhase::Nightmare?&Visits[Day-1][Slot]:nullptr;
 }
 bool AtDoor()const{return Phase==EPhase::Door;}
 bool Remind()const{return AtDoor()&&Knocks==3;}
 bool AtCounter()const{return Phase==EPhase::AtCounter;}
 bool InAthanor()const{return Phase==EPhase::Athanor;}
 bool InTreatment()const{return Phase==EPhase::Treatment;}
 bool CanEnterTreatment()const{return Phase==EPhase::Talking||InAthanor();}
 bool OpenTreatment(){
  if(!CanEnterTreatment())return false;
  Phase=EPhase::Treatment;return true;
 }
 bool CloseTreatment(EPhase Destination){
  if(!InTreatment()||(Destination!=EPhase::Talking&&Destination!=EPhase::Athanor))return false;
  Phase=Destination;return true;
 }
 bool CanRest()const{return Phase==EPhase::Waiting||AtDoor()||Phase==EPhase::Free;}
 bool OpenAthanor(){
  if(Phase!=EPhase::Talking||!Current())return false;
  Phase=EPhase::Athanor;return true;
 }
 bool CloseAthanor(bool ToWorkshop){
  if(!InAthanor())return false;
  Phase=ToWorkshop?EPhase::AtCounter:EPhase::Talking;return true;
 }
 bool StepAway(){
  if(Phase!=EPhase::Talking)return false;
  Phase=EPhase::AtCounter;return true;
 }
 bool Resume(){
  if(!AtCounter())return false;
  Phase=EPhase::Talking;return true;
 }
 void WaitForNext(){
  Seconds=0;
  Knocks=0;
  Phase=Slot==3?EPhase::Free:EPhase::Waiting;
 }
 bool Rest(){
  if(!CanRest())return false;
  if(Day==3){Phase=EPhase::Finished;return true;}
  Phase=EPhase::Offerings;
  return true;
 }
 bool FinishOfferings(){
  if(Phase!=EPhase::Offerings)return false;
  Phase=EPhase::Nightmare;
  return true;
 }
 bool WakeNextDay(){
  if(Phase!=EPhase::Nightmare||Day>=3)return false;
  ++Day;Slot=0;WaitForNext();return true;
 }
 bool Advance(double Delta){
  if((Phase!=EPhase::Waiting&&!AtDoor())||Knocks>=3)return false;
  Seconds+=Delta;
  if(Seconds<30.+10.*Knocks)return false;
  Phase=EPhase::Door;
  ++Knocks;
  return true;
 }
 bool Admit(){
  if(!AtDoor())return false;
  Phase=EPhase::Talking;return true;
 }
 bool Goodbye(bool ReturnTomas){
  if(Phase!=EPhase::Talking)return false;
  ++Slot;
  // T3 is optional. Do not start a knock timer for an absent visitor.
  if(Day==3&&Slot==2&&!ReturnTomas)++Slot;
  WaitForNext();return true;
 }
};
