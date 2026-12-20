#include "VTMainMenu.h"
#if WITH_EDITOR
#include "HAL/IConsoleManager.h"
// Inspect a single opening frame in PIE, without running the sequence.
static TAutoConsoleVariable<float> GVTPreview(TEXT("vt.OpeningPreview"),-1.f,
 TEXT("Set before starting PIE: -1 normal, 0 menu, 1..3 scene, 4 workshop. Use the decimal part for a fraction of the five-second scene."));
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
constexpr double PageSeconds=5.0;
constexpr int32 PageCount=3;
// The title, hit boxes and label artwork share one 1920 x 1080 reference frame.
struct FOpeningFrame {
 float Scale;
 FVector2f Offset;
 explicit FOpeningFrame(const FGeometry& G){
  const FVector2f Size(G.GetLocalSize());
  Scale=FMath::Max(.0001f,FMath::Min(Size.X/1920.f,Size.Y/1080.f));
  Offset=(Size-FVector2f(1920,1080)*Scale)*.5f;
 }
 int32 Hit(const FGeometry& G,const FPointerEvent& E)const{
  const FVector2f Pt=(FVector2f(G.AbsoluteToLocal(E.GetScreenSpacePosition()))-Offset)/Scale;
  if(FMath::Abs(Pt.X-330)>136)return INDEX_NONE;
  if(FMath::Abs(Pt.Y-531)<32)return 0;
  if(FMath::Abs(Pt.Y-598)<32)return 1;
  return INDEX_NONE;
 }
};
}
bool UVTMainMenu::InitializeOpening(){
 if(!TitleMaterial||!InkMaterial||Illustrations.Num()!=PageCount||Captions.Num()!=PageCount||Choices.Num()!=2)return false;
 for(int32 i=0;i<PageCount;i++)if(!Illustrations[i]||!Captions[i])return false;
 if(!Choices[0]||!Choices[1])return false;
 Title=UMaterialInstanceDynamic::Create(TitleMaterial,this);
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
 Screen.SetResourceObject(Title);
 Select(0);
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
 Title->SetTextureParameterValue(TEXT("MovieFrame"),Frames);
 const FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Movies/VT/Kromka-Wind.mp4"));
 if(!Movie->OpenFile(File))UE_LOG(LogTemp,Warning,TEXT("VT opening: movie unavailable, using poster"));
 return true;
}
void UVTMainMenu::StopVideo(){
 if(Movie){Movie->Close();Movie=nullptr;}
 if(Frames){Frames->SetMediaPlayer(nullptr);Frames=nullptr;}
 Title=nullptr;
}
void UVTMainMenu::Shutdown(){
 StopVideo();
 Screen.SetResourceObject(nullptr);
 Labels.SetResourceObject(nullptr);
 Slides.Reset();
}
void UVTMainMenu::Select(int32 Index){
 if(!Choices.IsValidIndex(Index))return;
 Selection=Index;
 Labels.SetResourceObject(Choices[Index]);
}
void UVTMainMenu::ConfirmChoice(int32 Index){
 if(Page!=0||Index!=0)return;
 OnNewGameRequested.Broadcast();
}
void UVTMainMenu::StartIntro(){
 if(Page!=0)return;
 StartedAt=FPlatformTime::Seconds();
 ShowPage(1);
 StopVideo();
}
void UVTMainMenu::ShowPage(int32 Index){
 Page=Index;
 Screen.SetResourceObject(Slides[Page-1]);
 UE_LOG(LogTemp,Display,TEXT("VT opening: page %d at %.3f"),Page,FPlatformTime::Seconds()-StartedAt);
}
FReply UVTMainMenu::NativeOnKeyDown(const FGeometry& G,const FKeyEvent& E){
 const FKey Key=E.GetKey();
 if(Key==EKeys::Up||Key==EKeys::Down||Key==EKeys::W||Key==EKeys::S){
  if(!Page&&!E.IsRepeat())Select(1-Selection);
  return FReply::Handled();
 }
 if(Key==EKeys::Enter||Key==EKeys::SpaceBar){
  if(!Page&&!E.IsRepeat())ConfirmChoice(Selection);
  return FReply::Handled();
 }
 return Super::NativeOnKeyDown(G,E);
}
FReply UVTMainMenu::NativeOnMouseMove(const FGeometry& G,const FPointerEvent& E){
 if(!Page&&!E.GetCursorDelta().IsNearlyZero())Select(FOpeningFrame(G).Hit(G,E));
 return FReply::Handled();
}
FReply UVTMainMenu::NativeOnMouseButtonDown(const FGeometry& G,const FPointerEvent& E){
 if(!Page&&E.GetEffectingButton()==EKeys::LeftMouseButton){
  const int32 Index=FOpeningFrame(G).Hit(G,E);
  Select(Index);
  if(Index!=INDEX_NONE)UE_LOG(LogTemp,Display,TEXT("VT menu pointer: %d"),Index);
  ConfirmChoice(Index);
 }
 return FReply::Handled();
}
bool UVTMainMenu::Advance(){
#if WITH_EDITOR
 const float Preview=GVTPreview.GetValueOnGameThread();
 if(Preview>=4.f)return true;
 if(Preview>=1.f){
  const int32 Target=FMath::FloorToInt(Preview);
  if(Page!=Target){
   if(Page==0){StartedAt=FPlatformTime::Seconds();StopVideo();}
   ShowPage(Target);
  }
  Slides[Page-1]->SetScalarParameterValue(TEXT("Seconds"),(Preview-Target)*PageSeconds);
  Fade=0;
  return false;
 }

#endif
 const double Now=FPlatformTime::Seconds();
 if(Page==0){
  if(Movie&&Movie->IsPlaying()&&Frames->GetSurfaceWidth()>8&&Movie->GetTime().GetTotalSeconds()>.03){
   if(VideoStartedAt==0){VideoStartedAt=Now;Movie->SetLooping(true);}
   Title->SetScalarParameterValue(TEXT("Playing"),FMath::Clamp(float((Now-VideoStartedAt)*3),0.f,1.f));
  }
  if(auto* PC=GetOwningPlayer()){
   auto Press=[PC](FKey Key){return PC->WasInputKeyJustPressed(Key);};
   if(Press(EKeys::Up)||Press(EKeys::Down)||Press(EKeys::W)||Press(EKeys::S))Select(1-Selection);
   if(Press(EKeys::Enter)||Press(EKeys::SpaceBar))ConfirmChoice(Selection);
  }
  return false;
 }
 // Use one clock to avoid accumulating frame rounding at scene boundaries.
 const double Age=Now-StartedAt;
 if(Age>=PageSeconds*PageCount){
  UE_LOG(LogTemp,Display,TEXT("VT opening: workshop at %.3f"),Age);
  return true;
 }
 const int32 Index=1+int32(Age/PageSeconds);
 if(Page!=Index)ShowPage(Index);
 const float T=float(Age-(Page-1)*PageSeconds);
 Slides[Page-1]->SetScalarParameterValue(TEXT("Seconds"),FMath::Min(2.f,T));
 Fade=1.f-FMath::SmoothStep(0.f,.26f,T)+FMath::SmoothStep(4.72f,5.f,T);
 return false;
}
int32 UVTMainMenu::NativePaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& C,FSlateWindowElementList& List,int32 Layer,const FWidgetStyle& Style,bool Enabled)const{
 Layer=Super::NativePaint(Args,G,C,List,Layer,Style,Enabled);
 const FOpeningFrame Frame(G);
 const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
 FSlateDrawElement::MakeBox(List,++Layer,G.ToPaintGeometry(),White,ESlateDrawEffect::None,FLinearColor::Black);
 auto Box=[&](const FSlateBrush& Brush,float X,float Y,float W,float H){
  const auto Geo=G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(Frame.Scale,Frame.Offset+FVector2f(X,Y)*Frame.Scale));
  FSlateDrawElement::MakeBox(List,++Layer,Geo,&Brush,ESlateDrawEffect::None,FLinearColor::White);
 };
 Box(Screen,0,0,1920,1080);
 if(!Page)Box(Labels,74,468,512,192);
 if(Fade>0)FSlateDrawElement::MakeBox(List,++Layer,G.ToPaintGeometry(),White,ESlateDrawEffect::None,FLinearColor(0,0,0,Fade));
 return Layer;
}
