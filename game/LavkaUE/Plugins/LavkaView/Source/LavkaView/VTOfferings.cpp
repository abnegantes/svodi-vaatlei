#include "LavkaView.h"
#include "VTSound.h"
#include "Layout/Clipping.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Misc/Paths.h"
#include "InputCoreTypes.h"

namespace {
enum class EArt : int32 {Table,Incense,Empty,Bowl,Light,Altar,Chest,Card,Token,Next,Pile,Herbs,Fire,Ash,Glow,Off,Count};
constexpr float ExtinguishTime=.5f,ShadeTime=1.2f,SmokeTime=1.4f;
constexpr float FireEnd=.61f,GlowEnd=FireEnd+.54f,FlashEnd=GlowEnd+.24f,ReadStart=FlashEnd+.48f;
struct FWordRect {
 FVector2f Size,Top;
 explicit FWordRect(FVector2f View){
  const float Height=FMath::Min(View.Y*.9222f,View.X*1.11f);
  Size={Height*844.f/996.f,Height};
  Top=(View-Size)*.5f;
 }
 bool Outside(FVector2f P)const{
  const auto D=P-Top;
  return D.X<0||D.Y<0||D.X>=Size.X||D.Y>=Size.Y;
 }
};
bool OverAltar(FVector2f P){return (P-FVector2f(1000,294)).SizeSquared()<40000;}
bool OverChest(FVector2f P){return P.X>780&&P.X<1220&&P.Y>535&&P.Y<961;}
struct FOfferingLayout {
 FVector2f Origin;
 float Scale;
 FOfferingLayout(float W,float H){
  Scale=FMath::Min(W/1920.f,H/1080.f);
  Origin={(W-1920*Scale)*.5f,(H-1080*Scale)*.5f};
 }
 static FVector2f Next(){return {1490,912};}
 static FVector2f Bowl(){return {197,324};}
 static FVector2f BowlSize(){return {439,430};}
 bool Hit(FVector2D Position)const{
  if(Scale<=0)return false;
  const auto P=(FVector2f(Position)-Origin)/Scale-Next();
  return P.X>=0&&P.X<284&&P.Y>=0&&P.Y<66;
 }
 bool OverBowl(FVector2D Position)const{
  if(Scale<=0)return false;
  const auto P=((FVector2f(Position)-Origin)/Scale-Bowl())/BowlSize();
  return (P-FVector2f(.5f,.5f)).SizeSquared()<=.25f;
 }
};
}

void UVTWorkshopRoot::OfferToAltar(UVTRunSession& Session,const FVTOfferingRequest& Request){
 // Prepare just the selected card before committing the exchange.
 const auto Result=Session.CommitOffering(TEXT("Word"),Request,[this](int32 Index){
  const FString Path=FString::Printf(TEXT("/Game/VT/UI/Offerings/T_VT_Offering_Word%d.T_VT_Offering_Word%d"),Index,Index);
  auto* Card=LoadObject<UTexture2D>(nullptr,*Path);
  if(!Card){UE_LOG(LogTemp,Error,TEXT("Missing word card %s"),*Path);return false;}
  WordArt.DrawAs=ESlateBrushDrawType::Image;
  WordArt.SetResourceObject(Card);
  return true;
 });
 if(Result.Error!=EVTOfferingError::None){
  VTPlay(this,EVTSound::Reject);
  OfferMessage=Result.Error==EVTOfferingError::OfferUnavailable?TEXT("Все Слова открыты"):TEXT("Обмен недоступен");
  MessageUntil=FPlatformTime::Seconds()+1.6;
  return;
 }
 VTPlay(this,EVTSound::Residue);
 VTPlay(this,EVTSound::Ignition);
 ReadingWord=Result.WordIndex;
 bWordChime=ReadingWord!=INDEX_NONE;
 WordStart=FPlatformTime::Seconds();
 WordOutsideDown=false;
 OfferingHover=OfferingBowlHover=OfferingDown=false;
 UE_LOG(LogTemp,Display,TEXT("VT altar word%d residue %d"),ReadingWord,Session.GetResidue());
}

