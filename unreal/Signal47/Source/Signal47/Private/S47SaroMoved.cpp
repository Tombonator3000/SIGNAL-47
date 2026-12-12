#include "S47SaroMoved.h"
#include "S47Attention.h"
#include "S47Audio.h"
#include "S47CameraMoment.h"
#include "S47EncounterSound.h"
#include "S47FieldRadio.h"
#include "S47Gaze.h"
#include "S47Handling.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47GreyErrand.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Office.h"
#include "S47RoomLights.h"
#include "S47SaroDisturbed.h"
#include "S47Darkroom.h"
#include "S47SaroLocks.h"
#include "S47Story.h"
#include "S47SaroSave.h"
#include "S47Rhythm.h"
#include "S47Tension.h"
#include "S47Seen.h"
#include "S47Taken.h"
#include "S47Thoughts.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Components/StaticMeshComponent.h"
#include "CoreGlobals.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RandomStream.h"
#include "UObject/GarbageCollection.h"
#include "UObject/UObjectGlobals.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47SaroMoved,Log,All);

// HORROR-IDEAS-20261106-11 (S47SaroMoved.h): a chair turned, a drawer open or bare prints in the dust, in a SARO room the player left.
static TAutoConsoleVariable<int32> CVarHorrorMoved(TEXT("s47.horror.Moved"),1,TEXT("HORROR-IDEAS-11: at SARO, now and then, a console chair turned round, the hall's service drawer open or faint bare prints along the way you walked, in a room you left (never while you look; rising week by week, never dangerous). 1 on, 0 off (what stands is put back), 2 every night after five seconds out of the room, any hour of the dark (for a look)."),ECVF_Default);

// TOM-1127-10 (S47SaroVisited, S47SaroMoved.h): the lights and doors as the player left them, now and then the other way round.
static TAutoConsoleVariable<int32> CVarSomeoneWasHere(TEXT("s47.saro.SomeoneWasHere"),1,TEXT("TOM-1127-10: back at SARO after a while away (18:00 to 07:00, from night 2, rarer early, more often week by week), now and then one or two of the room lights or doors are not as you left them: a light off or on, an inner door open or shut, an outer door shut (never opened, never locked); never while you look, never in your room; a quiet beat of the tension director's (never at its peak). 1 on, 0 off."),ECVF_Default);
bool S47SaroVisited::On(){return CVarSomeoneWasHere.GetValueOnAnyThread()!=0;}

bool FS47SaroMoved::On(){return CVarHorrorMoved.GetValueOnAnyThread()!=0;}
bool FS47SaroMoved::EveryNight(){return CVarHorrorMoved.GetValueOnAnyThread()==2;}

namespace S47SaroMovedLocal
{
 // The console chairs' scene nodes and where they stand in room.group's frame, as S47SaroPeriodProps finds them before it dresses them
 // (its brown vinyl chairs are children of these nodes, so turning a node turns whichever chair is drawn).
 constexpr int32 ChairNodes[3]={193,206,219};
 const FVector ChairSpots[3]={FVector(-2.23,0,-2.95),FVector(.05,0,-2.95),FVector(2.07,0,-2.95)};
 const TCHAR* const RoomRects[3]={TEXT("room.bounds"),TEXT("annex.zone.corridor"),TEXT("annex.zone.records")};
 const TCHAR* const FirstKey=TEXT("saro_moved_first");
 // Pale dust on the floor: the print's map darkens it where the foot pressed.
 const FLinearColor Dust(.84f,.80f,.72f);
 uint32 Mix(uint32 H){H^=H>>16;H*=0x7feb352dU;H^=H>>15;H*=0x846ca68bU;H^=H>>16;return H;}
 FString ClockOf(double Clock){const int32 S=int32(FMath::Fmod(FMath::Max(0.,Clock),86400.));return FString::Printf(TEXT("%02d:%02d"),S/3600,(S/60)%60);}
 bool AtSaro(const US47Main* M){return M&&M->World&&M->World->Area==TEXT("saro");}
}

FS47SaroMoved::~FS47SaroMoved()=default;

// ---------------------------------------------------------------- the pure rules
double FS47SaroMoved::Roll(int32 Seed,int32 N,uint32 Salt)
{
 using namespace S47SaroMovedLocal;
 const uint32 H=Mix(uint32(Seed)*0x9E3779B1U^Mix(uint32(N)*0x85EBCA77U+Salt*0xC2B2AE3DU+0x5A17U));
 return double(H)/4294967296.;
}
bool FS47SaroMoved::Tonight(int32 Seed,int32 N,int32 DoneThisWeek,bool bCalm)
{
 if(N<FirstNight||bCalm)return false;
 const int32 W=WeekOf(N),Left=WeekBudget(W)-DoneThisWeek;
 if(Left<=0)return false;
 // what is left of the week's spread over tonight and the week's nights still to come; the first week only most of the way (rare)
 const int32 NightsLeft=FMath::Max(1,W*7-N+1);
 const double Share=FMath::Min(1.,double(Left)/double(NightsLeft))*(W==1?.8:1.);
 return Roll(Seed,N,1)<Share;
}
int32 FS47SaroMoved::DoneInWeek(const TArray<int32>& Nights,int32 N)
{
 const int32 W=WeekOf(N);int32 C=0;
 for(const int32 X:Nights)C+=WeekOf(X)==W?1:0;
 return C;
}
bool FS47SaroMoved::MugMayMove(bool bOn,bool bHeld,double MovedM,bool bCoffee,bool bNear,bool bLooked)
{
 // already full where it lives: nothing would change; moved at least a hand's breadth (or empty): there is something to find
 return bOn&&!bHeld&&!bNear&&!bLooked&&(MovedM>=.3||!bCoffee);
}
double FS47SaroMoved::AwayFor(int32 Seed,int32 N){return 35.+45.*Roll(Seed,N,2);}
const TCHAR* FS47SaroMoved::KindId(EKind K){return K==EKind::Chair?TEXT("chair"):K==EKind::Drawer?TEXT("drawer"):K==EKind::Prints?TEXT("prints"):K==EKind::Mug?TEXT("mug"):TEXT("none");}
const TCHAR* FS47SaroMoved::RoomWords(ERoom R){return R==ERoom::Corridor?TEXT("the hall"):R==ERoom::Records?TEXT("the records room"):TEXT("the control room");}
const TCHAR* FS47SaroMoved::ChairWords(int32 C){return C==0?TEXT("left"):C==2?TEXT("right"):TEXT("middle");}
FString FS47SaroMoved::SeenText(EKind K,int32 C,ERoom R,bool bOwn)
{
 if(K==EKind::Mug)return FString();
 if(bOwn&&K==EKind::Prints)return TEXT("Bare prints in the dust of the hall, from the door back toward where you lay. They are your own."); // N-86
 if(K==EKind::Chair)return FString::Printf(TEXT("The %s chair at the console has been turned round to face the room. It was pushed in when you went out."),ChairWords(C));
 if(K==EKind::Drawer)return TEXT("The service drawer in the hall is standing open. It was shut when you went through.");
 return FString::Printf(TEXT("Prints in the dust on the floor of %s, faint, along the way you walked: small and bare, and too narrow for a man's."),RoomWords(R));
}
FString FS47SaroMoved::NoteText(EKind K,int32 C,ERoom R,const FString& Clock,bool bOwn)
{
 // N-86: the player's own, from a sleepwalk: theirs, and nobody else's words
 if(bOwn&&K==EKind::Prints)return FString::Printf(TEXT("My own bare prints in the hall, from the bed to the door. I do not remember walking them. SARO, %s."),*Clock);
 // The finding first: the notebook names an entry by its first sentence (FS47FreeformSession::RecordEvidence, up to the first '.',
 // 60 letters at most), so that sentence is what was found and the clock comes after it, never "Field record: SARO, 01:12".
 if(K==EKind::Mug)return FString();
 const FString What=K==EKind::Chair?FString::Printf(TEXT("The %s chair at the console had been turned round. It faced the room."),ChairWords(C))
  :K==EKind::Drawer?FString(TEXT("The service drawer in the hall stood open."))
  :FString::Printf(TEXT("Small bare prints in the dust of %s. They went along the way I had walked."),RoomWords(R));
 return FString::Printf(TEXT("%s SARO, %s. I had left that room a little while before. There is nobody else at the station."),*What,*Clock);
}
FString FS47SaroMoved::AfterNoteText(EKind K,int32 C,ERoom R,const FString& Clock,bool bOwn)
{
 if(bOwn&&K==EKind::Prints)return NoteText(K,C,R,Clock,true); // N-86: no visit behind it, so no "something came over"
 // As NoteText: the finding first (the entry's name), then the clock; then the night it follows.
 const FString Note=NoteText(K,C,R,Clock,false);
 int32 Dot=INDEX_NONE;Note.FindChar(TEXT('.'),Dot);
 const FString What=Dot>0?Note.Left(Dot+1):Note;
 return FString::Printf(TEXT("%s SARO, %s. It was like that when I came back to it, after the night something came over the station. Nobody else has been here."),*What,*Clock);
}
const TCHAR* FS47SaroMoved::ThoughtOf(EKind K,bool bOwn){if(bOwn&&K==EKind::Prints)return TEXT("Those are mine.");return K==EKind::Mug?TEXT(""):K==EKind::Chair?TEXT("I didn't leave it like that."):K==EKind::Drawer?TEXT("That was shut."):TEXT("Those aren't mine.");}

// ---------------------------------------------------------------- the game
void FS47SaroMoved::Begin(const S47J::FObj& Saved)
{
 Stop();
 Done.Reset();Kind=EKind::None;Room=ERoom::Control;Night=0;Chair=-1;bSeen=false;bOwn=false;ChairBase=FQuat::Identity;Turn=0;Prints.Reset();
 DrawNight=0;bDrawTonight=false;InRoom=-1;CrumbHead=CrumbCount=0;TryT=LookT=SeenFor=EnsureT=0;
 for(int32 I=0;I<3;++I){Away[I]=Inside[I]=0;bBeen[I]=false;}
 Owed=0;SeenVisits=-1;bAfter=bOwedDev=false;Until=OutFor=OwedT=0;
 HereBegin(S47J::Obj(Saved,TEXT("here"))); // TOM-1127-10 (an older save: none)
 if(!Saved.IsValid())return;
 for(const double V:S47J::Nums(Saved,TEXT("nights")))if(FMath::IsFinite(V)&&V>=1&&V<100000&&Done.Num()<64)Done.Add(int32(V));
 // S47SaroDisturbed (all optional: an older save owes nothing, and the visits are counted from where they stand)
 Owed=FMath::Clamp(S47J::Int(Saved,TEXT("owed")),0,100000);
 SeenVisits=S47J::Has(Saved,TEXT("visits"))?FMath::Max(0,S47J::Int(Saved,TEXT("visits"))):-1;
 const int32 K=S47J::Int(Saved,TEXT("kind"));
 if(K<=int32(EKind::None)||K>int32(EKind::Mug))return;
 const int32 R=S47J::Int(Saved,TEXT("room"));
 if(R<0||R>=int32(ERoom::Num))return;
 Kind=EKind(K);Room=ERoom(R);Night=FMath::Max(0,S47J::Int(Saved,TEXT("night")));bSeen=S47J::Bool(Saved,TEXT("seen"));
 Until=S47J::Num(Saved,TEXT("until"));bAfter=S47J::Bool(Saved,TEXT("after"))&&FMath::IsFinite(Until)&&Until>0;
 if(!bAfter)Until=0;
 if(Kind==EKind::Chair)
 {
  Chair=S47J::Int(Saved,TEXT("chair"),-1);Turn=S47J::Num(Saved,TEXT("turn"));
  const TArray<double> B=S47J::Nums(Saved,TEXT("base"));
  bool bGood=Chair>=0&&Chair<3&&B.Num()==4&&FMath::IsFinite(Turn);
  for(const double V:B)bGood&=FMath::IsFinite(V);
  if(!bGood){Kind=EKind::None;Chair=-1;return;}
  ChairBase=FQuat(B[0],B[1],B[2],B[3]);ChairBase.Normalize();
 }
 else if(Kind==EKind::Prints)
 {
  const TArray<double> P=S47J::Nums(Saved,TEXT("prints"));
  for(int32 I=0;I+6<=P.Num()&&Prints.Num()<MaxPrints;I+=6)
  {
   FPrint X;X.At=FVector(P[I],P[I+1],P[I+2]);X.Heading=P[I+3];X.Fade=FMath::Clamp(P[I+4],0.,1.);X.Long=FMath::Clamp(P[I+5],.5,1.5);
   if(!X.At.ContainsNaN()&&FMath::IsFinite(X.Heading))Prints.Add(X);
  }
  if(Prints.Num()<2){Kind=EKind::None;Prints.Reset();}
  else bOwn=S47J::Bool(Saved,TEXT("own")); // N-86 (an older save: not)
 }
}

