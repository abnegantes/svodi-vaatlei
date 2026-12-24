#include "LavkaView.h"
#include "VTPropAudio.h"
#include "VTConfirmButtons.h"
#include "VTPosterView.h"
#include "VTAthanorFrame.h"
#include "VTMainMenu.h"
#include "VTDialogueLayout.h"
#include "VTSound.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Fonts/CompositeFont.h"
#include "Misc/Paths.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Modules/ModuleManager.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Sound/AmbientSound.h"
#include "CollisionQueryParams.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraTypes.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/Canvas.h"
#include "Engine/StaticMesh.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Rendering/DrawElements.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"

namespace {
float GraceSize(float W,float H){return 256.f*FMath::Min(H/900.f,W/1200.f);}
}

UVTRunSession* AVTWorkshopController::GetRunSession()const{
 auto* GI=GetGameInstance();
 return GI?GI->GetSubsystem<UVTRunSession>():nullptr;
}

// Shared soft alpha mask for the moving wisps. Created once per HUD.
static UTexture2D* CreateGraceMist(){
 constexpr int N=96;
 TArray64<uint8> Pixels;
 Pixels.Init(255,N*N*4);
 for(int y=0;y<N;++y)for(int x=0;x<N;++x){
  const FVector2D P((x+.5)*2/N-1,(y+.5)*2/N-1);
  const float Noise=.52f+.44f*FMath::PerlinNoise2D(P*3.1)+.22f*FMath::PerlinNoise2D(P*8.3);
  const float Fade=1.f-FMath::SmoothStep(0.f,1.f,float(P.Size()));
  Pixels[4*(y*N+x)+3]=uint8(255*Fade*FMath::Clamp(Noise,0.f,1.f));
 }
 auto* Tex=UTexture2D::CreateTransient(N,N,PF_B8G8R8A8,NAME_None,Pixels);
 if(Tex)Tex->UpdateResource();
 return Tex;
}

void UVTWorkshopRoot::RefreshGrace(int32 Value){
 if(!GraceMist.GetResourceObject()){
  GraceMist.DrawAs=ESlateBrushDrawType::Image;
  GraceMist.SetResourceObject(CreateGraceMist());
 }
 if(GraceValue!=INDEX_NONE&&GraceValue!=Value){
  GraceStart=GetWorld()->GetTimeSeconds();
  GraceFalling=Value<GraceValue;
  PreviousGrace=GraceBrush;
 }
 GraceValue=Value;
 const FString Name=FString::Printf(TEXT("T_VT_GraceEye_%02d"),Value);
 const FString Path=FString::Printf(TEXT("/Game/VT/UI/Grace/%s.%s"),*Name,*Name);
 auto* Texture=LoadObject<UTexture2D>(nullptr,*Path);
 if(!Texture)UE_LOG(LogTemp,Error,TEXT("Missing Grace state %s"),*Path);
 GraceBrush.DrawAs=ESlateBrushDrawType::Image;
 GraceBrush.SetResourceObject(Texture);
 InvalidateLayoutAndVolatility();
}