void UVTWorkshopRoot::ShowOfferings(const UVTRunSession& Session){
 if(auto* Audio=VTSound(this))Audio->SetMusic(EVTMusic::Beyond);
 OfferingHover=OfferingDown=OfferingBowlHover=false;
 CancelOfferingDrag();
 MessageUntil=0;
 bCouponChime=false;
 ProbeStart=-10;
 WordArt.SetResourceObject(nullptr);
 ReadingWord=INDEX_NONE;
 AltarAsh=WordOutsideDown=bWordChime=false;
 NextLight=BowlLight=0;
 static const TCHAR* Keys[]={TEXT("Table"),TEXT("Incense"),TEXT("Empty"),TEXT("Bowl"),TEXT("Light"),
  TEXT("Altar"),TEXT("Chest"),TEXT("Card"),TEXT("Token"),TEXT("Next"),TEXT("Pile"),TEXT("Herbs"),TEXT("Fire"),TEXT("Ash"),TEXT("Glow"),TEXT("Off")};
 static_assert(UE_ARRAY_COUNT(Keys)==int32(EArt::Count));
 OfferingArt.SetNum(int32(EArt::Count));
 for(int32 I=0;I<OfferingArt.Num();++I){
  const FString Path=I==int32(EArt::Next)?FString(TEXT("/Game/VT/UI/Buttons/T_VT_Next_Copper_RU_Normal.T_VT_Next_Copper_RU_Normal")):
   FString::Printf(TEXT("/Game/VT/UI/Offerings/T_VT_Offering_%s.T_VT_Offering_%s"),Keys[I],Keys[I]);
  auto* Tex=LoadObject<UTexture2D>(nullptr,*Path);
  if(!Tex)UE_LOG(LogTemp,Error,TEXT("Missing offering art %s"),*Path);
  OfferingArt[I].DrawAs=ESlateBrushDrawType::Image;
  OfferingArt[I].SetResourceObject(Tex);
 }
 OfferingExitStart=-1;
 OfferingStart=FPlatformTime::Seconds();
 UE_LOG(LogTemp,Display,TEXT("VT offerings day %d residue %d"),Session.Visits().Day,Session.GetResidue());
 InvalidateLayoutAndVolatility();
}

