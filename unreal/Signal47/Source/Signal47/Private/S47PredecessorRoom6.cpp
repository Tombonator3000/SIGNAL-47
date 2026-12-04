// ROOM6-FREEFORM-20261122 (A9, Tom 22 November: «Rommet åpnes etter uke 3. Det er Reyes' rom med sporene hans, og du åpner det med en
// nøkkel fra Caliche»). Room 6 at the Sierra Motor Court in Freeform: FS47Predecessor.h has the rule, S47PredecessorText.cpp the words.
//
// Why the shop man on Main has the key (of the three hooks in town): he is the one of them the town code already has as a person in
// Freeform, with his own talk about Reyes (S47PredecessorText::People, "Reyes ... Bought nothing. Looked at everything."), his counter
// by day (FS47TownUse::OpenSouvenir: 10 to 17, also while he is away, the register minded) and his stoop at lunch (FS47Caliche), and he
// sells the postcards of the dishes the station's post can carry (FS47Mail). The diner has no lost-and-found in code (it would be a new
// thing), and the motel's key board is not in Caliche (the court is its own place, 650 m down the highway): it stays where the key
// came from, its empty hook now the hook for 6.
//
// The door is the motel's own (the hinged leaf world.motel.objs.room6DoorLeaf, its proxy, US47World::GoRoom6 and LeaveRoom6); the room
// is the web's (US47Room6: its set, its lamp, its proxies), with Story's N. Vega and her field radio put away and Reyes's things in
// their place: the three papers on the table moved up onto the wall over the bed and drawn as Reyes's cards, the framed snapshot drawn
// as Reyes's, and a thermos made of the engine's own cylinders. What they say is read as papers of the trail (ReadDoc: Mark, one field
// record each through FS47FreeformSession::RecordEvidence). Nothing in the room says how Reyes went: no body, no struggle, no light.
#include "S47Predecessor.h"
#include "S47TextFix.h"
#include "S47Audio.h"
#include "S47Canvas.h"
#include "S47Freeform.h"
#include "S47FreeformCases.h"
#include "S47Hide.h"
#include "S47Inter.h"
#include "S47Kit.h"
#include "S47Mail.h"
#include "S47Main.h"
#include "S47Motel.h"
#include "S47MotelNight.h"
#include "S47MotelV2.h"
#include "S47PredecessorText.h"
#include "S47Room6.h"
#include "S47Story.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/PointLightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "S47Figures.h"
#include "TextureResource.h"

namespace S47Room6Reyes
{
 constexpr int32 DefaultOn=1;
}

static TAutoConsoleVariable<int32> CVarMotelRoom6(TEXT("s47.motel.Room6"),S47Room6Reyes::DefaultOn,
 TEXT("ROOM6-FREEFORM-20261122 (A9): 1 (default) the morning after night 21 the shop man on Main has Reyes's key to room 6 at the Sierra Motor Court ")
 TEXT("(his postcard by post, his counter, his stoop); it opens the room by its own door, where Reyes's traces are read and kept as field records, ")
 TEXT("with a place to hide under the table and the bathroom window out the back. 0: as before (room 6 shut in Freeform, its window lit from the road)."),ECVF_Default);

bool FS47Predecessor::Room6On(){return CVarMotelRoom6.GetValueOnAnyThread()!=0;}
static TAutoConsoleVariable<int32> CVarMotelRoom6Wall(TEXT("s47.motel.Room6Wall"),1,
 TEXT("N-55: 1 (default) night 22 after 23:00, once the cards on room 6's wall are read and the paper shut, a shadow passes outside (the neon dims along a sweep, the television's snow jumps), ")
 TEXT("and a player who stays on over 60 s hears the door handle tried once. 0: nothing, as before."),ECVF_Default);
bool FS47Predecessor::Room6WallOn(){return CVarMotelRoom6Wall.GetValueOnAnyThread()!=0;}

namespace S47Room6Reyes
{
 // What is kept in Seen (FS47Predecessor's save), as FStrings once so that a look every frame makes nothing.
 const FString& KeyId(){static const FString S(TEXT("r6_key"));return S;}
 const FString& OpenId(){static const FString S(TEXT("r6_open"));return S;}
 const FString& CardSentId(){static const FString S(TEXT("r6_card_sent"));return S;}
 const FString& TalkId(){static const FString S(TEXT("talk_souvenir_man_key"));return S;}
 const FString& RoomArea(){static const FString S(TEXT("room6"));return S;}

 // The court's back road behind room 6, SARO's x and z (S47MotelV2RouteTest's route 6: x -53.2 from z 670.55 to 705.6, room 6 at
 // z 705), the walker facing south along it toward the office's end (its yaw: forward is (-sin, -cos)).
 constexpr double BackX=-53.2,BackZ=705.,BackYaw=0.;
 // The papers on Story's table that become Reyes's cards on the wall, in the order they go up (left to right over the bed).
 const TCHAR* const Cards[]={TEXT("fieldCard"),TEXT("letter"),TEXT("correction")};
 // Story's chapter four in the room: N. Vega in her chair (her head is under her) and her husband's field radio. Not Reyes's.
 const TCHAR* const NotReyes[]={TEXT("nora"),TEXT("walkie")};

 // Reyes's traces in the room: its proxy, the paper read there, what the prompt calls it, and what a closer look sees before reading.
 struct FTrace{const TCHAR* Id;const TCHAR* Proxy;const TCHAR* Doc;const TCHAR* Thing;const TCHAR* Look;};
 const FTrace Traces[]={
  {TEXT("r6ff:bed"),TEXT("bed"),TEXT("r6_bed"),TEXT("The bed"),TEXT("Slept in and left, the spread thrown back.")},
  {TEXT("r6ff:wall0"),TEXT("fieldCard"),TEXT("r6_wall"),TEXT("Cards on the wall"),TEXT("Index cards taped to the wallpaper over the bed, in pencil.")},
  {TEXT("r6ff:wall1"),TEXT("letter"),TEXT("r6_wall"),TEXT("Cards on the wall"),TEXT("Index cards taped to the wallpaper over the bed, in pencil.")},
  {TEXT("r6ff:tally"),TEXT("correction"),TEXT("r6_tally"),TEXT("A card of pencil marks"),TEXT("A card of pencil strokes, in fives.")},
  {TEXT("r6ff:photo"),TEXT("photo"),TEXT("r6_photo"),TEXT("A snapshot on the dresser"),TEXT("A drugstore snapshot in a dime-store frame, turned toward the window.")},
 };
 const TCHAR* const ThermosDoc=TEXT("r6_thermos");
 const TCHAR* const ThermosThing=TEXT("A thermos");
 const TCHAR* const ThermosLook=TEXT("A steel thermos by the window, SARO on label tape down its side.");
 // Every paper of the room's (the self-test: each is in S47PredecessorText::Docs).
 const TCHAR* const Docs[]={TEXT("r6_card"),TEXT("r6_bed"),TEXT("r6_wall"),TEXT("r6_tally"),TEXT("r6_thermos"),TEXT("r6_photo")};

