#include "LavkaView.h"
#include "VTSound.h"
#include "VTDialogueLayout.h"
#include "Components/StaticMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "TextureResource.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/AmbientSound.h"
#include "InputCoreTypes.h"
#include "HAL/IConsoleManager.h"

namespace {
constexpr double FrontX=398.,RearX=-186.,RearY=-165.;
UStaticMeshComponent* Plane(ALavkaEye* Owner,FVector Location,double Width,double Height,UMaterialInterface* Material){
 auto* Mesh=NewObject<UStaticMeshComponent>(Owner);
 Mesh->SetMobility(EComponentMobility::Movable);
 Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Mesh->SetGenerateOverlapEvents(false);
 Mesh->SetCastShadow(false);
 Mesh->SetVisibility(false);
 Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")));
 Mesh->SetMaterial(0,Material);
 Mesh->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXY(FVector::RightVector,-FVector::UpVector).ToQuat(),Location,FVector(Width/100.,Height/100.,1)));
 Mesh->RegisterComponent();
 return Mesh;
}
}

void ALavkaEye::StopReception(){
 CancelVine();
 if(auto* Audio=VTSound(this))Audio->SetDialogue(false);
 bReception=false;
 Change=EChange::None;Curtain=DayNotice=0;
 CancelPointer();
 if(IsInspecting())CloseInspection();
 CloseHatch();
 if(RestGlow)UpdateDoors();
 GuestMask.Empty();
 AthanorPortrait.SetResourceObject(nullptr);
 if(WindowMaterial)WindowMaterial->ClearParameterValues();
 for(TActorIterator<AAmbientSound> It(GetWorld());It;++It)
  if(It->ActorHasTag("LV_Knock"))It->GetAudioComponent()->Stop();
}

void ALavkaEye::BeginReception(UVTRunSession* Session){
 TreatmentRulesSeen=false;
 if(auto* PC=Cast<AVTWorkshopController>(GetController());PC&&PC->RootWidget){
  PC->RootWidget->CloseGuide();
  PC->RootWidget->GuideSeen=false;
 }
 RestoreRoomForNewRun();SelectView(0);
 RunSession=Session;
 bReception=true;
 Change=EChange::None;DayNotice=3;Curtain=0;
 DoorHover=DoorDown=EDoor::None;
 BackHovered=false;
 if(!RestGlow){
  DialogueBack.Load();
  auto LoadPanel=[](FSlateBrush& Brush,const TCHAR* Path,float V0,float V1){
   Brush.SetResourceObject(LoadObject<UTexture2D>(nullptr,Path));
   Brush.DrawAs=ESlateBrushDrawType::Image;
   Brush.SetUVRegion(FBox2f({0,V0},{1,V1}));
  };
  LoadPanel(DialoguePaper,TEXT("/Game/VT/UI/Dialogue/T_VT_DialoguePaper.T_VT_DialoguePaper"),268.f/866,611.f/866);
  LoadPanel(DialogueInk,TEXT("/Game/VT/UI/Dialogue/T_VT_DialogueInk.T_VT_DialogueInk"),270.f/724,456.f/724);
  auto* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/VT/Art/Characters/M_VT_DoorGlow.M_VT_DoorGlow"));
  RestGlow=Plane(this,FVector(RearX,RearY,156.35),169.92,312.7,Glow);
  EntryGlow=Plane(this,FVector(FrontX,0,145.75),158.4,291.5,Glow);
  auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/VT/Art/Characters/M_VT_VisitorWindow.M_VT_VisitorWindow"));
  WindowMaterial=UMaterialInstanceDynamic::Create(Mat,this);
  WindowGuest=Plane(this,FVector(411,0,143),94.1667,113,WindowMaterial);
  // Keep the same visitor behind the counter while the dialogue panel overlays the room.
  const double Depth=125.;
  const double Unit=2*Depth*FMath::Tan(FMath::DegreesToRadians(29.5))/900.;
  const FQuat Facing=Station.GetRotation();
  const FVector Center=Station.GetLocation()+Facing.RotateVector(FVector(Depth,0,66*Unit));
  CounterGuest=Plane(this,Center,600*Unit,720*Unit,WindowMaterial);
  CounterGuest->SetWorldRotation(Facing*CounterGuest->GetComponentQuat());
 }
 UE_LOG(LogTemp,Display,TEXT("VT Day 1 reception started"));
}

