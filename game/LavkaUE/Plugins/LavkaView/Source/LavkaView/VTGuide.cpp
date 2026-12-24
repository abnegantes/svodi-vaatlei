#include "LavkaView.h"
#include "VTMenuFrames.h"
#include "VTConfirmButtons.h"
#include "VTSound.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "Engine/Texture2D.h"
#include "Styling/CoreStyle.h"
#include "Misc/Paths.h"

namespace {
const FVector2f GuideClose(1737,130);
}
void UVTWorkshopRoot::CloseGuide(){
 GuideOpen=GuideHot=GuideReady=false;
#if PLATFORM_MAC
 GuideDecoder.Reset();
#endif
 if(GuidePlayer)GuidePlayer->Close();
 GuidePlayer=nullptr;
 GuideImage.SetResourceObject(nullptr);
}
bool UVTWorkshopRoot::TickGuide(AVTWorkshopController& PC,ALavkaEye& Eye){
 if(!Eye.InAthanor()||Eye.TablePan.Busy()||Journal.Open)return false;
 const double Now=FPlatformTime::Seconds();
 if(!GuideSeen){
  GuideSeen=GuideOpen=true;
  GuideStart=Now;
  Eye.CancelAthanorInput();
  GuideImage.DrawAs=ESlateBrushDrawType::Image;
  const FString Base=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Movies/VT/Athanor-Guide"));
#if PLATFORM_MAC
  GuideDecoder=FVTMenuFrames::Create(Base+TEXT(".ivf"));
  if(GuideDecoder){
   auto* Texture=UTexture2D::CreateTransient(1672,940,PF_B8G8R8A8);
   Texture->SRGB=true;Texture->NeverStream=true;
   Texture->UpdateResource();
   GuideImage.SetResourceObject(Texture);
  }else
#endif
  {
   GuidePlayer=NewObject<UMediaPlayer>(this);
   GuidePlayer->SetDesiredPlayerName(TEXT("ElectraPlayer"));
   GuidePlayer->PlayOnOpen=true;
   GuidePlayer->SetLooping(true);
   auto* Texture=NewObject<UMediaTexture>(this);
   Texture->NewStyleOutput=true;
   Texture->SetMediaPlayer(GuidePlayer);
   Texture->UpdateResource();
   GuideImage.SetResourceObject(Texture);
   if(!GuidePlayer->OpenFile(Base+TEXT(".mp4"))){CloseGuide();return true;}
  }
 }
 if(!GuideOpen)return false;
#if PLATFORM_MAC
 if(GuideDecoder){
  double Time=0;
  if(GuideDecoder->Next(CastChecked<UTexture2D>(GuideImage.GetResourceObject()),Now,Time))GuideReady=true;
 }
#endif
 if(GuidePlayer&&GuidePlayer->IsPlaying()){
  GuideReady=true;
  if(!GuidePlayer->IsLooping())GuidePlayer->SetLooping(true);
 }
 int W,H;PC.GetViewportSize(W,H);
 const FAthanorFrame Frame(W,H);
 float X,Y;
 GuideHot=PC.GetMousePosition(X,Y)&&Frame.Scale>0&&((FVector2f(X,Y)-Frame.Origin)/Frame.Scale-GuideClose).SizeSquared()<36*36;
 if((GuideHot&&(PC.Pressed(EKeys::LeftMouseButton)||PC.WasInputKeyJustPressed(EKeys::LeftMouseButton)))||
     PC.Pressed(EKeys::BackSpace)||PC.Pressed(EKeys::Escape)||(!GuideReady&&Now-GuideStart>6)){
  CloseGuide();
  VTPlay(this,EVTSound::Click);
 }
 return true;
}
int32 UVTWorkshopRoot::PaintGuide(const FGeometry& G,FSlateWindowElementList& List,int32 Layer)const{
 const FAthanorFrame Frame(G.GetLocalSize().X,G.GetLocalSize().Y);
 auto Geo=[&](FVector2f Center,FVector2f Size){
  return G.ToPaintGeometry(Size,FSlateLayoutTransform(Frame.Scale,Frame.Origin+(Center-Size*.5f)*Frame.Scale));
 };
 const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
 FSlateDrawElement::MakeBox(List,++Layer,G.ToPaintGeometry(),White,ESlateDrawEffect::None,FLinearColor(.002f,.003f,.006f,.88f));
 if(GuideReady){
  FSlateDrawElement::MakeBox(List,++Layer,Geo({960,540},{1676,944}),White,ESlateDrawEffect::None,FLinearColor(.62f,.32f,.11f));
  FSlateDrawElement::MakeBox(List,++Layer,Geo({960,540},{1672,940}),&GuideImage);
 }
 VTConfirmControl(List,Layer,Geo,GuideClose,false,GuideHot,64.f);
 return Layer;
}
