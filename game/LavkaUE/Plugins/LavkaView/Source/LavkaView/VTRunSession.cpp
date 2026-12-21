#include "VTRunSession.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

void UVTRunSession::CreateNewRun(){
 Queue=FVTVisitQueue{};
 Remaining=1;
 Vision=EVTVision::Intro;
 SetGrace(0);
}

bool UVTRunSession::CanGround()const{
 return !IsDreaming()&&Remaining>0&&Grace<MaxGrace&&Queue.Phase!=FVTVisitQueue::EPhase::Talking
  &&Queue.Phase!=FVTVisitQueue::EPhase::Finished;
}

bool UVTRunSession::TryGround(){
 if(!CanGround())return false;
 --Remaining;
 AddGrace(-2);
 return true;
}

FString UVTRunSession::PendingVision()const{
 const TCHAR* Kind=nullptr;
 switch(Vision){
  case EVTVision::Intro:return TEXT("Day01_Image");
  case EVTVision::Image:Kind=TEXT("Image");break;
  case EVTVision::Principle:Kind=TEXT("Principle");break;
  case EVTVision::Operation:Kind=TEXT("Operation");break;
  default:return FString();
 }
 return FString::Printf(TEXT("Day%02d_%s"),Queue.Day+1,Kind);
}

bool UVTRunSession::TryRest(){
 if(!CanRest())return false;
 if(Queue.Day==3)return Queue.Rest();
 Vision=FVTVisionRules::AtDusk(Grace);
 return IsDreaming();
}

bool UVTRunSession::TryCompleteIntro(){
 if(Vision!=EVTVision::Intro)return false;
 Vision=EVTVision::None;
 return true;
}

bool UVTRunSession::TryCompleteNightmare(){
 if(!IsDreaming()||Vision==EVTVision::Intro||!Queue.Rest())return false;
 Vision=EVTVision::None;
 Remaining=2;
 AddGrace(-FVTVisionRules::SleepCost);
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