bool UVTWorkshopRoot::InitializeRoot(TSubclassOf<UVTMainMenu> MenuClass){
 if(auto* Session=GetGameInstance()->GetSubsystem<UVTRunSession>())
  Session->OnGraceChanged.RemoveDynamic(this,&UVTWorkshopRoot::RefreshGrace);
 AthanorDesk.SetResourceObject(nullptr);
 TreatmentDesk.SetResourceObject(nullptr);
 TreatmentFigure.Reset();
 TreatmentRulesButton.SetResourceObject(nullptr);
 TreatmentRecord.SetResourceObject(nullptr);
 TreatmentPanels.Reset();
 TreatmentMizva.SetResourceObject(nullptr);
 TableEdge.SetResourceObject(nullptr);
 TableShelf.SetResourceObject(nullptr);
 TablePatientLink.SetResourceObject(nullptr);
 TableNavButtons.Reset();
 AthanorLid.SetResourceObject(nullptr);
 BowlEmpty.SetResourceObject(nullptr);
 BowlFull.SetResourceObject(nullptr);
 AthanorWheel.SetResourceObject(nullptr);
 AthanorHeat.SetResourceObject(nullptr);
 AthanorPressed.Reset();
 AthanorCompounds.Reset();
 AthanorVessels.Reset();
 AthanorTags.Reset();
 HintArt.DrawAs=ESlateBrushDrawType::Image;
 HintArt.SetResourceObject(LoadObject<UTexture2D>(nullptr,TEXT("/Game/VT/UI/Buttons/T_VT_Hint_Copper.T_VT_Hint_Copper")));
 GraceBrush.SetResourceObject(nullptr);
 PreviousGrace.SetResourceObject(nullptr);
 GraceStart=-10.;
 GraceValue=INDEX_NONE;
 SetVisibility(ESlateVisibility::HitTestInvisible);
 if(!WidgetTree||!MenuClass)return false;
 auto* Layer=Cast<UOverlay>(WidgetTree->RootWidget);
 if(!WidgetTree->RootWidget){
  Layer=WidgetTree->ConstructWidget<UOverlay>();
  WidgetTree->RootWidget=Layer;
 }
 if(!ensure(Layer))return false;
 MainMenu=CreateWidget<UVTMainMenu>(GetOwningPlayer(),MenuClass);
 if(!MainMenu||!MainMenu->InitializeOpening()){
  UE_LOG(LogTemp,Error,TEXT("VT opening: incomplete menu assets"));
  MainMenu=nullptr;
  return false;
 }
 MainMenu->OnNewGameRequested.AddDynamic(this,&UVTWorkshopRoot::HandleNewGameRequested);
 if(auto* Audio=VTSound(this)){Audio->SetWind(.46f);Audio->SetMusic(EVTMusic::Title);}
 MainMenu->SetIsFocusable(true);
 MainMenu->SetVisibility(ESlateVisibility::Visible);
 auto* SlotUI=Layer->AddChildToOverlay(MainMenu);
 SlotUI->SetHorizontalAlignment(HAlign_Fill);
 SlotUI->SetVerticalAlignment(VAlign_Fill);
 SetVisibility(ESlateVisibility::SelfHitTestInvisible);
 return true;
}
void UVTWorkshopRoot::HandleNewGameRequested(){
 if(auto* PC=Cast<AVTWorkshopController>(GetOwningPlayer()))PC->RequestNewGame();
}
void AVTWorkshopController::RequestNewGame(){
 if(RootWidget&&RootWidget->MainMenu)RootWidget->MainMenu->StartIntro();
}
void UVTWorkshopRoot::CloseOpening(){
 if(!MainMenu)return;
 MainMenu->OnNewGameRequested.RemoveDynamic(this,&UVTWorkshopRoot::HandleNewGameRequested);
 MainMenu->Shutdown();
 MainMenu->RemoveFromParent();
 MainMenu=nullptr;
 SetVisibility(ESlateVisibility::HitTestInvisible);
}
void AVTWorkshopController::BeginPlay(){
 Super::BeginPlay();
 if(!IsLocalController())return;
 WatchAthanorEscape();
 SetShowMouseCursor(true);
 SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
 auto* Sub=ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
 auto* Binding=Cast<UEnhancedInputComponent>(InputComponent);
 if(!ensure(Sub&&Binding&&InputMapping&&RootWidgetClass))return;
 Sub->AddMappingContext(InputMapping,0);
 // Route actions by name so a remapped key still performs the same command.
 static const TMap<FName,FKey> Commands={
  {TEXT("IA_VT_Interact"),EKeys::LeftMouseButton},
  {TEXT("IA_VT_Back"),EKeys::Escape},
  {TEXT("IA_VT_OpenBook"),EKeys::N},
  {TEXT("IA_VT_ResetItems"),EKeys::R},
  {TEXT("IA_VT_ToggleLowView"),EKeys::C},
  {TEXT("IA_VT_CloseInspection"),EKeys::RightMouseButton},
  {TEXT("IA_VT_Return"),EKeys::BackSpace},
  {TEXT("IA_VT_Left"),EKeys::Left},
  {TEXT("IA_VT_Right"),EKeys::Right},
  {TEXT("IA_VT_Up"),EKeys::Up},
  {TEXT("IA_VT_Down"),EKeys::Down},
 };
 TSet<const UInputAction*> Bound;
 for(const auto& Mapping:InputMapping->GetMappings()){
  const UInputAction* Action=Mapping.Action;
  if(!Action||Bound.Contains(Action))continue;
  const FKey* Key=Commands.Find(Action->GetFName());
  if(!Key)continue;
  Bound.Add(Action);
  Binding->BindAction(Action,ETriggerEvent::Started,this,&AVTWorkshopController::StartKey,*Key);
  Binding->BindAction(Action,ETriggerEvent::Completed,this,&AVTWorkshopController::EndKey,*Key);
  Binding->BindAction(Action,ETriggerEvent::Canceled,this,&AVTWorkshopController::EndKey,*Key);
 }
 RootWidget=CreateWidget<UVTWorkshopRoot>(this,RootWidgetClass);
 if(!ensure(RootWidget))return;
 bUiBlocksWorldInput=RootWidget->InitializeRoot(MainMenuClass);
 RootWidget->LoadJournal();
 RootWidget->AddToViewport();
 if(auto* Menu=RootWidget->MainMenu.Get()){
  SetInputMode(FInputModeGameAndUI().SetWidgetToFocus(Menu->TakeWidget()).SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
  Menu->SetUserFocus(this);
 }
 UE_LOG(LogTemp,Display,TEXT("VT_Workshop: %d actions, root %s"),Bound.Num(),*GetNameSafe(RootWidget));
}
void AVTWorkshopController::EndPlay(const EEndPlayReason::Type Reason){
 if(auto* Audio=VTSound(this))Audio->SetDialogue(false);
 if(AthanorEscape&&FSlateApplication::IsInitialized())FSlateApplication::Get().UnregisterInputPreProcessor(AthanorEscape);
 AthanorEscape.Reset();
 if(InputMapping&&GetLocalPlayer())
  if(auto* Sub=ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
   Sub->RemoveMappingContext(InputMapping);
 if(RootWidget){
  RootWidget->CloseOpening();
  RootWidget->CloseEnding();
  RootWidget->CloseVision();
  RootWidget->RemoveFromParent();
  RootWidget=nullptr;
 }
 Super::EndPlay(Reason);
}
void AVTWorkshopController::ResetItems(){
 if(bUiBlocksWorldInput)return;
 if(auto* Eye=Cast<ALavkaEye>(GetPawn()))Eye->ResetItems();
}
void AVTWorkshopController::ReturnToTitle(){
 if(auto* Audio=VTSound(this))Audio->SetDialogue(false);
 Down.Reset();Starts.Reset();Ends.Reset();
 if(!RootWidget||RootWidget->MainMenu)return;
 RootWidget->CloseEnding();
 bUiBlocksWorldInput=RootWidget->InitializeRoot(MainMenuClass);
 if(auto* Menu=RootWidget->MainMenu.Get()){
  SetInputMode(FInputModeGameAndUI().SetWidgetToFocus(Menu->TakeWidget()).SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
  Menu->SetUserFocus(this);
 }
}
void AVTWorkshopController::PlayerTick(float Dt){
 Super::PlayerTick(Dt);
 if(RootWidget&&RootWidget->MainMenu){
#if WITH_EDITOR
  // Isolated UI preview on the empty Entry map. Never alter an existing visit.
  if(GetWorld()->GetMapName()==TEXT("Entry")&&FParse::Param(FCommandLine::Get(),TEXT("VTPreviewTreatment"))){
   auto* PreviewEye=Cast<ALavkaEye>(GetPawn());
   auto* PreviewSession=GetRunSession();
   if(PreviewEye&&PreviewSession&&PreviewEye->PreviewTreatment(PreviewSession)){
    RootWidget->CloseOpening();
    RootWidget->RefreshGrace(PreviewSession->GetGrace());
    UE_LOG(LogTemp,Display,TEXT("VT_TREATMENT_PREVIEW_READY"));
   }
   return;
  }
#endif
  if(RootWidget->MainMenu->Advance()){
   RootWidget->CloseOpening();
   if(auto* Session=GetRunSession()){
    RootWidget->Journal=FVTJournal{};
    Session->CreateNewRun();
    Session->OnGraceChanged.AddUniqueDynamic(RootWidget.Get(),&UVTWorkshopRoot::RefreshGrace);
    RootWidget->RefreshGrace(Session->GetGrace());
    RootWidget->ShowVision(Session->PendingVision());
   }
   SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
   Down.Reset();
   bUiBlocksWorldInput=true;
  }
  Starts.Reset();Ends.Reset();
  return;
 }
 auto* Session=GetRunSession();
 if(RootWidget&&Session&&Session->GetEnding()!=EVTEnding::None){
  if(RootWidget->ActiveEnding==EVTEnding::None){
   bUiBlocksWorldInput=true;
   Down.Reset();
   if(auto* Eye=Cast<ALavkaEye>(GetPawn()))Eye->StopReception();
   RootWidget->CloseVision();
   RootWidget->ShowEnding(Session->GetEnding());
  }else RootWidget->TickEnding(this,Dt);
  Starts.Reset();Ends.Reset();
  return;
 }
 if(RootWidget&&Session&&(Session->InOfferings()||Session->IsDreaming())){
  if(auto* Eye=Cast<ALavkaEye>(GetPawn());Eye&&RootWidget->Journal.Tick(*this,*Eye,*Session)){
   Down.Reset();Starts.Reset();Ends.Reset();return;
  }
 }
 if(RootWidget&&Session&&Session->InOfferings()){
  RootWidget->UpdateOfferings(this);
  Down.Reset();Starts.Reset();Ends.Reset();
  return;
 }
 if(RootWidget&&Session&&Session->IsDreaming()){
  if(RootWidget->UpdateVision(this))WakeUp();
  Starts.Reset();Ends.Reset();
  return;
 }
 if(auto* Eye=Cast<ALavkaEye>(GetPawn())){
  if(Eye->AskingVine()){
   Eye->UpdateVine(this);
   Starts.Reset();Ends.Reset();return;
  }
  // Stop on press. The release still selects a reply, without silencing its new clip.
  if(Eye->InDialogue()&&(Pressed(EKeys::LeftMouseButton)||WasInputKeyJustPressed(EKeys::LeftMouseButton)||WasInputKeyJustPressed(EKeys::RightMouseButton))){
   if(auto* Audio=VTSound(this))Audio->StopSpeech();
  }
  if(Session&&RootWidget&&RootWidget->Journal.Tick(*this,*Eye,*Session)){
   if(auto* Audio=VTSound(this))Audio->SetDialogue(Eye->InDialogue()&&!RootWidget->Journal.Open);
   Starts.Reset();Ends.Reset();return;
  }
  if(Eye->AtTable())Eye->AthanorTick(this,Dt);
  else if(!bUiBlocksWorldInput&&!Eye->ReceptionTick(this,Dt))Eye->ProcessControls(this,Dt);
  else Eye->CancelPointer();
 }
 Starts.Reset();Ends.Reset();
}
namespace {
struct FWorkshopInput {
 APlayerController* PC;
 AVTWorkshopController* VT;
 explicit FWorkshopInput(APlayerController* Owner):PC(Owner),VT(Cast<AVTWorkshopController>(Owner)){}
 bool Press(FKey Key)const{return VT?VT->Pressed(Key):PC->WasInputKeyJustPressed(Key);}
 bool Release(FKey Key)const{return VT?VT->Released(Key):PC->WasInputKeyJustReleased(Key);}
 bool Held(FKey Key)const{return VT?VT->Held(Key):PC->IsInputKeyDown(Key);}
};
}
namespace {
struct FVineLayout {
 FVector2f Center;
 float S;
 FVineLayout(float W,float H):Center(W*.5f,H*.5f),S(FMath::Min(W/1600.f,H/900.f)){}
 static FVector2f Button(int32 I){return {120.f*I-60.f,82.f};}
 int32 Hit(FVector2D P)const{
  if(S<=0)return INDEX_NONE;
  const FVector2f Local=(FVector2f(P)-Center)/S;
  for(int32 I=0;I<2;++I)if((Local-Button(I)).SizeSquared()<=37*37)return I;
  return INDEX_NONE;
 }
 void Paint(const FGeometry& G,FSlateWindowElementList& List,int32& Layer,const FSlateBrush& Art,const UVTRunSession& Session,int32 Hot)const{
  const float Scale=G.GetLocalSize().X/(2*Center.X);
  auto Geo=[&](FVector2f Pos,FVector2f Size){
   return G.ToPaintGeometry(Size,FSlateLayoutTransform(Scale*S,(Center+(Pos-Size*.5f)*S)*Scale));
  };
  const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
  FSlateDrawElement::MakeBox(List,++Layer,G.ToPaintGeometry(),White,ESlateDrawEffect::None,FLinearColor(0,0,0,.52f));
  // Keep the four corners and both studs at their original aspect ratio.
  if(Art.GetResourceObject()){
   const float U[]={46,236,1936,2126},V[]={251,320,400,408,469};
   const float X[]={-320,-266,266,320},Y[]={-135,-108,-84,117,135};
   for(int32 Row=0;Row<4;++Row)for(int32 Col=0;Col<3;++Col){
    FSlateBrush Part=Art;
    Part.SetUVRegion(FBox2f({U[Col]/2172,V[Row]/724},{U[Col+1]/2172,V[Row+1]/724}));
    const FVector2f A(X[Col],Y[Row]),B(X[Col+1],Y[Row+1]);
    FSlateDrawElement::MakeBox(List,++Layer,Geo((A+B)*.5f,B-A),&Part);
   }
  }else FSlateDrawElement::MakeBox(List,++Layer,Geo({0,0},{640,270}),White,ESlateDrawEffect::None,FLinearColor(.006,.009,.016));
  const auto Copper=FLinearColor::FromSRGBColor(FColor(245,163,91));
  const auto Cream=FLinearColor::FromSRGBColor(FColor(255,235,201));
  static const auto Font=MakeShared<FCompositeFont>(NAME_None,FPaths::ProjectContentDir()/TEXT("VT/UI/Fonts/FF_VT_PTSerif_Regular.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
  auto Label=[&](float Y,const FString& Text,int32 Pt,FLinearColor Tint){
   const FSlateFontInfo Face(Font,Pt);
   const FVector2f Size(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text,Face));
   FSlateDrawElement::MakeText(List,++Layer,Geo({0,Y},Size),Text,Face,ESlateDrawEffect::None,Tint);
  };
  Label(-96,TEXT("Коснуться вьюнка?"),34,Cream);
  for(float Side:{-1.f,1.f})
   FSlateDrawElement::MakeBox(List,++Layer,Geo({Side*132,-58},{242,1}),White,ESlateDrawEffect::None,Copper);
  FSlateDrawElement::MakeLines(List,++Layer,Geo({0,-58},{12,12}),TArray<FVector2f>{{0,6},{6,0},{12,6},{6,12},{0,6}},ESlateDrawEffect::None,Copper,true,2);
  Label(-30,TEXT("Вьюнок снижает Благодать на 2."),22,Cream);
  Label(7,FString::Printf(TEXT("Осталось касаний на сегодня: %d"),Session.GroundUsesLeft()),19,Copper);
  VTConfirmButtons(List,Layer,Geo,Button,Hot);
 }
};

struct FWorkshopPaint {
 const FGeometry& Geometry;
 FSlateWindowElementList* List;
 int32 Layer;
 APlayerController* PlayerOwner;
 float SizeX,SizeY,Scale;
 AHUD* Legacy=nullptr;
 const FSlateBrush* HintBrush=nullptr;
 void Hint(const FString& Label,float X,float Y,float Alpha,bool AtPointer=false);
 FSlateFontInfo SlateFont=FCoreStyle::GetDefaultFontStyle("Regular",14);
 void GetTextSize(const FString& Label,float& W,float& H,UFont*,float S){
  if(Legacy){Legacy->GetTextSize(Label,W,H,GEngine->GetMediumFont(),S);return;}
  const auto T=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Label,SlateFont);
  W=T.X*S;H=T.Y*S;
 }
 void DrawRect(FLinearColor Color,float X,float Y,float W,float H){
  if(Legacy){Legacy->DrawRect(Color,X,Y,W,H);return;}
  FSlateDrawElement::MakeBox(*List,++Layer,Geometry.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(Scale,FVector2f(X*Scale,Y*Scale))),FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Color);
 }
 void DrawText(const FString& Label,FLinearColor Color,float X,float Y,UFont*,float S){
  if(Legacy){Legacy->DrawText(Label,Color,X,Y,GEngine->GetMediumFont(),S);return;}
  FSlateDrawElement::MakeText(*List,++Layer,Geometry.ToPaintGeometry(FVector2f(SizeX,SizeY),FSlateLayoutTransform(Scale*S,FVector2f(X*Scale,Y*Scale))),Label,SlateFont,ESlateDrawEffect::None,Color);
 }
 void DrawPoster(ALavkaEye* Eye);
 void DrawInspect(ALavkaEye* Eye);
 void DrawReception(ALavkaEye* Eye);
 void Draw(ALavkaEye* Eye);
};
}
int32 UVTWorkshopRoot::NativePaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& C,FSlateWindowElementList& List,int32 Layer,const FWidgetStyle& Style,bool Enabled)const{
 Layer=Super::NativePaint(Args,G,C,List,Layer,Style,Enabled);
 auto* Owner=GetOwningPlayer();
 auto* Eye=Cast<ALavkaEye>(GetOwningPlayerPawn());
 if(MainMenu||!Eye||!Owner)return Layer;
 if(ActiveEnding!=EVTEnding::None)return PaintEnding(G,List,Layer);
 if(auto* PC=Cast<AVTWorkshopController>(Owner))
  if(auto* Session=PC->GetRunSession();Session&&Session->GetEnding()!=EVTEnding::None)return Layer;
 if(auto* PC=Cast<AVTWorkshopController>(Owner))
  if(auto* Session=PC->GetRunSession()){
   if(Session->InOfferings())return PaintJournal(G,List,PaintOfferings(G,List,Layer,*Session),*Session);
   if(Session->IsDreaming())return PaintJournal(G,List,PaintVision(G,List,Layer),*Session);
  }
 int X,Y;Owner->GetViewportSize(X,Y);
 if(X<32||Y<32)return Layer;
 FWorkshopPaint Painter{G,&List,Layer,Owner,float(X),float(Y),float(G.GetLocalSize().X/X)};
 Painter.HintBrush=&HintArt;
 if(Eye->Poster.GetResourceObject()){Painter.DrawPoster(Eye);return Painter.Layer;}
 if(Eye->AtTable())Painter.Layer=PaintAthanor(G,List,Painter.Layer,Eye);
 else{
  Painter.Draw(Eye);
  Painter.DrawReception(Eye);
 }
 // Keep the eye on screen during inspection and when a visitor is waiting.
 if((!Eye->InDialogue()||Eye->IsGuestDialogue())&&GraceBrush.GetResourceObject()){
  const FAthanorFrame Table(X,Y);
  const float Size=Eye->AtTable()?310.f*Table.Scale:GraceSize(X,Y);
  const float Scale=Painter.Scale;
  const FVector2f Center=Eye->AtTable()?Table.Origin+FVector2f(1757,152)*Table.Scale:
   FVector2f(X-Size*136.f/256.f,Size*121.f/256.f);
  auto Draw=[&](const FSlateBrush& Brush,FVector2f Pos,float Width,FLinearColor Tint){
   if(Tint.A<=0||!Brush.GetResourceObject())return;
   const FVector2f Extent(Width,Width);
   FSlateDrawElement::MakeBox(List,++Painter.Layer,G.ToPaintGeometry(Extent,
    FSlateLayoutTransform(Scale,(Pos-Extent*.5f)*Scale)),&Brush,ESlateDrawEffect::None,Tint);
  };
  const float T=FMath::Clamp(float((GetWorld()->GetTimeSeconds()-GraceStart)/1.05),0.f,1.f);
  const float Blend=FMath::SmoothStep(.04f,GraceFalling?.24f:.59f,T);
  const float Pulse=GraceFalling?.075f*FMath::Square(FMath::Sin(PI*FMath::Min(1.f,T/.72f))):0.f;
  Draw(PreviousGrace,Center,Size*(1+Pulse),FLinearColor(1,1,1,1-Blend));
  Draw(GraceBrush,Center,Size*(1+Pulse),FLinearColor(1,1,1,Blend));
  if(T<1.f){
   const float Lift=1.f-FMath::Square(1.f-T);
   FLinearColor Tint=GraceFalling?FLinearColor(.11f,.48f,1.f):FLinearColor(.95f,.33f,.105f);
   Tint.A=.58f*FMath::Sin(PI*FMath::Sqrt(T));
   for(int i=0;i<18;++i){
    const float A=i*(2.f*PI/18)+T*.44f+.09f*FMath::Sin(i*3.f+T*5.f);
    const float Radius=(GraceFalling?.22f+.33f*Lift:.12f+.25f*Lift)+.045f*FMath::Sin(i*2.3f);
    const FVector2f Drift(FMath::Cos(A)*Radius,FMath::Sin(A)*Radius-.045f-T*.065f);
    Draw(GraceMist,Center+Drift*Size,Size*(.24f+.23f*T+.055f*FMath::Cos(i*4.f)),Tint);
   }
  }
 }
 if(Eye->InTreatment()&&!Eye->TablePan.Busy())PaintTreatmentHelp(G,List,Painter.Layer,*Eye);
 if(auto* Controller=Cast<AVTWorkshopController>(Owner))
  if(auto* Session=Controller->GetRunSession()){
   Layer=PaintJournal(G,List,Painter.Layer,*Session);
   if(Eye->AskingVine())FVineLayout(X,Y).Paint(G,List,Layer,HintArt,*Session,Eye->VineHot);
   return Layer;
  }
 return Painter.Layer;
}

IMPLEMENT_MODULE(FDefaultModuleImpl,LavkaView)
ALavkaMode::ALavkaMode(){
 DefaultPawnClass=ALavkaEye::StaticClass();
 HUDClass=ALavkaHUD::StaticClass();
}
ALavkaBarrier::ALavkaBarrier(){
 auto* Box=CreateDefaultSubobject<UBoxComponent>(TEXT("Barrier"));
 SetRootComponent(Box);
 Box->InitBoxExtent(FVector(50));
 Box->SetMobility(EComponentMobility::Static);
 Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 Box->SetCollisionResponseToAllChannels(ECR_Ignore);
 Box->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
 Box->SetGenerateOverlapEvents(false);
 Box->SetCanEverAffectNavigation(false);
}
ALavkaEye::ALavkaEye(){
 auto* Body=CreateDefaultSubobject<USphereComponent>(TEXT("Eye"));
 SetRootComponent(Body);
 Body->InitSphereRadius(6);
 Body->SetCollisionProfileName(TEXT("Pawn"));
 Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 Body->SetGenerateOverlapEvents(false);
 Body->SetCanEverAffectNavigation(false);
 PrimaryActorTick.bCanEverTick=true;
}
namespace {

FString DisplayName(const AActor* Item){
 for(const FName& Tag:Item->Tags){
  FString S=Tag.ToString();
  if(S.RemoveFromStart(TEXT("LV_Name_")))return S;
 }
 return TEXT("Предмет");
}
struct FInspectLayout {
 float S,Left,Top,W,H;
 FInspectLayout(int X,int Y){
  S=FMath::Min(X/1600.f,Y/900.f);
  W=168*S; H=46*S; Left=28*S;Top=Y-72*S;
 }
 bool Back(FVector2D P)const{
  return P.X>=Left&&P.X<=Left+W&&P.Y>=Top&&P.Y<=Top+H;
 }
};
}
void ALavkaEye::Inspect(AStaticMeshActor* Item){
 if(!Item||IsInspecting())return;
 auto* Source=Item->GetStaticMeshComponent();
 if(!Source||!Source->GetStaticMesh())return;
 UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(this);
 C->SetMobility(EComponentMobility::Movable);
 C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 C->SetGenerateOverlapEvents(false);
 C->SetCanEverAffectNavigation(false);
 C->SetCastShadow(false);
 C->SetStaticMesh(Source->GetStaticMesh());
 for(int i=0;i<Source->GetNumMaterials();++i)C->SetMaterial(i,Source->GetMaterial(i));
 const auto Box=Source->GetStaticMesh()->GetBoundingBox();
 const FVector Extent=Box.GetExtent()*Source->GetComponentScale().GetAbs();
 const float Radius=FMath::Max(1.,Extent.Size());
 ModelScale=Source->GetComponentScale()/Radius;
 ModelPivot=Box.GetCenter();
 const float Tilt=Extent.Z<Extent.GetMax()*.42 ? 58.f:18.f;
 ModelRot=FRotator(Tilt,0,0).Quaternion()*FRotator(0,Item->ActorHasTag("LV_Reverse")?180:0,0).Quaternion()*Source->GetComponentQuat();
 InspectTitle=DisplayName(Item);
 Display=C;Zoom=1;Reveal=0;Moving=Returning=false;
 CancelPointer();
 Offset=FVector2D::ZeroVector;
 HeldSource=Source;
 SourceWasHidden=Source->bHiddenInGame;
 Source->SetHiddenInGame(true);
 InspectLight=NewObject<UPointLightComponent>(this);
 InspectLight->SetMobility(EComponentMobility::Movable);
 InspectLight->SetCastShadows(false);
 InspectLight->bUseInverseSquaredFalloff=false;
 InspectLight->SetLightFalloffExponent(2.f);
 InspectLight->SetAttenuationRadius(43.f);
 InspectLight->SetLightColor(FLinearColor(1.f,.78f,.56f));
 InspectLight->SetIntensity(0.f);
 InspectLight->RegisterComponent();
 PlaceModel();
 C->RegisterComponent();
 InspectSoundIndex=VTPropAudio::Find(Item);
 VTPropAudio::Prop(this,InspectSoundIndex,false);
}
void ALavkaEye::PlaceModel(){
 auto* Source=HeldSource.Get();
 if(!Display||!Source)return;
 int W=0,H=0;
 if(auto* PC=Cast<APlayerController>(GetController()))PC->GetViewportSize(W,H);
 const float Aspect=(W>0&&H>0)?float(W)/H:16.f/9.f;
 // Use the workshop lens for every aspect ratio, including crouched views.
 const float Depth=32.f;
 const float HalfH=Depth*FMath::Tan(.5f*FMath::DegreesToRadians(Lens(Aspect)));
 const float HalfW=HalfH*Aspect;
 const float Radius=FMath::Min(HalfW,HalfH)*.54f*Zoom;
 const double MaxX=FMath::Max(0.f,HalfW*.96f-Radius);
 const double MaxY=FMath::Max(0.f,HalfH*.82f-Radius);
 Offset.X=FMath::Clamp(Offset.X,-MaxX/HalfW,MaxX/HalfW);
 Offset.Y=FMath::Clamp(Offset.Y,-MaxY/HalfH,MaxY/HalfH);
 const FQuat View=Look.Quaternion();
 const FVector End=GetActorLocation()+View.RotateVector(FVector(Depth,Offset.X*HalfW,-Offset.Y*HalfH));
 const FTransform Start=Source->GetComponentTransform();
 const float T=FMath::SmoothStep(0.f,1.f,Reveal);
 const FQuat Rotation=FQuat::Slerp(Start.GetRotation(),View*ModelRot,T);
 const FVector Scale=FMath::Lerp(Start.GetScale3D(),ModelScale*Radius,T);
 FVector Center=FMath::Lerp(Start.TransformPosition(ModelPivot),End,T);
 Center.Z+=4*T*(1-T)*6;
 if(InspectLight){
  InspectLight->SetWorldLocation(End+View.RotateVector(FVector(-19,-11,13)));
  InspectLight->SetIntensity(4.f*T);
 }
 Display->SetWorldTransform(FTransform(Rotation,Center-Rotation.RotateVector(ModelPivot*Scale),Scale));
}
void ALavkaEye::ReturnItem(){
 if(Poster.GetResourceObject()){CloseInspection();return;}
 if(!Display||Returning)return;
 Returning=true;
 Moving=RotateHeld=BackHeld=false;
}
void ALavkaEye::CloseInspection(){
 if(Poster.GetResourceObject())VTPlay(this,EVTSound::PaperRoll);
 Poster.SetResourceObject(nullptr);PosterOffset=0;LongPoster=false;
 if(Display)VTPropAudio::Prop(this,InspectSoundIndex,true);
 InspectSoundIndex=INDEX_NONE;
 if(auto* Source=HeldSource.Get())Source->SetHiddenInGame(SourceWasHidden);
 HeldSource.Reset();
 if(InspectLight){InspectLight->DestroyComponent();InspectLight=nullptr;}
 if(Display){Display->DestroyComponent();Display=nullptr;}
 InspectTitle.Reset();Prompt.Reset();
 Moving=Returning=Pending=Drag=RotateHeld=BackHeld=false;
 PressTarget.Reset();
}
void ALavkaEye::Spin(float Dx,float Dy){
 ModelRot=(FQuat(FVector::UpVector,-Dx)*FQuat(FVector::RightVector,-Dy)*ModelRot).GetNormalized();
 PlaceModel();
}
void ALavkaEye::InspectPointer(FVector2D P,bool Press,bool Release){
 if(Returning)return;
 auto* PC=Cast<APlayerController>(GetController());
 if(!PC)return;
 int X=0,Y=0;PC->GetViewportSize(X,Y);
 const bool Back=FInspectLayout(X,Y).Back(P);
 if(Press){
  BackHeld=Back;
  Moving=!Back&&(PC->IsInputKeyDown(EKeys::LeftShift)||PC->IsInputKeyDown(EKeys::RightShift));
  RotateHeld=!Back&&!Moving;Previous=P;
 }
 if(Moving&&X>0&&Y>0){
  Offset+=FVector2D((P.X-Previous.X)*2/X,(P.Y-Previous.Y)*2/Y);
  PlaceModel();
 }
 if(RotateHeld&&Y>0){
  const FVector2D D=(P-Previous)*(4.7/Y);
  Spin(D.X,D.Y);
 }
 if(Release){
  const bool Exit=BackHeld&&Back;
  Moving=BackHeld=RotateHeld=false;
  if(Exit)ReturnItem();
 }
 Previous=P;
}
static void PosterInput(ALavkaEye& Eye,bool& Held,int W,int H,FVector2D P,bool Press,bool Release,float Pages){
 if(W<32||H<32)return;
 const FVTPosterView V(W,H,Eye.LongPoster);
 if(Press)Held=V.Hit(P);
 if(Release){
  const bool Close=Held&&V.Hit(P);
  Held=false;
  if(Close){Eye.CloseInspection();return;}
 }
 if(Eye.LongPoster)Eye.PosterOffset=V.Scroll(Eye.PosterOffset,Pages);
}
void ALavkaEye::PosterTick(APlayerController* PC,float Dt){
 FWorkshopInput Input(PC);
 if(Input.Press(EKeys::RightMouseButton)||Input.Press(EKeys::BackSpace)||Input.Press(EKeys::Escape)){CloseInspection();return;}
 int W,H;PC->GetViewportSize(W,H);
 FVector2D P;
 if(!PC->GetMousePosition(P.X,P.Y)){BackHeld=false;P=FVector2D(-1,-1);}
 float Wheel=PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
 if(Wheel==0)Wheel=float(PC->WasInputKeyJustPressed(EKeys::MouseScrollUp))-float(PC->WasInputKeyJustPressed(EKeys::MouseScrollDown));
 const float Keys=float(Input.Held(EKeys::Down))-float(Input.Held(EKeys::Up));
 PosterInput(*this,BackHeld,W,H,P,Input.Press(EKeys::LeftMouseButton),Input.Release(EKeys::LeftMouseButton),Keys*Dt-.19f*Wheel);
}

void ALavkaEye::InspectTick(APlayerController* PC,float Dt){
 FWorkshopInput Input(PC);
 if(Input.Press(EKeys::Escape)||Input.Press(EKeys::RightMouseButton)||Input.Press(EKeys::BackSpace)){
  ReturnItem();
 }
 if(Returning)return;

 const float Wheel=PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
 if(Wheel!=0){Zoom=FMath::Clamp(Zoom+Wheel*.10f,.65f,1.65f);PlaceModel();}
 auto Axis=[&Input](FKey Plus,FKey Minus){return float(Input.Held(Plus))-float(Input.Held(Minus));};
 float Speed=FMath::Min(.08f,Dt)*1.8f;
 float H=Axis(EKeys::Right,EKeys::Left),V=Axis(EKeys::Down,EKeys::Up);
 if(H||V)Spin(H*Speed,V*Speed);
 FVector2D P;
 if(PC->GetMousePosition(P.X,P.Y)){
  bool Release=Input.Release(EKeys::LeftMouseButton);
  if(!Release&&!Input.Held(EKeys::LeftMouseButton))Moving=RotateHeld=BackHeld=false;
  InspectPointer(P,Input.Press(EKeys::LeftMouseButton),Release);
 }else Moving=RotateHeld=BackHeld=false;
}
void ALavkaEye::EndPlay(const EEndPlayReason::Type Reason){
 if(auto* Source=HeldSource.Get())Source->SetHiddenInGame(SourceWasHidden);
 Super::EndPlay(Reason);
}
void ALavkaEye::BeginPlay(){
 Super::BeginPlay();
 Station=GetActorTransform();
 for(TActorIterator<ACameraActor> C(GetWorld());C;++C){
  if(C->ActorHasTag("LavkaView1")){Station=C->GetActorTransform();break;}
 }
 PropGlow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/VT/Art/Characters/M_VT_PropGlow.M_VT_PropGlow"));
 SetupActions();
 SelectView(0);
 if(auto* PC=Cast<APlayerController>(GetController())){
  if(!Cast<AVTWorkshopController>(PC)){
  PC->SetShowMouseCursor(true);
  PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
  }
  PC->SetViewTarget(this);
 }
}
void ALavkaEye::SelectView(int32 Index){
 if(AtTable())return;
 if(Index!=0||IsInspecting())return;
 Low=false;
 Look=Station.Rotator();
 SetActorLocation(Station.GetLocation(),false,nullptr,ETeleportType::TeleportPhysics);
 TurnView(0,0);
 Pending=Drag=false;PressTarget.Reset();Prompt.Reset();
}
float ALavkaEye::Lens(float Aspect)const{
 const float Spread=.38f;
 return FMath::Clamp(2.f*FMath::RadiansToDegrees(FMath::Atan(Spread/Aspect)),59.f,90.f);
}
void ALavkaEye::CalcCamera(float DeltaTime,FMinimalViewInfo& Out){
 int32 X=0,Y=0;
 if(auto* PC=Cast<APlayerController>(GetController()))PC->GetViewportSize(X,Y);
 const float Aspect=(X>0&&Y>0)?float(X)/Y:16.f/9.f;
 Out.Location=GetActorLocation();Out.Rotation=Look;
 Out.FOV=2.f*FMath::RadiansToDegrees(FMath::Atan(Aspect*FMath::Tan(.5f*FMath::DegreesToRadians(Lens(Aspect)))));
 Out.DesiredFOV=Out.FOV;Out.AspectRatio=Aspect;Out.bConstrainAspectRatio=false;
 Out.AspectRatioAxisConstraint=AspectRatio_MaintainXFOV;
 Out.PerspectiveNearClipPlane=2.f;
}
void ALavkaEye::TurnView(float Horizontal,float Vertical){
 if(AtTable())return;
 Look.Yaw=FRotator::NormalizeAxis(Look.Yaw+Horizontal);
 Look.Pitch=FMath::Clamp(Look.Pitch+Vertical,-84.797753,84.797753);
 SetActorRotation(Look);
 if(auto* PC=Cast<APlayerController>(GetController()))PC->SetControlRotation(Look);
}
void ALavkaEye::Navigate(float Forward,float Right,float Seconds){
 // Retained for old Blueprint references. The workshop has one fixed station.
}
void ALavkaEye::ToggleCrouch(){
 if(AtTable())return;
 if(IsInspecting()||InDialogue()||Change!=EChange::None)return;
 Low=!Low;
 FVector Position=Station.GetLocation();
 if(Low)Position.Z=45.;
 SetActorLocation(Position,false);
}
void ALavkaEye::Highlight(AActor* Target,bool Guest){
 if(GuestHighlighted!=Guest){
  GuestHighlighted=Guest;
  if(WindowMaterial)WindowMaterial->SetScalarParameterValue("GuestHover",Guest?1.f:0.f);
 }
 auto* Actor=Cast<AStaticMeshActor>(Target);
 auto* Next=Actor?Actor->GetStaticMeshComponent():nullptr;
 if(Highlighted.Get()==Next)return;
 if(auto* Old=Highlighted.Get()){
  if(Old->GetOwner()->ActorHasTag("LV_Poster"))
   Old->SetVectorParameterValueOnMaterials("PosterTint",FVector(1,1,1));
  for(const auto& Slot:SavedOverlays)Old->SetOverlayMaterial(Slot.Value.Get(),true,Slot.Key);
 }
 Highlighted.Reset();SavedOverlays.Reset();
 if(!Next)return;
 // Tint only the visible parchment, preserving the alpha cutout and room shadows.
 if(Actor->ActorHasTag("LV_Poster")){
  Next->SetVectorParameterValueOnMaterials("PosterTint",FVector(2.35,1.42,.84));
  Highlighted=Next;
  return;
 }
 if(!PropGlow)return;
 // Transparent geometry includes shadow cards and glass. Keep their alpha intact.
 for(int32 I=0;I<Next->GetNumMaterials();++I){
  auto* Material=Next->GetMaterial(I);
  if(!Material||Material->GetBlendMode()!=BLEND_Opaque)continue;
  SavedOverlays.Add(I,Next->GetOverlayMaterial(true,I));
  Next->SetOverlayMaterial(PropGlow,true,I);
 }
 Highlighted=Next;
}
void ALavkaEye::SetupActions(){
 for(TActorIterator<AStaticMeshActor> It(GetWorld());It;++It){
  auto* A=*It;
  for(FName Kind:{FName("LV_Vine"),FName("LV_Ring"),FName("LV_Drawer"),FName("LV_Shutter"),FName("LV_Inspect"),FName("LV_Poster")}){
   if(!A->ActorHasTag(Kind))continue;
   FAction State;

   State.Rest=A->GetActorTransform();State.Kind=Kind;
   State.Herb=A->ActorHasTag("LV_Herb");
   State.InitiallyOpen=A->ActorHasTag("LV_Open");
   Actions.Add(A,State);break;
  }
  // Other movable props participate in reset without becoming click targets.
  if(!Actions.Contains(A)&&!A->GetAttachParentActor()&&
     A->GetStaticMeshComponent()->Mobility==EComponentMobility::Movable)
   LooseItems.Add(A,A->GetActorTransform());
 }
}
void ALavkaEye::ResetItems(){
 CancelVine();
 if(AtTable())return;
 Highlight(nullptr);
 CloseInspection();
 auto Restore=[](AActor* A,const FTransform& Rest){
  auto* Mesh=CastChecked<AStaticMeshActor>(A)->GetStaticMeshComponent();
  if(Mesh->IsSimulatingPhysics()){
   Mesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
   Mesh->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
  }
  if(Mesh->Mobility==EComponentMobility::Movable&&!Rest.Equals(A->GetActorTransform()))
   A->SetActorTransform(Rest,false,nullptr,ETeleportType::TeleportPhysics);
 };
 for(auto& Pair:Actions){
  auto* A=Pair.Key.Get();
  if(!A)continue;
  auto& S=Pair.Value;
  if(S.Kind=="LV_Vine"&&S.Elapsed>=0)
   CastChecked<AStaticMeshActor>(A)->GetStaticMeshComponent()->SetScalarParameterValueOnMaterials("TouchPhase",1.f);
  S.Elapsed=-1.f;
  S.Moved=false;
  Restore(A,S.Rest);
 }
 for(const auto& Pair:LooseItems)
  if(auto* A=Pair.Key.Get())Restore(A,Pair.Value);
}
// Fixed station: explicit focus points let the player choose an obscured prop
// without making shelves or other scenery transparent to a normal click.
void ALavkaEye::UpdateReach(APlayerController* PC){
 Reach.Reset();
 int W=0,H=0;PC->GetViewportSize(W,H);
 if(W<64||H<64||IsInspecting()||AskingVine()||AtTable()||InDialogue()||ChangingScene())return;
 ReachRadius=FMath::Clamp(FMath::Min(W/1440.f,H/810.f)*13.f,9.f,28.f);
 const float Margin=ReachRadius+2;
 const double Gap=2*Margin;
 const float EyeSize=GraceSize(W,H);
 for(auto& Pair:Actions){
  auto* Target=Pair.Key.Get();
  if(!Target||Target->IsHidden()||Pair.Value.Elapsed>=0)continue;
  if(Pair.Value.Kind=="LV_Vine"&&(!RunSession||!RunSession->CanGround()))continue;
  const FVector World=Target->GetComponentsBoundingBox(true).GetCenter();
  FVector2D Anchor;
  if(!PC->ProjectWorldLocationToScreen(World,Anchor,true))continue;
  auto Fits=[&](FVector2D P){
   return P.X>=Margin&&P.X<W-Margin&&P.Y>=Margin&&P.Y<H-Margin&&
    (P.X<W-EyeSize-Margin||P.Y>EyeSize+Margin);
  };
  if(!Fits(Anchor))continue;
  auto Free=[&](FVector2D P){
   if(!Fits(P))return false;
   for(const auto& Existing:Reach)if((Existing.Point-P).SizeSquared()<Gap*Gap)return false;
   return true;
  };
  FVector2D Point=Anchor;
  if(!Free(Point)){
   bool Found=false;
   for(int Ring=1;Ring<=6&&!Found;++Ring){
    for(int I=0;I<8*Ring;++I){
     const double Angle=I*(2*PI/(8*Ring));
     Point=Anchor+FVector2D(FMath::Cos(Angle),FMath::Sin(Angle))*((Gap+1)*Ring);
     if(Free(Point)){Found=true;break;}
    }
   }
   if(!Found)continue;
  }
  Reach.Add({Pair.Key,Anchor,Point});
 }
}
AActor* ALavkaEye::ReachAt(FVector2D P)const{
 for(const auto& Mark:Reach)
  if((Mark.Point-P).SizeSquared()<=ReachRadius*ReachRadius)return Mark.Target.Get();
 return nullptr;
}
AActor* ALavkaEye::PickAt(FVector2D Pixel){
 auto* PC=Cast<APlayerController>(GetController());
 FVector Start,Ray;
 if(IsInspecting()||!PC||Actions.IsEmpty()||!PC->DeprojectScreenPositionToWorld(Pixel.X,Pixel.Y,Start,Ray))return nullptr;
 FCollisionQueryParams Params(SCENE_QUERY_STAT(LavkaPick),true,this);
 FHitResult Hit;
 if(!GetWorld()->LineTraceSingleByChannel(Hit,Start,Start+Ray*1200,ECC_Visibility,Params))return nullptr;
 AActor* A=Hit.GetActor();
 if(!A)return nullptr;
 if(A->ActorHasTag("LV_Liner"))A=A->GetAttachParentActor();
 if(!A||!Actions.Contains(A))return nullptr;
 HitPoint=Hit.ImpactPoint;
 return A;
}
void ALavkaEye::PointerSample(FVector2D P,bool Pressed,bool Released){
 if(AskingVine()){VinePointer(P,Pressed,Released);return;}
 if(AtTable()){AthanorPointer(P,Pressed,Released);return;}
 if(Change!=EChange::None)return;
 if(InDialogue()){
  int32 W=0,H=0;
  if(auto* PC=Cast<APlayerController>(GetController()))PC->GetViewportSize(W,H);
  const FVTDialogueLayout Layout(W,H,IsGuestDialogue());
  if(SpeechMax>0 && (ScrollHeld || (Pressed && Layout.Track.IsInside(FVector2f(P))))){
   ReplyDown=INDEX_NONE;
   const float Thumb=Layout.Thumb(SpeechMax+Layout.VisibleLines);
   const float Travel=Layout.Track.GetSize().Y-Thumb;
   const float Local=P.Y-Layout.Track.Min.Y;
   if(Pressed){
    ScrollHeld=true;
    ScrollGrab=Local-Travel*SpeechTop/SpeechMax;
    if(ScrollGrab<0||ScrollGrab>Thumb)ScrollGrab=Thumb*.5f;
   }
   if(Travel>0)SpeechTop=FMath::Clamp(FMath::RoundToInt((Local-ScrollGrab)*SpeechMax/Travel),0,SpeechMax);
   if(Released)ScrollHeld=false;
   return;
  }
  int32 I=Layout.Hit(P);
  BackHovered=I==FVTDialogueLayout::BackIndex;
  if(I!=INDEX_NONE)Reply=I;
  if(Pressed)ReplyDown=I;
  if(Released){if(I!=INDEX_NONE&&I==ReplyDown)ReplyAt(I);ReplyDown=INDEX_NONE;}
  return;
 }
 if(IsInspecting()){InspectPointer(P,Pressed,Released);return;}
 auto* Mark=ReachAt(P);
 if(Pressed){
  Pending=true;Drag=false;DownAt=Previous=P;
  DoorDown=Mark?EDoor::None:DoorAt(P);
  GuestDown=!Mark&&GuestAt(P);
  PressTarget=GuestDown?nullptr:(Mark?Mark:PickAt(P));
 }
 if(Pending&&(P-DownAt).SizeSquared()>25.){
  auto* Target=PressTarget.Get();
  if(Target&&DoorDown==EDoor::None&&Target->ActorHasTag("LV_Inspect")){
   Inspect(Cast<AStaticMeshActor>(Target));
   if(Display){
    Moving=true;Previous=P;
    if(auto* PC=Cast<APlayerController>(GetController())){
     int W=0,H=0;PC->GetViewportSize(W,H);
     if(W>0&&H>0)Offset=FVector2D(2*P.X/W-1,2*P.Y/H-1);
    }
    InspectPointer(P,false,Released);return;
   }
  }
  Drag=true;Pending=false;Previous=DownAt;PressTarget.Reset();
 }
 Prompt.Reset();
 AActor* Hovered=nullptr;
 if(Drag){
  int X=0,Y=0;
  if(auto* PC=Cast<APlayerController>(GetController()))PC->GetViewportSize(X,Y);
  if(X>0&&Y>0){
   const float Speed=Lens(float(X)/Y)/Y;
   TurnView(-(P.X-Previous.X)*Speed,(P.Y-Previous.Y)*Speed);
  }
 }else{

  if(!Mark&&GuestAt(P)){
   Highlight(nullptr,true);
   DoorHover=EDoor::None;
   Prompt=FString(TEXT("Поговорить · "))+UTF8_TO_TCHAR(Visits().Current()->Name);
   if(Released&&Pending&&GuestDown)SetConversation(true);
   if(Released){Pending=false;PressTarget.Reset();}
   Previous=P;
   return;
  }
  DoorHover=Mark?EDoor::None:DoorAt(P);
  auto* A=Mark?Mark:PickAt(P);
  if(Mark)HitPoint=Mark->GetComponentsBoundingBox(true).GetCenter();
  if(DoorHover!=EDoor::None){
   if(DoorHover==EDoor::Rest)Prompt=TEXT("К отдыху");
   if(DoorHover==EDoor::Entry)Prompt=TEXT("Впустить");
   if(DoorHover==EDoor::Hatch){
    for(auto& Pair:Actions)if(Pair.Value.Kind=="LV_Shutter"&&Pair.Key.IsValid()){
     Hovered=Pair.Key.Get();
     Prompt=Pair.Value.Moved?TEXT("Закрыть заслонку"):TEXT("Открыть заслонку");
     if(Released&&Pending&&DoorDown==DoorHover)Trigger(Pair.Key.Get());
     break;
    }
   }else if(Released&&Pending&&DoorDown==DoorHover){
    BeginChange(DoorHover==EDoor::Rest?EChange::Rest:EChange::Invite);
   }
  }else if(A){
   const FAction& S=Actions.FindChecked(A);
   if(S.Elapsed<0){
    Hovered=A;
    if(S.Kind=="LV_Poster")Prompt=A->ActorHasTag("VT_Scroll")?TEXT("Прочитать · Преемство лавки"):TEXT("Осмотреть · Анатомия");
    else if(S.Kind=="LV_Inspect")Prompt=FString(TEXT("Осмотреть · "))+DisplayName(A);
    else if(S.Kind=="LV_Vine"){
     if(RunSession&&RunSession->CanGround())
      Prompt=FString::Printf(TEXT("Коснуться листьев · осталось %d"),RunSession->GroundUsesLeft());
    }
    else if(S.Kind=="LV_Ring")Prompt=TEXT("Постучать");
    else if(S.Kind=="LV_Shutter")Prompt=S.Moved?TEXT("Закрыть заслонку"):TEXT("Открыть заслонку");
    else Prompt=S.InitiallyOpen!=S.Moved?TEXT("Задвинуть ящик"):TEXT("Выдвинуть ящик");
    if(Released&&Pending&&PressTarget.Get()==A){Trigger(A);Prompt.Reset();}
   }
  }
 }
 Highlight(Prompt.IsEmpty()||IsInspecting()?nullptr:Hovered);
 if(Released){Pending=Drag=false;PressTarget.Reset();}
 Previous=P;
}
void ALavkaEye::Trigger(AActor* Target){
 auto& S=Actions.FindChecked(Target);
 if(S.Elapsed>=0)return;
 if(S.Kind=="LV_Poster"){
  const bool Scroll=Target->ActorHasTag("VT_Scroll");
  auto* Art=LoadObject<UTexture2D>(nullptr,Scroll?TEXT("/Game/VT/Art/Props/Posters/T_VT_Scroll.T_VT_Scroll"):TEXT("/Game/VT/Art/Props/Posters/T_VT_Anatomy.T_VT_Anatomy"));
  if(!Art)return;
  CancelPointer();Reach.Reset();BackHeld=false;
  Poster.SetResourceObject(Art);LongPoster=Scroll;PosterOffset=0;
  VTPlay(this,EVTSound::PaperUnroll);
  return;
 }
 if(S.Kind=="LV_Inspect"){Inspect(Cast<AStaticMeshActor>(Target));return;}
 if(S.Kind=="LV_Vine"){
  if(RunSession&&RunSession->CanGround()){
   CancelPointer();
   VineTarget=Target;
   VineHot=VineDown=INDEX_NONE;
  }
  return;
 }
 S.Elapsed=0;
 if(S.Kind=="LV_Drawer"||S.Kind=="LV_Shutter"){
  const bool Closing=S.Kind=="LV_Shutter"?S.Moved:(S.InitiallyOpen!=S.Moved);
  if(auto* Audio=VTSound(this))Audio->Cue(Closing?EVTSound::Close:EVTSound::Open,S.Herb?1.12f:1.f);
 }
}
void ALavkaEye::UpdateVine(AVTWorkshopController* PC){
 if(!RunSession||!RunSession->CanGround()||PC->Pressed(EKeys::Escape)||
    PC->Pressed(EKeys::RightMouseButton)||PC->Pressed(EKeys::BackSpace)){
  CancelVine();return;
 }
 FVector2D P;
 if(!PC->GetMousePosition(P.X,P.Y)){VineHot=VineDown=INDEX_NONE;return;}
 VinePointer(P,PC->Pressed(EKeys::LeftMouseButton),PC->Released(EKeys::LeftMouseButton));
}
void ALavkaEye::VinePointer(FVector2D P,bool Pressed,bool Released){
 int32 W=0,H=0;
 if(auto* PC=Cast<APlayerController>(GetController()))PC->GetViewportSize(W,H);
 VineHot=FVineLayout(W,H).Hit(P);
 if(Pressed)VineDown=VineHot;
 if(!Released)return;
 const int32 Down=VineDown;
 VineDown=INDEX_NONE;
 if(Down==INDEX_NONE||Down!=VineHot)return;
 auto* Target=VineTarget.Get();
 CancelVine();
 if(Down!=0||!Target||!RunSession)return;
 auto* Action=Actions.Find(Target);
 if(!Action||Action->Elapsed>=0||!RunSession->TryGround())return;
 Action->Elapsed=0;
 VTPlay(this,EVTSound::Vine);
 auto* C=CastChecked<AStaticMeshActor>(Target)->GetStaticMeshComponent();
 C->SetVectorParameterValueOnMaterials("TouchPoint",HitPoint);
 C->SetScalarParameterValueOnMaterials("TouchPhase",0.f);
}
void ALavkaEye::Animate(float Dt){
 for(auto& Pair:Actions){
  auto* A=Pair.Key.Get();FAction& S=Pair.Value;
  if(!A||S.Elapsed<0)continue;
  const bool Vine=S.Kind=="LV_Vine",Ring=S.Kind=="LV_Ring",Door=S.Kind=="LV_Shutter";
  const float Duration=Vine?1.32f:Ring?.78f:Door?.54f:S.Herb?.38f:.44f;
  const float Old=S.Elapsed;
  S.Elapsed+=Dt;
  const float T=FMath::Min(1.f,S.Elapsed/Duration);
  if(Vine){
   CastChecked<AStaticMeshActor>(A)->GetStaticMeshComponent()->SetScalarParameterValueOnMaterials("TouchPhase",T);
  }else if(Ring){
   float Angle=0;
   if(T<.4f)Angle=48*FMath::SmoothStep(0.f,.4f,T);
   else if(T<.7f)Angle=48*(1-FMath::Square((T-.4f)/.3f));
   else if(T<1)Angle=6*FMath::Abs(FMath::Sin((T-.7f)*2*PI/.3f))*(1-T)/.3f;
   A->SetActorRotation(FRotator(-Angle,0,0).Quaternion()*S.Rest.GetRotation());
   if(Old<Duration*.7f&&T>=.7f){
    for(TActorIterator<AAmbientSound> It(GetWorld());It;++It)
     if(It->ActorHasTag("LV_Knock"))It->GetAudioComponent()->Play();
   }
  }else{
   float U=FMath::SmoothStep(0.f,1.f,T);
   if(S.Moved)U=1-U;
   if(Door)A->SetActorRotation(FRotator(0,89*U,0).Quaternion()*S.Rest.GetRotation());
   else {
    FVector V=S.Herb?FVector(0,-10.5,0):FVector(-16.6,0,0);
    A->SetActorLocation(S.Rest.GetLocation()+V*(S.InitiallyOpen?-U:U));
   }
  }
  if(T>=1){S.Elapsed=-1;if(!Vine&&!Ring)S.Moved=!S.Moved;}
 }
}
void ALavkaEye::Tick(float Dt){
 Super::Tick(Dt);
 Animate(Dt);
 if(Display){
  Reveal=FMath::Clamp(Reveal+Dt*(Returning?-5.f:4.f),0.f,1.f);
  if(!HeldSource.IsValid()||(Returning&&Reveal<=0))CloseInspection();
  else PlaceModel();
 }
 auto* PC=Cast<APlayerController>(GetController());
 if(!PC||!PC->IsLocalController())return;
 if(!Cast<AVTWorkshopController>(PC))ProcessControls(PC,Dt);
}
void ALavkaEye::ProcessControls(APlayerController* PC,float Dt){
 if(AtTable())return;
 DoorHover=EDoor::None;
 FWorkshopInput Input(PC);
 if(Poster.GetResourceObject()){PosterTick(PC,Dt);return;}
 if(Input.Press(EKeys::R)){ResetItems();return;}
 if(IsInspecting()){InspectTick(PC,Dt);return;}
 if(Input.Press(EKeys::C))ToggleCrouch();
 if(PC->IsInputKeyDown(EKeys::SpaceBar))UpdateReach(PC);
 else Reach.Reset();
 auto Axis=[&Input](FKey Plus,FKey Minus){return float(Input.Held(Plus))-float(Input.Held(Minus));};
 float Ratio=FMath::RadiansToDegrees(1.23f)*FMath::Min(.05f,Dt);
 float YawDelta=Ratio*Axis(EKeys::Right,EKeys::Left),PitchDelta=Ratio*Axis(EKeys::Up,EKeys::Down);
 FVector2D P;
 if(PC->GetMousePosition(P.X,P.Y)){
  const bool Press=Input.Press(EKeys::LeftMouseButton);
  const bool Release=Input.Release(EKeys::LeftMouseButton);
  if(!Press&&!Release&&!Input.Held(EKeys::LeftMouseButton))Pending=Drag=false;
  PointerSample(P,Press,Release);
 }else CancelPointer();
 if(IsInspecting())return;
 if(YawDelta||PitchDelta)TurnView(YawDelta,PitchDelta);
}
void ALavkaHUD::DrawHUD(){
 Super::DrawHUD();
 auto* Eye=Cast<ALavkaEye>(GetOwningPawn());
 if(!Canvas||!Eye||Eye->AtTable())return;
 FWorkshopPaint Painter{FGeometry(),nullptr,0,PlayerOwner,float(Canvas->SizeX),float(Canvas->SizeY),1.f,this};
 Painter.Draw(Eye);
 Painter.DrawReception(Eye);
}
void FWorkshopPaint::DrawPoster(ALavkaEye* Eye){
 if(!List)return;
 const FVTPosterView V(SizeX,SizeY,Eye->LongPoster);
 auto Geo=[&](float X,float Y,float W,float H){
  return Geometry.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(Scale,FVector2f(X,Y)*Scale));
 };
 DrawRect(FLinearColor(.004f,.003f,.006f,.79f),0,0,SizeX,SizeY);
 FSlateBrush Page=Eye->Poster;
 const float Top=Eye->PosterOffset*(1-V.Fraction);
 Page.SetUVRegion(FBox2f({0,Top},{1,FMath::Min(1.f,Top+V.Fraction)}));
 FSlateDrawElement::MakeBox(*List,++Layer,Geo(V.X,V.Y,V.Width,V.Height),&Page);
 const float R=V.Radius;
 if(Eye->LongPoster){
  const float Left=V.X+V.Width+R,Start=V.Y+R*2.7f,Range=V.Height-R*3;
  DrawRect(FLinearColor(.24f,.105f,.04f),Left,Start,.12f*R,Range);
  DrawRect(FLinearColor(.92f,.47f,.17f),Left-.06f*R,Start+Range*(1-V.Fraction)*Eye->PosterOffset,.24f*R,Range*V.Fraction);
 }
 FVector2D Cursor;
 const bool Hot=PlayerOwner->GetMousePosition(Cursor.X,Cursor.Y)&&V.Hit(Cursor);
 FSlateRoundedBoxBrush Button(FLinearColor(Hot?.26f:.08f,.026f,.014f),R,FLinearColor(.86f,.42f,.13f),2.f);
 const auto Box=Geo(V.Close.X-R,V.Close.Y-R,2*R,2*R);
 FSlateDrawElement::MakeBox(*List,++Layer,Box,&Button,ESlateDrawEffect::None,Button.TintColor.GetSpecifiedColor());
 for(float S:{-1.f,1.f}){
  TArray<FVector2f> Line={{.61f*R,(1-.39f*S)*R},{1.39f*R,(1+.39f*S)*R}};
  FSlateDrawElement::MakeLines(*List,++Layer,Box,Line,ESlateDrawEffect::None,FLinearColor(1,.79f,.51f),true,R*.11f);
 }
}

