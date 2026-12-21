#include "VTRunSession.h"

int32 UVTRunSession::CountProbes(int32 Day)const{
 int32 Count=0;
 for(const auto& Coupon:Coupons)
  if(Coupon.ValidDay==Day&&!Coupon.bConsumed)++Count;
 return Count;
}

FVTOfferingRequest UVTRunSession::BeginOffering()const{
 FVTOfferingRequest Request;
 if(InOfferings()&&!OfferingClosing){
  Request.RunId=OfferingRunId;
  Request.RequestId=FGuid::NewGuid();
  Request.ExpectedRevision=OfferingRevision;
 }
 return Request;
}

FVTOfferingResult UVTRunSession::TryBuyOffering(FName OfferId,const FVTOfferingRequest& Request){
 return CommitOffering(OfferId,Request,[](int32){return true;});
}

FVTOfferingResult UVTRunSession::CommitOffering(FName OfferId,const FVTOfferingRequest& Request,TFunctionRef<bool(int32)> PrepareWord){
 static const FName FreeProbe(TEXT("FreeProbe")),Word(TEXT("Word"));
 FVTOfferingResult Result;
 auto Reject=[](EVTOfferingError Error){
  FVTOfferingResult Failure;
  Failure.Error=Error;
  return Failure;
 };
 if(OfferingClosing||!InOfferings()||Queue.Day<1||Queue.Day>2||Ending!=EVTEnding::None)
  return Reject(EVTOfferingError::WrongPhase);
 if(Request.RunId!=OfferingRunId||!Request.RequestId.IsValid()||AcceptedOffers.Contains(Request.RequestId))
  return Reject(EVTOfferingError::InvalidId);
 if(Request.ExpectedRevision!=OfferingRevision)return Reject(EVTOfferingError::StaleRevision);
 if(OfferId!=FreeProbe&&OfferId!=Word)return Reject(EVTOfferingError::OfferUnavailable);
 if(Table.Residue<OfferingCost)return Reject(EVTOfferingError::InsufficientResidue);

 if(OfferId==Word){
  TArray<int32,TInlineAllocator<WordCount>> Available;
  for(int32 I=0;I<WordCount;++I)if(!HasWord(I))Available.Add(I);
  if(Available.IsEmpty())return Reject(EVTOfferingError::OfferUnavailable);
  Result.WordIndex=Available[FMath::RandHelper(Available.Num())];
  if(!PrepareWord(Result.WordIndex))return Reject(EVTOfferingError::MissingCard);
 }else Result.CouponId=FGuid::NewGuid();

 // The game thread publishes the complete purchase before the UI can animate it.
 if(Result.WordIndex!=INDEX_NONE)UnlockedWords.Add(Result.WordIndex);
 else Coupons.Add(FVTProbeCoupon{Result.CouponId,Queue.Day+1,false});
 Table.Residue-=OfferingCost;
 AcceptedOffers.Add(Request.RequestId);
 ++OfferingRevision;
 return Result;
}

FGuid UVTRunSession::AvailableProbe()const{
 for(const auto& Coupon:Coupons)
  if(Coupon.ValidDay==Queue.Day&&!Coupon.bConsumed)return Coupon.CouponId;
 return {};
}

bool UVTRunSession::CanIgnite(int32 Heat,FGuid Coupon)const{
 if(!Queue.InAthanor()||!Table.CanRecordResult(Heat,Coupon.IsValid()))return false;
 return !Coupon.IsValid()||Coupons.ContainsByPredicate([&](const FVTProbeCoupon& C){
  return C.CouponId==Coupon&&C.ValidDay==Queue.Day&&!C.bConsumed;
 });
}

bool UVTRunSession::TryIgnite(int32 Heat,FGuid Coupon){
 if(!CanIgnite(Heat,Coupon))return false;
 // RecordResult cannot broadcast. Publish costs only once the flask exists.
 if(!Table.RecordResult(Heat,Coupon.IsValid()))return false;
 if(Coupon.IsValid()){
  for(auto& C:Coupons)if(C.CouponId==Coupon){C.bConsumed=true;break;}
 }else AddGrace(Heat);
 return true;
}
