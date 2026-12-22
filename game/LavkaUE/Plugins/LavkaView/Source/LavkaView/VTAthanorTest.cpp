#include "VTRunSession.h"
#include "VTVisitFixture.h"
#if WITH_EDITOR
#include "Engine/GameInstance.h"
#include "VTAthanorDrag.h"
#include "VTAthanorMotion.h"
#include "HAL/IConsoleManager.h"

bool VTCheckProbeCoupons(){
 auto* S=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 S->CreateNewRun();
 if(!S->TryCompleteIntro()||S->GetFreeProbeCount()!=0)return false;
 S->Coupons={{FGuid::NewGuid(),2,false},{FGuid::NewGuid(),2,false},{FGuid::NewGuid(),2,true},{FGuid::NewGuid(),3,false}};
 if(S->GetFreeProbeCount()!=0||!S->TryRest()||!S->TryFinishOfferings()||!S->TryCompleteNightmare())return false;
 if(S->GetFreeProbeCount()!=2||S->GetFreeProbeCount()!=2)return false;
 const auto Id=S->AvailableProbe();
 if(!Id.IsValid()||S->TryIgnite(1,Id)||!S->AdvanceReception(30)||!S->TryInviteVisitor()||!S->OpenAthanor())return false;
 if(S->TryIgnite(1,Id)||!S->TrySetCup(0,EVTReagent::S))return false;
 if(S->TryIgnite(1,S->Coupons[3].CouponId)||S->TryIgnite(1,S->Coupons[2].CouponId)||
    S->TryIgnite(2,Id)||S->TryIgnite(3,Id)||S->GetFreeProbeCount()!=2)return false;
 if(!S->TryIgnite(1,Id)||S->GetGrace()!=0||S->GetResidue()!=0||!S->Athanor().Flasks[0].Filled())return false;
 if(!S->TryStoreCompound(1)||!S->TrySetCup(0,EVTReagent::S)||S->TryIgnite(1,Id))return false;
 if(!S->TryIgnite(1)||S->GetGrace()!=1||S->GetResidue()!=1||S->TryIgnite(1,S->AvailableProbe()))return false;
 if(!S->CloseAthanor(false)||!S->TryEndVisit())return false;
 if(S->GetFreeProbeCount()!=1||!S->TryRest()||!S->TryFinishOfferings()||!S->TryCompleteNightmare())return false;
 if(S->GetFreeProbeCount()!=1)return false;
 S->CreateNewRun();
 return S->Coupons.IsEmpty()&&S->GetFreeProbeCount()==0;
}
namespace {
bool VTCheckAthanorStorage(){
 if(!VTCheckProbeCoupons())return false;
 for(int32 Heat=1;Heat<=3;++Heat){
  FVTAthanorMotion M{Heat,0.f};
  if(!M.Busy()||M.Spin()!=0.f||M.Reveal()!=0.f)return false;
  M.Elapsed=.86f*Heat;
  if(!FMath::IsNearlyEqual(M.Spin(),float(PI),.001f))return false;
  M.Elapsed=1.72f*Heat;
  if(M.Spin()!=0.f||M.Return()!=0.f)return false;
  M.Elapsed+=1.11f;
  if(!FMath::IsNearlyEqual(M.Return(),.5f,.001f)||M.Reveal()!=0.f)return false;
  M.Elapsed+=.51f;
  if(M.Busy()||M.Reveal()!=1.f)return false;
 }
 // Isolated session. Never write fixtures into the player's run.
 auto* S=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 using R=EVTReagent;
 const auto& T=S->Athanor();
 auto Admit=[&](const TCHAR* Id){
  return S->AdvanceReception(30)&&S->TryInviteVisitor()&&T.VisitId==FName(Id)&&S->OpenAthanor();
 };
 auto Goodbye=[&](){return S->CloseAthanor(false)&&S->TryEndVisit();};
 auto Night=[&](){return S->TryRest()&&S->TryFinishOfferings()&&S->TryCompleteNightmare();};
 auto CheckDrag=[&](int32 Count){
  FVTAthanorDrag Drag;
  for(int32 Row=0;Row<5;++Row){
   const auto Home=FAthanorFrame::RackCenter(Row);
   for(int32 I=0;I<5;++I){
    Drag.Begin(*S,Home);
    if(Drag.Armed()!=(Row<Count))return false;
    if(!Drag.Armed())continue;
    const auto Cup=FAthanorFrame::Cup(I).Center;
    Drag.Update(*S,Cup);
    if(Drag.Finish(*S)!=I||T.Draft.Cups[I]!=VTReagentRows[Row].Reagent)return false;
    Drag.Begin(*S,Cup);
    Drag.Update(*S,FAthanorFrame::RackCenter((Row+1)%5));
    if(Drag.Target!=INDEX_NONE)return false;
    Drag.Finish(*S);
    Drag.Begin(*S,Cup);
    Drag.Update(*S,Home);
    Drag.Finish(*S);
    if(T.Draft.MixtureMask())return false;
   }
  }
  return true;
 };
 S->CreateNewRun();
 if(!S->TryCompleteIntro()||!Admit(TEXT("T1"))||!CheckDrag(3)||!Goodbye()||!Night())return false;
 if(!Admit(TEXT("V2"))||!CheckDrag(4)||!Goodbye()||!Night())return false;
 if(!FVTVisitFixture::Lloys(S,true)||!Admit(TEXT("M3"))||!CheckDrag(5))return false;
 if(S->TryIgnite(1)||!S->TrySetCup(4,R::Sal)||!S->TrySetCup(1,R::S))return false;
 if(!S->CloseAthanor(true)||S->TryIgnite(1)||!S->SetTalking(true)||!S->OpenAthanor())return false;
 if(!S->TryIgnite(1)||S->TryIgnite(1)||S->GetGrace()!=1||T.Residue!=1||T.Draft.MixtureMask())return false;
 const auto& Result=T.Flasks[0];
 if(Result.Id!=1||Result.Heat!=1||Result.Recipe.Cups[4]!=R::Sal||Result.Recipe.Cups[1]!=R::S)return false;
 if(!S->IsOnRack(R::Sal)||!S->IsOnRack(R::S)||!Goodbye()||!Admit(TEXT("T3"))||Result.Id!=1)return false;
 if(!S->TryStoreCompound(1)||!S->TrySetCup(2,R::Sb))return false;
 if(S->TryMoveCompound(1,2,99)||S->TryMoveCompound(1,0,1)||!S->TryMoveCompound(1,3,1))return false;
 if(T.Flasks[3].Recipe.MixtureMask()!=18||S->TryDiscardCompound(1,1)||!S->TryMoveCompound(3,1,1))return false;
 S->SetGrace(14);
 if(!S->TryIgnite(1)||S->GetEnding()!=EVTEnding::Detachment||S->GetGrace()!=15||S->GetCuredPatients()!=0||T.Residue!=2)return false;
 for(int32 Heat=2;Heat<=3;++Heat){
  S->CreateNewRun();
  if(!S->TryCompleteIntro()||!Admit(TEXT("T1"))||S->TryIgnite(Heat))return false;
  if(!S->TrySetCup(2,R::S)||S->TryIgnite(0)||S->TryIgnite(4))return false;
  if(!S->TryIgnite(Heat)||S->TryIgnite(Heat)||S->GetGrace()!=Heat||T.Residue!=0)return false;
  if(T.Flasks[0].Heat!=Heat||T.Flasks[0].Recipe.Cups[2]!=R::S||!S->IsOnRack(R::S))return false;
  if(!S->TrySetCup(3,R::Orp)||S->TryIgnite(Heat)||!S->TryStoreCompound(1))return false;
  S->SetGrace(15-Heat);
  if(!S->TryIgnite(Heat)||S->GetEnding()!=EVTEnding::Detachment||S->TryIgnite(Heat)||T.Residue!=0)return false;
 }
 auto CheckRack=[&](int32 Count){
  if(T.Flasks[0].Filled()){
   FVTAthanorDrag Blocked;
   Blocked.Begin(*S,FAthanorFrame::RackCenter(0));
   if(Blocked.Armed())return false;
  }
  const R Order[]={R::Sal,R::S,R::Orp,R::Hg,R::Sb};
  for(int32 I=0;I<5;++I){
   const bool Expected=I<Count;
   const R Item=Order[I];
   if(S->IsOnRack(Item)!=Expected||S->TrySetCup(I,Item)!=Expected)return false;
   if(!Expected)continue;
   if(S->IsOnRack(Item)||S->TrySetCup((I+1)%5,Item))return false;
   if(!S->CloseAthanor(false)||!S->OpenAthanor()||S->IsOnRack(Item))return false;
   if(!S->TrySetCup(I,R::Empty)||!S->IsOnRack(Item))return false;
  }
  return !T.Draft.MixtureMask();
 };
 S->CreateNewRun();
 if(S->TryRecordCompound(1)||!S->TryCompleteIntro()||!Admit(TEXT("T1"))||!CheckRack(3))return false;
 if(!S->TrySetCup(4,R::Sal)||S->TrySetCup(3,R::Sal)||!S->TrySetCup(1,R::S))return false;
 S->SetGrace(5);
 if(!S->CloseAthanor(true)||S->TrySetCup(4,R::Empty)||!S->TryGround()||S->GetGrace()!=3)return false;
 if(!S->SetTalking(true)||!S->OpenAthanor()||T.Draft.Cups[4]!=R::Sal||T.Draft.Cups[1]!=R::S)return false;
 if(!S->TryRecordCompound(1)||S->TryRecordCompound(1)||!S->TryStoreCompound(2))return false;
 const uint64 First=T.Flasks[2].Id;
 if(!S->TrySetCup(2,R::Orp)||!S->TryRecordCompound(2)||S->TryStoreCompound(2))return false;
 const uint64 Second=T.Flasks[0].Id;
 if(!Goodbye()||S->TryDiscardCompound(2,First)||!Admit(TEXT("B1")))return false;
 if(T.Flasks[0].Id!=Second||!S->TryStoreCompound(1)||!S->TrySetCup(0,R::S))return false;
 if(!Goodbye()||T.Draft.MixtureMask()||!T.VisitId.IsNone()||!Night()||!Admit(TEXT("V2"))||!CheckRack(4))return false;
 if(T.Flasks[2].Recipe.MixtureMask()!=18||T.Flasks[2].Recipe.Cups[4]!=R::Sal||T.Flasks[2].Heat!=1)return false;
 if(!S->TrySetCup(3,R::Sal)||!S->TryRecordCompound(3)||!Goodbye()||!Night())return false;
 if(!FVTVisitFixture::Lloys(S,true)||!Admit(TEXT("M3"))||!CheckRack(5)||!Goodbye()||!Admit(TEXT("T3")))return false;
 if(T.Flasks[0].Heat!=3||T.Flasks[1].Id!=Second||T.Flasks[2].Id!=First||S->GetResidue()!=1)return false;
 if(!S->TryStoreCompound(3)||!S->TrySetCup(0,R::S)||S->TryIgnite(1)||S->TryIgnite(2)||S->TryIgnite(3)||S->TryRecordCompound(1))return false;
 if(S->TryDiscardCompound(2,Second)||!S->TryDiscardCompound(2,First)||S->GetResidue()!=1)return false;
 if(!S->TryRecordCompound(1)||!S->TryStoreCompound(2)||S->TryDiscardCompound(2,First))return false;
 if(S->GetResidue()!=2||T.Flasks[1].Id!=Second||T.Flasks[3].Heat!=3||S->GetCuredPatients()!=0)return false;
 S->CreateNewRun();
 for(const auto& Flask:T.Flasks)if(Flask.Filled())return false;
 return !S->IsOnRack(R::Hg)&&!S->IsOnRack(R::Sb)&&!T.Draft.MixtureMask()&&T.VisitId.IsNone()&&S->GetResidue()==0;
}
static FAutoConsoleCommand VTAthanorStorageTest(TEXT("vt.TestAthanorStorage"),
 TEXT("Check Athanor persistence in an isolated session."),
 FConsoleCommandDelegate::CreateLambda([](){
  if(VTCheckAthanorStorage()){UE_LOG(LogTemp,Display,TEXT("VT_ATHANOR_STORAGE_OK"));}
  else {UE_LOG(LogTemp,Error,TEXT("VT_ATHANOR_STORAGE_FAILED"));}
 }));
}
#endif
