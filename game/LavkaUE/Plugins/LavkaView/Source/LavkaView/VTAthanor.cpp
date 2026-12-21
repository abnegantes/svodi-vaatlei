#include "LavkaView.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Misc/Paths.h"
#include "InputCoreTypes.h"

#include "VTAthanorFrame.h"
#include "Engine/Texture2D.h"
#include "Algo/Find.h"

void UVTWorkshopRoot::PrepareAthanor(){
 auto LoadLayer=[](FSlateBrush& Brush,const TCHAR* Key){
  if(Brush.GetResourceObject())return;
  const FString Path=FString::Printf(TEXT("/Game/VT/UI/Athanor/T_VT_Athanor_%s.T_VT_Athanor_%s"),Key,Key);
  auto* Texture=LoadObject<UTexture2D>(nullptr,*Path);
  if(!Texture)UE_LOG(LogTemp,Error,TEXT("Missing Athanor layer %s. Run Prepare-Opening.command"),Key);
  Brush.DrawAs=ESlateBrushDrawType::Image;
  Brush.SetResourceObject(Texture);
 };
 LoadLayer(AthanorDesk,TEXT("Desk"));
 LoadLayer(AthanorWheel,TEXT("Wheel"));
 LoadLayer(AthanorHeat,TEXT("HeatIdle"));
}

void ALavkaEye::OpenAthanor(){
 if(!bReception||Change!=EChange::None||!RunSession||!RunSession->OpenAthanor())return;
 if(auto* PC=Cast<AVTWorkshopController>(GetController()))
  if(PC->RootWidget)PC->RootWidget->PrepareAthanor();
 CancelPointer();
 GuestDown=BackHovered=false;
 ReplyDown=AthanorDown=AthanorHover=INDEX_NONE;
 ReplyPulse=0;
 UpdateDoors();
}

void ALavkaEye::CloseAthanor(bool ToWorkshop){
 if(!RunSession||!RunSession->CloseAthanor(ToWorkshop))return;
 AthanorHover=AthanorDown=INDEX_NONE;
 ReplyMouse=FVector2D(-1,-1);
 Reply=1;
 CancelPointer();
 UpdateDoors();
}

void ALavkaEye::AthanorPointer(FVector2D P,bool Press,bool Release){
 int32 W=0,H=0;
 if(auto* PC=Cast<APlayerController>(GetController()))PC->GetViewportSize(W,H);
 AthanorHover=FAthanorFrame(W,H).Hit(P);
 if(Press)AthanorDown=AthanorHover;
 if(Release){
  if(AthanorHover!=INDEX_NONE&&AthanorDown==AthanorHover)CloseAthanor(AthanorHover==1);
  AthanorDown=INDEX_NONE;
 }
}

void ALavkaEye::AthanorTick(AVTWorkshopController* PC){
 auto Key=[PC](FKey K){return PC->Pressed(K)||PC->WasInputKeyJustPressed(K);};
 if(Key(EKeys::Escape)){CloseAthanor(true);return;}
 if(Key(EKeys::BackSpace)){CloseAthanor(false);return;}
 FVector2D P;
 if(!PC->GetMousePosition(P.X,P.Y)){AthanorHover=AthanorDown=INDEX_NONE;return;}
 AthanorPointer(P,Key(EKeys::LeftMouseButton),
  PC->Released(EKeys::LeftMouseButton)||PC->WasInputKeyJustReleased(EKeys::LeftMouseButton));
}

