#include "LavkaView.h"
#include "VTSound.h"
#include "UnrealClient.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

namespace {
bool AllowBookmarks(const UVTRunSession& Session){return !Session.InOfferings()&&!Session.IsDreaming();}
struct FChapter {const TCHAR *Id,*Title,*Intro,*Art;};
constexpr FChapter Chapters[]={
#include "VTJournalChapters.inl"
};
constexpr const TCHAR* Numerals[]={TEXT("I"),TEXT("II"),TEXT("III"),TEXT("IV"),TEXT("V"),TEXT("VI"),TEXT("VII"),TEXT("VIII"),TEXT("IX"),TEXT("X"),TEXT("XI"),TEXT("XII"),TEXT("XIII")};
// The supplied 1024 x 1536 bookmark doubles as a UI atlas.
struct FBookmarkLayout{
 static constexpr float Y=0,Scale=.28f,Cut=250;
 float X;
 explicit FBookmarkLayout(int32 Slot):X(32+Slot*235){}
 static bool Pager(FVector2f P){return P.X>=1440&&P.X<1580&&P.Y>=16&&P.Y<74;}
 FVector2f Local(FVector2f P)const{return (P-FVector2f(X,Y))/Scale+FVector2f(120,60);}
 bool Close(FVector2f P)const{return (P-FVector2f(806,188)).SizeSquared()<78.f*78.f;}
 bool Inside(FVector2f P)const{
  const float Bottom=882+.16f*FMath::Abs(P.X-512);
  return P.X>=122&&P.X<=902&&P.Y>=60&&P.Y<Bottom;
 }
};
constexpr int CloseBook=-1,PreviousPage=-2,NextPage=-3,BackToPage=-4,FindMix=-10;
bool ContainsKey(const FString& Art,const FString& Key){
 return (TEXT("+")+Art+TEXT("+")).Contains(TEXT("+")+Key+TEXT("+"));
}
}
void FVTJournal::Build(const TArray<FVTBookPart>& Parts){
 FString Last;
 if(Spreads.IsValidIndex(Page)){
  auto S=Spreads[Page];
  if(S.Chapter>=0)Last=S.First<0?Chapters[S.Chapter].Id:Entries[S.Chapter][S.First].Id;
 }
 Jump.Reset();Spreads.Reset();Filter.Reset();Hits.Reset();
 Spreads.Add({-1,-1});
 for(int C=0;C<6;C++){
  auto& Group=Entries[C];Group.Reset();
  Starts[C]=Spreads.Add({C,-1});Jump.Add(Chapters[C].Id,Starts[C]);
  for(const auto& P:Parts){
   if(FCString::Strcmp(P.Chapter,Chapters[C].Id))continue;
   if(Group.IsEmpty()||Group.Last().Id!=P.Entry){
    if(C==1||Group.Num()%2==0)Spreads.Add({C,Group.Num()});
    Jump.Add(P.Entry,Spreads.Num()-1);
    Group.Add({P.Entry,P.Title,P.Art,P.Label,{}});
   }
   Group.Last().Parts.Add(P);
  }
 }
 Page=Jump.FindRef(Last);
}
void FVTJournal::Back(){
 if(Filter.IsEmpty())Open=false;
 Filter.Reset();Hits.Reset();ReleaseGuard=true;
}
void FVTJournal::Activate(int32 Action){
 if(Action==CloseBook){Filter.Reset();Back();return;}
 if(Action==BackToPage){Back();return;}
 if(Action<=FindMix){
  const int Index=FindMix-Action;
  if(Entries[2].IsValidIndex(Index))Filter=Entries[2][Index].Art;
 }else{
  Filter.Reset();
  if(Action==PreviousPage||Action==NextPage)Action=Page+(Action==NextPage?1:-1);
  if(Spreads.IsValidIndex(Action))Page=Action;
 }
 Hits.Reset();
}
bool FVTJournal::CanOpen(const ALavkaEye& Eye)const{
 return !Eye.ChangingScene()&&!Eye.IsInspecting()&&!Eye.TablePan.Busy()&&!Eye.AthanorAnimating()
  &&!Eye.AthanorDrag.Armed()&&!Eye.FlaskInput.Active()&&!Eye.ConfirmingDiscard()&&!Eye.TreatmentHelp.Open;
}
void FVTJournal::Collect(const UVTRunSession& Session){
 // Availability is independent of page reads and of temporarily empty rack slots.
 const auto Parts=VTBuildBookView(Session);
 for(const auto& Row:VTReagentRows){
  if(Row.UnlockDay<=1||!Session.IsReagentUnlocked(Row.Reagent))continue;
  const FString Entry=FString(TEXT("Reagent."))+Row.Key;
  const FString Gift=Entry+TEXT(".Received");
  if(Known.Contains(Gift))continue;
  if(const auto* Part=Parts.FindByPredicate([&](const FVTBookPart& P){return Entry==P.Entry;})){
   Known.Add(Gift);
   Notes.Add({Entry,Part->Title,TEXT("В книге и арсенале")});
  }
 }
 for(const auto& P:Parts){
  const FString Id=P.Id;
  if(Known.Contains(Id))continue;
  Known.Add(Id);
  if(Id.StartsWith(TEXT("Lesson."))||Id.EndsWith(TEXT(".GeneralInfo"))||Session.IsBookRead(Id))continue;
  const FString Entry=P.Entry;
  FString Title=P.Title,Detail;
  if(Id.StartsWith(TEXT("Vision."))){
   Title=TEXT("Видение · ")+Title.Left(Title.Find(TEXT(" · ")));
   if(!Id.EndsWith(TEXT("_Image.Text")))Detail=FString(P.Title).RightChop(FString(P.Title).Find(TEXT(" · "))+3);
  }else if(Id.StartsWith(TEXT("Word.")))Title=P.Label;
  else if(Id.StartsWith(TEXT("Reagent.")))Detail=TEXT("Свойства изучены");
  else if(Id.StartsWith(TEXT("Compound."))){
   Title=TEXT("Новое сочетание");Detail=FString(P.Art).Replace(TEXT("+"),TEXT(" + "));
  }else if(Id.StartsWith(TEXT("Visit."))){
   if(Notes.ContainsByPredicate([&](const FNote& Note){return Note.Entry==Entry;}))continue;
   Detail=TEXT("Запись о визите");
  }
  Notes.Add({Entry,Title,Detail});
 }
}
void FVTJournal::ResolveNote(const UVTRunSession& Session,bool Read,int32 Index){
 if(!Notes.IsValidIndex(Index))return;
 if(Read){
  Build(VTBuildBookView(Session));
  const int32* Target=Jump.Find(Notes[Index].Entry);
  if(!Target)return;
  Page=*Target;Open=true;
 }
 Notes.RemoveAt(Index);ShowNote=!Open&&Notes.IsValidIndex(FirstNote);ReleaseGuard=true;OverSpine=false;
}
bool FVTJournal::OpenBook(AVTWorkshopController& PC,ALavkaEye& Eye,UVTRunSession& Session){
 if(Open||!CanOpen(Eye))return false;
 Eye.CancelPointer();OverSpine=false;
 Build(VTBuildBookView(Session));Open=true;VTPlay(&PC,EVTSound::Page);
 return true;
}
bool FVTJournal::Tick(AVTWorkshopController& PC,ALavkaEye& Eye,UVTRunSession& Session){
#if WITH_EDITOR
 if(PC.GetWorld()->GetMapName()==TEXT("Entry")&&FParse::Param(FCommandLine::Get(),TEXT("VTPreviewBookmark"))){
  static int32 Step=0;
  static const double Start=FPlatformTime::Seconds();
  if(Step==0){
   // Preview the mercury bookmark with the real morning delivery unlocked.
   Session.CreateNewRun();Session.TryCompleteIntro();Session.TryRest();
   Session.TryFinishOfferings();Session.TryCompleteNightmare();
   Notes={{TEXT("Vision.Day01_Image"),TEXT("Видение · День I"),TEXT("")},
          {TEXT("Reagent.Hg"),TEXT("Ртуть"),TEXT("В книге и арсенале")}};
   if(UpdateRow())VTPlay(&PC,EVTSound::Finding);
   Step=1;
  }
  const double T=FPlatformTime::Seconds()-Start;
  if(Step==1&&T>6){
   FScreenshotRequest::RequestScreenshot(TEXT("VTLeather.png"),true,false);Step++;
  }else if(Step==2&&T>6.5){ResolveNote(Session,false);ShowNote=true;Step++;}
  else if(Step==3&&T>7.5){FScreenshotRequest::RequestScreenshot(TEXT("VTHg.png"),true,false);Step++;}
  else if(Step==4&&T>8){ResolveNote(Session,true);Step++;}
  else if(Step==5&&T>9){FScreenshotRequest::RequestScreenshot(TEXT("VTHgBook.png"),true,false);Step++;}
  else if(Step==6&&T>9.6){Back();Step++;UE_LOG(LogTemp,Display,TEXT("VT_BOOKMARK_RETURN_OK"));}
  return true;
 }
 if(PC.GetWorld()->GetMapName()==TEXT("Entry")&&FParse::Param(FCommandLine::Get(),TEXT("VTPreviewBook"))){
  static int Frame=-24;
  if(Frame<0){++Frame;return true;}
  if(Frame==0){
   const FVTBookPart All[]={
#include "VTBookCatalog.inl"
   };
   TArray<FVTBookPart> Fixture;
   for(const auto& P:All)if(!FString(P.Id).EndsWith(TEXT(".Other"))&&!FString(P.Id).EndsWith(TEXT(".Loss")))Fixture.Add(P);
   Build(Fixture);Open=true;
   extern void VTJournalPreviewExamples();
   VTJournalPreviewExamples();
   UE_LOG(LogTemp,Display,TEXT("VT_BOOK_PREVIEW %d"),Spreads.Num());
  }
  if(Frame%4==0&&Frame/4<Spreads.Num()){
   Page=Frame/4;
   if(!FParse::Param(FCommandLine::Get(),TEXT("NullRHI")))
    FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Book%d.png"),Page)),true,false);
  }
  if(Frame==Spreads.Num()*4){
   UE_LOG(LogTemp,Display,TEXT("VT_BOOK_RENDERED %d"),Spreads.Num());
   FPlatformMisc::RequestExit(false);
  }
  Frame++;return true;
 }
#endif
 int W,H;PC.GetViewportSize(W,H);
 const FAthanorFrame Frame(W,H);
 float X=0,Y=0;
 const bool HasPointer=Frame.Scale>0&&PC.GetMousePosition(X,Y);
 Mouse=HasPointer?(FVector2f(X,Y)-Frame.Origin)/Frame.Scale:FVector2f(-1,-1);
 // Bookmarks use the viewport origin, even when the book canvas is letterboxed.
 const FVector2f NoteMouse=HasPointer?FVector2f(X,Y)/Frame.Scale:FVector2f(-1,-1);
 auto Press=[&](FKey Key){return PC.Pressed(Key)||PC.WasInputKeyJustPressed(Key);};
 const bool Click=Press(EKeys::LeftMouseButton);
 if(ReleaseGuard){ReleaseGuard=PC.IsInputKeyDown(EKeys::LeftMouseButton);return true;}
 ShowNote=false;
 if(!Open){
  const double Now=FPlatformTime::Seconds();
  if(Now>=CheckAt){CheckAt=Now+.15;Collect(Session);}
  const bool Bookmarks=AllowBookmarks(Session);
  if(Bookmarks&&UpdateRow())VTPlay(&PC,EVTSound::Finding);
  if(Bookmarks&&Click&&CanOpen(Eye)){
   if(Notes.Num()>Capacity&&FBookmarkLayout::Pager(NoteMouse)){
    FirstNote+=Capacity;
    if(!Notes.IsValidIndex(FirstNote))FirstNote=0;
    Eye.CancelPointer();ReleaseGuard=true;
    if(UpdateRow())VTPlay(&PC,EVTSound::Finding);
    else VTPlay(&PC,EVTSound::Click);
    return true;
   }
   for(int32 Slot=0;Slot<Capacity&&Notes.IsValidIndex(FirstNote+Slot);++Slot){
    const FBookmarkLayout Layout(Slot);
    const auto Local=Layout.Local(NoteMouse);
    if(!Layout.Inside(Local))continue;
    Eye.CancelPointer();
    ResolveNote(Session,!Layout.Close(Local),FirstNote+Slot);
    VTPlay(&PC,Open?EVTSound::Page:EVTSound::Click);
    return true;
   }
  }
  OverSpine=Bookmarks&&Eye.AtTable()&&CanOpen(Eye)&&FVTBookSpine::Hit(Mouse,Eye.InTreatment());
  if(!(Press(EKeys::N)||(OverSpine&&Click))||(!Click&&PC.IsInputKeyDown(EKeys::LeftMouseButton)))return false;
  return OpenBook(PC,Eye,Session);
 }
 int Action=MAX_int32;
 if(Press(EKeys::N))Action=CloseBook;
 else if(Press(EKeys::Escape)||Press(EKeys::BackSpace))Action=BackToPage;
 else if(Press(EKeys::Home))Action=0;
 else if(Press(EKeys::Left))Action=PreviousPage;
 else if(Press(EKeys::Right))Action=NextPage;
 else if(Click)for(const auto& Hit:Hits)if(Hit.Rect.IsInside(Mouse)){Action=Hit.Action;break;}
 if(Action!=MAX_int32){Activate(Action);VTPlay(&PC,EVTSound::Page);}
 return true;
}
void UVTWorkshopRoot::LoadJournal(){
 auto Load=[this](FString Key){
  const FString Name=TEXT("T_VT_Book_")+Key;
  const FString Asset=TEXT("/Game/VT/UI/Book/")+Name+TEXT(".")+Name;
  auto* Tex=LoadObject<UTexture2D>(nullptr,*Asset);
  if(!Tex){UE_LOG(LogTemp,Error,TEXT("Missing book asset %s"),*Asset);return;}
  auto& Brush=JournalArt.Add(FName(*Key));Brush.DrawAs=ESlateBrushDrawType::Image;Brush.SetResourceObject(Tex);
 };
 for(auto Key:{TEXT("Bookmark"),TEXT("Frame"),TEXT("Contents"),TEXT("Rule"),TEXT("Biruta"),TEXT("Kaspar"),TEXT("Lloys"),TEXT("Miklash"),TEXT("Ruta"),TEXT("Tomas"),TEXT("Vaclav")})Load(Key);
 for(const auto& R:VTReagentRows)Load(R.Key);
 for(int I=0;I<11;I++){
  Load(FString::Printf(TEXT("w%d"),I));
  if(I<7)Load(FString::Printf(TEXT("v%d"),I));
  if(I<6){Load(FString::Printf(TEXT("Active%d"),I));Load(Chapters[I].Art);}
 }
}
int32 UVTWorkshopRoot::PaintJournal(const FGeometry& G,FSlateWindowElementList& List,int32 L,UVTRunSession& Session)const{
 const auto& J=Journal;
 if(!J.Open&&(!AllowBookmarks(Session)||(!J.OverSpine&&!J.ShowNote)))return L;
 const auto Ext=G.GetLocalSize();
 const FAthanorFrame F(Ext.X,Ext.Y);
 FVector2f Origin=F.Origin;
 auto Geo=[&](float X,float Y,float W,float H){
  return G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(F.Scale,Origin+FVector2f(X,Y)*F.Scale));
 };
 auto Box=[&](float X,float Y,float W,float H,FLinearColor Color){
  FSlateDrawElement::MakeBox(List,++L,Geo(X,Y,W,H),FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Color);
 };
 auto Pic=[&](const FString& Name,float X,float Y,float W,float H){
  if(const auto* B=JournalArt.Find(FName(*Name)))FSlateDrawElement::MakeBox(List,++L,Geo(X,Y,W,H),B,ESlateDrawEffect::None,FLinearColor::White);
 };
 auto Hit=[&](float X,float Y,float W,float H,int Action){
  FBox2f Rect({X,Y},{X+W,Y+H});J.Hits.Add({Rect,Action});return Rect.IsInside(J.Mouse);
 };
 static const auto Heading=MakeShared<FCompositeFont>(NAME_None,FPaths::ProjectContentDir()/TEXT("VT/UI/Fonts/FF_VT_CormorantGaramond_SemiBold.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
 static const auto Body=MakeShared<FCompositeFont>(NAME_None,FPaths::ProjectContentDir()/TEXT("VT/UI/Fonts/FF_VT_PTSerif_Regular.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
 const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
 auto Font=[](int Size,bool Head){return FSlateFontInfo(Head?Heading:Body,Size*.75f);};
 const auto Ink=FLinearColor::FromSRGBColor(FColor(51,32,26)),Red=FLinearColor::FromSRGBColor(FColor(93,31,21)),
  Copper=FLinearColor::FromSRGBColor(FColor(126,60,32)),Hot=FLinearColor::FromSRGBColor(FColor(168,46,22));
 auto Text=[&](const FString& T,float X,float Mid,int Size,FLinearColor Color,bool Head=false,bool Center=true){
  const auto Face=Font(Size,Head);
  const auto D=Measure->Measure(T,Face);
  FSlateDrawElement::MakeText(List,++L,Geo(X-(Center?D.X*.5f:0),Mid-D.Y*.5f,D.X+3,D.Y+2),T,Face,ESlateDrawEffect::None,Color);
 };
 if(!J.Open){
  if(J.ShowNote&&!J.Notes.IsEmpty()){
   TGuardValue<FVector2f> Anchor(Origin,FVector2f::ZeroVector);
   const FVector2f NoteMouse=J.Mouse+F.Origin/F.Scale;
   if(J.Notes.Num()>J.Capacity){
    Box(1440,16,140,58,FLinearColor(.07f,.018f,.006f,.97f));
    Text(FString::Printf(TEXT("%d / %d  →"),1+J.FirstNote/J.Capacity,FMath::DivideAndRoundUp(J.Notes.Num(),J.Capacity)),1510,45,24,FBookmarkLayout::Pager(NoteMouse)?Hot:Copper);
   }
   for(int32 Slot=0;Slot<J.Capacity&&J.Notes.IsValidIndex(J.FirstNote+Slot);++Slot){
   const auto& Note=J.Notes[J.FirstNote+Slot];
   const FBookmarkLayout Layout(Slot);
   const float NoteX=Layout.X,NoteY=Layout.Y,NoteScale=Layout.Scale;
   const auto P=Layout.Local(NoteMouse);
   const bool Close=Layout.Close(P);
   const bool Hover=Layout.Inside(P)&&!Close;
   auto Tile=[&](float X,float Y,float W,float H,float SourceY,float Height,float Light=1.f){
    auto* B=JournalArt.Find(TEXT("Bookmark"));if(!B)return;
    FSlateBrush Part=*B;
    Part.SetUVRegion(FBox2f({X/1024,SourceY/1536},{(X+W)/1024,(SourceY+Height)/1536}));
    FSlateDrawElement::MakeBox(List,++L,Geo(NoteX+(X-120)*NoteScale,NoteY+(Y-60)*NoteScale,W*NoteScale,H*NoteScale),
     &Part,ESlateDrawEffect::None,FLinearColor(Light,Light,Light));
   };
   // Keep the original stitches and edges. The unprinted leather strip below
   // the button supplies the variable caption, without a texture per event.
   Tile(110,45,810,81,45,81);
   Tile(110,125,810,151,1106,122);
   if(auto* B=JournalArt.Find(TEXT("Bookmark"))){
    FSlateBrush Medal=*B;
    Medal.SetUVRegion(FBox2f({345.f/1024,195.f/1536},{680.f/1024,525.f/1536}));
    FSlateDrawElement::MakeBox(List,++L,Geo(NoteX+316*NoteScale,NoteY+65*NoteScale,152*NoteScale,150*NoteScale),
     &Medal,ESlateDrawEffect::None,FLinearColor::White);
   }
   Tile(110,275,810,586,525,586);
   Tile(110,860,810,86,1230,285);
   Tile(749,130,113,115,130,115,Close?1.65f:1.f);
   Tile(185,757-Layout.Cut,655,126,1114,126);
   if(Hover)Tile(190,914-Layout.Cut,644,189,914,189,1.42f);
   auto Caption=[&](const FString& T,float Y,int Size){
    while(Size>13&&Measure->Measure(T,Font(Size,false)).X>655*NoteScale)--Size;
    float X=NoteX+392*NoteScale;
    Text(T,X+1,Y+1,Size,FLinearColor(.025f,.006f,.002f));
    Text(T,X,Y,Size,FLinearColor(1.f,.78f,.43f));
   };
   float Mid=NoteY+(758-Layout.Cut)*NoteScale;
   Caption(Note.Title,Mid-(Note.Detail.IsEmpty()?0:11),Note.Detail.IsEmpty()?23:21);
   if(!Note.Detail.IsEmpty())Caption(Note.Detail,Mid+12,17);
   }
  }
  if(!J.OverSpine)return L;
  const float HintX=Session.Visits().InTreatment()?168.f:1400.f;
  Box(HintX,540,352,64,FLinearColor(.025f,.012f,.008f,.95f));
  Text(TEXT("Алхимическая книга · N"),HintX+176,572,26,FLinearColor(1,.73f,.37f));return L;
 }
 J.Hits.Reset();
 Box(-Ext.X/F.Scale,-Ext.Y/F.Scale,3*Ext.X/F.Scale,3*Ext.Y/F.Scale,FLinearColor(.004f,.002f,.002f,.84f));
 Pic(TEXT("Frame"),0,0,1920,1080);
 auto S=J.Spreads[J.Page];
 if(S.Chapter>=0)Pic(FString::Printf(TEXT("Active%d"),S.Chapter),1696,180+116*S.Chapter,164,108);
 Hit(150,195,84,235,0);Hit(1769,68,74,72,CloseBook);
 for(int I=0;I<6;I++)Hit(1698,195+116*I,112+(I==S.Chapter?19:0),78,J.Starts[I]);
 if(!J.Page){
  Pic(TEXT("Contents"),320,100,1280,738);
  for(int I=0;I<6;I++){
   float X=350+672*(I/3),Y=254+207*(I%3);
   if(Hit(X,Y,548,207,J.Starts[I]))Box(X,Y,548,207,FLinearColor(.3f,.09f,.02f,.08f));
  }
 }
 auto Wrap=[&](const FString& T,int Size,bool Head,float Width){
  TArray<FString> Rows,Words;
  T.ParseIntoArrayWS(Words);
  FString Line;
  auto Face=Font(Size,Head);
  for(auto& Word:Words){
   auto Joined=Line.IsEmpty()?Word:Line+TEXT(" ")+Word;
   if(!Line.IsEmpty()&&Measure->Measure(Joined,Face).X>Width){Rows.Add(Line);Line=Word;}
   else Line=MoveTemp(Joined);
  }
  if(!Line.IsEmpty())Rows.Add(Line);
  return Rows;
 };
 for(int Side=0;Side<2;Side++){
  float X=350+672*Side,M=X+274,Y=111;
  Text(FString::FromInt(2*J.Page+Side+1),M,871,22,Copper);
  int Next=J.Page+(Side?1:-1);
  if(J.Spreads.IsValidIndex(Next)){
   float AX=Side?X+506:X+42;
   bool Hover=Hit(AX-42,841,84,60,Side?NextPage:PreviousPage);
   const float D=Side?1.f:-1.f;
   const TArray<FVector2f> Points={{24-20*D,10},{24+20*D,10},{24+13*D,3},{24+20*D,10},{24+13*D,17}};
   FSlateDrawElement::MakeLines(List,++L,Geo(AX-24,861,48,20),Points,ESlateDrawEffect::None,Hover?Hot:Copper,true,2.4f);
  }
  if(!J.Page)continue;
  auto Art=[&](const FString& Id){Pic(Id,M-96,Y,192,192);Y+=191;};
  auto Rule=[&](){Pic(TEXT("Rule"),X,Y-10,548,56);Y+=36;};
  auto Title=[&](const FString& T){
   for(auto& Line:Wrap(T,39,true,548)){Text(Line,M,Y+20,39,Red,true);Y+=41;}
  };
  auto Label=[&](const FString& T){Text(T,M,Y+17,21,Copper);Y+=34;};
  auto Paragraphs=[&](const FString& T,bool Center,float Bottom){
   TArray<FString> Blocks;
   T.ParseIntoArrayLines(Blocks,true);
   TArray<FString> Lines;
   int Size=26;float Step=0;
   for(;Size>=23;Size--){
    Lines.Reset();
    for(auto& B:Blocks){if(!Lines.IsEmpty())Lines.Add(FString());Lines.Append(Wrap(B,Size,false,546));}
    Step=Size*1.23f;
    if(Y+Step*(Lines.Num()-Blocks.Num()+1)+8*(Blocks.Num()-1)<=Bottom||Size==23)break;
   }
   if(Lines.IsEmpty())return;
   const int N=Lines.Num()-Blocks.Num()+1;
   Step=FMath::Min(Step,(Bottom-Y-8*(Blocks.Num()-1))/N);
   ensureMsgf(Step>=Size*1.02f,TEXT("Book page %d needs more space"),2*J.Page+Side+1);
   for(auto& Line:Lines){
    if(Line.IsEmpty()){Y+=8;continue;}
    Text(Line,Center?M:X,Y+Step*.5f,Size,Ink,false,Center);Y+=Step;
   }
  };
  const int C=S.Chapter;
  const auto& Group=J.Entries[C];
  auto Index=[&](const TArray<FVTJournalEntry>& Items,bool Filtered){
   int Number=0;
   for(auto& E:Items){
    if(Filtered&&!ContainsKey(E.Art,J.Filter))continue;
    const float H=Items.Num()>11?44:54;
    bool Hover=Hit(X,Y,548,H,J.Jump.FindRef(E.Id));
    if(Hover)Box(X,Y,548,H,FLinearColor(.3f,.09f,.02f,.08f));
    Box(X,Y,548,1,Copper.CopyWithNewOpacity(.35f));
    Text(Numerals[Number++],X+21,Y+H*.5f,21,Copper);
    FString Name=E.Title;
    if(C==1)Name+=TEXT(" · День ")+FString(Numerals[E.Id.Right(1)[0]-'1']);
    if(C==2&&!Filtered)Name+=TEXT(" · ")+E.Art;
    auto Rows=Wrap(Name,23,false,484);
    float Mid=Y+H*.5f-12*(Rows.Num()-1);
    for(auto& Row:Rows){Text(Row,X+50,Mid,23,Hover?Hot:Ink,false,false);Mid+=24;}
    Y+=H;
   }
   if(!Number)Paragraphs(TEXT("Здесь пока нет записей."),true,817);
  };
  if(S.First<0){
   if(!Side){Label(TEXT("РАЗДЕЛ ")+FString(Numerals[C]));Title(Chapters[C].Title);Rule();Index(Group,false);}
   else{Art(Chapters[C].Art);Title(Chapters[C].Title);Rule();Paragraphs(Chapters[C].Intro,true,817);}
   continue;
  }
  const int I=S.First+(C==1?0:Side);
  if(!J.Filter.IsEmpty()&&(!Group.IsValidIndex(I)||Group[I].Art!=J.Filter)){
   Title(TEXT("Сочетания"));Rule();Index(J.Entries[3],true);
   Text(TEXT("К веществам"),M,Y+36,25,Hit(X,Y+8,548,56,BackToPage)?Hot:Copper);continue;
  }
  if(!Group.IsValidIndex(I)){Pic(TEXT("Rule"),X,426,548,56);continue;}
  auto& E=Group[I];
  J.ViewedEntry(E.Id);
  auto& First=E.Parts[0];
  if(C==1&&Side){
   const bool Guest=E.Art==TEXT("Lloys")||E.Art==TEXT("Ruta");
   Title(Guest?FString(TEXT("Записи о встрече")):TEXT("Осмотр · День ")+FString(Numerals[E.Id.Right(1)[0]-'1']));Rule();
  }else{
   if(C!=3)Art(E.Art);
   else{
    TArray<FString> Keys;E.Art.ParseIntoArray(Keys,TEXT("+"));
    for(int K=0;K<Keys.Num();K++){
     float MX=M+132*(K-(Keys.Num()-1)*.5f);
     Pic(Keys[K],MX-60,Y+6,120,120);
     if(K)Text(TEXT("+"),MX-66,Y+68,25,Ink);
     Text(Keys[K],MX,Y+143,23,Hit(MX-58,Y,116,164,J.Jump.FindRef(TEXT("Reagent.")+Keys[K]))?Hot:Copper);
    }
    Y+=191;
   }
   if(C==5)Text(E.Label.ToUpper(),X+85,201,21,Copper);
   Title(C==2?E.Title+TEXT("  ")+E.Art:E.Title);
  }
  if(C==1){
   TArray<FString> Notes;
   if(!Side){Label(E.Label);Rule();}
   for(auto& P:E.Parts){
    FString Id=P.Id;
    bool Exam=Id.EndsWith(TEXT(".Symptom"))||Id.EndsWith(TEXT(".Body"))||Id.EndsWith(TEXT(".Spirit"))||Id.EndsWith(TEXT(".Perception"));
    if(E.Art==TEXT("Lloys")||E.Art==TEXT("Ruta"))Exam=!Id.EndsWith(TEXT(".Meeting"));
    if(Exam!=bool(Side))continue;
    Session.MarkBookRead(Id);
    if(Id.EndsWith(TEXT(".Meeting")))continue;
    FString T=FString(P.Text).Replace(TEXT("*"),TEXT(""));
    if(Id.EndsWith(TEXT(".Cured")))T=TEXT("Исцеление · «")+T+TEXT("»");
    if(Id.EndsWith(TEXT(".Other")))T=TEXT("Без исцеления · «")+T+TEXT("»");
    if(Id.EndsWith(TEXT(".Body")))T=TEXT("Тело. ")+T;
    if(Id.EndsWith(TEXT(".Spirit")))T=TEXT("Дух. ")+T;
    if(Id.EndsWith(TEXT(".Perception")))T=TEXT("Восприятие. ")+T;
    Notes.Add(T);
   }
   if(Notes.IsEmpty())Notes.Add(Side?TEXT("Наблюдений пока нет."):TEXT("Встреча началась."));
   Paragraphs(FString::Join(Notes,TEXT("\n")),!Side,817);continue;
  }
  for(const auto& P:E.Parts)Session.MarkBookRead(P.Id);
  if(C==2){
   Paragraphs(First.Text,true,795);Rule();Label(TEXT("СВОЙСТВА"));
   bool Found=J.Entries[3].ContainsByPredicate([&](auto& A){return ContainsKey(A.Art,E.Art);});
   Paragraphs(E.Parts.Num()>1?TEXT("·  ")+FString(E.Parts[1].Text).Replace(TEXT("\n"),TEXT("\n·  ")):FString(TEXT("Пока не изучены.")),E.Parts.Num()==1,Found?766:817);
   if(Found)Text(TEXT("Найти в сочетаниях"),M,798,25,Hit(X,770,548,56,FindMix-I)?Hot:Copper);
  }else if(C==3){
   Rule();
   const auto* Example=Session.BookExample(First.Id);
#if WITH_EDITOR
   if(!Example&&GetWorld()->GetMapName()==TEXT("Entry")&&FParse::Param(FCommandLine::Get(),TEXT("VTPreviewBook"))){
    extern const FVTExperimentRecord* VTJournalPreviewRecord(const FString&);
    Example=VTJournalPreviewRecord(First.Id);
   }
#endif
   if(Example){
    Label(Example->Mixture.Heat==3?TEXT("СИЛЬНЫЙ ОГОНЬ"):TEXT("СРЕДНИЙ ОГОНЬ"));
    FString Area;
    for(const auto& P:VTParameters())if(P.Id==Example->SourceParameterId)
     Area=P.Area==EVTDomain::Body?TEXT("Тело"):P.Area==EVTDomain::Spirit?TEXT("Дух"):TEXT("Восприятие");
    FString Target=Example->TargetLabel().Replace(TEXT(" → "),TEXT(" — "));
    if(Example->bRestoredOwn)Target=TEXT("Внутренние ощущения · возврат владельцу");
    if(Example->ConditionId==TEXT("B1"))Target+=TEXT(" · стопы");
    if(Example->ConditionId==TEXT("K2"))Target+=TEXT(" · лёгкие");
    if(Example->ConditionId==TEXT("M3T"))Target+=TEXT(" · лицо");
    if(Example->ConditionId==TEXT("T3T"))Target+=TEXT(" · сердце");
    FString Name;
    for(auto& V:J.Entries[1])if(Example->ConditionId.ToString().StartsWith(V.Id.Right(2)))Name=V.Title;
    Paragraphs(First.Text,false,669);Rule();
    Paragraphs(Name+TEXT(" · ")+Example->OutcomeLabel()+TEXT("\n")+Area+TEXT(" · ")+Target,true,817);
   }
  }else{Rule();Paragraphs(First.Text,C==0,817);}
 }
 return L;
}
