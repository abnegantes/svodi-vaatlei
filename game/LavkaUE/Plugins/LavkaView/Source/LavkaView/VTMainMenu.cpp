#include "VTMainMenu.h"
#include "VTSound.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "VTMenuFrames.h"
#include "Framework/Application/SlateApplication.h"
#include "LavkaView.h"
#if WITH_EDITOR
#include "HAL/IConsoleManager.h"
#include "UnrealClient.h"
// Inspect a single opening frame in PIE, without running the sequence.
static TAutoConsoleVariable<float> GVTPreview(TEXT("vt.OpeningPreview"),-1.f,
 TEXT("Set before starting PIE: -1 normal, 0 menu, 1..3 scene, 4 first vision. Use the decimal part for a fraction of a six-second preview window."));
#endif
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

namespace {
constexpr float FadeOut=.28f, FadeIn=.26f;
constexpr int32 BackIndex=3;
const FBox2f BackBounds(FVector2f(60,955),FVector2f(282,1025));
constexpr float TabEdges[]={500,744,1026,1450};
constexpr float InkComplete=2.f;
const FVector2f ContinueCenters[]={{1600,834},{1600,916},{320,868}};
const FVector2f ContinueSize(436,138);

constexpr int32 PageCount=3;
// The title, hit boxes and label artwork share one 1920 x 1080 reference frame.
struct FOpeningFrame {
 float Scale;
 FVector2f Offset;
 explicit FOpeningFrame(const FGeometry& G):FOpeningFrame(FVector2f(G.GetLocalSize())){}
 explicit FOpeningFrame(FVector2f Size){
  Scale=FMath::Max(.0001f,FMath::Min(Size.X/1920.f,Size.Y/1080.f));
  Offset=(Size-FVector2f(1920,1080)*Scale)*.5f;
 }
 bool OnContinue(FVector2f Local,int32 Page)const{
  const FVector2f Delta=(Local-Offset)/Scale-ContinueCenters[Page-1];
  return FMath::Abs(Delta.X)<168 && FMath::Abs(Delta.Y)<45;
 }
 int32 Hit(const FGeometry& G,const FPointerEvent& E,bool About,bool Settings)const{
  return Hit(FVector2f(G.AbsoluteToLocal(E.GetScreenSpacePosition())),About,Settings);
 }
 int32 Hit(FVector2f Local,bool About,bool Settings)const{
  const FVector2f Pt=(Local-Offset)/Scale;
  if(Settings){
   for(int I=0;I<4;++I)
    if(FMath::Abs(Pt.X-500)<(I==3?179:325)&&FMath::Abs(Pt.Y-(515+119*I))<47)return I;
   return INDEX_NONE;
  }
  if(About){
   if(FVTBackButton::Hit(Pt,BackBounds))return BackIndex;
   if(Pt.Y>=208&&Pt.Y<285)
    for(int32 i=0;i<3;i++)if(Pt.X>=TabEdges[i]&&Pt.X<TabEdges[i+1])return i;
   return INDEX_NONE;
  }
  if(FMath::Abs(Pt.X-500)>179)return INDEX_NONE;
  if(FMath::Abs(Pt.Y-534)<45)return 0;
  if(FMath::Abs(Pt.Y-660)<45)return 1;
  if(FMath::Abs(Pt.Y-786)<45)return 2;
  return INDEX_NONE;
 }
};
}
bool UVTMainMenu::InitializeOpening(){
 if(!InkMaterial||Illustrations.Num()!=PageCount||Captions.Num()!=PageCount||Choices.Num()!=2)return false;
 for(int32 i=0;i<PageCount;i++)if(!Illustrations[i]||!Captions[i])return false;
 if(!Choices[0]||!Choices[1])return false;
 // Both copper plates and the title must be ready before drawing live text.
 if(FApp::CanEverRender()){
  for(UTexture2D* Art:Choices){
#if WITH_EDITOR
   Art->BlockOnAnyAsyncBuild();
#endif
   Art->WaitForPendingInitOrStreaming();
  }
 }

 for(int i=0;i<PageCount;i++){
  auto* Slide=UMaterialInstanceDynamic::Create(InkMaterial,this);
  Slide->SetTextureParameterValue(TEXT("Art"),Illustrations[i]);
  Slide->SetTextureParameterValue(TEXT("Printed"),Captions[i]);
  Slide->SetScalarParameterValue(TEXT("Mural"),i==1?1.f:0.f);
  Slide->SetScalarParameterValue(TEXT("LeftSide"),i==2?1.f:0.f);
  Slide->SetScalarParameterValue(TEXT("Seconds"),0.f);
  Slides.Add(Slide);
 }
 Screen.DrawAs=Labels.DrawAs=ESlateBrushDrawType::Image;
 // Keep frame zero visible while Electra starts or editor shaders compile.
 auto* Poster=LoadObject<UTexture2D>(nullptr,TEXT("/Game/VT/UI/Opening/T_VT_Title.T_VT_Title"));
 Screen.SetResourceObject(Poster);
 Select(0);
#if PLATFORM_MAC
 NativeMovie=FVTMenuFrames::Create(FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Movies/VT/Kromka-Wind.ivf")));
 if(NativeMovie){
  auto* Image=UTexture2D::CreateTransient(1672,940,PF_B8G8R8A8);
  Image->SRGB=true;
  Image->NeverStream=true;
  Image->UpdateResource();
  Video.DrawAs=ESlateBrushDrawType::Image;
  Video.SetResourceObject(Image);
  return true;
 }
#endif
 Movie=NewObject<UMediaPlayer>(this);
#if PLATFORM_MAC
 // Avoid the AVF CoreVideo texture cache teardown path when leaving PIE.
 Movie->SetDesiredPlayerName(FName(TEXT("ElectraPlayer")));
#endif
 Movie->PlayOnOpen=true;
 Movie->SetLooping(true);
 Frames=NewObject<UMediaTexture>(this);
 Frames->NewStyleOutput=true;
 Frames->SetMediaPlayer(Movie);
 Frames->UpdateResource();
 // Use the media texture directly as in the vision player. Keep the
 // poster in its own brush while the decoder prepares the first frame.
 Video.DrawAs=ESlateBrushDrawType::Image;
 Video.SetResourceObject(Frames);
 OpenVideo();
 return true;
}
void UVTMainMenu::OpenVideo(){
 LastProgress=FPlatformTime::Seconds();
 VideoBlend=0;VideoStartedAt=0;LastPosition=-1;
 const FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Movies/VT/Kromka-Wind.mp4"));
 if(!Movie->OpenFile(File))UE_LOG(LogTemp,Warning,TEXT("VT opening: movie unavailable, using poster"));
}
void UVTMainMenu::UpdateVideo(double Now){
#if PLATFORM_MAC
 if(NativeMovie){
  if(NativeMovie->Next(CastChecked<UTexture2D>(Video.GetResourceObject()),Now,LastPosition)&&!VideoStartedAt)VideoStartedAt=Now;
  if(VideoStartedAt)VideoBlend=FMath::SmoothStep(0.f,.3f,float(Now-VideoStartedAt));
  return;
 }
#endif
 if(!Movie||!Frames)return;
 const double At=Movie->GetTime().GetTotalSeconds();
 if(Movie->IsPlaying()&&Frames->GetSurfaceWidth()>8&&At>0&&At!=LastPosition){
  if(!VideoStartedAt){
   VideoStartedAt=Now;
   Movie->SetLooping(true);
  }
  LastProgress=Now;LastPosition=At;
 }
 if(VideoStartedAt)VideoBlend=FMath::SmoothStep(0.f,.3f,float(Now-VideoStartedAt));
 if(Now-LastProgress>5.0&&FSlateApplication::Get().IsActive()){
  if(Movie->IsPaused()&&Movie->Play()){LastProgress=Now;return;}
  Movie->Close();OpenVideo();
 }
}
void UVTMainMenu::StopVideo(){
#if PLATFORM_MAC
 NativeMovie.Reset();
#endif
 VideoStartedAt=0;
 if(Movie){Movie->Close();Movie=nullptr;}
 if(Frames){Frames->SetMediaPlayer(nullptr);Frames=nullptr;}
 Video.SetResourceObject(nullptr);VideoBlend=0;
}
void UVTMainMenu::Shutdown(){
 StopVideo();
 ContinueArt.Reset();
 Screen.SetResourceObject(nullptr);
 Labels.SetResourceObject(nullptr);
 Slides.Reset();
 AboutArt.Reset();
 BackButton.Reset();
}
void UVTMainMenu::Select(int32 Index){
 if(Index<0||Index>2)return;
 Selection=Index;
 Labels.SetResourceObject(Choices[Index==2?0:Index]);
}
bool UVTMainMenu::LoadAbout(){
 if(AboutArt.Num())return true;
 const TCHAR* Names[]={TEXT("About1"),TEXT("About2"),TEXT("About3"),TEXT("AboutBackground")};
 for(const TCHAR* Name:Names){
  const FString Path=FString::Printf(TEXT("/Game/VT/UI/Opening/T_VT_%s.T_VT_%s"),Name,Name);
  auto* Tex=LoadObject<UTexture2D>(nullptr,*Path);
  if(!Tex){
   UE_LOG(LogTemp,Error,TEXT("VT About missing %s"),*Path);
   AboutArt.Reset();
   return false;
  }
  auto& Brush=AboutArt.AddDefaulted_GetRef();
  Brush.DrawAs=ESlateBrushDrawType::Image;
  Brush.SetResourceObject(Tex);
 }
 if(!BackButton.Load()){AboutArt.Reset();return false;}
 return true;
}
void UVTMainMenu::ConfirmChoice(int32 Index){
 if(Page||bAboutOpen||TransitionStart>=0)return;
 if(Index==2){
  VTPlay(this,EVTSound::Click);SettingsOpen=true;SettingIndex=0;return;
 }
 if(Index==0){VTPlay(this,EVTSound::Click);OnNewGameRequested.Broadcast();return;}
 if(Index!=1||!LoadAbout())return;
 Select(1);
 VTPlay(this,EVTSound::Click);
 TargetAbout=true;
 TransitionStart=FPlatformTime::Seconds();
}
void UVTMainMenu::BackToMenu(){
 if(!bAboutOpen||TransitionStart>=0)return;
 VTPlay(this,EVTSound::Click);
 TargetAbout=false;
 TransitionStart=FPlatformTime::Seconds();
}
void UVTMainMenu::UpdateMenuFade(double Now){
 if(TransitionStart<0)return;
 const float Age=float(Now-TransitionStart);
 if(Age<FadeOut){Fade=FMath::SmoothStep(0.f,FadeOut,Age);return;}
 if(bAboutOpen!=TargetAbout){
  bAboutOpen=TargetAbout;
  AboutTab=PreviousTab=0;
  bBackFocused=false;
  Hovered=INDEX_NONE;
  if(Movie){if(bAboutOpen)Movie->Pause();else Movie->Play();}
  UE_LOG(LogTemp,Display,TEXT("VT About: %s"),bAboutOpen?TEXT("open"):TEXT("closed"));
 }
 Fade=1.f-FMath::SmoothStep(FadeOut,FadeOut+FadeIn,Age);
 if(Age>=FadeOut+FadeIn)TransitionStart=-1;
}
void UVTMainMenu::SelectAboutTab(int32 Index){
 if(!bAboutOpen||TransitionStart>=0||Index<0||Index>=3||Index==AboutTab)return;
 VTPlay(this,EVTSound::Click);
 PreviousTab=AboutTab;
 AboutTab=Index;
 TabChanged=FPlatformTime::Seconds();
 UE_LOG(LogTemp,Display,TEXT("VT About: tab %d"),Index+1);
}
void UVTMainMenu::StepChoice(bool Up){
 if(SettingsOpen)SettingIndex=(SettingIndex+(Up?3:1))%4;
 else Select((Selection+(Up?2:1))%3);
}
void UVTMainMenu::LeaveSettings(){
 SettingsOpen=false;Select(2);VTPlay(this,EVTSound::Click);
}
void UVTMainMenu::SettingsKey(FKey Key){
 if(Key==EKeys::BackSpace||Key==EKeys::Escape)LeaveSettings();
 else if(Key==EKeys::Up||Key==EKeys::W)StepChoice(true);
 else if(Key==EKeys::Down||Key==EKeys::S)StepChoice(false);
 else if(Key==EKeys::Enter||Key==EKeys::SpaceBar)Activate(SettingIndex);
}
void UVTMainMenu::UpdateHover(int32 Index){
 if(SettingsOpen){if(Index>=0&&Index<4)SettingIndex=Index;return;}
 if(!bAboutOpen){Select(Index);return;}
 bBackFocused=false;
 Hovered=Index;
}
void UVTMainMenu::Activate(int32 Index){
 if(Page||TransitionStart>=0||Index==INDEX_NONE)return;
 if(LastActivation==GFrameCounter)return;
 LastActivation=GFrameCounter;
 UpdateHover(Index);
 if(SettingsOpen){
  if(Index==3)LeaveSettings();
  else if(Index>=0&&Index<3){
   if(auto* Audio=VTSound(this))Audio->Toggle(static_cast<UVTSound::Channel>(Index));
   VTPlay(this,EVTSound::Click);
  }
  return;
 }
 if(!bAboutOpen)ConfirmChoice(Index);
 else if(Index==BackIndex)BackToMenu();
 else SelectAboutTab(Index);
}
// PIE may route a press to the viewport rather than the focused Slate child.
// Both paths use the same frame and idempotent actions.
void UVTMainMenu::PollPointer(APlayerController* PC){
 int32 W=0,H=0;
 PC->GetViewportSize(W,H);
 FVector2f Pt;
 if(W<=0||H<=0||!PC->GetMousePosition(Pt.X,Pt.Y))return;
 auto* Controller=Cast<AVTWorkshopController>(PC);
 bool Press=PC->WasInputKeyJustPressed(EKeys::LeftMouseButton)||(Controller&&Controller->Pressed(EKeys::LeftMouseButton));
 if(Pt==PreviousPointer&&!Press)return;
 PreviousPointer=Pt;
 const int32 Index=FOpeningFrame(FVector2f(W,H)).Hit(Pt,bAboutOpen,SettingsOpen);
 UpdateHover(Index);
 if(Press)Activate(Index);
}
void UVTMainMenu::StartIntro(){
 if(Page||bAboutOpen||TransitionStart>=0)return;
 AboutArt.Reset();
 BackButton.Reset();
 StartedAt=FPlatformTime::Seconds();
 ShowPage(1);
 StopVideo();
}
void UVTMainMenu::ShowPage(int32 Index){
 if(!Page){ContinueArt.Load(TEXT("Continue"));ForceVolatile(true);}
 Page=Index;
 StartedAt=LastTickAt=FPlatformTime::Seconds();
 LeavingAt=-1;
 ContinuePointerHit.Reset();
 ContinueAlpha=ContinueHover=0;
 Fade=1;
 Slides[Page-1]->SetScalarParameterValue(TEXT("Seconds"),0.f);
 Screen.SetResourceObject(Slides[Page-1]);
 UE_LOG(LogTemp,Display,TEXT("VT opening: page %d"),Page);
}
void UVTMainMenu::HandleAboutKey(const FKey& Key){
 if(Key==EKeys::Down||Key==EKeys::S||Key==EKeys::Up||Key==EKeys::W){
  Hovered=INDEX_NONE;
  bBackFocused=Key==EKeys::Down||Key==EKeys::S;
  UE_LOG(LogTemp,Display,TEXT("VT About: focus %s, tab %d"),bBackFocused?TEXT("Back"):TEXT("tabs"),AboutTab+1);
 }else if(Key==EKeys::BackSpace||Key==EKeys::Escape){
  BackToMenu();
 }else if(Key==EKeys::Enter||Key==EKeys::SpaceBar){
  if(bBackFocused)BackToMenu();
 }else if(!bBackFocused){
  Hovered=INDEX_NONE;
  if(Key==EKeys::Left||Key==EKeys::A)SelectAboutTab((AboutTab+2)%3);
  else if(Key==EKeys::Right||Key==EKeys::D)SelectAboutTab((AboutTab+1)%3);
 }
}
bool UVTMainMenu::ContinueIntro(){
 if(!Page||ContinueAlpha<=0||LeavingAt>=0)return false;
 VTPlay(this,EVTSound::Page);
 LeavingAt=FPlatformTime::Seconds();
 return true;
}
FReply UVTMainMenu::NativeOnKeyDown(const FGeometry& G,const FKeyEvent& E){
 const FKey Key=E.GetKey();
 if(TransitionStart>=0)return FReply::Handled();
 if(SettingsOpen){if(!E.IsRepeat())SettingsKey(Key);return FReply::Handled();}
 if(bAboutOpen){
  if(!E.IsRepeat())HandleAboutKey(Key);
  return FReply::Handled();
 }
 if(Key==EKeys::Up||Key==EKeys::Down||Key==EKeys::W||Key==EKeys::S){
  if(!Page&&!E.IsRepeat())StepChoice(Key==EKeys::Up||Key==EKeys::W);
  return FReply::Handled();
 }
 if(Key==EKeys::Enter||Key==EKeys::SpaceBar){
  if(!E.IsRepeat()){if(Page)ContinueIntro();else Activate(Selection);}
  return FReply::Handled();
 }
 return Super::NativeOnKeyDown(G,E);
}
FReply UVTMainMenu::NativeOnMouseMove(const FGeometry& G,const FPointerEvent& E){
 if(Page){
  const FVector2f Local(G.AbsoluteToLocal(E.GetScreenSpacePosition()));
  if(!E.GetCursorDelta().IsNearlyZero())ContinuePointerHit=FOpeningFrame(G).OnContinue(Local,Page);
 }else if(TransitionStart<0&&!E.GetCursorDelta().IsNearlyZero())UpdateHover(FOpeningFrame(G).Hit(G,E,bAboutOpen,SettingsOpen));
 return FReply::Handled();
}
void UVTMainMenu::NativeOnMouseLeave(const FPointerEvent& E){
 Hovered=INDEX_NONE;
 if(Page)ContinuePointerHit=false;
 Super::NativeOnMouseLeave(E);
}
FReply UVTMainMenu::NativeOnMouseButtonDown(const FGeometry& G,const FPointerEvent& E){
 if(Page&&E.GetEffectingButton()==EKeys::LeftMouseButton){
  if(FOpeningFrame(G).OnContinue(FVector2f(G.AbsoluteToLocal(E.GetScreenSpacePosition())),Page))ContinueIntro();
 }else if(!Page&&TransitionStart<0&&E.GetEffectingButton()==EKeys::LeftMouseButton){
  const int32 Index=FOpeningFrame(G).Hit(G,E,bAboutOpen,SettingsOpen);
  Activate(Index);
 }
 return FReply::Handled();
}
bool UVTMainMenu::UpdateContinueHover(double Now){
 // Once Slate has routed movement to the widget, that event owns hover.
 // Poll only for a stationary cursor when a new page first appears.
 bool Hover=false;
 if(ContinuePointerHit.IsSet()){
  Hover=ContinuePointerHit.GetValue();
 }else if(FSlateApplication::IsInitialized()){
  const FGeometry& G=GetCachedGeometry();
  if(G.GetLocalSize().X>0&&G.GetLocalSize().Y>0){
   const FVector2f Local(G.AbsoluteToLocal(FSlateApplication::Get().GetCursorPos()));
   Hover=FOpeningFrame(G).OnContinue(Local,Page);
  }
 }
 const float Previous=ContinueHover;
 ContinueHover=FVTBackButton::BlendHover(Previous,Hover,float(Now-LastTickAt));
 LastTickAt=Now;
#if WITH_EDITOR
 if(Previous!=ContinueHover&&(ContinueHover==0.f||ContinueHover==1.f))
  UE_LOG(LogTemp,Verbose,TEXT("VT intro %d Continue hover %.0f"),Page,ContinueHover);
#endif
 return Hover;
}
bool UVTMainMenu::Advance(){
#if WITH_EDITOR
 float Preview=GVTPreview.GetValueOnGameThread();
 if(FParse::Param(FCommandLine::Get(),TEXT("VTMotionCheck"))){
  static const double Start=FPlatformTime::Seconds();
  static int32 Step=0;
  static const double Times[]={4,6,9,13,22,25,26,27,28,29,30,31,32};
  static const float Samples[]={0,0,0,0,0,0,1.08f,1.15f,1.23f,1.4f,2.4f,3.4f,1.4f};
  if(Step<UE_ARRAY_COUNT(Times)&&FPlatformTime::Seconds()-Start>=Times[Step]){
   UE_LOG(LogTemp,Display,TEXT("VT_MOTION %d time=%.3f blend=%.3f"),Step,LastPosition,VideoBlend);
   FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Motion%d.png"),Step),true,false);
   Step++;
  }
  if(Step>0)Preview=Samples[Step-1];
 }
 if(Preview>=4.f)return true;
 if(Preview>=1.f){
  const int32 Target=FMath::FloorToInt(Preview);
  if(Page!=Target){
   if(Page==0){StartedAt=FPlatformTime::Seconds();StopVideo();}
   ShowPage(Target);
  }
  const float Sample=(Preview-Target)*6.f;
  Slides[Page-1]->SetScalarParameterValue(TEXT("Seconds"),Sample);
  ContinueAlpha=FMath::SmoothStep(InkComplete,InkComplete+.24f,Sample);
  LeavingAt=-1;
  UpdateContinueHover(FPlatformTime::Seconds());
  Fade=0;
  return false;
 }

#endif
 const double Now=FPlatformTime::Seconds();
 if(Page==0){
  UpdateMenuFade(Now);
  if(TransitionStart>=0)return false;
  if(auto* Owner=GetOwningPlayer())PollPointer(Owner);
  if(Page||TransitionStart>=0)return false;
  if(bAboutOpen){
   if(auto* PC=GetOwningPlayer()){
    for(const FKey& Key:{EKeys::Down,EKeys::S,EKeys::Up,EKeys::W,EKeys::Left,EKeys::A,
                         EKeys::Right,EKeys::D,EKeys::BackSpace,EKeys::Enter,EKeys::SpaceBar}){
     if(PC->WasInputKeyJustPressed(Key))HandleAboutKey(Key);
    }
   }
   return false;
  }
  UpdateVideo(Now);
  if(auto* PC=GetOwningPlayer()){
   auto Press=[PC](FKey Key){return PC->WasInputKeyJustPressed(Key);};
   if(SettingsOpen){
    for(const FKey& Key:{EKeys::Up,EKeys::Down,EKeys::W,EKeys::S,EKeys::Enter,EKeys::SpaceBar,EKeys::BackSpace})
     if(Press(Key))SettingsKey(Key);
    return false;
   }
   if(Press(EKeys::Up)||Press(EKeys::Down)||Press(EKeys::W)||Press(EKeys::S))StepChoice(Press(EKeys::Up)||Press(EKeys::W));
   if(Press(EKeys::Enter)||Press(EKeys::SpaceBar))Activate(Selection);
  }
  return false;
 }
 // Cold editor runs can compile the ink shader after the opening has begun.
 // Hold the clean forest plate and defer both ink and the Continue hit box.
 if(Page==1&&LeavingAt<0&&ContinueAlpha==0){
  if(InkMaterial->IsCompiling()){
   Screen.SetResourceObject(Illustrations[0]);
   Fade=1.f-FMath::SmoothStep(0.f,FadeIn,float(Now-StartedAt));
   LastTickAt=Now;
   return false;
  }
  if(Screen.GetResourceObject()==Illustrations[0].Get()){
   Screen.SetResourceObject(Slides[0]);
   StartedAt=Now-FMath::Min(double(FadeIn),Now-StartedAt);
  }
 }
 const float T=float(Now-StartedAt);
 Slides[Page-1]->SetScalarParameterValue(TEXT("Seconds"),FMath::Min(InkComplete,T));
 if(LeavingAt>=0){
  Fade=FMath::SmoothStep(0.f,FadeOut,float(Now-LeavingAt));
  if(Fade>=1){
   if(Page==PageCount)return true;
   ShowPage(Page+1);
  }
  return false;
 }
 Fade=1.f-FMath::SmoothStep(0.f,FadeIn,T);
 const bool Hover=UpdateContinueHover(Now);
 // Only accept input after the control has already been shown for a frame.
 if(ContinueAlpha>0){
  if(auto* PC=GetOwningPlayer()){
   if((Hover&&PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))||
      PC->WasInputKeyJustPressed(EKeys::Enter)||PC->WasInputKeyJustPressed(EKeys::SpaceBar))ContinueIntro();
  }
 }
 ContinueAlpha=FMath::SmoothStep(InkComplete,InkComplete+.24f,T);
 return false;
}
int32 UVTMainMenu::NativePaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& C,FSlateWindowElementList& List,int32 Layer,const FWidgetStyle& Style,bool Enabled)const{
 Layer=Super::NativePaint(Args,G,C,List,Layer,Style,Enabled);
 const FOpeningFrame Frame(G);
 const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
 FSlateDrawElement::MakeBox(List,++Layer,G.ToPaintGeometry(),White,ESlateDrawEffect::None,FLinearColor::Black);
 auto Box=[&](const FSlateBrush& Brush,float X,float Y,float W,float H,float Alpha=1.f){
  const auto Geo=G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(Frame.Scale,Frame.Offset+FVector2f(X,Y)*Frame.Scale));
  FSlateDrawElement::MakeBox(List,++Layer,Geo,&Brush,ESlateDrawEffect::None,FLinearColor(1,1,1,Alpha));
 };
 if(!Page&&bAboutOpen){
  // Use the typeset plates at their original coordinates. Replace the baked
  // button with clean wood before drawing either transparent button state.
  auto Region=[&](int32 Id,float X,float Y,float W,float H,float Alpha=1.f){
   FSlateBrush Part=AboutArt[Id];
   Part.SetUVRegion(FBox2f(FVector2f(X/1920,Y/1080),FVector2f((X+W)/1920,(Y+H)/1080)));
   Box(Part,X,Y,W,H,Alpha);
  };
  const float Mix=FMath::SmoothStep(0.f,.14f,float(FPlatformTime::Seconds()-TabChanged));
  if(Mix<1)Box(AboutArt[PreviousTab],0,0,1920,1080);
  Box(AboutArt[AboutTab],0,0,1920,1080,Mix);
  if(Hovered>=0&&Hovered<3&&Hovered!=AboutTab){
   const float X=TabEdges[Hovered];
   Region(Hovered,X,208,TabEdges[Hovered+1]-X,77);
  }
  Region(3,44,931,254,116);
  Box(BackButton.Brush(Hovered==BackIndex,bBackFocused),BackBounds.Min.X,BackBounds.Min.Y,
      BackBounds.GetSize().X,BackBounds.GetSize().Y);
 }else{
  if(Page||VideoBlend<1.f)Box(Screen,0,0,1920,1080);
  if(!Page&&VideoBlend>0)Box(Video,0,0,1920,1080,VideoBlend);
  if(!Page){
   // Sample only the edges and plain enamel from the original two button states.
   auto Slice=[&](int Art,float U,float V,float Width,float Height,float X,float Y,float DestWidth){
    FSlateBrush Part=Labels;Part.SetResourceObject(Choices[Art]);
    Part.SetUVRegion(FBox2f({U/800,V/560},{(U+Width)/800,(V+Height)/560}));
    Box(Part,X,Y,DestWidth,Height);
   };
   static const auto Font=MakeShared<FCompositeFont>(NAME_None,FPaths::ProjectContentDir()/TEXT("VT/UI/Fonts/FF_VT_CormorantGaramond_SemiBold.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
   auto Button=[&](float Y,float Width,const FString& Title,bool Hot){
    const int Art=Hot?0:1;
    const float X=500-Width*.5f;
    Slice(Art,190,280,119,145,X-31,Y-74,119);
    Slice(Art,309,280,4,145,X+88,Y-74,Width-176);
    Slice(Art,491,280,119,145,X+Width-88,Y-74,119);
    const FSlateFontInfo Face(Font,30);
    const FVector2f Size(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Title,Face));
    const auto Pos=Frame.Offset+(FVector2f(500,Y)-Size*.5f)*Frame.Scale;
    FSlateDrawElement::MakeText(List,++Layer,G.ToPaintGeometry(Size,FSlateLayoutTransform(Frame.Scale,Pos)),Title,Face,ESlateDrawEffect::None,Hot?FLinearColor(1,.87f,.52f):FLinearColor(1,.59f,.27f));
   };
   if(SettingsOpen){
    Slice(0,0,0,800,258,100,180,800);
    const TCHAR* Names[]={TEXT("Озвучка персонажей"),TEXT("Фоновая музыка"),TEXT("Фоновые звуки")};
    const auto* Audio=VTSound(this);
    for(int I=0;I<3;++I){
     const bool On=Audio&&Audio->IsOn(static_cast<UVTSound::Channel>(I));
     Button(515+119*I,650,FString(Names[I])+(On?TEXT("   ·   Вкл"):TEXT("   ·   Выкл")),SettingIndex==I);
    }
    Button(872,358,TEXT("Назад"),SettingIndex==3);
   }else{
    if(Selection!=2)Box(Labels,100,180,800,560);
    else{
     Slice(1,0,0,800,417,100,180,800);
     Slice(0,0,417,800,143,100,597,800);
    }
    Button(786,358,TEXT("Настройки"),Selection==2);
   }
  }
  else if(ContinueAlpha>0){
   const FVector2f Pos=ContinueCenters[Page-1]-ContinueSize*.5f;
   const auto ButtonGeo=G.ToPaintGeometry(ContinueSize,FSlateLayoutTransform(Frame.Scale,Frame.Offset+Pos*Frame.Scale));
   ContinueArt.PaintContinue(List,Layer,ButtonGeo,ContinueAlpha,ContinueHover);
  }
 }
 if(Fade>0)FSlateDrawElement::MakeBox(List,++Layer,G.ToPaintGeometry(),White,ESlateDrawEffect::None,FLinearColor(0,0,0,Fade));
 return Layer;
}