int32 UVTWorkshopRoot::PaintAthanor(const FGeometry& G,FSlateWindowElementList& List,int32 Layer,const ALavkaEye* Eye)const{
 const FVector2f Extent(G.GetLocalSize());
 const FAthanorFrame Frame(Extent.X,Extent.Y);
 if(Frame.Scale<=0)return Layer;
 const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
 FSlateDrawElement::MakeBox(List,++Layer,G.ToPaintGeometry(),White,ESlateDrawEffect::None,FLinearColor(.009f,.006f,.005f));
 static const auto Font=MakeShared<FCompositeFont>(NAME_None,FPaths::ProjectContentDir()/TEXT("VT/UI/Fonts/FF_VT_CormorantGaramond_SemiBold.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
 const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
 auto Geo=[&](FVector2f Center,FVector2f Size){
  return G.ToPaintGeometry(Size,FSlateLayoutTransform(Frame.Scale,Frame.Origin+(Center-Size*.5f)*Frame.Scale));
 };
 auto Label=[&](FVector2f Center,const FString& Str,int32 Pt,FLinearColor Tint){
  const FSlateFontInfo Face(Font,Pt);
  const FVector2f Size(Measure->Measure(Str,Face));
  FSlateDrawElement::MakeText(List,++Layer,Geo(Center,Size),Str,Face,ESlateDrawEffect::None,Tint);
 };
 const FLinearColor Cream(1,.79f,.51f),Copper(.72f,.33f,.12f);
 if(AthanorDesk.GetResourceObject()){
  FSlateDrawElement::MakeBox(List,++Layer,Geo({960,540},{1920,1080}),&AthanorDesk,ESlateDrawEffect::None,FLinearColor::White);
  if(AthanorHeat.GetResourceObject())
   FSlateDrawElement::MakeBox(List,++Layer,Geo(Frame.PanelCenter(),Frame.PanelSize()),&AthanorHeat,ESlateDrawEffect::None,FLinearColor::White);
  if(AthanorWheel.GetResourceObject())
   FSlateDrawElement::MakeBox(List,++Layer,Geo(Frame.WheelCenter(),{Frame.WheelSize,Frame.WheelSize}),&AthanorWheel,ESlateDrawEffect::None,FLinearColor::White);
  if(Eye->AthanorPortrait.GetResourceObject())
   FSlateDrawElement::MakeBox(List,++Layer,Geo({82,78},{84,84}),&Eye->AthanorPortrait,ESlateDrawEffect::None,FLinearColor::White);
  if(Eye->AthanorHover==0)
   FSlateDrawElement::MakeBox(List,++Layer,Geo({232,120},{136,2}),White,ESlateDrawEffect::None,Copper);
 }else{
  Label(Frame.Center(0),TEXT("К пациенту"),29,Cream);
 }
 const auto Center=Frame.Center(1);
 const bool Hover=Eye->AthanorHover==1;
 Label(Center,TEXT("В лавку"),29,Hover?FLinearColor::White:Cream);
 FSlateDrawElement::MakeBox(List,++Layer,Geo(Center+FVector2f(0,30),{170,2}),White,ESlateDrawEffect::None,Hover?Cream:Copper);
 return Layer;
}

// Square crops in the original 1200 x 1440 waist-up sprites. Key by character,
// not visit ID, so a returning guest uses the same framing on day three.
void ALavkaEye::CacheAthanorPortrait(const FColor* Pixels,int32 W,int32 H){
 struct FCrop {const char* Key;int32 X,Y,Side;};
 static constexpr FCrop Crops[]={
  {"Tomas",610,353,438}, {"Biruta",600,581,389},
  {"Lloys",600,464,414}, {"Vaclav",600,410,421},
  {"Kaspar",598,263,383}, {"Ruta",604,722,412},
  {"Miklash",609,491,400}
 };
 const auto* Visit=Visits().Current();
 if(!Visit)return;
 const auto* Crop=Algo::FindByPredicate(Crops,[Visit](const FCrop& C){
  return FCStringAnsi::Strcmp(C.Key,Visit->Character)==0;
 });
 if(!Crop)return;
 constexpr int32 Size=192;
 TArray64<uint8> Bytes;
 Bytes.SetNumZeroed(Size*Size*4);
 for(int32 Y=0;Y<Size;++Y){
  const float V=(Y+.5f)/Size-.5f;
  const int32 Sy=FMath::Clamp(int32((Crop->Y+V*Crop->Side)*H/1440.f),0,H-1);
  for(int32 X=0;X<Size;++X){
   const float U=(X+.5f)/Size-.5f;
   const float Alpha=FMath::Clamp((.5f-FMath::Sqrt(U*U+V*V))*Size,0.f,1.f);
   if(Alpha<=0)continue;
   const int32 Sx=FMath::Clamp(int32((Crop->X+U*Crop->Side)*W/1200.f),0,W-1);
   const FColor& Src=Pixels[Sy*W+Sx];
   uint8* Dest=Bytes.GetData()+4*(Y*Size+X);
   Dest[0]=Src.B;Dest[1]=Src.G;Dest[2]=Src.R;
   Dest[3]=FMath::RoundToInt(Src.A*Alpha);
  }
 }
 if(auto* Face=UTexture2D::CreateTransient(Size,Size,PF_B8G8R8A8,NAME_None,Bytes)){
  Face->SRGB=true;
  Face->Filter=TF_Bilinear;
  Face->AddressX=Face->AddressY=TA_Clamp;
  Face->UpdateResource();
  AthanorPortrait.DrawAs=ESlateBrushDrawType::Image;
  AthanorPortrait.SetResourceObject(Face);
 }
}