void FS47SaroMoved::Stop()
{
 using namespace S47SaroMovedLocal;
 const bool bLive=!IsEngineExitRequested()&&!IsGarbageCollecting()&&IsValid(M)&&!M->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed);
 // The scene as it was before (a load reads the state again and turns it back if it still stands).
 if(bLive&&Kind==EKind::Chair&&bChairsOk&&Scene.IsValid()&&Scene.Get()==M->Web.Get())M->Web->ObjAt(ChairNodes[Chair]).SetQuaternion(ChairBase);
 if(bLive)ShowCards(false);else bCardsShown=false;
 if(bLive&&Snap)Snap->Stop();
 S47Gaze::ClosePrefix(TEXT("saro:moved:"),!bLive); // GAZE-MORE-20261204: a session going: its line (at exit, dropped)
}

S47J::FObj FS47SaroMoved::Save() const
{
 const auto O=S47J::New();
 if(!Done.IsEmpty()){TArray<double> D;for(const int32 X:Done)D.Add(X);S47J::Set(O,TEXT("nights"),D);}
 if(Owed>0)S47J::Set(O,TEXT("owed"),Owed);
 if(SeenVisits>0)S47J::Set(O,TEXT("visits"),SeenVisits);
 if(const S47J::FObj H=HereSave();H->Values.Num()>0)S47J::Set(O,TEXT("here"),H); // TOM-1127-10
 if(Kind==EKind::None)return O;
 S47J::Set(O,TEXT("kind"),int32(Kind));S47J::Set(O,TEXT("room"),int32(Room));S47J::Set(O,TEXT("night"),Night);
 if(bSeen)S47J::Set(O,TEXT("seen"),true);
 if(bAfter){S47J::Set(O,TEXT("after"),true);S47J::Set(O,TEXT("until"),Until);}
 if(Kind==EKind::Chair){S47J::Set(O,TEXT("chair"),Chair);S47J::Set(O,TEXT("turn"),Turn);S47J::Set(O,TEXT("base"),TArray<double>{ChairBase.X,ChairBase.Y,ChairBase.Z,ChairBase.W});}
 if(Kind==EKind::Prints){TArray<double> P;for(const FPrint& X:Prints)P.Append({X.At.X,X.At.Y,X.At.Z,X.Heading,X.Fade,X.Long});S47J::Set(O,TEXT("prints"),P);if(bOwn)S47J::Set(O,TEXT("own"),true);}
 return O;
}

bool FS47SaroMoved::Live() const
{
 return M&&M->IsFreeform()&&M->Freeform&&M->Freeform->Active()&&M->Web&&M->Web->IsLoaded()&&M->Player&&M->Mode==US47Main::EMode::Play
  &&(M->Freeform->RulesLive()||EveryNight());
}

void FS47SaroMoved::CacheScene()
{
 using namespace S47SaroMovedLocal;
 AS47Web* W=M->Web.Get();
 if(Scene.Get()!=W){Scene=W;bRooms=bChairsOk=bDrawerAt=false;Cards.Reset();PrintTex.Reset();bCardsShown=false;}
 if(bRooms||!AtSaro(M))return;
 bRooms=true;
 for(int32 I=0;I<3;++I){Rooms[I]=W->Rect(RoomRects[I]);bRooms&=Rooms[I].bValid;}
 const int32 Group=W->Handle(TEXT("room.group"));
 bChairsOk=Group>=0;
 for(int32 I=0;I<3&&bChairsOk;++I){const FS47WebNode* Nd=W->Node(ChairNodes[I]);bChairsOk=Nd&&Nd->Parent==Group&&Nd->Comp.IsValid()&&Nd->P.Equals(ChairSpots[I],.01);}
 UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro moved: rooms %s, console chairs %s"),bRooms?TEXT("measured"):TEXT("missing"),bChairsOk?TEXT("found"):TEXT("not as expected (no chair turns)"));
}

int32 FS47SaroMoved::RoomAt(const FVector& P) const
{
 if(!bRooms)return -1;
 for(int32 I=0;I<3;++I)if(Rooms[I].Contains(P))return I;
 return -1;
}

void FS47SaroMoved::TrackRooms(double Dt)
{
 const int32 R=S47SaroMovedLocal::AtSaro(M)?RoomAt(M->Player->Pos):-1;
 InRoom=R;
 for(int32 I=0;I<3;++I)
 {
  if(I==R){Inside[I]+=Dt;Away[I]=0;if(Inside[I]>=MinInside)bBeen[I]=true;}
  else{Inside[I]=0;Away[I]+=Dt;}
 }
 if(R>=0)Crumb(R,FVector(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z));
}

void FS47SaroMoved::Crumb(int32 R,const FVector& Feet)
{
 if(CrumbCount>0)
 {
  const FCrumb& L=Crumbs[(CrumbHead+CrumbCap-1)%CrumbCap];
  if(L.Room==R&&FVector2D(L.Feet.X-Feet.X,L.Feet.Z-Feet.Z).SizeSquared()<.45*.45)return;
 }
 Crumbs[CrumbHead].Feet=Feet;Crumbs[CrumbHead].Room=R;
 CrumbHead=(CrumbHead+1)%CrumbCap;CrumbCount=FMath::Min(CrumbCount+1,CrumbCap);
}

bool FS47SaroMoved::LayFromCrumbs(int32 R,int32 Seed,int32 N)
{
 // The last way the player walked through the room, in the order walked: the newest run of crumbs in it.
 FVector Path[CrumbCap];int32 Len=0;bool bIn=false;
 for(int32 J=0;J<CrumbCount;++J)
 {
  const FCrumb& C=Crumbs[(CrumbHead-1-J+2*CrumbCap)%CrumbCap];
  if(C.Room==R){bIn=true;Path[Len++]=C.Feet;}
  else if(bIn)break;
 }
 Prints.Reset();
 if(Len<4)return false;
 for(int32 I=0;I<Len/2;++I)Swap(Path[I],Path[Len-1-I]);
 // Two feet a little either side of the line, a short stride, toed out, some half gone: the grey's own prints (S47GreyErrand), on a floor.
 FRandomStream Rs(int32(uint32(Seed)*2654435761U^uint32(N)*40503U^0x47U)&0x7fffffff);
 double Next=.2,Walked=0;bool bLeft=Rs.FRand()<.5f;
 for(int32 I=1;I<Len;++I)
 {
  const FVector A=Path[I-1],B=Path[I];
  const FVector2D D(B.X-A.X,B.Z-A.Z);const double Seg=D.Size();
  if(Seg<.01)continue;
  const FVector2D Dir=D/Seg,Side(-Dir.Y,Dir.X);
  while(Next<=Walked+Seg)
  {
   const double T=(Next-Walked)/Seg;
   const FVector2D Foot=FVector2D(A.X,A.Z)+D*T+Side*((bLeft?1.:-1.)*Rs.FRandRange(.055f,.085f));
   FPrint P;P.At=FVector(Foot.X,FMath::Lerp(A.Y,B.Y,T)+.004,Foot.Y);
   P.Heading=FMath::Atan2(Dir.X,Dir.Y)+FMath::DegreesToRadians((bLeft?-1.:1.)*Rs.FRandRange(5.f,13.f));
   P.Fade=Rs.FRandRange(.30f,.50f);P.Long=Rs.FRandRange(.88f,1.04f);
   if(Rs.FRand()<.2f){P.Fade*=.5;P.Long*=1.15;}
   Prints.Add(P);bLeft=!bLeft;Next+=Rs.FRandRange(.38f,.48f);
  }
  Walked+=Seg;
 }
 // the last of them: up to where the player went out
 if(Prints.Num()>MaxPrints)Prints.RemoveAt(0,Prints.Num()-MaxPrints);
 if(Prints.Num()<4){Prints.Reset();return false;}
 return true;
}

bool FS47SaroMoved::Clear(const FVector& From,const FVector& To) const
{
 UWorld* World=M&&M->Web?M->Web->GetWorld():nullptr;
 if(!World)return true;
 const double D=FVector::Dist(From,To);
 if(D<.05)return true;
 FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47SaroMovedSight),true);
 if(M->Player)Q.AddIgnoredActor(M->Player);
 if(!World->LineTraceSingleByChannel(Hit,S47Three::ToUE(From),S47Three::ToUE(To),ECC_Visibility,Q))return true;
 // what stops the line at the thing itself (the chair, the cabinet) is the thing
 return Hit.Distance/100.>=D-.45;
}

bool FS47SaroMoved::Looking(const FVector& At) const
{
 // The Director's own test, a little wider: anywhere near the middle of the view with a line of sight to it, out to 40 m.
 const FS47Cam Cam=FS47Cam::Of(M->Player.Get());
 return S47Facing(Cam,At,40.,55.)&&Clear(Cam.Pos,At);
}

bool FS47SaroMoved::Lit() const
{
 static const FString Names[3]={TEXT("control"),TEXT("corridor"),TEXT("records")};
 if(M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn)return true;
 if(!M->Freeform->HasPowerForReactiveLight())return false;
 return !M->RoomLights||M->RoomLights->RoomEnabled(Names[FMath::Clamp(int32(Room),0,2)]);
}

FVector FS47SaroMoved::ChairAt(int32 I) const
{
 return M->Web->ObjAt(S47SaroMovedLocal::ChairNodes[FMath::Clamp(I,0,2)]).WorldPosition()+FVector(0,.55,0);
}

FVector FS47SaroMoved::PointOf() const
{
 if(Kind==EKind::Chair)return ChairAt(Chair);
 if(Kind==EKind::Drawer)return DrawerAt;
 if(Kind==EKind::Mug)
 {
  FVector H,Nw;
  return M->Freeform&&M->Freeform->Handling&&M->Freeform->Handling->MugWhere(H,Nw)?Nw+FVector(0,.08,0):FVector::ZeroVector;
 }
 return Prints.IsEmpty()?FVector::ZeroVector:Prints[Prints.Num()/2].At+FVector(0,.03,0);
}

bool FS47SaroMoved::LookingAtPlaced() const
{
 if(Kind==EKind::Prints&&!Prints.IsEmpty())return Looking(Prints[0].At)||Looking(PointOf())||Looking(Prints.Last().At);
 return Looking(PointOf());
}

bool FS47SaroMoved::TryPlace(int32 R,int32 Seed,int32 N,bool bUnseen)
{
 // The room's own thing first (its chair, its drawer), or now and then the prints first.
 EKind Order[3]={EKind::Prints,EKind::None,EKind::None};
 if(R==int32(ERoom::Control)){Order[0]=EKind::Chair;Order[1]=EKind::Prints;}
 else if(R==int32(ERoom::Corridor)){Order[0]=EKind::Drawer;Order[1]=EKind::Prints;}
 if(Order[1]!=EKind::None&&Roll(Seed,N,3)<.35)Swap(Order[0],Order[1]);
 // N-36: after a visit (the owed way only), the console room's mug, now and then before the rest
 if(R==int32(ERoom::Control)&&bOwedPlace&&FS47Handling::MugPouredOn())
 {
  if(Roll(Seed,N,12)<.45){Order[2]=Order[1];Order[1]=Order[0];Order[0]=EKind::Mug;}
  else Order[2]=EKind::Mug;
 }
 const FVector2D Eye(M->Player->Pos.X,M->Player->Pos.Z);
 const auto Far=[&Eye](const FVector& At){return FVector2D::Distance(Eye,FVector2D(At.X,At.Z))>=NearM;};
 const auto Seen=[this,bUnseen](const FVector& At){return !bUnseen&&Looking(At);};
 for(const EKind K:Order)
 {
  if(K==EKind::Chair)
  {
   const int32 C=FMath::Clamp(int32(Roll(Seed,N,4)*3.),0,2);
   if(!bChairsOk)continue;
   const FVector At=ChairAt(C);
   if(!Far(At)||Seen(At))continue;
   Chair=C;Place(K,R,N);return Kind!=EKind::None;
  }
  if(K==EKind::Mug)
  {
   FVector Home,Nw;
   if(!M->Freeform||!M->Freeform->Handling||!M->Freeform->Fatigue||!M->Freeform->Handling->MugWhere(Home,Nw))continue;
   const bool bCoffee=M->Freeform->Handling->Coffee()>0;
   if(!MugMayMove(true,false,FVector::Dist(Home,Nw),bCoffee,!Far(Home)||!Far(Nw),Seen(Home+FVector(0,.08,0))||Seen(Nw+FVector(0,.08,0))))continue;
   MugTarget=Home;MugYaw=Roll(Seed,N,13)*UE_DOUBLE_TWO_PI;
   Place(K,R,N);return Kind!=EKind::None;
  }
  if(K==EKind::Drawer)
  {
   if(!bDrawerAt||!M->Office||!M->Office->Ready()||M->Office->DrawerOpen()||!Far(DrawerAt)||Seen(DrawerAt))continue;
   Place(K,R,N);return Kind!=EKind::None;
  }
  if(K==EKind::Prints)
  {
   if(!LayFromCrumbs(R,Seed,N))continue;
   bool bOk=true;
   for(const FPrint& P:Prints)if(!Far(P.At)||Seen(P.At+FVector(0,.03,0))){bOk=false;break;}
   if(!bOk){Prints.Reset();continue;}
   Place(K,R,N);return Kind!=EKind::None;
  }
 }
 return false;
}

