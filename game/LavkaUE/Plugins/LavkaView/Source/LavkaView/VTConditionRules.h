#pragma once
#include "VTInspection.h"

// Internal definitions only. The screen receives FVTInspectionView, never a rule.
enum class EVTTransferMode : uint8 { Move, Required, RestoreOwn, Harmful, Neutral };
enum class EVTDisorder : uint8 {
 Amplification, Hardening, Displacement, Damage, ForeignContent, TissueReplacement, Mixing
};
enum class EVTMissingOutcome : uint8 { Partial, Worse };

struct FVTMissingRule {
 EVTReagent RequiredSubstance;
 TArray<EVTReagent> TriggerSubstances;
 EVTMissingOutcome Outcome;
 FName ReactionId;
};

struct FVTConditionRow {
 FName ConditionId;
 EVTDisorder Disorder;
 EVTDomain Domain;
 FName StartParameterId;
 TArray<TArray<EVTReagent>> RequirementGroups; // AND of OR groups
 TMap<EVTReagent,int32> RequiredDepth;
 TMap<EVTReagent,FName> HarmfulSubstances;
 TArray<FVTMissingRule> MissingRules;
 EVTTransferMode TransferMode;
 TArray<FName> ValidDestinationIds;
 EVTReagent OverdeepSubstance; // Empty disables the rule.

 bool NeedsDestination()const;
 bool CanTarget(FName Current,FName Destination)const;
 bool AcceptsRoute(FName Current,uint8 Mask,FName Destination)const;
 bool RequirementsMet(const FVTConditionState& Candidate)const;
 // Candidate includes earlier progress and the proposed operations of this experiment.
 const FVTMissingRule* MissingPreparation(const FVTConditionState& Candidate)const;
 bool IsOverdeep(EVTReagent Substance,int32 Depth)const;
};

const FVTConditionRow* VTConditionFor(FName ConditionId);

struct FVTMizvaResult {
 FName Outcome;
 int32 After;
};
FVTMizvaResult VTCheckMizvaGate(int32 Before,uint8 Mask);
FVTMizvaResult VTResolveMizva(int32 Before,uint8 Mask,int32 Heat);
FVTMizvaResult VTResolveCondition(const FVTConditionRow& Def,FVTConditionState& State,
 int32 Mizva,uint8 Mask,FName Destination,int32 Heat);
FVTMizvaResult VTForecastCondition(const FVTConditionRow& Def,const FVTConditionState& Before,
 int32 Mizva,uint8 Mask,FName Destination);
EVTForecast VTForecastFor(const FVTMizvaResult& Result,int32 Before,bool Direct);
FString VTReactionFor(const FVTExperimentRecord& Record,const FVTConditionState* Before,const FVTConditionState* After);
