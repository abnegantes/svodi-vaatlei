#include "VTRunSession.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

bool UVTRunSession::VisitCompleted(FName Id)const{
 const auto* Visit=TreatmentFor(Id);
 return Visit&&Visit->Status==EVTVisitStatus::Completed;
}

const FVTVisit* UVTRunSession::CurrentDialogue()const{
 const auto* Visit=Queue.Current();
 if(!Visit||FCStringAnsi::Strcmp(Visit->Id,"R2")!=0)return Visit;
 // Only a completed first visit unlocks both Ruta A and the return.
 if(!VisitCompleted(TEXT("T1")))return Visit;
 static const FVTVisit RutaA={Visit->Id,Visit->Character,Visit->Name,Visit->Occupation,
    "У Эюса всё занято! А у вас? Есть ещё место? Вы можете принимать людей?",
    "На Северной стене ад! Бедные… Бедные мои мальчики. Да нет же, какие переломы! В считаные секунды Кромка поглотила стену, и они чуть все не отправились к Старшим. Кто без рук остался, кто без ног, у кого рёбра пропали. А Олаша… Единственная девочка на Северной. Погибла. Не успела выбраться из дозорной башни. Томашу плохо! И другим тоже! Можно я принесу к вам мужа? И ещё нескольких человек?",
    "Вы издеваетесь?! У вас на пороге люди умирают! Какие вам ещё новости?!",
    "Отлично. Даже хорошо, что у вас пока нет громкого имени. Всё свободно. А врачеватель вы достойный. По Томашу знаю."};
 return &RutaA;
}

void UVTRunSession::CreateNewRun(){
 Ending=EVTEnding::None;
 CuredPatients=0;
 Queue=FVTVisitQueue{};
 Table=FVTAthanorState{};
 Treatments.Reset();
 Book.Reset(); DialogueParts.Reset(); ReadBookParts.Reset(); BookExamples.Reset();
 InspectionVisitToken.Invalidate();
 Coupons.Reset();
 UnlockedWords.Reset();
 AcceptedOffers.Reset();
 OfferingRunId=FGuid::NewGuid();
 OfferingRevision=0;
 OfferingClosing=false;
 Remaining=1;
 Vision=EVTVision::Intro;
 SetGrace(0);
}

bool UVTRunSession::TryInviteVisitor(){
 const auto* Visit=Queue.Current();
 if(IsDreaming()||!Visit||!Queue.Admit())return false;
 Table.VisitId=FName(UTF8_TO_TCHAR(Visit->Id));
 InspectionVisitToken=FGuid::NewGuid();
 Treatments.Add(Table.VisitId,FVTTreatmentState::BeginVisit(Table.VisitId));
 DialogueParts.Add(TEXT("Visit.")+Table.VisitId.ToString()+TEXT(".Meeting"));
 return true;
}

bool UVTRunSession::TryEndVisit(){
 if(IsDreaming())return false;
 // A lost patient leaves directly from the final reaction, without another dialogue.
 if(Queue.InTreatment()){
  const auto* Patient=CurrentTreatment();
  if(!Patient||Patient->Status!=EVTVisitStatus::Lost)return false;
  Queue.CloseTreatment(FVTVisitQueue::EPhase::Talking);
 }
 if(!Queue.Goodbye(VisitCompleted(TEXT("T1"))))return false;
 auto& State=Treatments.FindChecked(Table.VisitId);
 if(State.Status==EVTVisitStatus::Active){
  const bool Cured=State.IsPatient()&&State.FullyTreated();
  State.Status=Cured||!State.IsPatient()?EVTVisitStatus::Completed:EVTVisitStatus::Released;
  if(Cured&&!State.bCountedAsSuccess){
   State.bCountedAsSuccess=true;
   ++CuredPatients;
  }
 }
 if(State.VisitId==TEXT("L3")&&State.Status==EVTVisitStatus::Completed)DialogueParts.Add(TEXT("Visit.L3.Sample"));
 Table.EndVisit();
 return true;
}