void FWorkshopPaint::DrawInspect(ALavkaEye* Eye){
 if(!List)return;
 const FInspectLayout L(SizeX,SizeY);
 FVector2D P;
 const bool Hover=PlayerOwner->GetMousePosition(P.X,P.Y)&&L.Back(P);
 const auto Geo=Geometry.ToPaintGeometry(FVector2f(L.W,L.H),FSlateLayoutTransform(Scale,FVector2f(L.Left,L.Top)*Scale));
 FSlateDrawElement::MakeBox(*List,++Layer,Geo,&Eye->DialogueBack.Brush(Hover,false));
 Hint(Eye->InspectTitle,SizeX*.5f,48*L.S,1);
 Hint(SizeX<1170?TEXT("ЛКМ — вращать   ·   Shift + ЛКМ — двигать"):TEXT("ЛКМ — вращать   ·   Shift + ЛКМ — двигать   ·   Колесо — масштаб   ·   ПКМ — вернуть"),
      SizeX*.56f,L.Top+L.H*.5f,1);
}

void FWorkshopPaint::Hint(const FString& Label,float X,float Y,float Alpha,bool AtPointer){
 if(Label.IsEmpty()||Alpha<=0)return;
 const auto SavedFont=SlateFont;
 static const auto Serif=MakeShared<FCompositeFont>(NAME_None,FPaths::ProjectContentDir()/TEXT("VT/UI/Fonts/FF_VT_PTSerif_Regular.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
 SlateFont=FSlateFontInfo(Serif,18);
 float Tw,Th;
 GetTextSize(Label,Tw,Th,nullptr,1);
 const float Margin=FMath::Min(10.f,SizeX*.03f);
 const float Z=FMath::Min(FMath::Clamp(FMath::Min(SizeX/1600.f,SizeY/900.f),.68f,2.4f),
  (SizeX-2*Margin)/(Tw+82.f));
 const float W=FMath::RoundToFloat((Tw+80)*Z),H=FMath::RoundToFloat(42*Z);
 const float Right=SizeX-W-Margin;
 if(AtPointer){
  X-=W*.5f;
  Y=Y>H+Margin+16*Z?Y-H-16*Z:Y+26*Z;
 }else{
  X-=W*.5f;
  Y-=H*.5f;
 }
 X=FMath::RoundToFloat(FMath::Clamp(X,Margin,Right));
 Y=FMath::RoundToFloat(FMath::Clamp(Y,Margin,SizeY-H-Margin));
 if(List&&HintBrush&&HintBrush->GetResourceObject()){
  // Three horizontal slices keep both copper studs and the corner cutouts round.
  const float End=FMath::RoundToFloat(H*190.f/218.f);
  auto Strip=[&](float Offset,float Width,float U0,float U1,float Dy,FLinearColor Tint){
   FSlateBrush Part=*HintBrush;
   Part.SetUVRegion(FBox2f({U0/2172.f,251.f/724.f},{U1/2172.f,469.f/724.f}));
   const auto Geo=Geometry.ToPaintGeometry(FVector2f(Width,H),FSlateLayoutTransform(Scale,FVector2f(X+Offset,Y+Dy)*Scale));
   FSlateDrawElement::MakeBox(*List,++Layer,Geo,&Part,ESlateDrawEffect::None,Tint);
  };
  auto Plate=[&](float Dy,FLinearColor Tint){
   Strip(0,End,46,236,Dy,Tint);
   Strip(End,W-2*End,236,1936,Dy,Tint);
   Strip(W-End,End,1936,2126,Dy,Tint);
  };
  Plate(2*Z,FLinearColor(0,0,0,.45f*Alpha));
  Plate(0,FLinearColor(1,1,1,Alpha));
 }else DrawRect(FLinearColor(.006,.009,.016,.95f*Alpha),X,Y,W,H);
 const auto Cream=FLinearColor::FromSRGBColor(FColor(255,224,172));
 DrawText(Label,FLinearColor(Cream.R,Cream.G,Cream.B,Alpha),X+(W-Tw*Z)*.5f,Y+(H-Th*Z)*.5f-Z,nullptr,Z);
 SlateFont=SavedFont;
}

void FWorkshopPaint::Draw(ALavkaEye* Eye){
 if(Eye->InDialogue())return;
 if(Eye->IsInspecting()){DrawInspect(Eye);return;}
 if(List&&!Eye->Reach.IsEmpty()){
  FVector2D Cursor(-100,-100);
  PlayerOwner->GetMousePosition(Cursor.X,Cursor.Y);
  auto* Hot=Eye->ReachAt(Cursor);
  const FLinearColor Ink(.009f,.006f,.004f,.94f),Copper(.97f,.46f,.14f,.95f),Cream(1,.86f,.55f);
  const auto Geo=Geometry.ToPaintGeometry(FVector2f(SizeX,SizeY),FSlateLayoutTransform(Scale));
  const float R=Eye->ReachRadius;
  for(const auto& Mark:Eye->Reach){
   const FVector2f P(Mark.Point);
   const bool Active=Hot&&Hot==Mark.Target.Get();
   if(!Mark.Point.Equals(Mark.Anchor,1.)){
    const TArray<FVector2f> Line={FVector2f(Mark.Anchor),P};
    FSlateDrawElement::MakeLines(*List,++Layer,Geo,Line,ESlateDrawEffect::None,Ink,true,3);
    FSlateDrawElement::MakeLines(*List,++Layer,Geo,Line,ESlateDrawEffect::None,Active?Cream:Copper,true,1);
   }
   const float D=R*(Active?.86f:.61f);
   const TArray<FVector2f> Rim={{P.X-D,P.Y},{P.X,P.Y-D},{P.X+D,P.Y},{P.X,P.Y+D},{P.X-D,P.Y}};
   FSlateDrawElement::MakeLines(*List,++Layer,Geo,Rim,ESlateDrawEffect::None,Ink,true,D*1.1f);
   FSlateDrawElement::MakeLines(*List,++Layer,Geo,Rim,ESlateDrawEffect::None,Active?Cream:Copper,true,Active?2.5f:1.5f);
   DrawRect(Cream,P.X-2,P.Y-2,4,4);
  }
  if(Eye->Prompt.IsEmpty())Hint(TEXT("Нажмите на метку, чтобы выбрать предмет"),SizeX*.5f,SizeY-3*R,1.f);
 }
 if(!Eye->Prompt.IsEmpty()){
  float X,Y;
  if(PlayerOwner->GetMousePosition(X,Y))Hint(Eye->Prompt,X,Y,1.f,true);
 }
}

void FWorkshopPaint::DrawReception(ALavkaEye* Eye){
 if(Legacy||!List||Eye->IsInspecting())return;
 const FVTDialogueLayout L(SizeX,SizeY,Eye->IsGuestDialogue());
 const float S=L.S;
 if(Eye->Reach.IsEmpty()&&Eye->ShowArrivalNotice()){
  FVector2D P;
  if(PlayerOwner->ProjectWorldLocationToScreen(FVector(395,0,198),P,true)&&P.X>0&&P.X<SizeX&&P.Y>0&&P.Y<SizeY)
   Hint(TEXT("Пришёл посетитель"),P.X,P.Y,1);
 }
 if(Eye->DayNotice>0&&!Eye->InDialogue())
  Hint(Eye->Visits().Current()?FString::Printf(TEXT("День %d"),Eye->Visits().Day):FString(TEXT("Приём окончен · К отдыху")),SizeX*.5f,50*S,FMath::Min(1.f,Eye->DayNotice*2));
 if(Eye->InDialogue()){
  const auto* Session=Eye->AthanorSession();
  const auto& Visit=*(Session?Session->CurrentDialogue():Eye->Visits().Current());
  FSlateDrawElement::MakeBox(*List,++Layer,Geometry.ToPaintGeometry(FVector2f(600*S,720*S),FSlateLayoutTransform(Scale,FVector2f((SizeX*.5f-300*S)*Scale,24*S*Scale))),&Eye->VisitorBrush,ESlateDrawEffect::None,FLinearColor::White);
  const auto B=L.Back;
  FSlateDrawElement::MakeBox(*List,++Layer,Geometry.ToPaintGeometry(B.GetSize(),FSlateLayoutTransform(Scale,B.Min*Scale)),
   &Eye->DialogueBack.Brush(Eye->BackHovered,Eye->Reply==FVTDialogueLayout::BackIndex),
   ESlateDrawEffect::None,FLinearColor::White);
  static const auto Heading=MakeShared<FCompositeFont>(NAME_None,FPaths::ProjectContentDir()/TEXT("VT/UI/Fonts/FF_VT_CormorantGaramond_SemiBold.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
  static const auto Body=MakeShared<FCompositeFont>(NAME_None,FPaths::ProjectContentDir()/TEXT("VT/UI/Fonts/FF_VT_PTSerif_Regular.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
  if(S<=0)return;
  auto Paint=[&](const FSlateBrush& Brush,FVector2f Pos,FVector2f Size){
   FSlateDrawElement::MakeBox(*List,++Layer,Geometry.ToPaintGeometry(Size,FSlateLayoutTransform(Scale,Pos*Scale)),&Brush);
  };
  Paint(Eye->DialoguePaper,L.Paper.Min,L.Paper.GetSize());
  auto Ink=[](const TCHAR* Hex){return FLinearColor::FromSRGBColor(FColor::FromHex(Hex));};
  const auto Dark=Ink(TEXT("28150c")),Light=Ink(TEXT("ffe1a1"));
  auto Label=[&](const FString& T,float Left,float Center,float Limit,float Points,bool Title,FLinearColor Color){
   SlateFont=FSlateFontInfo(Title?Heading:Body,Points);
   float W,H;
   GetTextSize(T,W,H,nullptr,S);
   const float Fit=FMath::Clamp(Limit/FMath::Max(1.f,W),0.f,1.f);
   DrawText(T,Color,Left,Center-H*Fit*.5f,nullptr,S*Fit);
   return Left+W*Fit;
  };
  auto Diamond=[&](float X,float Y,float Radius,FLinearColor Color){
   const auto Geo=Geometry.ToPaintGeometry(FVector2f(Radius*1.414214f,Radius*1.414214f),
    FSlateLayoutTransform(Scale,FVector2f((X-Radius*.707107f)*Scale,(Y-Radius*.707107f)*Scale)));
   FSlateDrawElement::MakeRotatedBox(*List,++Layer,Geo,FCoreStyle::Get().GetBrush("WhiteBrush"),
    ESlateDrawEffect::None,UE_PI*.25f,TOptional<FVector2f>(),FSlateDrawElement::RelativeToElement,Color);
  };
  const float Left=L.Left+68*S,Right=L.Left+687*S;
  const float End=Label(UTF8_TO_TCHAR(Visit.Name),Left,L.Top+57*S,340*S,31,true,Dark);
  if(*Visit.Occupation)Label(UTF8_TO_TCHAR(Visit.Occupation),End+16*S,L.Top+60*S,Right-End-16*S,18,false,Dark);
  DrawRect(Dark,Left,L.Top+85*S,Right-Left,S);
  const auto* State=Session?Session->CurrentTreatment():nullptr;
  const char* Speech=Visit.LineFor(Eye->DialogueLine,State&&State->FullyTreated());
  SlateFont=FSlateFontInfo(Body,19);
  TArray<FString> Words,Lines;
  FString(UTF8_TO_TCHAR(Speech)).Replace(TEXT("*"),TEXT("")).ParseIntoArrayWS(Words);
  FString Current;
  for(const auto& Word:Words){
   const FString Candidate=Current.IsEmpty()?Word:Current+TEXT(" ")+Word;
   float W,H;
   GetTextSize(Candidate,W,H,nullptr,S);
   if(W>Right-Left&&!Current.IsEmpty()){Lines.Add(Current);Current=Word;}
   else Current=Candidate;
  }
  if(!Current.IsEmpty())Lines.Add(Current);
  Eye->SpeechMax=FMath::Max(0,Lines.Num()-L.VisibleLines);
  Eye->ScrollSpeech(0);
  for(int32 I=0;I<L.VisibleLines&&I+Eye->SpeechTop<Lines.Num();++I)
   Label(Lines[Eye->SpeechTop+I],Left,L.Top+(115+33*I)*S,Right-Left,19,false,Dark);
  if(Eye->SpeechMax){
   const float X=L.Track.GetCenter().X,Height=L.Thumb(Lines.Num());
   const float Y=L.Track.Min.Y+(L.Track.GetSize().Y-Height)*Eye->SpeechTop/Eye->SpeechMax;
   DrawRect(Ink(TEXT("916a42")),X-S,L.Track.Min.Y,2*S,L.Track.GetSize().Y);
   DrawRect(Dark,X-4*S,Y,8*S,Height);
   Diamond(X,Y+Height*.5f,3*S,Light);
  }
  const TCHAR* Choices[]={TEXT("Что вас привело?"),TEXT("Лечить"),TEXT("Какие новости?"),
   Eye->DialogueLine==3?TEXT("Завершить разговор"):TEXT("Попрощаться")};
  for(int Row=0;Row<L.Rows;++Row){
   const int32 I=L.Action(Row);
   const bool Active=I==Eye->Reply;
   const float Center=L.Y+(Row+.5f)*L.RowHeight;
   const float X=L.X+49*S;
   if(Active){
    Paint(Eye->DialogueInk,{L.X,Center-22*S},{L.Width,44*S});
    Diamond(X,Center,12*S,Light);
    Diamond(X,Center,10*S,Dark);
    Diamond(X,Center,(7+Eye->ReplyPulse*6)*S,Light);
   }else{
    Diamond(X,Center,8*S,Dark);
    Diamond(X,Center,6*S,Ink(TEXT("d1b186")));
   }
   Label(Choices[I],L.X+79*S,Center,L.Width-133*S,20,false,Active?Light:Dark);
  }
 }
 if(Eye->Curtain>0)DrawRect(FLinearColor(.003,.002,.001,Eye->Curtain),0,0,SizeX,SizeY);
}
