#include "VTTreatmentDecor.h"
#include "LavkaView.h"
#include "VTAthanorFrame.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"
#include "Misc/Paths.h"
#include "VTInspection.h"
#include "Engine/Texture2D.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#if WITH_EDITOR
#include "HAL/IConsoleManager.h"
#endif

const TArray<FVTTreatmentAnchor>& VTTreatmentAnchors(){
 // Primary is the point connected to the plaque. Paired points share a parameter.
 static const TArray<FVTTreatmentAnchor> Anchors=[](){
 TArray<FVTTreatmentAnchor> Points={
  {TEXT("Head"),{676.00f,197.28f},{837.00f,209.00f},9.00f},
  {TEXT("Chest"),{676.00f,280.00f},{515.00f,266.00f},9.00f},
  {TEXT("Abdomen"),{676.00f,332.64f},{837.00f,419.00f},9.00f},
  {TEXT("Back"),{676.00f,306.32f},{837.00f,303.00f},9.00f},
  {TEXT("Skin"),{627.12f,264.96f},{515.00f,327.00f},9.00f},
  {TEXT("Arms"),{592.34f,347.68f},{515.00f,427.00f},9.00f,{759.66f,347.68f}},
  {TEXT("Legs"),{699.50f,488.68f},{837.00f,492.00f},9.00f,{652.50f,488.68f}},
  {TEXT("Vision"),{676.00f,192.58f},{515.00f,216.00f},4.00f},
  {TEXT("Hearing"),{697.62f,199.16f},{837.00f,223.00f},4.00f,{654.38f,199.16f}},
  {TEXT("Smell"),{676.00f,201.98f},{515.00f,268.00f},4.00f},
  {TEXT("Taste"),{676.00f,211.38f},{837.00f,275.00f},4.00f},
  {TEXT("Touch"),{777.52f,367.42f},{837.00f,425.00f},4.00f,{574.48f,367.42f}},
  {TEXT("Pain"),{676.00f,322.30f},{515.00f,420.00f},4.00f},
  {TEXT("Temperature"),{676.00f,268.72f},{837.00f,340.00f},4.00f},
  {TEXT("Balance"),{676.00f,176.60f},{515.00f,168.00f},4.00f},
  {TEXT("Internal"),{676.00f,358.96f},{515.00f,483.00f},4.00f},
  {TEXT("Memory"),{676.00f,195.40f},{827.00f,195.40f},18.00f},
  {TEXT("Sleep"),{676.00f,233.94f},{827.00f,233.94f},18.00f},
  {TEXT("Attachment"),{676.00f,280.94f},{827.00f,280.94f},18.00f},
  {TEXT("Emotions"),{676.00f,339.22f},{827.00f,339.22f},18.00f},
 };
 for(auto& A:Points){
  A.Primary.X+=FVTTreatmentLayout::Shift;
  A.Plate.X+=FVTTreatmentLayout::Shift;
  if(A.IsPair())A.Secondary.X+=FVTTreatmentLayout::Shift;
 }
 return Points;
 }();
 return Anchors;
}

namespace {
struct FFigureLayer {
 const TCHAR* Folder;
 const TCHAR* Key;
 FVector2f TopLeft,Size;
 FIntPoint Pixels;
};
// FourLights viewBox, including transparent padding. The outer dial is part of Desk.
const FFigureLayer FigureLayers[]={
 {TEXT("Background"),TEXT("HeadGroove"),{619.6f,145.58f},{112.8f,112.8f},{360,360}},
 {TEXT("Homunculus"),TEXT("ContactShadow"),{516.2f,148.4f},{319.6f,462.48f},{680,984}},
 {TEXT("Homunculus"),TEXT("Homunculus"),{535.94f,166.26f},{280.12f,420.18f},{1024,1536}}
};
constexpr float FigureScale=1920.f/1440.f;
}
void FVTTreatmentDecor::PrepareFigure(TArray<FSlateBrush>& Brushes){
 Brushes.SetNum(UE_ARRAY_COUNT(FigureLayers));
 for(int32 I=0;I<Brushes.Num();++I){
  if(Brushes[I].GetResourceObject())continue;
  const auto& Art=FigureLayers[I];
  const FString Path=FString::Printf(TEXT("/Game/VT/UI/Treatment/%s/T_VT_Treatment_%s.T_VT_Treatment_%s"),Art.Folder,Art.Key,Art.Key);
  auto* Texture=LoadObject<UTexture2D>(nullptr,*Path);
  if(!Texture)UE_LOG(LogTemp,Error,TEXT("Missing treatment artwork %s"),*Path);
  Brushes[I].DrawAs=ESlateBrushDrawType::Image;
  Brushes[I].SetResourceObject(Texture);
 }
}

