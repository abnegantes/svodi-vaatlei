#include "LavkaView.h"
#include "VTMainMenu.h"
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
#include "Rendering/DrawElements.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"

bool UVTWorkshopRoot::InitializeRoot(TSubclassOf<UVTMainMenu> MenuClass){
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
  {TEXT("IA_VT_Forward"),EKeys::W},
  {TEXT("IA_VT_Backward"),EKeys::S},
  {TEXT("IA_VT_StrafeLeft"),EKeys::A},
  {TEXT("IA_VT_StrafeRight"),EKeys::D},
  {TEXT("IA_VT_Left"),EKeys::Left},
  {TEXT("IA_VT_Right"),EKeys::Right},
  {TEXT("IA_VT_Up"),EKeys::Up},
  {TEXT("IA_VT_Down"),EKeys::Down},
  {TEXT("IA_VT_View1"),EKeys::One},
  {TEXT("IA_VT_View2"),EKeys::Two},
  {TEXT("IA_VT_View3"),EKeys::Three},
  {TEXT("IA_VT_View4"),EKeys::Four},
  {TEXT("IA_VT_View5"),EKeys::Five},
  {TEXT("IA_VT_View6"),EKeys::Six},
  {TEXT("IA_VT_View7"),EKeys::Seven},
  {TEXT("IA_VT_View8"),EKeys::Eight},
  {TEXT("IA_VT_View9"),EKeys::Nine}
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
 RootWidget->AddToViewport();
 if(auto* Menu=RootWidget->MainMenu.Get()){
  SetInputMode(FInputModeGameAndUI().SetWidgetToFocus(Menu->TakeWidget()).SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
  Menu->SetUserFocus(this);
 }
 UE_LOG(LogTemp,Display,TEXT("VT_Workshop: %d actions, root %s"),Bound.Num(),*GetNameSafe(RootWidget));
}
void AVTWorkshopController::EndPlay(const EEndPlayReason::Type Reason){
 if(InputMapping&&GetLocalPlayer())
  if(auto* Sub=ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
   Sub->RemoveMappingContext(InputMapping);
 if(RootWidget){
  RootWidget->CloseOpening();
  RootWidget->RemoveFromParent();
  RootWidget=nullptr;
 }
 Super::EndPlay(Reason);
}
void AVTWorkshopController::ResetItems(){
 if(auto* Eye=Cast<ALavkaEye>(GetPawn()))Eye->ResetItems();
}
void AVTWorkshopController::PlayerTick(float Dt){
 Super::PlayerTick(Dt);
 if(RootWidget&&RootWidget->MainMenu){
  if(RootWidget->MainMenu->Advance()){
   RootWidget->CloseOpening();
   SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
   Down.Reset();
   if(auto* Eye=Cast<ALavkaEye>(GetPawn()))Eye->SelectView(0);
   bUiBlocksWorldInput=false;
  }
  Starts.Reset();Ends.Reset();
  return;
 }
 if(auto* Eye=Cast<ALavkaEye>(GetPawn())){
  if(!bUiBlocksWorldInput)Eye->ProcessControls(this,Dt);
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
 void Draw(ALavkaEye* Eye);
};
}
int32 UVTWorkshopRoot::NativePaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& C,FSlateWindowElementList& List,int32 Layer,const FWidgetStyle& Style,bool Enabled)const{
 Layer=Super::NativePaint(Args,G,C,List,Layer,Style,Enabled);
 auto* Owner=GetOwningPlayer();
 auto* Eye=Cast<ALavkaEye>(GetOwningPlayerPawn());
 if(MainMenu||!Eye||!Owner)return Layer;
 int X,Y;Owner->GetViewportSize(X,Y);
 if(X<32||Y<32)return Layer;
 FWorkshopPaint Painter{G,&List,Layer,Owner,float(X),float(Y),float(G.GetLocalSize().X/X)};
 Painter.Draw(Eye);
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
  W=111*S; H=35*S; Left=X-W-18*S;Top=17*S;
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
}
void ALavkaEye::PlaceModel(){
 if(!Display)return;
 const float Scale=Zoom*(.80f+.2f*FMath::SmoothStep(0.f,1.f,Reveal));
 Display->SetWorldTransform(FTransform(ModelRot,DisplayCenter-ModelRot.RotateVector(ModelPivot*Scale),ModelScale*Scale));
}
void ALavkaEye::CloseInspection(){
 if(Display){Display->DestroyComponent();Display=nullptr;}
 InspectTitle.Reset();Prompt.Reset();
 Pending=Drag=RotateHeld=BackHeld=false;
 PressTarget.Reset();Hint=4.5f;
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
 for(int i=0;i<9;++i){
  Poses[i]=GetActorTransform();
  const FName Tag(*FString::Printf(TEXT("LavkaView%d"),i+1));
  for(TActorIterator<ACameraActor> C(GetWorld());C;++C)
   if(C->ActorHasTag(Tag)){Poses[i]=C->GetActorTransform();break;}
 }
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
 if(Index<0||Index>=9)return;
 if(IsInspecting())return;
 Low=false;Standing=Poses[Index].GetLocation().Z;
 Active=Index;
 Look=Poses[Index].Rotator();
 SetActorLocation(Poses[Index].GetLocation(),false,nullptr,ETeleportType::TeleportPhysics);
 TurnView(0,0);
 Pending=Drag=false;PressTarget.Reset();Prompt.Reset();Hint=4.5f;
}
float ALavkaEye::Lens(float Aspect)const{
 const float Spread=Active==7?.91f:Active==6?1.32f:Active==5?1.12f:.38f;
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
 Look.Yaw=FRotator::NormalizeAxis(Look.Yaw+Horizontal);
 Look.Pitch=FMath::Clamp(Look.Pitch+Vertical,-84.797753,84.797753);
 SetActorRotation(Look);
 if(auto* PC=Cast<APlayerController>(GetController()))PC->SetControlRotation(Look);
}
void ALavkaEye::Navigate(float Forward,float Right,float Seconds){
 FVector Step=FRotator(0,Look.Yaw,0).RotateVector(FVector(Forward,Right,0).GetClampedToMaxSize(1))*105.*Seconds;
 for(int i=0;i<3 && !Step.IsNearlyZero();i++){
  FHitResult Hit;
  AddActorWorldOffset(Step,true,&Hit);
  if(!Hit.bBlockingHit)break;
  Step=FVector::VectorPlaneProject(Step*(1.-Hit.Time),Hit.Normal);
  Step.Z=0;
 }
}
namespace {
const TCHAR* Titles[]={TEXT("Прилавок"),TEXT("Окно"),TEXT("За прилавком"),TEXT("Вход"),TEXT("Потолок"),TEXT("Фасад"),TEXT("Полки"),TEXT("Инструменты"),TEXT("Светильники"),TEXT("Всё на места")};
struct FViewBar {
 float W,Left,Top,H,Scale;
 FViewBar(int X,int Y){
  Scale=FMath::Clamp(X/1100.f,.75f,1.8f);W=FMath::Min((X-20.f)/10.f,115*Scale);
  H=34*Scale;Left=(X-10*W)*.5f;Top=Y-H-16*Scale;
 }
 int Hit(FVector2D P)const{
  return P.Y>=Top && P.Y<=Top+H && P.X>=Left && P.X<Left+10*W ? FMath::FloorToInt((P.X-Left)/W):-1;
 }
};
}
void ALavkaEye::SetupActions(){
 for(TActorIterator<AStaticMeshActor> It(GetWorld());It;++It){
  auto* A=*It;
  for(FName Kind:{FName("LV_Vine"),FName("LV_Ring"),FName("LV_Drawer"),FName("LV_Shutter"),FName("LV_Inspect")}){
   if(!A->ActorHasTag(Kind))continue;
   FAction State;
   if(Kind=="LV_Inspect")bHasInspection=true;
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
 if(IsInspecting()){InspectPointer(P,Pressed,Released);return;}
 if(Pressed){
  Pending=true;Drag=false;DownAt=Previous=P;PressTarget=PickAt(P);
 }
 if(Pending&&(P-DownAt).SizeSquared()>25.){
  Drag=true;Pending=false;Previous=DownAt;Hint=0;PressTarget.Reset();
 }
 Prompt.Reset();
 if(Drag){
  int X=0,Y=0;
  if(auto* PC=Cast<APlayerController>(GetController()))PC->GetViewportSize(X,Y);
  if(X>0&&Y>0){
   const float Speed=Lens(float(X)/Y)/Y;
   TurnView(-(P.X-Previous.X)*Speed,(P.Y-Previous.Y)*Speed);
  }
 }else{
  if(!P.Equals(Previous,.1))Hint=4.5f;
  auto* A=PickAt(P);
  if(A){
   const FAction& S=Actions.FindChecked(A);
   if(S.Elapsed<0){
    if(S.Kind=="LV_Inspect")Prompt=FString(TEXT("Осмотреть · "))+DisplayName(A);
    else if(S.Kind=="LV_Vine")Prompt=TEXT("Коснуться листьев");
    else if(S.Kind=="LV_Ring")Prompt=TEXT("Постучать");
    else if(S.Kind=="LV_Shutter")Prompt=S.Moved?TEXT("Закрыть заслонку"):TEXT("Открыть заслонку");
    else Prompt=S.InitiallyOpen!=S.Moved?TEXT("Задвинуть ящик"):TEXT("Выдвинуть ящик");
    if(Released&&Pending&&PressTarget.Get()==A){Trigger(A);Prompt.Reset();}
   }
  }
 }
 if(Released){Pending=Drag=false;PressTarget.Reset();}
 Previous=P;
}
void ALavkaEye::Trigger(AActor* Target){
 auto& S=Actions.FindChecked(Target);
 if(S.Elapsed>=0)return;
 if(S.Kind=="LV_Inspect"){Inspect(Cast<AStaticMeshActor>(Target));return;}
 S.Elapsed=0;
 if(S.Kind=="LV_Vine"){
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
 FWorkshopInput Input(PC);
 if(Input.Press(EKeys::R)){ResetItems();return;}
 if(IsInspecting()){InspectTick(PC,Dt);return;}
 if(Input.Press(EKeys::C)&&bHasInspection){
  Low=!Low;
  FVector At=GetActorLocation(); At.Z=Low?45.:Standing;
  SetActorLocation(At,false);
 }
 Hint=FMath::Max(0.f,Hint-Dt);
 int X=0,Y=0;PC->GetViewportSize(X,Y);
 if(X<32||Y<32)return;
 const FKey Numbers[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
 for(int i=0;i<9;++i)if(Input.Press(Numbers[i])){SelectView(i);return;}

 auto Axis=[&Input](FKey Plus,FKey Minus){return float(Input.Held(Plus))-float(Input.Held(Minus));};
 float Ratio=FMath::RadiansToDegrees(1.23f)*FMath::Min(.05f,Dt);
 float YawDelta=Ratio*Axis(EKeys::Right,EKeys::Left),PitchDelta=Ratio*Axis(EKeys::Up,EKeys::Down);
 FVector2D P;
 if(PC->GetMousePosition(P.X,P.Y)){
  const bool Press=Input.Press(EKeys::LeftMouseButton);
  const bool Release=Input.Release(EKeys::LeftMouseButton);
  const int Pick=FViewBar(X,Y).Hit(P);
  if(!Pending && !Drag && Hint>0 && Pick>=0){
   Prompt.Reset();
   if(Press){if(Pick==9)ResetItems();else SelectView(Pick);return;}
   if(!P.Equals(Previous,.1))Hint=4.5f;
   Previous=P;
  }else{
   if(!Press&&!Release&&!Input.Held(EKeys::LeftMouseButton))Pending=Drag=false;
   PointerSample(P,Press,Release);
  }
 }else{Pending=Drag=false;Prompt.Reset();}
 if(IsInspecting())return;
 if(YawDelta||PitchDelta)TurnView(YawDelta,PitchDelta);
 Navigate(Axis(EKeys::W,EKeys::S),Axis(EKeys::D,EKeys::A),FMath::Min(.1f,Dt));
}
void ALavkaHUD::DrawHUD(){
 Super::DrawHUD();
 auto* Eye=Cast<ALavkaEye>(GetOwningPawn());
 if(!Canvas||!Eye)return;
 FWorkshopPaint Painter{FGeometry(),nullptr,0,PlayerOwner,float(Canvas->SizeX),float(Canvas->SizeY),1.f,this};
 Painter.Draw(Eye);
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
 if(Eye->Hint<=0)return;
 const FViewBar Bar(SizeX,SizeY);
 float Fade=FMath::Min(Eye->Hint*3.f,1.f);
 auto* Font=GEngine->GetMediumFont();
 for(int i=0;i<10;i++){
  const float X=Bar.Left+i*Bar.W;
  bool Selected=Eye->Active==i;
  FString Label=i==9?TEXT("R"):FString::FromInt(i+1);
  if(Bar.W>=88)Label+=FString(TEXT("  "))+Titles[i];
  float Tw,Th;GetTextSize(Label,Tw,Th,Font,1);
  float S=FMath::Min(Bar.Scale,(Bar.W-9)/FMath::Max(Tw,1.f));
  DrawRect(Selected?FLinearColor(.61,.39,.18,.96*Fade):FLinearColor(.009,.013,.024,.88*Fade),X,Bar.Top,Bar.W-1,Bar.H);
  DrawText(Label,Selected?FLinearColor(.018,.012,.008,Fade):FLinearColor(.94,.82,.65,Fade),X+(Bar.W-Tw*S)*.5f,Bar.Top+(Bar.H-Th*S)*.5f,Font,S);
 }
}