 // The rest of what the room says, here so that the self-test reads it all.
 const TCHAR* const KeyRecord=TEXT("Reyes left the key to room 6 at the Sierra Motor Court on the counter of the shop on Main on Saturday, April 12. The shop man kept it in his till until now.");
 const TCHAR* const KeyToast=TEXT("Room 6's key, on a brass tag worn smooth: SIERRA MOTOR COURT, 6. The lit window down the highway is that room.");
 const TCHAR* const CounterIn=TEXT("He has the till open before you ask, and lifts the drawer out. Under it: a key, brass, on a tag worn smooth. SIERRA MOTOR COURT. 6. \"Reyes left it on this counter the Saturday. Three weeks, I said to myself. It's yours more than mine.\"");
 const TCHAR* const CounterGone=TEXT("On the register, where he leaves things to be picked up: a brass key on a worn tag, SIERRA MOTOR COURT. 6, and a slip under it in his pencil: FOR THE ONE AT THE DISHES.");
 const TCHAR* const CounterTake=TEXT("Take the key to room 6");
 const TCHAR* const CardTray=TEXT("A postcard has come from Caliche for the night operator. It is in the OPS tray.");
 const TCHAR* const Unlock=TEXT("Reyes's key turns stiffly. Behind the door, the hiss of a television left on.");
 const TCHAR* const FirstIn=TEXT("Room 6. The bed slept in, cards on the wall, the television on: the light you have seen from the road.");
 // MANUS-20261129 (s47.text.Manus1, third slice): the key's toast, the shop man and the note already say it is the window seen from
 // the road; inside, the room is shown, not explained.
 const TCHAR* const FirstInNew=TEXT("Room 6. The bed slept in, cards on the wall, the television on.");
 const TCHAR* const NoteLine=TEXT("Room 6 at the Sierra was Reyes's. The television in there is on: that is the window I have seen lit from the road.");
 const TCHAR* const OutBack=TEXT("Up over the tub and out through the bathroom window, onto the back of the court.");
 const TCHAR* const DoorLook=TEXT("A brass 6 on the door, and a light behind the curtains.");
 const TCHAR* const DoorLocked=TEXT(" Locked.");
 const TCHAR* const DoorKey=TEXT(" The key from the shop on Main is for this lock.");
 const TCHAR* const BoardWas=TEXT("Brass tags worn smooth by thumbs. One hook is empty.");
 const TCHAR* const BoardSix=TEXT("Brass tags worn smooth by thumbs. One hook is empty, the one for 6.");
 const TCHAR* const BoardHave=TEXT("Brass tags worn smooth by thumbs. One hook is empty, the one for 6: its key is in your pocket, on a tag from this board.");
 const TCHAR* const InDoorLook=TEXT("The door to the walk. The chain hangs loose.");
 const TCHAR* const WindowLook=TEXT("Through the gap in the curtains: the Sierra sign, red and cyan, and far up the road the lights of SARO. The set's light is blue on the curtain: from the road, this is the window.");
 const TCHAR* const TvLook=TEXT("A portable set on the dresser, rabbit ears bent to find Roswell. The plastic round the tube is warm: it has been on a long time.");
 const TCHAR* const WindowLookNew=TEXT("Through the gap in the curtains: the Sierra sign, red and cyan, and far up the road the lights of SARO. The set's light is blue on the curtain.");
 const TCHAR* const TvLookNew=TEXT("A portable set on the dresser, rabbit ears bent to find Roswell. The plastic round the tube is warm.");
 const TCHAR* const LampLook=TEXT("A ceramic lamp with a paper shade gone brown on the side nearest the bulb.");
 const TCHAR* const PhoneLook=TEXT("A beige phone. The cord runs to a wall jack marked OFFICE. In pencil on the wallpaper beside it, a number: the SARO service line.");
 const TCHAR* const BathLook=TEXT("The bathroom. A tap drips. Over the tub the window opens at the bottom, onto the back of the court: a way out that is not the walk.");
 const TCHAR* const BathShut=TEXT("The bathroom. A tap drips. The window over the tub is painted shut.");

 // The bathroom window goes out onto ground that is there: the court's back road (Motel V2's floors).
 bool BackOpen(){return FMath::IsFinite(FS47MotelV2::FloorAt(BackX,BackZ));}