int32 FVTInspectionSelection::Hit(FVector2f Local)const{
 const FVector2f P=Local/FigureScale;
 for(int32 I=0;I<3;++I){
  if(FMath::Abs(P.X-FVTTreatmentLayout::Area)<=96&&FMath::Abs(P.Y-(209+99*I))<=43)return FirstArea+I;
 }
 int32 Nearest=INDEX_NONE;
 // Resolve overlapping hit areas by distance, independently of selection and paint order.
 const bool Spirit=Area==EVTDomain::Spirit;
 const float Radius=Spirit?18.f:Area==EVTDomain::Perception?12.f:16.f;
 float Best=Radius*Radius;
 for(int32 I=0;I<VTParameters().Num();++I){
  const auto& Param=VTParameters()[I];
  if(Param.Area!=Area)continue;
  const auto* A=VTTreatmentAnchors().FindByPredicate([&](const FVTTreatmentAnchor& Item){return Item.ParameterId==Param.Id;});
  if(!A)continue;
  if(FMath::Abs(P.X-A->Plate.X)<=(Spirit?66:62)&&FMath::Abs(P.Y-A->Plate.Y)<=18)return FirstAction+I;
  float D=(P-A->Primary).SizeSquared();
  if(A->IsPair())D=FMath::Min(D,(P-A->Secondary).SizeSquared());
  if(D<Best){Nearest=FirstAction+I;Best=D;}
 }
 return Nearest;
}
void FVTInspectionSelection::Refresh(const UVTRunSession& Session){
 auto Next=Session.InspectionView();
 if(Next.Rows.IsEmpty()||View.Rows.IsEmpty()||Next.Rows[0].Request.VisitToken!=View.Rows[0].Request.VisitToken){
  Area=EVTDomain::Body;
  for(auto& Previous:LastSelection)Previous=INDEX_NONE;
 }
 View=MoveTemp(Next);
}
bool FVTInspectionSelection::Select(UVTRunSession& Session,int32 Action){
 if(!Session.Visits().InTreatment())return false;
 if(IsArea(Action)){
  Refresh(Session);
  if(View.Rows.IsEmpty())return false;
  Area=static_cast<EVTDomain>(Action-FirstArea);
  return true;
 }
 const int32 I=Index(Action);
 if(!View.Rows.IsValidIndex(I)||VTParameters()[I].Area!=Area||!Session.TryInspect(View.Rows[I].Request))return false;
 LastSelection[static_cast<int32>(Area)]=I;
 Refresh(Session);
 return true;
}

void FVTTreatmentDecor::PaintFigure(const FGeometry& G,FSlateWindowElementList& Out,int32& Z,
 const TArray<FSlateBrush>& Brushes,FVector2f Origin,float FrameScale,const FVTInspectionSelection& Selection,int32 Hovered,int32 Destination){
 const int32 Selected=Selection.Selected();
 const float Scale=FrameScale*FigureScale;
 if(Brushes.Num()!=UE_ARRAY_COUNT(FigureLayers)||Origin.X+(900.f+FVTTreatmentLayout::Shift)*Scale<=0)return;
 for(int32 I=0;I<Brushes.Num();++I){
  if(!Brushes[I].GetResourceObject())continue;
  const auto& Art=FigureLayers[I];
  const auto Geo=G.ToPaintGeometry(Art.Size,FSlateLayoutTransform(Scale,Origin+(Art.TopLeft+FVector2f(FVTTreatmentLayout::Shift,0))*Scale));
  FSlateDrawElement::MakeBox(Out,++Z,Geo,&Brushes[I],ESlateDrawEffect::None,FLinearColor::White);
 }
 // Keep connectors behind the markers, including paired ears and hands.
 const auto Canvas=G.ToPaintGeometry(FVector2f(1440,810),FSlateLayoutTransform(Scale,Origin));
 const FVTTreatmentDecor Wires{Out,Canvas,++Z};
 if(VTParameters().IsValidIndex(Selected)&&VTParameters().IsValidIndex(Destination)){
  auto AnchorAt=[](int32 I){
   return VTTreatmentAnchors().FindByPredicate([I](const FVTTreatmentAnchor& A){return A.ParameterId==VTParameters()[I].Id;});
  };
  const auto* Start=AnchorAt(Selected);
  const auto* End=AnchorAt(Destination);
  if(Start&&End){
   const auto Bend=(Start->Primary+End->Primary)*.5f-FVector2f(94,0);
   TArray<FVector2f> Path;
   for(int32 I=0;I<=32;++I){
    const float T=I/32.f,U=1.f-T;
    Path.Add(Start->Primary*(U*U)+Bend*(2*U*T)+End->Primary*(T*T));
   }
   const auto Tint=FLinearColor::FromSRGBColor(FColor(142,211,198));
   const FVector2f Dir=(Path[23]-Path[21]).GetSafeNormal(),Right(-Dir.Y,Dir.X);
   for(float Sign:{-1.f,1.f})Wires.Line(Path[22],Path[22]-Dir*9.f+Right*(Sign*5.f),Tint,2.f);
   FSlateDrawElement::MakeDashedLines(Out,++Z,Canvas,MoveTemp(Path),ESlateDrawEffect::None,Tint,2.f,5.f);
  }
 }
 const int32 SocketLayer=++Z;
 const FVTTreatmentDecor Decor{Out,Canvas,++Z};
 for(const auto& P:VTParameters()){
  if(P.Area!=Selection.Area)continue;
  const auto* Anchor=VTTreatmentAnchors().FindByPredicate([&](const FVTTreatmentAnchor& A){return A.ParameterId==P.Id;});
  if(!Anchor)continue;
  const float Side=Anchor->Plate.X>Anchor->Primary.X?1.f:-1.f;
  const bool Source=VTParameters().IsValidIndex(Selected)&&VTParameters()[Selected].Id==P.Id;
  const bool Active=Source||(VTParameters().IsValidIndex(Destination)&&VTParameters()[Destination].Id==P.Id);
  const bool Hot=VTParameters().IsValidIndex(Hovered)&&VTParameters()[Hovered].Id==P.Id;
  const auto WireColor=Active?FColor(142,211,198):Hot?FColor(255,214,137):FColor(166,127,85);
  const bool Spirit=P.Area==EVTDomain::Spirit;
  Wires.Line(Anchor->Primary+FVector2f(Spirit?20.f:0.f,0),Anchor->Plate-FVector2f(Side*(Spirit?66.f:60.f),0),FLinearColor::FromSRGBColor(WireColor),Active||Hot?2.f:1.f);
  auto DrawSocket=[&](FVector2f Center){
   static const FSlateRoundedBoxBrush Disc(FLinearColor::White);
   const float Diameter=Active&&Selection.Area==EVTDomain::Body?28.f:2*Anchor->Radius;
   const FVector2f Size(Diameter,Diameter);
   const auto Geo=G.ToPaintGeometry(Size,FSlateLayoutTransform(Scale,Origin+(Center-Size*.5f)*Scale));
   FSlateDrawElement::MakeBox(Out,SocketLayer,Geo,&Disc,ESlateDrawEffect::None,FLinearColor::FromSRGBColor(Active&&!Spirit?FColor(54,97,94):FColor(25,22,19)));
  };
  DrawSocket(Anchor->Primary);
  if(Anchor->IsPair())DrawSocket(Anchor->Secondary);
  Decor.Indicator(*Anchor,Active,Source&&Destination!=INDEX_NONE,false);
 }
}