int32 UVTWorkshopRoot::PaintOfferings(const FGeometry& G,FSlateWindowElementList& List,int32 Layer,const UVTRunSession& Session)const{
 const FVector2f View(G.GetLocalSize());
 const FOfferingLayout L(View.X,View.Y);
 if(L.Scale<=0||OfferingArt.Num()!=int32(EArt::Count))return Layer;
 const double Now=FPlatformTime::Seconds();
 const float T=float(Now-OfferingStart);
 const bool Closing=OfferingExitStart>=0;
 const float ExitAge=Closing?float(Now-OfferingExitStart):0.f;
 const float Cut=FMath::Clamp(ExitAge/SmokeTime,0.f,1.f);
 const float ActionAlpha=Closing?.48f:1.f;
 const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
 auto Geo=[&](FVector2f P,FVector2f Size){
  return G.ToPaintGeometry(Size,FSlateLayoutTransform(L.Scale,L.Origin+P*L.Scale));
 };
 auto Box=[&](const FSlateBrush* Brush,FVector2f P,FVector2f Size,FLinearColor Color){
  FSlateDrawElement::MakeBox(List,++Layer,Geo(P,Size),Brush,ESlateDrawEffect::None,Color);
 };
 auto Art=[&](EArt Id,FVector2f P,FVector2f Size,float Light=1.f,float Alpha=1.f){
  Box(&OfferingArt[int32(Id)],P,Size,FLinearColor(Light,Light,Light,Alpha));
 };
 static const auto Title=MakeShared<FCompositeFont>(NAME_None,FPaths::ProjectContentDir()/TEXT("VT/UI/Fonts/FF_VT_CormorantGaramond_SemiBold.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
 static const auto Body=MakeShared<FCompositeFont>(NAME_None,FPaths::ProjectContentDir()/TEXT("VT/UI/Fonts/FF_VT_PTSerif_Regular.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
 const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
 auto RGB=[](uint32 Hex){return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));};
 const auto Cream=RGB(0xfff0ce),Gold=RGB(0xe7b671),Peach=RGB(0xd7baa0);
 auto Label=[&](const FString& Text,float X,float Y,int32 Pixels,FLinearColor Color,bool Heading=false){
  const FSlateFontInfo Face(Heading?Title:Body,FMath::RoundToInt(Pixels*.75f));
  const FVector2f Size(Measure->Measure(Text,Face));
  const FVector2f P=FVector2f(X,Y)-Size*.5f;
  FSlateDrawElement::MakeText(List,++Layer,Geo(P+FVector2f(0,3),Size),Text,Face,ESlateDrawEffect::None,FLinearColor(0,0,0,.72f));
  FSlateDrawElement::MakeText(List,++Layer,Geo(P,Size),Text,Face,ESlateDrawEffect::None,Color);
 };
 auto Pulse=[T](float HalfPeriod){return .76f+.24f*FMath::Cos(PI*T/HalfPeriod);};
 FSlateDrawElement::MakeBox(List,++Layer,G.ToPaintGeometry(),White,ESlateDrawEffect::None,RGB(0x050609));
 List.PushClip(FSlateClippingZone(Geo({0,0},{1920,1080})));
 Art(EArt::Table,{0,0},{1920,1080});
 Art(EArt::Incense,{32,129},{215,204},Closing?.48f:1.f);
 if(Closing)Box(White,{237,140},{9,9},RGB(0x32201c));
 else if(GraceMist.GetResourceObject()){
  Box(&GraceMist,{198,101},{86,86},FLinearColor(1,.12f,.004f,.8f*Pulse(1.8f)));
  Box(&GraceMist,{233,136},{16,16},FLinearColor(1,.87f,.42f,Pulse(1.8f)));
 }
 // Follow the incense tip. Reuse one short polyline for each wisp.
 TArray<FVector2f> Points;
 Points.Reserve(37);
 const auto Bounds=Geo({0,0},{1920,1080});
 ++Layer;
 for(int32 J=0;J<16;++J){
  const float P=J/15.f-.5f;
  Points.Reset();
  for(int32 K=0;K<=36;++K){
   const float F=Cut+(1-Cut)*K/36.f,V=10*F-1.6f*T+P*2.7f;
   Points.Add({241+236*F*F+F*(44*FMath::Sin(V)+75*P+26),144-172*F+F*(15*FMath::Cos(V*1.35f)+55*P)});
  }
  FSlateDrawElement::MakeLines(List,Layer,Bounds,Points,ESlateDrawEffect::None,FLinearColor(.61f,.71f,.86f,.061f*(1-Cut)),true,1.6f+1.4f*P);
 }
 Label(TEXT("Остатки"),422,192,72,Cream,true);
 const auto Bowl=Session.GetResidue()>0?EArt::Bowl:EArt::Empty;
 if(BowlLight>0&&GraceMist.GetResourceObject())
  Box(&GraceMist,{54,176},{725,725},FLinearColor(1,.38f,.06f,.55f*BowlLight));
 Art(Bowl,L.Bowl(),L.BowlSize(),1+.28f*BowlLight);
 Label(FString::Printf(TEXT("В миске осталось: %d"),Session.GetResidue()),422,824.5f,34,Gold);
 Label(TEXT("Остатки копятся и не сгорают"),422,872.5f,25,RGB(0xc2af9e));
 if(Closing)Art(EArt::Off,{781,75},{438,438});
 else{
  Art(EArt::Light,{705,0},{352,346},1,Pulse(1.13f));
  Art(EArt::Light,{943,0},{352,346},1,Pulse(1.55f));
 }
 const bool Dragging=DragOffer.RequestId.IsValid();
 const bool AltarHot=Dragging&&OverAltar(OfferPos),ChestHot=Dragging&&OverChest(OfferPos);
 if((AltarHot||ChestHot)&&GraceMist.GetResourceObject())
  Box(&GraceMist,{640,AltarHot?-66.f:390.f},{720,720},FLinearColor(1,.36f,.04f,.78f));
 Art(EArt::Altar,{781,75},{438,438},AltarHot?1.38f:1.f,1-FMath::SmoothStep(0.f,ExtinguishTime,ExitAge));
 const bool Showing=ReadingWord!=INDEX_NONE;
 const float TimeInWord=float(FPlatformTime::Seconds()-WordStart);
 if(AltarAsh||(Showing&&TimeInWord>=FireEnd))
  Art(EArt::Ash,{781,75},{438,438},Closing?.45f:1.f);
 if(Showing&&TimeInWord<FireEnd){
  const float Phase=TimeInWord/FireEnd;
  const float Flame=FMath::SmoothStep(0.f,.24f,Phase)*(1-FMath::SmoothStep(.45f,1.f,Phase));
  Art(EArt::Fire,{781,75},{438,438},1,Flame);
 }else if(Showing&&TimeInWord<FlashEnd){
  Art(EArt::Glow,{781,75},{438,438},1,FMath::SmoothStep(FireEnd,GlowEnd,TimeInWord));
 }
 Art(EArt::Chest,{758,534},{465,461},ChestHot?1.38f:1.f);
 const float Age=float(FPlatformTime::Seconds()-ProbeStart);
 const int32 Tomorrow=Session.GetTomorrowProbeCount();
 if(Tomorrow>0){
  const float Grow=FMath::SmoothStep(0.f,.24f,Age);
  const FVector2f Size=FVector2f(298,182)*(.78f+.22f*Grow);
  Art(EArt::Herbs,FVector2f(1003,801)-Size*.5f,Size,1,.45f+.55f*Grow);
 }
 Label(TEXT("Перетащите два Остатка из миски"),1530,152,30,Cream);
 Label(TEXT("Алтарь Старших"),1530,265,52,Cream,true);
 Label(TEXT("Карточка знаний о мире"),1530,326.5f,28,Peach);
 FLinearColor ActionGold=Gold;
 ActionGold.A=ActionAlpha;
 Art(EArt::Card,{1368,360},{83,91},1,ActionAlpha);
 Label(TEXT("Получить Слово"),1559.5f,405.5f,29,ActionGold);
 Label(TEXT("Запасы на завтра"),1530,641,52,Cream,true);
 Label(TEXT("Одна бесплатная проба завтра"),1530,702.5f,28,Peach);
 const float Flash=Age>=1.09f?1-FMath::SmoothStep(1.09f,1.35f,Age):0;
 Art(EArt::Token,{1322.3f,751.8f},{60,59.4f},1+3*Flash,ActionAlpha);
 if(Age>=.24f&&Age<1.09f){
  const float Flight=(Age-.24f)/.85f;
  const float Rise=FMath::SmoothStep(0.f,.36f,Flight);
  const float Land=FMath::SmoothStep(.36f,1.f,Flight);
  const FVector2f Center(1000+40*Rise+312.3f*Land,800-106*Rise+87.5f*Land);
  const FVector2f Size=FVector2f(60,59.4f)*(.4f+2*Rise-1.4f*Land);
  if(GraceMist.GetResourceObject())Box(&GraceMist,Center-Size,Size*2,FLinearColor(1,.31f,.04f,.78f*Rise));
  Art(EArt::Token,Center-Size*.5f,Size,1,Rise);
 }
 Label(TEXT("Получить Малую пробу"),1555.5f,781.5f,29,ActionGold);
 if(const int32 N=Tomorrow-(Age<1.09f?1:0);N>0)
  Label(FString::Printf(TEXT("Малых проб на завтра: %d"),N),1530,841,23,RGB(0xf2d198));
 const float Lift=OfferingDown&&OfferingHover?2.f:-2.f*NextLight;
 Art(EArt::Next,L.Next()+FVector2f(-29,-13+Lift),{342,124},1+.96f*NextLight,ActionAlpha);
 // The source button has a baked caption. Mask it under the live PT Serif label.
 Box(White,{1576,921+Lift},{92,48},RGB(0x45271c));
 FLinearColor NextText=Cream;
 NextText.A=ActionAlpha;
 Label(TEXT("Далее"),1622,945+Lift,30,NextText);
 if(Dragging)Art(EArt::Pile,OfferPos-FVector2f(72.5f,44),{145,88});
 if(FPlatformTime::Seconds()<MessageUntil){
  Box(White,{200,366},{444,82},RGB(0x635e59));
  Box(White,{201,367},{442,80},RGB(0x141315));
  Label(OfferMessage,422,407,31,RGB(0xcccccc));
 }
 if(Closing){
  const float Shade=FMath::SmoothStep(0.f,ShadeTime,ExitAge);
  TArray<FSlateGradientStop> Stops;
  Stops.Emplace(FVector2f(0,0),FLinearColor(.004f,.007f,.016f,.29f*Shade));
  Stops.Emplace(FVector2f(1920,1080),FLinearColor(.001f,.002f,.006f,.69f*Shade));
  FSlateDrawElement::MakeGradient(List,++Layer,Bounds,MoveTemp(Stops),Orient_Vertical);
 }
 const float Fade=1.f-FMath::SmoothStep(0.f,.35f,T);
 if(Fade>0)Box(White,{0,0},{1920,1080},FLinearColor(0,0,0,Fade));
 List.PopClip();
 if(Showing&&TimeInWord>=GlowEnd){
  const FVector2f Start=-L.Origin/L.Scale,Extent=View/L.Scale;
  if(TimeInWord>=FlashEnd){
   const FWordRect Rect(View);
   Box(White,Start,Extent,FLinearColor(.001f,.002f,.004f,.76f));
   const FVector2f Pos=(Rect.Top-L.Origin)/L.Scale,Size=Rect.Size/L.Scale;
   for(int32 I=1;I<=6;++I){
    const float Pad=I*5.f;
    Box(White,Pos+FVector2f(-Pad,12-Pad),Size+FVector2f(2*Pad,2*Pad),FLinearColor(0,0,0,.12f));
   }
   Box(&WordArt,Pos,Size,FLinearColor::White);
  }
  if(TimeInWord<ReadStart){
   const float Light=FMath::SmoothStep(GlowEnd,FlashEnd,TimeInWord)*(1-FMath::SmoothStep(FlashEnd,ReadStart,TimeInWord));
   Box(White,Start,Extent,FLinearColor(1,.75f,.39f,Light));
   if(GraceMist.GetResourceObject())
    Box(&GraceMist,{ -650,-1356 },{3300,3300},FLinearColor(1,.99f,.9f,Light));
  }
 }
 return Layer;
}

bool UVTWorkshopRoot::CancelOfferingDrag(){
 if(!DragOffer.RequestId.IsValid())return false;
 DragOffer=FVTOfferingRequest();
 return true;
}

bool UVTWorkshopRoot::BeginOfferingExit(){
 if(ReadingWord!=INDEX_NONE||DragOffer.RequestId.IsValid()||IssuingProbe())return false;
 auto* PC=Cast<AVTWorkshopController>(GetOwningPlayer());
 auto* Session=PC?PC->GetRunSession():nullptr;
 if(!Session||!Session->BeginOfferingExit())return false;
 VTPlay(this,EVTSound::Click);
 if(auto* Audio=VTSound(this))Audio->Brew(false);
 OfferingExitStart=FPlatformTime::Seconds();
 OfferingDown=OfferingHover=OfferingBowlHover=false;
 MessageUntil=NextLight=BowlLight=0;
 UE_LOG(LogTemp,Display,TEXT("VT offering exit day %d"),Session->Visits().Day);
 return true;
}

bool UVTWorkshopRoot::OfferingPointer(FVector2D Position,bool Press,bool Release){
 auto* PC=Cast<AVTWorkshopController>(GetOwningPlayer());
 auto* Session=PC?PC->GetRunSession():nullptr;
 if(OfferingExitStart>=0||!Session||!Session->InOfferings())return false;
 int32 W=0,H=0;
 PC->GetViewportSize(W,H);
 const FOfferingLayout Layout(W,H);
 if(ReadingWord!=INDEX_NONE){
  if(FPlatformTime::Seconds()-WordStart<ReadStart||Layout.Scale<=0)return false;
  const FWordRect Rect{FVector2f(float(W),float(H))};
  const bool Outside=Rect.Outside(FVector2f(Position));
  if(Press)WordOutsideDown=Outside;
  if(Release){
   if(WordOutsideDown&&Outside){
    ReadingWord=INDEX_NONE;
    WordArt.SetResourceObject(nullptr);
    VTPlay(this,EVTSound::Click);
    AltarAsh=true;
   }
   WordOutsideDown=false;
  }
  return false;
 }
 OfferingHover=Layout.Hit(Position);
 OfferingBowlHover=Layout.OverBowl(Position);
 if(FPlatformTime::Seconds()-OfferingStart<.35)return false;
 if(IssuingProbe()){OfferingHover=OfferingBowlHover=false;return false;}
 if(Layout.Scale<=0){CancelOfferingDrag();return false;}
 if(Press&&!DragOffer.RequestId.IsValid()){
  OfferingDown=OfferingHover;
  if(OfferingBowlHover){
   if(Session->GetResidue()<UVTRunSession::OfferingCost){
    VTPlay(this,EVTSound::Reject);
    OfferMessage=TEXT("Не хватает Остатков");
    MessageUntil=FPlatformTime::Seconds()+1;
   }else{
    MessageUntil=0;
    DragOffer=Session->BeginOffering();
   }
  }
 }
 if(DragOffer.RequestId.IsValid()){
  OfferingHover=false;
  OfferPos=(FVector2f(Position)-Layout.Origin)/Layout.Scale;
  if(Release){
   const auto Request=DragOffer;
   CancelOfferingDrag();
   if(OverChest(OfferPos)){
    const auto Result=Session->TryBuyOffering(TEXT("FreeProbe"),Request);
    if(Result.Error==EVTOfferingError::None){
     VTPlay(this,EVTSound::Residue);
     bCouponChime=true;
     ProbeStart=FPlatformTime::Seconds();
     UE_LOG(LogTemp,Display,TEXT("VT chest coupon %s tomorrow %d"),*Result.CouponId.ToString(),Session->GetTomorrowProbeCount());
    }else VTPlay(this,EVTSound::Reject);
   }else if(OverAltar(OfferPos)){
    OfferToAltar(*Session,Request);
   }
  }
  return false;
 }
 if(!Release)return false;
 const bool Click=OfferingDown&&OfferingHover;
 OfferingDown=false;
 return Click&&BeginOfferingExit();
}

void UVTWorkshopRoot::UpdateOfferings(APlayerController* PC){
 if(bWordChime&&ReadingWord!=INDEX_NONE&&FPlatformTime::Seconds()-WordStart>=FlashEnd){
  bWordChime=false;
  VTPlay(this,EVTSound::Reveal);
 }
 if(bCouponChime&&FPlatformTime::Seconds()-ProbeStart>=1.09){
  VTPlay(this,EVTSound::Ready);
  bCouponChime=false;
 }
 if(OfferingExitStart>=0){
  const double Elapsed=FPlatformTime::Seconds()-OfferingExitStart;
  if(Elapsed<SmokeTime)return;
  auto* OwnerPC=Cast<AVTWorkshopController>(PC);
  auto* Session=OwnerPC?OwnerPC->GetRunSession():nullptr;
  if(Session&&Session->TryFinishOfferings()){
   OfferingArt.Reset();
   OfferingExitStart=-1;
   UE_LOG(LogTemp,Display,TEXT("VT offering exit completed %.3fs"),Elapsed);
   ShowVision(Session->PendingVision());
  }
  return;
 }
 const bool WasReading=ReadingWord!=INDEX_NONE;
 if(!FSlateApplication::Get().IsActive()){CancelOfferingDrag();WordOutsideDown=OfferingDown=OfferingHover=OfferingBowlHover=false;return;}
 FVector2D P;
 if(PC->WasInputKeyJustPressed(EKeys::Escape))CancelOfferingDrag();
 if(PC->GetMousePosition(P.X,P.Y)){
  if(OfferingPointer(P,PC->WasInputKeyJustPressed(EKeys::LeftMouseButton),PC->WasInputKeyJustReleased(EKeys::LeftMouseButton)))return;
  if(!PC->IsInputKeyDown(EKeys::LeftMouseButton)){CancelOfferingDrag();WordOutsideDown=OfferingDown=false;}
 }else {CancelOfferingDrag();WordOutsideDown=OfferingDown=OfferingHover=OfferingBowlHover=false;}
 const float Dt=PC->GetWorld()->GetDeltaSeconds();
 NextLight=FMath::FInterpConstantTo(NextLight,OfferingHover?1.f:0.f,Dt,5.f);
 BowlLight=FMath::FInterpConstantTo(BowlLight,OfferingBowlHover?1.f:0.f,Dt,4.f);
 if(!WasReading&&FPlatformTime::Seconds()-OfferingStart>=.35&&
    (PC->WasInputKeyJustPressed(EKeys::Enter)||PC->WasInputKeyJustPressed(EKeys::SpaceBar)))BeginOfferingExit();
}