 // ---- Reyes's cards and snapshot, drawn once (FS47Canvas: pencil in Tom's hand font, ballpoint rules) ----
 constexpr int32 CardW=512,CardH=384,SnapW=256,SnapH=320;
 constexpr uint32 Graphite=0x3b3b3e,Ballpoint=0x2c3e74;
 void Stroke(FS47Canvas& G,double X0,double Y0,double X1,double Y1){G.BeginPath();G.MoveTo(X0,Y0);G.LineTo(X1,Y1);G.Stroke();}
 void Pencil(FS47Canvas& G,double SizePx){G.SetFont(TEXT("ReenieBeanie-Regular.ttf"),SizePx);G.SetFill(Graphite,.9);G.TextAlign=FS47Canvas::EAlign::Left;}
 void CardBase(FS47Canvas& G)
 {
  // an index card: cream, faint blue rules, the red rule under the heading, and a strip of tape over its top edge
  G.SetFill(0xe8dfc6);G.FillRect(0,0,CardW,CardH);
  G.LineWidth=2;G.SetStroke(0x9db2c6,.75);
  for(double Y=96;Y<CardH-8;Y+=40)Stroke(G,14,Y,CardW-14,Y);
  G.SetStroke(0xc4705e,.7);Stroke(G,0,62,CardW,62);
  G.SetFill(0xf4efdc,.6);G.FillRect(CardW*.38,0,CardW*.24,24);
 }
 void DrawRise(FS47Canvas& G)
 {
  CardBase(G);
  Pencil(G,46);G.FillText(TEXT("TO THE RISE"),22,50);
  Pencil(G,36);
  G.FillText(TEXT("tower foot, along the vane"),26,132);
  G.FillText(TEXT("old house, back window"),26,172);
  G.FillText(TEXT("shack door, the count"),26,212);
  // three ruled lines that meet in a ring
  const double Cx=420,Cy=300;
  G.SetStroke(Ballpoint,.85);G.LineWidth=3;
  Stroke(G,40,258,Cx-14,Cy-6);Stroke(G,40,300,Cx-16,Cy);Stroke(G,40,342,Cx-14,Cy+6);
  G.SetStroke(Graphite,.9);G.BeginPath();G.Arc(Cx,Cy,15,0,2*UE_DOUBLE_PI);G.Stroke();
  Pencil(G,30);G.FillText(TEXT("rise"),Cx+22,Cy+10);
 }
 void DrawUp(FS47Canvas& G)
 {
  CardBase(G);
  Pencil(G,42);G.FillText(TEXT("FROM SARO, AFTER 2"),22,50);
  Pencil(G,78);G.FillText(TEXT("AZ 026"),36,176);
  Pencil(G,58);G.FillText(TEXT("EL 32"),300,176);
  Pencil(G,36);G.FillText(TEXT("every dish. nobody sent it."),26,252);
  G.FillText(TEXT("goes up, not out. good."),26,332);
  // and an arrow, straight up
  G.SetStroke(Ballpoint,.85);G.LineWidth=3;
  Stroke(G,466,362,466,206);Stroke(G,466,206,452,228);Stroke(G,466,206,480,228);
 }
 void Tally(FS47Canvas& G,double X0,double Y0,double Len,double Gap,int32 Fives,int32 Rest)
 {
  // pencil strokes in fives (four and one through them), and what is left of the last
  for(int32 Bunch=0;Bunch<=Fives;++Bunch)
  {
   const int32 Strokes=Bunch<Fives?4:Rest;
   const double Bx=X0+Bunch*(Gap*4+Gap*2.6);
   for(int32 S=0;S<Strokes;++S){const double Lean=((S*37+Bunch*11)%7-3)*.5;Stroke(G,Bx+S*Gap+Lean,Y0,Bx+S*Gap-Lean+1.5,Y0+Len);}
   if(Bunch<Fives)Stroke(G,Bx-Gap*.5,Y0+Len*.78,Bx+Gap*3.6,Y0+Len*.2);
  }
 }
 void DrawTally(FS47Canvas& G)
 {
  CardBase(G);
  Pencil(G,44);G.FillText(TEXT("NIGHTS"),22,50);
  G.SetStroke(Graphite,.9);G.LineWidth=4;
  // six fives and three: four fives on the first row, two and the three on the second
  Tally(G,34,92,60,17,4,0);
  Tally(G,34,182,60,17,2,3);
  Pencil(G,32);G.FillText(TEXT("SHACK DOOR"),26,322);
  G.SetStroke(Graphite,.8);G.LineWidth=3;
  Tally(G,230,296,34,10,2,3);
 }
 uint32 Mix(uint32 A,uint32 B,double K)
 {
  const double T=FMath::Clamp(K,0.,1.);
  uint32 Out=0;
  for(const int32 Shift:{16,8,0}){const double From=double((A>>Shift)&255u),To=double((B>>Shift)&255u);Out|=uint32(FMath::Clamp(FMath::RoundToInt(From+(To-From)*T),0,255))<<Shift;}
  return Out;
 }
 void DrawSnap(FS47Canvas& G)
 {
  // a drugstore print: its white border, wider at the foot; dusk over the array from the rise, every dish turned the one way
  G.SetFill(0xece6d6);G.FillRect(0,0,SnapW,SnapH);
  const double L=14,T=14,R=SnapW-14,B=SnapH-46,Horizon=T+(B-T)*.66;
  for(int32 Y=int32(T);Y<int32(Horizon);++Y)
  {
   const double K=(Y-T)/(Horizon-T);
   G.SetFill(K<.6?Mix(0x1d2240,0x5d4e6e,K/.6):Mix(0x5d4e6e,0xd98a48,(K-.6)/.4));G.FillRect(L,Y,R-L,1);
  }
  G.SetFill(0x221d19);G.FillRect(L,Horizon,R-L,B-Horizon);
  const double Face=-1.0; // canvas radians: the mouth of every bowl up and to the right
  G.SetStroke(0x161310);G.SetFill(0x161310);G.LineWidth=2;
  for(int32 I=0;I<7;++I)
  {
   const double X=L+22+I*(R-L-44)/6.,Size=I%2?7.5:10.,Foot=Horizon+2-(I%3),Hub=Foot-Size*1.6;
   Stroke(G,X,Foot,X,Hub);
   G.BeginPath();G.Arc(X,Hub,Size,Face+UE_DOUBLE_HALF_PI,Face+UE_DOUBLE_HALF_PI+UE_DOUBLE_PI);G.ClosePath();G.Fill();
   Stroke(G,X,Hub,X+FMath::Cos(Face)*Size*1.1,Hub+FMath::Sin(Face)*Size*1.1);
  }
  // the station's lights, small and warm under them
  G.SetFill(0xffd88a,.9);
  for(int32 I=0;I<5;++I)G.FillRect(L+40+I*33,Horizon+6+(I%2)*3,2,2);
 }
 UTexture2D* MakeTexture(const FS47Canvas& G)
 {
  if(G.W<=0||G.H<=0||G.Px.Num()!=G.W*G.H)return nullptr;
  UTexture2D* Tex=UTexture2D::CreateTransient(G.W,G.H,PF_B8G8R8A8);
  if(!Tex||!Tex->GetPlatformData()||Tex->GetPlatformData()->Mips.Num()==0)return nullptr;
  Tex->SRGB=true;Tex->Filter=TF_Bilinear;
  void* Data=Tex->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
  FMemory::Memcpy(Data,G.Px.GetData(),G.Px.Num()*sizeof(FColor));
  Tex->GetPlatformData()->Mips[0].BulkData.Unlock();
  Tex->UpdateResource();
  return Tex;
 }
 // The thinnest mesh under a thing: the picture plane of a frame or of a card, not its box (SetMap would print on every face).
 FS47Obj Thinnest(const FS47Obj& O)
 {
  FS47Obj Best;double Least=TNumericLimits<double>::Max();
  O.Traverse([&](FS47Obj Each)
  {
   if(Each==O)return;
   const FBox Box=Each.WorldBox();if(!Box.IsValid)return;
   const FVector Extent=Box.GetSize();const double Thin=FMath::Min3(Extent.X,Extent.Y,Extent.Z);
   if(Thin<Least){Least=Thin;Best=Each;}
  });
  return Best?Best:O;
 }
 // A part of the thermos: one of the engine's cylinders (1 m tall, 1 m across, its pivot in the middle) in the web's lit material.
 UStaticMeshComponent* Cylinder(AS47Web* W,USceneComponent* Under,uint32 Colour,float Rough,bool bPick)
 {
  UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
  if(!Mesh||!W||!Under)return nullptr;
  auto* C=NewObject<UStaticMeshComponent>(W);
  C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(Under);C->SetStaticMesh(Mesh);C->SetCastShadow(true);
  if(UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque")))
  {
   auto* Mat=UMaterialInstanceDynamic::Create(Base,W);
   Mat->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Colour));Mat->SetScalarParameterValue(TEXT("Roughness"),Rough);Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);
   C->SetMaterial(0,Mat);
  }
  if(bPick)
  {
   C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);C->SetCollisionResponseToAllChannels(ECR_Ignore);
   C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);
  }
  else C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->RegisterComponent();
  return C;
 }
 // Every word of the room's that is not a paper or a talk (those are in FS47Predecessor::AllText already), for the self-test.
 TArray<FString> Words()
 {
  TArray<FString> Out={KeyRecord,KeyToast,CounterIn,CounterGone,CounterTake,CardTray,Unlock,FirstIn,NoteLine,OutBack,DoorLook,DoorLocked,DoorKey,BoardWas,BoardSix,BoardHave,
   InDoorLook,WindowLook,TvLook,LampLook,PhoneLook,BathLook,BathShut,ThermosThing,ThermosLook,FirstInNew,WindowLookNew,TvLookNew};
  for(const FTrace& T:Traces){Out.Add(T.Thing);Out.Add(T.Look);}
  return Out;
 }
}
namespace R6=S47Room6Reyes;

bool FS47Predecessor::HasRoom6Key() const{return Seen.Contains(R6::KeyId());}
bool FS47Predecessor::Room6Opened() const{return Seen.Contains(R6::OpenId());}
bool FS47Predecessor::Room6Wakes(bool bDev) const{return Room6On()&&bBoundRoom6&&R6::BackOpen()&&(bDev||(HasRoom6Key()&&Room6Opened()));} // FF-FARM-MISSING-TIME-01

FString FS47Predecessor::Room6WindowRecord(const FString& Clock,bool bOpened)
{
 // (the first is the record as it always was: s47.motel.Room6 at 0, or the room not yet opened)
 if(!bOpened)return FString::Printf(TEXT("At %s, from the road, one window of the motel was lit blue-white and flickering, the one at room 6. Nobody came to it."),*Clock);
 return FString::Printf(TEXT("At %s, from the road, one window of the motel was lit blue-white and flickering, the one at room 6: Reyes's room, the television in there on again. Nobody came to it."),*Clock);
}