void FS47SaroMoved::Place(EKind K,int32 R,int32 N)
{
 using namespace S47SaroMovedLocal;
 Kind=K;Room=ERoom(R);Night=N;bSeen=false;SeenFor=0;bAfter=false;Until=0;
 const int32 Seed=M->Freeform->Seed();
 if(K==EKind::Chair)
 {
  // turned round on its own spot, a little off square, as if someone had sat in it facing the room
  FS47Obj O=M->Web->ObjAt(ChairNodes[Chair]);
  ChairBase=O.Quaternion();
  Turn=(Roll(Seed,N,5)<.5?-1.:1.)*(2.4+.5*Roll(Seed,N,6));
  O.SetQuaternion(FQuat(FVector(0,1,0),Turn)*ChairBase);
 }
 else if(K==EKind::Drawer)
 {
  if(!M->Office->OpenDrawerUnseen()){Kind=EKind::None;return;}
 }
 else if(K==EKind::Mug)
 {
  if(!M->Freeform->Handling||!M->Freeform->Handling->MugUnseen(MugTarget,MugYaw)){Kind=EKind::None;return;}
 }
 else ShowCards(true);
 if(!bOwn)Done.AddUnique(N); // N-86: the player's own prints are not one of the room's nights
 while(Done.Num()>64)Done.RemoveAt(0);
 UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro moved: %s in %s, night %d (week %d, %d this week), the player out of it %.0f s"),KindId(K),RoomWords(Room),N,WeekOf(N),DoneInWeek(Done,N),Away[FMath::Clamp(R,0,2)]);
 M->RequestAutosave();
}

void FS47SaroMoved::StepSeen(double Dt)
{
 LookT-=Dt;if(LookT>0)return;
 LookT=.1;
 if(!S47SaroMovedLocal::AtSaro(M))return;
 if(Kind==EKind::Mug)
 {
  // taken up before it was seen on the desk: found all the same (it is theirs); the heat starts now
  FVector H,Nw;
  if(M->Freeform&&M->Freeform->Handling&&!M->Freeform->Handling->MugWhere(H,Nw)){bSeen=true;M->Freeform->Handling->MugWarm();M->RequestAutosave();return;}
 }
 const FS47Cam Cam=FS47Cam::Of(M->Player.Get());
 const FVector P=PointOf();
 const bool bNear=InRoom==int32(Room)||FVector::Dist(Cam.Pos,P)<SeeM;
 bool bSees=false;
 if(bNear&&Lit())
 {
  if(Kind==EKind::Prints)
  {
   // on the floor: a little lower in the view than a thing on a desk
   for(const int32 I:{0,Prints.Num()/2,Prints.Num()-1})
   {
    if(!Prints.IsValidIndex(I))continue;
    const FVector A=Prints[I].At+FVector(0,.03,0);
    if(S47Facing(Cam,A,SeeM,38.)&&Clear(Cam.Pos,A)){bSees=true;break;}
   }
  }
  else bSees=S47Facing(Cam,P,SeeM,28.)&&Clear(Cam.Pos,P);
 }
 SeenFor=bSees?SeenFor+.1:FMath::Max(0.,SeenFor-.1);
 if(SeenFor>=.35)Noticed();
}

// GAZE-MORE-20261204: what stands, watched by the shared check (its feet, middle and end for the prints; the thing for a chair or the
// drawer), every tenth of a second; in the dark (no room light, no lamp) nothing is counted. Measured only: StepSeen decides.
namespace S47SaroMovedLocal { FString GazeKey(FS47SaroMoved::EKind K){return FString(TEXT("saro:moved:"))+FS47SaroMoved::KindId(K);} }
void FS47SaroMoved::StepGaze(double Dt)
{
 if(!S47Gaze::MoreOn()||!M->Player)return;
 GazeT+=Dt;if(GazeT<.1)return;
 const double Step=FMath::Min(GazeT,S47Gaze::MaxStep);GazeT=0;
 S47Gaze::FWatcher& W=S47Gaze::Watch(S47SaroMovedLocal::GazeKey(Kind),TEXT("moved"),TEXT("saro"),Night);
 if(!S47SaroMovedLocal::AtSaro(M)||!Lit()){W.Tick(Step,S47Gaze::FSight());return;}
 const FS47Cam Cam=FS47Cam::Of(M->Player.Get());
 TArray<FVector,TInlineAllocator<3>> Pts;
 if(Kind==EKind::Prints){for(const int32 I:{0,Prints.Num()/2,Prints.Num()-1})if(Prints.IsValidIndex(I))Pts.Add(Prints[I].At+FVector(0,.03,0));}
 else Pts.Add(PointOf());
 W.Tick(Step,S47Gaze::SeesScene(M->Web,Cam.Pos,Cam.Forward,Pts,S47Gaze::GlanceDeg,40.,45.));
}

void FS47SaroMoved::Noticed()
{
 using namespace S47SaroMovedLocal;
 bSeen=true;
 FS47FreeformSession* F=M->Freeform.Get();
 const bool bText=Kind!=EKind::Mug; // N-36: found, not told: no toast, no thought, no notebook line, no creak
 if(Kind==EKind::Mug&&F->Handling)F->Handling->MugWarm();
 // a small thing noticed tonight: the night's tally (M1-MEASURE) and the floor's
 FS47Happenings::TellOther(M,TEXT("moved"),FString::Printf(TEXT("%s d%d"),KindId(Kind),Night));
 if(F->Happenings)F->Happenings->FloorNoticed(Night);
 // theatrical: said, thought, the soft hit and the view drawn to it for a moment
 if(bText&&M->UI)M->UI->Toast(SeenText(Kind,Chair,Room,bOwn),6.f);
 if(bText)S47Thoughts::ThinkLine(M,ThoughtOf(Kind,bOwn),TEXT("moved"));
 if(M->FieldRadio)M->FieldRadio->Scare(int32(FS47EncounterSound::EScare::Soft),.55);
 if(!Snap)Snap=MakeShared<FS47CameraMoment>(M);
 {
  FS47CameraSnap S;S.At=PointOf();S.Fov=50;S.In=.35;S.Hold=1.;S.Out=.9;
  FString Why;if(!Snap->Start(S,Why))UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro moved: no snap of the view (%s)"),*Why);
 }
 // the first time ever: one line in the notebook
 const bool bFirstEver=bText&&!bOwn&&!F->HasFinding(FirstKey); // (N-86: the player's own prints are never the first-ever moved line)
 const FString Clock=ClockOf(F->Clock());
 if(bFirstEver&&bText)F->RecordEvidence(FirstKey,bAfter?AfterNoteText(Kind,Chair,Room,Clock,false):NoteText(Kind,Chair,Room,Clock,false));
 // N-86: the player's own prints get their own line, under their own key, and add nothing to their attention
 if(bOwn&&bText){const FString OwnKey=FString::Printf(TEXT("saro_own_prints_d%d"),Night);if(!F->HasFinding(OwnKey))F->RecordEvidence(OwnKey,NoteText(Kind,Chair,Room,Clock,true));}
 // S47SaroDisturbed: a creak at it, a line every night it is found after the first, and a little of their attention
 if(S47SaroDisturbed::On()&&!bOwn)
 {
  const FString Key=S47SaroDisturbed::NoteKey(Night);
  if(bText&&!bFirstEver&&!F->HasFinding(Key))F->RecordEvidence(Key,bAfter?AfterNoteText(Kind,Chair,Room,Clock,false):NoteText(Kind,Chair,Room,Clock,false));
  if(F->Attention)F->Attention->Add(S47SaroDisturbed::AttentionPoints,TEXT("SARO found disturbed"));
  if(bText&&M->Audio)M->Audio->Play(Kind==EKind::Drawer?TEXT("door_creak1"):TEXT("door_creak0"),.14f,S47Three::ToUE(PointOf()),Kind==EKind::Prints?.55f:.68f);
 }
 UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro moved: %s in %s seen at %s, night %d, counted as noticed"),KindId(Kind),RoomWords(Room),*ClockOf(F->Clock()),Night);
 M->RequestAutosave();
}

void FS47SaroMoved::Undo()
{
 using namespace S47SaroMovedLocal;
 if(Kind==EKind::Chair&&bChairsOk&&M&&M->Web)M->Web->ObjAt(ChairNodes[Chair]).SetQuaternion(ChairBase);
 if(Kind==EKind::Prints)ShowCards(false);
 if(Kind==EKind::Mug&&!bSeen&&M&&M->Freeform&&M->Freeform->Handling)M->Freeform->Handling->MugCool(); // never found: the coffee went cold
 // N-36: the mug is the player's own and is not put back; it stays where it stands (only the record of it goes)
 UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro moved: the %s of night %d put back (%s)"),KindId(Kind),Night,bSeen?TEXT("it was seen"):TEXT("never seen"));
 S47Gaze::Close(S47SaroMovedLocal::GazeKey(Kind)); // GAZE-MORE-20261204: its one gaze line ("S47: gaze saro:moved:<kind> ...")
 Kind=EKind::None;Chair=-1;Prints.Reset();bSeen=false;bOwn=false;SeenFor=0;bAfter=false;Until=0;
 if(M)M->RequestAutosave();
}

void FS47SaroMoved::Ensure()
{
 using namespace S47SaroMovedLocal;
 // after a load, or the scene built again: the chair still turned, the prints still there (and only drawn at SARO)
 if(Kind==EKind::Chair&&bChairsOk)
 {
  FS47Obj O=M->Web->ObjAt(ChairNodes[Chair]);
  const FQuat Want=FQuat(FVector(0,1,0),Turn)*ChairBase;
  if(O.Quaternion().AngularDistance(Want)>.01)O.SetQuaternion(Want);
 }
 if(Kind==EKind::Prints)
 {
  const bool bSaro=AtSaro(M);
  if(bSaro&&!bCardsShown)ShowCards(true);
  else if(!bSaro&&bCardsShown)ShowCards(false);
 }
}

UTexture2D* FS47SaroMoved::PrintMap()
{
 if(UTexture2D* T=PrintTex.Get())return T;
 using namespace S47GreyErrand;
 UTexture2D* T=UTexture2D::CreateTransient(PrintMapW,PrintMapH,PF_B8G8R8A8);
 if(!T)return nullptr;
 T->SRGB=false;T->Filter=TF_Bilinear;T->AddressX=TA_Clamp;T->AddressY=TA_Clamp;
 TArray<FColor> Px;Px.SetNumUninitialized(PrintMapW*PrintMapH);
 for(int32 Y=0;Y<PrintMapH;++Y)for(int32 X=0;X<PrintMapW;++X)Px[Y*PrintMapW+X]=BarePrintTexel((X+.5)/PrintMapW,(Y+.5)/PrintMapH);
 void* Data=T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
 FMemory::Memcpy(Data,Px.GetData(),Px.Num()*sizeof(FColor));
 T->GetPlatformData()->Mips[0].BulkData.Unlock();
 T->UpdateResource();
 PrintTex=T;return T;
}

UStaticMeshComponent* FS47SaroMoved::Card(int32 I)
{
 while(Cards.Num()<=I)Cards.Add(nullptr);
 if(UStaticMeshComponent* C=Cards[I].Get())return C;
 AS47Web* W=M&&M->Web?M->Web.Get():nullptr;
 if(!W)return nullptr;
 auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
 auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Trans.M_Web_Lit_Trans"));
 UTexture2D* Map=PrintMap();
 if(!Plane||!Base||!Map)return nullptr;
 // the grey errand's print card (S47GreyErrand): the lit translucent web material, the map linear (a shade), u along +X, v along +Y
 auto* Mat=UMaterialInstanceDynamic::Create(Base,W);
 Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);Mat->SetScalarParameterValue(TEXT("Roughness"),.95f);Mat->SetScalarParameterValue(TEXT("Specular"),.2f);
 Mat->SetScalarParameterValue(TEXT("MapIsLinear"),1);Mat->SetTextureParameterValue(TEXT("MapLinear"),Map);
 Mat->SetScalarParameterValue(TEXT("UseMap"),1);
 Mat->SetVectorParameterValue(TEXT("MapU"),FLinearColor(1,0,0,0));Mat->SetVectorParameterValue(TEXT("MapV"),FLinearColor(0,1,0,0));
 auto* C=NewObject<UStaticMeshComponent>(W,MakeUniqueObjectName(W,UStaticMeshComponent::StaticClass(),FName(TEXT("S47SaroMovedPrint"))));
 C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(W->GetRootComponent());C->SetStaticMesh(Plane);C->SetMaterial(0,Mat);
 C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->SetVisibility(false);C->RegisterComponent();
 Cards[I]=C;return C;
}

