#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "VTVisitQueue.h"
#include "VTEndingRules.h"
#include "VTAthanorState.h"
#include "VTRunSession.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FVTGraceChanged,int32,NewValue);

// GameInstance owns the run. The pawn reads the queue and requests transitions.
UCLASS(BlueprintType)
class UVTRunSession : public UGameInstanceSubsystem {
 GENERATED_BODY()
public:
 static constexpr int32 MaxGrace=FVTVisionRules::MaxGrace;
 void CreateNewRun();
 UFUNCTION(BlueprintPure,Category="VT|Ending") int32 GetCuredPatients()const{return CuredPatients;}
 EVTEnding GetEnding()const{return Ending;}
#if WITH_EDITOR
 void PreviewEnding(int32 Count);
#endif
 UFUNCTION(BlueprintPure,Category="VT|Vision") FString PendingVision()const;
 bool IsDreaming()const{return Vision!=EVTVision::None;}
 bool CanRest()const{return !IsDreaming()&&Queue.CanRest()&&Grace<MaxGrace;}
 bool TryCompleteIntro();
 bool TryCompleteNightmare();
 const FVTVisitQueue& Visits()const{return Queue;}
 bool AdvanceReception(double Seconds){return !IsDreaming()&&Queue.Advance(Seconds);}
 bool TryInviteVisitor();
 const FVTAthanorState& Athanor()const{return Table;}
 UFUNCTION(BlueprintPure,Category="VT|Athanor") int32 GetResidue()const{return Table.Residue;}
 bool IsReagentUnlocked(EVTReagent R)const{
  for(const auto& Row:VTReagentRows)if(Row.Reagent==R)return Queue.Day>=Row.UnlockDay;
  return false;
 }
 bool IsOnRack(EVTReagent R)const{
  return IsReagentUnlocked(R)&&!(Table.Draft.MixtureMask()&static_cast<uint8>(R));
 }
 bool TrySetCup(int32 Index,EVTReagent R){
  return Queue.InAthanor()&&(R==EVTReagent::Empty||IsOnRack(R))&&Table.SetCup(Index,R);
 }
 bool CanIgnite(int32 Heat)const{return Queue.InAthanor()&&Table.CanRecordResult(Heat);}
 bool TryIgnite(int32 Heat){
  if(!Queue.InAthanor()||!Table.RecordResult(Heat))return false;
  // Broadcast only after the flask, residue and cups are consistent.
  AddGrace(Heat);
  return true;
 }
#if WITH_EDITOR
 // Storage fixtures, without gameplay costs.
 bool TryRecordCompound(int32 Heat){return Queue.InAthanor()&&Table.RecordResult(Heat);}
#endif
 bool TryMoveCompound(int32 From,int32 Slot,uint64 Id){return Queue.InAthanor()&&Table.MoveFlask(From,Slot,Id);}
 bool TryStoreCompound(int32 Slot){return Queue.InAthanor()&&Table.Store(Slot);}
 bool TryDiscardCompound(int32 Slot,uint64 ConfirmedId){return Queue.InAthanor()&&Table.Discard(Slot,ConfirmedId);}
 bool OpenAthanor(){return !IsDreaming()&&Queue.OpenAthanor();}
 bool CloseAthanor(bool ToWorkshop){return Queue.CloseAthanor(ToWorkshop);}
 bool TryEndVisit();
 bool SetTalking(bool Talking){return Talking?Queue.Resume():Queue.StepAway();}
 bool TryRest();
 UFUNCTION(BlueprintPure,Category="VT|Grace") bool CanGround()const;
 UFUNCTION(BlueprintPure,Category="VT|Grace") int32 GroundUsesLeft()const{return Remaining;}
 UFUNCTION(BlueprintCallable,Category="VT|Grace") bool TryGround();
 UFUNCTION(BlueprintPure,Category="VT|Grace") int32 GetGrace()const{return Grace;}
 UFUNCTION(BlueprintCallable,Category="VT|Grace") int32 SetGrace(int32 Value);
 UFUNCTION(BlueprintCallable,Category="VT|Grace") int32 AddGrace(int32 Delta);
 UPROPERTY(BlueprintAssignable,Category="VT|Grace") FVTGraceChanged OnGraceChanged;
private:
 // Only successful treatment visits may increment this. Goodbye is not a cure.
 UPROPERTY(Transient) int32 CuredPatients=0;
 EVTEnding Ending=EVTEnding::None;
 EVTVision Vision=EVTVision::None;
 FVTVisitQueue Queue;
 FVTAthanorState Table;
 int32 Remaining=0;
 UPROPERTY(Transient) int32 Grace=0;
};