void FVTTreatmentDecor::Line(FVector2f A,FVector2f B,FLinearColor Color,float Width)const{
 const TArray<FVector2f> Points={A,B};
 FSlateDrawElement::MakeLines(List,Layer,Geometry,Points,ESlateDrawEffect::None,Color,true,Width);
}

void FVTTreatmentDecor::Ring(FVector2f Center,float Radius,FLinearColor Color,float Width)const{
 TArray<FVector2f> Points;
 Points.Reserve(33);
 for(int32 I=0;I<=32;++I){
  const float Angle=I*PI/16.f;
  Points.Add(Center+Radius*FVector2f(FMath::Cos(Angle),FMath::Sin(Angle)));
 }
 FSlateDrawElement::MakeLines(List,Layer,Geometry,Points,ESlateDrawEffect::None,Color,true,Width);
}

void FVTTreatmentDecor::Form()const{
 const auto Ink=FLinearColor::FromSRGBColor(FColor(132,87,48));
 const TArray<FVector2f> Edge={{473,657.5f},{1143,657.5f},{1143,738.5f},{473,738.5f},{473,657.5f}};
 FSlateDrawElement::MakeLines(List,Layer,Geometry,Edge,ESlateDrawEffect::None,Ink,true,.85f);
 Line({473,684.5f},{1143,684.5f},Ink,.85f);
 for(float X:{641.f,835.f})Line({X,657.5f},{X,684.5f},Ink,.85f);
 Line({585,684.5f},{585,738.5f},Ink,.85f);
 for(float Y:{710.5f,733.5f}){
  TArray<FVector2f> Points={{596,Y},{1130,Y}};
  FSlateDrawElement::MakeDashedLines(List,Layer,Geometry,MoveTemp(Points),ESlateDrawEffect::None,Ink,.85f,2.f);
 }
}

void FVTTreatmentDecor::Section(float X)const{
 const auto Copper=FLinearColor::FromSRGBColor(FColor(212,154,88));
 const TArray<FVector2f> Diamond={{X,148},{X+4,151.5f},{X,155},{X-4,151.5f},{X,148}};
 FSlateDrawElement::MakeLines(List,Layer,Geometry,Diamond,ESlateDrawEffect::None,Copper,true,1.3f);
 for(float Side:{-1.f,1.f}){
  const TArray<FVector2f> Points={{X+Side*8,151.5f},{X+Side*14,151.5f},{X+Side*67.5f,151.5f}};
  const TArray<FLinearColor> Colors={Copper.CopyWithNewOpacity(0),Copper,Copper.CopyWithNewOpacity(0)};
  FSlateDrawElement::MakeLines(List,Layer,Geometry,Points,Colors,ESlateDrawEffect::None,FLinearColor::White,true,1.f);
 }
}