void FS47SaroMoved::ShowCards(bool bOn)
{
 if(!bOn||Kind!=EKind::Prints)
 {
  for(const TWeakObjectPtr<UStaticMeshComponent>& C:Cards)if(UStaticMeshComponent* X=C.Get())X->SetVisibility(false);
  bCardsShown=false;return;
 }
 if(!M||!M->Web)return;
 for(int32 I=0;I<Prints.Num();++I)if(UStaticMeshComponent* C=Card(I))
 {
  const FPrint& P=Prints[I];
  const FVector Fw=S47Three::DirToUE(FVector(FMath::Sin(P.Heading),0,FMath::Cos(P.Heading))).GetSafeNormal2D();
  // the card's local -Y is the toe
  C->SetWorldLocationAndRotation(S47Three::ToUE(P.At),FRotationMatrix::MakeFromYZ(-Fw,FVector::UpVector).Rotator());
  C->SetWorldScale3D(FVector(S47GreyErrand::PrintCardWideM,S47GreyErrand::PrintCardLongM*P.Long,1.));
  if(auto* Mid=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0))){Mid->SetVectorParameterValue(TEXT("Color"),S47SaroMovedLocal::Dust);Mid->SetScalarParameterValue(TEXT("Opacity"),float(P.Fade));}
  C->SetVisibility(true);
 }
 for(int32 I=Prints.Num();I<Cards.Num();++I)if(UStaticMeshComponent* C=Cards[I].Get())C->SetVisibility(false);
 bCardsShown=true;
}

void FS47SaroMoved::Step(double Dt,TFunctionRef<bool()> QuietNow,bool bBusy)
{
 using namespace S47SaroMovedLocal;
 if(!FMath::IsFinite(Dt)||Dt<=0||!Live())return;
 CacheScene();
 if(S47SaroVisited::On())StepHere(Dt,bBusy); // TOM-1127-10: someone was here (its own switch, whatever s47.horror.Moved says)
 if(!On()){if(Kind!=EKind::None)Undo();return;}
 FS47FreeformSession* F=M->Freeform.Get();
 const double Clock=F->Clock();
 const int32 N=FS47FreeformSession::NightOf(Clock);
 TrackRooms(Dt);
 EnsureT-=Dt;
 if(EnsureT<=0)
 {
  EnsureT=1;
  // the next shift day (from 08:00): what still stands is put back where nobody sees it
  // (one laid after a visit: by the next evening, S47SaroDisturbed::RestoreAt)
  if(Kind!=EKind::None&&(bAfter?Clock>=Until:N>Night)){if(!LookingAtPlaced())Undo();}
  else if(Kind!=EKind::None)Ensure();
  if(!bDrawerAt&&M->Office&&M->Office->Ready())
  {
   const FS47Obj D=M->Office->Object(TEXT("office:drawer"));
   const FBox B=D?D.WorldBox():FBox(ForceInit);
   if(B.IsValid){DrawerAt=B.GetCenter();bDrawerAt=true;}
  }
 }
 if(Kind!=EKind::None&&!bSeen)StepSeen(Dt);
 if(Kind!=EKind::None)StepGaze(Dt); // GAZE-MORE-20261204 (s47.gaze.More)
 if(S47SaroDisturbed::On())StepOwed(Dt,bBusy); // a visit at SARO owes one (S47SaroDisturbed)
 // one a night, never with something else of the night under way
 if(bBusy||Kind!=EKind::None||Done.Contains(N))return;
 // S47SaroDisturbed: never before night 4, never the night after one
 if(S47SaroDisturbed::On()&&!EveryNight()&&!S47SaroDisturbed::AnyMay(N,S47SaroDisturbed::LastOf(Done)))return;
 TryT-=Dt;if(TryT>0)return;
 TryT=.5;
 if(!QuietNow())return;
 const int32 Seed=F->Seed();
 if(DrawNight!=N)
 {
  DrawNight=N;
  const int32 This=DoneInWeek(Done,N);
  bDrawTonight=EveryNight()||Tonight(Seed,N,This,F->QuietNight(N));
  UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro moved: night %d draw %d (week %d, %d of %d this week)"),N,bDrawTonight?1:0,WeekOf(N),This,WeekBudget(WeekOf(N)));
 }
 if(!bDrawTonight||!AtSaro(M))return;
 if(!EveryNight()&&!HourFits(N,FS47Happenings::NightHour(Clock)))return;
 const double Wait=EveryNight()?5.:AwayFor(Seed,N);
 // the room left last first
 int32 Order[3]={0,1,2};
 for(int32 A=0;A<3;++A)for(int32 B=A+1;B<3;++B)if(Away[Order[B]]<Away[Order[A]])Swap(Order[A],Order[B]);
 for(const int32 R:Order)if(bBeen[R]&&R!=InRoom&&Away[R]>=Wait&&TryPlace(R,Seed,N))return;
}

