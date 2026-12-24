#include "LavkaView.h"
#include "VTSound.h"
#include "UnrealClient.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

namespace {
struct FChapter {const TCHAR *Id,*Title,*Intro,*Art;};
constexpr FChapter Chapters[]={
#include "VTJournalChapters.inl"
};
constexpr const TCHAR* Numerals[]={TEXT("I"),TEXT("II"),TEXT("III"),TEXT("IV"),TEXT("V"),TEXT("VI"),TEXT("VII"),TEXT("VIII"),TEXT("IX"),TEXT("X"),TEXT("XI"),TEXT("XII"),TEXT("XIII")};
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
bool FVTJournal::Tick(AVTWorkshopController& PC,ALavkaEye& Eye,UVTRunSession& Session){
#if WITH_EDITOR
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
 Mouse=Frame.Scale>0&&PC.GetMousePosition(X,Y)?(FVector2f(X,Y)-Frame.Origin)/Frame.Scale:FVector2f(-1,-1);
 auto Press=[&](FKey Key){return PC.Pressed(Key)||PC.WasInputKeyJustPressed(Key);};
 const bool Click=Press(EKeys::LeftMouseButton);
 if(ReleaseGuard){ReleaseGuard=PC.IsInputKeyDown(EKeys::LeftMouseButton);return true;}
 ShowNote=false;
 if(!Open){
  const double Now=FPlatformTime::Seconds();
  if(Now>=CheckAt){
   CheckAt=Now+.25;
   for(const auto& P:VTBuildBookView(Session)){
    FString Id=P.Id;
    if(Known.Contains(Id))continue;
    Known.Add(Id);
    if(Id.StartsWith(TEXT("Lesson."))||Id.EndsWith(TEXT(".GeneralInfo"))||Session.IsBookRead(Id))continue;
    if(!Notes.ContainsByPredicate([&](const FNote& Note){return Note.Entry==P.Entry;}))
     Notes.Add({P.Entry,P.Title,Id});
   }
  }
  while(!Notes.IsEmpty()&&Session.IsBookRead(Notes[0].Part)){Notes.RemoveAt(0);Remaining=5;}
  ShowNote=!Notes.IsEmpty()&&CanOpen(Eye)&&!Eye.InDialogue();
  const bool NoteClick=ShowNote&&Click&&FBox2f({24,165},{474,265}).IsInside(Mouse);
  if(ShowNote){
   Remaining-=FMath::Clamp(Now-LastTick,0.,.1);
   if(Remaining<=0||(NoteClick&&Mouse.X>422)){
    Notes.RemoveAt(0);Remaining=5;ShowNote=false;
    if(NoteClick){ReleaseGuard=true;return true;}
   }else if(NoteClick){
    Build(VTBuildBookView(Session));Page=Jump.FindRef(Notes[0].Entry);Open=true;ShowNote=false;
    VTPlay(&PC,EVTSound::Page);return true;
   }
  }
  LastTick=Now;
  OverSpine=Eye.InAthanor()&&CanOpen(Eye)&&Mouse.X>=1751&&Mouse.X<1920&&Mouse.Y>=333&&Mouse.Y<=918;
  if(!(Press(EKeys::N)||(OverSpine&&Click))||!CanOpen(Eye)||(!Click&&PC.IsInputKeyDown(EKeys::LeftMouseButton)))return false;
  Eye.CancelPointer();OverSpine=false;Build(VTBuildBookView(Session));Open=true;VTPlay(&PC,EVTSound::Page);
  return true;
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
 for(auto Key:{TEXT("Frame"),TEXT("Contents"),TEXT("Rule"),TEXT("Biruta"),TEXT("Kaspar"),TEXT("Lloys"),TEXT("Miklash"),TEXT("Ruta"),TEXT("Tomas"),TEXT("Vaclav")})Load(Key);
 for(const auto& R:VTReagentRows)Load(R.Key);
 for(int I=0;I<11;I++){
  Load(FString::Printf(TEXT("w%d"),I));
  if(I<7)Load(FString::Printf(TEXT("v%d"),I));
  if(I<6){Load(FString::Printf(TEXT("Active%d"),I));Load(Chapters[I].Art);}
 }
}
int32 UVTWorkshopRoot::PaintJournal(const FGeometry& G,FSlateWindowElementList& List,int32 L,UVTRunSession& Session)const{
 const auto& J=Journal;
 if(!J.Open&&!J.OverSpine&&!J.ShowNote)return L;
 const auto Ext=G.GetLocalSize();
 const FAthanorFrame F(Ext.X,Ext.Y);
 auto Geo=[&](float X,float Y,float W,float H){
  return G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(F.Scale,F.Origin+FVector2f(X,Y)*F.Scale));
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
   Box(24,165,450,100,Copper);
   Box(26,167,446,96,FLinearColor(.025f,.012f,.008f,.98f));
   FString Name=J.Notes[0].Title;
   while(Name.Len()>1&&Measure->Measure(Name,Font(24,false)).X>355)Name.LeftChopInline(1);
   if(Name!=J.Notes[0].Title)Name+=TEXT("…");
   Text(Name,46,195,24,FLinearColor(1,.83f,.63f),false,false);
   Text(TEXT("Открыть в книге"),46,234,23,FLinearColor(1,.59f,.24f),false,false);
   Text(TEXT("×"),446,195,28,FLinearColor(1,.83f,.63f));
  }
  if(!J.OverSpine)return L;
  Box(1400,540,352,64,FLinearColor(.025f,.012f,.008f,.95f));
  Text(TEXT("Алхимическая книга · N"),1576,572,26,FLinearColor(1,.73f,.37f));return L;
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