// ---------- every frame ----------
void FS47Predecessor::StepRoom6(double Dt)
{
 if(!M||!M->Freeform)return;
 if(!Room6On()){WallFigEnd();if(bRoom6Dressed)UndressRoom6();return;}
 auto& F=*M->Freeform;
 BindRoom6();
 // The morning after night 21: his postcard, by post (or into the OPS tray where a game has no post), once, and not to a player who
 // already has the key from him.
 if(Room6KeyDue(true,F.Day(),HasRoom6Key())&&!F.InTutorial()&&!Seen.Contains(R6::CardSentId()))
 {
  Seen.Add(R6::CardSentId());
  const bool bByPost=F.Mail&&F.Mail->Live();
  Send(TEXT("r6_card"));
  if(M->UI&&!bByPost)M->UI->Toast(R6::CardTray,5);
  UE_LOG(LogTemp,Display,TEXT("S47: predecessor: room 6: the shop man's postcard posted, day %d"),F.Day());
  M->RequestAutosave();
 }
 // His stoop's talk handed it over (ShowTalk marks the topic as seen): the same as at his counter.
 if(Seen.Contains(R6::TalkId())&&!HasRoom6Key())GiveRoom6Key();
 // In and out of the room: US47World::GoRoom6, LeaveRoom6 and LeaveRoom6To change the area behind their fades.
 const bool bIn=M->World&&M->World->Area==R6::RoomArea();
 if(bIn!=bInRoom6){bInRoom6=bIn;if(bIn)Room6Entered();else Room6Left();}
 // N-55: the cards read, the paper shut, and the shadow; then the handle
 if(!bIn){WallFigEnd();WallBack=-1;bWallRead=bWallModalWas=false;if(bWallShadowed&&!bWallTried)bWallShadowed=false;return;} // (out of the room: the wait starts over; it is once a visit)
 const bool bModal=M->ModalOpen();
 const double Hour=FMath::Fmod(F.Clock(),86400.)/3600.;
 const int32 Night=F.NightOf(F.Clock()-3600);
 if(WallShadowDue(Room6WallOn(),Night,Hour,bWallRead,bModal,bWallModalWas)&&!bWallShadowed)
 {
  bWallRead=false;bWallShadowed=true;bWallTried=false;WallSince=0;WallBack=-1;
  if(M->Room6)M->Room6->WallSweep(WallSweepS);
  WallFigStart();
  UE_LOG(LogTemp,Display,TEXT("S47: room 6: a shadow over the wall by the door after the cards were read (night %d)"),Night);
 }
 if(bWallModalWas&&!bModal)bWallRead=false; // (every paper shut spends the reading, due or not)
 bWallModalWas=bModal;
 WallFigStep(Dt);
 if(bWallShadowed&&!bWallTried&&!bModal&&!F.Held())WallSince+=Dt;
 if(WallHandleDue(Room6WallOn(),bWallShadowed,bWallTried,bIn,WallSince))
 {
  bWallTried=true;WallBack=1.4;
  FVector At=FVector::ZeroVector;if(M->Room6)if(const FS47Obj Door=M->Room6->Proxy(TEXT("door")))At=Door.WorldPosition();
  FS47MotelNight::PlayHandle(M,At);
  UE_LOG(LogTemp,Display,TEXT("S47: room 6: the door handle tried, %.0f s after the shadow"),WallSince);
 }
 else if(WallBack>0&&(WallBack-=Dt)<=0)
 {
  WallBack=-1;
  FVector At=FVector::ZeroVector;if(M->Room6)if(const FS47Obj Door=M->Room6->Proxy(TEXT("door")))At=Door.WorldPosition();
  FS47MotelNight::PlayHandle(M,At); // (all the way one way, and all the way back)
 }
}

// ---------- N-55: the body outside the window ----------
void FS47Predecessor::WallFigStart()
{
 WallFigEnd();
 US47Room6* Room=M?M->Room6.Get():nullptr;AS47Web* W=M?M->Web.Get():nullptr;
 if(!Room||!W||!M->Player)return;
 const FS47Obj Win=Room->Proxy(TEXT("window")),Door=Room->Proxy(TEXT("door"));
 if(!Win||!Door)return;
 const FVector Wp=Win.WorldPosition(),Inside(M->Player->Pos.X,Wp.Y,M->Player->Pos.Z);
 FVector Out,Lamp;FS47Predecessor::WallFigPath(Wp,Door.WorldPosition(),Inside,WallFrom,WallTo,Out,Lamp);
 WallFrom.Y=WallTo.Y=M->Player->FloorY+.75; // its lowest box at the ground under the window, not centred on the glass
 // a tall person in dark boxes (the town window act's build), too tall for the window: 2.3 m
 WallFig=MakeShared<FS47Group>(W,TEXT("S47Room6WallShadow"));
 UMaterialInstanceDynamic* Black=WallFig->Basic(FLinearColor(.003f,.003f,.004f));
 FS47Node* Body=WallFig->Group(&WallFig->Root());
 const double Sc=2.3/1.26;
 const auto Bx=[&](double Wd,double Ht,double X,double Y,double Roll){WallFig->Box(Body,Wd*Sc,Ht*Sc,.05,Black,FVector(X*Sc,(Y+.3)*Sc,0),FVector(0,0,Roll));};
 Bx(.42,.5,0,-.08,0);Bx(.34,.42,.01,-.5,.02);Bx(.27,.09,-.19,.13,.42);Bx(.27,.09,.19,.12,-.40);Bx(.085,.66,-.29,-.22,.07);Bx(.08,.62,.285,-.25,-.05);Bx(.1,.12,0,.26,.03);Bx(.2,.27,.01,.44,.08);
 WallFig->AddToScene();
 WallFig->Root().Position=WallFrom;WallFig->Root().Rotation=FVector(0,FMath::Atan2(Out.X,Out.Z),0);WallFig->Root().Apply();
 // never seen, only its shadow
 if(USceneComponent* Rc=WallFig->Root().C.Get())
 {
  TArray<USceneComponent*> Cs;Rc->GetChildrenComponents(true,Cs);Cs.Add(Rc);
  for(USceneComponent* C:Cs)if(UPrimitiveComponent* Pc=Cast<UPrimitiveComponent>(C)){Pc->SetCastShadow(true);Pc->bCastHiddenShadow=true;Pc->SetHiddenInGame(true);}
 }
 // the neon's flood is a material, not a light: a lamp out there casts the shadow, lit only for the sweep
 UPointLightComponent* L=NewObject<UPointLightComponent>(W);
 L->SetupAttachment(W->GetRootComponent());L->SetMobility(EComponentMobility::Movable);
 L->SetWorldLocation(S47Three::ToUE(Lamp));L->SetIntensityUnits(ELightUnits::Lumens);L->SetIntensity(4000.f);
 L->SetLightColor(FLinearColor(1.f,.45f,.6f));L->SetAttenuationRadius(900.f);L->SetSourceRadius(6.f);L->SetCastShadows(true);
 L->RegisterComponent();WallLamp=L;WallFigT=0;
}
void FS47Predecessor::WallFigStep(double Dt)
{
 if(WallFigT<0)return;
 if(!Room6WallOn()){WallFigEnd();return;}
 WallFigT+=Dt;
 if(WallFigT>=WallSweepS){WallFigEnd();return;}
 if(WallFig.IsValid()){WallFig->Root().Position=WallFigAt(WallFrom,WallTo,WallFigT/WallSweepS);WallFig->Root().Apply();}
}
void FS47Predecessor::WallFigEnd()
{
 WallFigT=-1;
 if(UPointLightComponent* L=WallLamp.Get())L->DestroyComponent();
 WallLamp.Reset();
 if(WallFig.IsValid()){WallFig->RemoveFromScene();WallFig.Reset();}
}

