#include "LavkaView.h"
#include "VTSound.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Misc/Paths.h"
#include "InputCoreTypes.h"

namespace {
struct FEndingText {
 const TCHAR* Key;
 const TCHAR* Title;
 const TCHAR* Body;
 float X,TitleY,ButtonY,TitleWidth,BodyWidth,FirstLine,LineStep,Ornament,Finish;
};
FEndingText CopyFor(EVTEnding Result){
 switch(Result){
  case EVTEnding::Detachment:
   return {TEXT("Detachment"),TEXT("Отрешение"),
    TEXT("Ты касаешься первичной материи. Теперь\nты часть Мизвы и великого Беспределья.\n\n")
    TEXT("Пациент, вещество, сосуд и твои руки становятся\nединым целым. Уже невозможно понять, где\nзаканчивается одно и начинается другое.\n\n")
    TEXT("Ты видишь истину, которую некогда узрел Ваатлах и\nБоги, — и больше не понимаешь, зачем человеку оставаться\nотдельным существом и страшиться этой истины.\n\n")
    TEXT("Книга алхимика остаётся открытой. Сама мысль о том, чтобы\nоблечь увиденное в буквы и слова, кажется тебе нелепой."),
    719,85,227,405,878,211,41,154,739};
  case EVTEnding::FirstChapter:
   return {TEXT("FirstChapter"),TEXT("Первая глава"),
    TEXT("Ты садишься за стол, и строки одна за другой\nлегко выходят из-под твоего пера. Там, где\nпрежде ты видел лишь разрозненные наблюдения,\nтеперь проступают ясные закономерности.\n\n")
    TEXT("Недуги и материя открывают тебе свои секреты.\nКажется, ты научился управлять самой Мизвой.\nУвлечённый работой, ты впервые ловишь себя на\nмысли, что сможешь закончить то, чего не успел мастер."),
    409,308,433,356,840,282,43,223,710};
  case EVTEnding::IncompleteSequence:
   return {TEXT("IncompleteSequence"),TEXT("Неполная последовательность"),
    TEXT("Некоторые из твоих догадок подтвердились,\nно между ними всё ещё остаются пробелы. Как\nже тебе не хватает мастера. Ты по-прежнему\nчувствуешь, что не вправе занимать его место.\n\n")
    TEXT("С улицы доносятся музыка и смех. Тебе некогда праздновать.\nВпереди ещё много работы, и ты чувствуешь, что как никогда\nблизок к пониманию того, что происходит на самом деле."),
    265,373,535,413,929,304,43,246,710};
  default:
   return {TEXT("NoAnswer"),TEXT("Без ответа"),
    TEXT("С каждым днём в лавку приходит всё меньше посетителей,\nхотя странных недугов в городе становится всё больше.\nТвоя книга по-прежнему полна неподтверждённых догадок.\n\n")
    TEXT("За окнами развешивают праздничные ленты. Ваатлея\nготовится к торжеству, и, кажется, никто не замечает,\nчто с городом происходит что-то неладное. Ты ещё\nне знаешь, к чему всё это приведёт. Но тебе страшно."),
    677,90,225,370,897,304,43,246,710};
 }
}
constexpr float InkTime=1.36f,ReadyTime=2.05f;
struct FEndingFrame {
 float S;
 FVector2f Offset;
 FEndingFrame(float W,float H):S(FMath::Min(W/1672.f,H/941.f)),Offset((W-1672*S)*.5f,(H-941*S)*.5f){}
 bool Hit(float X,float Y,bool Final,const FEndingText& Copy)const{
  if(S<=0)return false;
  const FVector2f P=(FVector2f(X,Y)-Offset)/S;
  return FMath::Abs(P.X-(Final?836.f:Copy.X))<=(Final?196:146)&&FMath::Abs(P.Y-(Final?Copy.Finish:Copy.ButtonY))<=39;
 }
};
// One small alpha mask per ending, sampled at increasing sizes. The illustration stays fixed.
// Match M_VT_InkReveal in normalized illustration space, below the controls.
UTexture2D* MakeEndingVignette(){
 constexpr int W=160,H=90;
 TArray64<uint8> Bytes;
 Bytes.Init(255,W*H*4);
 for(int y=0;y<H;++y)for(int x=0;x<W;++x){
  const float X=FMath::Abs((x+.5f)*2/W-1),Y=FMath::Abs((y+.5f)*2/H-1);
  const float A=.19f*FMath::SmoothStep(.45f,1.38f,X*X+Y*Y)+.115f*FMath::Pow(FMath::Max(X,Y),4.f);
  Bytes[4*(y*W+x)+3]=uint8(255*A+.5f);
 }
 auto* Texture=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8,NAME_None,Bytes);
 if(Texture){
  Texture->AddressX=Texture->AddressY=TA_Clamp;
  Texture->UpdateResource();
 }
 return Texture;
}
UTexture2D* MakeEndingInk(){
 constexpr int W=640,H=360;
 TArray64<uint8> Bytes;
 Bytes.Init(255,W*H*4);
 for(int y=0;y<H;++y)for(int x=0;x<W;++x){
  const FVector2D P((x+.5)*2/W-1,(y+.5)*2/H-1);
  const float R=P.Size();
  const float Edge=.105f*FMath::PerlinNoise2D(P*4.2)+.052f*FMath::PerlinNoise2D(P*13.7)
   +.025f*FMath::PerlinNoise2D(P*43.1)+.016f*FMath::PerlinNoise2D(P*105.);
  const float Radius=R+Edge;
  const float Body=1.f-FMath::SmoothStep(.862f,.912f,Radius);
  const float Bloom=1.f-FMath::SmoothStep(.81f,.975f,Radius);
  const float Alpha=(Body*.80f+Bloom*.17f)*(1.f-FMath::SmoothStep(.96f,1.f,R));
  Bytes[4*(y*W+x)+3]=uint8(255*Alpha);
 }
 auto* Texture=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8,NAME_None,Bytes);
 if(Texture)Texture->UpdateResource();
 return Texture;
}
}
void UVTWorkshopRoot::ShowEnding(EVTEnding Result){
 if(auto* Audio=VTSound(this)){Audio->Brew(false);Audio->SetWind(.09f);Audio->SetMusic(EVTMusic::Title);}
 CloseEnding();
 ActiveEnding=Result;
 const FString Name=FString(TEXT("T_VT_Ending_"))+CopyFor(Result).Key;
 const FString Path=FString::Printf(TEXT("/Game/VT/UI/Endings/%s.%s"),*Name,*Name);
 auto* Tex=LoadObject<UTexture2D>(nullptr,*Path);
 if(!Tex)UE_LOG(LogTemp,Error,TEXT("Missing ending %s"),*Path);
 EndingArt.DrawAs=EndingVignette.DrawAs=EndingInk.DrawAs=ESlateBrushDrawType::Image;
 EndingArt.SetResourceObject(Tex);
 EndingVignette.SetResourceObject(MakeEndingVignette());
 EndingInk.SetResourceObject(MakeEndingInk());
 ContinueArt.Load(TEXT("Continue"));
 FinishArt.Load(TEXT("FinishDemo"));
 EndingStart=FPlatformTime::Seconds();
 UE_LOG(LogTemp,Display,TEXT("VT ending %s"),*Name);
 InvalidateLayoutAndVolatility();
}
void UVTWorkshopRoot::CloseEnding(){
 ActiveEnding=EVTEnding::None;
 ContinueArt.Reset();FinishArt.Reset();
 EndingArt.SetResourceObject(nullptr);
 EndingInk.SetResourceObject(nullptr);
 EndingVignette.SetResourceObject(nullptr);
 EndingHover=0;EndingDown=false;InkStart=-1;
}
bool UVTWorkshopRoot::ActivateEnding(){
 if(ActiveEnding==EVTEnding::None)return false;
 const double Now=FPlatformTime::Seconds();
 if(Now-EndingStart<.30)return false;
 if(InkStart<0){
  VTPlay(this,EVTSound::Click);
  InkStart=Now;EndingDown=false;EndingHover=0;
  UE_LOG(LogTemp,Display,TEXT("VT ending ink"));
  return true;
 }
 if(Now-InkStart<ReadyTime)return false;
 if(auto* PC=Cast<AVTWorkshopController>(GetOwningPlayer())){
  VTPlay(this,EVTSound::Click);
  PC->ReturnToTitle();
  return true;
 }
 return false;
}
void UVTWorkshopRoot::TickEnding(APlayerController* PC,float Dt){
 int32 W,H;PC->GetViewportSize(W,H);
 float X,Y;
 const bool Final=InkStart>=0;
 const bool Ready=Final?FPlatformTime::Seconds()-InkStart>=ReadyTime:FPlatformTime::Seconds()-EndingStart>=.3;
 const bool Hover=Ready&&PC->GetMousePosition(X,Y)&&FEndingFrame(W,H).Hit(X,Y,Final,CopyFor(ActiveEnding));
 EndingHover=FVTBackButton::BlendHover(EndingHover,Hover,Dt);
 if(PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))EndingDown=Hover;
 const bool Click=PC->WasInputKeyJustReleased(EKeys::LeftMouseButton)&&Hover&&EndingDown;
 if(!PC->IsInputKeyDown(EKeys::LeftMouseButton))EndingDown=false;
 if(Ready&&(Click||PC->WasInputKeyJustPressed(EKeys::Enter)||PC->WasInputKeyJustPressed(EKeys::SpaceBar)))ActivateEnding();
 return;
}
int32 UVTWorkshopRoot::PaintEnding(const FGeometry& G,FSlateWindowElementList& List,int32 Layer)const{
 const FVector2f View(G.GetLocalSize());
 const FEndingFrame F(View.X,View.Y);
 if(F.S<=0)return Layer;
 const auto Copy=CopyFor(ActiveEnding);
 const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
 const double Now=FPlatformTime::Seconds();
 const float T=InkStart<0?0.f:float(Now-InkStart);
 const FLinearColor Gold(.76f,.43f,.15f),Paper(1.f,.84f,.61f);
 FSlateDrawElement::MakeBox(List,++Layer,G.ToPaintGeometry(),White,ESlateDrawEffect::None,FLinearColor::Black);
 auto Box=[&](const FSlateBrush* B,float X,float Y,float W,float H,FLinearColor Color){
  if(Color.A<=0||W<=0||H<=0)return;
  const auto Geo=G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(F.S,F.Offset+FVector2f(X-W*.5f,Y-H*.5f)*F.S));
  FSlateDrawElement::MakeBox(List,++Layer,Geo,B,ESlateDrawEffect::None,Color);
 };
 static const auto Font=MakeShared<FCompositeFont>(NAME_None,FPaths::ProjectContentDir()/TEXT("VT/UI/Fonts/FF_VT_CormorantGaramond_SemiBold.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
 const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
 auto Text=[&](const FString& Str,float Y,const FSlateFontInfo& Face,float Width,float Alpha,FLinearColor Color,float X=836.f){
  if(Alpha<=0)return;
  const FVector2f Size(Measure->Measure(Str,Face));
  const float Zoom=Width/FMath::Max(1.f,Size.X);
  const FVector2f Pos=F.Offset+(FVector2f(X,Y)-Size*(.5f*Zoom))*F.S;
  const auto Geo=G.ToPaintGeometry(Size,FSlateLayoutTransform(F.S*Zoom,Pos));
  Color.A=Alpha;
  FSlateDrawElement::MakeText(List,++Layer,Geo,Str,Face,ESlateDrawEffect::None,Color);
 };
 auto Jewel=[&](float X,float Y,float Alpha){
  const FLinearColor C(Gold.R,Gold.G,Gold.B,Alpha);
  for(int j=-9;j<=9;j++)Box(White,X,Y+j,1+17*FMath::Square(1.f-FMath::Abs(j)/9.f),1,C);
 };
 auto Ornament=[&](float X,float Y,float Length,float Alpha){
  Jewel(X,Y,Alpha);
  for(float Side:{-1.f,1.f}){

   for(int i=0;i<16;++i)
    Box(White,X+Side*(9+Length*(i+.5f)/16),Y,Length/16+.25f,1.3f,FLinearColor(Gold.R,Gold.G,Gold.B,Alpha*(1.f-i/16.f)));
  }
 };
 Box(&EndingArt,836,470.5,1672,941,FLinearColor::White);
 Box(&EndingVignette,836,470.5,1672,941,FLinearColor::Black);
 const float Title=1-FMath::SmoothStep(0.f,.33f,T);
 if(Title>0){
  const float X=Copy.X,Y=Copy.TitleY;
  const bool TwoLines=ActiveEnding==EVTEnding::IncompleteSequence;
  Box(&EndingInk,X,Y+36,Copy.TitleWidth+310,TwoLines?383:321,FLinearColor(.002f,.003f,.006f,.55f*Title));
  const FSlateFontInfo Heading(Font,74);
  auto HeadingLine=[&](const FString& Line,float Center,float W){
   Text(Line,Center+3,Heading,W,Title*.88f,FLinearColor::Black,X);
   Text(Line,Center,Heading,W,Title,Paper,X);
  };
  FString First,Second;
  if(TwoLines&&FString(Copy.Title).Split(TEXT(" "),&First,&Second)){
   HeadingLine(First,Y-29,Copy.TitleWidth*Measure->Measure(First,Heading).X/Measure->Measure(Second,Heading).X);
   HeadingLine(Second,Y+29,Copy.TitleWidth);
  }else HeadingLine(Copy.Title,Y,Copy.TitleWidth);
  Ornament(X,Copy.ButtonY-68,143,Title);
  const auto ButtonGeo=G.ToPaintGeometry(FVector2f(380,120),FSlateLayoutTransform(F.S,F.Offset+FVector2f(X-190,Copy.ButtonY-60)*F.S));
  ContinueArt.PaintContinue(List,Layer,ButtonGeo,Title,EndingHover);
 }
 if(T>0){
  const float Progress=FMath::SmoothStep(.07f,InkTime,T);
  Box(&EndingInk,836,470.5,1672*Progress,941*Progress,FLinearColor(.002f,.003f,.006f,1));
  const float A=FMath::SmoothStep(InkTime,1.86f,T);
  if(A>0){
   Ornament(836,Copy.Ornament,145,A);
   TArray<FString> Lines;
   FString(Copy.Body).ParseIntoArrayLines(Lines,false);
   const FSlateFontInfo Face(Font,30);
   float MaxWidth=1.f;
   for(const auto& Line:Lines)MaxWidth=FMath::Max(MaxWidth,float(Measure->Measure(Line,Face).X));
   float Y=Copy.FirstLine;
   for(const auto& Line:Lines){
    if(!Line.IsEmpty())Text(Line,Y,Face,Copy.BodyWidth*Measure->Measure(Line,Face).X/MaxWidth,A,Paper);
    Y+=Line.IsEmpty()?22.f:Copy.LineStep;
   }
   const float B=FMath::SmoothStep(1.63f,ReadyTime,T);
   const auto FinishGeo=G.ToPaintGeometry(FVector2f(480,120),FSlateLayoutTransform(F.S,F.Offset+FVector2f(596,Copy.Finish-60)*F.S));
   FinishArt.PaintContinue(List,Layer,FinishGeo,B,EndingHover);
  }
 }
 Box(White,836,470.5,1672,941,FLinearColor(0,0,0,1-FMath::SmoothStep(0.f,.38f,float(Now-EndingStart))));
 return Layer;
}
