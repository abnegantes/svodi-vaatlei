#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "VTVisitQueue.h"
#include "VTEndingRules.h"
#include "VTOfferingTypes.h"
#include "VTInspection.h"
#include "VTBookState.h"
#include "VTRunSession.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FVTGraceChanged,int32,NewValue);

struct FVTProbeCoupon {
 FGuid CouponId;
 int32 ValidDay;
 bool bConsumed=false;
};

// GameInstance owns the run. The pawn reads the queue and requests transitions.
UCLASS(BlueprintType)
class UVTRunSession : public UGameInstanceSubsystem {
 GENERATED_BODY()
public:
 static constexpr int32 MaxGrace=FVTVisionRules::MaxGrace;
 void CreateNewRun();
 UFUNCTION(BlueprintPure,Category="VT|Book") bool HasBookPart(const FString& Part)const;
 UFUNCTION(BlueprintPure,Category="VT|Book") bool IsBookRead(const FString& Part)const{return ReadBookParts.Contains(Part);}
 UFUNCTION(BlueprintCallable,Category="VT|Book") bool MarkBookRead(const FString& Part);
 void BookDialogue(int32 Line);
 const FVTExperimentRecord* BookExample(const FString& Part)const;

 UFUNCTION(BlueprintPure,Category="VT|Ending") int32 GetCuredPatients()const{return CuredPatients;}
 EVTEnding GetEnding()const{return Ending;}
#if WITH_EDITOR
 void PreviewEnding(int32 Count);
#endif
 UFUNCTION(BlueprintPure,Category="VT|Vision") FString PendingVision()const;
 bool IsDreaming()const{return Vision!=EVTVision::None;}
 UFUNCTION(BlueprintPure,Category="VT|Offerings") bool InOfferings()const{return Queue.Phase==FVTVisitQueue::EPhase::Offerings;}
 bool CanRest()const{return !IsDreaming()&&Queue.CanRest()&&Grace<MaxGrace;}
 bool TryCompleteIntro();
 bool TryCompleteNightmare();
 const FVTVisitQueue& Visits()const{return Queue;}
 const FVTVisit* CurrentDialogue()const;
 bool AdvanceReception(double Seconds){return !IsDreaming()&&Queue.Advance(Seconds);}
 bool TryInviteVisitor();
 const FVTTreatmentState* TreatmentFor(FName VisitId)const{return Treatments.Find(VisitId);}
 const FVTTreatmentState* CurrentTreatment()const{
  return Queue.Phase==FVTVisitQueue::EPhase::Finished?nullptr:TreatmentFor(Table.VisitId);
 }
 FVTInspectionView InspectionView()const;
 bool TryApplyCompound(const FVTApplyRequest& Request);
 bool TryInspect(const FVTInspectionRequest& Request);
 const FVTAthanorState& Athanor()const{return Table;}
 UFUNCTION(BlueprintPure,Category="VT|Athanor") int32 GetResidue()const{return Table.Residue;}
 static constexpr int32 OfferingCost=2;
 static constexpr int32 WordCount=11;
 FVTOfferingResult CommitOffering(FName OfferId,const FVTOfferingRequest& Request,TFunctionRef<bool(int32)> PrepareWord);
 UFUNCTION(BlueprintCallable,BlueprintPure=false,Category="VT|Offerings") FVTOfferingRequest BeginOffering()const;
 UFUNCTION(BlueprintCallable,Category="VT|Offerings") FVTOfferingResult TryBuyOffering(FName OfferId,const FVTOfferingRequest& Request);
 UFUNCTION(BlueprintPure,Category="VT|Offerings") bool HasWord(int32 WordIndex)const{return UnlockedWords.Contains(WordIndex);}
 UFUNCTION(BlueprintPure,Category="VT|Offerings") int32 GetTomorrowProbeCount()const{return Queue.Day<3?CountProbes(Queue.Day+1):0;}
 UFUNCTION(BlueprintPure,Category="VT|Athanor") int32 GetFreeProbeCount()const{return CountProbes(Queue.Day);}
 bool IsReagentUnlocked(EVTReagent R)const{
  for(const auto& Row:VTReagentRows)if(Row.Reagent==R){
   const bool ByDay=Queue.Day>=Row.UnlockDay;
   if(!Row.GrantVisit)return ByDay;
   const bool ByVisit=VisitCompleted(FName(Row.GrantVisit));
   return Row.RequireVisit?(ByDay&&ByVisit):(ByDay||ByVisit);
  }
  return false;
 }
 bool IsOnRack(EVTReagent R)const{
  return IsReagentUnlocked(R)&&!(Table.Draft.MixtureMask()&static_cast<uint8>(R));
 }
 bool TrySetCup(int32 Index,EVTReagent R){
  return Queue.InAthanor()&&(R==EVTReagent::Empty||IsOnRack(R))&&Table.SetCup(Index,R);
 }
 FGuid AvailableProbe()const;
 bool CanIgnite(int32 Heat,FGuid Coupon={})const;
 bool TryIgnite(int32 Heat,FGuid Coupon={});
#if WITH_EDITOR
 // Storage fixtures, without gameplay costs.
 bool TryRecordCompound(int32 Heat){return Queue.InAthanor()&&Table.RecordResult(Heat);}
#endif
 bool TryMoveCompound(int32 From,int32 Slot,uint64 Id){return (Queue.InAthanor()||(Queue.InTreatment()&&From>0))&&Table.MoveFlask(From,Slot,Id);}
 bool TryStoreCompound(int32 Slot){return Queue.InAthanor()&&Table.Store(Slot);}
 bool TryDiscardCompound(int32 Slot,uint64 ConfirmedId){return (Queue.InAthanor()||(Queue.InTreatment()&&Slot>0))&&Table.Discard(Slot,ConfirmedId);}
 bool IsGuestDialogue()const{
  const auto* Visit=CurrentTreatment();
  return Queue.Phase==FVTVisitQueue::EPhase::Talking&&Visit&&!Visit->IsPatient();
 }
 bool OpenAthanor(){return !IsDreaming()&&!IsGuestDialogue()&&Queue.OpenAthanor();}
 bool CloseAthanor(bool ToWorkshop){return Queue.CloseAthanor(ToWorkshop);}
 // Screen changes retain the same admission, inspection token and shared rack.
 bool CanOpenTreatment()const{return Queue.CanEnterTreatment()&&!IsGuestDialogue()&&CanInspect();}
 bool OpenTreatment(){return CanOpenTreatment()&&Queue.OpenTreatment();}
 bool CloseTreatment(FVTVisitQueue::EPhase Destination){
  const auto* State=CurrentTreatment();
  return State&&State->Status!=EVTVisitStatus::Lost&&Queue.CloseTreatment(Destination);
 }
 bool TryEndVisit();
 bool SetTalking(bool Talking){return Talking?Queue.Resume():Queue.StepAway();}
 bool TryRest();
 bool BeginOfferingExit();
 bool TryFinishOfferings();
 UFUNCTION(BlueprintPure,Category="VT|Grace") bool CanGround()const;
 UFUNCTION(BlueprintPure,Category="VT|Grace") int32 GroundUsesLeft()const{return Remaining;}
 UFUNCTION(BlueprintCallable,Category="VT|Grace") bool TryGround();
 UFUNCTION(BlueprintPure,Category="VT|Grace") int32 GetGrace()const{return Grace;}
 UFUNCTION(BlueprintCallable,Category="VT|Grace") int32 SetGrace(int32 Value);
 UFUNCTION(BlueprintCallable,Category="VT|Grace") int32 AddGrace(int32 Delta);
 UPROPERTY(BlueprintAssignable,Category="VT|Grace") FVTGraceChanged OnGraceChanged;
private:
 FVTBookState Book;
 TSet<FString> DialogueParts,ReadBookParts;
 TMap<FString,FVTExperimentRecord> BookExamples;
 void BookExperiment(const FVTExperimentRecord& Record,uint8 Useful);

 // Only successful treatment visits may increment this. Goodbye is not a cure.
 UPROPERTY(Transient) int32 CuredPatients=0;
 EVTEnding Ending=EVTEnding::None;
 EVTVision Vision=EVTVision::None;
 FVTVisitQueue Queue;
 FVTAthanorState Table;
 TMap<FName,FVTTreatmentState> Treatments;
 FGuid InspectionVisitToken;
 bool VisitCompleted(FName Id)const;
 bool CanInspect()const;
 int32 CountProbes(int32 Day)const;
 TArray<FVTProbeCoupon> Coupons;
 TSet<int32> UnlockedWords;
 FGuid OfferingRunId;
 int32 OfferingRevision=0;
 bool OfferingClosing=false;
 TSet<FGuid> AcceptedOffers;
#if WITH_EDITOR
 friend bool VTCheckProbeCoupons();
 friend bool VTCheckOfferings();
 friend bool VTCheckVisitPersistence();
 friend struct FVTVisitFixture;
#endif
 int32 Remaining=0;
 UPROPERTY(Transient) int32 Grace=0;
};