ALavkaEye::EDoor ALavkaEye::DoorAt(FVector2D Pixel)const{
 const auto* PC=Cast<APlayerController>(GetController());
 FVector Start,Dir;
 if(!PC||!bReception||IsInspecting()||!Visits().CanRest()||!PC->DeprojectScreenPositionToWorld(Pixel.X,Pixel.Y,Start,Dir))return EDoor::None;
 const bool Rear=Dir.X<0;
 if(FMath::Abs(Dir.X)<.001||(!Rear&&!Visits().AtDoor()))return EDoor::None;
 const double T=((Rear?RearX:FrontX)-Start.X)/Dir.X;
 if(T<=0||T>1200)return EDoor::None;
 const FVector P=Start+Dir*T;
 const double Y=P.Y-(Rear?RearY:0),Z=FMath::Max(0.,P.Z-(Rear?179.:186.));
 if(P.Z<0||Y*Y+Z*Z>FMath::Square(Rear?67.:58.))return EDoor::None;
 FHitResult Hit;
 FCollisionQueryParams Params(SCENE_QUERY_STAT(VisitDoor),true,this);
 if(GetWorld()->LineTraceSingleByChannel(Hit,Start,P,ECC_Visibility,Params)){
  const auto* A=Hit.GetActor();
  if(!Rear&&A&&A->ActorHasTag("LV_Shutter"))return EDoor::Hatch;
  if(!A||!A->ActorHasTag("LV_Ring"))return EDoor::None;
 }
 if(Rear)return RunSession&&RunSession->CanRest()?EDoor::Rest:EDoor::None;
 if(FMath::Abs(Y)<15&&FMath::Abs(P.Z-161)<16)return EDoor::Hatch;
 return EDoor::Entry;
}

void ALavkaEye::BeginChange(EChange Next){
 if(Change!=EChange::None)return;
 if(auto* Audio=VTSound(this))Audio->SetDialogue(false);
 VTPlay(this,Next==EChange::Rest?EVTSound::Click:EVTSound::Door);
 Change=Next;ChangeAge=0;bSwitched=false;
 CancelPointer();DoorHover=DoorDown=EDoor::None;
 UE_LOG(LogTemp,Display,TEXT("VT transition %d"),int32(Next));
}

void ALavkaEye::CloseHatch(){
 for(auto& Pair:Actions){
  auto& S=Pair.Value;
  if(S.Kind!="LV_Shutter"||!Pair.Key.IsValid())continue;
  Pair.Key->SetActorTransform(S.Rest);
  S.Elapsed=-1;S.Moved=false;
 }
}

void ALavkaEye::Knock(){
 for(TActorIterator<AAmbientSound> It(GetWorld());It;++It){
  if(It->ActorHasTag("LV_Knock")){
   It->GetAudioComponent()->Play();
   UE_LOG(LogTemp,Display,TEXT("VT knock %s #%d at %.2f"),UTF8_TO_TCHAR(Visits().Current()->Id),Visits().Knocks,Visits().Seconds);
   break;
  }
 }
 if(Visits().Knocks==1){
  const FString Key=UTF8_TO_TCHAR(Visits().Current()->Character);
  const FString Path=FString::Printf(TEXT("/Game/VT/Art/Characters/%s/T_VT_%s.T_VT_%s"),*Key,*Key,*Key);
  auto* Guest=LoadObject<UTexture2D>(nullptr,*Path);
  if(!ensure(Guest))return;
  CacheGuestMask(Guest);
  if(WindowMaterial)WindowMaterial->SetTextureParameterValue("Guest",Guest);
 }
}

