#if WITH_EDITOR
#include "VTMainMenu.h"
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
#endif