// ---------------------------------------------------------------- S47SaroDisturbed: after a visit at SARO
void FS47SaroMoved::StepOwed(double Dt,bool bBusy)
{
 using namespace S47SaroMovedLocal;
 FS47FreeformSession* F=M->Freeform.Get();
 const int32 N=FS47FreeformSession::NightOf(F->Clock());
 // A visit at SARO is over (FS47Attention counts it at its end, whatever came of it): one is owed. The count is read once first.
 if(F->Attention)
 {
  const int32 V=F->Attention->Visits();
  if(SeenVisits<0||V<SeenVisits)SeenVisits=V;
  else if(V>SeenVisits&&!F->Attention->Visiting())
  {
   SeenVisits=V;Owed=N;bOwedDev=false;OwedT=0;
   UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro disturbed: a visit at SARO on night %d is over, one is owed (the last laid on night %d)"),N,S47SaroDisturbed::LastOf(Done));
   M->RequestAutosave();
  }
 }
 // at SARO, out of its rooms, on foot: coming back from the yard or from town
 OutFor=AtSaro(M)&&InRoom<0&&M->World&&!M->World->bDriving?OutFor+Dt:0.;
 if(Owed<=0)return;
 if(N>Owed+1&&!bOwedDev){UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro disturbed: the visit of night %d owed nothing past the next night"),Owed);Owed=0;M->RequestAutosave();return;}
 if(bBusy||Kind!=EKind::None||(F->Taken&&F->Taken->Busy())||(F->Attention&&F->Attention->Visiting())||!AtSaro(M))return;
 if(!bOwedDev&&OutFor<S47SaroDisturbed::AwayFor)return;
 OwedT-=Dt;if(OwedT>0)return;
 OwedT=.5;
 TryOwed(false);
}

bool FS47SaroMoved::TryOwed(bool bAsleep)
{
 using namespace S47SaroMovedLocal;
 FS47FreeformSession* F=M->Freeform.Get();
 const double Clock=F->Clock();
 const int32 Seed=F->Seed(),N=FS47FreeformSession::NightOf(Clock);
 if(!bOwedDev&&(Done.Contains(N)||!S47SaroDisturbed::After(Seed,Owed,N,S47SaroDisturbed::LastOf(Done))))
 {
  UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro disturbed: the visit of night %d leaves nothing on night %d (week %d, the last on night %d)"),Owed,N,WeekOf(N),S47SaroDisturbed::LastOf(Done));
  Owed=0;M->RequestAutosave();return false;
 }
 // The console's room or the hall first (the chair, the drawer, or the prints to the console), the records room last; never the room
 // the player is in unless they slept.
 int32 Order[3]={int32(ERoom::Control),int32(ERoom::Corridor),int32(ERoom::Records)};
 if(Roll(Seed,FMath::Max(1,Owed),11)<.4)Swap(Order[0],Order[1]);
 for(const int32 R:Order)
 {
  if(!bAsleep&&R==InRoom)continue;
  bOwedPlace=true;const bool bPlaced=TryPlace(R,Seed,N,bAsleep);bOwedPlace=false;
  if(!bPlaced)continue;
  bAfter=true;Until=S47SaroDisturbed::RestoreAt(Clock);
  UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro disturbed: after the visit of night %d, %s in %s%s, put back from %s on day %d"),Owed,KindId(Kind),RoomWords(Room),bAsleep?TEXT(" while the player slept"):TEXT(""),*ClockOf(Until),int32(Until/86400.)+1);
  Owed=0;bOwedDev=false;M->RequestAutosave();
  return true;
 }
 return false; // still owed: the next try
}

void FS47SaroMoved::Slept()
{
 if(!S47SaroDisturbed::On()||Owed<=0||Kind!=EKind::None||!Live())return;
 CacheScene();
 if(!S47SaroMovedLocal::AtSaro(M))return;
 TryOwed(true);
}

void FS47SaroMoved::NoteExternalOwed(int32 InNight)
{
 if(!S47SaroDisturbed::On()||InNight<=0)return;
 if(InNight>Owed){Owed=InNight;bOwedDev=false;OwedT=0;}
}

FString FS47SaroMoved::DevDisturb()
{
 using namespace S47SaroMovedLocal;
 if(!Live())return TEXT("Freeform in play only");
 CacheScene();
 if(!AtSaro(M))return TEXT("At SARO only: come back to the station and try again");
 if(Kind!=EKind::None)Undo();
 Owed=FS47FreeformSession::NightOf(M->Freeform->Clock());bOwedDev=true;OwedT=0;
 if(TryOwed(false))return FString::Printf(TEXT("Laid: %s in %s. Go and look, with the room lit or the lamp on."),KindId(Kind),RoomWords(Room));
 return TEXT("Owed tonight: it is laid as soon as you are out of a SARO room and not looking at what it would move.");
}

// ---------------------------------------------------------------- FELT-0212 slice A: the night operator's chair, the prints under the desk
bool FS47SaroMoved::ConsoleChairFloor(int32 C,FVector& Out)
{
 if(!Live()||C<0||C>2)return false;
 CacheScene();
 if(!bChairsOk)return false;
 Out=ChairAt(C)-FVector(0,.55,0);
 return true;
}

bool FS47SaroMoved::TurnChairUnseen(int32 C)
{
 if(!On()||!Live()||Kind!=EKind::None||C<0||C>2)return false;
 CacheScene();
 if(!bChairsOk||!S47SaroMovedLocal::AtSaro(M))return false;
 // nobody near to see it turn: never in the control room or within reach of the chair, never looked at
 const FVector At=ChairAt(C);
 if(RoomAt(M->Player->Pos)==int32(ERoom::Control)||FVector2D::Distance(FVector2D(M->Player->Pos.X,M->Player->Pos.Z),FVector2D(At.X,At.Z))<NearM)return false;
 const double Clock=M->Freeform->Clock();
 Chair=C;Place(EKind::Chair,int32(ERoom::Control),FS47FreeformSession::NightOf(Clock));
 if(Kind!=EKind::Chair)return false;
 bAfter=true;Until=S47SaroDisturbed::RestoreAt(Clock);
 UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro moved: the night operator's chair (%d) turned, put back from %s"),C,*S47SaroMovedLocal::ClockOf(Until));
 M->RequestAutosave();
 return true;
}

bool FS47SaroMoved::LayPrintsAt(const FVector& Seat,const FVector& Toward,double LongM,int32 Most,ERoom AtRoom,bool bOwnPrints)
{
 if(!On()||!Live()||Kind!=EKind::None)return false;
 CacheScene();
 if(!S47SaroMovedLocal::AtSaro(M))return false;
 FVector2D Dir(Toward.X-Seat.X,Toward.Z-Seat.Z);
 if(!Dir.Normalize())Dir=FVector2D(0,-1);
 const FVector2D Side(-Dir.Y,Dir.X);
 // From under the desk to the seat and a step past it, small and close together: someone stood where the player's feet were.
 const double Back=FMath::Clamp(LongM,.3,3.)-.15; // (.75 by default: the night operator's)
 const FVector2D From=FVector2D(Seat.X,Seat.Z)+Dir*Back,To=FVector2D(Seat.X,Seat.Z)-Dir*.15;
 const double Len=FVector2D::Distance(From,To);
 const int32 Seed=M->Freeform->Seed(),N=FS47FreeformSession::NightOf(M->Freeform->Clock());
 FRandomStream Rs(int32(uint32(Seed)*2654435761U^uint32(N)*40503U^0x4C49U)&0x7fffffff);
 Prints.Reset();
 const double Heading=FMath::Atan2(-Dir.X,-Dir.Y);
 bool bLeft=Rs.FRand()<.5f;
 const int32 Cap=FMath::Clamp(Most,4,int32(MaxPrints));
 for(double D=.05;D<=Len&&Prints.Num()<Cap;D+=Rs.FRandRange(.17f,.23f))
 {
  const FVector2D Foot=From+(To-From)*(D/Len)+Side*((bLeft?1.:-1.)*Rs.FRandRange(.05f,.075f));
  FPrint P;P.At=FVector(Foot.X,Seat.Y+.004,Foot.Y);
  P.Heading=Heading+FMath::DegreesToRadians((bLeft?-1.:1.)*Rs.FRandRange(4.f,11.f));
  P.Fade=Rs.FRandRange(.36f,.52f);P.Long=Rs.FRandRange(.86f,1.f);
  Prints.Add(P);bLeft=!bLeft;
 }
 if(Prints.Num()<4){Prints.Reset();return false;}
 const double Clock=M->Freeform->Clock();
 bOwn=bOwnPrints; // (before Place: the player's own are kept out of the week's moved nights)
 Place(EKind::Prints,int32(AtRoom<ERoom::Num?AtRoom:ERoom::Control),N);
 if(Kind!=EKind::Prints){bOwn=false;return false;}
 bAfter=true;Until=S47SaroDisturbed::RestoreAt(Clock);
 UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro moved: %d prints %s, put back from %s"),Prints.Num(),Room==ERoom::Control?TEXT("under the desk where the player sat"):TEXT("in the hall, to the door"),*S47SaroMovedLocal::ClockOf(Until));
 M->RequestAutosave();
 return true;
}

// ---------------------------------------------------------------- TOM-1127-10: someone was here (S47SaroVisited)
namespace S47SaroVisitedLocal
{
 const TCHAR* const Lights[4]={TEXT("control"),TEXT("corridor"),TEXT("records"),TEXT("office")};
 const TCHAR* const Doors[5]={TEXT("south"),TEXT("records"),TEXT("east"),TEXT("exit"),TEXT("lab")};
 const TCHAR* const FirstKey=TEXT("saro_here_first");
}
int32 S47SaroVisited::LightCount(){return 4;}
const TCHAR* S47SaroVisited::LightId(int32 I){return S47SaroVisitedLocal::Lights[FMath::Clamp(I,0,3)];}
int32 S47SaroVisited::DoorCount(){return 5;}
const TCHAR* S47SaroVisited::DoorId(int32 I){return S47SaroVisitedLocal::Doors[FMath::Clamp(I,0,4)];}
bool S47SaroVisited::OuterDoor(const FString& Id){return Id==TEXT("east")||Id==TEXT("exit")||Id==TEXT("lab");}
int32 S47SaroVisited::WeekBudget(int32 Week){return Week<=1?1:Week==2?2:Week==3?3:4;}
double S47SaroVisited::ChanceFor(int32 Week){return Week<=1?.25:Week==2?.35:Week==3?.5:.6;}
bool S47SaroVisited::HourFits(double NightHour){return NightHour>=FromHour&&NightHour<UntilHour;}
bool S47SaroVisited::Draw(int32 Seed,int32 N,int32 Return,const TArray<int32>& Nights,bool bCalm)
{
 if(N<FirstNight||bCalm||Nights.Contains(N))return false;
 const int32 W=FS47SaroMoved::WeekOf(N);
 if(W<=2&&Nights.Contains(N-1))return false;
 if(FS47SaroMoved::DoneInWeek(Nights,N)>=WeekBudget(W))return false;
 return FS47SaroMoved::Roll(Seed,N,uint32(100+FMath::Max(0,Return)%997))<ChanceFor(W);
}
int32 S47SaroVisited::HowMany(int32 Seed,int32 N,int32 Return)
{
 const int32 W=FS47SaroMoved::WeekOf(N);
 if(W<=1)return 1;
 return FS47SaroMoved::Roll(Seed,N,uint32(1200+FMath::Max(0,Return)%997))<(W==2?.3:.5)?2:1;
}
bool S47SaroVisited::TensionHolds(bool bMeterTonight,bool bPeak){return bMeterTonight&&bPeak;}
bool S47SaroVisited::MayFlipDoor(const FString& Id,bool bWas,bool bNow,bool bLocked,bool bSwinging,bool bNear,bool bSeen)
{
 bool bKnown=false;
 for(int32 I=0;I<DoorCount();++I)bKnown|=Id==DoorId(I);
 if(!bKnown||bWas!=bNow||bLocked||bSwinging||bNear||bSeen)return false;
 // an outer door only shut (someone went out and pulled it to), never opened: what comes at night keeps to the doors as they are
 return !OuterDoor(Id)||bNow;
}
bool S47SaroVisited::MayFlipLight(bool bWas,bool bNow,bool bEventLit,bool bPower,bool bPlayerIn,bool bNear,bool bSeen)
{
 return bWas==bNow&&!bEventLit&&bPower&&!bPlayerIn&&!bNear&&!bSeen;
}
bool S47SaroVisited::Needed(bool bDoor,const FString& Id,const TArray<FString>& Open,bool bDeveloping)
{
 // the words that name what each thing serves (the room, its desks, the way through it)
 static const TArray<const TCHAR*> Control={TEXT("control room"),TEXT("console"),TEXT(" PC"),TEXT("TRACKING"),TEXT("RECEIVER"),TEXT("OPS"),TEXT("telex"),TEXT("printer")};
 static const TArray<const TCHAR*> Hall={TEXT("corridor"),TEXT("hall"),TEXT("operations"),TEXT("office"),TEXT("drawer"),TEXT("dresser"),TEXT("cot")};
 static const TArray<const TCHAR*> Records={TEXT("records"),TEXT("archive"),TEXT("binder"),TEXT("file")};
 static const TArray<const TCHAR*> Office={TEXT("operations"),TEXT("office"),TEXT("drawer"),TEXT("dresser"),TEXT("bench"),TEXT("calibration")};
 static const TArray<const TCHAR*> Lab={TEXT("lab"),TEXT("darkroom"),TEXT("photo"),TEXT("film"),TEXT("develop"),TEXT("negative")};
 static const TArray<const TCHAR*> ArrayWords={TEXT("service door"),TEXT("array"),TEXT("antenna"),TEXT("dish"),TEXT("drive"),TEXT("relay"),TEXT("S-")};
 static const TArray<const TCHAR*> Entrance={TEXT("entrance"),TEXT("mailbox"),TEXT("visitor"),TEXT("ramp")};
 // a short word or a desk's (" PC", "OPS", "S-") as written; the rest whatever the case
 const auto Any=[&Open](const TArray<const TCHAR*>& Set)
 {
  for(const FString& Line:Open)for(const TCHAR* W:Set)
   if(Line.Contains(W,FCString::Strlen(W)<=3||W[0]==TEXT(' ')?ESearchCase::CaseSensitive:ESearchCase::IgnoreCase))return true;
  return false;
 };
 if(bDeveloping&&(!bDoor||Id==TEXT("lab")))return true;
 if(bDoor)
 {
  if(Id==TEXT("records"))return Any(Records);
  if(Id==TEXT("south"))return Any(Hall)||Any(Records)||Any(Office);
  if(Id==TEXT("east"))return Any(ArrayWords);
  if(Id==TEXT("exit"))return Any(Entrance);
  return Any(Lab);
 }
 if(Id==TEXT("control"))return Any(Control);
 if(Id==TEXT("corridor"))return Any(Hall)||Any(Records)||Any(Office);
 if(Id==TEXT("records"))return Any(Records);
 return Any(Office);
}
FString S47SaroVisited::ThingWords(bool bDoor,const FString& Id)
{
 if(bDoor)return Id==TEXT("south")?TEXT("corridor door"):Id==TEXT("records")?TEXT("records room door"):Id==TEXT("east")?TEXT("service door"):Id==TEXT("exit")?TEXT("entrance door"):TEXT("lab door");
 return Id==TEXT("corridor")?TEXT("corridor light"):Id==TEXT("records")?TEXT("records room light"):Id==TEXT("office")?TEXT("operations room light"):TEXT("control room light");
}
FString S47SaroVisited::SeenText(bool bDoor,const FString& Id,bool bTo)
{
 const FString What=ThingWords(bDoor,Id);
 if(bDoor)return bTo?FString::Printf(TEXT("The %s is standing open. It was shut when you went out."),*What):FString::Printf(TEXT("The %s is shut. You left it open."),*What);
 return bTo?FString::Printf(TEXT("The %s is on. You left it off."),*What):FString::Printf(TEXT("The %s is off. You left it on."),*What);
}
FString S47SaroVisited::NoteText(bool bDoor,const FString& Id,bool bTo,const FString& Clock)
{
 // the finding first: the notebook names an entry by its first sentence (FS47FreeformSession::RecordEvidence, up to 60 letters)
 const FString What=ThingWords(bDoor,Id);
 const FString First=bDoor?FString::Printf(TEXT("The %s %s when I came back."),*What,bTo?TEXT("stood open"):TEXT("was shut"))
  :FString::Printf(TEXT("The %s was %s when I came back."),*What,bTo?TEXT("on"):TEXT("off"));
 return FString::Printf(TEXT("%s SARO, %s. I had left it the other way. There is nobody else at the station."),*First,*Clock);
}
const TCHAR* S47SaroVisited::ThoughtOf(bool bDoor,bool bTo)
{
 if(bDoor)return bTo?TEXT("That was shut."):TEXT("I left that open.");
 return bTo?TEXT("I left that off."):TEXT("I left that on.");
}

bool FS47SaroMoved::HereNow(bool bDoor,const FString& Id,bool& bOut) const
{
 if(bDoor)
 {
  if(!M||!M->Web)return false;
  const TMap<FString,bool> All=M->Web->DoorStates();
  const bool* B=All.Find(Id);
  if(!B||M->Web->DoorAreaOf(Id)!=TEXT("saro"))return false;
  bOut=*B;return true;
 }
 if(!M||!M->RoomLights)return false;
 bOut=M->RoomLights->ManualEnabled(Id);return true;
}

FVector FS47SaroMoved::HereAt(bool bDoor,const FString& Id) const
{
 if(bDoor)
 {
  const FString Item=M->Web->DoorItemOf(Id);
  return Item.IsEmpty()?FVector::ZeroVector:S47Three::ToThree(M->Web->PropLocation(Item));
 }
 // a room's middle at eye height (the operations room: its switch, on its wall)
 const double Eye=M->Player?M->Player->FloorY+1.6:1.6;
 for(int32 I=0;I<3;++I)
 {
  static const TCHAR* const Names[3]={TEXT("control"),TEXT("corridor"),TEXT("records")};
  if(Id==Names[I]&&bRooms&&Rooms[I].bValid)return FVector((Rooms[I].MinX+Rooms[I].MaxX)*.5,Eye,(Rooms[I].MinZ+Rooms[I].MaxZ)*.5);
 }
 return M->RoomLights?M->RoomLights->InteractionPoint(Id):FVector::ZeroVector;
}

void FS47SaroMoved::HereSnap()
{
 using namespace S47SaroVisitedLocal;
 for(const TCHAR* L:Lights){bool B=false;if(HereNow(false,L,B))HereLights.Add(L,B);}
 for(const TCHAR* D:Doors){bool B=false;if(HereNow(true,D,B))HereDoors.Add(D,B);}
}

void FS47SaroMoved::StepHere(double Dt,bool bBusy)
{
 using namespace S47SaroMovedLocal;
 FS47FreeformSession* F=M->Freeform.Get();
 const double Clock=F->Clock();
 const int32 N=FS47FreeformSession::NightOf(Clock),Seed=F->Seed();
 const bool bIn=S47SaroSave::InStation(M);
 if(bIn)
 {
  // inside: the look as they leave it, a few times a second (not while one is owed: that is still measured against how they left)
  HereSnapT-=Dt;
  if(HereSnapT<=0&&!bHerePend){HereSnapT=.25;HereSnap();}
  if(!bHereIn&&bHerePend)HereBackIn=0;
  if(bHerePend)HereBackIn+=Dt;
  bHereLeft=false;
 }
 else if(bHereIn)
 {
  // out of the building: what they left is the last look; a new departure lets go of what was turned before
  bHereLeft=true;HereAway=0;HereFlips.Reset();bHerePend=false;HereSeenFor=0;
  ++HereReturns;
  UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro here: left the building (lights %d, doors %d looked at), departure %d"),HereLights.Num(),HereDoors.Num(),HereReturns);
  M->RequestAutosave();
 }
 bHereIn=bIn;
 if(!bIn&&bHereLeft)
 {
  HereAway+=Dt;
  // gone from SARO's ground altogether (a drive to town, the land): long enough away, however short the trip's play
  if(!AtSaro(M)&&!bHereDev)HereAway=FMath::Max(HereAway,S47SaroVisited::AwayMin);
 }
 // back at SARO after long enough away: the night's dice, once per departure
 if(bHereLeft&&!bHerePend&&AtSaro(M)&&HereAway>=(bHereDev?5.:S47SaroVisited::AwayMin)&&(!HereLights.IsEmpty()||!HereDoors.IsEmpty()))
 {
  bHereLeft=false;
  const bool bHour=S47SaroVisited::HourFits(FS47Happenings::NightHour(Clock));
  const bool bDraw=bHereDev||(bHour&&S47SaroVisited::Draw(Seed,N,HereReturns,HereNights,F->QuietNight(N)));
  if(bDraw){bHerePend=true;HereCount=bHereDev?2:S47SaroVisited::HowMany(Seed,N,HereReturns);HereBackIn=0;HereTryT=0;}
  UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro here: back after %.0f s away, night %d %s: %s"),HereAway,N,*ClockOf(Clock),
   bDraw?*FString::Printf(TEXT("%d owed%s"),HereCount,bHereDev?TEXT(" (F10)"):TEXT("")):bHour?TEXT("nothing tonight (the dice, the week or the night before)"):TEXT("nothing (not between 18:00 and 07:00)"));
  bHereDev=false;
  if(bDraw)M->RequestAutosave();
 }
 if(bHerePend)
 {
  if(bIn&&HereBackIn>S47SaroVisited::BackInFor)
  {
   UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro here: let go, back inside %.0f s with no moment out of sight"),HereBackIn);
   bHerePend=false;M->RequestAutosave();
  }
  else if(AtSaro(M)&&!bBusy&&!(F->Taken&&F->Taken->Busy())&&!(F->Attention&&F->Attention->Visiting())&&!(Kind!=EKind::None&&!bSeen))
  {
   // a quiet beat: never on top of the meter's peak tonight (TENSION-20261127)
   const bool bMeter=S47Tension::MeterOn()&&M->Rhythm&&M->Rhythm->TensionNow().Night==N;
   const bool bPeak=bMeter&&M->Rhythm->TensionNow().Phase==S47Tension::EPhase::Peak;
   HereTryT-=Dt;
   if(!S47SaroVisited::TensionHolds(bMeter,bPeak)&&HereTryT<=0){HereTryT=.5;HereLay(N,Seed);}
  }
 }
 if(!HereFlips.IsEmpty())HereSee(Dt);
}