void ALavkaEye::UpdateDoors(){
 const bool Visible=bReception&&Change==EChange::None&&!IsInspecting();
 RestGlow->SetVisibility(Visible&&DoorHover==EDoor::Rest);
 EntryGlow->SetVisibility(Visible&&Visits().AtDoor()&&(Visits().Remind()||DoorHover==EDoor::Entry));
 // The shutter itself masks the visitor, including while it is moving.
 WindowGuest->SetVisibility(bReception&&Visits().AtDoor());
 CounterGuest->SetVisibility(bReception&&(Visits().AtCounter()||InDialogue()));
}

void ALavkaEye::CommitChange(){
 ResetSpeech();DialogueLine=INDEX_NONE;
 BackHovered=false;CloseHatch();SelectView(0);Reply=0;ReplyDown=INDEX_NONE;ReplyPulse=0;
 if(Change==EChange::Rest){
  if(!RunSession->TryRest())return;
  if(RunSession->InOfferings()){
   auto* PC=CastChecked<AVTWorkshopController>(GetController());
   PC->bUiBlocksWorldInput=true;
   PC->RootWidget->ShowOfferings(*RunSession);
  }
 }else if(Change==EChange::Invite){
  if(!RunSession->TryInviteVisitor())return;
  if(auto* Audio=VTSound(this))Audio->Speak(*RunSession,INDEX_NONE);
  UE_LOG(LogTemp,Display,TEXT("VT admitted %s"),UTF8_TO_TCHAR(Visits().Current()->Id));
 }else if(Change==EChange::Leave){
  if(!RunSession->TryEndVisit())return;
  if(!Visits().Current())DayNotice=5;
  UE_LOG(LogTemp,Display,TEXT("VT released, day %d slot %d"),Visits().Day,Visits().Slot);
 }
 if(!InDialogue()){
  GuestMask.Empty();AthanorPortrait.SetResourceObject(nullptr);
  if(WindowMaterial)WindowMaterial->ClearParameterValues();
 }
}