void FVTTreatmentDecor::Indicator(const FVTTreatmentAnchor& A,bool Active,bool Source,bool Connect)const{
 const auto Color=FLinearColor::FromSRGBColor(Source?FColor(234,130,102):Active?FColor(142,211,198):FColor(217,163,98));
 const bool Spirit=A.Radius==18.f;
 const float Side=A.Plate.X>A.Primary.X?1.f:-1.f;
 if(Connect)Line(A.Primary+FVector2f(Spirit?20.f:0.f,0),A.Plate-FVector2f(Side*(Spirit?66.f:60.f),0),Color,Active?2.f:1.f);
 auto Mark=[&](FVector2f P){
  // Adjacent face markers are 9.4 units apart. Keep both visible when selected.
  const bool Compact=A.Radius==4.f;
  const float Radius=Active&&!Spirit&&!Compact?14.f:A.Radius;
  Ring(P,Radius,Color,Active?(Compact?1.5f:2.f):1.f);
  const float Dot=Active&&!Compact?3.f:1.f;
  Ring(P,Spirit?2.5f:Dot,Color,Spirit?5.f:Dot*2.f);
 };
 Mark(A.Primary);
 if(A.IsPair())Mark(A.Secondary);
 if(!Spirit)return;
 TArray<FVector2f> Petal;
 Petal.Reserve(25);
 for(int32 I=0;I<8;++I){
  const float Angle=I*PI/4.f;
  const FVector2f U(FMath::Cos(Angle),FMath::Sin(Angle)),V(-U.Y,U.X);
  Petal.Reset();
  for(int32 J=0;J<=24;++J){
   const float T=J*PI/12.f;
   Petal.Add(A.Primary+U*(7.f+8.f*FMath::Cos(T))+V*(4.f*FMath::Sin(T)));
  }
  FSlateDrawElement::MakeLines(List,Layer,Geometry,Petal,ESlateDrawEffect::None,Color,true,1.f);
 }
}

namespace {
void LoadOverviewBrush(FSlateBrush& Brush,const TCHAR* Folder,const TCHAR* Key){
 const auto Path=FString::Printf(TEXT("/Game/VT/UI/Treatment/%s/T_VT_Treatment_%s.T_VT_Treatment_%s"),Folder,Key,Key);
 auto* Texture=LoadObject<UTexture2D>(nullptr,*Path);
 if(!Texture)UE_LOG(LogTemp,Error,TEXT("Missing treatment panel %s"),*Path);
 Brush.DrawAs=ESlateBrushDrawType::Image;
 Brush.SetResourceObject(Texture);
}
void LoadOverviewArt(TMap<FName,FSlateBrush>& Panels){
 auto Add=[&](const TCHAR* Folder,const TCHAR* Key){
  auto& Brush=Panels.FindOrAdd(FName(Key));
  if(!Brush.GetResourceObject())LoadOverviewBrush(Brush,Folder,Key);
 };
 for(const auto* Key:{TEXT("AreaNormal"),TEXT("AreaSelected"),TEXT("ExamNormal"),TEXT("ExamSelected"),TEXT("FormPaper"),TEXT("Observations")})
  Add(TEXT("Labels"),Key);
 for(const auto* Key:{TEXT("Symbols"),TEXT("PlateNormal"),TEXT("PlateActive"),TEXT("Apply")})Add(TEXT("Panels"),Key);
}
void LoadMizvaPanel(FSlateBrush& Brush,int32 Level){
 if(Level<0||Level>5){Brush.SetResourceObject(nullptr);return;}
 LoadOverviewBrush(Brush,TEXT("Mizva"),*FString::Printf(TEXT("Mizva%02d"),Level));
}
}

FString FVTExperimentRecord::TargetLabel()const{
 auto Label=[](FName Id)->FString{
  for(const auto& P:VTParameters())if(P.Id==Id)return FString(P.Label);
  return TEXT("Мизва");
 };
 if(bRestoredOwn)return TEXT("Свои ощущения возвращены");
 if(DestinationParameterId.IsNone())return Label(SourceParameterId);
 const FString Route=Label(SourceParameterId)+TEXT(" → ")+Label(DestinationParameterId);
 if(Forecast.IsSet())return Route;
 if(ParameterAfter!=DestinationParameterId)return FString(TEXT("Попытка · "))+Route;
 return Route;
}

FString FVTExperimentRecord::OutcomeLabel()const{
 if(Forecast.IsSet()){
  if(Forecast.GetValue()==EVTForecast::Better)return TEXT("Лучше");
  if(Forecast.GetValue()==EVTForecast::Worse)return TEXT("Хуже");
  return TEXT("Никак");
 }
 if(MizvaAfter==0)return TEXT("Пациент погиб");
 if(ResultId==TEXT("MizvaBlocked"))return TEXT("Мизва блокирует состав");
 if(ResultId==TEXT("Success"))return ConditionId.IsNone()?TEXT("Мизва в норме"):TEXT("Нарушение устранено");
 if(ResultId==TEXT("Worse"))return TEXT("Ухудшение");
 if(ResultId==TEXT("InsufficientDepth"))return TEXT("Недостаточная глубина");
 if(ResultId==TEXT("NoEffect")&&!DestinationParameterId.IsNone()&&ParameterAfter==DestinationParameterId)
  return TEXT("Перенос без улучшения");
 if(ResultId==TEXT("NoEffect"))return TEXT("Без изменений");
 if(ResultId==TEXT("Partial"))return ConditionId.IsNone()&&MizvaBefore>=3&&MizvaBefore<=4?TEXT("В пределах нормы"):TEXT("Частичное улучшение");
 return TEXT("Состав применён");
}