bool FS47SaroMoved::HereLay(int32 N,int32 Seed)
{
 using namespace S47SaroVisitedLocal;
 // every thing that may be turned now, in the seed's order; the first HereCount of them
 struct FCand{bool bDoor;FString Id;bool bTo;double Key;};
 TArray<FCand> Cands;
 const bool bPower=M->Freeform->HasPowerForReactiveLight();
 // tonight's open work (review 27 Nov): the open tasks, the objective and its NOW row; a print in the developer
 TArray<FString> Open;
 for(const FS47Task& Tk:M->Freeform->Tasks())if(!Tk.bDone)Open.Add(Tk.Text);
 Open.Add(M->Freeform->Objective());Open.Add(M->Freeform->ObjectiveRow());
 const bool bDeveloping=M->Freeform->Darkroom&&M->Freeform->Darkroom->PrintAtRisk();
 const FVector2D Feet(M->Player->Pos.X,M->Player->Pos.Z);
 int32 Salt=0;
 for(const TPair<FString,bool>& L:HereLights)
 {
  ++Salt;
  bool bNow=false;
  if(!HereNow(false,L.Key,bNow)||!M->RoomLights)continue;
  const FVector At=HereAt(false,L.Key);
  const bool bEvent=M->RoomLights->RoomEnabled(L.Key)!=bNow;
  const bool bNear=FVector2D::Distance(Feet,FVector2D(At.X,At.Z))<S47SaroVisited::NearM;
  if(!S47SaroVisited::MayFlipLight(L.Value,bNow,bEvent,bPower,M->RoomLights->PlayerInRoom(L.Key),bNear,Looking(At)))continue;
  if(S47SaroVisited::Needed(false,L.Key,Open,bDeveloping))continue;
  Cands.Add({false,L.Key,!bNow,Roll(Seed,N,uint32(300+Salt+HereReturns*13))});
 }
 // a door only while the player is out of the building: never one of the room they stand in
 const bool bInside=S47SaroSave::InStation(M);
 for(const TPair<FString,bool>& D:HereDoors)
 {
  ++Salt;
  if(bInside)continue;
  bool bNow=false;
  if(!HereNow(true,D.Key,bNow))continue;
  const FString Item=M->Web->DoorItemOf(D.Key);
  const bool bLocked=S47SaroLocks::IsLocked(Item)||S47SaroLocks::IsLocked(D.Key);
  const FVector At=HereAt(true,D.Key);
  if(At.IsNearlyZero())continue;
  const bool bNear=FVector2D::Distance(Feet,FVector2D(At.X,At.Z))<S47SaroVisited::DoorNearM;
  if(!S47SaroVisited::MayFlipDoor(D.Key,D.Value,bNow,bLocked,M->Web->IsDoorSwinging(Item),bNear,Looking(At)))continue;
  if(S47SaroVisited::Needed(true,D.Key,Open,bDeveloping))continue;
  Cands.Add({true,D.Key,!bNow,Roll(Seed,N,uint32(300+Salt+HereReturns*13))});
 }
 if(Cands.IsEmpty())return false;
 Cands.Sort([](const FCand& A,const FCand& B){return A.Key<B.Key;});
 HereFlips.Reset();
 for(int32 I=0;I<Cands.Num()&&HereFlips.Num()<HereCount;++I)
 {
  const FCand& C=Cands[I];
  if(C.bDoor)M->Web->SetDoorOpen(C.Id,C.bTo,true);
  else if(!M->RoomLights->SetQuietly(C.Id,C.bTo))continue;
  FHereFlip X;X.bDoor=C.bDoor;X.Id=C.Id;X.bTo=C.bTo;HereFlips.Add(X);
  UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro here: the %s %s while the player was away (night %d, week %d, %d this week)"),*S47SaroVisited::ThingWords(C.bDoor,C.Id),
   C.bDoor?(C.bTo?TEXT("opened"):TEXT("shut")):(C.bTo?TEXT("switched on"):TEXT("switched off")),N,WeekOf(N),DoneInWeek(HereNights,N)+1);
 }
 if(HereFlips.IsEmpty())return false;
 bHerePend=false;HereSeenFor=0;
 HereNights.AddUnique(N);
 while(HereNights.Num()>64)HereNights.RemoveAt(0);
 M->RequestAutosave();
 return true;
}

void FS47SaroMoved::HereSee(double Dt)
{
 HereLookT-=Dt;if(HereLookT>0)return;
 HereLookT=.1;
 if(!S47SaroMovedLocal::AtSaro(M)||!S47SaroSave::InStation(M))return;
 const FS47Cam Cam=FS47Cam::Of(M->Player.Get());
 int32 Seen=-1;
 for(int32 I=HereFlips.Num()-1;I>=0;--I)
 {
  FHereFlip& X=HereFlips[I];
  bool bNow=false;
  // changed back by the player (or by something else) before it was seen: nothing more to notice
  if(!HereNow(X.bDoor,X.Id,bNow)||bNow!=X.bTo){HereFlips.RemoveAt(I);continue;}
  if(X.bSeen)continue;
  const FVector At=HereAt(X.bDoor,X.Id);
  const bool bSees=(!X.bDoor&&M->RoomLights&&M->RoomLights->PlayerInRoom(X.Id))||(S47Facing(Cam,At,S47SaroVisited::SeeM,X.bDoor?28.:38.)&&Clear(Cam.Pos,At));
  if(bSees)Seen=I;
 }
 HereSeenFor=Seen>=0?HereSeenFor+.1:FMath::Max(0.,HereSeenFor-.1);
 if(Seen>=0&&HereSeenFor>=.35){HereSeenFor=0;HereNoticed(Seen);}
}

void FS47SaroMoved::HereNoticed(int32 I)
{
 using namespace S47SaroMovedLocal;
 FHereFlip& X=HereFlips[I];
 X.bSeen=true;
 FS47FreeformSession* F=M->Freeform.Get();
 const int32 N=FS47FreeformSession::NightOf(F->Clock());
 const FString Clock=ClockOf(F->Clock());
 // the first of a laying that is seen says it; the other (when two were turned) is only logged
 bool bFirstOfThese=true;
 for(int32 J=0;J<HereFlips.Num();++J)bFirstOfThese&=J==I||!HereFlips[J].bSeen;
 if(bFirstOfThese)
 {
  FS47Happenings::TellOther(M,TEXT("moved"),FString::Printf(TEXT("here %s %s d%d"),X.bDoor?TEXT("door"):TEXT("light"),*X.Id,N));
  if(F->Happenings)F->Happenings->FloorNoticed(N);
  if(M->UI)M->UI->Toast(S47SaroVisited::SeenText(X.bDoor,X.Id,X.bTo),6.f);
  S47Thoughts::ThinkLine(M,S47SaroVisited::ThoughtOf(X.bDoor,X.bTo),TEXT("moved"));
  if(!F->HasFinding(S47SaroVisitedLocal::FirstKey))F->RecordEvidence(S47SaroVisitedLocal::FirstKey,S47SaroVisited::NoteText(X.bDoor,X.Id,X.bTo,Clock));
  HereTold=N;
 }
 UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro here: the %s seen at %s, night %d, counted as noticed"),*S47SaroVisited::ThingWords(X.bDoor,X.Id),*Clock,N);
 M->RequestAutosave();
}

FString FS47SaroMoved::DevHere()
{
 if(!Live())return TEXT("Freeform in play only");
 bHereDev=true;
 return S47SaroSave::InStation(M)?TEXT("Owed: leave the building, stay out a few seconds and come back; one or two lights or doors will not be as you left them.")
  :TEXT("Owed: go into the building and out again, then come back; one or two lights or doors will not be as you left them.");
}

S47J::FObj FS47SaroMoved::HereSave() const
{
 const auto O=S47J::New();
 if(!HereLights.IsEmpty()){const auto L=S47J::New();for(const TPair<FString,bool>& X:HereLights)S47J::Set(L,*X.Key,X.Value);S47J::Set(O,TEXT("lights"),L);}
 if(!HereDoors.IsEmpty()){const auto D=S47J::New();for(const TPair<FString,bool>& X:HereDoors)S47J::Set(D,*X.Key,X.Value);S47J::Set(O,TEXT("doors"),D);}
 if(bHereIn)S47J::Set(O,TEXT("in"),true);
 if(bHereLeft){S47J::Set(O,TEXT("left"),true);S47J::Set(O,TEXT("away"),HereAway);}
 if(HereReturns>0)S47J::Set(O,TEXT("returns"),HereReturns);
 if(bHerePend){S47J::Set(O,TEXT("owed"),HereCount);S47J::Set(O,TEXT("backIn"),HereBackIn);}
 if(HereTold>0)S47J::Set(O,TEXT("told"),HereTold);
 if(!HereNights.IsEmpty()){TArray<double> V;for(const int32 X:HereNights)V.Add(X);S47J::Set(O,TEXT("nights"),V);}
 if(!HereFlips.IsEmpty())
 {
  TArray<FString> V;
  for(const FHereFlip& X:HereFlips)V.Add(FString::Printf(TEXT("%s:%s:%d:%d"),X.bDoor?TEXT("d"):TEXT("l"),*X.Id,X.bTo?1:0,X.bSeen?1:0));
  S47J::Set(O,TEXT("turned"),V);
 }
 return O;
}