#if WITH_EDITOR
static TAutoConsoleVariable<float> VisitRate(TEXT("vt.VisitRate"),1.f,TEXT("PIE only: multiplier for waiting at the door (1 = normal)."));
#endif
bool ALavkaEye::ReceptionTick(APlayerController* PC,float Dt){
 if(!bReception)return false;
 DayNotice=FMath::Max(0.f,DayNotice-Dt);
 if(Change!=EChange::None){
  ChangeAge+=Dt;
  if(!bSwitched&&ChangeAge>=.32f){
   CommitChange();bSwitched=true;
   if(Visits().Phase==FVTVisitQueue::EPhase::Finished){
    bReception=false;Change=EChange::None;Curtain=DayNotice=0;
    UpdateDoors();
    // The controller presents the result on its next tick.
    return true;
   }
  }
  Curtain=1-FMath::SmoothStep(0.f,.44f,ChangeAge-.32f);
  if(ChangeAge<.32f)Curtain=FMath::SmoothStep(0.f,.32f,ChangeAge);
  if(ChangeAge>=.76f){Change=EChange::None;Curtain=0;}
  UpdateDoors();
  return true;
 }
 float Rate=1.f;
#if WITH_EDITOR
 Rate=FMath::Clamp(VisitRate.GetValueOnGameThread(),0.f,100.f);
#endif
 if(RunSession->AdvanceReception(Dt*Rate))Knock();
 UpdateDoors();
 if(!InDialogue())return false;
 ReplyPulse=FMath::Max(0.f,ReplyPulse-Dt);
 int32 W=0,H=0;PC->GetViewportSize(W,H);
 const FVTDialogueLayout Layout(W,H,IsGuestDialogue());
 FVector2D P;
 if(PC->GetMousePosition(P.X,P.Y)){
  if(!P.Equals(ReplyMouse,.1)){
   const int32 Row=Layout.Hit(P);
   BackHovered=Row==FVTDialogueLayout::BackIndex;
   if(Row!=INDEX_NONE)Reply=Row;
   else if(Reply==FVTDialogueLayout::BackIndex)Reply=0;
   ReplyMouse=P;
  }
  auto* VT=CastChecked<AVTWorkshopController>(PC);
  bool Press=VT->Pressed(EKeys::LeftMouseButton)||PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
  bool Release=VT->Released(EKeys::LeftMouseButton)||PC->WasInputKeyJustReleased(EKeys::LeftMouseButton);
  if(!Press&&!Release&&!VT->Held(EKeys::LeftMouseButton)&&!PC->IsInputKeyDown(EKeys::LeftMouseButton))ScrollHeld=false;
  if(Press||Release||ScrollHeld)PointerSample(P,Press,Release);
 }else {ScrollHeld=false;ReplyDown=INDEX_NONE;BackHovered=false;}
 if(!InDialogue())return true;
 auto Key=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
 if(SpeechMax>0){
  float Wheel=PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
  if(Wheel==0)Wheel=float(Key(EKeys::MouseScrollUp))-float(Key(EKeys::MouseScrollDown));
  if(Wheel)ScrollSpeech(Wheel>0?-1:1);
  if(Key(EKeys::PageDown))ScrollSpeech(FVTDialogueLayout::VisibleLines-1);
  if(Key(EKeys::PageUp))ScrollSpeech(1-FVTDialogueLayout::VisibleLines);
 }
 if(Key(EKeys::BackSpace)){SetConversation(false);return true;}
 if(Key(EKeys::Down)||Key(EKeys::S))Reply=Layout.Step(Reply,1);
 if(Key(EKeys::Up)||Key(EKeys::W))Reply=Layout.Step(Reply,-1);
 if(Key(EKeys::Enter)||Key(EKeys::SpaceBar))ReplyAt(Reply);
 return true;
}
void ALavkaEye::ReplyAt(int32 Index){
 if(!InDialogue())return;
 if(Index==FVTDialogueLayout::BackIndex){SetConversation(false);return;}
 if(Index==1){OpenPatientTreatment();return;}
 if(Index==3&&(DialogueLine==3||!*RunSession->CurrentDialogue()->Farewell)){
  BeginChange(EChange::Leave);
  return;
 }
 VTPlay(this,EVTSound::Click);
 ResetSpeech();DialogueLine=Index;
 RunSession->BookDialogue(Index);
 if(auto* Audio=VTSound(this))Audio->Speak(*RunSession,Index);
 ReplyPulse=.22f;
}

