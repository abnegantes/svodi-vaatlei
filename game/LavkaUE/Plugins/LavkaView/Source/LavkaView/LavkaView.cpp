#include "LavkaView.h"
#include "VTPropAudio.h"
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
struct FWorkshopPaint {
 const FGeometry& Geometry;
 FSlateWindowElementList* List;
 int32 Layer;
 APlayerController* PlayerOwner;
 float SizeX,SizeY,Scale;
 AHUD* Legacy=nullptr;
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
  if(auto* Session=Controller->GetRunSession())return PaintJournal(G,List,Painter.Layer,*Session);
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
const FVector DisplayCenter(0,0,4000);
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
  S=FMath::Clamp(FMath::Min(X/1060.f,Y/640.f),.76f,2.f);
  W=111*S; H=35*S; Left=X-W-GraceSize(X,Y);Top=17*S;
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
 ModelScale=Source->GetComponentScale()*(30./Radius);
 ModelPivot=Box.GetCenter()*ModelScale;
 // Turn a flat object toward the eye while retaining its original facing.
 const float Tilt=Extent.Z<Extent.GetMax()*.42 ? 58.f:18.f;
 InitialRot=FRotator(Tilt,0,0).Quaternion()*FRotator(0,Item->ActorHasTag("LV_Reverse")?180:0,0).Quaternion()*Source->GetComponentQuat();
 ModelRot=InitialRot;
 InspectTitle=DisplayName(Item);
 Display=C;Zoom=1;Reveal=0;RotateHeld=BackHeld=false;
 Pending=Drag=false;PressTarget.Reset();Prompt.Reset();
 PlaceModel();
 C->RegisterComponent();
 InspectSoundIndex=VTPropAudio::Find(Item);
 VTPropAudio::Prop(this,InspectSoundIndex,false);
}
void ALavkaEye::PlaceModel(){
 if(!Display)return;
 const float Scale=Zoom*(.80f+.2f*FMath::SmoothStep(0.f,1.f,Reveal));
 Display->SetWorldTransform(FTransform(ModelRot,DisplayCenter-ModelRot.RotateVector(ModelPivot*Scale),ModelScale*Scale));
}
void ALavkaEye::CloseInspection(){
 if(Display)VTPropAudio::Prop(this,InspectSoundIndex,true);
 InspectSoundIndex=INDEX_NONE;
 if(Display){Display->DestroyComponent();Display=nullptr;}
 InspectTitle.Reset();Prompt.Reset();
 Pending=Drag=RotateHeld=BackHeld=false;
 PressTarget.Reset();
}
void ALavkaEye::Spin(float Dx,float Dy){
 ModelRot=(FQuat(FVector::UpVector,-Dx)*FQuat(FVector::RightVector,-Dy)*ModelRot).GetNormalized();
 PlaceModel();
}
void ALavkaEye::InspectPointer(FVector2D P,bool Press,bool Release){
 auto* PC=Cast<APlayerController>(GetController());
 if(!PC)return;
 int X=0,Y=0;PC->GetViewportSize(X,Y);
 const bool Back=FInspectLayout(X,Y).Back(P);
 if(Press){BackHeld=Back;RotateHeld=!Back;Previous=P;}
 if(RotateHeld&&Y>0){
  const FVector2D D=(P-Previous)*(4.7/Y);
  Spin(D.X,D.Y);
 }
 if(Release){
  const bool Exit=BackHeld&&Back;
  BackHeld=RotateHeld=false;
  if(Exit)CloseInspection();
 }
 Previous=P;
}
void ALavkaEye::InspectTick(APlayerController* PC,float Dt){
 FWorkshopInput Input(PC);
 if(Input.Press(EKeys::Escape)||Input.Press(EKeys::RightMouseButton)||Input.Press(EKeys::BackSpace)){
  CloseInspection();return;
 }
 if(Reveal<1){Reveal=FMath::Min(1.f,Reveal+Dt/.24f);PlaceModel();}

 const float Wheel=PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
 if(Wheel!=0){Zoom=FMath::Clamp(Zoom+Wheel*.10f,.65f,1.65f);PlaceModel();}
 auto Axis=[&Input](FKey Plus,FKey Minus){return float(Input.Held(Plus))-float(Input.Held(Minus));};
 float Speed=FMath::Min(.08f,Dt)*1.8f;
 float H=Axis(EKeys::Right,EKeys::Left),V=Axis(EKeys::Down,EKeys::Up);
 if(H||V)Spin(H*Speed,V*Speed);
 FVector2D P;
 if(PC->GetMousePosition(P.X,P.Y)){
  bool Release=Input.Release(EKeys::LeftMouseButton);
  if(!Release&&!Input.Held(EKeys::LeftMouseButton))RotateHeld=BackHeld=false;
  InspectPointer(P,Input.Press(EKeys::LeftMouseButton),Release);
 }else RotateHeld=BackHeld=false;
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
 if(IsInspecting()){
  Out.Location=DisplayCenter-FVector(120,0,0);
  Out.Rotation=FRotator::ZeroRotator;
  Out.FOV=2.f*FMath::RadiansToDegrees(FMath::Atan(.39f*FMath::Max(1.f,Aspect)));
 }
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
  for(const auto& Slot:SavedOverlays)Old->SetOverlayMaterial(Slot.Value.Get(),true,Slot.Key);
 }
 Highlighted.Reset();SavedOverlays.Reset();
 if(!Next||!PropGlow)return;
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
  for(FName Kind:{FName("LV_Vine"),FName("LV_Ring"),FName("LV_Drawer"),FName("LV_Shutter"),FName("LV_Inspect")}){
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
 if(AtTable()){AthanorPointer(P,Pressed,Released);return;}
 if(Change!=EChange::None)return;
 if(InDialogue()){
  int32 W=0,H=0;
  if(auto* PC=Cast<APlayerController>(GetController()))PC->GetViewportSize(W,H);
  int32 I=FVTDialogueLayout(W,H,IsGuestDialogue()).Hit(P);
  BackHovered=I==FVTDialogueLayout::BackIndex;
  if(I!=INDEX_NONE)Reply=I;
  if(Pressed)ReplyDown=I;
  if(Released){if(I!=INDEX_NONE&&I==ReplyDown)ReplyAt(I);ReplyDown=INDEX_NONE;}
  return;
 }
 if(IsInspecting()){InspectPointer(P,Pressed,Released);return;}
 if(Pressed){
  Pending=true;Drag=false;DownAt=Previous=P;DoorDown=DoorAt(P);GuestDown=GuestAt(P);PressTarget=GuestDown?nullptr:PickAt(P);
 }
 if(Pending&&(P-DownAt).SizeSquared()>25.){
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

  if(GuestAt(P)){
   Highlight(nullptr,true);
   DoorHover=EDoor::None;
   Prompt=FString(TEXT("Поговорить · "))+UTF8_TO_TCHAR(Visits().Current()->Name);
   if(Released&&Pending&&GuestDown)SetConversation(true);
   if(Released){Pending=false;PressTarget.Reset();}
   Previous=P;
   return;
  }
  DoorHover=DoorAt(P);
  auto* A=PickAt(P);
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
    if(S.Kind=="LV_Inspect")Prompt=FString(TEXT("Осмотреть · "))+DisplayName(A);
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
 if(S.Kind=="LV_Inspect"){Inspect(Cast<AStaticMeshActor>(Target));return;}
 if(S.Kind=="LV_Vine"){
  if(!RunSession||!RunSession->TryGround())return;
 }
 S.Elapsed=0;
 if(S.Kind=="LV_Drawer"||S.Kind=="LV_Shutter"){
  const bool Closing=S.Kind=="LV_Shutter"?S.Moved:(S.InitiallyOpen!=S.Moved);
  if(auto* Audio=VTSound(this))Audio->Cue(Closing?EVTSound::Close:EVTSound::Open,S.Herb?1.12f:1.f);
 }
 if(S.Kind=="LV_Vine"){
  VTPlay(this,EVTSound::Vine);
  auto* C=CastChecked<AStaticMeshActor>(Target)->GetStaticMeshComponent();
  C->SetVectorParameterValueOnMaterials("TouchPoint",HitPoint);
  C->SetScalarParameterValueOnMaterials("TouchPhase",0.f);
 }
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
 auto* PC=Cast<APlayerController>(GetController());
 if(!PC||!PC->IsLocalController())return;
 if(!Cast<AVTWorkshopController>(PC))ProcessControls(PC,Dt);
}
void ALavkaEye::ProcessControls(APlayerController* PC,float Dt){
 if(AtTable())return;
 DoorHover=EDoor::None;
 FWorkshopInput Input(PC);
 if(Input.Press(EKeys::R)){ResetItems();return;}
 if(IsInspecting()){InspectTick(PC,Dt);return;}
 if(Input.Press(EKeys::C))ToggleCrouch();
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
void FWorkshopPaint::DrawInspect(ALavkaEye* Eye){
 const float X=SizeX,Y=SizeY;
 FInspectLayout L(SizeX,SizeY);
 const float S=L.S;
 auto* F=GEngine->GetMediumFont();
 const FLinearColor Gold(.92,.68,.38),Paper(.95,.88,.76),Ink(.008,.015,.022,.94);
 auto TextAt=[&](FString Label,float Left,float Top,float Width,float Height,FLinearColor Color,float Size){
  float W,H;GetTextSize(Label,W,H,F,1);
  float Z=FMath::Min(S*Size,Width/FMath::Max(W,1.f));
  DrawText(Label,Color,Left+(Width-W*Z)*.5f,Top+(Height-H*Z)*.5f,F,Z);
 };
 FVector2D P;
 bool Hover=PlayerOwner->GetMousePosition(P.X,P.Y)&&L.Back(P);
 DrawRect(Hover?Gold:Ink,L.Left,L.Top,L.W,L.H);
 DrawRect(Gold,L.Left,L.Top+L.H-2*S,L.W,2*S);
 TextAt(TEXT("Назад"),L.Left,L.Top,L.W,L.H,Hover?Ink:Paper,1.14);
 TextAt(Eye->InspectTitle,24*S,L.Top,L.Left-43*S,L.H,Paper,1.45);
 FString Tip=X>750?TEXT("ЛКМ или стрелки — вращать     ·     Колесо — масштаб     ·     R — всё на места     ·     ПКМ — назад"):TEXT("ЛКМ — вращать   ·   R — всё на места   ·   ПКМ — назад");
 TextAt(Tip,12*S,Y-49*S,X-24*S,34*S,Gold,.95);
}

void FWorkshopPaint::Draw(ALavkaEye* Eye){
 if(Eye->InDialogue())return;
 if(Eye->IsInspecting()){DrawInspect(Eye);return;}
 if(!Eye->Prompt.IsEmpty()){
  float X,Y,Tw,Th;
  if(PlayerOwner->GetMousePosition(X,Y)){
   auto* F=GEngine->GetMediumFont();
   const float S=FMath::Clamp(SizeX/1300.f,1.f,1.8f);
   GetTextSize(Eye->Prompt,Tw,Th,F,S);
   X=FMath::Max(2.f,FMath::Min(X+16*S,SizeX-Tw-24*S));
   Y=FMath::Max(2.f,Y-Th-22*S);
   DrawRect(FLinearColor(.01,.017,.024,.91),X,Y,Tw+18*S,Th+10*S);
   DrawText(Eye->Prompt,FLinearColor(.97,.78,.46),X+9*S,Y+5*S,F,S);
  }
 }
}

void FWorkshopPaint::DrawReception(ALavkaEye* Eye){
 if(Legacy||!List||Eye->IsInspecting())return;
 const FVTDialogueLayout L(SizeX,SizeY,Eye->IsGuestDialogue());
 const float S=L.S;

 auto Badge=[&](FString Label,float X,float Y,float Alpha){
  float W,H;
  GetTextSize(Label,W,H,nullptr,S);
  X=FMath::Clamp(X-W*.5f,10*S,SizeX-W-10*S);
  DrawRect(FLinearColor(.01,.017,.024,.91*Alpha),X-9*S,Y-5*S,W+18*S,H+10*S);
  DrawText(Label,FLinearColor(.97,.78,.46,Alpha),X,Y,nullptr,S);
 };
 if(Eye->ShowArrivalNotice()){
  FVector2D P;
  if(PlayerOwner->ProjectWorldLocationToScreen(FVector(395,0,198),P,true)&&P.X>0&&P.X<SizeX&&P.Y>0&&P.Y<SizeY)
   Badge(TEXT("Пришел посетитель"),P.X,P.Y,1);
 }
 if(Eye->DayNotice>0&&!Eye->InDialogue())
  Badge(Eye->Visits().Current()?FString::Printf(TEXT("День %d"),Eye->Visits().Day):FString(TEXT("Приём окончен · К отдыху")),SizeX*.5f,50*S,FMath::Min(1.f,Eye->DayNotice*2));
 if(Eye->InDialogue()){
  const auto* Session=Eye->AthanorSession();
  const auto& Visit=*(Session?Session->CurrentDialogue():Eye->Visits().Current());
  for(int I=0;I<64;I++)
   DrawRect(FLinearColor(.008,.005,.003,.87f*(1-FMath::SmoothStep(.42f,1.f,I/64.f))),I*SizeX/128,0,SizeX/128+.3f,SizeY);
  FSlateDrawElement::MakeBox(*List,++Layer,Geometry.ToPaintGeometry(FVector2f(600*S,720*S),FSlateLayoutTransform(Scale,FVector2f((SizeX*.5f-300*S)*Scale,24*S*Scale))),&Eye->VisitorBrush,ESlateDrawEffect::None,FLinearColor::White);
  const auto B=L.Back;
  FSlateDrawElement::MakeBox(*List,++Layer,Geometry.ToPaintGeometry(B.GetSize(),FSlateLayoutTransform(Scale,B.Min*Scale)),
   &Eye->DialogueBack.Brush(Eye->BackHovered,Eye->Reply==FVTDialogueLayout::BackIndex),
   ESlateDrawEffect::None,FLinearColor::White);
  static const auto Heading=MakeShared<FCompositeFont>(NAME_None,FPaths::ProjectContentDir()/TEXT("VT/UI/Fonts/FF_VT_CormorantGaramond_SemiBold.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
  static const auto Body=MakeShared<FCompositeFont>(NAME_None,FPaths::ProjectContentDir()/TEXT("VT/UI/Fonts/FF_VT_PTSerif_Regular.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
  const float Z=L.TextScale;
  if(Z<=0)return;
  auto Ink=[](const TCHAR* Hex){return FLinearColor::FromSRGBColor(FColor::FromHex(Hex));};
  auto Line=[&](const FString& T,float Left,float Center,float Pixels,bool IsBody,FLinearColor Color){
   SlateFont=FSlateFontInfo(IsBody?Body:Heading,Pixels*.75f);
   float W,H;
   GetTextSize(T,W,H,nullptr,Z);
   const float Fit=FMath::Min(1.f,(L.X+L.Width-Left)/FMath::Max(1.f,W));
   float Top=Center-H*Fit*.5f;
   DrawText(T,FLinearColor(0,0,0,.8),Left,Top+2*Z,nullptr,Z*Fit);
   DrawText(T,Color,Left,Top,nullptr,Z*Fit);
  };
  auto Diamond=[&](float X,float Y,float Radius,FLinearColor Color){
   const auto Geo=Geometry.ToPaintGeometry(FVector2f(Radius*1.414214f,Radius*1.414214f),
    FSlateLayoutTransform(Scale,FVector2f((X-Radius*.707107f)*Scale,(Y-Radius*.707107f)*Scale)));
   FSlateDrawElement::MakeRotatedBox(*List,++Layer,Geo,FCoreStyle::Get().GetBrush("WhiteBrush"),
    ESlateDrawEffect::None,UE_PI*.25f,TOptional<FVector2f>(),FSlateDrawElement::RelativeToElement,Color);
  };
  const float Header=L.X+17*Z;
  Line(UTF8_TO_TCHAR(Visit.Name),Header,L.NameY,44,false,Ink(TEXT("ffedc9")));
  if(*Visit.Occupation)Line(UTF8_TO_TCHAR(Visit.Occupation),Header,L.NameY+50*S,25,true,Ink(TEXT("dac6ab")));
  const float Rule=L.NameY+91*S;
  const auto Copper=Ink(TEXT("c89152"));
  DrawRect(Copper,L.X,Rule,20*Z,S);
  Diamond(L.X+38*Z,Rule,8*Z,Copper);
  Diamond(L.X+38*Z,Rule,6.6f*Z,Ink(TEXT("24160c")));
  Diamond(L.X+38*Z,Rule,3*Z,Copper);
  for(int I=0;I<48;I++){
   auto C=Copper;C.A=1-I/48.f;
   DrawRect(C,L.X+(56+I*357.f/48)*Z,Rule,357.f/48*Z,S);
  }
  const auto* State=Session?Session->CurrentTreatment():nullptr;
  const char* Speech=Visit.LineFor(Eye->DialogueLine,State&&State->FullyTreated());
  if(*Speech){
   // Mirror the menu column. Wrap by the actual PT Serif glyph widths.
   const float Left=SizeX-L.X-L.Width, Width=L.Width-24*Z;
   SlateFont=FSlateFontInfo(Body,18);
   TArray<FString> Words,Lines;
   FString(UTF8_TO_TCHAR(Speech)).ParseIntoArrayWS(Words);
   FString Current;
   for(const auto& Word:Words){
    const FString Candidate=Current.IsEmpty()?Word:Current+TEXT(" ")+Word;
    float W,H;
    GetTextSize(Candidate.Replace(TEXT("*"),TEXT("")),W,H,nullptr,Z);
    if(W>Width&&!Current.IsEmpty()){Lines.Add(Current);Current=Word;}
    else Current=Candidate;
   }
   if(!Current.IsEmpty())Lines.Add(Current);
   const float Clearance=Eye->IsGuestDialogue()?GraceSize(SizeX,SizeY)+24*S:0.f;
   const float Step=FMath::Min(32*Z,(SizeY-Clearance-24*S)/FMath::Max(1,Lines.Num()));
   const float Top=FMath::Max(Clearance,(SizeY-Step*Lines.Num())*.5f);
   DrawRect(FLinearColor(.009f,.006f,.004f,.84f),Left-14*Z,Top-20*Z,Width+40*Z,Step*Lines.Num()+40*Z);
   DrawRect(Copper,Left-14*Z,Top-20*Z,Width+40*Z,S);
   // Mask voices are italic in the script. Keep the span across wrapped lines.
   bool MaskVoice=false;
   for(int32 I=0;I<Lines.Num();++I){
    float X=Left+6*Z;
    TArray<FString> Spans;
    Lines[I].ParseIntoArray(Spans,TEXT("*"),false);
    for(int32 J=0;J<Spans.Num();++J){
     if(J)MaskVoice=!MaskVoice;
     if(Spans[J].IsEmpty())continue;
     SlateFont.SkewAmount=MaskVoice?.2f:0.f;
     DrawText(Spans[J],Ink(TEXT("ffedc9")),X,Top+I*Step,nullptr,Z);
     if(J+1<Spans.Num()){
      float W,H;
      GetTextSize(Spans[J],W,H,nullptr,Z);
      X+=W;
     }
    }
   }
   SlateFont.SkewAmount=0;
  }
  const TCHAR* Choices[]={TEXT("Что вас привело?"),TEXT("Лечить"),TEXT("Какие новости?"),
   Eye->DialogueLine==3?TEXT("Завершить разговор"):TEXT("Попрощаться")};
  for(int Row=0;Row<L.Rows;++Row){
   const int32 I=L.Action(Row);
   const bool Active=I==Eye->Reply;
   const float Center=L.Y+(Row+.5f)*L.RowHeight;
   const float X=L.X+34*Z;
   if(Active){
    for(int J=0;J<64;J++){
     float U=(J+.5f)/64;
     auto C=Ink(TEXT("955128"));
     C.A=(U<.2f?U/.2f:U<.65f?1-(U-.2f)*.6f/.45f:.4f*(1-U)/.35f)*(.333f+Eye->ReplyPulse);
     DrawRect(C,L.X+J*L.Width/64,Center-L.RowHeight*.5f,L.Width/64+.15f,L.RowHeight);
    }
    Diamond(X,Center,14*Z,Ink(TEXT("da9a59")));
    Diamond(X,Center,12.7f*Z,Ink(TEXT("301c0e")));
    Diamond(X,Center,7*Z,Ink(TEXT("ffda84")));
   }else{
    Diamond(X,Center,7*Z,Ink(TEXT("9e805a")));
    Diamond(X,Center,5.6f*Z,Ink(TEXT("211911")));
   }
   Line(Choices[I],L.X+60*Z,Center,35,false,Ink(Active?TEXT("ffda8a"):TEXT("dac6ab")));
  }
 }
 if(Eye->Curtain>0)DrawRect(FLinearColor(.003,.002,.001,Eye->Curtain),0,0,SizeX,SizeY);
}