void FS47SaroMoved::HereBegin(const S47J::FObj& Saved)
{
 using namespace S47SaroVisitedLocal;
 HereLights.Reset();HereDoors.Reset();HereNights.Reset();HereFlips.Reset();
 bHereIn=bHereLeft=bHerePend=bHereDev=false;HereAway=HereBackIn=HereSnapT=HereTryT=HereLookT=HereSeenFor=0;HereReturns=HereCount=HereTold=0;
 if(!Saved.IsValid())return;
 const S47J::FObj L=S47J::Obj(Saved,TEXT("lights")),D=S47J::Obj(Saved,TEXT("doors"));
 for(const TCHAR* K:Lights)if(S47J::Has(L,K))HereLights.Add(K,S47J::Bool(L,K));
 for(const TCHAR* K:Doors)if(S47J::Has(D,K))HereDoors.Add(K,S47J::Bool(D,K));
 bHereIn=S47J::Bool(Saved,TEXT("in"));
 bHereLeft=S47J::Bool(Saved,TEXT("left"));
 HereAway=bHereLeft?FMath::Clamp(S47J::Num(Saved,TEXT("away")),0.,1e7):0.;
 if(!FMath::IsFinite(HereAway))HereAway=0;
 HereReturns=FMath::Clamp(S47J::Int(Saved,TEXT("returns")),0,1000000);
 HereCount=FMath::Clamp(S47J::Int(Saved,TEXT("owed")),0,2);
 bHerePend=HereCount>0;
 HereBackIn=bHerePend?FMath::Clamp(S47J::Num(Saved,TEXT("backIn")),0.,1e6):0.;
 if(!FMath::IsFinite(HereBackIn))HereBackIn=0;
 HereTold=FMath::Clamp(S47J::Int(Saved,TEXT("told")),0,100000);
 for(const double V:S47J::Nums(Saved,TEXT("nights")))if(FMath::IsFinite(V)&&V>=1&&V<100000&&HereNights.Num()<64)HereNights.AddUnique(int32(V));
 for(const FString& Entry:S47J::Strs(Saved,TEXT("turned")))
 {
  TArray<FString> P;Entry.ParseIntoArray(P,TEXT(":"),false);
  if(P.Num()!=4||(P[0]!=TEXT("d")&&P[0]!=TEXT("l"))||HereFlips.Num()>=2)continue;
  FHereFlip X;X.bDoor=P[0]==TEXT("d");X.Id=P[1];X.bTo=P[2]==TEXT("1");X.bSeen=P[3]==TEXT("1");
  bool bKnown=false;
  if(X.bDoor){for(const TCHAR* K:Doors)bKnown|=X.Id==K;}
  else{for(const TCHAR* K:Lights)bKnown|=X.Id==K;}
  if(bKnown)HereFlips.Add(X);
 }
}

bool S47SaroVisited::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s saro someone was here: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 // the weeks, for a player who comes back three times a night
 constexpr int32 Games=400;
 int32 Most[6]={0,0,0,0,0,0};double Sum[6]={0,0,0,0,0,0};bool bEarly=false,bCalm=true,bTwice=false,bRunning=false;
 for(int32 G=0;G<Games;++G)
 {
  const int32 Seed=G*7919+29;TArray<int32> Nights;int32 Per[6]={0,0,0,0,0,0};int32 Ret=0;
  for(int32 N=1;N<=35;++N)for(int32 R=0;R<3;++R)
  {
   ++Ret;
   bCalm&=!Draw(Seed,N,Ret,Nights,true);
   if(!Draw(Seed,N,Ret,Nights,false))continue;
   bEarly|=N<FirstNight;bTwice|=Nights.Contains(N);
   bRunning|=FS47SaroMoved::WeekOf(N)<=2&&Nights.Contains(N-1);
   Nights.Add(N);++Per[FMath::Min(FS47SaroMoved::WeekOf(N),5)];
  }
  for(int32 W=1;W<=5;++W){Most[W]=FMath::Max(Most[W],Per[W]);Sum[W]+=Per[W];}
 }
 Check(!bEarly&&bCalm&&!bTwice&&!bRunning,TEXT("never before night 2, never on a calm night, one return a night at most, never two nights running in weeks 1 and 2"));
 Check(Most[1]<=1&&Most[2]<=2&&Most[3]<=3&&Most[4]<=4&&Most[5]<=4,FString::Printf(TEXT("at most once in week 1, two in week 2, three in week 3, four a week after (most %d %d %d %d %d)"),Most[1],Most[2],Most[3],Most[4],Most[5]));
 const double A1=Sum[1]/Games,A2=Sum[2]/Games,A3=Sum[3]/Games,A4=Sum[4]/Games;
 Check(A1>0&&A1<A2&&A2<A3&&A3<A4,FString::Printf(TEXT("rare early, more often week by week (on average %.2f %.2f %.2f %.2f)"),A1,A2,A3,A4));
 bool bOne=true,bTwoLater=false;
 for(int32 S=0;S<200;++S){bOne&=HowMany(S*13+1,3,S)==1;for(const int32 N:{10,17,24})bTwoLater|=HowMany(S*13+1,N,S)==2;const int32 H=HowMany(S,20,S);bOne&=H==1||H==2;}
 Check(bOne&&bTwoLater,TEXT("one thing in week 1, sometimes two from week 2, never more"));
 Check(!HourFits(17.9)&&HourFits(18.)&&HourFits(26.)&&HourFits(30.9)&&!HourFits(31.),TEXT("only back between 18:00 and 07:00"));
 Check(TensionHolds(true,true)&&!TensionHolds(true,false)&&!TensionHolds(false,true),TEXT("a quiet beat: held while tonight's tension meter is at its peak, laid in the build, the rest or the backstage"));
 // the things
 Check(MayFlipDoor(TEXT("south"),true,true,false,false,false,false)&&MayFlipDoor(TEXT("records"),false,false,false,false,false,false),TEXT("an inner door as it was left: opened or shut"));
 Check(MayFlipDoor(TEXT("exit"),true,true,false,false,false,false)&&!MayFlipDoor(TEXT("exit"),false,false,false,false,false,false)&&!MayFlipDoor(TEXT("east"),false,false,false,false,false,false)&&!MayFlipDoor(TEXT("lab"),false,false,false,false,false,false),
  TEXT("an outer door only shut, never opened"));
 Check(!MayFlipDoor(TEXT("east"),true,true,true,false,false,false)&&!MayFlipDoor(TEXT("gate"),true,true,false,false,false,false)&&!MayFlipDoor(TEXT("south"),true,false,false,false,false,false)
  &&!MayFlipDoor(TEXT("south"),true,true,false,true,false,false)&&!MayFlipDoor(TEXT("south"),true,true,false,false,true,false)&&!MayFlipDoor(TEXT("south"),true,true,false,false,false,true),
  TEXT("never a locked door, the array gate, one changed since, one swinging, one near the player or one in view"));
 Check(MayFlipLight(true,true,false,true,false,false,false)&&MayFlipLight(false,false,false,true,false,false,false)&&!MayFlipLight(true,false,false,true,false,false,false)&&!MayFlipLight(true,true,true,true,false,false,false)
  &&!MayFlipLight(true,true,false,false,false,false,false)&&!MayFlipLight(true,true,false,true,true,false,false)&&!MayFlipLight(true,true,false,true,false,true,false)&&!MayFlipLight(true,true,false,true,false,false,true),
  TEXT("a light as it was left, off or on; never one lit by an event, without power, in the player's room, near or in view"));
 // needed (review 27 Nov): what tonight's open work uses is never turned
 {
  const TArray<FString> RecordsTask={TEXT("Pull the April binder from the records room.")},ArrayTask={TEXT("Reset the drive cabinet at antenna S-13.")},None={TEXT("Sleep on the cot.")},Blank={FString()};
  Check(Needed(true,TEXT("records"),RecordsTask,false)&&Needed(false,TEXT("records"),RecordsTask,false)&&Needed(true,TEXT("south"),RecordsTask,false)&&Needed(false,TEXT("corridor"),RecordsTask,false)
   &&!Needed(true,TEXT("east"),RecordsTask,false)&&!Needed(false,TEXT("control"),RecordsTask,false),TEXT("needed: a records task keeps the records door, its light and the way to it; not the service door or the control room"));
  Check(Needed(true,TEXT("east"),ArrayTask,false)&&!Needed(true,TEXT("records"),ArrayTask,false)&&Needed(true,TEXT("lab"),Blank,true)&&Needed(false,TEXT("control"),Blank,true)&&!Needed(true,TEXT("exit"),Blank,true)
   &&!Needed(true,TEXT("records"),Blank,false)&&!Needed(false,TEXT("control"),Blank,false),
   TEXT("needed: the array's task keeps the service door; a print developing keeps the lab door and every light; nothing open keeps nothing"));
  Check(Needed(false,TEXT("control"),TArray<FString>{TEXT("OPS (corner PC): log the burst.")},false)&&!Needed(false,TEXT("control"),None,false)&&Needed(false,TEXT("corridor"),None,false),
   TEXT("needed: a desk's task keeps the control room light; the cot keeps the hall's"));
 }
 // the words: short, plain, never naming anything, the notebook's title the finding
 bool bWords=true,bTitle=true;
 for(int32 I=0;I<DoorCount()+LightCount();++I)for(const bool bTo:{false,true})
 {
  const bool bDoor=I<DoorCount();
  const FString Id=bDoor?DoorId(I):LightId(I-DoorCount());
  const FString Seen=SeenText(bDoor,Id,bTo),Note=NoteText(bDoor,Id,bTo,TEXT("23:40"));
  bWords&=FCString::Strlen(ThoughtOf(bDoor,bTo))<=S47Thoughts::MaxLen&&Seen.Len()<=90&&Note.Contains(TEXT("23:40"));
  for(const TCHAR* No:{TEXT("alien"),TEXT("Roswell"),TEXT("grey"),TEXT("UFO"),TEXT("taken")})bWords&=!Seen.Contains(No)&&!Note.Contains(No);
  int32 Dot=INDEX_NONE;Note.FindChar(TEXT('.'),Dot);
  bTitle&=Dot>=20&&Dot<=60;
 }
 Check(bWords,TEXT("what is said and thought is short and plain, and never names a thing"));
 Check(bTitle,TEXT("the notebook entry is named by what was found (its first sentence, at most 60 letters)"));
 // Continue
 {
  FS47SaroMoved Old(nullptr);Old.Begin(nullptr);
  const S47J::FObj Was=Old.Save();
  Check(!S47J::Has(Was,TEXT("here"))&&Old.HerePending()==0&&Old.HereLaid()==0,TEXT("an older save: nothing owed, nothing turned, nothing to save"));
  const auto S=S47J::New(),H=S47J::New(),L=S47J::New(),D=S47J::New();
  S47J::Set(L,TEXT("control"),true);S47J::Set(L,TEXT("records"),false);S47J::Set(D,TEXT("south"),true);S47J::Set(D,TEXT("exit"),false);
  S47J::Set(H,TEXT("lights"),L);S47J::Set(H,TEXT("doors"),D);S47J::Set(H,TEXT("left"),true);S47J::Set(H,TEXT("away"),95.);S47J::Set(H,TEXT("returns"),7);
  S47J::Set(H,TEXT("owed"),2);S47J::Set(H,TEXT("nights"),TArray<double>{5.,9.});S47J::Set(H,TEXT("turned"),TArray<FString>{TEXT("d:south:0:0"),TEXT("l:control:0:1"),TEXT("x:junk:1:1")});
  S47J::Set(S,TEXT("here"),H);
  FS47SaroMoved A(nullptr);A.Begin(S47J::Read(S47J::Write(S)));
  FS47SaroMoved B(nullptr);B.Begin(A.Save());
  Check(A.HerePending()==2&&A.HereLeft()&&A.HereLaid()==2&&A.HereDone().Num()==2&&S47J::Write(A.Save())==S47J::Write(B.Save()),
   TEXT("the lights and doors as left, the time away, what is owed and what was turned survive a Continue, and saving again changes nothing"));
 }
 return OK;
}