// Use the alpha of the resident UI texture so a click through the transparent
// margin can still reach a shelf. Only the current visitor needs a mask.
void ALavkaEye::CacheGuestMask(UTexture2D* Texture){
 GuestMask.Empty();
 AthanorPortrait.SetResourceObject(nullptr);
 auto* Data=Texture->GetPlatformData();
 if(!Data||Data->Mips.Num()==0||Data->PixelFormat!=PF_B8G8R8A8)return;
 auto& Mip=Data->Mips[0];
 if(Mip.BulkData.GetBulkDataSize()<int64(Mip.SizeX)*Mip.SizeY*4)return;
 const auto* Pixels=static_cast<const FColor*>(Mip.BulkData.LockReadOnly());
 if(Pixels){
  CacheAthanorPortrait(Pixels,Mip.SizeX,Mip.SizeY);
  GuestMask.Init(false,150*180);
  for(int Y=0;Y<180;++Y)for(int X=0;X<150;++X){
   int I=((Y*2+1)*Mip.SizeY/360)*Mip.SizeX+(X*2+1)*Mip.SizeX/300;
   GuestMask[Y*150+X]=Pixels[I].A>=85;
  }
 }
 Mip.BulkData.Unlock();
 if(!WindowMaterial||GuestMask.IsEmpty())return;
 // Distance to transparent pixels in the existing hit mask. Compute once per
 // visitor, then let the material animate the copper inside the silhouette.
 constexpr int Width=150,Height=180;
 TArray<float> Distance;
 Distance.SetNumUninitialized(Width*Height);
 for(int I=0;I<Distance.Num();++I)Distance[I]=GuestMask[I]?16.f:0.f;
 for(int Step:{1,-1}){
  for(int I=Step==1?0:Distance.Num()-1;I>=0&&I<Distance.Num();I+=Step){
   const int X=I%Width,Prev=I-Step*Width;
   float& D=Distance[I];
   if(D==0)continue;
   if(X-Step>=0&&X-Step<Width)D=FMath::Min(D,Distance[I-Step]+1.f);
   if(!Distance.IsValidIndex(Prev))continue;
   D=FMath::Min(D,Distance[Prev]+1.f);
   if(X>0)D=FMath::Min(D,Distance[Prev-1]+1.4142f);
   if(X+1<Width)D=FMath::Min(D,Distance[Prev+1]+1.4142f);
  }
 }
 TArray64<uint8> PixelsBGRA;
 PixelsBGRA.SetNumZeroed(Width*Height*4);
 for(int I=0;I<Distance.Num();++I){
  const float R=FMath::Max(0.f,Distance[I]-.5f)/4.2f;
  PixelsBGRA[4*I+3]=FMath::RoundToInt(255.f*FMath::Exp(-R*R));
 }
 if(auto* Rim=UTexture2D::CreateTransient(Width,Height,PF_B8G8R8A8,NAME_None,PixelsBGRA)){
  Rim->AddressX=TA_Clamp;Rim->AddressY=TA_Clamp;
  Rim->Filter=TF_Bilinear;
  Rim->UpdateResource();
  WindowMaterial->SetTextureParameterValue("GuestRim",Rim);
 }
}

bool ALavkaEye::GuestAt(FVector2D Pixel)const{
 if(!Visits().AtCounter()||!CounterGuest||!CounterGuest->IsVisible())return false;
 auto* PC=Cast<APlayerController>(GetController());
 FVector Start,Ray;
 if(!PC||!PC->DeprojectScreenPositionToWorld(Pixel.X,Pixel.Y,Start,Ray))return false;
 const auto& PlaneTransform=CounterGuest->GetComponentTransform();
 const auto N=PlaneTransform.GetUnitAxis(EAxis::Z);
 const double D=FVector::DotProduct(Ray,N);
 if(FMath::Abs(D)<.001)return false;
 const double T=FVector::DotProduct(PlaneTransform.GetLocation()-Start,N)/D;
 if(T<=0)return false;
 const FVector Point=Start+Ray*T;
 const FVector Local=PlaneTransform.InverseTransformPosition(Point);
 const double U=.5+Local.X*.01,V=.5+Local.Y*.01;
 if(U<0||U>=1||V<0||V>=1)return false;
 if(GuestMask.Num()&&!GuestMask[int32(V*180)*150+int32(U*150)])return false;
 return !GetWorld()->LineTraceTestByChannel(Start,Point,ECC_Visibility,FCollisionQueryParams(SCENE_QUERY_STAT(VisitGuest),true,this));
}

void ALavkaEye::SetConversation(bool Talking){
 const bool Changed=RunSession&&RunSession->SetTalking(Talking);
 if(!Changed)return;
 if(auto* Audio=VTSound(this))Audio->SetDialogue(Talking);
 VTPlay(this,EVTSound::Click);
 ResetSpeech();DialogueLine=INDEX_NONE;
 CancelPointer();GuestDown=false;BackHovered=false;ReplyDown=INDEX_NONE;ReplyPulse=0;Reply=0;
 if(Talking)SelectView(0);
 UpdateDoors();
 UE_LOG(LogTemp,Display,TEXT("VT guest %s talking=%d mask=%d"),UTF8_TO_TCHAR(Visits().Current()->Id),Talking,GuestMask.Num());
}
