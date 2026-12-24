#if WITH_EDITOR
#include "VTMainMenu.h"
#include "LavkaView.h"
#include "Misc/CommandLine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "UObject/UObjectIterator.h"

// Exercise the real widget geometry and hit boxes in PIE without moving the OS cursor.
static FAutoConsoleCommand VTMenuPointerTest(
 TEXT("vt.TestMenuPointer"),
 TEXT("PIE menu test: X Y [click] in the 1920x1080 design frame"),
 FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args){
  if(Args.Num()<2)return;
  for(TObjectIterator<UVTMainMenu> It;It;++It){
   if(It->IsTemplate()||!It->GetWorld()||It->GetWorld()->WorldType!=EWorldType::PIE||!It->GetParent())continue;
   const FGeometry& G=It->GetCachedGeometry();
   const FVector2D Size(G.GetLocalSize());
   const double Scale=FMath::Min(Size.X/1920.,Size.Y/1080.);
   const FVector2D Local=(Size-FVector2D(1920,1080)*Scale)*.5+FVector2D(FCString::Atof(*Args[0]),FCString::Atof(*Args[1]))*Scale;
   const FVector2D Pos(G.LocalToAbsolute(Local));
   const TSet<FKey> Buttons;
   const FPointerEvent E(0,Pos,Pos-FVector2D(1,1),Buttons,EKeys::LeftMouseButton,0.f,FModifierKeysState());
   It->NativeOnMouseMove(G,E);
   if(Args.Num()==3&&Args[2]==TEXT("click"))It->NativeOnMouseButtonDown(G,E);
   return;
  }
 }));

// Exercise the actual controller and widgets only in an explicitly isolated test process.
static bool VTCheckEndingFlow(AVTWorkshopController& PC){
 auto* Root=PC.RootWidget.Get();
 if(!Root||!Root->MainMenu||Root->MainMenu->Page!=0)return false;
 struct FCase { int32 Count,Grace; const TCHAR* Key; };
 const FCase Cases[]={{2,14,TEXT("NoAnswer")},{3,14,TEXT("IncompleteSequence")},
                      {6,14,TEXT("FirstChapter")},{6,15,TEXT("Detachment")}};
 for(const auto& C:Cases){
  Root->CloseOpening();
  const auto Ending=VTResolveEnding(C.Count,C.Grace);
  Root->ShowEnding(Ending);
  const auto* Normal=Root->ContinueArt.Brush(false,false).GetResourceObject();
  const auto* Hover=Root->ContinueArt.Brush(true,false).GetResourceObject();
  for(bool Highlight:{false,true}){
   const auto* Art=Root->FinishArt.Brush(Highlight,false).GetResourceObject();
   if(GetNameSafe(Art)!=(Highlight?TEXT("T_VT_FinishDemo_Copper_RU_Hovered"):TEXT("T_VT_FinishDemo_Copper_RU_Normal")))return false;
  }
  if(Root->ActiveEnding!=Ending||GetNameSafe(Root->EndingArt.GetResourceObject())!=FString(TEXT("T_VT_Ending_"))+C.Key||
     !Root->EndingInk.GetResourceObject()||!Root->EndingVignette.GetResourceObject()||
     !Normal||!Hover||Normal==Hover)return false;
  // Advance only the test widget's clocks. No delays or input events in the player's session.
  Root->EndingStart=FPlatformTime::Seconds();
  if(Root->ActivateEnding())return false;
  Root->EndingStart-=1.;
  if(!Root->ActivateEnding()||Root->InkStart<0||Root->ActivateEnding()||Root->MainMenu)return false;
  Root->InkStart-=3.;
  if(!Root->ActivateEnding()||Root->ActivateEnding()||Root->ActiveEnding!=EVTEnding::None||
     Root->EndingArt.GetResourceObject()||Root->EndingInk.GetResourceObject()||
     Root->EndingVignette.GetResourceObject()||Root->InkStart>=0||!PC.bUiBlocksWorldInput||
     !Root->MainMenu||Root->MainMenu->Page!=0||Root->MainMenu->bAboutOpen)return false;
  Root->MainMenu->ConfirmChoice(0);
  if(Root->MainMenu->Page!=1)return false;
  UE_LOG(LogTemp,Display,TEXT("VT ending flow %s -> menu -> intro"),C.Key);
 }
 return true;
}

static FAutoConsoleCommand VTEndingFlowTest(TEXT("vt.TestEndingFlow"),TEXT("Entry -VTTestEndings: verify four epilogues and restart"),
 FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World){
  if(!World||World->WorldType!=EWorldType::Game||World->GetMapName()!=TEXT("Entry")||
     !FParse::Param(FCommandLine::Get(),TEXT("VTTestEndings"))){
   UE_LOG(LogTemp,Warning,TEXT("vt.TestEndingFlow requires an isolated Entry -game -VTTestEndings run"));
   return;
  }
  auto* PC=Cast<AVTWorkshopController>(World->GetFirstPlayerController());
  if(PC&&VTCheckEndingFlow(*PC)){UE_LOG(LogTemp,Display,TEXT("VT_ENDING_FLOW_OK"));}
  else {UE_LOG(LogTemp,Error,TEXT("VT_ENDING_FLOW_FAILED"));}
 }));
#endif