// ---------- the dressing ----------
void FS47Predecessor::DressRoom6(bool bFull)
{
 US47Room6* Room=M?M->Room6.Get():nullptr;
 if(!Room||!IsValid(M->Web.Get())||!Room6On())return;
 if(Room6Web.Get()!=M->Web.Get()){Room6Web=M->Web.Get();bRoom6Drawn=bRoom6Placed=false;Room6Thermos=FS47Obj();Room6Parts.Reset();}
 for(const TCHAR* K:R6::NotReyes)Room->Obj(K).SetVisible(false);
 bRoom6Dressed=true;
 if(!bFull)return;
 for(const TCHAR* K:R6::Cards)Room->Obj(K).SetVisible(true);
 if(!bRoom6Drawn)DrawRoom6();
 if(!Room6Thermos)BuildRoom6Thermos();
 for(FS47Obj& O:Room6Parts)O.SetVisible(true);
}
void FS47Predecessor::UndressRoom6()
{
 if(bInRoom6&&M&&IsValid(M->Audio))M->Audio->TvHiss({});
 bInRoom6=false;
 if(!bRoom6Dressed||!M||!IsValid(M->Room6)||!IsValid(M->Web.Get()))return;
 bRoom6Dressed=false;
 US47Room6* Room=M->Room6;
 for(const TCHAR* K:R6::NotReyes)Room->Obj(K).SetVisible(true);
 for(const TCHAR* K:R6::Cards)Room->Obj(K).SetVisible(false);
 if(Room6Web.Get()==M->Web.Get())for(FS47Obj& O:Room6Parts)O.SetVisible(false);
}
void FS47Predecessor::DrawRoom6()
{
 US47Room6* Room=M?M->Room6.Get():nullptr;if(!Room)return;
 bRoom6Drawn=true;
 struct FDraw{const TCHAR* Obj;void(*Draw)(FS47Canvas&);int32 W,H;};
 const FDraw Draws[]={{R6::Cards[0],&R6::DrawRise,R6::CardW,R6::CardH},{R6::Cards[1],&R6::DrawUp,R6::CardW,R6::CardH},{R6::Cards[2],&R6::DrawTally,R6::CardW,R6::CardH},{TEXT("photo"),&R6::DrawSnap,R6::SnapW,R6::SnapH}};
 int32 Drawn=0;
 for(const FDraw& D:Draws)
 {
  const FS47Obj On=Room->Obj(D.Obj);if(!On)continue;
  FS47Canvas G(D.W,D.H);D.Draw(G);
  if(UTexture2D* Tex=R6::MakeTexture(G)){R6::Thinnest(On).SetMap(Tex);++Drawn;}
 }
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: room 6: %d of Reyes's cards and the snapshot drawn"),Drawn);
}
void FS47Predecessor::BuildRoom6Thermos()
{
 AS47Web* W=M?M->Web.Get():nullptr;US47Room6* Room=M?M->Room6.Get():nullptr;
 if(!IsValid(W)||!Room||Room6Thermos)return;
 const int32 Group=W->Handle(TEXT("world.room6.group"));const auto* GroupNode=W->Node(Group);
 const FS47Obj Table=Room->Proxy(TEXT("table"));
 if(!GroupNode||!GroupNode->Comp.IsValid()||!Table)return;
 // On the table by the window, where the field card lay (Room6.ts: the table's top at x .7, z 1.45; the card .37 and .32 short of
 // that), in the table's own terms so that it stands on the top whatever the room is turned to.
 const FS47Obj Frame=Table.Parent();const FVector Top=Table.Position()+FVector(-.37,.035,-.32);
 const FVector Foot=Frame?Frame.LocalToWorld(Top):Top;
 if(!FMath::IsFinite(Foot.X)||!FMath::IsFinite(Foot.Y)||!FMath::IsFinite(Foot.Z))return;
 const FS47Obj G=W->ObjAt(Group);
 constexpr double Tall=.27,Across=.09;
 UStaticMeshComponent* Body=R6::Cylinder(W,GroupNode->Comp.Get(),0x8e979a,.35f,true);
 if(!Body)return;
 Room6Thermos=W->ObjAt(W->AdoptNode(Body,Group,TEXT("r6ff:thermos")));
 Room6Thermos.SetScale(FVector(Across,Tall,Across));
 Room6Thermos.SetPosition(G.WorldToLocal(Foot+FVector(0,Tall*.5,0)));
 Room6Parts.Add(Room6Thermos);
 // its band of label tape and its cap, under the body (in its scaled terms: the cylinder runs from -.5 to .5)
 struct FPiece{uint32 Colour;float Rough;FVector Scale,At;};
 const FPiece Pieces[]={{0xd8d4c6,.8f,FVector(1.02,.22,1.02),FVector(0,.18,0)},{0x7a2a20,.6f,FVector(.8,.19,.8),FVector(0,.59,0)}};
 if(const auto* BodyNode=W->Node(Room6Thermos.I))if(USceneComponent* BodyComp=BodyNode->Comp.Get())
 for(const FPiece& P:Pieces)
 {
  if(UStaticMeshComponent* C=R6::Cylinder(W,BodyComp,P.Colour,P.Rough,false))
  {
   FS47Obj O=W->ObjAt(W->AdoptNode(C,Room6Thermos.I,TEXT("r6ff:thermos-part")));
   O.SetScale(P.Scale);O.SetPosition(P.At);Room6Parts.Add(O);
  }
 }
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: room 6: Reyes's thermos on the table (%.2f, %.2f, %.2f)"),Foot.X,Foot.Y,Foot.Z);
 if(bBoundRoom6)BindRoom6Thermos();
}
void FS47Predecessor::PlaceRoom6Cards()
{
 US47Room6* Room=M?M->Room6.Get():nullptr;AS47Web* W=M?M->Web.Get():nullptr;
 if(bRoom6Placed||!Room||!IsValid(W))return;
 const FS47Obj Bed=Room->Proxy(TEXT("bed"));
 if(!Bed)return;
 bRoom6Placed=true;
 // Over the bed, above its headboard: the back wall found by a ray along the room toward it, or where Room6.ts builds it (the bed's
 // footprint, 1.42 m from its middle, ends on it). The room's own terms: x across, y up, z from the back wall (-) to the door (+).
 const FS47Obj Frame=Bed.Parent();
 const auto ToWorld=[&Frame](const FVector& P){return Frame?Frame.LocalToWorld(P):P;};
 const FVector BedAt=Bed.Position();
 constexpr double Eye=1.55;
 const FVector From=ToWorld(FVector(BedAt.X,Eye,BedAt.Z)),To=ToWorld(FVector(BedAt.X,Eye,BedAt.Z-2.6));
 const FVector Along=(To-From).GetSafeNormal();
 FVector Wall=ToWorld(FVector(BedAt.X,Eye,BedAt.Z-1.40)),Normal=-Along;
 bool bFound=false;
 if(UWorld* Wld=W->GetWorld())
 {
  FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47Room6Cards),true);
  if(M->Player)Q.AddIgnoredActor(M->Player.Get());
  for(const TCHAR* K:R6::Cards)for(const FS47Obj& O:{Room->Obj(K),Room->Proxy(K)})
   O.Traverse([&](FS47Obj Each){if(const auto* N=W->Node(Each.I))if(const UPrimitiveComponent* Prim=Cast<UPrimitiveComponent>(N->Comp.Get()))Q.AddIgnoredComponent(Prim);});
  for(const FS47Obj& O:Room6Parts)if(const auto* N=W->Node(O.I))if(const UPrimitiveComponent* Prim=Cast<UPrimitiveComponent>(N->Comp.Get()))Q.AddIgnoredComponent(Prim);
  if(Wld->LineTraceSingleByChannel(Hit,S47Three::ToUE(From),S47Three::ToUE(To),ECC_Visibility,Q))
  {
   const FVector At=S47Three::ToThree(Hit.ImpactPoint);
   const FVector Face=FVector(Hit.ImpactNormal.X,Hit.ImpactNormal.Z,Hit.ImpactNormal.Y).GetSafeNormal();
   const double Far=FVector::Dist(From,At);
   if(Far>.9&&Far<2.1&&FVector::DotProduct(Face,-Along)>.7){Wall=At;Normal=Face;bFound=true;}
  }
 }
 // The card's own terms (Room6.ts): its width along x, its face up (+y), the writing's top toward -z. On the wall: across it, out of
 // it, and the top up.
 const FVector Up=(FVector(0,1,0)-Normal*FVector::DotProduct(FVector(0,1,0),Normal)).GetSafeNormal(),Across=FVector::CrossProduct(Up,Normal).GetSafeNormal();
 if(Up.IsNearlyZero()||Across.IsNearlyZero()){UE_LOG(LogTemp,Warning,TEXT("S47: predecessor: room 6: no wall to put the cards on"));return;}
 const FQuat Flat=FQuat(FMatrix(Across,Normal,-Up,FVector::ZeroVector));
 struct FAt{double Side,Height,Tilt;};
 const FAt Spots[]={{-.44,1.58,-.05},{-.02,1.66,.04},{.42,1.52,-.02}};
 constexpr int32 CardCount=int32(UE_ARRAY_COUNT(R6::Cards));
 static_assert(CardCount==3,"one place on the wall for each of the three cards");
 for(int32 I=0;I<CardCount;++I)
 {
  const FAt& S=Spots[I];
  const FVector At=Wall+Across*S.Side+Up*(S.Height-Eye)+Normal*.004;
  const FQuat Turn=FQuat(Normal,S.Tilt)*Flat;
  for(FS47Obj O:{Room->Obj(R6::Cards[I]),Room->Proxy(R6::Cards[I])})
  {
   if(!O)continue;
   const FS47Obj Up2=O.Parent();
   O.SetPosition(Up2?Up2.WorldToLocal(At):At);
   O.SetQuaternion(Up2?Up2.WorldQuaternion().Inverse()*Turn:Turn);
  }
 }
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: room 6: Reyes's cards on the wall over the bed (%s)"),bFound?TEXT("the wall found by a ray"):TEXT("where Room6.ts builds it"));
}

