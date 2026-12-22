#pragma once
#include "VTAthanorState.h"

enum class EVTForecast : uint8 { Better, Same, Worse };

enum class EVTVisitStatus : uint8 { Available, Active, Completed, Released, Lost, Skipped };

struct FVTConditionState {
 FName ConditionId;
 FName CurrentParameterId;
 TMap<EVTReagent,int32> Progress; // Sb, Sal, Orp, S. Hg uses the transfer flag.
 bool bResolved=false;
 bool bTransferPerformed=false;

 FVTConditionState(FName Id,FName Parameter):ConditionId(Id),CurrentParameterId(Parameter){}
};

// Snapshot of the used flask, independent of later changes to the common rack.
struct FVTExperimentRecord {
 FGuid RequestId;
 FVTCompound Mixture;
 FName ConditionId; // None for a direct Mizva target.
 FName SourceParameterId;
 FName DestinationParameterId; // Requested target, including failed attempts and probes.
 FName ParameterAfter; // Actual location for this experiment, independent of later moves.
 bool bRestoredOwn=false;
 FString TargetLabel()const;
 FName ResultId;
 FString Reaction; // Snapshot of the visible response, empty for probes.
 TOptional<EVTForecast> Forecast;
 int32 GraceBefore=0,GraceAfter=0;
 int32 MizvaBefore=0,MizvaAfter=0;
 int32 PredictedMizva=INDEX_NONE; // Small fire only. Never committed to the patient.
 FString OutcomeLabel()const;
 FString MizvaLabel()const;
};

// One visit, including both independent conditions of M3 and T3.
// INDEX_NONE is a guest, never a patient at Mizva zero.
struct FVTTreatmentState {
 FName VisitId;
 EVTVisitStatus Status=EVTVisitStatus::Available;
 int32 Mizva=INDEX_NONE;
 TArray<FVTConditionState> Conditions;
 TSet<FName> InspectedParameterIds;
 TSet<FName> ObservedSymptomIds;
 TArray<FVTExperimentRecord> Experiments;
 bool bCountedAsSuccess=false;

 bool IsPatient()const{return Mizva!=INDEX_NONE;}
 bool FullyTreated()const{
  return (Mizva==3||Mizva==4)&&!Conditions.IsEmpty()&&
   !Conditions.ContainsByPredicate([](const FVTConditionState& C){return !C.bResolved;});
 }

 static FVTTreatmentState BeginVisit(FName Id);
};