// ---------------------------------------------------------------- self-test
bool FS47SaroMoved::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s saro moved: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 // The weeks, for a player at SARO every night who meets each drawn night.
 constexpr int32 Games=400;
 int32 Most[6]={0,0,0,0,0,0};double Sum[6]={0,0,0,0,0,0};bool bEarly=false,bCalm=true,bTwice=false;
 for(int32 G=0;G<Games;++G)
 {
  const int32 Seed=G*7919+13;TArray<int32> Nights;int32 Per[6]={0,0,0,0,0,0};
  for(int32 N=1;N<=35;++N)
  {
   bCalm&=!Tonight(Seed,N,DoneInWeek(Nights,N),true);
   if(!Tonight(Seed,N,DoneInWeek(Nights,N),false))continue;
   bEarly|=N<FirstNight;bTwice|=Nights.Contains(N);
   Nights.Add(N);++Per[FMath::Min(WeekOf(N),5)];
  }
  for(int32 W=1;W<=5;++W){Most[W]=FMath::Max(Most[W],Per[W]);Sum[W]+=Per[W];}
 }
 Check(!bEarly,TEXT("never before night 3"));
 Check(bCalm,TEXT("never on a calm night"));
 Check(!bTwice,TEXT("at most one a night"));
 Check(Most[1]<=1&&Most[2]<=2&&Most[3]<=3&&Most[4]<=4&&Most[5]<=4,FString::Printf(TEXT("at most once in week 1, two in week 2, three in week 3, four a week after (most %d %d %d %d %d)"),Most[1],Most[2],Most[3],Most[4],Most[5]));
 const double A1=Sum[1]/Games,A2=Sum[2]/Games,A3=Sum[3]/Games,A4=Sum[4]/Games;
 Check(A1>.5&&A1<=1.&&A2>A1&&A3>A2&&A4>A3,FString::Printf(TEXT("rising week by week (on average %.2f %.2f %.2f %.2f)"),A1,A2,A3,A4));
 {
  TArray<int32> Two={9,12};
  Check(!Tonight(47,13,DoneInWeek(Two,13),false)&&DoneInWeek(Two,13)==2&&DoneInWeek(Two,15)==0,TEXT("a week's budget spent: no more that week, and the next week starts again"));
 }
 Check(!HourFits(4,22.5)&&HourFits(4,23.5)&&HourFits(4,29.)&&!HourFits(4,29.6)&&!HourFits(10,21.9)&&HourFits(10,22.2)&&HourFits(16,21.2)&&HourFits(30,21.2),
  TEXT("from 23:00 in week 1, 22:00 in week 2, 21:00 from week 3, until 05:30"));
 bool bAway=true;for(int32 S=0;S<200;++S){const double A=AwayFor(S*31+7,S%40+1);bAway&=A>=35.&&A<80.;}
 Check(bAway,TEXT("only after 35 to 80 seconds out of the room"));
 Check(MugMayMove(true,false,.8,true,false,false)&&MugMayMove(true,false,0,false,false,false)&&!MugMayMove(false,false,.8,true,false,false)&&!MugMayMove(true,true,.8,true,false,false)&&!MugMayMove(true,false,0,true,false,false)&&!MugMayMove(true,false,.8,true,true,false)&&!MugMayMove(true,false,.8,true,false,true),
  TEXT("mug (N-36): moved only with the cvar on, never from the hand, never already full on its desk, never near or looked at"));
 Check(ThoughtOf(EKind::Mug,false)[0]==0&&SeenText(EKind::Mug,0,ERoom::Control,false).IsEmpty()&&NoteText(EKind::Mug,0,ERoom::Control,TEXT("01:12"),false).IsEmpty()&&FCString::Strcmp(KindId(EKind::Mug),TEXT("mug"))==0&&S47SaroMovedLocal::GazeKey(EKind::Mug)==TEXT("saro:moved:mug"),
  TEXT("mug (N-36): no toast, no thought, no notebook line; its own gaze key"));
 bool bWords=true,bTitle=true;
 for(const EKind K:{EKind::Chair,EKind::Drawer,EKind::Prints})for(int32 R=0;R<3;++R)
 {
  const FString Seen=SeenText(K,1,ERoom(R),false),Note=NoteText(K,1,ERoom(R),TEXT("01:12"),false);
  bWords&=FCString::Strlen(ThoughtOf(K,false))<=S47Thoughts::MaxLen&&!Seen.IsEmpty()&&Note.Contains(TEXT("01:12"));
  for(const TCHAR* No:{TEXT("alien"),TEXT("Roswell"),TEXT("grey"),TEXT("UFO")})bWords&=!Seen.Contains(No)&&!Note.Contains(No);
  // the notebook's title for it (its first sentence, as RecordEvidence cuts it): what was found, whole, without the clock or the station
  for(int32 C=0;C<3;++C)
  {
   const FString Each=NoteText(K,C,ERoom(R),TEXT("01:12"),false);
   int32 Dot=INDEX_NONE;Each.FindChar(TEXT('.'),Dot);
   const FString Title=Dot>0?Each.Left(Dot):FString();
   bTitle&=Title.Len()>=20&&Title.Len()<=60&&!Title.Contains(TEXT("01:12"))&&!Title.StartsWith(TEXT("SARO"));
  }
 }
 Check(bWords,TEXT("what is said and thought is short and plain, and never names a thing"));
 Check(bTitle,TEXT("the notebook entry is named by what was found (its first sentence, whole), not by the clock"));
 // N-86: the player's own prints (a sleepwalk) are told as theirs: none of the visitor's words, a whole short title, the clock after it
 {
  const FString Seen=SeenText(EKind::Prints,0,ERoom::Corridor,true),Note=NoteText(EKind::Prints,0,ERoom::Corridor,TEXT("03:21"),true),After=AfterNoteText(EKind::Prints,0,ERoom::Corridor,TEXT("03:21"),true);
  const FString Thought=ThoughtOf(EKind::Prints,true);
  int32 Dot=INDEX_NONE;Note.FindChar(TEXT('.'),Dot);
  const FString Title=Dot>0?Note.Left(Dot):FString();
  bool bNone=true;
  for(const FString& T:{Seen,Note,After,Thought})for(const TCHAR* No:{TEXT("aren't mine"),TEXT("nobody else"),TEXT("Nobody else"),TEXT("came over"),TEXT("too narrow"),TEXT("alien"),TEXT("grey")})bNone&=!T.Contains(No);
  Check(bNone&&Thought==TEXT("Those are mine.")&&Thought.Len()<=S47Thoughts::MaxLen&&Seen.Contains(TEXT("your own"))&&Note.Contains(TEXT("03:21"))&&After==Note&&Title.Len()>=20&&Title.Len()<=60&&!Title.Contains(TEXT("03:21"))
   &&SeenText(EKind::Prints,0,ERoom::Corridor,false)!=Seen&&FCString::Strcmp(ThoughtOf(EKind::Prints,false),TEXT("Those aren't mine."))==0,
   TEXT("own prints (N-86): their own toast, thought and note, none of the visitor's words; the visitor's prints unchanged"));
 }
 // Continue
 FS47SaroMoved Old(nullptr);Old.Begin(nullptr);
 Check(Old.Save()->Values.Num()==0&&Old.PlacedKind()==EKind::None,TEXT("an older save has nothing moved and nothing to save"));
 {
  const auto S=S47J::New();
  S47J::Set(S,TEXT("nights"),TArray<double>{4.,9.});S47J::Set(S,TEXT("kind"),int32(EKind::Chair));S47J::Set(S,TEXT("room"),0);S47J::Set(S,TEXT("night"),9);
  S47J::Set(S,TEXT("chair"),2);S47J::Set(S,TEXT("turn"),2.6);S47J::Set(S,TEXT("base"),TArray<double>{0.,0.,0.,1.});
  FS47SaroMoved A(nullptr);A.Begin(S47J::Read(S47J::Write(S)));
  FS47SaroMoved B(nullptr);B.Begin(A.Save());
  Check(A.PlacedKind()==EKind::Chair&&A.PlacedNight()==9&&!A.PlacedSeen()&&A.DoneNights().Num()==2&&S47J::Write(A.Save())==S47J::Write(B.Save()),TEXT("a turned chair and the nights done survive a Continue, and saving again changes nothing"));
  const auto P=S47J::New();
  S47J::Set(P,TEXT("kind"),int32(EKind::Prints));S47J::Set(P,TEXT("room"),1);S47J::Set(P,TEXT("night"),15);S47J::Set(P,TEXT("seen"),true);
  S47J::Set(P,TEXT("prints"),TArray<double>{1.,0.,5.6,1.5,.4,1.,1.4,0.,5.6,1.5,.35,.95,1.8,0.,5.7,1.5,.3,1.});
  FS47SaroMoved C(nullptr);C.Begin(P);FS47SaroMoved D(nullptr);D.Begin(C.Save());
  Check(C.PlacedKind()==EKind::Prints&&C.PlacedSeen()&&S47J::Write(C.Save())==S47J::Write(D.Save()),TEXT("prints in the hall survive a Continue"));
  // N-86: the player's own survive as their own; the save above (an older one) has none
  S47J::Set(P,TEXT("own"),true);
  FS47SaroMoved Ow(nullptr);Ow.Begin(P);FS47SaroMoved Ow2(nullptr);Ow2.Begin(Ow.Save());
  Check(!C.PlacedOwn()&&!D.PlacedOwn()&&Ow.PlacedOwn()&&Ow2.PlacedOwn()&&S47J::Write(Ow.Save())==S47J::Write(Ow2.Save()),TEXT("own prints (N-86) survive a Continue as the player's own; an older save's are not"));
 {
  const auto Mg=S47J::New();
  S47J::Set(Mg,TEXT("kind"),int32(EKind::Mug));S47J::Set(Mg,TEXT("room"),0);S47J::Set(Mg,TEXT("night"),11);S47J::Set(Mg,TEXT("after"),true);S47J::Set(Mg,TEXT("until"),12*86400.+18*3600.);
  FS47SaroMoved G(nullptr);G.Begin(Mg);FS47SaroMoved H(nullptr);H.Begin(G.Save());
  Check(G.PlacedKind()==EKind::Mug&&G.PlacedNight()==11&&G.PlacedAfter()&&S47J::Write(G.Save())==S47J::Write(H.Save()),TEXT("mug (N-36): a laid mug survives a Continue"));
 }
  const auto Bad=S47J::New();
  S47J::Set(Bad,TEXT("nights"),TArray<double>{3.});S47J::Set(Bad,TEXT("kind"),7);S47J::Set(Bad,TEXT("chair"),5);
  FS47SaroMoved E(nullptr);E.Begin(Bad);
  Check(E.PlacedKind()==EKind::None&&E.DoneNights().Num()==1,TEXT("a save that makes no sense moves nothing (and keeps the nights done)"));
 }
  // S47SaroDisturbed: what a visit owes and the one it laid survive a Continue; an older save owes nothing
 {
  const auto S=S47J::New();
  S47J::Set(S,TEXT("nights"),TArray<double>{8.});S47J::Set(S,TEXT("owed"),12);S47J::Set(S,TEXT("visits"),3);
  S47J::Set(S,TEXT("kind"),int32(EKind::Drawer));S47J::Set(S,TEXT("room"),1);S47J::Set(S,TEXT("night"),12);
  S47J::Set(S,TEXT("after"),true);S47J::Set(S,TEXT("until"),12*86400.+18*3600.);
  FS47SaroMoved A(nullptr);A.Begin(S47J::Read(S47J::Write(S)));
  FS47SaroMoved B(nullptr);B.Begin(A.Save());
  Check(A.OwedNight()==12&&A.PlacedAfter()&&FMath::IsNearlyEqual(A.PlacedUntil(),12*86400.+18*3600.)&&A.PlacedKind()==EKind::Drawer&&S47J::Write(A.Save())==S47J::Write(B.Save()),
   TEXT("disturbed: an owed visit and a drawer left open after one survive a Continue, and saving again changes nothing"));
  const auto D181=S47J::New();
  S47J::Set(D181,TEXT("nights"),TArray<double>{4.});S47J::Set(D181,TEXT("kind"),int32(EKind::Chair));S47J::Set(D181,TEXT("room"),0);S47J::Set(D181,TEXT("night"),4);
  S47J::Set(D181,TEXT("chair"),1);S47J::Set(D181,TEXT("turn"),2.6);S47J::Set(D181,TEXT("base"),TArray<double>{0.,0.,0.,1.});
  FS47SaroMoved C(nullptr);C.Begin(D181);
  Check(C.OwedNight()==0&&!C.PlacedAfter()&&C.PlacedKind()==EKind::Chair&&!S47J::Write(C.Save()).Contains(TEXT("owed")),TEXT("disturbed: a d181 save owes nothing and its chair stays a room-left one"));
  const FString Note=AfterNoteText(EKind::Chair,0,ERoom::Control,TEXT("10:40"),false);
  int32 Dot=INDEX_NONE;Note.FindChar(TEXT('.'),Dot);
  bool bPlain=Dot>=20&&Dot<=60&&Note.Contains(TEXT("10:40"));
  for(const TCHAR* No:{TEXT("alien"),TEXT("Roswell"),TEXT("grey"),TEXT("UFO")})bPlain&=!Note.Contains(No);
  Check(bPlain,TEXT("disturbed: the notebook line after a visit is named by what was found and never names a thing"));
 }
 // GAZE-MORE-20261204: the gaze line's id names the thing, never more than it (the log reads "S47: gaze saro:moved:chair ...")
 Check(S47SaroMovedLocal::GazeKey(EKind::Chair)==TEXT("saro:moved:chair")&&S47SaroMovedLocal::GazeKey(EKind::Prints)==TEXT("saro:moved:prints")&&S47SaroMovedLocal::GazeKey(EKind::Drawer)==TEXT("saro:moved:drawer"),
  TEXT("gaze: what stands is watched as saro:moved:<chair|drawer|prints> (s47.gaze.More)"));
 OK&=S47SaroDisturbed::SelfTest(Lines);
 OK&=S47SaroVisited::SelfTest(Lines); // TOM-1127-10
 return OK;
}