// ---------- what can be used ----------
void FS47Predecessor::BindRoom6()
{
 if(bBoundRoom6||!M||!IsValid(M->Web.Get())||!M->Web->IsLoaded()||!IsValid(M->Inter)||!IsValid(M->Room6)||!IsValid(M->Motel)||!M->World)return;
 bBoundRoom6=true;
 DressRoom6(false);
 const TWeakPtr<uint8> Guard=Life;
 US47Inter* Inter=M->Inter;
 AS47Web* W=M->Web.Get();
 // ---- the door on the covered walk (it answers a closer look as the motel's look box does; a prompt only with the key) ----
 if(const FS47Obj Px=M->Motel->Proxy(TEXT("room6Door")))
 {
  FS47Interactable It;It.Id=TEXT("room6Door");It.Object=Px;It.Range=2.6;It.ExamineRange=10;
  It.Label=[this,Guard]()->FString
  {
   if(!Guard.IsValid()||!Room6On()||!M||!M->World||M->World->Area!=TEXT("saro")||!HasRoom6Key())return FString();
   return Room6Opened()?FString(TEXT("Room 6 / Reyes's room")):FString(TEXT("Room 6 / unlock it with Reyes's key"));
  };
  It.Use=[this,Guard]{if(Guard.IsValid()&&Room6On()&&HasRoom6Key())UseRoom6Door();};
  It.Examine=[this,Guard]()->FString
  {
   if(!Guard.IsValid()||!Room6On())return FString(R6::DoorLook);
   return FString(R6::DoorLook)+(HasRoom6Key()?R6::DoorKey:R6::DoorLocked);
  };
  Inter->Add(It);W->MarkUsable(Px.I,It.Id);
 }
 // ---- the office's key board: its empty hook is room 6's ----
 if(FS47Interactable* Board=Inter->Get(TEXT("look:motel.keyBoard")))
  Board->Examine=[this,Guard]()->FString{if(!Guard.IsValid()||!Room6On())return FString(R6::BoardWas);return FString(HasRoom6Key()?R6::BoardHave:R6::BoardSix);};
 // ---- inside the room ----
 const auto In=[this,Guard]{return Guard.IsValid()&&Room6On()&&M&&M->World&&M->World->Area==TEXT("room6");};
 US47Room6* Room=M->Room6;
 const auto Add=[&](const FString& Id,const FS47Obj& Obj,double Range,TFunction<FString()> Label,TFunction<void()> Use,TFunction<FString()> Look)
 {
  if(!Obj)return;
  FS47Interactable It;It.Id=Id;It.Object=Obj;It.Range=Range;It.ExamineRange=6;It.bLook=!Label;
  It.Label=[In,Label]{return In()&&Label?Label():FString();};
  It.Use=[In,Use]{if(In()&&Use)Use();};
  It.Examine=[In,Look]{return In()&&Look?Look():FString();};
  Inter->Add(It);if(!It.bLook)W->MarkUsable(Obj.I,Id);
 };
 const auto Say=[](const TCHAR* Text){return TFunction<FString()>([Text]{return FString(Text);});};
 for(const R6::FTrace& T:R6::Traces)
 {
  const FString Doc=T.Doc,Thing=T.Thing;
  Add(T.Id,Room->Proxy(T.Proxy),2.4,[this,Doc,Thing]{return Thing+(Seen.Contains(Doc)?FString(TEXT(" / Reyes's")):FString(TEXT(" / look closer")));},[this,Doc]{if(Doc==TEXT("r6_wall"))bWallRead=true;ReadDoc(Doc);},Say(T.Look));
 }
 Add(TEXT("r6ff:door"),Room->Proxy(TEXT("door")),2.6,[]{return FString(TEXT("Leave room 6 / out to the walk"));},[this]{if(M&&M->World)M->World->LeaveRoom6();},Say(R6::InDoorLook));
 Add(TEXT("r6ff:bath"),Room->Proxy(TEXT("bathroom")),2.4,[]{return R6::BackOpen()?FString(TEXT("The bathroom window / out the back")):FString();},
  [this]{if(!M||!M->World||!R6::BackOpen())return;if(M->UI)M->UI->Toast(R6::OutBack,3.5f);M->World->LeaveRoom6To(R6::BackX,R6::BackZ,R6::BackYaw);},
  []{return FString(R6::BackOpen()?R6::BathLook:R6::BathShut);});
 Add(TEXT("r6ff:tv"),Room->Proxy(TEXT("tv")),2.6,[this]{return FString(M&&M->Room6&&M->Room6->bTvOn?TEXT("Turn the television off"):TEXT("Turn the television on"));},
  [this]{if(M&&M->Room6)Room6Tv(!M->Room6->bTvOn,true);},Say(S47Manus1(R6::TvLookNew,R6::TvLook)));
 Add(TEXT("r6ff:lamp"),Room->Proxy(TEXT("lamp")),2.4,[this]{return FString(M&&M->Room6&&M->Room6->bLampOn?TEXT("Table lamp / off"):TEXT("Table lamp / on"));},
  [this]
  {
   if(!M||!M->Room6)return;
   M->Room6->SetLamp(!M->Room6->bLampOn);
   if(US47Audio* A=M->Audio){FS47Sound S;S.Gain=.3f;S.Rate=1.4f;A->Sfx(A->Or(TEXT("small_switch"),TEXT("switch")),S);}
  },Say(R6::LampLook));
 Add(TEXT("r6ff:window"),Room->Proxy(TEXT("window")),3,nullptr,nullptr,Say(S47Manus1(R6::WindowLookNew,R6::WindowLook)));
 Add(TEXT("r6ff:phone"),Room->Proxy(TEXT("phone")),2.4,nullptr,nullptr,Say(R6::PhoneLook));
 if(Room6Thermos&&Room6Web.Get()==W)BindRoom6Thermos();
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: room 6 bound (its door on the walk, %d of Reyes's traces, the bathroom window out the back%s)"),int32(UE_ARRAY_COUNT(R6::Traces))+1,R6::BackOpen()?TEXT(""):TEXT(": no back road here, painted shut"));
}
void FS47Predecessor::BindRoom6Thermos()
{
 if(!Room6Thermos||!M||!IsValid(M->Inter)||!IsValid(M->Web.Get()))return;
 const TWeakPtr<uint8> Guard=Life;
 const FString Doc=R6::ThermosDoc;
 FS47Interactable It;It.Id=TEXT("r6ff:thermos");It.Object=Room6Thermos;It.Range=2.4;It.ExamineRange=6;
 const auto In=[this,Guard]{return Guard.IsValid()&&Room6On()&&M&&M->World&&M->World->Area==TEXT("room6");};
 It.Label=[this,In,Doc]{return In()?FString(R6::ThermosThing)+(Seen.Contains(Doc)?FString(TEXT(" / Reyes's")):FString(TEXT(" / pick it up"))):FString();};
 It.Use=[this,In,Doc]{if(In())ReadDoc(Doc);};
 It.Examine=[In]{return In()?FString(R6::ThermosLook):FString();};
 M->Inter->Add(It);M->Web->MarkUsable(Room6Thermos.I,It.Id);
}

// ---------- the key, the door, in and out ----------
void FS47Predecessor::GiveRoom6Key()
{
 if(!M||HasRoom6Key())return;
 Mark(R6::KeyId(),R6::KeyRecord);
 if(M->UI)M->UI->Toast(R6::KeyToast,6);
 if(US47Audio* A=M->Audio){FS47Sound S;S.Gain=.45f;S.Rate=1.2f;A->Sfx(A->Or(TEXT("keys"),TEXT("click")),S);}
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: room 6: Reyes's key from the shop on Main, day %d"),M->Freeform?M->Freeform->Day():0);
}
void FS47Predecessor::Room6ShopRows(TArray<TSharedRef<SWidget>>& Rows,bool bManGone,TFunction<void()> Back)
{
 if(!M||!M->Freeform||!Live()||!Meets(TEXT("r6:due")))return;
 const TWeakPtr<uint8> Guard=Life;
 Rows.Add(S47Kit::Text(FString(bManGone?R6::CounterGone:R6::CounterIn)));
 Rows.Add(S47Kit::Button(FString(R6::CounterTake),[this,Guard,Back]{if(!Guard.IsValid())return;GiveRoom6Key();if(Back)Back();},true));
}
void FS47Predecessor::UseRoom6Door()
{
 if(!M||!M->World||M->World->bBusy||!M->Motel)return;
 // the cards drawn and the thermos made while the screen goes dark behind the door
 DressRoom6(true);
 const FS47Obj Px=M->Motel->Proxy(TEXT("room6Door"));
 if(US47Audio* A=M->Audio)
 {
  FS47Sound S;S.Gain=.6f;if(Px)S.At=Px.WorldPosition();
  A->Sfx(A->Or(TEXT("door_latch"),TEXT("switch")),S);
  FS47Sound C=S;C.When=.25f;C.Gain=.55f;C.Rate=.9f;
  A->Sfx(A->Or(TEXT("doorCreak0"),TEXT("click")),C);
 }
 // the motel's own leaf swings in (chapter four's SetLeaf: 1 is open)
 if(FS47Obj Leaf=M->Motel->Obj(TEXT("room6DoorLeaf")))Leaf.SetRotY(UE_DOUBLE_HALF_PI);
 if(!Room6Opened()&&M->UI)M->UI->Toast(R6::Unlock,4.5f);
 M->World->GoRoom6();
}
void FS47Predecessor::Room6Entered()
{
 if(!M||!Room6On())return;
 DressRoom6(true);
 PlaceRoom6Cards();
 // the set is on whenever the room is come into: the window from the road
 Room6Tv(true,false);
 // the door shut behind
 if(M->Motel)if(FS47Obj Leaf=M->Motel->Obj(TEXT("room6DoorLeaf")))Leaf.SetRotY(0);
 if(US47Audio* A=M->Audio){FS47Sound S;S.Gain=.4f;if(M->Room6)if(const FS47Obj Door=M->Room6->Proxy(TEXT("door")))S.At=Door.WorldPosition();A->Sfx(A->Or(TEXT("doorClose"),TEXT("click")),S);}
 // a developer's walk in without the key (S47MotelV2RouteTest calls GoRoom6 itself): the room as it is, nothing kept
 if(!HasRoom6Key())return;
 if(!Room6Opened())
 {
  Mark(R6::OpenId(),FString());
  if(M->Story)M->Story->Note(R6::NoteLine);
  if(M->UI)M->UI->Toast(S47Manus1(R6::FirstInNew,R6::FirstIn),6);
  UE_LOG(LogTemp,Display,TEXT("S47: predecessor: room 6 opened, day %d"),M->Freeform?M->Freeform->Day():0);
 }
}
void FS47Predecessor::Room6Left()
{
 // the set stays on: it is the window seen from the road
 if(M&&IsValid(M->Audio))M->Audio->TvHiss({});
}
void FS47Predecessor::Room6Tv(bool bOn,bool bClick)
{
 US47Room6* Room=M?M->Room6.Get():nullptr;if(!Room)return;
 Room->SetTv(bOn);
 US47Audio* A=M->Audio;if(!A)return;
 const FS47Obj Tv=Room->Obj(TEXT("tv"));
 if(bClick){FS47Sound S;S.Gain=.35f;S.Rate=.8f;if(Tv)S.At=Tv.WorldPosition();A->Sfx(A->Or(TEXT("small_switch"),TEXT("switch")),S);}
 // (with the local broadcast staged, the set plays its own sound: US47Room6::Broadcast)
 A->TvHiss(bOn&&bInRoom6&&Tv&&!Room->HasProgrammeSound()?TOptional<FVector>(Tv.WorldPosition()):TOptional<FVector>());
}
void FS47Predecessor::TestRoom6Key(){TestOn();BindRoom6();GiveRoom6Key();}

// ---------- the self-test ----------
bool FS47Predecessor::Room6SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&](bool B,const TCHAR* Why){bOk&=B;Lines.Add(FString::Printf(TEXT("%s predecessor room 6: %s"),B?TEXT("PASS"):TEXT("FAIL"),Why));};
 // Tom's decision is the default: on.
 Check(R6::DefaultOn==1&&IConsoleManager::Get().FindConsoleVariable(TEXT("s47.motel.Room6"))!=nullptr,TEXT("s47.motel.Room6 is there, and on by default"));
 // After week three: night 21 is not enough, the morning after it is; never twice, never with the room off.
 Check(Room6Day==22&&!Room6KeyDue(true,1,false)&&!Room6KeyDue(true,21,false)&&Room6KeyDue(true,22,false)&&Room6KeyDue(true,45,false)&&!Room6KeyDue(true,22,true)&&!Room6KeyDue(false,30,false),
  TEXT("the key is the shop man's to give from the morning after night 21, once, and only with the room on"));
 // N-55: the shadow comes on the edge from a paper open to shut, night 22 after 23:00, with the switch on; the handle after 60 s, never before.
 Check(WallShadowDue(true,22,23.5,true,false,true)&&WallShadowDue(true,22,1.,true,false,true)&&!WallShadowDue(false,22,23.5,true,false,true)&&!WallShadowDue(true,21,23.5,true,false,true)
  &&!WallShadowDue(true,23,23.5,true,false,true)&&!WallShadowDue(true,22,22.5,true,false,true)&&!WallShadowDue(true,22,23.5,false,false,true)&&!WallShadowDue(true,22,23.5,true,true,true)&&!WallShadowDue(true,22,23.5,true,false,false),
  TEXT("the wall's shadow: night 22 after 23:00, on the shutting of the cards, and not with the switch at 0"));
 Check(!WallHandleDue(true,true,false,true,59.9)&&!WallHandleDue(true,true,false,true,60.)&&WallHandleDue(true,true,false,true,60.1)&&!WallHandleDue(true,false,false,true,90)
  &&!WallHandleDue(true,true,true,true,90)&&!WallHandleDue(true,true,false,false,90)&&!WallHandleDue(false,true,false,true,90)&&IConsoleManager::Get().FindConsoleVariable(TEXT("s47.motel.Room6Wall"))!=nullptr,
  TEXT("the wall's handle: after 60 s in the room and never before, once, and s47.motel.Room6Wall is there"));
 {
  FVector Fr,To,Out,Lamp;WallFigPath(FVector(0,1,0),FVector(2,1,0),FVector(0,1,-3),Fr,To,Out,Lamp);
  Check(Out.Equals(FVector(0,0,1),1e-6)&&Fr.X<0&&To.X>0&&Fr.Z>0&&To.Z>0&&Lamp.Z>Fr.Z&&WallFigAt(Fr,To,0).Equals(Fr)&&WallFigAt(Fr,To,1).Equals(To)&&WallFigAt(Fr,To,.5).X>Fr.X&&WallFigAt(Fr,To,.5).X<To.X,
   TEXT("the wall's body crosses outside the window toward the door, its lamp farther out"));
 }
 Check(US47Room6::SweepNeon(0)>.99&&US47Room6::SweepNeon(.5)<.21&&US47Room6::SweepNeon(1)>.99,TEXT("the neon's sweep dims to a fifth at the middle and is whole at both ends"));
 // The papers: each has its words, and the cards point at a real place (the rest of the far side is FS47Predecessor::SelfTest's).
 bool bDocs=true;
 for(const TCHAR* Id:R6::Docs){const S47PredecessorText::FDocDef* D=S47PredecessorText::Doc(Id);bDocs&=D&&FCString::Strlen(D->Page)>40&&FCString::Strlen(D->Summary)>20;}
 for(const R6::FTrace& T:R6::Traces)bDocs&=S47PredecessorText::Doc(T.Doc)!=nullptr;
 const S47PredecessorText::FDocDef* Wall=S47PredecessorText::Doc(TEXT("r6_wall"));
 Check(bDocs&&S47PredecessorText::Doc(R6::ThermosDoc)&&Wall&&Wall->Next&&FString(Wall->Next)==TEXT("cairn"),TEXT("every trace in the room has its paper, and Reyes's cards point at the cairn on the rise"));
 // The shop man has the key to give on his stoop, behind the same gate as his counter; Dale's word on it waits for the key.
 const S47PredecessorText::FPerson* Man=S47PredecessorText::Person(TEXT("souvenir_man"));
 const S47PredecessorText::FTopic* Key=Man?Man->Topics.FindByPredicate([](const S47PredecessorText::FTopic& Q){return FCString::Strcmp(Q.Id,TEXT("key"))==0;}):nullptr;
 const S47PredecessorText::FBark* Bark=S47PredecessorText::Barks().FindByPredicate([](const S47PredecessorText::FBark& Q){return FCString::Strcmp(Q.Id,TEXT("room6"))==0;});
 Check(Key&&Key->Needs&&FCString::Strcmp(Key->Needs,TEXT("r6:due"))==0&&!Key->Note&&Key->Says.Num()>=4&&R6::TalkId()==FString(TEXT("talk_souvenir_man_"))+Key->Id
  &&Bark&&Bark->Needs&&R6::KeyId()==Bark->Needs&&Bark->FromDay>=Room6Day,TEXT("the shop man's stoop gives the key behind the same gate as his counter, and Dale's word waits for it"));
 // Only the outside: nothing of Story's far side, and nothing that shows how Reyes went, in any word of the room or its papers.
 {
  static const TCHAR* const Never[]={TEXT("47"),TEXT("vega"),TEXT("nora"),TEXT("tomas"),TEXT("saucer"),TEXT("alien"),TEXT("ufo"),TEXT("abduct"),TEXT("taken"),TEXT("grey"),TEXT("cable"),TEXT("programme"),TEXT("photograph of"),
   TEXT(" body"),TEXT("corpse"),TEXT("blood"),TEXT("dragged"),TEXT("struggle"),TEXT("scream"),TEXT("beam"),TEXT("lifted"),TEXT("floated"),TEXT("carried off"),TEXT("reyes, he"),TEXT("reyes, she")};
  TArray<FString> All=R6::Words();
  All.Add(Room6WindowRecord(TEXT("00:00"),false));All.Add(Room6WindowRecord(TEXT("00:00"),true));
  for(const TCHAR* Id:R6::Docs)if(const S47PredecessorText::FDocDef* D=S47PredecessorText::Doc(Id)){All.Add(D->Title);All.Add(D->Page);All.Add(D->Summary);}
  if(Key){All.Add(Key->Label);for(const S47PredecessorText::FSay& L:Key->Says)All.Add(L.Line);}
  if(Bark)All.Add(Bark->Line);
  FString Offender;
  for(const FString& Text:All){const FString Low=Text.ToLower();for(const TCHAR* Word:Never)if(Low.Contains(Word))Offender=FString(Word)+TEXT(" in: ")+Text.Left(60);}
  Check(Offender.IsEmpty(),TEXT("room 6 shows only the outside of Reyes's life: nothing of the far side, no body, nothing of how"));
  if(!Offender.IsEmpty())Lines.Add(TEXT("FAIL predecessor room 6: ")+Offender);
 }
 // The lit window from the road: the same record as before until the room has been opened, then whose it is.
 Check(Room6WindowRecord(TEXT("02:10"),false)==TEXT("At 02:10, from the road, one window of the motel was lit blue-white and flickering, the one at room 6. Nobody came to it.")
  &&Room6WindowRecord(TEXT("02:10"),true).Contains(TEXT("Reyes's room"))&&Room6WindowRecord(TEXT("02:10"),true).StartsWith(TEXT("At 02:10")),
  TEXT("the lit window's record is as it was until room 6 has been opened, and then says it is Reyes's"));
 // The cards on the wall are a lead on the land (as the windmill's page is); the room's other traces and the key are Reyes's April.
 Check(FS47FreeformCases::LineForFinding(TEXT("reyes_r6_wall"))==FS47FreeformCases::LandLine&&FS47FreeformCases::LineForFinding(TEXT("reyes_r6_bed"))==-1
  &&FS47FreeformCases::LineForFinding(TEXT("reyes_r6_thermos"))==-1&&FS47FreeformCases::LineForFinding(TEXT("reyes_r6_key"))==-1,
  TEXT("Reyes's cards on the wall are a lead in OUT ON THE LAND; the rest of the room is not"));
 // The building rule: a place to hide in the room, and a way out besides the door, onto the court's back road behind room 6.
 {
  FString Area;
  Check(FS47Hide::SpotCount()>=3&&FS47Hide::InsideSpot(2,.7,-7998.55,Area)&&Area==R6::RoomArea()&&R6::BackX<-53.&&R6::BackX>-53.4&&R6::BackZ>=670.55&&R6::BackZ<=705.6&&FMath::Abs(R6::BackZ-705.)<2.5,
   TEXT("room 6 has a place to hide (under the table by the window) and its bathroom window opens onto the back road behind it"));
 }
 // A Continue keeps what was found there; an older save has none of it, counts nothing new toward Ward's review, and is offered the
 // key like any game from day 22.
 {
  auto J=S47J::New();S47J::Set(J,TEXT("opens"),1);
  S47J::Set(J,TEXT("seen"),TArray<FString>{TEXT("r6_card_sent"),TEXT("r6_card"),TEXT("r6_key"),TEXT("r6_open"),TEXT("r6_bed"),TEXT("r6_wall")});
  FS47Predecessor Kept(nullptr);Kept.Begin(S47J::Read(S47J::Write(J)),false,25);
  const TArray<FString> Again=S47J::Strs(Kept.Save(),TEXT("seen"));
  FS47Predecessor Old(nullptr);Old.Begin(nullptr,false,25);
  Check(Kept.HasRoom6Key()&&Kept.Room6Opened()&&Again.Contains(TEXT("r6_wall"))&&Again.Contains(TEXT("r6_card_sent"))&&Kept.Known()==0
   &&!Old.HasRoom6Key()&&!Old.Room6Opened()&&Old.Known()==0&&!Old.Meets(TEXT("r6:due")),
   TEXT("a Continue keeps the key, the room and its papers; none of it counts toward the review, and without a game nothing is due"));
  Kept.Stop();Old.Stop();
 }
 return bOk;
}
