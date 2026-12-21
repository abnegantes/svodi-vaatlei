#include "VTRunSession.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

void UVTRunSession::CreateNewRun(){
 Queue=FVTVisitQueue{};
 Remaining=1;
 SetGrace(0);
}

bool UVTRunSession::CanGround()const{
 return Remaining>0&&Grace<MaxGrace&&Queue.Phase!=FVTVisitQueue::EPhase::Talking
  &&Queue.Phase!=FVTVisitQueue::EPhase::Finished;
}

bool UVTRunSession::TryGround(){
 if(!CanGround())return false;
 --Remaining;
 AddGrace(-2);
 return true;
}

bool UVTRunSession::TryRest(){
 if(!Queue.Rest())return false;
 if(Queue.Phase!=FVTVisitQueue::EPhase::Finished){
  Remaining=2;
  AddGrace(-4);
 }
 return true;
}

int32 UVTRunSession::SetGrace(int32 Value){
 const int32 Next=FMath::Clamp(Value,0,MaxGrace);
 if(Next!=Grace){
  Grace=Next;
  OnGraceChanged.Broadcast(Grace);
 }
 return Grace;
}

int32 UVTRunSession::AddGrace(int32 Delta){
 return SetGrace(Grace+FMath::Clamp(Delta,-MaxGrace,MaxGrace));
}

#if WITH_EDITOR
static FAutoConsoleCommandWithWorldAndArgs GracePreview(
 TEXT("vt.Grace"),TEXT("Play only. vt.Grace [0..15] reads or sets Grace."),
 FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* World){
  if(!World||!World->IsGameWorld()||!World->GetGameInstance())return;
  auto* Session=World->GetGameInstance()->GetSubsystem<UVTRunSession>();
  if(!Session)return;
  int32 Value=0;
  if(Args.Num()==1&&LexTryParseString(Value,*Args[0]))Session->SetGrace(Value);
  UE_LOG(LogTemp,Display,TEXT("VT Grace %d / %d"),Session->GetGrace(),UVTRunSession::MaxGrace);
 }));
#endif