bool UVTRunSession::CanGround()const{
 return !InOfferings()&&!IsDreaming()&&!Queue.InAthanor()&&!Queue.InTreatment()&&Remaining>0&&Grace<MaxGrace&&Queue.Phase!=FVTVisitQueue::EPhase::Talking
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

static void VTSkipVisit(TMap<FName,FVTTreatmentState>& History,FName Id){
 if(History.Contains(Id))return;
 auto& Record=History.Add(Id);
 Record.VisitId=Id;
 Record.Status=EVTVisitStatus::Skipped;
}

bool UVTRunSession::TryRest(){
 if(!CanRest()||!Queue.Rest())return false;
 for(int32 I=Queue.Slot;I<3;++I)
  VTSkipVisit(Treatments,FName(UTF8_TO_TCHAR(FVTVisitQueue::Visits[Queue.Day-1][I].Id)));
 ++OfferingRevision;
 if(Queue.Phase==FVTVisitQueue::EPhase::Finished)Ending=VTResolveEnding(CuredPatients,Grace);
 return true;
}

bool UVTRunSession::BeginOfferingExit(){
 if(OfferingClosing||!InOfferings()||Ending!=EVTEnding::None||IsDreaming())return false;
 OfferingClosing=true;
 return true;
}

bool UVTRunSession::TryFinishOfferings(){
 if(!InOfferings()||Ending!=EVTEnding::None||IsDreaming())return false;
 const auto Tier=FVTVisionRules::AtDusk(Grace);
 if(Tier==EVTVision::None||!Queue.FinishOfferings())return false;
 OfferingClosing=false;
 Coupons.RemoveAll([this](const FVTProbeCoupon& Coupon){return Coupon.ValidDay<=Queue.Day;});
 ++OfferingRevision;
 Vision=Tier;
 return true;
}

bool UVTRunSession::TryCompleteIntro(){
 if(Vision!=EVTVision::Intro)return false;
 Book.ReceiveVision(TCHAR_TO_UTF8(*PendingVision()));
 Vision=EVTVision::None;
 return true;
}

bool UVTRunSession::TryCompleteNightmare(){
 const FString Received=PendingVision();
 if(!IsDreaming()||Vision==EVTVision::Intro||!Queue.WakeNextDay())return false;
 Book.ReceiveVision(TCHAR_TO_UTF8(*Received));
 if(Queue.Day==3&&!VisitCompleted(TEXT("T1")))VTSkipVisit(Treatments,TEXT("T3"));
 Vision=EVTVision::None;
 Remaining=2;
 AddGrace(-FVTVisionRules::SleepCost);
 return true;
}

int32 UVTRunSession::SetGrace(int32 Value){
 if(Ending!=EVTEnding::None)return Grace;
 const int32 Next=FMath::Clamp(Value,0,MaxGrace);
 if(Next!=Grace){
  Grace=Next;
  if(Grace==MaxGrace){
   Ending=VTResolveEnding(CuredPatients,Grace);
   Vision=EVTVision::None;
   Queue.Phase=FVTVisitQueue::EPhase::Finished;
  }
  OnGraceChanged.Broadcast(Grace);
 }
 return Grace;
}

int32 UVTRunSession::AddGrace(int32 Delta){
 return SetGrace(Grace+FMath::Clamp(Delta,-MaxGrace,MaxGrace));
}

#if WITH_EDITOR
// Preview selects a presentation without granting any treatment successes.
void UVTRunSession::PreviewEnding(int32 Count){
 if(Count<0||Count>6||InOfferings()||IsDreaming()||Ending!=EVTEnding::None)return;
 Ending=VTResolveEnding(Count,Grace);
 Queue.Phase=FVTVisitQueue::EPhase::Finished;
}
static FAutoConsoleCommandWithWorldAndArgs EndingPreview(
 TEXT("vt.EndingPreview"),TEXT("Play only: preview the ending for 0..6 cures in the workshop."),
 FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* World){
  if(!World||!World->IsGameWorld()||!World->GetGameInstance())return;
  auto* Session=World->GetGameInstance()->GetSubsystem<UVTRunSession>();
  int32 Count=0;
  if(Session&&Args.Num()==1&&LexTryParseString(Count,*Args[0]))Session->PreviewEnding(Count);
 }));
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
