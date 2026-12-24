#include "LavkaView.h"
#include "VTSound.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Misc/Paths.h"
#include "InputCoreTypes.h"

namespace {
struct FVisionLayout {
 // Reference plate 1600 x 900. Card bounds (185,108) .. (1415,718).
 static constexpr float ButtonY=318.f;
 static constexpr float HalfWidth=235.f;
 float Scale;
 FVector2f Center;
 FVisionLayout(float W,float H):Scale(FMath::Min(W/1600.f,H/900.f)),Center(W*.5f,H*.5f){}
 bool Hit(float X,float Y)const{
  if(Scale<=0)return false;
  const FVector2f P=(FVector2f(X,Y)-Center)/Scale;
  return FMath::Abs(P.X)<=HalfWidth&&FMath::Abs(P.Y-ButtonY)<=36.f;
 }
};
}

void UVTWorkshopRoot::ShowVision(const FString& Key){
 CloseVision();
 const FString Name=TEXT("T_VT_Vision_")+Key;
 const FString Path=FString::Printf(TEXT("/Game/VT/UI/Visions/%s.%s"),*Name,*Name);
 auto* Card=LoadObject<UTexture2D>(nullptr,*Path);
 if(!Card)UE_LOG(LogTemp,Error,TEXT("Missing vision: %s"),*Path);
 VisionCard.DrawAs=VisionBackground.DrawAs=ESlateBrushDrawType::Image;
 VisionCard.SetResourceObject(Card);
 if(auto* Audio=VTSound(this)){Audio->SetWind(.46f);Audio->SetMusic(EVTMusic::Beyond);}
 if(Card)VTPlay(this,EVTSound::Reveal);
 VisionMovie=NewObject<UMediaPlayer>(this);
#if PLATFORM_MAC
 VisionMovie->SetDesiredPlayerName(FName(TEXT("ElectraPlayer")));
#endif
 VisionMovie->PlayOnOpen=true;
 VisionMovie->SetLooping(true);
 VisionFrames=NewObject<UMediaTexture>(this);
 VisionFrames->NewStyleOutput=true;
 VisionFrames->SetMediaPlayer(VisionMovie);
 VisionFrames->UpdateResource();
 VisionBackground.SetResourceObject(VisionFrames);
 const FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Movies/VT/Vaatlah-Ribbons-Gentle.mp4"));
 if(!VisionMovie->OpenFile(File))UE_LOG(LogTemp,Warning,TEXT("VT vision background unavailable"));
 VisionStart=FPlatformTime::Seconds();
 UE_LOG(LogTemp,Display,TEXT("VT vision %s"),*Key);
 InvalidateLayoutAndVolatility();
}
void UVTWorkshopRoot::CloseVision(){
 VisionHover=VisionDown=false;
 VisionCard.SetResourceObject(nullptr);
 VisionBackground.SetResourceObject(nullptr);
 if(VisionMovie)VisionMovie->Close();
 if(VisionFrames)VisionFrames->SetMediaPlayer(nullptr);
 VisionFrames=nullptr;
 VisionMovie=nullptr;
 InvalidateLayoutAndVolatility();
}
bool UVTWorkshopRoot::UpdateVision(APlayerController* PC){
 int32 W,H;PC->GetViewportSize(W,H);
 float X,Y;
 VisionHover=PC->GetMousePosition(X,Y)&&FVisionLayout(W,H).Hit(X,Y);
 if(VisionMovie&&VisionMovie->IsPlaying()&&!VisionMovie->IsLooping())VisionMovie->SetLooping(true);
 if(FPlatformTime::Seconds()-VisionStart<.30)return false;
 if(PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))VisionDown=VisionHover;
 const bool Click=PC->WasInputKeyJustReleased(EKeys::LeftMouseButton)&&VisionDown&&VisionHover;
 if(!PC->IsInputKeyDown(EKeys::LeftMouseButton))VisionDown=false;
 return Click||PC->WasInputKeyJustPressed(EKeys::Enter)||PC->WasInputKeyJustPressed(EKeys::SpaceBar);
}
bool AVTWorkshopController::WakeUp(){
 auto* Session=GetRunSession();
 auto* Eye=Cast<ALavkaEye>(GetPawn());
 if(!Eye||!Session||!RootWidget||!Session->IsDreaming())return false;
 if(!Session->TryCompleteIntro()&&!Session->TryCompleteNightmare())return false;
 VTPlay(this,EVTSound::Click);
 if(auto* Audio=VTSound(this)){Audio->SetWind(.14f);Audio->SetMusic(EVTMusic::Workshop);}
 RootWidget->CloseVision();
 if(Session->Visits().Day==1)Eye->BeginReception(Session);
 else Eye->DayNotice=3;
 Down.Reset();Starts.Reset();Ends.Reset();
 bUiBlocksWorldInput=false;
 UE_LOG(LogTemp,Display,TEXT("VT awake day %d grace %d"),Session->Visits().Day,Session->GetGrace());
 return true;
}
int32 UVTWorkshopRoot::PaintVision(const FGeometry& G,FSlateWindowElementList& List,int32 Layer)const{
 const FVector2f View(G.GetLocalSize());
 const FVisionLayout L(View.X,View.Y);
 if(L.Scale<=0)return Layer;
 const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
 auto Box=[&](const FSlateBrush* Brush,float X,float Y,float W,float H,FLinearColor Color){
  const FVector2f Pos=L.Center+FVector2f(X-W*.5f,Y-H*.5f)*L.Scale;
  FSlateDrawElement::MakeBox(List,++Layer,G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(L.Scale,Pos)),Brush,ESlateDrawEffect::None,Color);
 };
 const float W=View.X/L.Scale,H=View.Y/L.Scale;
 Box(White,0,0,W,H,FLinearColor(.004f,.009f,.018f));
 if(VisionFrames&&VisionFrames->GetSurfaceHeight()>8){
  const float Aspect=float(VisionFrames->GetSurfaceWidth())/VisionFrames->GetSurfaceHeight();
  const float BG=FMath::Max(W,H*Aspect);
  Box(&VisionBackground,0,0,BG,BG/Aspect,FLinearColor::White);
 }
 const float T=FMath::SmoothStep(0.f,.44f,float(FPlatformTime::Seconds()-VisionStart));
 const FLinearColor Gold=VisionHover?FLinearColor(1.f,.67f,.28f):FLinearColor(.59f,.32f,.095f);
 for(int i=1;i<=12;++i)Box(White,0,-30,1230+4*i,610+4*i,FLinearColor(0,0,0,.045f));
 if(VisionCard.GetResourceObject())Box(&VisionCard,0,-37,1230,610,FLinearColor::White);
 const float Y=FVisionLayout::ButtonY+(VisionDown&&VisionHover?2.f:0.f);
 for(float Side:{-1.f,1.f}){
  Box(White,Side*188.5f,Y,93,FMath::Max(1.f,1.f/L.Scale),Gold);
  for(int i=-5;i<=5;++i)Box(White,Side*131.5f,Y+i,13-2*FMath::Abs(i),1,Gold);
 }
 static const auto Font=MakeShared<FCompositeFont>(NAME_None,FPaths::ProjectContentDir()/TEXT("VT/UI/Fonts/FF_VT_CormorantGaramond_SemiBold.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
 const FSlateFontInfo Face(Font,30);
 const FString Label=TEXT("Пробудиться");
 const FVector2f Measured(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Label,Face));
 const float TextScale=200.f/FMath::Max(1.f,Measured.X);
 const FVector2f Start=L.Center+(FVector2f(0,Y-1)-Measured*(TextScale*.5f))*L.Scale;
 FSlateDrawElement::MakeText(List,++Layer,G.ToPaintGeometry(Measured,FSlateLayoutTransform(L.Scale*TextScale,Start)),Label,Face,ESlateDrawEffect::None,VisionHover?Gold:FLinearColor(.94f,.69f,.39f));
 if(T<1)Box(White,0,0,W,H,FLinearColor(0,0,0,1-T));
 return Layer;
}
