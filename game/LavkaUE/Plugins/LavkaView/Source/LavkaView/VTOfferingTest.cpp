#include "VTRunSession.h"
#if WITH_EDITOR
#include "Engine/GameInstance.h"
#include "HAL/IConsoleManager.h"

bool VTCheckOfferings(){
 using Error=EVTOfferingError;
 auto* S=NewObject<UVTRunSession>(NewObject<UGameInstance>());
 const FName Probe(TEXT("FreeProbe")),Word(TEXT("Word"));
 auto Buy=[&](FName Id){return S->TryBuyOffering(Id,S->BeginOffering());};
 auto Evening=[&](int32 Balance){
  S->CreateNewRun();
  S->Table.Residue=Balance;
  return S->TryCompleteIntro()&&S->TryRest()&&S->InOfferings();
 };
 auto Sleep=[&](){return S->TryFinishOfferings()&&S->TryCompleteNightmare();};
#define VT_REQUIRE(X) do { if(!(X)){UE_LOG(LogTemp,Error,TEXT("VT_OFFERINGS_FAILED line %d"),__LINE__);return false;} } while(false)
 VT_REQUIRE(Buy(Word).Error==Error::WrongPhase);
 for(int32 N=0;N<2;++N){
  VT_REQUIRE(Evening(N));
  const auto Revision=S->OfferingRevision;
  VT_REQUIRE(Buy(Probe).Error==Error::InsufficientResidue&&Buy(Word).Error==Error::InsufficientResidue);
  VT_REQUIRE(S->GetResidue()==N&&S->OfferingRevision==Revision&&S->Coupons.IsEmpty()&&S->UnlockedWords.IsEmpty());
 }
 VT_REQUIRE(Evening(2));
 const auto Request=S->BeginOffering();
 VT_REQUIRE(S->TryBuyOffering(NAME_None,Request).Error==Error::OfferUnavailable&&S->GetResidue()==2);
 VT_REQUIRE(S->CommitOffering(Word,Request,[](int32){return false;}).Error==Error::MissingCard);
 VT_REQUIRE(S->GetResidue()==2&&S->UnlockedWords.IsEmpty());
 const auto First=S->TryBuyOffering(Word,Request);
 VT_REQUIRE(First.Error==Error::None&&S->GetResidue()==0&&S->HasWord(First.WordIndex));
 VT_REQUIRE(Evening(5));
 VT_REQUIRE(S->TryBuyOffering(Probe,Request).Error==Error::InvalidId);
 const auto A=S->BeginOffering(),B=S->BeginOffering();
 const auto One=S->TryBuyOffering(Probe,A);
 VT_REQUIRE(One.Error==Error::None&&One.CouponId.IsValid()&&S->GetResidue()==3);
 VT_REQUIRE(S->TryBuyOffering(Probe,A).Error==Error::InvalidId&&S->TryBuyOffering(Word,B).Error==Error::StaleRevision);
 VT_REQUIRE(S->GetResidue()==3&&S->GetTomorrowProbeCount()==1&&S->UnlockedWords.IsEmpty());
 const auto Two=Buy(Probe);
 VT_REQUIRE(Two.Error==Error::None&&Two.CouponId.IsValid()&&Two.CouponId!=One.CouponId);
 VT_REQUIRE(S->GetTomorrowProbeCount()==2&&S->GetFreeProbeCount()==0&&S->GetResidue()==1);
 VT_REQUIRE(Buy(Probe).Error==Error::InsufficientResidue);
 const auto Late=S->BeginOffering();
 VT_REQUIRE(Sleep()&&S->GetResidue()==1&&S->GetFreeProbeCount()==2&&Buy(Probe).Error==Error::WrongPhase);
 VT_REQUIRE(S->TryRest()&&S->TryBuyOffering(Word,Late).Error==Error::StaleRevision);
 S->Table.Residue=2;
 VT_REQUIRE(Buy(Probe).Error==Error::None&&S->GetTomorrowProbeCount()==1);
 VT_REQUIRE(Sleep()&&S->Coupons.Num()==1&&S->GetFreeProbeCount()==1&&S->GetTomorrowProbeCount()==0);
 VT_REQUIRE(S->TryRest()&&Buy(Word).Error==Error::WrongPhase);
 VT_REQUIRE(Evening(4));
 const auto Pending=S->BeginOffering();
 VT_REQUIRE(S->BeginOfferingExit()&&!S->BeginOfferingExit()&&!S->BeginOffering().RequestId.IsValid());
 VT_REQUIRE(S->TryBuyOffering(Probe,Pending).Error==Error::WrongPhase&&Buy(Word).Error==Error::WrongPhase);
 VT_REQUIRE(S->InOfferings()&&S->GetResidue()==4&&!S->IsDreaming());
 VT_REQUIRE(Sleep()&&!S->TryFinishOfferings()&&S->TryRest()&&Buy(Probe).Error==Error::None);
 VT_REQUIRE(Evening(2*S->WordCount+2));
 TSet<int32> Seen;
 for(int32 I=0;I<S->WordCount;++I){
  if(I==5)VT_REQUIRE(Sleep()&&S->TryRest());
  const auto Card=Buy(Word);
  VT_REQUIRE(Card.Error==Error::None&&Card.WordIndex>=0&&Card.WordIndex<S->WordCount&&!Seen.Contains(Card.WordIndex));
  Seen.Add(Card.WordIndex);
  for(const auto& Rule:FVTBookState::Rules)
   if(Rule.Word>=0)VT_REQUIRE(S->HasBookPart(UTF8_TO_TCHAR(Rule.Part.data()))==Seen.Contains(Rule.Word));
  VT_REQUIRE(S->HasWord(Card.WordIndex)&&S->GetResidue()==2*(S->WordCount-I));
 }
 VT_REQUIRE(Buy(Word).Error==Error::OfferUnavailable&&S->GetResidue()==2);
 VT_REQUIRE(Buy(Probe).Error==Error::None&&S->GetResidue()==0&&S->GetGrace()==0);
 S->CreateNewRun();
 VT_REQUIRE(S->Coupons.IsEmpty()&&S->UnlockedWords.IsEmpty()&&S->AcceptedOffers.IsEmpty()&&S->GetResidue()==0);
#undef VT_REQUIRE
 return true;
}
static FAutoConsoleCommand VTOfferingTest(TEXT("vt.TestOfferings"),
 TEXT("Test purchases in an isolated run."),
 FConsoleCommandDelegate::CreateLambda([](){
  if(VTCheckOfferings()){UE_LOG(LogTemp,Display,TEXT("VT_OFFERINGS_OK"));}
 }));
#endif