FString FVTExperimentRecord::MizvaLabel()const{
 if(Forecast.IsSet())return TEXT("Состояние не изменилось");
 FString Line=FString::Printf(TEXT("Мизва %d → %d"),MizvaBefore,MizvaAfter);
 if(GraceBefore!=GraceAfter)Line+=FString::Printf(TEXT(" · Благодать %d → %d"),GraceBefore,GraceAfter);
 return Line;
}

void UVTWorkshopRoot::PrepareTreatmentPanels(int32 Level){
 LoadOverviewArt(TreatmentPanels);
 LoadMizvaPanel(TreatmentMizva,Level);
}

void UVTWorkshopRoot::PaintTreatmentPanels(const FGeometry& G,FSlateWindowElementList& List,int32& Layer,
 const ALavkaEye& Eye,FVector2f Origin,float FrameScale)const{
 const float Scale=FrameScale*FigureScale;
 const auto* Session=Eye.AthanorSession();
 if(!Session||Origin.X+(FVTTreatmentLayout::Exam+123)*Scale<=0)return;
 const auto* Visit=Session->Visits().Current();
 const auto* State=Session->CurrentTreatment();
 if(!Visit||!State||!State->IsPatient())return;
 const auto Canvas=G.ToPaintGeometry(FVector2f(1440,810),FSlateLayoutTransform(Scale,Origin));
 const auto& White=*FCoreStyle::Get().GetBrush("WhiteBrush");
 const auto Ink=FLinearColor::FromSRGBColor(FColor(43,22,11));
 const auto Brown=FLinearColor::FromSRGBColor(FColor(97,56,24));
 const auto Gold=FLinearColor::FromSRGBColor(FColor(237,196,134));
 const auto Cream=FLinearColor::FromSRGBColor(FColor(255,240,207));
 auto Box=[&](const FSlateBrush& Brush,float X,float Y,float W,float H,FLinearColor Tint=FLinearColor::White){
  const auto Geo=G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(Scale,Origin+FVector2f(X,Y)*Scale));
  FSlateDrawElement::MakeBox(List,++Layer,Geo,&Brush,ESlateDrawEffect::None,Tint);
 };
 auto Art=[&](const TCHAR* Key,float X,float Y,float W,float H,float Alpha=1.f){
  const auto* Brush=TreatmentPanels.Find(FName(Key));
  if(Brush&&Brush->GetResourceObject())Box(*Brush,X,Y,W,H,FLinearColor(1,1,1,Alpha));
 };
 auto Symbol=[&](int32 Index,float X,float Y,float Size){
  const auto* Atlas=TreatmentPanels.Find(TEXT("Symbols"));
  if(!Atlas||!Atlas->GetResourceObject())return;
  FSlateBrush Part=*Atlas;
  Part.SetUVRegion(FBox2f({Index*.25f,0.f},{(Index+1)*.25f,1.f}));
  Box(Part,X-Size*.5f,Y-Size*.5f,Size,Size);
 };
 const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
 static const auto Pen=MakeShared<FCompositeFont>(NAME_None,FPaths::ProjectContentDir()/TEXT("VT/UI/Fonts/FF_VT_MarckScript_Regular.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
 static const auto Serif=MakeShared<FCompositeFont>(NAME_None,FPaths::ProjectContentDir()/TEXT("VT/UI/Fonts/FF_VT_PTSerif_Regular.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
 static const auto Title=MakeShared<FCompositeFont>(NAME_None,FPaths::ProjectContentDir()/TEXT("VT/UI/Fonts/FF_VT_CormorantGaramond_SemiBold.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
 auto Label=[&](const FString& Str,float X,float Y,float MaxWidth,int32 Pt,const TSharedRef<FCompositeFont>& Font,FLinearColor Tint,float MaxScale=1.f){
  const FSlateFontInfo Face(Font,Pt);
  const FVector2f Size(Measure->Measure(Str,Face));
  const float Fit=FMath::Min(MaxScale,MaxWidth/FMath::Max(1.f,Size.X));
  const auto Corner=Origin+(FVector2f(X,Y)-Size*(.5f*Fit))*Scale;
  const auto Geo=G.ToPaintGeometry(Size,FSlateLayoutTransform(Scale*Fit,Corner));
  FSlateDrawElement::MakeText(List,++Layer,Geo,Str,Face,ESlateDrawEffect::None,Tint);
 };
 auto Heading=[&](float X,const TCHAR* Str){
  Label(Str,X,115,190,15,Title,Gold);
  FVTTreatmentDecor{List,G.ToPaintGeometry(FVector2f(1440,810),FSlateLayoutTransform(Scale,Origin-FVector2f(0,19*Scale))),++Layer}.Section(X);
 };
 Heading(FVTTreatmentLayout::Area,TEXT("01  Область"));
 Heading(FVTTreatmentLayout::Center,TEXT("02  Параметр"));
 Heading(FVTTreatmentLayout::Exam,TEXT("03  Осмотр"));
 const TCHAR* Areas[]={TEXT("Тело"),TEXT("Восприятие"),TEXT("Дух")};
 const auto& View=Eye.Inspection.View;
 const auto Area=Eye.Inspection.Area;
 const int32 AreaIndex=static_cast<int32>(Area);
 const int32 Selected=Eye.Inspection.Selected();
 const int32 Hovered=FVTInspectionSelection::Index(Eye.AthanorHover);
 const auto* Exam=Eye.Inspection.Result();
 const bool Found=Eye.Inspection.ShowsSocket();
 const bool Ready=Eye.Placement.Placed()&&Eye.Placement.Matches(Session->Athanor())&&!Eye.FlaskInput.Active();
 const bool Routing=Ready&&Eye.Placement.NeedsDirection(Session->Athanor(),Exam);
 const int32 Dest=Routing?Eye.Placement.Destination:INDEX_NONE;
 const auto Aqua=FLinearColor::FromSRGBColor(FColor(142,211,198));
 int32 Totals[3]={};
 for(const auto& P:VTParameters()){
  const int32 Domain=static_cast<int32>(P.Area);
  ++Totals[Domain];

 }
 for(int32 I=0;I<3;++I){
  TGuardValue<FVector2f> AreaOrigin(Origin,Origin+FVector2f(FVTTreatmentLayout::AreaShift*Scale,0));
  const float Y=166+99.f*I;
  Art(I==AreaIndex?TEXT("AreaSelected"):TEXT("AreaNormal"),32,Y,192,86);
  if(Eye.AthanorHover==FVTInspectionSelection::FirstArea+I)Box(White,93,Y+47,94,1,Brown);
  Symbol(I,64,Y+34,30);
  Label(Areas[I],140,Y+34,119,I==1?16:21,Pen,Ink);
  Label(FString::Printf(TEXT("Осмотрено %d / %d"),View.Count(static_cast<EVTDomain>(I)),Totals[I]),128,Y+60,144,11,Serif,Brown);
 }
 for(int32 I=0;I<VTParameters().Num();++I){
  const auto& P=VTParameters()[I];
  if(P.Area!=Area)continue;
  const bool Active=I==Selected||I==Dest;
  const TCHAR* ShortLabel=P.Id==TEXT("Internal")?TEXT("Внутреннее"):P.Label;
  const auto* A=VTTreatmentAnchors().FindByPredicate([&](const FVTTreatmentAnchor& Item){return Item.ParameterId==P.Id;});
  if(!A)continue;
  const float HalfWidth=Area==EVTDomain::Spirit?67.f:63.f;
  Art(Active?TEXT("PlateActive"):TEXT("PlateNormal"),A->Plate.X-HalfWidth,A->Plate.Y-19,2*HalfWidth,38);
  const bool Inspected=View.Rows.IsValidIndex(I)&&View.Rows[I].bInspected;
  if(Inspected){
   static const FSlateRoundedBoxBrush Dot(FLinearColor::White,2.f);
   Box(Dot,A->Plate.X+HalfWidth-14,A->Plate.Y-2,4,4,Gold);
  }
  Label(ShortLabel,A->Plate.X,A->Plate.Y,Inspected?94:103,14,Title,Active?Aqua:I==Hovered?Gold:Cream);
 }
 const auto* Param=Exam?VTParameters()[Selected].Label:Areas[AreaIndex];
 {
 TGuardValue<FVector2f> ExamOrigin(Origin,Origin+FVector2f(FVTTreatmentLayout::ExamShift*Scale,0));
 Art(Found?TEXT("ExamSelected"):TEXT("ExamNormal"),904,164,246,126);
 if(Exam&&VTParameters()[Selected].Id==TEXT("Internal")){
  Label(TEXT("Внутренние"),Found?993:1027,194,Found?122:190,16,Pen,Ink);
  Label(TEXT("ощущения"),Found?993:1027,215,Found?122:190,16,Pen,Ink);
 }else Label(Param,Found?993:1027,207,Found?122:190,23,Pen,Ink);
 Box(White,933,228,Found?121:188,1,Brown);
 if(Found){
  FString First,Second;
  if(Exam->StateLabel.Split(TEXT(" "),&First,&Second)){
   Label(First,993,244,130,16,Pen,Ink);
   Label(Second,993,264,130,16,Pen,Ink);
  }else Label(Exam->StateLabel,993,253,130,16,Pen,Ink);
  static const FSlateRoundedBoxBrush Well(FLinearColor(.012f,.008f,.006f),29.f,FLinearColor(.68f,.36f,.1f),2.f);
  Box(Well,1067,198,58,58,Well.TintColor.GetSpecifiedColor());
  if(Eye.Placement.Target!=FVTTreatmentPlacement::ETarget::Condition)Label(TEXT("+"),1096,227,35,22,Serif,Gold);
 }else Label(Exam?TEXT("Без нарушений"):TEXT("Выберите участок"),1027,253,196,16,Pen,Ink);
 const float Pulse=FMath::Square(FMath::Sin(PI*Eye.FeedbackPulse));
 if(Pulse>.001f){
  static const FSlateRoundedBoxBrush Glow(FLinearColor::White,16.f);
  for(int32 I=1;I<=8;++I){
   const float D=I*1.65f;
   Box(Glow,904-D,309-D,246+2*D,236+2*D,FLinearColor(.8f,.30f,.065f,.025f*Pulse));
  }
 }
 if(TreatmentRecord.GetResourceObject())Box(TreatmentRecord,904,309,246,236,FLinearColor(1+.36f*Pulse,1+.15f*Pulse,1,1));
 FString ResultHeading=TEXT("РЕЗУЛЬТАТ ЛЕЧЕНИЯ"),Message=TEXT("Опыта ещё не было");
 FString Detail=TEXT("Здесь появится реакция"),ResultNote=TEXT("на пробу или состав.");
 if(Routing){
  ResultHeading=TEXT("ПЕРЕНОС РТУТЬЮ");
  Message=Eye.Placement.bPrompt?TEXT("Нужна вторая точка"):TEXT("Выберите цель");
  Detail=TEXT("В той же области");
  ResultNote=TEXT("На гомункуле");
  if(VTParameters().IsValidIndex(Dest)){
   Message=FString(Param)+TEXT(" → ")+VTParameters()[Dest].Label;
   Detail=TEXT("Направление выбрано");
   ResultNote=TEXT("Esc — отменить выбор");
  }
 }else if(!State->Experiments.IsEmpty()){
  const auto& Last=State->Experiments.Last();
  if(Last.Forecast.IsSet())ResultHeading=TEXT("МАЛАЯ ПРОБА");
  Message=Last.OutcomeLabel();
  Detail=Last.TargetLabel();
  ResultNote=Last.ResultId==TEXT("Applied")?FString(TEXT("Колба израсходована")):Last.MizvaLabel();
 }
 Label(ResultHeading,1023,341,190,10,Serif,Gold);
 for(float Angle:{0.f,PI*.25f,PI*.5f,PI*.75f}){
  const float R=Angle==0||Angle==PI*.5f?12.f:6.f;
  const FVector2f Center(FVTTreatmentLayout::Exam,386),Axis=FVector2f(FMath::Cos(Angle),FMath::Sin(Angle))*R;
  const TArray<FVector2f> Points={Center-Axis,Center,Center+Axis};
  const TArray<FLinearColor> Colors={Gold.CopyWithNewOpacity(0),Gold,Gold.CopyWithNewOpacity(0)};
  FSlateDrawElement::MakeLines(List,++Layer,Canvas,Points,Colors,ESlateDrawEffect::None,FLinearColor::White,true,1.5f);
 }
 Label(Message,1027,421,210,17,Title,Cream);
 Box(White,954,448,64,1,Gold);Box(White,1036,448,64,1,Gold);
 const auto Diamond=G.ToPaintGeometry(FVector2f(6,6),FSlateLayoutTransform(Scale,Origin+FVector2f(1024,445)*Scale));
 FSlateDrawElement::MakeRotatedBox(List,++Layer,Diamond,&White,ESlateDrawEffect::None,UE_PI*.25f,TOptional<FVector2f>(),FSlateDrawElement::RelativeToElement,Gold);
 Label(Detail,1027,468,210,12,Serif,Cream);
 Label(ResultNote,1027,488,210,12,Serif,Cream);
 Art(TEXT("Observations"),904,558,246,56);
 if(Eye.AthanorHover==FVTTreatmentHelp::Journal)Box(White,978,601,142,1,Brown);
 Symbol(3,943,586,52);
 Box(White,967,573,1,26,Brown);
 Label(FString::Printf(TEXT("Наблюдения · %d"),State->Experiments.Num()),1049,586,155,16,Pen,Ink);
 }
 if(TreatmentMizva.GetResourceObject())Box(TreatmentMizva,36,634,412,128);
 Art(TEXT("FormPaper"),466,651.5f,684,93);
 FVTTreatmentDecor{List,Canvas,++Layer}.Form();
 Label(TEXT("ЛИСТ ОСМОТРА"),557,671,150,9,Serif,Brown);
 Label(TEXT("ПАЦИЕНТ"),693,671,82,9,Serif,Brown);
 Label(UTF8_TO_TCHAR(Visit->Name),784,671,90,16,Pen,Ink);
 Label(TEXT("ОБЛАСТЬ"),878,671,75,9,Serif,Brown);
 const auto* FormLabel=Exam&&VTParameters()[Selected].Id==TEXT("Internal")?TEXT("Внутреннее"):Param;
 Label(Exam?FString::Printf(TEXT("%s · %s"),Areas[AreaIndex],FormLabel):FString(Areas[AreaIndex]),1023,671,211,14,Pen,Ink);
 if(Exam){
  const FString Note=FString::Join(Exam->Findings,TEXT(" "));
  const FSlateFontInfo Hand(Pen,15);
  int32 Split=INDEX_NONE;
  // Balance the handwritten lines by their rendered widths, keeping the same scale on both.
  float Width=Measure->Measure(Note,Hand).X;
  if(Width>526.f){
   for(int32 I=1;I<Note.Len()-1;++I){
    if(Note[I]!=' ')continue;
    const float Left=Measure->Measure(Note.Left(I),Hand).X;
    if(Left>=Width)break;
    const float Right=Measure->Measure(Note.Mid(I+1),Hand).X;
    if(Right<Width){Width=FMath::Max(Left,Right);Split=I;}
    if(Left>=Right)break;
   }
  }
  const float Fit=FMath::Min(1.f,526.f/FMath::Max(Width,1.f));
  Label(Split==INDEX_NONE?Note:Note.Left(Split),863,701,526,15,Pen,Ink,Fit);
  if(Split!=INDEX_NONE)Label(Note.Mid(Split+1),863,724,526,15,Pen,Ink,Fit);
 }
 Label(TEXT("ЗАКЛЮЧЕНИЕ"),529,711,105,9,Serif,Brown);
 Origin.X+=FVTTreatmentLayout::Shift*Scale;
 Art(TEXT("Apply"),553,587,246,51,Ready?1.f:.68f);
 Label(TEXT("Применить"),676,612.5f,216,21,Title,Ready?(Eye.AthanorHover==FVTTreatmentHelp::ApplyHint?Gold:Cream):FLinearColor::FromSRGBColor(FColor(194,182,162,174)));
 if(!Ready&&Eye.AthanorHover==FVTTreatmentHelp::ApplyHint&&!Eye.TreatmentHelp.Open&&!Eye.TablePan.Busy()){
  Art(TEXT("PlateNormal"),530,543.5f,292,38);
  Label(State->Mizva==0?TEXT("Лечение невозможно"):Eye.Placement.Placed()?TEXT("Колба установлена"):Eye.Placement.Active()?TEXT("Выберите гнездо"):TEXT("Выберите колбу и гнездо"),676,562.5f,267,14,Title,Gold);
 }
}

#if WITH_EDITOR
static FAutoConsoleCommand VTTreatmentArtCheck(TEXT("vt.TestTreatmentArt"),
 TEXT("Validate treatment anchors against the inspection catalogue."),
 FConsoleCommandDelegate::CreateLambda([](){
  const auto& Anchors=VTTreatmentAnchors();
  int32 Points=0;
  bool Valid=Anchors.Num()==VTParameters().Num();
  TMap<FName,FSlateBrush> Panels;
  LoadOverviewArt(Panels);
  for(const auto& Pair:Panels)Valid&=Pair.Value.GetResourceObject()!=nullptr;
  for(int32 I=0;I<=5;++I){
   FSlateBrush Level;
   LoadMizvaPanel(Level,I);
   Valid&=Level.GetResourceObject()!=nullptr;
  }
  Valid&=FVTTreatmentHelp::OverApply(FVector2f(FVTTreatmentLayout::Center,612.5f)*(4.f/3.f))&&!FVTTreatmentHelp::OverApply({0,0});
  TArray<FSlateBrush> Art;
  FVTTreatmentDecor::PrepareFigure(Art);
  for(int32 I=0;I<Art.Num();++I){
   const auto* T=Cast<UTexture2D>(Art[I].GetResourceObject());
   const auto& Spec=FigureLayers[I];
   if(!T){Valid=false;continue;}
   // The manifest describes imported artwork, independent of the current render device.
   const FIntPoint Imported(T->Source.GetSizeX(),T->Source.GetSizeY());
   UE_LOG(LogTemp,Display,TEXT("VT_FIGURE %s source=%dx%d runtime=%dx%d expected=%dx%d"),
    Spec.Key,Imported.X,Imported.Y,T->GetSizeX(),T->GetSizeY(),Spec.Pixels.X,Spec.Pixels.Y);
   Valid&=Imported==Spec.Pixels;
   Valid&=FMath::IsNearlyEqual(Spec.TopLeft.X+Spec.Size.X*.5f,676.f,.01f);
  }
  Valid&=(FigureLayers[0].TopLeft+FigureLayers[0].Size*.5f).Equals(FVector2f(676,201.98f),.01f);
  Valid&=FMath::IsNearlyEqual(FigureLayers[2].Size.Y,FigureLayers[2].Size.X*1.5f,.01f);
  for(const auto& P:VTParameters()){
   const auto* A=Anchors.FindByPredicate([&](const FVTTreatmentAnchor& Item){return Item.ParameterId==P.Id;});
   if(!A){Valid=false;continue;}
   Points+=A->IsPair()?2:1;
   Valid&=(P.Area==EVTDomain::Spirit)==(A->Radius==18.f);
  }
  if(Valid&&Points==24){UE_LOG(LogTemp,Display,TEXT("VT_TREATMENT_ART_OK"));}
  else {UE_LOG(LogTemp,Error,TEXT("VT_TREATMENT_ART_FAILED"));}
 }));
#endif
