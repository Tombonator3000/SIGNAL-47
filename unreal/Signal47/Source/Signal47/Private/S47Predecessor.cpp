#include "S47Predecessor.h"
#include "S47DreadHaunt.h"
#include "S47CaseTokens.h"
#include "S47AlienAgenda.h"
#include "S47Tension.h"
#include "S47EventsWait.h"
#include "S47NightShape.h"
#include "S47NightTally.h"
#include "S47WalkieNoise.h"
#include "S47Dread30.h"
#include "S47UfoTropes.h"
#include "S47DreadEcho.h"
#include "S47DalePlaces.h"
#include "S47ScenLive.h"
#include "S47SaroKnows.h"
#include "S47Balloon.h"
#include "S47Album.h"
#include "S47Audio.h"
#include "S47Docs.h"
#include "S47FieldRadio.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47TownUse.h"
#include "S47Townsfolk.h"
#include "S47Visitors.h"
#include "S47FreeformCases.h"
#include "S47FreeformTerminal.h"
#include "S47FreeformWorld.h"
#include "S47GameStyle.h"
#include "S47Inter.h"
#include "S47Kit.h"
#include "S47NpcPanel.h"
#include "S47Image.h"
#include "S47Panels.h"
#include "S47LandPlaceFixes.h"
#include "S47Legs.h"
#include "S47Mail.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47NightLog.h"
#include "S47Tape.h"
#include "S47WardReport.h"
#include "S47OpenLand.h"
#include "S47Places.h"
#include "S47PredecessorText.h"
#include "S47EventPlaces.h"
#include "S47Dossier.h"
#include "S47RadioTips.h"
#include "S47Relief.h"
#include "S47RoadTerrain.h"
#include "S47SaroSave.h"
#include "S47Script.h"
#include "S47Story.h"
#include "S47Taken.h"
#include "S47Attention.h"
#include "S47FarmSite.h"
#include "S47Score.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "SS47Widgets.h"
#include "Widgets/Text/STextBlock.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "CoreGlobals.h"
#include "S47DaleVoice.h"
#include "S47Unlocks.h"
#include "SS47Ending.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/GarbageCollection.h"
#include "HAL/IConsoleManager.h"

// WARD-DAY2-20261124 (Tom: "la brev fra ward komme dag to"): her sheet on how SARO is assessed comes with the second day's round
static TAutoConsoleVariable<int32> CVarS47WardYouOnFile(TEXT("s47.ward.YouOnFile"),1,TEXT("N-75: Dr. Ward's assessment letter gets one paragraph about the night sheets that have a light on the land, and ROUTING 7's telex a point 7 about the night operator's file, by the file's stage in the records binder (0 = as before)"),ECVF_Default);
static TAutoConsoleVariable<int32> CVarS47WardRulesDay2(TEXT("s47.ward.RulesDay2"),1,TEXT("Dr. Ward's assessment sheet comes on day two (0 = old: with the first day's round)"),ECVF_Default);

// TOMTEST-20261125 (Tom, 0.9.208: the control room phone rang, and said so, while he was at the Alderete barn, ~500 m off): a ring is
// heard and toasted only within this many metres of the control room phone (positional); away from it, it rings unheard. 0 = old.
static TAutoConsoleVariable<float> CVarS47PhoneRingEarshot(TEXT("s47.phone.RingEarshot"),40.f,TEXT("TOMTEST-20261125: metres from the control room phone within which its ring is heard and told (positional); away it rings unheard. 0 = old: heard anywhere in SARO's area, not placed"),ECVF_Default);
static TAutoConsoleVariable<int32> CVarS47SaveDaleTask(TEXT("s47.save.DaleTask"),1,TEXT("N-29 (RANKING-3): 1 Dale's open task (where he sent the player, until when, said, reached, lapsed) is saved and kept over Continue, so his word still comes at the place, reaching it still counts and the next call-through still waits for it; a task past its noon is dropped at the load. No line is said again. 0: as before (not saved, gone after Continue)."),ECVF_Default);
static int32 ForceDaleTask=-1; // N-29: the self-test's hold
static bool DaleTaskOn(){return ForceDaleTask>=0?ForceDaleTask!=0:CVarS47SaveDaleTask.GetValueOnGameThread()!=0;}

static_assert(FS47Predecessor::CarriedWarn==S47PredecessorText::CarriedWarn,"Ward names the carried line's limit from the same sum");
static_assert(FS47Predecessor::TakenTooOften==3,"WeekNote's words for three stretches of lost time follow TakenTooOften");

namespace
{
 namespace T=S47FreeformTerminal;
 namespace X=S47PredecessorText;
 const TCHAR* const Cube=TEXT("/Engine/BasicShapes/Cube.Cube");
 const TCHAR* const WagonBody=TEXT("/Game/Free/Vehicles/fairheaven_sw84/StaticMeshes/fairheaven_sw84_body.fairheaven_sw84_body");
 const TCHAR* const WagonDoor=TEXT("/Game/Free/Vehicles/fairheaven_sw84/StaticMeshes/fairheaven_sw84_door_driver.fairheaven_sw84_door_driver");
 const TCHAR* const WagonId=TEXT("wagon");
 const TCHAR* const RadioKey=TEXT("reyes-wagon-radio");
 const TCHAR* const RingKey=TEXT("reyes-phone-ring");
 // The storage room's west wall, between the stocked rack and the partition. x east, y up, z south: Three's terms.
 const FVector LockerA(26.31,0,-.75),LockerB(26.31,0,-.27),BoardAt(26.09,1.5,.16);
 // Off the old grade, west of the highway: road-local, as FS47Places has it.
 constexpr double WagonX=-300,WagonZ=830,WagonHeading=1.15,RadioReach=45;
 const TCHAR* const LongDays[]={TEXT("MONDAY"),TEXT("TUESDAY"),TEXT("WEDNESDAY"),TEXT("THURSDAY"),TEXT("FRIDAY"),TEXT("SATURDAY"),TEXT("SUNDAY")};
 const TCHAR* const LongMonths[]={TEXT("JANUARY"),TEXT("FEBRUARY"),TEXT("MARCH"),TEXT("APRIL"),TEXT("MAY"),TEXT("JUNE"),TEXT("JULY"),TEXT("AUGUST"),TEXT("SEPTEMBER"),TEXT("OCTOBER"),TEXT("NOVEMBER"),TEXT("DECEMBER")};
 const TCHAR* const OutcomeNames[]={TEXT(""),TEXT("stays"),TEXT("knows"),TEXT("closed-originals"),TEXT("closed"),TEXT("gone")};
 // TOMTEST-20261125: is the control room phone heard now (At: where it is, three.js, for a placed ring)? With s47.phone.RingEarshot 0,
 // as before: in SARO's area and not driving. Without the phone's object (an older scene) as before too.
 bool PhoneHeard(US47Main* M,FVector& At,bool bWasHeard=false)
 {
  At=FVector::ZeroVector;
  const bool bAt=M&&M->World&&M->World->Area==TEXT("saro")&&!M->World->bDriving;
  const float R=CVarS47PhoneRingEarshot.GetValueOnGameThread();
  if(R<=0||!bAt)return bAt;
  if(!M->Player||!IsValid(M->Web.Get()))return bAt;
  const FS47Obj Phone=M->Web->Obj(TEXT("room.objs.phone"));
  if(!Phone)return bAt;
  At=Phone.WorldPosition();
  return FS47Predecessor::InEarshot(FVector::Dist(M->Player->Pos,At),R,bWasHeard);
 }
 UStaticMeshComponent* Piece(AS47Web* Web,const TCHAR* Asset,const FString& Name,uint32 Colour)
 {
  auto* Mesh=LoadObject<UStaticMesh>(nullptr,Asset);if(!Mesh||!Web)return nullptr;
  auto* C=NewObject<UStaticMeshComponent>(Web,*Name);C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(Web->GetRootComponent());C->SetStaticMesh(Mesh);C->SetCastShadow(true);
  if(Colour!=0)
  {
   if(auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque")))
   {auto* Mat=UMaterialInstanceDynamic::Create(Base,Web);Mat->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Colour));Mat->SetScalarParameterValue(TEXT("Roughness"),.85f);Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);C->SetMaterial(0,Mat);}
  }
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->RegisterComponent();
  return C;
 }
 // Wagon 23 is white (the bible). The model's paint has no colour of its own to set, so the body's slots get a plain white of the
 // project's; glass, trim, tyres and badges keep their own. Story's wagon is not touched.
 int32 PaintWhite(AS47Web* Web,UStaticMeshComponent* C)
 {
  auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
  if(!C||!Web||!Base)return 0;
  int32 Painted=0;
  for(int32 I=0;I<C->GetNumMaterials();++I)
  {
   const UMaterialInterface* Was=C->GetMaterial(I);
   if(!Was||!Was->GetName().Contains(TEXT("Bodymat")))continue;
   auto* Mat=UMaterialInstanceDynamic::Create(Base,Web);Mat->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(0xd9d7cf));Mat->SetScalarParameterValue(TEXT("Roughness"),.5f);Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);
   C->SetMaterial(I,Mat);++Painted;
  }
  return Painted;
 }
 // Text that wraps at the panel's own width from the first frame. S47Kit's AutoWrapText learns its width a frame late, and with
 // several paragraphs in a column the rows below it were laid out over the lines it had not yet found room for.
 constexpr float CssPx=1.25f; // the CSS pixel, as S47Kit has it
 S47Kit::FW Para(const FString& S,float PanelWidth,bool bSmall=false)
 {
  const float Wrap=(PanelWidth-44.f)*CssPx;
  return S47Kit::Readable(SNew(STextBlock).Text(FText::FromString(S)).Font(S47Style::Body((bSmall?13.5f:15.5f)*CssPx)).WrapTextAt(Wrap).LineHeightPercentage(1.15f)
   .ColorAndOpacity(bSmall?S47Kit::Css(0xa59e90):S47Kit::Css(0xddd5c2)).Margin(FMargin(0,bSmall?8.f:6.f,0,bSmall?2.f:6.f)));
 }
 void Pickable(UStaticMeshComponent* C)
 {
  C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);
 }
}

// ---------- what the assessment goes by ----------
int32 FS47Predecessor::Points(const FTally& C)
{
 // Concluded: only lines with something behind them (Count). A filing on nothing is Guessed and earns nothing.
 int32 P=2*FMath::Min(C.Concluded,3);
 P+=C.Dishes>=24?2:C.Dishes>=20?1:0;
 // Records that can be read: most of what is filed, or at least half of it.
 // STANDING-20261124 (s47.econ.EvidenceStanding): an original kept at the station is not seen, so it counts in neither side of the share.
 const bool bStanding=FS47FreeformSession::EvidenceStanding();
 const int32 Shown=bStanding?FMath::Max(0,C.Filed-C.KeptFiled):C.Filed,Legible=bStanding?FMath::Clamp(C.Clean-C.KeptClean,0,Shown):C.Clean;
 if(Shown>0)P+=Legible*10>=Shown*7?2:Legible*2>=Shown?1:0;
 if(bStanding)P+=EvidencePoints(C); // STANDING-20261124: the photographs and the land's records by their quality, a week's cap at a time
 else
 {
  P+=C.Photos>=3?1:0;
  // What the land gave at night, kept as records of different kinds.
  P+=C.Land>=8?2:C.Land>=4?1:0;
 }
 // M7: the count of cards earns nothing past the floor (FiledFloor, in Decide): "Filing cards is not what I am asked about".
 // Night logs her office has had and initialed: a station that reports its nights counts a little, once.
 P+=C.Logs>=LogsForPoint?1:0;
 // Tapes with something on them nobody heard: a recording is a record she can send on.
 P+=C.Tapes>=2?1:0;
 P+=FS47WardReport::PointsFor(C.Trust);
 P+=S47Dossier::WardPoints(C.Archived); // EVIDENCE-DOSSIER slice 3: the operator's files, filed each to itself
 P+=C.bWhole?2:0; // LOOP-R4A-20261117: the worn array whole again, to the far branch
 P+=ReyesPoints(C); // STORY-REST-20261201 (T3, s47.story.Rest1201): wagon 23 found, Reyes's notebook with the deputy
 return P;
}
FS47Predecessor::EOutcome FS47Predecessor::Decide(const FTally& C)
{
 // After "Not yet" only a further stretch of lost time sends somebody else (M7).
 if(C.Taken>=TakenTooOften&&C.Taken>C.Reprieved)return EOutcome::Gone;
 // Routine alone does not keep the station (M7): at least one case carried through, as her Monday notes say.
 const bool bWorks=C.Concluded>=CasesToStay&&C.Field>=FieldToStay&&C.Arrears<FS47FreeformSession::ArrearsCap&&C.Filed>=FiledFloor&&Points(C)>=PointsToStay;
 if(bWorks)return EOutcome::Stays;
 if(C.Known>=KnownEnough&&C.bWagon&&C.bGap)return EOutcome::KnowsEnough;
 if(C.Originals>0||C.Photos>0||C.Kept>0)return EOutcome::ClosedOriginals; // (CASES-WARD-20261124: the originals kept here are the station's too)
 return EOutcome::ClosedNothing;
}
const TCHAR* FS47Predecessor::NameOf(EOutcome O){return OutcomeNames[FMath::Clamp(int32(O),0,5)];}
FS47Predecessor::EOutcome FS47Predecessor::OutcomeOf(const FString& Name)
{
 for(int32 I=1;I<6;++I)if(Name==OutcomeNames[I])return EOutcome(I);
 return EOutcome::None;
}
FS47Predecessor::FTally FS47Predecessor::Count() const
{
 FTally C;C.Known=Known();C.bWagon=Found(WagonId);C.bGap=Found(TEXT("gap"));C.bBook=Found(TEXT("talk_deputy_book"));
 if(!M||!M->Freeform)return C;
 const auto& F=*M->Freeform;
 for(const auto& J:F.Jobs())
 {
  // CASES-OPS-20261109: the floor counts paid observing work, a case's test recording too; the free reference check does not.
  if(J.Stage==FS47FreeformSession::EJobStage::Filed&&!FS47FreeformSession::ReferenceCheck(J))
  {
   ++C.Filed;
   // A recording from before its quality was kept is given the benefit of the doubt.
   if(J.RecordingSoundVersion<2||J.RecordingQuality>=CleanQuality)++C.Clean;
  }
  // AGENDA-W3W4-20261125: an original gone from the station (FJob::GoneNight, s47.alien.AgendaRetrieve) is neither sent up nor kept
  // here (still never seen by Dr. Ward: KeptFiled below as before); ORIGINALS-BACK-20261125: counted again once its return is due
  if(J.bPrinted||!J.OriginalPage.IsEmpty()){if(J.Routed==2){if(!F.AgendaAway(J))++C.Kept;}else{++C.Originals;C.OddSent+=J.bAnomaly?1:0;}} // CASES-WARD-20261124: kept here is not sent up
  if(J.Routed==2&&J.Stage==FS47FreeformSession::EJobStage::Filed&&!FS47FreeformSession::ReferenceCheck(J)){++C.KeptFiled;if(J.RecordingSoundVersion<2||J.RecordingQuality>=CleanQuality)++C.KeptClean;} // STANDING-20261124
 }
 for(int32 Line=0;Line<FS47FreeformCases::HiveFollowupLine;++Line)if(const auto* K=F.CaseFile().Get(Line);K&&K->bConcluded)
 {
  // A mystery takes a filing on any evidence (M7): it counts only with a control recorded or the other place looked at too.
  // The same sum the case board warns by before a filing (critic round 5): FS47FreeformSession::CaseSupported.
  if(F.CaseSupported(Line)){++C.Concluded;C.Field+=F.CaseFromField(Line)?1:0;}else ++C.Guessed; // CHAIN-2-20261109
 }
 C.Dishes=F.AvailableDishCount();C.Arrears=F.Arrears();C.Taken=F.TimesTaken();C.Land=F.NightRecordKinds();C.Reprieved=TakenAtReprieve;
 if(F.NightLog)C.Logs=F.NightLog->ReadCount();
 if(F.Tape)C.Tapes=F.Tape->OddHeardCount();
 // The last week's report counts if it went whole, read or not (M7: it is due the day before she assesses).
 if(F.WardReport)C.Trust=F.WardReport->TrustAtReview();
 C.Archived=S47Dossier::WardCountOn()?F.Unknowns.KindsFiled():0; // EVIDENCE-DOSSIER slice 3 (DOSSIER-23-20261122: s47.dossier.WardCount 0, none)
 C.Trust+=OrdersDone; // LOOP-R4A-20261117: what she asked for and got
 C.bWhole=F.Field&&F.Field->ArrayWear().bActive&&F.Field->ArrayWear().IsRestored(TEXT("far"))&&F.Field->ArrayWear().DownCount()==0;
 // Prints made in the camera: an enlargement is the same frame again, and is not counted twice (M7).
 if(M->Night&&M->Night->Album)for(const FS47AlbumShot& P:M->Night->Album->Shots())if(!P.bUnavailable&&!P.Url.IsEmpty()&&P.IsDeveloped()&&P.Enlarged.IsEmpty())++C.Photos;
 // STANDING-20261124: the standing marks (kept with the switch on), the last whole week's, and whether the save is from before them
 C.Evidence=F.StandingCounted();C.WeekMarks=F.StandingMarksIn((F.Day()-1)/7);C.bOldEvidence=F.StandingOld();
 return C;
}
int32 FS47Predecessor::Known() const
{
 int32 N=0;
 for(const X::FTagDef& D:X::Tags())if(Seen.Contains(D.Doc))++N;
 // M7: wagon 23's trip meter and the thermos it led to count as well.
 for(const TCHAR* Id:{TEXT("locker"),WagonId,TEXT("gap"),TEXT("talk_deputy_ortiz"),TEXT("talk_ward_reyes"),TEXT("trip"),TEXT("talk_attendant_thermos"),
  // T16-17: the end of Reyes's notebook, and the deputy who took it.
  TEXT("book_cairn"),TEXT("talk_deputy_book")})if(Seen.Contains(Id))++N;
 if(M&&M->Freeform&&M->Freeform->SaroKnows)N+=FS47SaroKnows::KnownBonus(M->Freeform->SaroKnows->State()); // LOOP-R4A-20261117: Reyes's page
 return N;
}

// ---------- a game's life ----------
void FS47Predecessor::Begin(const S47J::FObj& Saved,bool bOlderGame,int32 Today,double Clock)
{
 Stop();Life=MakeShared<uint8>(0);
 Seen.Reset();HeardOf.Reset();Tray.Reset();Outcome=EOutcome::None;bLeft=bPayReturned=bLetterTold=bRinging=bRingHeard=bRingToasted=bClosed=bStowed=bSawTutorial=bLegacyReprieve=bLegacyRead=false;CloseDay=0;LeftDay=0;LeftClock=0;NewsIn=8;TakenAtReprieve=GoneNoticed=KeptDay=0;bOutcomeRead=false;ReadDay=0;CreditsDay=0;Salute.Reset();SaluteTime=0;SaluteStage=0;RingLeft=0;NoraNext=0;RadioOffDay=-1;NoraState=0;DaleDay=0;bBound=bBoundLand=false;
 DaleAnswered=DaleAnsweredDay=DaleMisses=DaleMissDay=DaleHoursTold=0;DaleLastClock=-1e9;DaleRetryClock=0;bDaleMissed=false;Asked=FDaleAsk();
 Order=FOrder();OrdersDone=0;OrderLook=0; // LOOP-R4A-20261117
 WallFigEnd();bWallShadowed=bWallTried=bWallRead=bWallModalWas=false;WallSince=0;WallBack=-1; // N-55
 S47Dread30::Load(S47J::Obj(Saved,TEXT("dread"))); // DREAD-LEDGER-20261202 (optional: an older save starts with an empty ledger)
 S47DreadHaunt::Load(M,S47J::Obj(Saved,TEXT("haunt"))); // DREAD-SETS-20261202 (optional; after the ledger: the printer reads its rows)
 if(M)S47UfoTropes::LoadRetrace(S47J::Obj(Saved,TEXT("retrace"))); // RETRACE-20261205 (N-68; optional: an older save has no route; a test's own predecessor (no M) leaves the game's book)
 if(Saved.IsValid())
 {
  OrdersDone=FMath::Clamp(S47J::Int(Saved,TEXT("ordersKept")),0,10);
  if(const S47J::FObj O=S47J::Obj(Saved,TEXT("order"));O.IsValid())
  {
   Order.Week=FMath::Clamp(S47J::Int(O,TEXT("week")),0,520);Order.Kind=FMath::Clamp(S47J::Int(O,TEXT("kind"),-1),-1,5);Order.Base=FMath::Clamp(S47J::Int(O,TEXT("base")),-100000,100000);
   Order.Due=FMath::Clamp(S47J::Int(O,TEXT("due")),0,36500);Order.bDone=S47J::Bool(O,TEXT("done"));
   if(Order.Kind<0||Order.Week<=0)Order=FOrder();
  }
 }
 LateBulletinDay=LateThermosDay=LatePostDay=LateAwayDay=0;LateIn=0;LateRackAt=-1;LateMinuteAt=0;bLateLoop=bCairnHeard=bLateNow=false;LateLoopName.Empty();
 if(Saved.IsValid()&&Saved->Values.Num()>0)
 {
  bOlder=S47J::Bool(Saved,TEXT("older"));OpensDay=FMath::Max(1,S47J::Int(Saved,TEXT("opens"),1));AssessDay=FMath::Max(OpensDay,S47J::Int(Saved,TEXT("assess"),FirstAssess));WeekNoted=FMath::Max(0,S47J::Int(Saved,TEXT("weekNoted")));
  for(const FString& Id:S47J::Strs(Saved,TEXT("seen")))Seen.Add(Id);
  for(const FString& Id:S47J::Strs(Saved,TEXT("heard")))HeardOf.Add(Id);
  Tray=S47J::Strs(Saved,TEXT("tray"));
  Outcome=OutcomeOf(S47J::Str(Saved,TEXT("outcome")));RadioOffDay=S47J::Int(Saved,TEXT("radioOff"),-1);NoraState=FMath::Clamp(S47J::Int(Saved,TEXT("nora")),0,2);bPayReturned=S47J::Bool(Saved,TEXT("payReturned"));DaleDay=S47J::Int(Saved,TEXT("daleDay"));
  bLeft=S47J::Bool(Saved,TEXT("left"));LeftDay=S47J::Int(Saved,TEXT("leftDay"));LeftClock=S47J::Num(Saved,TEXT("leftClock"));
  CloseDay=FMath::Max(0,S47J::Int(Saved,TEXT("closeDay")));bClosed=S47J::Bool(Saved,TEXT("closed"));
  TakenAtReprieve=FMath::Max(0,S47J::Int(Saved,TEXT("reprieve")));GoneNoticed=FMath::Max(0,S47J::Int(Saved,TEXT("goneNoticed")));KeptDay=FMath::Max(0,S47J::Int(Saved,TEXT("keptDay")));
  // M7's weeks three and four (S47PredecessorLate.cpp).
  LateBulletinDay=FMath::Clamp(S47J::Int(Saved,TEXT("bulletin")),0,36500);LateThermosDay=FMath::Clamp(S47J::Int(Saved,TEXT("thermosDay")),0,36500);
  LatePostDay=FMath::Clamp(S47J::Int(Saved,TEXT("postDay")),0,36500);LateAwayDay=FMath::Clamp(S47J::Int(Saved,TEXT("awayDay")),0,36500);
  // A save from before the letter's reading was kept: read, unless it still lies in the tray, or (critic round 5) in the box at the
  // road or with the postman, which the first Step looks at once the post is loaded (SettleLegacy).
  bOutcomeRead=Outcome!=EOutcome::None&&(Saved->HasField(TEXT("outcomeRead"))?S47J::Bool(Saved,TEXT("outcomeRead")):!Tray.Contains(TEXT("assessment")));
  bLegacyRead=Outcome!=EOutcome::None&&!Saved->HasField(TEXT("outcomeRead"));
  // LOOP-R12A-20261117: the day the letter was read; a save from before, read already, counts its assessment day
  ReadDay=FMath::Clamp(S47J::Int(Saved,TEXT("readDay")),0,36500);if(ReadDay<=0&&bOutcomeRead)ReadDay=AssessDay;if(!bOutcomeRead)ReadDay=0;
  CreditsDay=FMath::Clamp(S47J::Int(Saved,TEXT("creditsDay")),0,36500); // TOM-1127-23 (optional; an older save's seen credits: StepAfterAssess)
  // N-29 (s47.save.DaleTask; optional: an older save has none and starts with no task, as before): his open task, the state only
  if(DaleTaskOn()&&AskLoad(S47J::Obj(Saved,TEXT("daleAsk")),Clock,Asked))
   UE_LOG(LogTemp,Display,TEXT("S47: predecessor: Dale's task kept over Continue (check %s at %s, until clock %.0f%s)"),*Asked.Kind,*Asked.Place,Asked.Until,
    Asked.bSaid||Asked.bReached||Asked.bLapsed?TEXT(", already over"):TEXT(""));
  // A "Not yet" from before M7 moved only the day (critic round 5): the times taken it gave the nights back at are taken on the first
  // Step, so that it is not undone the next morning.
  bLegacyReprieve=!Saved->HasField(TEXT("reprieve"))&&Outcome==EOutcome::None&&AssessDay>FirstAssessDay();
  // A closing outcome from before the notice was kept: the notice runs from the assessment.
  if(CloseDay==0&&(Outcome==EOutcome::KnowsEnough||Outcome==EOutcome::ClosedOriginals||Outcome==EOutcome::ClosedNothing))CloseDay=AssessDay+NoticeDays;
  // Reading one's own letter again after a Continue is fine; being told it is there, is not.
  bLetterTold=Seen.Contains(TEXT("letter"));
 }
 else if(bOlderGame)
 {
  // A save from before all this: it keeps its calendar (S47GameStyle), so nothing here can open before the 14th has gone by, and
  // its thirty days start now rather than at the start of a game already under way.
  bOlder=true;OpensDay=FMath::Max(Today,3);AssessDay=OpensDay+FirstAssess;WeekNoted=(Today-1)/7;
 }
 else{bOlder=false;OpensDay=1;AssessDay=FirstAssess;WeekNoted=0;}
 if(M&&IsValid(M->Web.Get())&&Scene.Get()!=M->Web.Get()){bBuiltSaro=bBuiltLand=false;KeptLabel.Reset();Land.Reset();WagonSpot=FSpot();Shown.Reset();Hidden.Reset();LockerParts.Reset();LockerTwoParts.Reset();BoardParts.Reset();}
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: opens day %d, assessment day %d, %d found%s"),OpensDay,AssessDay,Seen.Num(),bOlder?TEXT(", a save from before it"):TEXT(""));
}
void FS47Predecessor::Stop()
{
 Life.Reset();bRinging=false;bBound=bBoundLand=false;
 bBoundRoom6=false; // ROOM6-FREEFORM-20261122: bound again by the next game's Step (its dressing is kept for the scene: Room6Web)
 BackTo.Empty();LateRackAt=-1;bCairnHeard=false;
 if(Ending.IsValid()){Ending->Dispose();Ending.Reset();} // LOOP-R12A-20261117: no credits rolling on into the title
 bContinuePage=false;
 // The UObject purge may have taken the scene before this plain C++ object goes, as in FS47FreeformSession::Stop.
 if(IsEngineExitRequested()||IsGarbageCollecting()||!IsValid(M)||M->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed))return;
 if(IsValid(M->Audio)){if(bRadioLoop)M->Audio->Stop(RadioKey,.2f);M->Audio->Stop(RingKey,.1f);}
 if(Phone)Phone->Stop(); // DALE-WIRE-20261109: nothing of his goes on talking into the title or another game
 S47DreadEcho::Stop(M); // DREAD-VOICES-20261202: the wrong call's ring, the walkie's recorder
 LateQuiet();
 bRadioLoop=false;
 for(auto& P:Shown)if(auto* C=P.Get())C->SetVisibility(false);
 if(auto* L=KeptLabel.Get())L->SetVisibility(false);
 // A run up after KEPT OPEN broken off (critic round 5): each dish of it is sent back to where it was pointed, not left at the zenith.
 if(SaluteStage>0&&IsValid(M->Web.Get())&&Scene.Get()==M->Web.Get())for(const FSaluteDish& D:Salute)if(D.I<M->Web->DishCount()&&M->Web->DishRemoteAvailable(D.I))M->Web->PointDish(D.I,D.Az,D.El,3);
 Salute.Reset();SaluteStage=0;SaluteTime=0;
 if(IsValid(M->Web.Get()))
 {
  for(auto& R:M->Web->CollidersMutable(TEXT("saro")))if(R.Id==TEXT("ff:reyes-lockers"))R.bEnabled=false;
  for(const TCHAR* A:{TEXT("road"),TEXT("diner")})if(M->Web->HasWalkArea(A))for(auto& R:M->Web->CollidersMutable(A))if(R.Id==TEXT("ff:wagon23"))R.bEnabled=false;
 }
 UndressRoom6(); // ROOM6-FREEFORM-20261122: room 6 as the web built it until the next game dresses it again
}
S47J::FObj FS47Predecessor::Save() const
{
 auto O=S47J::New();
 S47J::Set(O,TEXT("opens"),OpensDay);S47J::Set(O,TEXT("assess"),AssessDay);S47J::Set(O,TEXT("weekNoted"),WeekNoted);
 if(bOlder)S47J::Set(O,TEXT("older"),true);
 if(!Seen.IsEmpty()){TArray<FString> L=Seen.Array();L.Sort();S47J::Set(O,TEXT("seen"),L);}
 if(!HeardOf.IsEmpty()){TArray<FString> L=HeardOf.Array();L.Sort();S47J::Set(O,TEXT("heard"),L);}
 if(!Tray.IsEmpty())S47J::Set(O,TEXT("tray"),Tray);
 if(Outcome!=EOutcome::None)S47J::Set(O,TEXT("outcome"),NameOf(Outcome));
 if(RadioOffDay>=0)S47J::Set(O,TEXT("radioOff"),RadioOffDay);
 if(NoraState>0)S47J::Set(O,TEXT("nora"),NoraState);
 if(bPayReturned)S47J::Set(O,TEXT("payReturned"),true);
 if(DaleDay>0)S47J::Set(O,TEXT("daleDay"),DaleDay);
 if(bLeft){S47J::Set(O,TEXT("left"),true);S47J::Set(O,TEXT("leftDay"),LeftDay);S47J::Set(O,TEXT("leftClock"),LeftClock);}
 if(CloseDay>0)S47J::Set(O,TEXT("closeDay"),CloseDay);
 if(bClosed)S47J::Set(O,TEXT("closed"),true);
 if(TakenAtReprieve>0)S47J::Set(O,TEXT("reprieve"),TakenAtReprieve);
 if(GoneNoticed>0)S47J::Set(O,TEXT("goneNoticed"),GoneNoticed);
 if(KeptDay>0)S47J::Set(O,TEXT("keptDay"),KeptDay);
 if(Outcome!=EOutcome::None)S47J::Set(O,TEXT("outcomeRead"),bOutcomeRead);
 if(ReadDay>0)S47J::Set(O,TEXT("readDay"),ReadDay); // LOOP-R12A-20261117 (optional)
 if(CreditsDay>0)S47J::Set(O,TEXT("creditsDay"),CreditsDay); // TOM-1127-23 (optional)
 if(LateBulletinDay>0)S47J::Set(O,TEXT("bulletin"),LateBulletinDay);
 if(LateThermosDay>0)S47J::Set(O,TEXT("thermosDay"),LateThermosDay);
 if(LatePostDay>0)S47J::Set(O,TEXT("postDay"),LatePostDay);
 if(LateAwayDay>0)S47J::Set(O,TEXT("awayDay"),LateAwayDay);
 // LOOP-R4A-20261117 (optional: an older save has neither)
 if(Order.Kind>=0){auto W=S47J::New();S47J::Set(W,TEXT("week"),Order.Week);S47J::Set(W,TEXT("kind"),Order.Kind);S47J::Set(W,TEXT("base"),Order.Base);S47J::Set(W,TEXT("due"),Order.Due);S47J::Set(W,TEXT("done"),Order.bDone);S47J::Set(O,TEXT("order"),W);}
 if(OrdersDone>0)S47J::Set(O,TEXT("ordersKept"),OrdersDone);
 if(DaleTaskOn()&&Asked.IsSet())S47J::Set(O,TEXT("daleAsk"),AskSave(Asked)); // N-29 (optional)
 if(!S47Dread30::Live().Done.IsEmpty()||S47Dread30::Live().PlanNight>0)S47J::Set(O,TEXT("dread"),S47Dread30::Save()); // DREAD-LEDGER-20261202 (optional; kept as loaded with s47.dread.Ledger 0, so switching it on never repeats a variant)
 if(const S47J::FObj Haunt=S47DreadHaunt::Save();Haunt.IsValid())S47J::Set(O,TEXT("haunt"),Haunt); // DREAD-SETS-20261202 (optional: only when there is something)
 if(const S47J::FObj Route=S47UfoTropes::SaveRetrace();Route.IsValid())S47J::Set(O,TEXT("retrace"),Route); // RETRACE-20261205 (N-68; optional: only when there is something)
 return O;
}
bool FS47Predecessor::Live() const{return M&&M->Freeform&&(bTest||M->Freeform->RulesLive());}
void FS47Predecessor::SettleLegacy(int32 Taken,bool bAssessmentPosted,int32 Today)
{
 if(bLegacyReprieve)
 {
  // The nights given back are kept: only a further stretch after this sends somebody else (GoneDue), not the next morning.
  bLegacyReprieve=false;
  if(TakenAtReprieve==0&&Taken>=TakenTooOften)
  {
   TakenAtReprieve=Taken;
   UE_LOG(LogTemp,Display,TEXT("S47: predecessor: a \"Not yet\" from before M7 kept at %d takings, assessment day %d"),TakenAtReprieve,AssessDay);
  }
 }
 if(bLegacyRead)
 {
  bLegacyRead=false;
  // Still in the box at the road, or on its way: not read, and OPS does not give it away.
  if(bOutcomeRead&&bAssessmentPosted)bOutcomeRead=false;
  // KEPT OPEN read before the finale was kept: it is had now (StepKept), from the day it was decided or today.
  if(Outcome==EOutcome::Stays&&bOutcomeRead&&!Seen.Contains(TEXT("kept"))){Seen.Add(TEXT("kept"));KeptDay=FMath::Max(AssessDay,Today);}
 }
}
bool FS47Predecessor::SaluteTarget(int32 I,double& Az,double& El) const
{
 if(SaluteStage<=0)return false;
 for(const FSaluteDish& D:Salute)if(D.I==I){Az=D.Az;El=D.El;return true;}
 return false;
}
void FS47Predecessor::Step(double Dt)
{
 FS47AssessMonthTest::Step(*this,Dt);
 if(!Live())return;
 auto& F=*M->Freeform;
 // A save from before M7, once the post is loaded (critic round 5).
 if(bLegacyReprieve||bLegacyRead)SettleLegacy(F.TimesTaken(),F.Mail&&(F.Mail->Holds(TEXT("ward:assessment"))||F.Mail->Coming(TEXT("ward:assessment"))),F.Day());
 if(F.InTutorial())bSawTutorial=true;
 // DALE-PLACES-20261124: what is going on where the player stands, looked at twice a second, kept for a moment after (JustOverS)
 if((PlaceSample-=Dt)<=0&&S47DalePlaces::On())
 {
  PlaceSample=.5;FString PlaceId,PlaceKey;
  if(S47DalePlaces::LiveNow(M,PlaceId,PlaceKey)){PlaceSeenId=PlaceId;PlaceSeenKey=PlaceKey;PlaceSeenClock=F.Clock();}
 }
 BuildSaro();BuildLand();Bind();
 {
  // Placed once when built, and measured again only near the player, when there is ground there to measure.
  const FVector Road=S47Legs::ORIGINS(TEXT("road"));
  const auto Close=[&](const FSpot& P){return M->Player&&FVector2D(M->Player->Pos.X-(Road.X+P.X),M->Player->Pos.Z-(Road.Z+P.Z)).Size()<300;};
  // LAND-PLACES-FIXES-20261114: a tag at a place that drifts (the cairn) goes with it, to the same offset from where it stands today
  for(FSpot& P:Land)for(const S47PredecessorText::FTagDef& D:S47PredecessorText::Tags())if(P.Id==D.Doc&&S47LandPlaceFixes::Follow(M,D.Place,P.X,P.Z,D.OffX,D.OffZ))Seat(P);
  for(FSpot& P:Land)if(!P.bSeated&&Close(P))Seat(P);
  if(!WagonSpot.bSeated&&!WagonSpot.Parts.IsEmpty()&&Close(WagonSpot))SeatWagon();
 }
 StepRadio();
 if(!BackTo.IsEmpty()&&!M->ModalOpen())
 {
  const FString Where=BackTo;BackTo.Empty();
  if(Where==TEXT("locker"))OpenLocker();else if(Where==TEXT("wagon"))OpenWagon();else if(Where==TEXT("binder"))OpenGap();
 }
 if(bLeft)
 {
  // Gone, and the save with it, until the keys are taken back: a click beside the page does not put you back in the room.
  if(M->UI&&!M->ModalOpen()&&!M->bPausedByMenu&&!(M->Flow&&M->Flow->bStarting))OpenLeft();
  return;
 }
 StepRing(Dt);
 S47DreadEcho::Step(M,Dt,bRinging); // DREAD-VOICES-20261202 (FELT-0212 D): the wrong call on this phone, the walkie's echo
 S47DreadHaunt::Step(M,Dt); // DREAD-SETS-20261202: the month's printer (nights 29-30), it waits where the player usually stands
 StepClosing();
 StepKept(Dt);
 StepAfterAssess(); // LOOP-R12A-20261117
 StepRoom6(Dt); // ROOM6-FREEFORM-20261122 (A9): also while held, so the walk in and out of room 6 (its fades hold the world) is seen
 if(F.Held())return;
 StepNews(Dt);
 StepLate(Dt);
}
void FS47Predecessor::StepNews(double Dt)
{
 auto& F=*M->Freeform;
 NewsIn-=Dt;if(NewsIn>0)return;NewsIn=2;
 if(M->World&&M->World->bBusy)return;
 const int32 Today=F.Day();
 if(Today<OpensDay)return;
 const FString Letter=TEXT("letter");
 // The first letter is in the box at the road when the shift starts, with the flag up (or in the tray, without post).
 if(!Seen.Contains(Letter)&&!Tray.Contains(Letter)&&!InMailbox(Letter))Send(Letter,true);
 // LOOP-R3A-20261116: the new game's letter is short; how she assesses the station comes on its own sheet with the day's round (Monday,
 // the first day), never twice (read: Seen; waiting: the tray, the box or the carrier's bag)
 {const FString Rules=TEXT("rules");const bool bRulesDue=CVarS47WardRulesDay2.GetValueOnGameThread()<=0||Today>OpensDay;if(bRulesDue&&!bOlder&&!Seen.Contains(Rules)&&!Tray.Contains(Rules)&&!InMailbox(Rules)&&!(F.Mail&&F.Mail->Coming(TEXT("ward:")+Rules)))Send(Rules);}
 // Ward's office is shut from 21:00 to 08:00: her letter and her answers wait in the tray and are told the next morning.
 const bool bWardOpen=WardAvailable();
 // Not during the first shift, which clears its own messages at the end: told after it, wherever the letter lies (M7).
 if(bWardOpen&&!bLetterTold&&!F.InTutorial()&&(Tray.Contains(Letter)||InMailbox(Letter)))
 {
  bLetterTold=true;
  // Critic round 5: right after the first shift the toast FIRST SHIFT COMPLETE and the HUD's card already say where the letter is;
  // a third time is noise. Told by toast after a Continue, or when the card is on something else.
  const bool bCardSays=bSawTutorial&&InMailbox(Letter)&&FS47FreeformSession::LetterWaits(F.Objective());
  if(M->UI&&!bCardSays)M->UI->Toast(InMailbox(Letter)?TEXT("There is a letter from Dr. Ward's office in the mailbox at the road."):TEXT("There is a letter from Dr. Ward's office in the OPS tray."),6);
  UE_LOG(LogTemp,Display,TEXT("S47: predecessor: Ward's letter %s, day %d, %s"),InMailbox(Letter)?TEXT("in the mailbox"):TEXT("in the tray"),Today,*DateText(Today));
  M->RequestAutosave();
 }
 // A third stretch of lost time is answered before anything else that morning (M7).
 StepWarnings();
 if(Outcome==EOutcome::Gone)return;
 StepEarlyRouting(); // CASES-WARD-20261124 (s47.ward.OriginalsEarly): ROUTING 7 at the turn into week three
 // The Monday sheet; after KEPT OPEN, a shorter one with nothing to win.
 const int32 Week=(Today-1)/7;
 if(bWardOpen&&Week>WeekNoted&&Today>=OpensDay&&(Outcome==EOutcome::None||KeptOpen()))
 {
  WeekNoted=Week;const FString Id=FString::Printf(TEXT("week-%d"),Week);
  // CASE-HONEST-20261203 (s47.case.Honest): her answer to the field reports filed since the last note, before the count, so that what
  // an agreeing one adds (inside the week's cap) is in the ledger below; empty with none, or with the switch at 0. In the kept-open note
  // too. After her verdict (Outcome other than None, not kept open) there is no Monday note and no answer: her letter closed the month.
  const FString Reports=F.HonestWardLine(Today);
  const FTally C=Count();
  const double Pace=double(C.Filed)/FMath::Max(1.,double(Today-OpensDay));
  F.RecordEvidence(TEXT("ward-")+Id,KeptOpen()?X::KeptNote(Week,C.Filed,C.Dishes,C.Arrears,DateText(FiscalEndDay()),C.Taken,C.Arrears>=CarriedWarn?LeverWords(C):FString())+Reports
   :X::WeekNote(Week,C.Filed,C.Concluded,C.Dishes,C.Clean,C.Arrears,FMath::Max(0,AssessDay-Today),DateText(AssessDay),Points(C),PointsToStay,C.Taken,C.Land,Decide(C)==EOutcome::Stays,LeverWords(C),C.Reprieved,C.Field)
    +MondayExtra(Week,C,Today)+Reports+(KeptOpen()||!LedgerOn()?FString():LedgerText(C))); // CASES-WARD-20261124 (s47.ward.Ledger)
  // By post, with the next round (the flag says so), or in the tray where there is none.
  const bool bByPost=F.Mail&&F.Mail->Live();
  Send(Id);
  if(M->UI&&!bByPost)M->UI->Toast(TEXT("Dr. Ward's Monday note is in the OPS tray."),5);
  UE_LOG(LogTemp,Display,TEXT("S47: predecessor: week %d note, filed %d, pace %.2f, points %d of %d, taken %d"),Week,C.Filed,Pace,Points(C),PointsToStay,C.Taken);
  M->RequestAutosave();
 }
 // Day 25 (LOOP-R11A-20261117; was 22): the county's inspector writes ahead of the assessment (M7), about the first thing he will look at.
 if(bWardOpen&&Outcome==EOutcome::None&&Today>=OpensDay+InspectorAfter&&Today<AssessDay&&!Seen.Contains(TEXT("inspector")))
 {
  Seen.Add(TEXT("inspector"));
  const FTally C=Count();
  F.RecordEvidence(TEXT("ward-inspector"),X::Inspector(DateText(Today),DateText(AssessDay),FS47Predecessor::Weakest(C)));
  const bool bByPost=F.Mail&&F.Mail->Live();
  Send(TEXT("inspector"));
  if(M->UI&&!bByPost)M->UI->Toast(TEXT("A letter from the county inspector is in the OPS tray."),5);
  UE_LOG(LogTemp,Display,TEXT("S47: predecessor: the county inspector writes on day %d, first about %d"),Today,FS47Predecessor::Weakest(C));
  M->RequestAutosave();
 }
 // LOOP-R4A-20261117: the middle of the month, and the week's order (looked at every few seconds; a Count is not free)
 if(bWardOpen)StepMid(Today);
 OrderLook-=Dt;
 if(OrderLook<=0&&Order.Kind>=0&&!Order.bDone&&Outcome==EOutcome::None)
 {
  OrderLook=5;
  if(StepOrder(Count(),Today))
  {
   F.EarnOutside(OrderPay,TEXT("Dr. Ward's order"));
   F.RecordEvidence(FString::Printf(TEXT("ward-order-%d"),Order.Week),FString::Printf(TEXT("Dr. Ward asked for %s by day %d, and had it. $%d from her office, outside the field allowance."),OrderWords(Order.Kind),Order.Due,OrderPay));
   if(M->UI)M->UI->Toast(FString::Printf(TEXT("Dr. Ward's order for the week is met: $%d from her office."),OrderPay),5);
   UE_LOG(LogTemp,Display,TEXT("S47: predecessor: week %d order (%d) met on day %d, %d kept"),Order.Week,Order.Kind,Today,OrdersDone);
   M->RequestAutosave();
  }
 }
 // The case's sheets turn up Reyes's note, once it is open.
 for(const X::FCaseNote& N:X::CaseNotes())
 {
  if(Seen.Contains(N.Doc)||Tray.Contains(N.Doc))continue;
  for(int32 Line=0;Line<FS47FreeformCases::CaseCount;++Line)if(FString(FS47FreeformCases::Def(Line).Title)==N.CaseTitle)
   if(const auto* K=F.CaseFile().Get(Line);K&&K->bOpen)
   {
    Tray.Add(N.Doc);
    if(M->UI)M->UI->Toast(TEXT("A note in Reyes's hand turned up among the old sheets for this case. It is in the OPS tray."),6);
    UE_LOG(LogTemp,Display,TEXT("S47: predecessor: case %s turned up %s"),N.CaseTitle,N.Doc);
    M->RequestAutosave();
   }
 }
 // T16-17: Reyes's folder, back by post from the sheriff's office (S47PredecessorBook.cpp).
 StepBook();
 // What the air has said.
 // The CB lines about the carrier off the old grade and the white wagon on the flat (S47RadioTips.cpp, cb35 and cb36).
 if(F.Tips&&(F.Tips->Said().Contains(TEXT("cb35"))||F.Tips->Said().Contains(TEXT("cb36"))))Hear(WagonId);
 // Somebody who knows a little more than the rest telephones, once, when the player has gone far enough to be noticed.
 if(NoraState==0&&Known()>=5&&!bRinging&&!S47DreadEcho::Ringing()) // DREAD-VOICES-20261202: never over the wrong call's ring
 {
  const double Hour=FMath::Fmod(F.Clock(),86400.)/3600.;
  if(Hour>=20&&Hour<23.5&&M->World&&M->World->Area==TEXT("saro")&&!M->World->bDriving&&!M->OneAtATime()&&F.Clock()>=NoraNext)
  {
   bRinging=true;RingLeft=45;NoraNext=F.Clock()+86400.;
   if(CVarS47PhoneRingEarshot.GetValueOnGameThread()<=0)
   {
    if(M->Audio){FS47Sound O;O.Gain=.45f;O.bLoop=true;M->Audio->LoopSfx(RingKey,TEXT("phoneRing"),O);}
    if(M->UI)M->UI->Toast(TEXT("The control room phone is ringing."),5);
   }
   else{bRingHeard=bRingToasted=false;RingSound();} // TOMTEST-20261125: heard only in earshot of the phone
   UE_LOG(LogTemp,Display,TEXT("S47: predecessor: the phone rings: %d known%s"),Known(),CVarS47PhoneRingEarshot.GetValueOnGameThread()>0&&!bRingHeard?TEXT(" (out of earshot: unheard)"):TEXT(""));
  }
 }
 StepBench();
 StepDale();
 // The assessment. It costs nothing that was secured; it only reads it.
 // LOOP-R11A-20261117: in her hours only (AssessDue), so that her call can come first.
 if(AssessDue(Today,AssessDay,F.Clock())&&Outcome==EOutcome::None&&!F.InTutorial()&&!M->OneAtATime()&&!(M->World&&M->World->bDriving))
 {
  Outcome=Decide(Count());Decided();
  M->RequestAutosave(true);
 }
}
bool FS47Predecessor::Meets(const TCHAR* Needs) const
{
 if(!Needs)return true;
 const FString Need=Needs;
 if(Need==TEXT("known6"))return Known()>=6;
 if(!M||!M->Freeform)return Seen.Contains(Need);
 const auto& F=*M->Freeform;
 if(Need==TEXT("taken"))return F.TimesTaken()>0;
 if(Need==TEXT("taken2"))return F.TimesTaken()>=TakenTooOften-1;
 if(Need==TEXT("filed1")||Need==TEXT("filed10"))return Count().Filed>=(Need==TEXT("filed1")?1:10);
 if(Need==TEXT("branch1"))return F.Field&&F.Field->ArrayWear().bActive&&F.Field->ArrayWear().Restored.Num()>0;
 if(Need==TEXT("assess3"))return Outcome==EOutcome::None&&AssessDay-F.Day()<=3&&AssessDay>=F.Day();
 if(Need==TEXT("late")){const double Hour=FMath::Fmod(F.Clock(),86400.)/3600.;return Hour>=2&&Hour<4.5;}
 // M7, weeks two to four: what has really gone on. The visitors' own flags (FS47Visitors::Has), somebody in Caliche gone from their
 // post, an assessment filed on any case, a case open, the array still half down, the last week before the assessment.
 if(Need.StartsWith(TEXT("visit:")))return F.Visitors&&F.Visitors->Has(Need.Mid(6));
 // CASE-TOKENS-20261202: "access:nightwatch", a case's access while s47.case.Tokens acts on it
 if(Need.StartsWith(TEXT("access:")))return S47CaseTokens::Live(F,TEXT("access.")+Need.Mid(7));
 if(Need==TEXT("town:away"))return !LateAway().IsEmpty();
 if(Need==TEXT("filed:case")){for(int32 Line=0;Line<FS47FreeformCases::CaseCount;++Line)if(const auto* K=F.CaseFile().Get(Line);K&&K->bConcluded)return true;return false;}
 // "case:6": open and not yet filed; "case:6+minute_chart": and that trace kept.
 if(Need.StartsWith(TEXT("case:"))){FString Num=Need.Mid(5),Kept;if(!Need.Mid(5).Split(TEXT("+"),&Num,&Kept))Num=Need.Mid(5);const auto* K=F.CaseFile().Get(FCString::Atoi(*Num));return K&&K->bOpen&&!K->bConcluded&&(Kept.IsEmpty()||F.HasFinding(Kept));}
 // Wagon 23 seen and its call-out read in the first weeks, and the trip meter not yet: somebody has been at it since.
 if(Need==TEXT("trip_due"))return Seen.Contains(WagonId)&&Seen.Contains(TEXT("callout"))&&!Seen.Contains(TEXT("trip"))&&F.Day()>=LateTripDay;
 if(Need==TEXT("array_low"))return F.AvailableDishCount()<20;
 // D46-20261110 (D46-3): the first night's array found turned (its field record), said on the second or third day and not after.
 if(Need==TEXT("turned1"))return F.HasFinding(FS47Happenings::FirstTurnKey)&&F.Day()>=2&&F.Day()<=3;
 if(Need==TEXT("assess7"))return Outcome==EOutcome::None&&AssessDay-F.Day()<=7&&AssessDay-F.Day()>3;
 // ROOM6-FREEFORM-20261122 (A9): the shop man has Reyes's key for the player, the morning after night 21 (s47.motel.Room6)
 if(Need==TEXT("r6:due"))return Room6KeyDue(Room6On(),F.Day(),HasRoom6Key());
 // STORY-REST-20261201 (T4, s47.story.Rest1201): Dr. Ward's MERIDIAN topics, each once its trace is in hand (FS47SaroKnows Met):
 // the contract's carbon, her office's telex about a night not sent, all eight threads (or Reyes's page behind April's file).
 if(Need.StartsWith(TEXT("meridian:")))
 {
  if(!Rest1201On()||!F.SaroKnows)return false;
  using SK=FS47SaroKnows;const SK::FState& St=F.SaroKnows->State();
  if(Need==TEXT("meridian:contract"))return SK::Met(St,SK::EClue::Contract);
  if(Need==TEXT("meridian:ahead"))return SK::Met(St,SK::EClue::WardAhead);
  if(Need==TEXT("meridian:all"))return St.ReyesDay>0||SK::MetCount(St)>=int32(SK::EClue::Count);
  return false;
 }
 return Seen.Contains(Need);
}
const S47PredecessorText::FBark* FS47Predecessor::NextBark(bool bSecondToday) const
{
 const int32 Today=M&&M->Freeform?M->Freeform->Day():1;
 for(const X::FBark& B:X::Barks())if(!Seen.Contains(FString(TEXT("bark_"))+B.Id)&&Today>=B.FromDay&&Meets(B.Needs)&&(!bSecondToday||DayOneSecond(B.Id)))return &B;
 return nullptr;
}
// D45-20261110 (D45-26): Dale on the first day. His hello on the walkie once the first shift is done, then the line about his bench;
// and a second line that day only for something the player went and did out there.
bool FS47Predecessor::DayOneSecond(const TCHAR* Id){return Id&&(FCString::Strcmp(Id,TEXT("tag"))==0||FCString::Strcmp(Id,TEXT("locker"))==0||FCString::Strcmp(Id,TEXT("mine"))==0);}
int32 FS47Predecessor::BarksSaid() const{int32 N=0;for(const FString& S:Seen)N+=S.StartsWith(TEXT("bark_"))?1:0;return N;}
bool FS47Predecessor::SecondBarkToday() const
{
 if(!M||!M->Freeform||M->Freeform->Day()!=1||DaleDay!=1)return false;
 return BarksSaid()<2&&!(DaleMissDay==1&&DaleMisses>=2);
}
bool FS47Predecessor::HelloWaitsForWalkie() const
{
 if(!M||!M->Freeform||M->Freeform->Day()!=1)return false;
 return M->Freeform->InTutorial()||(M->FieldRadio&&M->FieldRadio->Owned()&&!(DaleMissDay==1&&DaleMisses>=2));
}
void FS47Predecessor::StepBench()
{
 // Once his hello has had its time on the set, and he is off the air: no take of his for it yet, so the set's own voice and the caption.
 if(BenchAt<0||FPlatformTime::Seconds()<BenchAt||!M||!M->FieldRadio||M->FieldRadio->Hailing()||FS47FieldRadio::DaleOnAir(M)||M->ModalOpen())return;
 BenchAt=-1;
 const bool bSaid=M->FieldRadio->Message(FString(TEXT("DALE: "))+X::WalkieLine(TEXT("bench")));
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: Dale on the walkie: his bench%s"),bSaid?TEXT(""):TEXT(" (not heard: the set is not on his channel)"));
}
bool FS47Predecessor::BigHissDue(double H,double BigHour,bool bAtDesk,int32 HissNight,int32 Night)
{
 return bAtDesk&&HissNight!=Night&&FS47Happenings::DaleHushAt(H,BigHour);
}
void FS47Predecessor::StepDale()
{
 auto& F=*M->Freeform;
 // LOOP-R10A (9): his bench is empty before the big night. No hail with his due line now; at the desk, once, his channel opens on nobody.
 if(F.Happenings&&F.Happenings->DaleHushedForBig())
 {
  const int32 Night=FS47FreeformSession::NightOf(F.Clock());
  const double H=FS47Happenings::NightHour(F.Clock()),Big=F.Happenings->BigPlan().Hour;
  if(!M->ModalOpen()&&M->FieldRadio&&BigHissDue(H,Big,FS47FieldRadio::InSaroBuilding(M),DaleHissNight,Night)&&M->FieldRadio->EmptyHiss())
  {
   DaleHissNight=Night; // (by the night, not DaleDay: past midnight that would hold back the next day's hail)
   UE_LOG(LogTemp,Display,TEXT("S47: predecessor: Dale's channel opens at the desk and nobody is on it, %.2f h before the big night (%.2f h); his due line waits"),Big-H,H);
  }
  return;
 }
 const bool bSecond=SecondBarkToday(); // D45-20261110
 if(F.InTutorial()||(DaleDay==F.Day()&&!bSecond)||!M->FieldRadio||M->ModalOpen())return;
 // One hail out at a time, and after one that nobody answered, a while before the next.
 if(M->FieldRadio->Hailing()||F.Clock()<DaleRetryClock)return;
 // Not into the middle of something: an event under way, a light that is taking someone, or something near enough to break up the
 // set. His call is a noise of its own, and the player did not choose it.
 if(M->OneAtATime()||(F.Taken&&F.Taken->Busy())||M->FieldRadio->PresenceLevel()>.01)return;
 // Not on top of another message: wait until the last one has had its time on the screen.
 if(M->UI){const FString Last=M->UI->LastDescription();if(Last!=ToastSeen){ToastSeen=Last;ToastAt=FPlatformTime::Seconds();}}
 if(FPlatformTime::Seconds()-ToastAt<9)return;
 const X::FBark* B=NextBark(bSecond);if(!B)return;
 // WALKIE-USE-20261108: he hails first, and says it only to somebody who answers (T). No set in hand, or the set on another
 // channel: it waits, and is on a message slip by the phone (UsePhone).
 const FString Id=B->Id;const TWeakPtr<uint8> Guard=Life;
 FS47FieldRadio::FHail Words;Words.First=X::WalkieLine(TEXT("hail"));Words.Again=X::WalkieLine(TEXT("hail_again"));Words.GiveUp=X::WalkieLine(TEXT("hail_gone"));
 if(!M->FieldRadio->Hail(Words,[this,Guard,Id]{if(Guard.IsValid())SayBark(Id);},[this,Guard]{if(Guard.IsValid())MissedHail();}))return;
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: Dale hails on the walkie for %s, day %d"),*Id,F.Day());
}
void FS47Predecessor::SayBark(const FString& Id)
{
 if(!M||!M->FieldRadio||!M->Freeform)return;
 const X::FBark* B=nullptr;for(const X::FBark& Each:X::Barks())if(Id==Each.Id)B=&Each;
 // Already on the slip by the phone, or no longer his to say: a word of his own instead.
 FString Line=B&&!Seen.Contains(FString(TEXT("bark_"))+B->Id)?FString(B->Line):X::WalkieLine(*NoAmber(TEXT("evening"),DaleLastOrdinary));
 if(bDaleMissed)Line=X::WalkieLine(TEXT("finally"))+TEXT(" ")+Line;
 const bool bHello=B&&FCString::Strcmp(B->Id,TEXT("hello"))==0&&!Seen.Contains(TEXT("bark_hello")); // D45-20261110
 if(!M->FieldRadio->Message(FString(TEXT("DALE: "))+Line))return;
 bDaleMissed=false;DaleMisses=0;
 if(B){Seen.Add(FString(TEXT("bark_"))+B->Id);DaleDay=M->Freeform->Day();}
 // D45-20261110: after his hello (its caption's reading time, and a breath), the line about his bench
 if(bHello)BenchAt=FPlatformTime::Seconds()+FMath::Clamp(3.+Line.Len()/18.,6.,11.)+1.5;
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: Dale on the walkie: %s, day %d"),*Id,M->Freeform->Day());
 M->RequestAutosave();
}
void FS47Predecessor::MissedHail()
{
 if(!M||!M->Freeform)return;
 auto& F=*M->Freeform;
 if(DaleMissDay!=F.Day()){DaleMissDay=F.Day();DaleMisses=0;}
 ++DaleMisses;bDaleMissed=true;
 // He tries again in a while; twice unanswered and it waits for the slip by the phone, or tomorrow.
 DaleRetryClock=F.Clock()+45*60.;
 if(DaleMisses>=2)
 {
  DaleDay=F.Day();
  // His line goes on the slip by the phone (UsePhone): the control room phone rings once, short, for whoever is in the building (M7).
  // (TOMTEST-20261125: only in earshot of the phone, and from it; s47.phone.RingEarshot)
  FVector PhoneAt;
  if(!bRinging&&M->Audio&&PhoneHeard(M,PhoneAt)){S47DreadEcho::Yield(M);FS47Sound O;O.Gain=.3f;if(!PhoneAt.IsZero())O.At=PhoneAt;M->Audio->Sfx(TEXT("phoneRing"),O);}
 }
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: Dale's hail went unanswered (%d today)"),DaleMisses);
}
const TCHAR* FS47Predecessor::DaleReply(const FDaleCall& C)
{
 const double HourNow=FMath::IsFinite(C.Hour)?FMath::Fmod(FMath::Max(0.,C.Hour),24.):20.;
 // Asleep, or on the road home: nobody at his bench, and nothing comes back.
 if((HourNow>=3.5&&HourNow<7.5)||(HourNow>=17.&&HourNow<18.))return nullptr;
 if(C.Answered>=4)return nullptr;
 if(C.Answered==3)return TEXT("enough");
 // DALEHINT-20261117: called from where he sent the player, his word for it (once: the caller clears bAtAsk once it is said).
 if(C.bAtAsk&&!C.bDriving)return TEXT("ask");
 if(C.SinceLast<20*60.)return TEXT("again");
 if(C.bMissed)return TEXT("missed");
 if(C.bDriving)return TEXT("driving");
 if(C.bLostTime)return TEXT("hours");
 if(HourNow>=2.&&HourNow<3.5)return C.bInside?TEXT("late_in"):TEXT("late_out");
 if(HourNow<2.)return TEXT("midnight");
 if(HourNow<17.)return TEXT("day");
 if(C.bAtStation)return TEXT("station");
 if(C.bArrayDown)return TEXT("array");
 if(C.bFarOut)return TEXT("far");
 return TEXT("evening");
}
FString FS47Predecessor::AnswerWalkie()
{
 if(!Live()||!M||!M->Freeform||bLeft)return FString();
 auto& F=*M->Freeform;
 const double ClockNow=F.Clock();const int32 Today=F.Day();
 if(DaleAnsweredDay!=Today){DaleAnsweredDay=Today;DaleAnswered=0;}
 FDaleCall C;
 C.Hour=FMath::Fmod(FMath::Max(0.,ClockNow),86400.)/3600.;
 C.bDriving=M->World&&M->World->bDriving;
 C.bAtStation=!C.bDriving&&FS47FieldRadio::InSaroBuilding(M);
 C.bInside=F.Taken&&F.Taken->Indoors();
 C.bFarOut=!C.bInside&&!C.bDriving&&M->Web&&M->Web->Area()!=TEXT("saro");
 C.bMissed=bDaleMissed;C.bLostTime=F.TimesTaken()>DaleHoursTold;C.bArrayDown=F.AvailableDishCount()<24;
 C.SinceLast=ClockNow-DaleLastClock;C.Answered=DaleAnswered;
 // DALEHINT-20261117: at the place of what he last sent the player to check, with a word of his written for it.
 const FString AskWords=X::AskLine(Asked.Kind,Asked.Place,Asked.Region,int32(GetTypeHash(Asked.Kind+Asked.Place)%7u)+Today);
 {
  double RoadX=0,RoadZ=0;
  C.bAtAsk=!AskWords.IsEmpty()&&AskHolds(Asked,ClockNow)&&M->Player&&M->Web&&S47OpenLand::RoadOf(M->Web->Area(),M->Player->Pos.X,M->Player->Pos.Z,RoadX,RoadZ)
   &&AtAsk(Asked,ClockNow,FVector2D(RoadX,RoadZ));
 }
 // LOOP-R4C: on the big night's night, from three quarters of an hour before it, nobody comes back (FS47Happenings::DaleHushedForBig).
 if(F.Happenings&&F.Happenings->DaleHushedForBig())
 {
  UE_LOG(LogTemp,Display,TEXT("S47: predecessor: Dale does not answer the walkie at %.1f h: the big night is close"),C.Hour);
  return FString();
 }
 const TCHAR* Id=DaleReply(C);
 if(!Id)
 {
  UE_LOG(LogTemp,Display,TEXT("S47: predecessor: Dale does not answer the walkie at %.1f h (%d today)"),C.Hour,DaleAnswered);
  return FString();
 }
 // WALKIE-NOISE-20261124 and DALE-ORBHINT-20261124: one word of his own in place of anything but "enough" and his word at a place he
 // sent the player to, at most one a call: first that the set carried out there tonight, else the lights just seen.
 if(FCString::Strcmp(Id,TEXT("enough"))!=0&&FCString::Strcmp(Id,TEXT("ask"))!=0&&!F.InTutorial())
 {
  const int32 NightNow=FS47FreeformSession::NightOf(ClockNow);
  const uint32 Roll=uint32(Today)*2654435761u+uint32(DaleAnswered)*7919u+uint32(Lights.Sighting)*31u+uint32(NightNow);
  if(bNoiseOwed&&NoiseNight!=NightNow)bNoiseOwed=false;
  if(bNoiseOwed&&S47WalkieNoise::On())
  {
   bNoiseOwed=false;NoiseLast=S47WalkieNoise::PickDale(NoiseLast,Roll);
   ++DaleAnswered;DaleLastClock=ClockNow;
   const TCHAR* Line=S47WalkieNoise::DaleIds()[NoiseLast];
   UE_LOG(LogTemp,Display,TEXT("S47: predecessor: Dale heard the set break up out there tonight: %s (in place of %s)"),Line,Id);
   return FString(TEXT("DALE: "))+X::WalkieLine(Line);
  }
  // DALE-PLACES-20261124: what is going on where the player stands now, or was a moment ago: once an event
  if(S47DalePlaces::On())
  {
   if(PlaceNight!=NightNow){PlaceNight=NightNow;PlaceLinesTonight.Reset();}
   FString PlaceId,PlaceKey;
   if(!S47DalePlaces::LiveNow(M,PlaceId,PlaceKey)&&ClockNow-PlaceSeenClock<=S47DalePlaces::JustOverS&&ClockNow>=PlaceSeenClock){PlaceId=PlaceSeenId;PlaceKey=PlaceSeenKey;}
   if(!PlaceId.IsEmpty()&&!PlaceKeysSaid.Contains(PlaceKey))
   {
    const FString Line=S47DalePlaces::Pick(PlaceId,PlaceLastLine,PlaceLinesTonight,Roll);
    if(!Line.IsEmpty())
    {
     PlaceKeysSaid.Add(PlaceKey);PlaceLinesTonight.Add(Line);PlaceLastLine=Line;
     ++DaleAnswered;DaleLastClock=ClockNow;
     S47DalePlaces::EBucket B;const TCHAR* Sp=nullptr;S47DalePlaces::Of(PlaceId,B,Sp);
     UE_LOG(LogTemp,Display,TEXT("S47: predecessor: called where %s is going on (%s%s%s): Dale's word %s (in place of %s)"),*PlaceId,S47DalePlaces::BucketName(B),Sp?TEXT(", "):TEXT(""),Sp?Sp:TEXT(""),*Line,Id);
     return FString(TEXT("DALE: "))+X::WalkieLine(*Line);
    }
   }
  }
  if(S47DaleLights::On())
   if(const TCHAR* Line=S47DaleLights::Take(Lights,ClockNow,NightNow,!Seen.Contains(TEXT("dale_lights_first")),Roll))
   {
    ++DaleAnswered;DaleLastClock=ClockNow;
    if(FCString::Strcmp(Line,TEXT("lights_first"))==0){Seen.Add(TEXT("dale_lights_first"));M->RequestAutosave();}
    UE_LOG(LogTemp,Display,TEXT("S47: predecessor: called %.0f game min after the low lights were seen%s: Dale's word %s (in place of %s), %d tonight"),(ClockNow-Lights.SeenClock)/60.,Lights.bAway?TEXT(" away on the land"):TEXT(""),Line,Id,Lights.Tonight);
    return FString(TEXT("DALE: "))+X::WalkieLine(Line);
   }
 }
 ++DaleAnswered;DaleLastClock=ClockNow;
 // A line of his that is due he says now, in place of the grumble: he was going to call anyway. Not to a call he has had enough of.
 if(FCString::Strcmp(Id,TEXT("ask"))==0)
 {
  // Had once: a second call from the same place gets his grumble.
  Asked.bSaid=true;bDaleMissed=false;DaleMisses=0;
  UE_LOG(LogTemp,Display,TEXT("S47: predecessor: called from the place he sent the player to (%s at %s): Dale's word for it"),*Asked.Kind,*Asked.Place);
  return FString(TEXT("DALE: "))+AskWords;
 }
 const X::FBark* Due=FCString::Strcmp(Id,TEXT("again"))!=0&&FCString::Strcmp(Id,TEXT("enough"))!=0&&DaleDay!=Today&&!F.InTutorial()?NextBark():nullptr;
 if(Due)
 {
  Seen.Add(FString(TEXT("bark_"))+Due->Id);DaleDay=Today;bDaleMissed=false;DaleMisses=0;
  if(FCString::Strcmp(Due->Id,TEXT("hello"))==0)BenchAt=FPlatformTime::Seconds()+14.; // D45-20261110: then his bench, after the answer
  UE_LOG(LogTemp,Display,TEXT("S47: predecessor: called on the walkie, Dale says his due line %s"),Due->Id);
  M->RequestAutosave();
  return FString(TEXT("DALE: "))+Due->Line;
 }
 if(FCString::Strcmp(Id,TEXT("missed"))==0){bDaleMissed=false;DaleMisses=0;}
 if(FCString::Strcmp(Id,TEXT("hours"))==0)DaleHoursTold=F.TimesTaken();
 // DALE-PLACES-20261124: never the same words twice running where he has others (Tom, d201: "Antennas down..." twice)
 // STORY-REST-20261201 (TEKST_KRITIKK 8, s47.story.Rest1201): never his recorded "The amber is normal" (ARRAY says otherwise)
 const FString Said=NoAmber(S47DalePlaces::On()?S47DalePlaces::Variant(Id,DaleLastOrdinary,uint32(Today)*31u+uint32(DaleAnswered)*7u):FString(Id),DaleLastOrdinary);
 DaleLastOrdinary=Said;
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: Dale answers the walkie: %s at %.1f h"),*Said,C.Hour);
 return FString(TEXT("DALE: "))+X::WalkieLine(*Said);
}
// DALEHINT-20261117: what he last sent the player to check (S47Predecessor.h FDaleAsk).
FS47Predecessor::FDaleAsk FS47Predecessor::AskAt(const US47Main* InMain,const TCHAR* Kind,const FString& PlaceId,bool bAt,double SiteX,double SiteZ,double Radius)
{
 FDaleAsk A;
 // The flat-top rock is the late mission's ground: not a word about it.
 if(!Kind||!*Kind||PlaceId==TEXT("saucer_rock"))return A;
 const FS47EventPlace* P=InMain&&InMain->Freeform&&InMain->Freeform->EventPlaces?InMain->Freeform->EventPlaces->Find(PlaceId):nullptr;
 if(!P&&!bAt)return A;
 A.Kind=Kind;A.Place=PlaceId;A.Region=P?P->Region:FString();
 A.X=bAt?SiteX:P->X;A.Z=bAt?SiteZ:P->Z;
 A.Radius=Radius>0?Radius:FMath::Max(45.,(P?P->Radius:12.)+30.);
 return A;
}
double FS47Predecessor::NoonAfter(double Clock)
{
 return (FMath::FloorToDouble((Clock-8*3600.)/86400.)+1)*86400.+12*3600.;
}
// N-29: his task in a save, and back (dropped once its noon has passed at the clock loaded; a clock below 0: not known, kept)
S47J::FObj FS47Predecessor::AskSave(const FDaleAsk& A)
{
 auto O=S47J::New();
 S47J::Set(O,TEXT("kind"),A.Kind);S47J::Set(O,TEXT("place"),A.Place);if(!A.Region.IsEmpty())S47J::Set(O,TEXT("region"),A.Region);
 if(!A.Title.IsEmpty())S47J::Set(O,TEXT("title"),A.Title);
 if(A.bFieldLead)S47J::Set(O,TEXT("fieldLead"),true);
 S47J::Set(O,TEXT("x"),A.X);S47J::Set(O,TEXT("z"),A.Z);S47J::Set(O,TEXT("radius"),A.Radius);S47J::Set(O,TEXT("until"),A.Until);
 if(A.DueBy>0)S47J::Set(O,TEXT("dueBy"),A.DueBy);
 if(A.bSaid)S47J::Set(O,TEXT("said"),true);if(A.bReached)S47J::Set(O,TEXT("reached"),true);if(A.bLapsed)S47J::Set(O,TEXT("lapsed"),true);
 return O;
}
bool FS47Predecessor::AskLoad(const S47J::FObj& O,double Clock,FDaleAsk& Out)
{
 if(!O.IsValid())return false;
 FDaleAsk A;
 A.Kind=S47J::Str(O,TEXT("kind"));A.Place=S47J::Str(O,TEXT("place"));A.Region=S47J::Str(O,TEXT("region"));
 A.Title=S47J::Str(O,TEXT("title")).Left(120);A.bFieldLead=S47J::Bool(O,TEXT("fieldLead"));
 A.X=S47J::Num(O,TEXT("x"));A.Z=S47J::Num(O,TEXT("z"));A.Radius=S47J::Num(O,TEXT("radius"),45);A.Until=S47J::Num(O,TEXT("until"));A.DueBy=S47J::Num(O,TEXT("dueBy"));
 A.bSaid=S47J::Bool(O,TEXT("said"));A.bReached=S47J::Bool(O,TEXT("reached"));A.bLapsed=S47J::Bool(O,TEXT("lapsed"));
 if(!A.IsSet()||A.Place.IsEmpty()||!FMath::IsFinite(A.X)||!FMath::IsFinite(A.Z)||!FMath::IsFinite(A.Radius)||A.Radius<=0||!FMath::IsFinite(A.Until)||A.Until<=0||!FMath::IsFinite(A.DueBy))return false;
 if(FMath::IsFinite(Clock)&&Clock>=0&&Clock>=A.Until)
 {
  UE_LOG(LogTemp,Display,TEXT("S47: predecessor: Dale's task %s at %s was past its time at the load (until clock %.0f, clock %.0f): dropped"),*A.Kind,*A.Place,A.Until,Clock);
  return false;
 }
 Out=A;return true;
}
bool FS47Predecessor::AskHolds(const FDaleAsk& A,double Clock){return A.IsSet()&&!A.bSaid&&FMath::IsFinite(Clock)&&Clock<A.Until;}
bool FS47Predecessor::AtAsk(const FDaleAsk& A,double Clock,const FVector2D& Player)
{
 return AskHolds(A,Clock)&&FVector2D::Distance(Player,FVector2D(A.X,A.Z))<=A.Radius;
}
bool FS47Predecessor::NoteAsk(US47Main* InMain,const FDaleAsk& A)
{
 if(!A.IsSet()||!InMain||!InMain->IsFreeform()||!InMain->Freeform)return false;
 FS47Predecessor* D=InMain->Freeform->Predecessor.Get();
 if(!D||!D->Live()||D->bLeft)return false;
 if((A.bFieldLead||D->Asked.bFieldLead)&&D->TaskOpen(InMain->Freeform->Clock()))return false;
 D->Asked=A;D->Asked.bSaid=false;D->Asked.Until=NoonAfter(InMain->Freeform->Clock());
 D->Asked.bReached=D->Asked.bLapsed=false;D->Asked.DueBy=S47EventsWait::On()?S47EventsWait::TaskDueBy(InMain->Freeform->Clock()):0; // EVENTS-WAIT-20261127
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: Dale sent the player to check %s at %s (%.0f %.0f, %.0f m), until clock %.0f"),*A.Kind,*A.Place,A.X,A.Z,A.Radius,D->Asked.Until);
 S47NightShape::Drawn(InMain->Freeform->Clock(),FString::Printf(TEXT("Dale's task %s at %s"),*A.Kind,*A.Place)); // NIGHT-SHAPE-20261203: the Journey
 return true;
}
TFunction<void()> FS47Predecessor::WillAsk(US47Main* InMain,const FDaleAsk& A,TFunction<void()> Then)
{
 if(!A.IsSet())return Then;
 const TWeakObjectPtr<US47Main> Weak(InMain);
 return [Weak,A,Then]{if(Weak.IsValid())NoteAsk(Weak.Get(),A);if(Then)Then();};
}
// EVENTS-WAIT-20261127 (S47EventsWait.h): Dale's last task, out or not.
bool FS47Predecessor::TaskOpenAt(const FDaleAsk& A,double Clock)
{
 return A.IsSet()&&!A.bSaid&&!A.bReached&&!A.bLapsed&&FMath::IsFinite(Clock)&&Clock<(A.DueBy>0?A.DueBy:A.Until);
}
bool FS47Predecessor::TaskOpen(double Clock)
{
 if(!Asked.IsSet()||Asked.bSaid||Asked.bReached||Asked.bLapsed)return false;
 if(!TaskOpenAt(Asked,Clock))
 {
  Asked.bLapsed=true;
  UE_LOG(LogTemp,Display,TEXT("S47: events wait: Dale's task %s at %s lapsed unreached (90 game minutes or dawn) (clock %.0f)"),*Asked.Kind,*Asked.Place,Clock);
  return false;
 }
 double RoadX=0,RoadZ=0;
 if(M&&M->Player&&M->Web&&S47OpenLand::RoadOf(M->Web->Area(),M->Player->Pos.X,M->Player->Pos.Z,RoadX,RoadZ)&&FVector2D::Distance(FVector2D(RoadX,RoadZ),FVector2D(Asked.X,Asked.Z))<=Asked.Radius)
 {
  Asked.bReached=true;
  {const FVector2D Place(Asked.X,Asked.Z);S47NightShape::Arrived(S47NightTally::NightOfClock(Clock),Clock,FString::Printf(TEXT("Dale's task %s at %s"),*Asked.Kind,*Asked.Place),&Place);} // NIGHT-SHAPE-20261203
  UE_LOG(LogTemp,Display,TEXT("S47: events wait: the player reached Dale's task %s at %s (clock %.0f): the next call-through may come"),*Asked.Kind,*Asked.Place,Clock);
  return false;
 }
 return true;
}
FString FS47Predecessor::RelayLine(const FString& Tip) const
{
 if(!Live()||Tip.IsEmpty()||bLeft)return FString();
 return FString::Printf(TEXT("DALE: %s %s %s"),*X::WalkieLine(TEXT("relay_pre")),*Tip,*X::WalkieLine(TEXT("relay_post")));
}
FString FS47Predecessor::ServiceBand()
{
 if(!Live()||!M||!M->Player||!M->World||!RadioOn()||bLeft)return FString();
 if(M->World->Area!=TEXT("road")&&M->World->Area!=TEXT("diner"))return FString();
 const FVector Road=S47Legs::ORIGINS(TEXT("road"));
 const double SpotX=WagonSpot.Parts.IsEmpty()?WagonX:WagonSpot.X,SpotZ=WagonSpot.Parts.IsEmpty()?WagonZ:WagonSpot.Z;
 // x east, z south: north is -z.
 const double ToEast=Road.X+SpotX-M->Player->Pos.X,ToNorth=-(Road.Z+SpotZ-M->Player->Pos.Z);
 const double CarrierDist=FMath::Sqrt(ToEast*ToEast+ToNorth*ToNorth);
 if(CarrierDist>1500)return FString();
 static const TCHAR* const Ways[]={TEXT("north"),TEXT("northeast"),TEXT("east"),TEXT("southeast"),TEXT("south"),TEXT("southwest"),TEXT("west"),TEXT("northwest")};
 const int32 Way=((FMath::RoundToInt(FMath::Atan2(ToEast,ToNorth)/(UE_DOUBLE_PI/4))%8)+8)%8;
 const bool bFirst=!HeardOf.Contains(WagonId);
 if(bFirst)Hear(WagonId);
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: wagon 23's carrier on the walkie's service band, %.0f m, to the %s%s"),CarrierDist,Ways[Way],bFirst?TEXT(", first time"):TEXT(""));
 return FString::Printf(TEXT("An open carrier on the service band, nobody on it. Strongest toward the %s.%s"),Ways[Way],bFirst?TEXT(" Somebody's set, keyed open and left."):TEXT(""));
}
bool FS47Predecessor::WagonOpenAt(double& OutX,double& OutZ) const
{
 if(!Live()||!RadioOn()||bLeft||!(Seen.Contains(WagonId)||HeardOf.Contains(WagonId)))return false;
 OutX=WagonSpot.Parts.IsEmpty()?WagonX:WagonSpot.X;OutZ=WagonSpot.Parts.IsEmpty()?WagonZ:WagonSpot.Z;
 return true;
}
void FS47Predecessor::StepWarnings()
{
 // Two stretches of lost time: Ward says in writing what a third does, before it can (TakenTooOften). Dale says it over the walkie
 // (the "twice" bark).
 // LOOP-GONE-LEGIBLE-20261113 (→ M7; Tom 13 November, after the critics: the rule was never told before it ended a game): after the
 // first stretch too ("ward-hours", WarnLetter), by the same channel, so that her rule is in the box by the next morning's round, long
 // before a third can come. Neither once the third is in (never a warning after the end), nor after "Not yet" (TakenAtReprieve).
 auto& F=*M->Freeform;
 const FString Warn=WarnLetter(F.TimesTaken(),TakenAtReprieve);
 if(!Warn.IsEmpty()&&!Seen.Contains(Warn)&&!Seen.Contains(TEXT("ward-taken"))&&Outcome==EOutcome::None)
 {
  Seen.Add(Warn);
  F.RecordEvidence(Warn,X::TakenWarning(DateText(F.Day()),F.TimesTaken()));
  const bool bByPost=F.Mail&&F.Mail->Live();
  Send(Warn);
  if(M->UI)M->UI->Toast(bByPost?TEXT("Dr. Ward has written about the hours in your log. The letter is in the mail."):TEXT("Dr. Ward has written about the hours in your log. It is in the OPS tray."),6);
  UE_LOG(LogTemp,Display,TEXT("S47: predecessor: warned after %d takings"),F.TimesTaken());
  M->RequestAutosave();
 }
 // M7: what the warning said happens, the morning after it is noticed, not on the assessment day. After "Not yet", only a
 // further stretch does it.
 const int32 Taken=F.TimesTaken();
 if(Outcome==EOutcome::None&&Taken>=TakenTooOften&&Taken>TakenAtReprieve)
 {
  if(GoneNoticed==0){GoneNoticed=F.Day();UE_LOG(LogTemp,Display,TEXT("S47: predecessor: taken %d times, noticed on day %d: somebody else has the nights tomorrow"),Taken,GoneNoticed);M->RequestAutosave();}
  else if(GoneDue(Taken,TakenAtReprieve,GoneNoticed,F.Day())&&WardAvailable()&&!F.InTutorial()&&!M->OneAtATime()&&!M->ModalOpen()&&!(M->World&&M->World->bDriving))
  {
   GoneNoticed=0;AssessDay=F.Day();Outcome=EOutcome::Gone;
   UE_LOG(LogTemp,Display,TEXT("S47: predecessor: the morning after the third stretch of lost time: the next operator starts, day %d"),F.Day());
   Decided();M->RequestAutosave(true);
  }
 }
}
void FS47Predecessor::StepClosing()
{
 auto& F=*M->Freeform;
 const bool bClosing=Outcome==EOutcome::KnowsEnough||Outcome==EOutcome::ClosedOriginals||Outcome==EOutcome::ClosedNothing;
 if(!bClosed&&bClosing&&CloseDay>0&&F.Day()>=CloseDay&&!F.InTutorial()&&!M->OneAtATime()&&!(M->World&&M->World->bDriving)&&!(M->Flow&&M->Flow->bStarting))Close();
 if(!bClosed||!M->Web||M->Web->Area()!=TEXT("saro"))return;
 // Stowed and off remote, every frame it is loaded: nothing at the station can point it again.
 for(int32 I=0;I<M->Web->DishCount();++I)if(M->Web->DishRemoteAvailable(I))M->Web->SetDishRemoteAvailable(I,false);
 if(!bStowed){bStowed=true;M->Web->PointDishes(0,90,2);}
}
void FS47Predecessor::StepKept(double Dt)
{
 if(!M||!M->Freeform)return;
 auto& F=*M->Freeform;
 // The second locker carries the operator who stays (the reverse of OpenLeft's "somebody else's name goes on the door").
 if(auto* L=KeptLabel.Get())L->SetVisibility(KeptOpen()&&Seen.Contains(TEXT("kept")));
 if(!KeptOpen()||!Seen.Contains(TEXT("kept")))return;
 // A reply by post to the routed pay, a few days on (M7; FS47Mail::PostWard, or the tray where there is no post).
 if(bPayReturned&&!Seen.Contains(TEXT("pay_reply_sent"))&&F.Day()>=KeptDay+PayReplyDays&&WardAvailable())
 {
  Seen.Add(TEXT("pay_reply_sent"));
  const bool bByPost=F.Mail&&F.Mail->Live();
  Send(TEXT("pay_reply"));
  if(M->UI&&!bByPost)M->UI->Toast(TEXT("A letter has come by way of Dr. Ward's office. It is in the OPS tray."),5);
  UE_LOG(LogTemp,Display,TEXT("S47: predecessor: an answer to the routed pay, day %d"),F.Day());
  M->RequestAutosave();
 }
 // The array: the reverse of the stow (StepClosing parks it and takes it off remote). Once, the first quiet daytime moment with the
 // player at the station: Dale runs every dish on remote up toward the zenith together and back to where it was pointed. Nothing
 // is left moved; a dish the player commands in between is let be.
 if(Seen.Contains(TEXT("kept-salute"))||!IsValid(M->Web.Get())||M->Web->Area()!=TEXT("saro"))return;
 auto& W=*M->Web;
 constexpr double Up=84,Slew=3,Longest=45;
 if(SaluteStage==0)
 {
  const double Hour=FMath::Fmod(FMath::Max(0.,F.Clock()),86400.)/3600.;
  if(Hour<8.5||Hour>=19.||F.AudioPlaying()||W.DishesMoving()||M->OneAtATime()||M->ModalOpen()||F.Held()||(M->World&&(M->World->bDriving||M->World->bBusy)))return;
  Salute.Reset();
  for(int32 I=0;I<W.DishCount();++I)if(W.DishRemoteAvailable(I)){FSaluteDish D;D.I=I;D.Az=W.DishTargetAz(I);D.El=W.DishTargetEl(I);Salute.Add(D);W.PointDish(I,D.Az,Up,Slew);}
  if(Salute.IsEmpty()){Seen.Add(TEXT("kept-salute"));return;}
  if(M->Audio)M->Audio->Sfx(TEXT("rack_switch"),FS47Sound{.Gain=.7f});
  SaluteStage=1;SaluteTime=0;
  UE_LOG(LogTemp,Display,TEXT("S47: predecessor: kept open: Dale runs %d dishes up from his bench"),Salute.Num());
  return;
 }
 // A page open holds the array (FS47FreeformSession::ArrayMotionHeld): the run waits for it.
 if(M->ModalOpen()||F.Held())return;
 SaluteTime+=Dt;
 if(SaluteStage==1&&(SaluteTime>Longest||(SaluteTime>2&&!W.DishesMoving())))
 {
  for(const FSaluteDish& D:Salute)if(W.DishRemoteAvailable(D.I)&&FMath::IsNearlyEqual(W.DishTargetEl(D.I),Up,.01))W.PointDish(D.I,D.Az,D.El,Slew);
  SaluteStage=2;SaluteTime=0;return;
 }
 if(SaluteStage==2&&(SaluteTime>Longest||(SaluteTime>2&&!W.DishesMoving())))
 {
  SaluteStage=0;Salute.Reset();Seen.Add(TEXT("kept-salute"));
  UE_LOG(LogTemp,Display,TEXT("S47: predecessor: kept open: the array is back where it was pointed"));
  M->RequestAutosave();
 }
}
int32 FS47Predecessor::FiscalEndDay() const
{
 if(!M||!M->Freeform)return AssessDay+34;
 const FDateTime First=M->Freeform->DateOfDay(1);
 return 1+int32((FDateTime(1986,6,30)-FDateTime(First.GetYear(),First.GetMonth(),First.GetDay())).GetTotalDays()+.5);
}
FString FS47Predecessor::LeverWords(const FTally& C) const
{
 // EVIDENCE-DOSSIER-20261113: and one line once a file of the unknown has reached MARKS (X::Apart; it changes no point of hers in slice 1).
 return X::Levers(C.Logs>=LogsForPoint,C.Tapes>=2,FS47WardReport::PointsFor(C.Trust),C.Photos>=3,C.Guessed,C.Arrears,FS47FreeformSession::ArrearsCap)
  +X::Apart(M&&M->Freeform?M->Freeform->Unknowns.AtMarks():0,M&&M->Freeform&&!M->Freeform->Unknowns.Beside().IsEmpty())+X::Archived(C.Archived) // slice 3: and the files filed, when they count
  +(Rest1201On()?X::ReyesCounted(C.bWagon,C.bBook,false):FString()); // STORY-REST-20261201 (T3): what was found of Reyes, and that it counts
}
void FS47Predecessor::Close()
{
 auto& F=*M->Freeform;
 bClosed=true;bStowed=false;
 const FString Page=X::ClosedNow(DateText(F.Day()));
 F.RecordEvidence(TEXT("saro-closed"),Page);
 Tray.AddUnique(TEXT("closed"));
 if(M->Audio)M->Audio->Sfx(TEXT("rack_switch"),FS47Sound{.Gain=.8f});
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: SARO closed on day %d: county power off, array stowed, truck tagged for the district"),F.Day());
 M->RequestAutosave(true);
 if(!M->UI)return;
 const TWeakPtr<uint8> Guard=Life;
 TArray<S47Kit::FW> Rows;
 Rows.Add(S47Kit::Paper(Page));
 Rows.Add(S47Kit::Button(TEXT("Walk the station one more time"),[this,Guard]{if(Guard.IsValid()&&M&&M->UI)M->UI->Close();},true));
 Rows.Add(S47Kit::Button(TitleButton(),[this,Guard]{if(Guard.IsValid())ToTitle(false);}));
 M->UI->Open(S47Kit::Shell(M->UI,TEXT("SARO IS CLOSED"),S47Kit::Col(Rows),900));
}
void FS47Predecessor::StepRing(double Dt)
{
 if(!bRinging)return;
 RingLeft-=Dt;
 if(RingLeft<=0){bRinging=false;bRingHeard=false;if(M->Audio)M->Audio->Stop(RingKey,.1f);UE_LOG(LogTemp,Display,TEXT("S47: predecessor: nobody answered; it will ring another night"));return;}
 if(CVarS47PhoneRingEarshot.GetValueOnGameThread()>0)RingSound();
}
void FS47Predecessor::RingSound()
{
 // TOMTEST-20261125: the loop from the phone while the player is in earshot of it (walking in on a ring: it is heard then, and said
 // once); out of it again, the loop fades and the phone rings on unheard
 if(!M)return;
 FVector At;
 const bool bHear=bRinging&&PhoneHeard(M,At,bRingHeard);
 if(bHear==bRingHeard)return;
 bRingHeard=bHear;
 if(!bHear){if(M->Audio)M->Audio->Stop(RingKey,.4f);return;}
 if(M->Audio){FS47Sound O;O.Gain=.45f;O.bLoop=true;if(!At.IsZero())O.At=At;M->Audio->LoopSfx(RingKey,TEXT("phoneRing"),O);}
 if(!bRingToasted&&M->UI){bRingToasted=true;M->UI->Toast(TEXT("The control room phone is ringing."),5);}
}
void FS47Predecessor::Decided()
{
 auto& F=*M->Freeform;const FTally C=Count();
 bOutcomeRead=false;
 const bool bMutedOutcome=Outcome==EOutcome::Gone;
 // A closing outcome gives a week's notice, and then it happens (StepClosing).
 if(Outcome==EOutcome::KnowsEnough||Outcome==EOutcome::ClosedOriginals||Outcome==EOutcome::ClosedNothing)CloseDay=F.Day()+NoticeDays;
 const FString Text=OutcomeLetter(Outcome);
 F.RecordEvidence(AssessKey(),Text);
 // The assessment comes by post like her other letters; the one to the next operator is read at once, as before.
 const bool bByPost=!bMutedOutcome&&F.Mail&&F.Mail->Live();
 // LOOP-R11A-20261117: her call first, the letter after it
 for(const FString& Step:AssessSteps(bMutedOutcome))
 {
  if(Step==TEXT("call"))
  {
   // (TOMTEST-20261125: "at the station" is in earshot of the phone, s47.phone.RingEarshot; the ring from the phone)
   FVector PhoneAt;
   const bool bHeard=PhoneHeard(M,PhoneAt);
   const bool bRings=AssessRings(CVarS47PhoneRingEarshot.GetValueOnGameThread()>0?bHeard:M->World&&M->World->Area==TEXT("saro"),M->World&&M->World->bDriving,bRinging);
   if(bRings&&M->Audio){S47DreadEcho::Yield(M);FS47Sound O;O.Gain=.4f;if(!PhoneAt.IsZero())O.At=PhoneAt;M->Audio->Sfx(TEXT("phoneRing"),O);}
   if(M->UI)M->UI->Toast(AssessNotice(bRings,bByPost),8);
   UE_LOG(LogTemp,Display,TEXT("S47: predecessor: Dr. Ward %s about the assessment, day %d"),bRings?TEXT("rings"):TEXT("leaves word at SARO"),F.Day());
  }
  else if(bMutedOutcome)Tray.AddUnique(TEXT("assessment"));else Send(TEXT("assessment"));
 }
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: assessment day %d: %s (filed %d, concluded %d, dishes %d, arrears %d, originals %d, photos %d, known %d, taken %d); nothing removed%s"),F.Day(),NameOf(Outcome),C.Filed,C.Concluded,C.Dishes,C.Arrears,C.Originals,C.Photos,C.Known,C.Taken,bByPost?TEXT(", by post"):TEXT(""));
 if(M->UI&&bMutedOutcome)OpenAssessment();
}
FString FS47Predecessor::AssessCall(bool bByPost)
{
 return FString::Printf(TEXT("The operations phone rings. Dr. Ward, short: \"I have made my assessment. %s Read all of it before you call me back.\" She hangs up."),bByPost?TEXT("The letter is in the mail this morning."):TEXT("The letter is in your tray."));
}

// ---------- dates and papers ----------
FString FS47Predecessor::DateText(int32 Day) const
{
 if(!M||!M->Freeform)return FString();
 const FDateTime D=M->Freeform->DateOfDay(Day);
 return FString::Printf(TEXT("%s, %s %d"),LongDays[int32(D.GetDayOfWeek())],LongMonths[D.GetMonth()-1],D.GetDay());
}
FString FS47Predecessor::LetterText() const
{
 if(!M||!M->Freeform)return FString();
 const FDateTime Dated=M->Freeform->DateOfDay(OpensDay)-FTimespan::FromDays(bOlder?0:3);
 const FString Line=FString::Printf(TEXT("%s %d, 1986"),LongMonths[Dated.GetMonth()-1],Dated.GetDay());
 return X::Letter(bOlder,Line,DateText(AssessDay));
}
// ---------- N-75 (s47.ward.YouOnFile): the operator on file, in Ward's letter and ROUTING 7's telex ----------
int32 FS47Predecessor::YouStageInt(){return CVarS47WardYouOnFile.GetValueOnGameThread()!=0?static_cast<int32>(S47UfoTropes::YouStageNow()):0;}
int32 FS47Predecessor::YouNights(const FS47NightLog& Log)
{
 int32 N=0;
 for(const FS47NightLog::FSheet& Sh:Log.Sheets())
  if(Sh.Sent>=0&&Sh.Facts.ContainsByPredicate([](const FS47NightLog::FLine& L){return L.Part==FS47NightLog::EPart::Seen&&FS47NightLog::SelfLine(L.Text);}))++N;
 return N;
}
FString FS47Predecessor::YouLetter(int32 Nights){return CVarS47WardYouOnFile.GetValueOnGameThread()!=0?YouParagraph(Nights,YouStageInt()):FString();}
FString FS47Predecessor::YouParagraph(int32 Nights,int32 Stage)
{
 if(Nights<=0)return FString();
 const int32 Shown=Nights==47?48:Nights;
 if(Stage>=3)return FString::Printf(TEXT("Your night sheets have you on them as a sighting on %d nights. Somebody at SARO keeps a file on the night operator, typed the way you type yours. I did not ask for it, and I am not counting it."),Shown);
 return FString::Printf(TEXT("Your night sheets put a light on the land on %d nights. I take it the light was yours. I have not asked what was watching it."),Shown);
}
FString FS47Predecessor::RoutingYou(int32 Stage,EOutcome O,int32 Num)
{
 if(Stage<=0)return FString();
 if(Stage<3)return FString::FromInt(Num)+TEXT(". THE NIGHT OPERATOR'S FILE IS INCOMPLETE. IT IS KEPT OPEN.\n");
 return FString::FromInt(Num)+FString(TEXT(". THE NIGHT OPERATOR IS ON FILE HERE AS A SOURCE. COPY 2 OF THE FILE CAME WITH THE NIGHT FILES. "))
  +(O==EOutcome::Stays?TEXT("THE OPERATOR IS COLLECTED AS BEFORE.\n"):TEXT("WHAT IS NOT BOXED IS COLLECTED ALSO.\n"));
}
FString FS47Predecessor::YouNote(US47Main* Main)
{
 const int32 Nights=Main&&Main->Freeform&&Main->Freeform->NightLog?YouNights(*Main->Freeform->NightLog):0,Stage=YouStageInt();
 const FString P=YouParagraph(Nights,Stage),T=RoutingYou(Stage,EOutcome::Stays,7).TrimEnd();
 UE_LOG(LogTemp,Display,TEXT("S47: ward: the operator on file (stage %d, %d sheets with a light): letter \"%s\" telex \"%s\""),Stage,Nights,*P,*T);
 return FString::Printf(TEXT("stage %d, %d sheets: %s / %s"),Stage,Nights,P.IsEmpty()?TEXT("no letter paragraph"):*P,T.IsEmpty()?TEXT("no point 7"):*T);
}
FString FS47Predecessor::OutcomeLetter(EOutcome O) const
{
 // CASES-WARD-20261124 (s47.ward.OriginalsEarly): after the telex of week three she says what went up and what was kept, before her name
 FString Letter=OutcomeLetterBody(O);
 if(O!=EOutcome::None&&O!=EOutcome::Gone&&EarlyRouted()&&!Letter.IsEmpty())
 {
  const FTally C=Count();const FString Said=OriginalsSaid(C.OddSent,C.Kept,false);
  const int32 Sign=Letter.Find(TEXT("\n\nWard"),ESearchCase::CaseSensitive,ESearchDir::FromEnd);
  if(!Said.IsEmpty())Letter=Sign>=0?Letter.Left(Sign)+TEXT("\n\n")+Said+Letter.Mid(Sign):Letter+TEXT("\n\n")+Said;
 }
 // N-75 (s47.ward.YouOnFile): one more paragraph before her name, from the night sheets she has had and the stage of the operator's file
 if(O!=EOutcome::None&&O!=EOutcome::Gone&&!Letter.IsEmpty())
 {
  const FString You=M&&M->Freeform&&M->Freeform->NightLog?YouLetter(YouNights(*M->Freeform->NightLog)):FString();
  const int32 Sign=Letter.Find(TEXT("\n\nWard"),ESearchCase::CaseSensitive,ESearchDir::FromEnd);
  if(!You.IsEmpty())Letter=Sign>=0?Letter.Left(Sign)+TEXT("\n\n")+You+Letter.Mid(Sign):Letter+TEXT("\n\n")+You;
 }
 return Letter;
}
FString FS47Predecessor::OutcomeLetterBody(EOutcome O) const
{
 const FTally C=Count();
 const FString Dated=DateText(M&&M->Freeform?M->Freeform->Day():AssessDay);
 const FString CloseOn=DateText(CloseDay>0?CloseDay:(M&&M->Freeform?M->Freeform->Day():AssessDay)+NoticeDays);
 switch(O)
 {
  case EOutcome::Stays:return X::Stays(Dated,C.Filed,C.Concluded,C.Dishes,C.Arrears,C.Known>=KnownEnough,X::Followed(Found(WagonId),Found(TEXT("talk_deputy_ortiz")),bPayReturned,LateThermosDay>0,Found(TEXT("talk_deputy_book"))));
  case EOutcome::KnowsEnough:return X::KnowsEnough(Dated,C.Filed,C.Concluded,C.Dishes,C.Arrears,CloseOn);
  // STORY-REST-20261201 (T3, s47.story.Rest1201): closed, she still says that what was found of Reyes counted
  case EOutcome::ClosedOriginals:return X::BeforeSign(X::ClosedOriginals(Dated,C.Filed,C.Concluded,C.Dishes,C.Arrears,C.Originals+C.Kept,C.Photos,CloseOn),Rest1201On()?X::ReyesCounted(C.bWagon,C.bBook,true):FString());
  case EOutcome::ClosedNothing:return X::BeforeSign(X::ClosedNothing(Dated,C.Filed,C.Concluded,C.Dishes,C.Arrears,CloseOn),Rest1201On()?X::ReyesCounted(C.bWagon,C.bBook,true):FString());
  case EOutcome::Gone:return X::NextOperator(DateText((M&&M->Freeform?M->Freeform->Day():AssessDay)+3),Dated,C.Originals,C.Photos,C.Filed);
  default:return FString();
 }
}
FS47Doc FS47Predecessor::MakeDoc(const FString& Id) const
{
 FS47Doc D;D.Id=TEXT("reyes_")+Id;D.Kind=TEXT("typed");D.Stamp=TEXT("SARO / DUTY OFFICER");
 if(Id==TEXT("letter")){D.Title=TEXT("Letter from Dr. Ward");D.Page=LetterText();if(CVarS47WardRulesDay2.GetValueOnGameThread()>0)D.Page.ReplaceInline(TEXT("in Monday's post"),TEXT("in tomorrow's post"));}
 else if(Id==TEXT("rules")){D.Title=TEXT("Dr. Ward, how SARO is assessed");D.Page=X::RulesSheet(DateText(OpensDay),DateText(AssessDay));} // LOOP-R3A-20261116
 else if(Id.StartsWith(TEXT("week-"))&&M&&M->Freeform){D.Title=FString::Printf(TEXT("Dr. Ward, %s"),*Id.Replace(TEXT("week-"),TEXT("week ")));D.Page=M->Freeform->FindingText(TEXT("ward-")+Id);}
 else if(Id==TEXT("assessment")&&M&&M->Freeform){D.Title=TEXT("Dr. Ward's assessment");D.Page=M->Freeform->FindingText(AssessKey());}
 else if(Id==TEXT("ward-taken")&&M&&M->Freeform){D.Title=TEXT("Dr. Ward, about the lost hours");D.Page=M->Freeform->FindingText(TEXT("ward-taken"));}
 else if(Id==TEXT("ward-hours")&&M&&M->Freeform){D.Title=TEXT("Dr. Ward, about the hours in the log");D.Page=M->Freeform->FindingText(TEXT("ward-hours"));} // LOOP-GONE-LEGIBLE-20261113
 else if(Id==TEXT("midterm")&&M&&M->Freeform){D.Title=TEXT("Dr. Ward, at the middle of the month");D.Page=M->Freeform->FindingText(TEXT("ward-midterm"));} // LOOP-R4A-20261117
 else if(Id==TEXT("inspector")&&M&&M->Freeform){D.Title=TEXT("The county inspector, about the assessment");D.Stamp=TEXT("SOCORRO COUNTY");D.Page=M->Freeform->FindingText(TEXT("ward-inspector"));}
 else if(Id==TEXT("closed")&&M&&M->Freeform){D.Title=TEXT("Closing order in effect");D.Stamp=TEXT("SARO / COUNTY");D.Page=M->Freeform->FindingText(TEXT("saro-closed"));}
 else if(const X::FDocDef* Def=X::Doc(Id)){D.Title=Def->Title;D.Kind=Def->Kind;D.Stamp=Def->Stamp;D.Page=Def->Page;}
 D.Transcript=D.Page;
 return D;
}
void FS47Predecessor::ShowDoc(const FS47Doc& Doc,const FString& Back)
{
 if(!M||!M->UI)return;
 if(M->Story)M->Story->AddDoc(Doc);
 if(Back.IsEmpty()){M->UI->Document(Doc);return;}
 const TWeakPtr<uint8> Guard=Life;
 M->UI->Document(Doc,[this,Guard,Back]{if(Guard.IsValid())BackTo=Back;});
}
void FS47Predecessor::Mark(const FString& Id,const FString& Summary)
{
 const bool bNew=!Seen.Contains(Id);Seen.Add(Id);
 if(M&&M->Freeform&&!Summary.IsEmpty())M->Freeform->RecordEvidence(TEXT("reyes_")+Id,Summary);
 if(bNew)
 {
  UE_LOG(LogTemp,Display,TEXT("S47: predecessor: found %s, %d known"),*Id,Known());
  if(M)M->RequestAutosave();
 }
}
void FS47Predecessor::Hear(const FString& Id)
{
 if(Id.IsEmpty()||HeardOf.Contains(Id))return;
 HeardOf.Add(Id);
 if(Id!=WagonId&&M&&M->Freeform&&M->Freeform->Places)M->Freeform->Places->Hear(Id);
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: points to %s"),*Id);
 if(M)M->RequestAutosave();
}
void FS47Predecessor::ReadDoc(const FString& Id,const FString& Back)
{
 Tray.Remove(Id);
 const X::FDocDef* Def=X::Doc(Id);
 Mark(Id,Def?Def->Summary:TEXT(""));
 if(Def&&Def->Next)Hear(Def->Next);
 ShowDoc(MakeDoc(Id),Back);
}
void FS47Predecessor::OpenGap()
{
 // T16-17: once Reyes's page at the line shack has named the folder behind April's binder, the slot behind it has its sign-out card.
 const X::FBookStep* Card=X::BookStep(TEXT("book_signout"));
 // SARO-KNOWS-20261114: April's night file, copy 2, filed beside the binder once there has been a landing and the contract is read.
 const bool bFile=M&&M->Freeform&&M->Freeform->SaroKnows&&M->Freeform->SaroKnows->FolderThere();
 const bool bCard=Card&&(Seen.Contains(Card->Doc)||BookDue(Card->Doc));
 if(!M||!M->UI||!(bCard||bFile)){ReadDoc(TEXT("gap"));return;}
 TArray<S47Kit::FW> Rows;
 const TWeakPtr<uint8> Guard=Life;
 Rows.Add(Para(TEXT("April's shift binder, in its place on the shelf."),860.f));
 Rows.Add(S47Kit::Button(FString(TEXT("The night of the 13th"))+(Seen.Contains(TEXT("gap"))?TEXT(" (read)"):TEXT("")),[this,Guard]{if(Guard.IsValid())ReadDoc(TEXT("gap"),TEXT("binder"));}));
 if(bCard)
 {
  const FString Doc=Card->Doc;
  if(!Seen.Contains(Doc))Rows.Add(Para(Card->Find,860.f,true));
  Rows.Add(S47Kit::Button(FString(Card->Take)+(Seen.Contains(Doc)?TEXT(" (read)"):TEXT("")),[this,Guard,Doc]{if(Guard.IsValid())ReadDoc(Doc,TEXT("binder"));},!Seen.Contains(Doc)));
 }
 if(bFile)
 {
  const bool bRead=M->Freeform->SaroKnows->FolderRead();
  if(!bRead)Rows.Add(Para(TEXT("Beside the binder, a folder that is not on the index: COPY 2 OF 2, in somebody else's typing."),860.f,true));
  Rows.Add(S47Kit::Button(FString(TEXT("April's night file, copy 2"))+(bRead?TEXT(" (read)"):TEXT("")),[this,Guard]{if(Guard.IsValid()&&M&&M->Freeform&&M->Freeform->SaroKnows)M->Freeform->SaroKnows->OpenFolder();},!bRead));
 }
 Rows.Add(S47Kit::Button(TEXT("Put the binder back"),[this]{if(M&&M->UI)M->UI->Close();}));
 M->UI->Open(S47Kit::Shell(M->UI,TEXT("RECORDS / APRIL 1986"),S47Kit::Col(Rows),860));
}
void FS47Predecessor::Send(const FString& Id,bool bNow)
{
 if(M&&M->Freeform&&M->Freeform->Mail&&M->Freeform->Mail->PostWard(Id,bNow))return;
 Tray.AddUnique(Id);
}
void FS47Predecessor::FromMail(const FString& Id)
{
 if(Id.IsEmpty())return;
 Tray.AddUnique(Id);
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: %s taken out of the mailbox, into the OPS tray"),*Id);
 if(M)M->RequestAutosave();
}
FString FS47Predecessor::PaperTitle(const FString& Id) const{return MakeDoc(Id).Title;}
bool FS47Predecessor::InMailbox(const FString& Id) const{return M&&M->Freeform&&M->Freeform->Mail&&M->Freeform->Mail->Holds(TEXT("ward:")+Id);}
FString FS47Predecessor::ArchiveLabel() const{return Live()?FString(TEXT("April's shift binder / the night of the 13th")):FString();}

// ---------- OPS ----------
void FS47Predecessor::OpsRows(TArray<TSharedRef<SWidget>>& Rows,const TArray<TSharedRef<SWidget>>& More)
{
 TArray<S47Kit::FW> Col;
 if(Live())for(const FString& Id:Tray)
 {
  const FString Title=MakeDoc(Id).Title;
  Col.Add(T::Button(TEXT("READ / ")+Title,[this,Id]
  {
   if(Id==TEXT("assessment")){OpenAssessment();return;}
   ReadDoc(Id);
  },true));
 }
 Col.Append(More);
 if(Col.IsEmpty())return;
 Rows.Add(T::Panel(TEXT("IN THE TRAY"),S47Kit::Col(Col)));
}
void FS47Predecessor::OpsKeys(TArray<TSharedRef<SWidget>>& Rows)
{
 if(!Live())return;
 Rows.Add(T::Button(TEXT("HAND IN YOUR KEYS / LEAVE SARO"),[this]{OpenKeys();}));
}
FString FS47Predecessor::StatusLine() const
{
 // Made, and not yet read: OPS does not give it away before the letter does (M7).
 if(Outcome!=EOutcome::None&&Outcome!=EOutcome::Gone&&!bOutcomeRead)return TEXT("UNDER REVIEW / ASSESSMENT MADE");
 switch(Outcome)
 {
  case EOutcome::Stays:return TEXT("KEPT OPEN");
  case EOutcome::KnowsEnough:case EOutcome::ClosedOriginals:case EOutcome::ClosedNothing:return bClosed?FString(TEXT("CLOSED")):FString::Printf(TEXT("CLOSING %s"),*DateText(CloseDay)).ToUpper();
  default:break;
 }
 if(!M||!M->Freeform)return TEXT("UNDER REVIEW");
 return FString::Printf(TEXT("UNDER REVIEW / DAY %d OF %d"),FMath::Clamp(M->Freeform->Day()-OpensDay+1,1,AssessDay-OpensDay+1),AssessDay-OpensDay+1);
}
FString FS47Predecessor::AccountLine() const{return Live()?StatusLine():FString(TEXT("IN SERVICE"));}
FString FS47Predecessor::TaskLine() const
{
 if(!Live())return FString();
 if(Tray.Contains(TEXT("letter")))return TEXT("OPS / There is a letter from Dr. Ward's office in the tray.");
 if(InMailbox(TEXT("letter")))return TEXT("MAILBOX / A letter from Dr. Ward's office is in the box at the road.");
 if(Tray.Contains(TEXT("rules")))return TEXT("OPS / Dr. Ward's sheet on how SARO is assessed is in the tray."); // LOOP-R3A-20261116
 if(InMailbox(TEXT("rules")))return TEXT("MAILBOX / Dr. Ward's sheet on how SARO is assessed is in the box at the road.");
 if(Tray.Contains(TEXT("assessment")))return TEXT("OPS / Dr. Ward's assessment is in the tray.");
 if(InMailbox(TEXT("assessment")))return TEXT("MAILBOX / Dr. Ward's assessment is in the box at the road.");
 // Critic round 5: her other papers while they wait, in the box or unread in the tray (ReadDoc takes them out of it): the inspector,
 // her letter about the lost hours, and the last Monday note, which says what the review still wants.
 // (only before the assessment: once it is made, what the station is now comes first; the month test's closing day showed it)
 if(Outcome==EOutcome::None&&InMailbox(TEXT("inspector")))return TEXT("MAILBOX / The county inspector's letter is in the box at the road.");
 if(Outcome==EOutcome::None&&Tray.Contains(TEXT("inspector")))return TEXT("OPS / There is a letter from the county inspector in the tray.");
 if(Outcome==EOutcome::None)
 {
  const FString Monday=FString::Printf(TEXT("week-%d"),WeekNoted);
  for(const FString& Id:{FString(TEXT("ward-hours")),FString(TEXT("ward-taken")),Monday}) // LOOP-GONE-LEGIBLE-20261113: her first letter on the hours too
  {
   const bool bNote=Id==Monday;
   if(InMailbox(Id))return bNote?TEXT("MAILBOX / Dr. Ward's Monday note is in the box at the road."):TEXT("MAILBOX / A letter from Dr. Ward's office is in the box at the road.");
   if(Tray.Contains(Id))return TEXT("OPS / There is a letter from Dr. Ward's office in the tray.");
  }
 }
 if(Outcome==EOutcome::None&&M&&M->Freeform)return FString::Printf(TEXT("SARO under review / Dr. Ward assesses the station on %s."),*DateText(AssessDay));
 // After the letter (M7): what the station is now, and until when.
 if(KeptOpen()&&M&&M->Freeform)return FString::Printf(TEXT("SARO KEPT OPEN / yours through %s."),*DateText(FiscalEndDay()));
 if(bOutcomeRead&&!bClosed&&CloseDay>0&&M&&M->Freeform&&(Outcome==EOutcome::KnowsEnough||Outcome==EOutcome::ClosedOriginals||Outcome==EOutcome::ClosedNothing))return FString::Printf(TEXT("SARO CLOSES %s / until then, the station is yours."),*DateText(CloseDay));
 return FString();
}
// ---------- LOOP-R4A-20261117: the three horizons ----------
FString FS47Predecessor::MissingWords(const FTally& C)
{
 // the first thing Decide finds short, in her plain words
 if(C.Concluded<CasesToStay)return TEXT("a case carried through");
 if(C.Field<FieldToStay)return TEXT("a case from the land");
 if(C.Arrears>=FS47FreeformSession::ArrearsCap)return FString::Printf(TEXT("the carried balance under $%d"),FS47FreeformSession::ArrearsCap);
 if(C.Filed<FiledFloor)return FString::Printf(TEXT("%d more observations filed"),FiledFloor-C.Filed);
 if(Points(C)<PointsToStay){const int32 Short=PointsToStay-Points(C);return FString::Printf(TEXT("%d more %s"),Short,Short==1?TEXT("point"):TEXT("points"));}
 return FString();
}
FString FS47Predecessor::StandingText(int32 Day,const FTally& C)
{
 const FString Missing=MissingWords(C);
 // STANDING-20261124: with s47.econ.EvidenceStanding the word of her Monday ledger as well ("4 OF 6, THE RECORD FAIR.")
 const FString Word=FS47FreeformSession::EvidenceStanding()?FString(TEXT(", THE RECORD "))+FString(PointsWord(Points(C))).ToUpper():FString();
 return FString::Printf(TEXT("DR. WARD / DAY %d: %d OF %d%s. %s"),Day,Points(C),PointsToStay,*Word,Missing.IsEmpty()?TEXT("NOTHING MISSING."):*(TEXT("MISSING: ")+Missing.ToUpper()+TEXT(".")));
}
FString FS47Predecessor::StandingLine() const
{
 if(!Live()||Outcome!=EOutcome::None||!Seen.Contains(TEXT("letter")))return FString();
 return StandingText(AssessDay,Count());
}
FString FS47Predecessor::MidText(const FString& Dated,bool bKeeps,int32 P,int32 Needed,const FString& Missing,int32 Today)
{
 // LOOP-R6B-20261116 (sekvenstest 8): a letter that comes later than day 14 says the sale's day as it is then
 const FString Sale=bKeeps?(Today<MidKeptOpens?FString::Printf(TEXT("The county's surplus sale is open to you from tomorrow, day %d, on my say-so."),MidKeptOpens):FString(TEXT("The county's surplus sale is open to you now, on my say-so.")))
  :(Today<MidNotOpens?FString::Printf(TEXT("The county's surplus sale waits until day %d. Show me the station is worth the money first."),MidNotOpens):FString(TEXT("The county's surplus sale is open to you now all the same. Show me the station is worth the money.")));
 return FString::Printf(TEXT("UNIVERSITY OF NEW MEXICO / OFFICE OF DR. E. WARD\n%s\n\nTo the night operator, SARO.\n\nHalf the month is gone. On what I have today, %d points of the %d I need, I %s keep the station open.%s\n\n%s\n\nDr. E. Ward"),
  *Dated,P,Needed,bKeeps?TEXT("would"):TEXT("would not"),Missing.IsEmpty()?TEXT(""):*FString::Printf(TEXT(" What I do not have yet: %s."),*Missing),
  *Sale);
}
void FS47Predecessor::StepMid(int32 Today)
{
 // only a game that began with her (an older save's month began later), from day 14, at the first time her office is open
 // (LOOP-R6B-20261116, sekvenstest 8: a rest over the 14th and the 15th no longer loses it)
 if(!MidDue(Today,bOlder,Outcome!=EOutcome::None,Seen.Contains(TEXT("midterm")))||!M||!M->Freeform)return;
 const FTally C=Count();const bool bKeeps=MidKeeps(C);
 Seen.Add(TEXT("midterm"));if(!bKeeps)Seen.Add(TEXT("midterm-not"));
 M->Freeform->RecordEvidence(TEXT("ward-midterm"),MidText(DateText(Today),bKeeps,Points(C),PointsToStay,MissingWords(C),Today));
 const bool bByPost=M->Freeform->Mail&&M->Freeform->Mail->Live();
 Send(TEXT("midterm"));
 if(M->UI&&!bByPost)M->UI->Toast(TEXT("Dr. Ward's letter at the middle of the month is in the OPS tray."),5);
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: the middle of the month, points %d of %d, %s; the surplus sale from day %d"),Points(C),PointsToStay,bKeeps?TEXT("would keep it"):TEXT("would not"),LateCatalogDay());
 M->RequestAutosave();
}
int32 FS47Predecessor::Weakest(const FTally& C)
{
 return C.Concluded<CasesToStay||C.Field<FieldToStay?0:C.Dishes<20?1:C.Filed<FiledFloor?2:C.Arrears>=CarriedWarn?3:C.Filed>0&&C.Clean*2<C.Filed?4:5;
}
int32 FS47Predecessor::OrderMeasure(const FTally& C,int32 Kind)
{
 switch(Kind){case 0:return C.Field;case 1:return C.Dishes;case 2:return C.Filed;case 3:return -C.Arrears;case 4:return C.Clean;default:return C.Land;}
}
const TCHAR* FS47Predecessor::OrderWords(int32 Kind)
{
 static const TCHAR* const W[6]={TEXT("a case carried through with something from the land"),TEXT("more of the array back in service"),TEXT("more observations filed"),
  TEXT("the carried balance paid down"),TEXT("more records that read clean"),TEXT("a new kind of record from the land at night")};
 return W[FMath::Clamp(Kind,0,5)];
}
void FS47Predecessor::PlaceOrder(int32 Week,const FTally& C,int32 Due)
{
 Order=FOrder();Order.Week=Week;Order.Kind=Weakest(C);Order.Base=OrderMeasure(C,Order.Kind);Order.Due=Due;
}
bool FS47Predecessor::StepOrder(const FTally& C,int32 Today)
{
 if(Order.Kind<0||Order.bDone||Today>Order.Due||OrderMeasure(C,Order.Kind)<=Order.Base)return false; // LOOP-R6B-20261116: «by Monday» takes Monday too
 Order.bDone=true;OrdersDone=FMath::Min(OrdersDone+1,10);
 return true;
}
FString FS47Predecessor::OrderLine() const
{
 if(Order.Kind<0||Order.bDone||Outcome!=EOutcome::None)return FString();
 if(M&&M->Freeform&&M->Freeform->Day()>Order.Due)return FString();
 return FString::Printf(TEXT("WEEK / DR. WARD ASKS FOR %s BY DAY %d. $%d AND HER TRUST."),*FString(OrderWords(Order.Kind)).ToUpper(),Order.Due,OrderPay);
}
FString FS47Predecessor::MondayExtra(int32 Week,const FTally& C,int32 Today)
{
 if(KeptOpen()||Outcome!=EOutcome::None)return FString();
 FString Out;
 // the order for the week: the weakest point, by next Monday (not after the assessment)
 const int32 Due=Today+7;
 if(Due<=AssessDay){PlaceOrder(Week,C,Due);Out+=FString::Printf(TEXT("\n\nThis week I want %s, by Monday, day %d. Do it and my office pays $%d outside your field allowance, and I will remember it."),OrderWords(Order.Kind),Due,OrderPay);}
 // week 2: the middle of the month, and more of it unexplained (FS47FieldSources::SackUnknowns)
 if(Week==1&&!bOlder)Out+=FString::Printf(TEXT("\n\nOn day %d I will write and say whether, on what I have then, I would keep the station. If I would, the county's surplus sale opens to you on day %d; if not, on day %d.\n\nMore of it is unexplained this week."),MidDay,MidKeptOpens,MidNotOpens);
 return Out;
}
FString FS47Predecessor::ReviewLine() const
{
 if(!Live()||Outcome!=EOutcome::None)return FString();
 return FString::Printf(TEXT("\nSARO UNDER REVIEW. ASSESSMENT %s."),*DateText(AssessDay));
}
bool FS47Predecessor::WardAvailable() const{return !M||!M->Freeform||WardHours(M->Freeform->Clock());}
bool FS47Predecessor::UsePhone()
{
 if(!Live()||!M||!M->UI)return false;
 if(S47DreadEcho::AnswerPhone(M))return true; // DREAD-VOICES-20261202: the wrong call picked up
 if(bRinging)
 {
  bRinging=false;NoraState=1;if(M->Audio)M->Audio->Stop(RingKey,.05f);
  UE_LOG(LogTemp,Display,TEXT("S47: predecessor: the phone answered"));
  ShowTalk(TEXT("nora"),FString());
  return true;
 }
 // Who to call: the duty officer, or the service line. Whatever Dale meant to say over a walkie you did not have is on a slip.
 TArray<S47Kit::FW> Rows;
 const TWeakPtr<uint8> Guard=Life;
 // D45-20261110 (D45-26): his hello waits for the walkie on the first day (HelloWaitsForWalkie); with no set in hand it is here as before.
 const X::FBark* Slip=NextBark();
 if(Slip&&FCString::Strcmp(Slip->Id,TEXT("hello"))==0&&HelloWaitsForWalkie())Slip=nullptr;
 if(const X::FBark* B=Slip)
 {
  Rows.Add(Para(TEXT("A message slip by the phone, in capitals, pressed hard enough to go through:"),760.f,true));
  Rows.Add(S47Kit::Paper(FString(B->Line).ToUpper()));
  Seen.Add(FString(TEXT("bark_"))+B->Id);DaleDay=M->Freeform?M->Freeform->Day():DaleDay;
  UE_LOG(LogTemp,Display,TEXT("S47: predecessor: Dale's slip by the phone: %s"),B->Id);
  M->RequestAutosave();
 }
 Rows.Add(Para(TEXT("The operations line. Two numbers on a card taped to the phone."),760.f));
 Rows.Add(S47Kit::Button(TEXT("Dale, field maintenance / the service line"),[this,Guard]{if(Guard.IsValid())ShowTalk(TEXT("dale"),FString());},true));
 const bool bWard=WardAvailable();
 if(!bWard)Rows.Add(Para(TEXT("A note under the card: \"Dr. Ward's office takes calls from 08:00 to 21:00. Anything urgent goes on the slip and waits for the morning.\""),760.f,true));
 Rows.Add(S47Kit::Button(bWard?FString(TEXT("Dr. Ward, duty officer")):FString(TEXT("Dr. Ward, duty officer / office closed until 08:00")),[this,Guard]{if(Guard.IsValid()&&WardAvailable())ShowTalk(TEXT("ward"),FString());},false,bWard));
 // TOWN-USE-20261108: Caliche's station takes tips on its request line, any hour (S47TownUse, FS47RadioTips).
 // D48-20261110: the Ledger's WANTED ad (old weather balloons and their boxes: call the high school office) with the box in hand (FS47Balloon).
 if(M->Freeform&&M->Freeform->Balloon&&M->Freeform->Balloon->Carried())
 {
  const bool bSchool=FS47Balloon::SchoolOpen(M->Freeform->Clock());
  Rows.Add(S47Kit::Button(bSchool?FString(TEXT("The high school office, about the balloon's instrument box (the Ledger's ad)")):FString(TEXT("The high school office, about the balloon's instrument box / office closed, 08:00 to 16:00")),
   [this,Guard]{if(Guard.IsValid()&&M&&M->Freeform&&M->Freeform->Balloon)M->Freeform->Balloon->CallSchool();},false,bSchool));
 }
 // SARO-KNOWS-20261114: the number typed on the back of the contract, once it is out of the box.
 if(M->Freeform&&M->Freeform->SaroKnows&&M->Freeform->SaroKnows->NumberKnown())Rows.Add(S47Kit::Button(FString(TEXT("505 835-2260, the number on the back of the contract"))+(M->Freeform->SaroKnows->NumberCalled()?TEXT(" (called)"):TEXT("")),[this,Guard]{if(Guard.IsValid()&&M&&M->Freeform&&M->Freeform->SaroKnows)M->Freeform->SaroKnows->CallNumber();}));
 if(M->Freeform&&M->Freeform->TownUse)Rows.Add(S47Kit::Button(TEXT("1420 AM, the request line in Caliche"),[this,Guard]{if(Guard.IsValid()&&M&&M->Freeform&&M->Freeform->TownUse)M->Freeform->TownUse->OpenRadio(true);}));
 Rows.Add(S47Kit::Button(TEXT("Put it down"),[this]{if(M&&M->UI)M->UI->Close();}));
 M->UI->Open(S47Kit::Shell(M->UI,TEXT("SARO OPERATIONS LINE"),S47Kit::Col(Rows),760));
 return true;
}

// ---------- people ----------
bool FS47Predecessor::TalkAbroad(const FString& Who,const FString& Narration)
{
 if(!M||!M->UI)return false;
 if(M->Freeform&&M->Freeform->Townsfolk&&M->Freeform->Townsfolk->ShowAway(Who))return true;
 if(!X::Person(Who))return false;
 Abroad=Narration;
 ShowTalk(Who,FString());
 return true;
}
bool FS47Predecessor::Talk(const FString& Who)
{
 if(!M||!M->UI)return false;
 Abroad.Reset();
 // Gone from their post (TOWNSFOLK-20261108): the empty place, and what the others say.
 if(M->Freeform&&M->Freeform->Townsfolk&&M->Freeform->Townsfolk->ShowAway(Who))return true;
 if(!X::Person(Who))
 {
  M->UI->Toast(TEXT("They look up, see the jacket, and go back to what they were doing."),4);
  UE_LOG(LogTemp,Display,TEXT("S47: predecessor: no words for %s in Freeform"),*Who);
  return true;
 }
 ShowTalk(Who,FString());
 return true;
}
void FS47Predecessor::ShowTalk(const FString& Who,const FString& TopicId)
{
 const X::FPerson* P=X::Person(Who);if(!P||!M||!M->UI||!M->Freeform)return;
 TArray<S47Kit::FW> Rows;
 // NPC-PANEL-V2-20261124 (s47.ui.NpcPanelV2): the same lines for the lower-third band: narration apart from what is said
 const FString Speaker=S47NpcPanel::SpeakerOf(P->Title);
 TArray<S47NpcPanel::FLine> Model;
 // DALE-WIRE-20261109: what Dale says on this page, in order, for his takes on the line.
 const bool bDaleLine=Who==TEXT("dale");
 TArray<FString> DaleSays;
 const auto Say=[&Rows,&Model,&DaleSays,bDaleLine](const X::FSay& L)
 {
  const FString Line(L.Line);
  if(FCString::Strlen(L.Who)==0){Rows.Add(Para(Line,860.f,true));Model.Add({FString(),Line,false});}
  else{Rows.Add(Para(FString(L.Who)+TEXT(": ")+Line,860.f));Model.Add({FString(L.Who),Line,true});}
  if(bDaleLine&&FCString::Strcmp(L.Who,TEXT("DALE"))==0)DaleSays.Add(Line);
 };
 // a line as it was written ("DR. WARD: ...", a remembered line, the day's gossip): split for the band, as it is for the old panel
 const auto Written=[&Rows,&Model,&Speaker](const FString& Text){Rows.Add(Para(Text,860.f));Model.Append(S47NpcPanel::Split(Text,Speaker));};
 // NPC-TALK-20261124: away from the post, the post's own narration gives way to Abroad, and a topic told with a hand on something
 // there waits for the post
 const bool bAbroad=!Abroad.IsEmpty();
 const auto AtPostOnly=[](const X::FTopic& Q){for(const X::FSay& L:Q.Says)if(FCString::Strlen(L.Who)==0)return true;return false;};
 const X::FTopic* Topic=TopicId.IsEmpty()?nullptr:P->Topics.FindByPredicate([&](const X::FTopic& Q){return TopicId==Q.Id;});
 if(!Topic)
 {
  if(bAbroad){Rows.Add(Para(Abroad,860.f,true));Model.Add({FString(),Abroad,false});}
  for(const X::FSay& L:P->First)if(!bAbroad||FCString::Strlen(L.Who)>0)Say(L);
  // Today's one thing: what they remember of you, or what is going round town (TOWNSFOLK-20261108).
  if(M->Freeform->Townsfolk){const FString Said=M->Freeform->Townsfolk->Gossip(Who);if(!Said.IsEmpty())Written(Said);}
 }
 else if(Who==TEXT("ward")&&TopicId==TEXT("review"))
 {
  const FTally C=Count();
  const auto Line=[&Written](const FString& Text){Written(Text);};
  Line(TEXT("YOU: Where does the review stand?"));
  if(Outcome==EOutcome::None)
  {
   Line(FString::Printf(TEXT("DR. WARD: %d filed, %d of them clean, %d cases carried through, the array at %d of 27, $%d carried. I assess on %s. I need something I can put in front of the county, and it has to be true."),C.Filed,C.Clean,C.Concluded,C.Dishes,C.Arrears,*DateText(AssessDay)));
   // What else she reads, in her words (M7): the same as on the Monday sheet.
   Line(TEXT("DR. WARD: ")+LeverWords(C));
   // LOOP-GONE-LEGIBLE-20261113 (→ M7): and the hours in the log, how many times, and what a third would do (nothing after "Not yet")
   if(const FString HoursWords=X::HoursSaid(C.Taken>C.Reprieved?C.Taken:0);!HoursWords.IsEmpty())Line(TEXT("DR. WARD: ")+HoursWords);
  }
  else Line(TEXT("DR. WARD: You've had my letter."));
 }
 else if(Who==TEXT("deputy")&&TopicId==TEXT("nightlog"))
 {
  // CASE-TOKENS-20261202: one night of the county's log, read from what that night had (S47CaseTokens::ReadNightLog)
  Written(TEXT("YOU: The county says I can see your night log."));
  for(const FString& Text:S47CaseTokens::ReadNightLog(*M->Freeform))Written(Text);
  Mark(TEXT("talk_deputy_nightlog"),FString());
 }
 else
 {
  for(const X::FSay& L:Topic->Says)Say(L);
  const bool bNew=!Seen.Contains(FString::Printf(TEXT("talk_%s_%s"),*Who,*TopicId));
  Mark(FString::Printf(TEXT("talk_%s_%s"),*Who,*TopicId),Topic->Note?FString(Topic->Note):FString());
  if(Topic->Hears)Hear(Topic->Hears);
  if(bNew&&Who==TEXT("nora")&&NoraState<2)NoraState=2;
 }
 Rows.Add(S47Kit::Section(TEXT("ASK")));
 const TWeakPtr<uint8> Guard=Life;
 TArray<S47NpcPanel::FChoice> Choices;
 for(const X::FTopic& Q:P->Topics)
 {
  if(!Meets(Q.Needs))continue;
  if(TopicId==Q.Id)continue;
  if(bAbroad&&AtPostOnly(Q))continue;
  const FString Id=Q.Id,Name=Who;
  TFunction<void()> Ask=[this,Guard,Name,Id]{if(Guard.IsValid())ShowTalk(Name,Id);};
  Rows.Add(S47Kit::Button(Q.Label,Ask));
  Choices.Add({FString(Q.Label),Ask,false});
 }
 Rows.Add(S47Kit::Button(TEXT("Leave it there"),[this]{if(M&&M->UI)M->UI->Close();}));
 Choices.Add({FString(TEXT("Leave it there")),[this]{if(M&&M->UI)M->UI->Close();},true});
 // DALE-WIRE-20261109: the page goes (put down, or the next page of his in its place, whose own takes start after it opens): so does
 // his voice.
 TFunction<void()> PutDown;
 if(bDaleLine)PutDown=[this,Guard]{if(Guard.IsValid()&&Phone)Phone->Stop();};
 if(S47NpcPanel::On())
 {
  S47NpcPanel::FPanel Band;Band.Title=P->Title;Band.Lines=MoveTemp(Model);Band.Choices=MoveTemp(Choices);Band.OldWidth=860;
  const FString Pic=Speaker==TEXT("THE SHOP MAN")?FString(TEXT("portrait_souvenir_man")):S47Panels::PortraitOf(Speaker);
  Band.Portrait=Pic.IsEmpty()?nullptr:S47Image::Art(Pic);
  S47NpcPanel::Open(M->UI,Band,MoveTemp(PutDown));
 }
 else
 {
  // (NPC-TALK-C-20261124 put the old panel's talk into the notebook's TALKS too; REVIEW2-20261124: s47.ui.NpcPanelV2 0 is the old game,
  // which kept no TALKS)
  M->UI->Open(S47Kit::Shell(M->UI,P->Title,S47Kit::Col(Rows),860,true),MoveTemp(PutDown));
 }
 if(bDaleLine)SpeakPhone(DaleSays);
}
void FS47Predecessor::SpeakPhone(const TArray<FString>& Lines)
{
 if(!M||!IsValid(M->Audio)||Lines.IsEmpty())return;
 if(!Phone)Phone=MakeShared<FS47DaleVoice>(M->Audio,TEXT("phone"));
 const FS47DaleVoice::FPlan Plan=Phone->PlanLines(Lines);
 // No take for any of it: the page is text, as before.
 const bool bVoiced=Plan.Voiced()>0&&Phone->Play(Plan);
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: Dale on the service line, voice %d of %d lines"),bVoiced?Plan.Voiced():0,Plan.Parts.Num());
}

// ---------- the locker ----------
void FS47Predecessor::OpenLocker()
{
 if(!M||!M->UI||!M->Freeform)return;
 Mark(TEXT("locker"),TEXT("Reyes's locker at SARO. A mug, half a pack of cigarettes, a list for a Monday, a letter not sent, and mail nobody has opened."));
 TArray<S47Kit::FW> Rows;
 const TWeakPtr<uint8> Guard=Life;
 Rows.Add(Para(TEXT("A strip of label tape on the door: REYES. It isn't locked. It smells of old coffee and machine oil, and of nothing else."),860.f));
 Rows.Add(Para(TEXT("A white mug with a chip in the rim and a ring of coffee gone to varnish. Half a soft pack of cigarettes, gone square from a jacket pocket, and matches from the Mesa Diner. A spare work shirt on the hook. No jacket."),860.f,true));
 // T16-17 (→ M3/M7): where Reyes's own notebook starts (S47PredecessorBook.cpp).
 Rows.Add(Para(TEXT("In the shirt's breast pocket, the card cover of a pocket notebook, the pages torn out along the wire. Pencilled inside the cover: OLD HOUSE. BACK ROOM. CHAIR."),860.f,true));
 Mark(TEXT("book_cover"),FString());
 const auto Read=[&](const TCHAR* Id,const TCHAR* Label)
 {
  const FString Doc=Id;
  Rows.Add(S47Kit::Button(FString(Label)+(Seen.Contains(Doc)?TEXT(" (read)"):TEXT("")),[this,Guard,Doc]{if(Guard.IsValid())ReadDoc(Doc,TEXT("locker"));}));
 };
 Read(TEXT("note"),TEXT("A fuel slip with a list on the back"));
 Read(TEXT("list"),TEXT("A clipboard from Dale, field maintenance"));
 Read(TEXT("home"),TEXT("An envelope, stamped, not mailed"));
 Read(TEXT("pay"),TEXT("A pay envelope: FINAL, NOT CALLED FOR"));
 if(!Seen.Contains(TEXT("mail")))
 {
  Rows.Add(Para(TEXT("Mail has been pushed through the vent since. An insurance notice, an overdue card from the Socorro library, and a letter with a handwritten address, sealed."),860.f,true));
  Rows.Add(S47Kit::Button(TEXT("Open the sealed letter. It isn't yours"),[this,Guard]{if(Guard.IsValid())ReadDoc(TEXT("mail"),TEXT("locker"));}));
 }
 else Rows.Add(S47Kit::Button(TEXT("The letter you opened"),[this,Guard]{if(Guard.IsValid())ReadDoc(TEXT("mail"),TEXT("locker"));}));
 if(Seen.Contains(TEXT("pay")))
 {
  if(bPayReturned)Rows.Add(Para(TEXT("The pay envelope has gone to Ward's office, with your initials on the routing slip."),860.f,true));
  else Rows.Add(S47Kit::Button(TEXT("Route the pay envelope back to Ward's office"),[this,Guard]
  {
   if(!Guard.IsValid())return;
   bPayReturned=true;UE_LOG(LogTemp,Display,TEXT("S47: predecessor: Reyes's final pay sent back to Ward"));
   if(M->UI)M->UI->Toast(TEXT("It goes in the outgoing tray. Somebody should have to look at it."),4);
   if(M)M->RequestAutosave();OpenLocker();
  }));
 }
 Rows.Add(S47Kit::Button(TEXT("Close the door"),[this]{if(M&&M->UI)M->UI->Close();}));
 M->UI->Open(S47Kit::Shell(M->UI,TEXT("LOCKER / REYES"),S47Kit::Col(Rows),860));
}

// ---------- wagon 23 ----------
bool FS47Predecessor::RadioOn() const{return !M||!M->Freeform||RadioOffDay!=M->Freeform->Day();}
void FS47Predecessor::OpenWagon()
{
 if(!M||!M->UI||!M->Freeform)return;
 const bool bFirst=!Seen.Contains(WagonId);
 Mark(WagonId,TEXT("Wagon 23, on the flat off the old grade. A white district wagon under a county tag, door open, radio on, nobody near it."));
 Hear(WagonId);
 auto& F=*M->Freeform;
 TArray<S47Kit::FW> Rows;
 const TWeakPtr<uint8> Guard=Life;
 Rows.Add(Para(TEXT("A white station wagon with an amber bar on the roof and DISTRICT MAINTENANCE 23 on the doors. It stands nose out into nothing, on the flat, and you can't make out a track leading to it. The driver's door is open. Dust on the seat, and the seat run well forward."),860.f));
 Rows.Add(Para(TEXT("A county tag wired to the mirror: S.O. HOLD. DO NOT MOVE. In the dust on the dash, a clean ring where something round has stood."),860.f,true));
 if(RadioOn())
 {
  Rows.Add(Para(RadioOffDay>=0?FString::Printf(TEXT("The radio is on again. You switched it off yourself, on %s. Service band, squelch open, nothing on it but a carrier."),*DateText(RadioOffDay)):FString(TEXT("The radio is on. Service band, squelch open, nothing on it but a carrier. The dome light is dead. The battery ought to be.")),860.f));
  Rows.Add(S47Kit::Button(TEXT("Switch the radio off"),[this,Guard]
  {
   if(!Guard.IsValid()||!M->Freeform)return;
   RadioOffDay=M->Freeform->Day();
   if(M->Audio)M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.5f});
   UE_LOG(LogTemp,Display,TEXT("S47: predecessor: wagon radio off, day %d"),RadioOffDay);
   M->RequestAutosave();OpenWagon();
  }));
 }
 else Rows.Add(Para(TEXT("You switched the radio off. It clicks as it cools."),860.f,true));
 Rows.Add(S47Kit::Button(FString(TEXT("The clipboard on the passenger seat"))+(Seen.Contains(TEXT("callout"))?TEXT(" (read)"):TEXT("")),[this,Guard]{if(Guard.IsValid())ReadDoc(TEXT("callout"),TEXT("wagon"));}));
 // M7, Reyes's trail after wagon 23: from the third week somebody has wiped the dust off the trip meter, and only off that.
 if((F.Day()>=LateTripDay||bLateNow)&&Seen.Contains(TEXT("callout")))
 {
  Rows.Add(Para(Seen.Contains(TEXT("trip"))?FString(TEXT("The trip meter, wiped clean in the dust of the dash."))
   :M->Freeform->FindingDay(TEXT("reyes_wagon"))>=LateTripDay?FString(TEXT("Somebody has wiped the dust off the dash, and only off the trip meter.")):FString(TEXT("Somebody has been here since you were. The dust on the dash is wiped off the trip meter, and only off that.")),860.f,true));
  Rows.Add(S47Kit::Button(FString(TEXT("Read the trip meter"))+(Seen.Contains(TEXT("trip"))?TEXT(" (read)"):TEXT("")),[this,Guard]{if(Guard.IsValid())ReadDoc(TEXT("trip"),TEXT("wagon"));}));
 }
 Rows.Add(S47Kit::Button(TEXT("Leave it how you found it"),[this]{if(M&&M->UI)M->UI->Close();}));
 M->UI->Open(S47Kit::Shell(M->UI,TEXT("WAGON 23"),S47Kit::Col(Rows),860));
 if(bFirst&&F.Day()>0)UE_LOG(LogTemp,Display,TEXT("S47: predecessor: wagon 23 found on day %d"),F.Day());
}

// ---------- the assessment ----------
void FS47Predecessor::OpenAssessment()
{
 if(!M||!M->UI||!M->Freeform)return;
 auto& F=*M->Freeform;
 Tray.Remove(TEXT("assessment"));
 // Read: OPS may say it now (StatusLine). Kept open, the first time: the rack clicks over onto next year's meter (M7, the reverse
 // of the closing order's), and the station's finale follows (StepKept).
 const bool bFirstRead=!bOutcomeRead&&Outcome!=EOutcome::None;
 bOutcomeRead=Outcome!=EOutcome::None;
 if(bFirstRead&&!bTest)ReadDay=F.Day(); // LOOP-R12A-20261117
 S47Unlocks::AssessmentRead(M,bOutcomeRead&&!bTest); // LOOP-R12A-20261117 (Tom): INVASION, once the letter is read
 if(bFirstRead&&Outcome==EOutcome::Stays&&!Seen.Contains(TEXT("kept")))
 {
  Seen.Add(TEXT("kept"));KeptDay=F.Day();
  if(M->Audio)M->Audio->Sfx(TEXT("rack_switch"),FS47Sound{.Gain=.8f});
  UE_LOG(LogTemp,Display,TEXT("S47: predecessor: kept open, letter read on day %d"),KeptDay);
 }
 // In a real game the letter is what was written on the day; the developer's menu asks for each in turn.
 const FString Letter=bTest||F.FindingText(AssessKey()).IsEmpty()?OutcomeLetter(Outcome):F.FindingText(AssessKey());
 FS47Doc D=MakeDoc(TEXT("assessment"));D.Page=Letter;D.Transcript=Letter;if(M->Story)M->Story->AddDoc(D);
 TArray<S47Kit::FW> Rows;
 Rows.Add(S47Kit::Paper(Letter));
 const TWeakPtr<uint8> Guard=Life;
 const auto Back=[this,Guard](const TCHAR* Label,bool bPrimary)
 {
  return S47Kit::Button(Label,[this,Guard]{if(Guard.IsValid()&&M&&M->UI)M->UI->Close();},bPrimary);
 };
 const auto Keys=[this,Guard]{return S47Kit::Button(TEXT("Hang your keys on the board and go"),[this,Guard]{if(Guard.IsValid())OpenKeys();});};
 switch(Outcome)
 {
 case EOutcome::Stays:
  Rows.Add(S47Kit::Button(TEXT("Go on"),[this,Guard]{if(Guard.IsValid())OpenKept();},true));Rows.Add(Keys());break;
 case EOutcome::KnowsEnough:
  Rows.Add(Para(X::WhatYouKnow(),900.f));
  Rows.Add(Back(TEXT("Stay out the notice"),true));Rows.Add(Keys());break;
 case EOutcome::ClosedOriginals:case EOutcome::ClosedNothing:
  Rows.Add(Back(TEXT("Stay out the notice"),true));Rows.Add(Keys());break;
 case EOutcome::Gone:
  Rows.Add(Para(TEXT("You read this over someone's shoulder. It was opened on the desk you sat at, by the operator who starts tonight. Nobody at the station expects you back. Your originals and photographs are where you left them."),900.f,true));
  Rows.Add(S47Kit::Button(TEXT("Start the shift as the new operator"),[this,Guard]{if(Guard.IsValid())ToTitle(true);},true));
  Rows.Add(S47Kit::Button(TitleButton(),[this,Guard]{if(Guard.IsValid())ToTitle(false);}));
  // Once (critic round 5): after one "Not yet" a further stretch of lost time ends it, as "There will not be a second time" said.
  if(OffersNotYet())Rows.Add(S47Kit::Button(TEXT("Not yet. Go back to the station, and Ward's review with it"),[this,Guard]
  {
   if(!Guard.IsValid()||!M->Freeform)return;
   NotYet();if(M->UI)M->UI->Close();
  }));
  break;
 default:Rows.Add(Back(TEXT("Back to work"),true));break;
 }
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: assessment read: %s"),NameOf(Outcome));
 M->UI->Open(S47Kit::Shell(M->UI,Outcome==EOutcome::Gone?TEXT("TO THE NIGHT OPERATOR, SARO"):TEXT("ASSESSMENT"),S47Kit::Col(Rows),900));
 M->RequestAutosave();
}

// ---------- the keys ----------
void FS47Predecessor::NotYet()
{
 // Once (critic round 5): an old page or a stray call after the first reprieve gives no second one.
 if(!M||!M->Freeform||!OffersNotYet())return;
 // A real reprieve (M7): only a further stretch of lost time sends somebody else; otherwise the review goes by the work. Never
 // sooner than the first assessment was set for.
 TakenAtReprieve=M->Freeform->TimesTaken();GoneNoticed=0;
 Outcome=EOutcome::None;bOutcomeRead=false;ReadDay=0;AssessDay=FMath::Max(M->Freeform->Day()+14,FirstAssessDay());
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: gone taken back at %d takings: next assessment day %d"),TakenAtReprieve,AssessDay);
 M->RequestAutosave();
}
void FS47Predecessor::OpenKept()
{
 if(!M||!M->UI||!M->Freeform)return;
 auto& F=*M->Freeform;const FTally C=Count();
 TArray<S47Kit::FW> Rows;
 Rows.Add(Para(FString::Printf(TEXT("%s, 1986. SARO stays open through the end of the fiscal year, %s. Somewhere behind the control room a relay has clicked over onto the county's new meter."),*DateText(KeptDay>0?KeptDay:F.Day()),*DateText(FiscalEndDay())),940.f));
 Account(Rows,C,940.f,true);
 Rows.Add(Para(TEXT("The files on Reyes and on Mara Ortiz stay with the county. The station stays with you. Three jobs come up on the OPS terminal each morning at 08:00, as before, and Dr. Ward's notes come on Mondays."),940.f,true));
 const TWeakPtr<uint8> Guard=Life;
 Rows.Add(S47Kit::Button(TEXT("Back to work. The station is yours"),[this]{if(M&&M->UI)M->UI->Close();},true));
 Rows.Add(S47Kit::Button(TitleButton(),[this,Guard]{if(Guard.IsValid())ToTitle(false);}));
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: the page after KEPT OPEN"));
 M->UI->Open(S47Kit::Shell(M->UI,TEXT("SARO STAYS OPEN"),S47Kit::Col(Rows),940));
}
// ---------- after the assessment (LOOP-R12A-20261117) ----------
FString FS47Predecessor::RoutingText(EOutcome O,int32 Check,const FString& AssessOn,const FString& CloseOn,bool bClosed,int32 YouStage)
{
 const bool bStays=O==EOutcome::Stays;
 FString Out=FString::Printf(TEXT("ZCZC MRD 0702\nTO   SARO CALICHE / NIGHT DESK\nFM   MERIDIAN / ROUTING 7\nRE   CANDLEWOOD, SERVICES CONTRACT\n\n1. THE COUNTY ASSESSMENT OF %s IS NOTED HERE. "),*AssessOn.ToUpper());
 Out+=bStays?FString(TEXT("THE STATION STAYS OPEN. SERVICES CONTINUE UNDER THE CONTRACT ON FILE.\n"))
  :bClosed?FString::Printf(TEXT("THE STATION CLOSED ON %s. THE CONTRACT DID NOT CLOSE WITH IT.\n"),*CloseOn.ToUpper()):FString::Printf(TEXT("THE STATION CLOSES ON %s. THE CONTRACT DOES NOT CLOSE WITH IT.\n"),*CloseOn.ToUpper());
 Out+=TEXT("2. ROUTING 7 HOLDS THE CONTRACT. IT SITS ABOVE THE DISTRICT OFFICE. DR. WARD ASSESSES THE STATION. THIS OFFICE COLLECTS FROM IT.\n");
 Out+=TEXT("3. WHAT IS COLLECTED: THE ORIGINAL OF EVERY RECORDING THE ARRAY MAKES THAT MATCHES NO KNOWN SOURCE. RECEIVER LOGS, STRIP CHARTS, TAPES, PRINTS. COPY 2 OF EACH NIGHT FILE COMES HERE.\n");
 Out+=TEXT("4. THE NIGHTS OF APRIL 1 TO 13 WERE COLLECTED IN FULL FROM THE NIGHT OPERATOR BEFORE YOU, ORIGINALS INCLUDED. THEY ARE NOT AVAILABLE TO THE COUNTY, TO THE DISTRICT OR TO YOU.\n");
 Out+=bStays?FString(TEXT("5. KEEP RECORDING. KEEP YOUR ORIGINALS IN ORDER AND DATED. THEY WILL BE COLLECTED AS BEFORE.\n"))
  :bClosed?FString(TEXT("5. UNDER SCHEDULE B THE ORIGINALS ARE COLLECTED FROM THE CLOSED STATION. A CAR CALLS FOR THEM. WHAT IS BOXED IS COLLECTED. WHAT IS NOT BOXED IS COLLECTED ALSO.\n"))
  :FString(TEXT("5. UNDER SCHEDULE B THE ORIGINALS ARE COLLECTED BEFORE CLOSING. A CAR CALLS ON THE LAST DAY. WHAT IS BOXED IS COLLECTED. WHAT IS NOT BOXED IS COLLECTED ALSO.\n"));
 // The check as SARO-KNOWS has it: 1 cashed (its own "NO. 0002 PRESENTED" telex not out yet), 3 presented, 2 kept.
 if(Check==3)Out+=TEXT("6. PAYMENT NO. 0002 WAS PRESENTED. YOU ARE ON THE SCHEDULE AS A PAID SOURCE.\n");
 else if(Check==1)Out+=TEXT("6. PAYMENT NO. 0002 HAS BEEN CASHED. YOU ARE ON THE SCHEDULE AS A PAID SOURCE.\n");
 else if(Check==2)Out+=TEXT("6. PAYMENT NO. 0002 HAS NOT BEEN PRESENTED. IT IS NOT REQUIRED. THE SCHEDULE DOES NOT WAIT FOR CONSENT.\n");
 Out+=RoutingYou(YouStage,O,Check==0?6:7); // N-75: the night operator on file (YouStage 0: nothing)
 return Out+TEXT("\nNNNN");
}
FString FS47Predecessor::AfterCreditsText(EOutcome O,const FString& CloseOn,bool bClosed)
{
 if(O!=EOutcome::Stays&&bClosed)return FString::Printf(TEXT("SARO closed on %s. The array is stowed and the county power is off, and the key on your ring still opens the door."),*CloseOn);
 if(O==EOutcome::Stays)return TEXT("The station is still yours. The log goes on from tonight, the array where you left it, and the jobs come up on the OPS terminal at 08:00 as before.");
 return FString::Printf(TEXT("SARO closes on %s. Until then the station is yours, and the notice runs as it was written."),*CloseOn);
}
void FS47Predecessor::StepAfterAssess()
{
 auto& F=*M->Freeform;
 if(!bOutcomeRead)ReadDay=0;else if(ReadDay<=0)ReadDay=F.Day();
 S47Unlocks::AssessmentRead(M,bOutcomeRead&&!bTest);
 if(bTest)return;
 const double Hour=FMath::Fmod(FMath::Max(0.,F.Clock()),86400.)/3600.;
 // The telex: the morning after the letter was read (a full machine: the next look).
 if(RoutingDue(Outcome,bOutcomeRead,ReadDay,RoutingSent(),F.Day(),Hour))
 {
  const int32 Check=F.SaroKnows?F.SaroKnows->State().Check:0;
  if(F.QueueTelex(RoutingDoc(),TEXT("Telex: MERIDIAN / ROUTING 7"),TEXT("MERIDIAN / ROUTING 7"),RoutingText(Outcome,Check,DateText(AssessDay),DateText(CloseDay),bClosed,YouStageInt())))
  {
   Seen.Add(TEXT("routing7"));Seen.Add(TEXT("routing7-late"));
   // TENSION-20261127 review: a split early telex played on with s47.ward.OriginalsEarly 0 gets this whole one late; point 4 is in it,
   // so its own telex is not sent as well (and the credits do not wait for it).
   if(Seen.Contains(TEXT("routing7-split")))Seen.Add(TEXT("routing7-part4"));
   UE_LOG(LogTemp,Display,TEXT("S47: predecessor: ROUTING 7's telex after the assessment (%s, check %d), day %d"),NameOf(Outcome),Check,F.Day());
   M->RequestAutosave();
  }
 }
 // TENSION-20261127 slice 1b (STORY_ANALYSE T5): the early telex of day 15 went without April 1 to 13; its point 4 comes now, the morning
 // after the letter was read, as its own telex. Owed once it was split, whatever the switch says now; the credits wait for it (below).
 // TOM-1127-23 (s47.story.Part4After 1): instead the morning after the end credits were seen, as a sting after Continue; the credits
 // do not wait for it. An older save that saw its credits before the day was kept counts from the day it loads.
 const bool bSplit=Seen.Contains(TEXT("routing7-split"));
 const bool bAfterRoll=Part4AfterOn();
 if(Seen.Contains(TEXT("end-credits"))&&CreditsDay<=0)CreditsDay=F.Day();
 const bool bPart4Sent=Seen.Contains(TEXT("routing7-part4")),bOutcomeLive=Outcome!=EOutcome::None&&Outcome!=EOutcome::Gone;
 if((bAfterRoll?Part4AfterCreditsDue(bSplit,bPart4Sent,bOutcomeLive,Seen.Contains(TEXT("end-credits")),CreditsDay,F.Day(),Hour)
   :S47Tension::Part4Due(bSplit,bPart4Sent,bOutcomeLive,bOutcomeRead,ReadDay,F.Day(),Hour))
  &&F.QueueTelex(Part4Doc(),TEXT("Telex: MERIDIAN / ROUTING 7"),TEXT("MERIDIAN / ROUTING 7"),Part4Text(Outcome,DateText(AssessDay))))
 {
  Seen.Add(TEXT("routing7-part4"));
  UE_LOG(LogTemp,Display,TEXT("S47: predecessor: ROUTING 7's point 4 %s (%s), day %d"),bAfterRoll?TEXT("after the end credits (s47.story.Part4After)"):TEXT("after the assessment"),NameOf(Outcome),F.Day());
  M->RequestAutosave();
 }
 // The credits: at a calm moment at the station, by day; kept open, after Dale's run of the array (StepKept), not over it.
 const bool bAtSaro=IsValid(M->Web.Get())&&M->Web->Area()==TEXT("saro");
 // The roll has ended: its Continue page, here and not from inside its own Tick (review, round 12a).
 // LOOP-R13B-20261117: seen only now, at the roll's end (a pause over it rolls it again); never over the pause menu.
 if(CreditsScoreDue(bScorePausedByCredits,Ending.IsValid(),M->bPausedByMenu)){bScorePausedByCredits=false;if(M->Score)M->Score->Pause(false);}
 if(bCreditsEnded&&!M->bPausedByMenu){bCreditsEnded=false;CreditsSeen();M->RequestAutosave(true);AfterCredits();return;}
 if(bCreditsEnded)return;
 const bool bThreat=(F.FarmSite&&F.FarmSite->VisitWantsGround())||(F.Attention&&F.Attention->Visiting())||(M->FieldRadio.IsValid()&&M->FieldRadio->PresenceHunting())||(F.Taken&&F.Taken->Busy())||(F.Happenings&&F.Happenings->BigLive());
 const bool bCalm=CreditsCalm(M->ModalOpen(),M->OneAtATime(),M->bPausedByMenu,F.Held()||(M->World&&M->World->bBusy)||(M->Flow&&M->Flow->bStarting),M->World&&M->World->bDriving,bRinging,bThreat,Ending.IsValid(),SaluteStage!=0||(Outcome==EOutcome::Stays&&!Seen.Contains(TEXT("kept-salute"))));
 // TENSION-20261127 slice 1b (STORY_ANALYSE T1): the credits only after the assessment night (the crew's leaving on night 30 is the
 // climax, not something after the roll), and once ROUTING 7's point 4 is read when it was kept back.
 // TOM-1127-23 (s47.story.Part4After): not when point 4 comes after the roll.
 const bool bRouted=RoutingRead(RoutingSent(),F.OnTelex(RoutingDoc()),ReadDay,F.Day())&&(!CreditsWaitForPart4(bSplit,bAfterRoll)||RoutingRead(Seen.Contains(TEXT("routing7-part4")),F.OnTelex(Part4Doc()),ReadDay,F.Day()));
 const bool bAfterNight=S47Tension::CreditsAfterNight(S47Tension::CreditsOn(),F.Day(),AssessDay,S47AlienAgenda::LastNight);
 if(CreditsDue(Outcome,bOutcomeRead,Seen.Contains(TEXT("end-credits")),bLeft,bRouted,bAtSaro,Hour,bCalm&&bAfterNight))RollCredits();
}
void FS47Predecessor::CreditsSeen()
{
 Seen.Add(TEXT("end-credits"));
 if(CreditsDay<=0&&M&&M->Freeform)CreditsDay=M->Freeform->Day(); // TOM-1127-23: ROUTING 7's point 4 the morning after (s47.story.Part4After)
}
void FS47Predecessor::RollCredits()
{
 if(!M||!M->UI||!M->Freeform)return;
 // LOOP-R13B-20261117: seen at the roll's end (Step), not here: the pause menu (or a lost focus) takes the page away, and then the
 // roll comes again from the top at the next calm moment, with its Continue page after it. Closed any other way, it is seen.
 if(Ending.IsValid())Ending->Dispose();
 Ending=SNew(SS47Ending).BoughtSfx(M->Audio&&M->Audio->BoughtSfx()).LargeText(M->UI->bLargeText);
 const TWeakPtr<uint8> Guard=Life;
 // As a page of its own (FS47FreeformSession::Held: the night stands while it rolls); closed any way, it is put away.
 // SIDEBAND holds under the roll (as Story's credits: the score paused), and comes back with the page closed.
 if(M->Score){M->Score->Pause(true);bScorePausedByCredits=true;}
 bCreditsEnded=false;
 M->UI->Open(Ending.ToSharedRef(),[this,Guard]
 {
  if(!Guard.IsValid())return;
  if(Ending.IsValid())Ending->Dispose();Ending.Reset();
  if(M&&M->Audio)M->Audio->Stop(TEXT("ff-credits"),2.f);
  const bool bPaused=M&&M->bPausedByMenu;
  if(!bCreditsEnded&&CreditsClosedSeen(false,bPaused)&&!Seen.Contains(TEXT("end-credits"))){CreditsSeen();if(M)M->RequestAutosave(true);}
  // The pause menu over the roll keeps the score paused; its Resume lets it go.
  if(M&&M->Score&&CreditsScoreResumes(bPaused)){M->Score->Pause(false);bScorePausedByCredits=false;}
 });
 Ending->Black(true,1400);
 if(M->Audio){FS47Sound O;O.DestNode=M->Audio->Music;O.Gain=.9f;M->Audio->LoopSfx(TEXT("ff-credits"),TEXT("titleMusic"),O);}
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: end credits after the assessment (%s), day %d"),NameOf(Outcome),M->Freeform->Day());
 const TWeakPtr<SS47Ending> Weak=Ending;
 Ending->Credits([this,Guard,Weak]{const TSharedPtr<SS47Ending> E=Weak.Pin();if(Guard.IsValid()&&E.IsValid()&&!E->Disposed())bCreditsEnded=true;});
}
void FS47Predecessor::AfterCredits()
{
 if(!M||!M->UI||!M->Freeform)return;
 if(M->Audio)M->Audio->Stop(TEXT("ff-credits"),2.5f);
 TArray<S47Kit::FW> Rows;
 FString After=AfterCreditsText(Outcome,DateText(CloseDay),bClosed);
 if(EarlyRouted()&&M->Freeform){const FTally C=Count();const FString Said=OriginalsSaid(C.OddSent,C.Kept,true);if(!Said.IsEmpty())After+=TEXT(" ")+Said;} // CASES-WARD-20261124
 Rows.Add(Para(After,760.f));
 Rows.Add(S47Kit::Button(TEXT("Continue"),[this]{if(M&&M->UI)M->UI->Close();},true));
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: after the credits, Continue"));
 // Opening the page closes the credits' own (and with it the roll, OnClose above).
 const TWeakPtr<uint8> Guard=Life;
 M->UI->Open(S47Kit::Shell(M->UI,TEXT("SARO"),S47Kit::Col(Rows),760),[this,Guard]{if(Guard.IsValid())bContinuePage=false;});
 bContinuePage=M->ModalOpen();
}
void FS47Predecessor::OpenKeys()
{
 if(!M||!M->UI||!M->Freeform)return;
 TArray<S47Kit::FW> Rows;
 const TWeakPtr<uint8> Guard=Life;
 Rows.Add(Para(TEXT("A plywood board with six brass hooks, three of them numbered. Hook 1 has nothing on it, and hasn't for some time. Your keys are in your hand."),760.f));
 Rows.Add(Para(TEXT("You don't owe anybody a phone call. If you hang them up, your shift here is over, and you get in your own car and go."),760.f));
 Rows.Add(Para(TEXT("This ends the game here, with what you have done so far. Your save stays, and you can take the keys back."),760.f,true));
 Rows.Add(S47Kit::Button(TEXT("Hang your keys on the hook and leave SARO"),[this,Guard]{if(Guard.IsValid())Leave();},true));
 Rows.Add(S47Kit::Button(TEXT("Keep the keys"),[this]{if(M&&M->UI)M->UI->Close();}));
 M->UI->Open(S47Kit::Shell(M->UI,TEXT("THE KEY BOARD"),S47Kit::Col(Rows),760));
}
void FS47Predecessor::Leave()
{
 if(!M||!M->Freeform)return;
 auto& F=*M->Freeform;
 bLeft=true;LeftDay=F.Day();LeftClock=F.Clock();
 if(M->Audio)M->Audio->Sfx(TEXT("keys"),FS47Sound{.Gain=.6f});
 const FTally C=Count();
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: keys on the board, day %d: filed %d, originals %d, photos %d, known %d, %s"),LeftDay,C.Filed,C.Originals,C.Photos,C.Known,NameOf(Outcome));
 M->RequestAutosave(true);
 OpenLeft();
}
void FS47Predecessor::OpenLeft()
{
 if(!M||!M->UI||!M->Freeform)return;
 auto& F=*M->Freeform;const FTally C=Count();
 const int32 Day=LeftDay>0?LeftDay:F.Day();
 const int32 Seconds=int32(FMath::Fmod(FMath::Max(0.,LeftClock),86400.));
 TArray<S47Kit::FW> Rows;
 Rows.Add(Para(FString::Printf(TEXT("%s, 1986. %02d:%02d. The keys swing a little on the hook, and stop."),*DateText(Day),Seconds/3600,(Seconds/60)%60),940.f));
 Account(Rows,C,940.f);
 // What becomes of SARO, from the numbers you leave.
 FString Saro;
 const EOutcome Would=Outcome!=EOutcome::None?Outcome:Decide(C);
 if(Outcome==EOutcome::Stays||(Outcome==EOutcome::None&&Would==EOutcome::Stays))Saro=TEXT("Ward reads the sheet you left and hires a relief operator out of Albuquerque. SARO stays open through the summer. Somebody else's name goes on the door next to Reyes's.");
 else if(Outcome==EOutcome::None)Saro=FString::Printf(TEXT("With nobody on nights, the assessment doesn't take long. On %s Dr. Ward signs the closing order. The dishes are stowed, the power is cut at the county line, and the binder goes in a box with your originals in it."),*DateText(AssessDay));
 else Saro=TEXT("The closing order was already signed. The dishes are stowed a little early, the power is cut at the county line, and the binder goes in a box with your originals in it.");
 Rows.Add(Para(Saro,940.f));
 Rows.Add(Para(C.Taken>0?FString::Printf(TEXT("It's a long way to anywhere. You drive it with the radio off. When they ask, you don't mention the hours you can't account for. %s."),C.Taken==1?TEXT("There were some"):TEXT("There were more than a few")):FString(TEXT("It's a long way to anywhere. You drive it with the radio off. Nobody stops you. In the first town with a phone, you think about it, and you buy a coffee instead.")),940.f,true));
 const TWeakPtr<uint8> Guard=Life;
 Rows.Add(Para(TEXT("Your save stays. You can take the keys back and go on from where you left."),940.f,true));
 Rows.Add(S47Kit::Button(TEXT("Take the keys back"),[this,Guard]{if(Guard.IsValid())TakeKeysBack();},true));
 Rows.Add(S47Kit::Button(TEXT("Return to the title"),[this,Guard]{if(Guard.IsValid())ToTitle(false);}));
 M->UI->Open(S47Kit::Shell(M->UI,TEXT("YOU LEFT SARO"),S47Kit::Col(Rows),940));
}
void FS47Predecessor::Account(TArray<TSharedRef<SWidget>>& Rows,const FTally& C,float Width,bool bStaying) const
{
 if(!M||!M->Freeform)return;
 const auto& F=*M->Freeform;
 // What you leave behind: only what is really so.
 TArray<FString> Open;int32 Unfiled=0;
 for(int32 Line=0;Line<FS47FreeformCases::CaseCount;++Line)if(const auto* K=F.CaseFile().Get(Line);K&&K->bOpen&&!K->bConcluded)Open.Add(FS47FreeformCases::Def(Line).Title);
 for(const auto& J:F.Jobs())if(J.CaseTest<0&&J.Stage>FS47FreeformSession::EJobStage::New&&J.Stage<FS47FreeformSession::EJobStage::Filed)++Unfiled;
 FString Behind=C.Filed>0?(bStaying?FString::Printf(TEXT("On file: %d jobs, and %d begun and not finished."),C.Filed,Unfiled):FString::Printf(TEXT("You leave %d jobs filed and %d begun and not finished."),C.Filed,Unfiled)):FString(bStaying?TEXT("Nothing is on file yet."):TEXT("You leave nothing filed."));
 Behind+=C.Originals+C.Photos>0?FString::Printf(TEXT(" %d originals in the binder and %d photographs in the album, all of them where they belong."),C.Originals,C.Photos):FString(TEXT(" No originals in the binder and no photographs in the album."));
 Behind+=FString::Printf(TEXT(" The array stands at %d of 27. The budget is $%d, and $%d is carried on the sheet."),C.Dishes,F.Budget(),C.Arrears);
 if(!Open.IsEmpty())Behind+=FString::Printf(TEXT(" Still open on the case board: %s."),*FString::Join(Open,TEXT(", ")));
 Rows.Add(Para(Behind,Width));
 // Reyes: what you did and did not go into.
 int32 Tags=0;for(const X::FTagDef& D:X::Tags())if(Seen.Contains(D.Doc))++Tags;
 FString About;
 if(!Seen.Contains(TEXT("locker")))About=TEXT("You never opened the locker next to yours. It still has Reyes's name on it.");
 else
 {
  About=Seen.Contains(TEXT("mail"))?TEXT("The letter you opened is back in Reyes's locker, with the twenty still in it."):TEXT("Reyes's mail is still in the locker, sealed.");
  About+=bPayReturned?TEXT(" The final pay has gone back to Ward, with your initials on the slip."):Seen.Contains(TEXT("pay"))?TEXT(" The final pay is where you found it, not called for."):TEXT("");
 }
 if(Tags>0)About+=FString::Printf(TEXT(" You read %d of Reyes's survey tags%s."),Tags,Tags<X::Tags().Num()?TEXT(", and the rest are still wired where they were left"):TEXT(""));
 // T16-17: Reyes's notebook, as far as it went.
 if(Seen.Contains(TEXT("talk_deputy_book")))About+=TEXT(" Reyes's notebook is in the deputy's file, every page you found, with where you found it.");
 else if(Seen.Contains(TEXT("book_cairn")))About+=TEXT(" Reyes's notebook is with you, the last of it from under the cairn's top stone.");
 else if(const int32 Pages=BookPages();Pages>0)About+=FString::Printf(TEXT(" You found %d %s of Reyes's notebook. The rest are where Reyes left them."),Pages,Pages==1?TEXT("page"):TEXT("pages"));
 if(Seen.Contains(WagonId))About+=RadioOn()?TEXT(" Wagon 23 is still on the flat, with its radio on."):TEXT(" Wagon 23 is still on the flat. You switched its radio off. You know how much that's worth.");
 Rows.Add(Para(About,Width));
}
void FS47Predecessor::TakeKeysBack()
{
 bLeft=false;LeftDay=0;LeftClock=0;
 if(!M)return;
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: keys taken back"));
 if(M->UI){M->UI->Close();M->UI->Toast(TEXT("You take your keys back off the hook."),4);}
 M->RequestAutosave(true);
}
bool FS47Predecessor::AwayFromStation() const
{
 return M&&M->Flow&&!M->Flow->bDevRun&&M->IsFreeform()&&!S47SaroSave::InStation(M);
}
FString FS47Predecessor::TitleButton() const
{
 return AwayFromStation()?FString(TEXT("Return to the title. Continue goes back to the log filed when you left SARO")):FString(TEXT("Return to the title. This save stays"));
}
void FS47Predecessor::ToTitle(bool bNextOperator)
{
 if(!M||!M->Flow)return;
 FString Err;
 // M7-E: the log is filed only inside the building (S47SaroSave::StationBlock). Away from it nothing is written now, and Continue
 // goes back to the departure filed on leaving, as the button said.
 const bool bAway=AwayFromStation();
 if(bAway){UE_LOG(LogTemp,Display,TEXT("S47: predecessor: to the title away from SARO: nothing filed, Continue returns to the last departure"));}
 else if(!M->Flow->bDevRun&&!M->Flow->AutosaveNow(&Err)){if(M->UI)M->UI->Toast(TEXT("Could not save just now: ")+Err,5);return;}
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: to the title%s"),bNextOperator?TEXT(", as the next operator"):TEXT(""));
 US47Flow* Flow=M->Flow;
 Flow->ToTitle();
 if(bNextOperator)Flow->RequestNewFreeform();
}

// ---------- the world ----------
void FS47Predecessor::BindOne(const FString& Id,const FS47Obj& Obj,double Range,TFunction<FString()> Label,TFunction<void()> Use)
{
 if(!Obj||!M||!IsValid(M->Inter)||!M->Web)return;
 const TWeakPtr<uint8> Guard=Life;
 FS47Interactable I;I.Id=Id;I.Object=Obj;I.Range=Range;
 I.Label=[Guard,Label]{return Guard.IsValid()?Label():FString();};
 I.Use=[Guard,Use]{if(Guard.IsValid())Use();};
 I.Examine=I.Label;
 M->Inter->Add(I);M->Web->MarkUsable(Obj.I,Id);
}
bool FS47Predecessor::BuildSaro()
{
 if(bBuiltSaro)return true;
 if(!M||!M->Freeform||!M->Freeform->Field||!IsValid(M->Web.Get())||!M->Web->IsLoaded()||!IsValid(M->Inter))return false;
 const int32 Parent=M->Web->Handle(TEXT("ext.group"));if(Parent<0)return false;
 auto& Field=*M->Freeform->Field;
 Scene=M->Web;
 const auto Stage=[&](const FString& Name,const FVector& At,const FVector& Size,uint32 Colour)->FS47Obj
 {
  FS47Obj O=Field.StageBox(Name,At,Size,Colour,Parent);
  if(O)if(const auto* N=M->Web->Node(O.I))if(N->Comp.IsValid())Shown.Add(N->Comp.Get());
  return O;
 };
 // A bank of two, simple shapes: they want a real model some day.
 const auto Locker=[&](const FString& Name,const FVector& At,TArray<FS47Obj>& Into)->FS47Obj
 {
  const FS47Obj Body=Stage(Name,At+FVector(0,.91,0),FVector(.46,1.82,.46),0x56635a);
  Into.Add(Stage(Name+TEXT("Door"),At+FVector(.235,.91,0),FVector(.015,1.72,.41),0x4c5850));
  for(int32 I=0;I<3;++I)Into.Add(Stage(FString::Printf(TEXT("%sVent%d"),*Name,I),At+FVector(.245,1.55+I*.05,0),FVector(.005,.015,.22),0x1c201d));
  Into.Add(Stage(Name+TEXT("Latch"),At+FVector(.25,1.,.15),FVector(.02,.13,.025),0x9a9d94));
  return Body;
 };
 LockerObj=Locker(TEXT("S47ReyesLocker"),LockerA,LockerParts);
 LockerTwoObj=Locker(TEXT("S47NextLocker"),LockerB,LockerTwoParts);
 LockerParts.Add(Stage(TEXT("S47ReyesLockerLabel"),LockerA+FVector(.247,1.74,0),FVector(.004,.045,.24),0xd8d4c6));
 BoardObj=Stage(TEXT("S47KeyBoard"),BoardAt,FVector(.02,.24,.34),0x7a5a3a);
 for(int32 I=0;I<6;++I)BoardParts.Add(Stage(FString::Printf(TEXT("S47KeyHook%d"),I),BoardAt+FVector(.025,I<3?.05:-.05,-.11+(I%3)*.11),FVector(.03,.012,.012),0xb09a5a));
 auto* Name=NewObject<UTextRenderComponent>(M->Web.Get(),TEXT("S47ReyesLockerName"));
 Name->SetMobility(EComponentMobility::Movable);Name->SetupAttachment(M->Web->GetRootComponent());
 Name->SetText(FText::FromString(TEXT("REYES")));Name->SetWorldSize(3.6f);Name->SetHorizontalAlignment(EHTA_Center);Name->SetVerticalAlignment(EVRTA_TextCenter);Name->SetTextRenderColor(FColor(30,30,28));
 Name->SetCollisionEnabled(ECollisionEnabled::NoCollision);Name->RegisterComponent();
 Name->SetWorldLocation(S47Three::ToUE(LockerA+FVector(.251,1.74,0)));Name->SetWorldRotation(FRotator(0,0,0));
 Shown.Add(Name);
 // After KEPT OPEN (StepKept): the second locker is the operator's. Not among Shown: StepKept says when it shows.
 auto* Ours=NewObject<UTextRenderComponent>(M->Web.Get(),TEXT("S47NextLockerName"));
 Ours->SetMobility(EComponentMobility::Movable);Ours->SetupAttachment(M->Web->GetRootComponent());
 Ours->SetText(FText::FromString(TEXT("NIGHT OPS")));Ours->SetWorldSize(3.2f);Ours->SetHorizontalAlignment(EHTA_Center);Ours->SetVerticalAlignment(EVRTA_TextCenter);Ours->SetTextRenderColor(FColor(216,212,198));
 Ours->SetCollisionEnabled(ECollisionEnabled::NoCollision);Ours->RegisterComponent();
 Ours->SetWorldLocation(S47Three::ToUE(LockerB+FVector(.251,1.74,0)));Ours->SetWorldRotation(FRotator(0,0,0));Ours->SetVisibility(false);
 KeptLabel=Ours;
 auto& Rects=M->Web->CollidersMutable(TEXT("saro"));
 if(!Rects.ContainsByPredicate([](const FS47Rect& R){return R.Id==TEXT("ff:reyes-lockers");}))Rects.Add({LockerA.X-.24,LockerA.X+.24,LockerA.Z-.24,LockerB.Z+.24,TEXT("ff:reyes-lockers"),true});
 bBuiltSaro=true;bBound=false;
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: locker bank and key board at the station"));
 return true;
}
bool FS47Predecessor::BuildLand()
{
 if(bBuiltLand)return true;
 if(!M||!M->Freeform||!M->Freeform->Places||!M->Player||!IsValid(M->Web.Get())||!IsValid(M->Inter))return false;
 const int32 Root=M->Web->Handle(TEXT("world.legs.road.area.group"));if(Root<0)return false;
 auto* Web=M->Web.Get();
 Scene=M->Web;
 // A SARO survey marker: a white lath, a blue flag, a manila tag, and a little more to point at than that.
 for(const X::FTagDef& D:X::Tags())
 {
  double PX=0,PZ=0;if(!M->Freeform->Places->Spot(D.Place,PX,PZ))continue;
  FSpot Spot;Spot.Id=D.Doc;Spot.X=PX+D.OffX;Spot.Z=PZ+D.OffZ;
  const auto Part=[&](const FString& Suffix,const FVector& Local,const FVector& Size,uint32 Colour)->UStaticMeshComponent*
  {
   auto* C=Piece(Web,Cube,FString::Printf(TEXT("S47Reyes_%s_%s"),D.Doc,*Suffix),Colour);if(!C)return nullptr;
   C->SetWorldScale3D(FVector(Size.X,Size.Z,Size.Y));Spot.Parts.Add(C);Spot.Local.Add(Local);Spot.Turn.Add(FRotator::ZeroRotator);Shown.Add(C);
   return C;
  };
  Part(TEXT("Lath"),FVector(0,.65,0),FVector(.05,1.3,.022),0xd8d4c6);
  Part(TEXT("Flag"),FVector(.13,1.2,0),FVector(.24,.14,.006),0x2f5f9a);
  Part(TEXT("Tag"),FVector(.05,.85,.016),FVector(.075,.13,.004),0xc9b27d);
  // The lath alone is hard to point at. This is what the eye's ray finds; nobody sees it.
  if(auto* Hit=Part(TEXT("Pick"),FVector(0,.8,0),FVector(1.,1.7,1.),0))
  {
   Pickable(Hit);Hit->SetHiddenInGame(true);Shown.Pop();Hidden.Add(Hit);
   Spot.Hit=Web->ObjAt(Web->AdoptNode(Hit,Root,FString::Printf(TEXT("S47Reyes_%s_Hit"),D.Doc)));
  }
  Land.Add(Spot);
 }
 // Wagon 23: the same district wagon Story's call-out comes in, and nobody in it.
 bool bClear=false;double WX=WagonX,WZ=WagonZ;
 for(double R=0;R<=260&&!bClear;R+=26)for(int32 I=0;I<(R>0?8:1)&&!bClear;++I)
 {
  const double TX=WagonX+FMath::Cos(I*UE_DOUBLE_PI/4)*R,TZ=WagonZ+FMath::Sin(I*UE_DOUBLE_PI/4)*R;
  if(!S47OpenLand::InRim(TX,TZ,20)||S47OpenLand::InSaroCore(TX,TZ,15)||S47OpenLand::InStationCore(TX,TZ,15)||FMath::Abs(TX)<16||S47Relief::HillStops(TX,TZ,5))continue;
  WX=TX;WZ=TZ;bClear=true;
 }
 WagonSpot=FSpot();WagonSpot.Id=WagonId;WagonSpot.X=WX;WagonSpot.Z=WZ;
 if(auto* Body=Piece(Web,WagonBody,TEXT("S47Wagon23"),0))
 {
  WagonSpot.Parts.Add(Body);Shown.Add(Body);int32 Painted=PaintWhite(Web,Body);
  if(auto* Door=Piece(Web,WagonDoor,TEXT("S47Wagon23Door"),0)){WagonSpot.Parts.Add(Door);Shown.Add(Door);Painted+=PaintWhite(Web,Door);}
  UE_LOG(LogTemp,Display,TEXT("S47: predecessor: wagon 23 painted white: %d slots"),Painted);
  for(int32 I=0;I<3;++I)if(auto* Bar=Piece(Web,Cube,FString::Printf(TEXT("S47Wagon23Bar%d"),I),I==1?0x9aa3a6:0xc9862a)){WagonSpot.Parts.Add(Bar);Shown.Add(Bar);}
  for(int32 Side=0;Side<2;++Side)
  {
   auto* L=NewObject<UTextRenderComponent>(Web,*FString::Printf(TEXT("S47Wagon23Label%d"),Side));
   L->SetMobility(EComponentMobility::Movable);L->SetupAttachment(Web->GetRootComponent());L->SetText(FText::FromString(TEXT("DISTRICT\nMAINTENANCE  23")));L->SetWorldSize(9.f);
   L->SetHorizontalAlignment(EHTA_Center);L->SetVerticalAlignment(EVRTA_TextCenter);L->SetTextRenderColor(FColor(28,54,92));L->SetCollisionEnabled(ECollisionEnabled::NoCollision);L->RegisterComponent();
   WagonSpot.Parts.Add(L);Shown.Add(L);
  }
  if(auto* Hit=Piece(Web,Cube,TEXT("S47Wagon23Pick"),0))
  {
   Pickable(Hit);Hit->SetHiddenInGame(true);WagonSpot.Parts.Add(Hit);Hidden.Add(Hit);
   WagonSpot.Hit=Web->ObjAt(Web->AdoptNode(Hit,Root,TEXT("S47Wagon23Hit")));
  }
 }
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: wagon 23 stands at road %.0f %.0f%s; %d survey tags"),WX,WZ,bClear?TEXT(""):TEXT(" (no clear ground found: as planned)"),Land.Num());
 for(FSpot& P:Land)Seat(P);
 if(!WagonSpot.Parts.IsEmpty())SeatWagon();
 bBuiltLand=true;bBoundLand=false;
 return true;
}
void FS47Predecessor::Bind()
{
 if(!M||!IsValid(M->Web.Get())||(bBound&&bBoundLand))return;
 for(auto& P:Shown)if(auto* C=P.Get())C->SetVisibility(true);
 if(bBuiltSaro&&!bBound)
 {
 bBound=true;
 for(auto& R:M->Web->CollidersMutable(TEXT("saro")))if(R.Id==TEXT("ff:reyes-lockers"))R.bEnabled=true;
 if(LockerObj)
 {
  BindOne(TEXT("ff:reyes:locker"),LockerObj,2.6,[this]{return Seen.Contains(TEXT("locker"))?FString(TEXT("Locker: REYES")):FString(TEXT("Locker: REYES / open it"));},[this]{OpenLocker();});
  for(const FS47Obj& O:LockerParts)if(O)M->Web->MarkUsable(O.I,TEXT("ff:reyes:locker"));
 }
 if(LockerTwoObj)
 {
  BindOne(TEXT("ff:reyes:locker2"),LockerTwoObj,2.6,[this]{return KeptOpen()?FString(TEXT("Locker: NIGHT OPS")):FString(TEXT("Locker: no name on it"));},[this]{if(M&&M->UI)M->UI->Toast(KeptOpen()?TEXT("Ward's office has been by with the label tape. It's yours now."):TEXT("Empty, and clean. It's yours if you want it. Nobody has told you so."),4);});
  for(const FS47Obj& O:LockerTwoParts)if(O)M->Web->MarkUsable(O.I,TEXT("ff:reyes:locker2"));
 }
 if(BoardObj)
 {
  BindOne(TEXT("ff:reyes:keys"),BoardObj,2.6,[this]{return bLeft?FString():FString(TEXT("Key board / hang up your keys"));},[this]{OpenKeys();});
  for(const FS47Obj& O:BoardParts)if(O)M->Web->MarkUsable(O.I,TEXT("ff:reyes:keys"));
 }
 }
 if(!bBuiltLand||bBoundLand)return;
 bBoundLand=true;
 for(const FSpot& P:Land)
 {
  const FString Doc=P.Id;
  BindOne(TEXT("ff:reyes:")+Doc,P.Hit,3.4,[this,Doc]{return Seen.Contains(Doc)?FString(TEXT("A SARO survey tag / in Reyes's hand")):FString(TEXT("A SARO survey tag / read it"));},[this,Doc]{ReadDoc(Doc);});
 }
 BindOne(TEXT("ff:reyes:wagon"),WagonSpot.Hit,4.5,[this]{return Seen.Contains(WagonId)?FString(TEXT("Wagon 23")):FString(TEXT("A white wagon / look closer"));},[this]{OpenWagon();});
 for(const TCHAR* A:{TEXT("road"),TEXT("diner")})if(M->Web->HasWalkArea(A))for(auto& R:M->Web->CollidersMutable(A))if(R.Id==TEXT("ff:wagon23"))R.bEnabled=true;
}
double FS47Predecessor::GroundAt(double RoadX,double RoadZ,const FSpot& Spot,bool& bHit) const
{
 bHit=false;
 const FVector Road=S47Legs::ORIGINS(TEXT("road"));
 double Y=Road.Y+S47RoadTerrain::SurfaceY(RoadX,RoadZ);
 if(!M||!IsValid(M->Web.Get()))return Y;
 if(UWorld* Wld=M->Web->GetWorld())
 {
  FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47PredecessorGround),true);
  for(const auto& P:Spot.Parts)if(auto* C=Cast<UPrimitiveComponent>(P.Get()))Q.AddIgnoredComponent(C);
  if(Wld->LineTraceSingleByChannel(Hit,S47Three::ToUE(FVector(Road.X+RoadX,Y+30,Road.Z+RoadZ)),S47Three::ToUE(FVector(Road.X+RoadX,Y-30,Road.Z+RoadZ)),ECC_Visibility,Q)){Y=S47Three::ToThree(Hit.ImpactPoint).Y;bHit=true;}
 }
 return Y;
}
void FS47Predecessor::Seat(FSpot& Spot)
{
 if(!M||!M->Player||!IsValid(M->Web.Get()))return;
 const FVector Road=S47Legs::ORIGINS(TEXT("road"));
 const FVector World(Road.X+Spot.X,0,Road.Z+Spot.Z);
 const double Near=FVector2D(M->Player->Pos.X-World.X,M->Player->Pos.Z-World.Z).Size();
 bool bHit=false;const double Y=GroundAt(Spot.X,Spot.Z,Spot,bHit);
 for(int32 I=0;I<Spot.Parts.Num();++I)if(auto* C=Spot.Parts[I].Get())C->SetWorldLocation(S47Three::ToUE(FVector(World.X,Y,World.Z)+Spot.Local[I]));
 Spot.bSeated=bHit&&Near<300;
}
void FS47Predecessor::SeatWagon()
{
 if(!M||!M->Player||!IsValid(M->Web.Get()))return;
 const FVector Road=S47Legs::ORIGINS(TEXT("road"));
 bool bHit=false;const double Y=GroundAt(WagonSpot.X,WagonSpot.Z,WagonSpot,bHit);
 const FVector At(Road.X+WagonSpot.X,Y,Road.Z+WagonSpot.Z);
 const FQuat Car=S47Three::Euler(0,WagonHeading,0);
 const FVector Up(0,1,0),Right=Car.RotateVector(FVector(1,0,0)),Fwd=Car.RotateVector(FVector(0,0,-1));
 const auto Pose=[](USceneComponent* C,const FVector& Where,const FQuat& Q)
 {
  if(!C)return;double E[16];S47Three::Compose(Where,Q,FVector::OneVector,E);
  C->SetWorldTransform(S47Three::MatToUE(E));C->AddLocalRotation(FRotator(0,-90,0));
 };
 int32 I=0;
 const auto Next=[&]()->USceneComponent*{return WagonSpot.Parts.IsValidIndex(I)?WagonSpot.Parts[I++].Get():nullptr;};
 Pose(Next(),At,Car);
 {
  // The driver's door stands open, as it was found.
  const FVector Hinge(-.73,.72,-.86);const FQuat Leaf=S47Three::Euler(0,-1.05,0);
  Pose(Next(),At+Car.RotateVector(Hinge-Leaf.RotateVector(Hinge)),Car*Leaf);
 }
 for(int32 B=0;B<3;++B)if(auto* Bar=Next())
 {
  Bar->SetWorldLocation(S47Three::ToUE(At+Up*1.52+Right*((B-1)*.42)+Fwd*.25));Bar->SetWorldRotation(FRotator(0,-FMath::RadiansToDegrees(WagonHeading)-90,0));Bar->SetWorldScale3D(FVector(.36,.12,.09));
 }
 for(int32 Side=0;Side<2;++Side)if(auto* L=Next())
 {
  const double S=Side==0?1:-1;
  L->SetWorldLocation(S47Three::ToUE(At+Up*.55+Right*(S*.93)+Fwd*.6));L->SetWorldRotation(FRotator(0,-FMath::RadiansToDegrees(WagonHeading)+(S>0?0:180),0));
 }
 if(auto* Pick=Next())
 {
  Pick->SetWorldLocation(S47Three::ToUE(At+Up*.9));Pick->SetWorldRotation(FRotator(0,-FMath::RadiansToDegrees(WagonHeading)-90,0));Pick->SetWorldScale3D(FVector(5.1,1.9,1.8));
 }
 for(const TCHAR* A:{TEXT("road"),TEXT("diner")})
 {
  if(!M->Web->HasWalkArea(A))continue;
  auto& Rects=M->Web->CollidersMutable(A);
  int32 Index=Rects.IndexOfByPredicate([](const FS47Rect& R){return R.Id==TEXT("ff:wagon23");});
  if(Index==INDEX_NONE){FS47Rect R;R.Id=TEXT("ff:wagon23");Index=Rects.Add(R);}
  const double CH=FMath::Abs(FMath::Cos(WagonHeading)),SH=FMath::Abs(FMath::Sin(WagonHeading)),HalfW=.95,HalfL=2.55;
  const double Ex=CH*HalfW+SH*HalfL,Ez=SH*HalfW+CH*HalfL;
  Rects[Index].MinX=At.X-Ex;Rects[Index].MaxX=At.X+Ex;Rects[Index].MinZ=At.Z-Ez;Rects[Index].MaxZ=At.Z+Ez;Rects[Index].bEnabled=true;
 }
 const double Near=FVector2D(M->Player->Pos.X-At.X,M->Player->Pos.Z-At.Z).Size();
 WagonSpot.bSeated=bHit&&Near<300;
}
void FS47Predecessor::StepRadio()
{
 if(!M||!M->Player||!IsValid(M->Audio))return;
 const FVector Road=S47Legs::ORIGINS(TEXT("road"));
 const FVector At(Road.X+WagonSpot.X,M->Player->Pos.Y,Road.Z+WagonSpot.Z);
 const double Dist=FVector2D(M->Player->Pos.X-At.X,M->Player->Pos.Z-At.Z).Size();
 const bool bNear=!WagonSpot.Parts.IsEmpty()&&Dist<RadioReach&&RadioOn()&&!bLeft&&M->World&&(M->World->Area==TEXT("road")||M->World->Area==TEXT("diner"));
 if(bNear&&!bRadioLoop)
 {
  // The set's own static, from what the game already has. Nothing new was recorded.
  FS47Sound O;O.Gain=.22f;O.bLoop=true;O.At=At;
  M->Audio->LoopSfx(RadioKey,TEXT("radio_static"),O);bRadioLoop=true;
  UE_LOG(LogTemp,Display,TEXT("S47: predecessor: wagon 23's radio in earshot, %.0f m"),Dist);
 }
 else if(!bNear&&bRadioLoop){M->Audio->Stop(RadioKey,.3f);bRadioLoop=false;}
}
void FS47Predecessor::FillMap(FS47MapView& View) const
{
 if(!Live()||WagonSpot.Parts.IsEmpty())return;
 const bool bKept=Found(WagonId);
 if(!bKept&&!Heard(WagonId))return;
 double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
 FS47MapPin P;P.East=WagonSpot.X;P.South=WagonSpot.Z-SaroZ;P.Label=TEXT("wagon 23");P.bHeard=!bKept;View.Pins.Add(P);
}
bool FS47Predecessor::WorldSpot(const FString& Id,FString& OutArea,double& OutX,double& OutZ) const
{
 if(Id==TEXT("locker")){OutArea=TEXT("saro");OutX=LockerA.X+1.2;OutZ=LockerA.Z;return true;}
 if(Id==TEXT("keys")){OutArea=TEXT("saro");OutX=BoardAt.X+1.3;OutZ=BoardAt.Z;return true;}
 // ROOM6-FREEFORM-20261122: on the covered walk at the motel, before room 6's door (S47MotelV2RouteTest: the aisle x -41.9, room 6 at z 705)
 if(Id==TEXT("room6")){OutArea=TEXT("saro");OutX=-41.9;OutZ=705.;return true;}
 const FVector Road=S47Legs::ORIGINS(TEXT("road"));
 const FSpot* P=Id==WagonId?&WagonSpot:Land.FindByPredicate([&](const FSpot& Q){return Q.Id==Id;});
 if(!P)return false;
 OutArea=TEXT("road");OutX=Road.X+P->X;OutZ=Road.Z+P->Z;
 return true;
}

// ---------- the developer's menu and the tests ----------
void FS47Predecessor::TestOn(){bTest=true;BuildSaro();BuildLand();Bind();}
void FS47Predecessor::TestLetter(){TestOn();ReadDoc(TEXT("letter"));}
void FS47Predecessor::TestWeek()
{
 TestOn();if(!M||!M->Freeform)return;
 const int32 Week=++WeekNoted;const FString Id=FString::Printf(TEXT("week-%d"),Week);
 const FTally C=Count();
 M->Freeform->RecordEvidence(TEXT("ward-")+Id,X::WeekNote(Week,C.Filed,C.Concluded,C.Dishes,C.Clean,C.Arrears,FMath::Max(0,AssessDay-M->Freeform->Day()),DateText(AssessDay),Points(C),PointsToStay,C.Taken,C.Land,Decide(C)==EOutcome::Stays,LeverWords(C),C.Reprieved,C.Field));
 ReadDoc(Id);
}
void FS47Predecessor::TestRing()
{
 TestOn();bRinging=true;RingLeft=45;
 if(M&&M->Audio){FS47Sound O;O.Gain=.45f;O.bLoop=true;M->Audio->LoopSfx(RingKey,TEXT("phoneRing"),O);}
 if(M&&M->UI)M->UI->Toast(TEXT("The control room phone is ringing."),5);
}
bool FS47Predecessor::TestBark()
{
 TestOn();if(!M||!M->FieldRadio||!M->Freeform)return false;
 M->FieldRadio->TestOwn();
 const X::FBark* B=NextBark();if(!B)return false;
 const bool bSaid=M->FieldRadio->Message(FString(TEXT("DALE: "))+B->Line);
 if(bSaid)Seen.Add(FString(TEXT("bark_"))+B->Id);
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: test: Dale on the walkie: %s"),B->Id);
 return bSaid;
}
bool FS47Predecessor::TestHail()
{
 TestOn();if(!M||!M->FieldRadio||!M->Freeform)return false;
 M->FieldRadio->TestOwn();
 const X::FBark* B=NextBark();
 const FString Id=B?FString(B->Id):FString();const TWeakPtr<uint8> Guard=Life;
 FS47FieldRadio::FHail Words;Words.First=X::WalkieLine(TEXT("hail"));Words.Again=X::WalkieLine(TEXT("hail_again"));Words.GiveUp=X::WalkieLine(TEXT("hail_gone"));
 const bool bOut=M->FieldRadio->Hail(Words,[this,Guard,Id]{if(Guard.IsValid())SayBark(Id);},[this,Guard]{if(Guard.IsValid())MissedHail();});
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: test: Dale hails%s, %s"),bOut?TEXT(""):TEXT(" (not heard)"),Id.IsEmpty()?TEXT("nothing due"):*Id);
 return bOut;
}
void FS47Predecessor::TestOutcome(EOutcome O)
{
 TestOn();if(!M||!M->Freeform)return;
 Outcome=O;
 const FString Text=OutcomeLetter(O);
 UE_LOG(LogTemp,Display,TEXT("S47: predecessor: test outcome %s"),NameOf(O));
 FS47Doc D=MakeDoc(TEXT("assessment"));D.Page=Text;D.Transcript=Text;if(M->Story)M->Story->AddDoc(D);
 // The letter the player would have had: replaced, not added to, in a test.
 OpenAssessment();
}
void FS47Predecessor::TestLeave(){TestOn();Leave();}
void FS47Predecessor::TestAssessNow()
{
 TestOn();if(!M||!M->Freeform)return;
 auto& F=*M->Freeform;
 const int32 Days=FMath::Max(0,AssessDay-F.Day());
 if(Days>0)F.TestAdvance(Days*86400.);
 Outcome=EOutcome::None;NewsIn=0;Outcome=Decide(Count());Decided();
}
void FS47Predecessor::TestFound(const FString& Id){TestOn();if(M)ReadDoc(Id);}
bool FS47Predecessor::TestRadioOff(){if(!M||!M->Freeform)return false;RadioOffDay=M->Freeform->Day();return !RadioOn();}

// ---------- what may be said ----------
TArray<FString> FS47Predecessor::AllText()
{
 TArray<FString> Out;
 for(const X::FDocDef& D:X::Docs()){Out.Add(D.Title);Out.Add(D.Page);Out.Add(D.Summary);}
 for(const X::FPerson& P:X::People())
 {
  for(const X::FSay& L:P.First)Out.Add(L.Line);
  for(const X::FTopic& Q:P.Topics){Out.Add(Q.Label);if(Q.Note)Out.Add(Q.Note);for(const X::FSay& L:Q.Says)Out.Add(L.Line);}
 }
 for(const X::FBark& B:X::Barks())Out.Add(B.Line);
 for(const X::FWalkieLine& L:X::WalkieLines())Out.Add(L.Line);
 for(const X::FAskLine& L:X::AskLines())Out.Add(L.Line); // DALEHINT-20261117
 const FString D=TEXT("MONDAY, JUNE 2");
 Out.Add(X::Letter(false,D,D));Out.Add(X::Letter(true,D,D));Out.Add(X::RulesSheet(D,D));Out.Add(X::LetterV1(false,D,D));Out.Add(X::LetterV1(true,D,D));Out.Add(X::RulesSheetV1(D,D));Out.Add(X::WeekNote(1,3,0,20,3,5,20,D,1,PointsToStay,0));Out.Add(X::WeekNote(2,9,2,21,9,0,13,D,7,PointsToStay,1));Out.Add(X::WeekNote(3,9,2,21,9,0,6,D,4,PointsToStay,2));
 Out.Add(X::Stays(D,30,2,25,0,true));Out.Add(X::KnowsEnough(D,3,0,20,5,D));Out.Add(X::WhatYouKnow());Out.Add(X::ClosedOriginals(D,3,0,20,5,6,2,D));Out.Add(X::ClosedNothing(D,0,0,20,5,D));Out.Add(X::NextOperator(D,D,6,2,3));
 Out.Add(X::TakenWarning(D,2));Out.Add(X::ClosedNow(D));
 Out.Add(X::TakenWarning(D,1));Out.Add(X::HoursSaid(1));Out.Add(X::HoursSaid(2));Out.Add(X::WeekNote(2,9,2,21,9,0,13,D,7,PointsToStay,1)); // LOOP-GONE-LEGIBLE-20261113
 // M7: the levers in her words, the notes after KEPT OPEN, what the Stays letter says of what was found, and the inspector.
 const FString AllLevers=X::Levers(false,false,0,false,1,60,80)+X::Levers(true,true,2,true,0,0,80)+X::Levers(false,false,-1,false,0,0,80);
 Out.Add(AllLevers);Out.Add(X::WeekNote(4,20,1,25,18,45,2,D,6,PointsToStay,3,2,false,AllLevers));Out.Add(X::WeekNote(4,20,1,25,18,0,2,D,7,PointsToStay,0,0,true,AllLevers));
 Out.Add(X::Apart(1));Out.Add(X::Apart(2));Out.Add(X::Apart(5));Out.Add(X::Apart(2,true)); // FELT-WEEK1-REST (6) // EVIDENCE-DOSSIER-20261113
 Out.Add(X::Archived(2));Out.Add(X::Archived(3)); // EVIDENCE-DOSSIER slice 3
 Out.Add(X::KeptNote(5,30,26,0,D,1,AllLevers));Out.Add(X::Stays(D,30,2,25,0,true,X::Followed(true,true,true,true,true)));
 // T16-17: what the places and the binder say of Reyes's notebook, and the locker's cover.
 for(const X::FBookStep& S:X::Book()){if(S.Find)Out.Add(S.Find);if(S.Take)Out.Add(S.Take);}
 for(int32 W=0;W<6;++W)Out.Add(X::Inspector(D,D,W));
 Out.Add(TEXT("Return to the title. Continue goes back to the log filed when you left SARO"));
 for(const EOutcome O:{EOutcome::Stays,EOutcome::KnowsEnough,EOutcome::ClosedOriginals,EOutcome::ClosedNothing}){Out.Add(Part4Text(O,D));for(const int32 Ch:{0,1,2,3}){Out.Add(RoutingText(O,Ch,D,D));Out.Add(RoutingText(O,Ch,D,D,true));}Out.Add(AfterCreditsText(O,D));Out.Add(AfterCreditsText(O,D,true));} // LOOP-R12A-20261117
 return Out;
}
bool FS47Predecessor::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 OK=S47DaleLights::SelfTest(Lines)&&OK; // DALE-ORBHINT-20261124
 OK=S47WalkieNoise::SelfTest(Lines)&&OK; // WALKIE-NOISE-20261124
 OK=S47DalePlaces::SelfTest(Lines)&&OK; // DALE-PLACES-20261124
 OK=S47ScenLive::SelfTest(Lines)&&OK; // DALE-SCEN-20261125
 const auto Check=[&](bool B,const TCHAR* Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s predecessor: %s"),B?TEXT("PASS"):TEXT("FAIL"),Why));};
 // The line: the outside only. Nothing from Story's far side, in any paper or any mouth.
 static const TCHAR* const Far[]={TEXT("forty-seven"),TEXT("forty seven"),TEXT("47"),TEXT("tomas"),TEXT("tomás"),TEXT("vega"),TEXT("silhouette"),TEXT("cable"),TEXT("the cut"),TEXT("sight line"),TEXT("closing point"),TEXT("kinski"),TEXT("alien"),TEXT("ufo"),TEXT("saucer"),TEXT("abduct"),TEXT("taken"),TEXT("photograph of"),TEXT("8.15"),TEXT("old road"),TEXT("the event"),TEXT("chevy"),TEXT("chevrolet"),TEXT("winnebago"),TEXT("cadillac"),TEXT("pepsi"),TEXT("tyre"),TEXT("windscreen"),TEXT("grey"),TEXT("programme")};
 bool bClean=true;FString Offender;
 for(const FString& Text:AllText())
 {
  const FString Low=Text.ToLower();
  for(const TCHAR* W:Far)if(Low.Contains(W)){bClean=false;Offender=FString(W)+TEXT(" in: ")+Text.Left(60);}
 }
 Check(bClean,TEXT("no paper and no person says anything from Story's far side"));
 {
  // Night logs her office has initialed count a little, once (M7): one point from LogsForPoint, and no more for more of them.
  FTally Usual;Usual.Filed=12;Usual.Clean=10;
  FTally Enough=Usual;Enough.Logs=LogsForPoint;FTally Many=Usual;Many.Logs=30;FTally Few=Usual;Few.Logs=LogsForPoint-1;
  Check(Points(Few)==Points(Usual)&&Points(Enough)==Points(Usual)+1&&Points(Many)==Points(Usual)+1,TEXT("initialed night logs count toward the assessment: one point, once"));
  FTally Cards=Usual;Cards.Filed=60;Cards.Clean=60;FTally Guess=Usual;Guess.Guessed=2;
  Check(Points(Cards)==Points(Usual)&&Points(Guess)==Points(Usual),TEXT("a pile of cards past the floor earns nothing, nor does a filing with nothing behind it"));
  FTally OneTape=Usual;OneTape.Tapes=1;FTally TwoTapes=Usual;TwoTapes.Tapes=2;
  Check(Points(OneTape)==Points(Usual)&&Points(TwoTapes)==Points(Usual)+1,TEXT("two tapes with something on them nobody heard count one point"));
  // EVIDENCE-DOSSIER slice 3 (Tom, 13 November): one point for two of the near three filed, two for all three; nothing for none or
  // one; the threshold stands, so a player with no files is assessed as before. Her line says so only when they count.
  FTally Files0=Usual,Files1=Usual,Files2=Usual,Files3=Usual;Files1.Archived=1;Files2.Archived=2;Files3.Archived=3;
  Check(Points(Files0)==Points(Usual)&&Points(Files1)==Points(Usual)&&Points(Files2)==Points(Usual)+1&&Points(Files3)==Points(Usual)+2&&PointsToStay==6&&Decide(Files0)==Decide(Usual)
   &&X::Archived(0).IsEmpty()&&X::Archived(1).IsEmpty()&&!X::Archived(2).IsEmpty()&&X::Archived(3)!=X::Archived(2)&&X::Archived(9)==X::Archived(3)&&!X::Archived(3).Contains(TEXT("three")),
   TEXT("EVIDENCE-DOSSIER slice 3: Dr. Ward's review gives one point for two files filed each to itself and two for three; the threshold of six is unchanged"));
 }
 if(!bClean)Lines.Add(FString(TEXT("FAIL predecessor: "))+Offender);
 // Reyes is only ever Reyes.
 bool bNeutral=true;
 for(const FString& Text:AllText())
 {
  const FString Low=Text.ToLower();
  for(const TCHAR* W:{TEXT("reyes, he"),TEXT("reyes, she"),TEXT("reyes's wife"),TEXT("reyes's husband"),TEXT("mr. reyes"),TEXT("ms. reyes"),TEXT("mrs. reyes")})bNeutral&=!Low.Contains(W);
 }
 Check(bNeutral,TEXT("Reyes is not given a sex or a first name"));
 // The trail: each tag sits at a place that exists, and each points on, to the last.
 TSet<FString> Tagged;bool bOnward=true;int32 Ends=0;
 for(const X::FTagDef& D:X::Tags())
 {
  Tagged.Add(D.Place);const X::FDocDef* Doc=X::Doc(D.Doc);
  bOnward&=Doc&&FS47Places::Def(D.Place)!=nullptr;
  if(Doc&&Doc->Next){bOnward&=FS47Places::Def(Doc->Next)!=nullptr;}else ++Ends;
 }
 Check(bOnward&&Ends==1,TEXT("every tag is at a real place and points on to the next, and one is the last"));
 int32 Places=0;for(const auto& D:FS47Places::Defs())if(FString(D.Id)!=TEXT("motel"))++Places;
 Check(Tagged.Num()==X::Tags().Num()&&Tagged.Num()>=FMath::Min(Places,8)&&X::Tags().Num()<=10,TEXT("eight to ten notes out on the land, one at each place"));
 bool bAllDocs=true;for(const X::FDocDef& D:X::Docs())bAllDocs&=FCString::Strlen(D.Page)>40&&FCString::Strlen(D.Summary)>20&&(!D.Next||FS47Places::Def(D.Next));
 Check(bAllDocs,TEXT("each paper has its text, its note for the records, and a real place if it points to one"));
 bool bCases=true;for(const X::FCaseNote& N:X::CaseNotes()){bool bFound=false;for(int32 L=0;L<FS47FreeformCases::CaseCount;++L)bFound|=FString(FS47FreeformCases::Def(L).Title)==N.CaseTitle;bCases&=bFound&&X::Doc(N.Doc);}
 Check(bCases,TEXT("the notes among a case's sheets are tied to cases that exist"));
 {
  // T16-17 (→ M3/M7): Reyes's notebook through the month. Every step has its paper and a real place (or the binder, or the post);
  // each step after the first waits for one read before it; the days never go back; each page that names a place on the map names
  // one whose page is due by then, so no pointer sends the player to nothing.
  const TArray<X::FBookStep>& Steps=X::Book();
  bool bReal=Steps.Num()>=5,bOrder=true,bPointed=true;int32 Last=0,Firsts=0;TSet<FString> Before;
  for(const X::FBookStep& S:Steps)
  {
   const FString Where=S.Where;const X::FDocDef* Doc=X::Doc(S.Doc);
   bReal&=Doc&&(Where==TEXT("binder")||Where==TEXT("post")||FS47Places::Def(Where)!=nullptr)&&((Where==TEXT("post"))==(S.Find==nullptr))&&(S.Find==nullptr)==(S.Take==nullptr);
   Firsts+=S.After?0:1;bOrder&=S.FromDay>=Last&&(!S.After||Before.Contains(S.After));Last=S.FromDay;Before.Add(S.Doc);
   if(Doc&&Doc->Next)
   {
    const X::FBookStep* There=Steps.FindByPredicate([&](const X::FBookStep& Q){return FString(Q.Where)==Doc->Next&&Q.After&&FString(Q.After)==S.Doc;});
    bPointed&=There&&There->FromDay<=S.FromDay&&!FS47Places::AtSaro(Doc->Next);
   }
  }
  Check(bReal&&bOrder&&Firsts==1,TEXT("T16-17: Reyes's notebook, page by page: each at a real place, each after the one before, and the days never go back"));
  Check(bPointed,TEXT("T16-17: a page that puts a place on the map points at one on the land whose page is already there"));
  // Paced through the month: weeks one, two and three each open a step; the deputy takes the book after the last, and Dale has
  // a word for the first page and the last.
  bool bWeek[3]={false,false,false};for(const X::FBookStep& S:Steps)if(S.FromDay>=1&&S.FromDay<=21)bWeek[(S.FromDay-1)/7]=true;
  const X::FBookStep& End=Steps.Last();
  const X::FPerson* Dep=X::Person(TEXT("deputy"));
  const X::FTopic* Gives=Dep?Dep->Topics.FindByPredicate([](const X::FTopic& Q){return FString(Q.Id)==TEXT("book");}):nullptr;
  const X::FBark* First=X::Barks().FindByPredicate([](const X::FBark& Q){return FCString::Strcmp(Q.Id,TEXT("oldhouse"))==0;});
  const X::FBark* Final=X::Barks().FindByPredicate([](const X::FBark& Q){return FCString::Strcmp(Q.Id,TEXT("notebook"))==0;});
  Check(bWeek[0]&&bWeek[1]&&bWeek[2]&&Gives&&Gives->Needs&&FString(Gives->Needs)==End.Doc&&X::Doc(End.Doc)&&!X::Doc(End.Doc)->Next&&First&&First->Needs&&Final&&Final->Needs&&Final->FromDay>=End.FromDay
   &&FString(First->Needs)==Steps[0].Doc&&FString(Final->Needs)==TEXT("talk_deputy_book"),TEXT("T16-17: weeks one to three each open a step of it, and it ends with the deputy, never with a place that explains"));
  // Pure: open on its day, after the page before; the post sends once.
  const X::FBookStep* Card=X::BookStep(TEXT("book_signout"));const X::FBookStep* Shack=X::BookStep(TEXT("book_shack"));
  TSet<FString> Have;const bool bNotYet=Card&&!BookOpen(*Card,Have,30);Have.Add(TEXT("book_shack"));
  Check(Card&&Shack&&bNotYet&&!BookOpen(*Card,Have,Card->FromDay-1)&&BookOpen(*Card,Have,Card->FromDay)&&BookOpen(*Shack,TSet<FString>{TEXT("book_backroom")},Shack->FromDay),TEXT("T16-17: a step opens on its day and only after the page before it"));
  // Without a game: nothing in a place's panel, nothing new to say there, nothing due.
  FS47Predecessor NoBook(nullptr);NoBook.Begin(nullptr,false,1);TArray<TSharedRef<SWidget>> NoRows;NoBook.PlaceRows(TEXT("backroom"),NoRows);
  Check(NoRows.IsEmpty()&&!NoBook.PlaceNews(TEXT("backroom"))&&!NoBook.BookDue(TEXT("book_backroom"))&&NoBook.BookPages()==0,TEXT("T16-17: without a Freeform game no place shows a page of it"));
  // Saved as what was read: the pages, the folder posted, the deputy's talk, through a Continue; and its end counts in what is known.
  auto Bk=S47J::New();S47J::Set(Bk,TEXT("opens"),1);S47J::Set(Bk,TEXT("seen"),TArray<FString>{TEXT("book_backroom"),TEXT("book_shack"),TEXT("book_signout"),TEXT("book_file_sent"),TEXT("book_cairn"),TEXT("talk_deputy_book")});
  FS47Predecessor Kept(nullptr);Kept.Begin(S47J::Read(S47J::Write(Bk)),false,24);
  const TArray<FString> Again2=S47J::Strs(Kept.Save(),TEXT("seen"));
  Check(Again2.Contains(TEXT("book_file_sent"))&&Again2.Contains(TEXT("book_cairn"))&&Kept.BookPages()==3&&Kept.Known()==2,TEXT("T16-17: the pages read and the folder posted survive a Continue, and the end of the book counts in what is known"));
  // The windmill's page is a lead out on the land; the others are Reyes's April, not tonight's.
  Check(FS47FreeformCases::LineForFinding(TEXT("reyes_book_windmill"))==FS47FreeformCases::LandLine&&FS47FreeformCases::LineForFinding(TEXT("reyes_book_cairn"))==-1&&FS47FreeformCases::LineForFinding(TEXT("reyes_book_backroom"))==-1,
   TEXT("T16-17: the windmill's page is a lead in OUT ON THE LAND, and only that page"));
  Check(X::Followed(false,false,false,false,true).Contains(TEXT("notebook"))&&!X::Followed(true,true,true,true,false).Contains(TEXT("notebook")),TEXT("T16-17: the Stays letter names the notebook only when the deputy has it"));
 }
 // Dale.
 FS47Predecessor Quiet(nullptr);Quiet.Begin(nullptr,false,1);
 TSet<FString> BarkIds;bool bBarks=true;for(const X::FBark& B:X::Barks()){BarkIds.Add(B.Id);bBarks&=FCString::Strlen(B.Line)>10&&FCString::Strlen(B.Line)<190;}
 Check(bBarks&&BarkIds.Num()==X::Barks().Num()&&!Quiet.Meets(TEXT("letter"))&&Quiet.Meets(nullptr),TEXT("Dale's lines fit a toast, each once, and each waits for what it answers"));
 const X::FPerson* DalePerson=X::Person(TEXT("dale"));
 bool bBack=false;for(const X::FTopic& Q:DalePerson?DalePerson->Topics:TArray<X::FTopic>())bBack|=Q.Needs&&FString(Q.Needs)==TEXT("known6");
 Check(DalePerson&&DalePerson->Topics.Num()>=6&&bBack,TEXT("Dale has several talks, and what he lets slip waits until you have gone far enough"));
 {
  // WALKIE-USE-20261108: called on the walkie, he answers by the hour and by what the player is doing, or not at all.
  const auto Reply=[](double Hour,TFunction<void(FDaleCall&)> Set){FDaleCall Call;Call.Hour=Hour;if(Set)Set(Call);const TCHAR* R=DaleReply(Call);return FString(R?R:TEXT("-"));};
  const TFunction<void(FDaleCall&)> Plain=[](FDaleCall&){};
  Check(Reply(4.,Plain)==TEXT("-")&&Reply(6.9,Plain)==TEXT("-")&&Reply(17.5,Plain)==TEXT("-")&&Reply(20.,[](FDaleCall& Call){Call.Answered=4;})==TEXT("-"),TEXT("asleep, on his way home, or had enough: Dale does not answer the walkie"));
  Check(Reply(20.,[](FDaleCall& Call){Call.bAtStation=true;})==TEXT("station")&&Reply(20.,[](FDaleCall& Call){Call.bDriving=true;})==TEXT("driving")&&Reply(21.,[](FDaleCall& Call){Call.bFarOut=true;})==TEXT("far")&&Reply(22.,Plain)==TEXT("evening"),TEXT("in the evening his answer follows where the player is and what they are doing"));
  Check(Reply(2.5,[](FDaleCall& Call){Call.bInside=true;})==TEXT("late_in")&&Reply(2.5,Plain)==TEXT("late_out")&&Reply(.5,Plain)==TEXT("midnight")&&Reply(10.,Plain)==TEXT("day"),TEXT("after two, around midnight and in the day he says something else"));
  Check(Reply(20.,[](FDaleCall& Call){Call.SinceLast=300;})==TEXT("again")&&Reply(20.,[](FDaleCall& Call){Call.Answered=3;})==TEXT("enough")&&Reply(20.,[](FDaleCall& Call){Call.bMissed=true;Call.bDriving=true;})==TEXT("missed")&&Reply(23.,[](FDaleCall& Call){Call.bLostTime=true;})==TEXT("hours"),TEXT("called again too soon, too often, after his own call went unanswered, or after lost hours"));
  bool bLines=true;TSet<FString> LineIds;
  for(const X::FWalkieLine& L:X::WalkieLines()){LineIds.Add(L.Id);bLines&=FCString::Strlen(L.Line)>10&&FCString::Strlen(L.Line)<190;}
  for(const TCHAR* Want:{TEXT("hail"),TEXT("hail_again"),TEXT("hail_gone"),TEXT("finally"),TEXT("again"),TEXT("enough"),TEXT("missed"),TEXT("driving"),TEXT("hours"),TEXT("late_in"),TEXT("late_out"),TEXT("midnight"),TEXT("day"),TEXT("station"),TEXT("array"),TEXT("far"),TEXT("evening"),TEXT("relay_pre"),TEXT("relay_post")})bLines&=!X::WalkieLine(Want).IsEmpty();
  Check(bLines&&LineIds.Num()==X::WalkieLines().Num(),TEXT("every walkie reply has its words, each id once, and they fit a toast"));
  // DALEHINT-20261117: called from the place he sent the player to check, his word for it, once; anywhere else, or again, the grumble.
  Check(Reply(20.,[](FDaleCall& Call){Call.bAtAsk=true;})==TEXT("ask")&&Reply(20.,[](FDaleCall& Call){Call.bAtAsk=true;Call.SinceLast=300;Call.bMissed=true;Call.bFarOut=true;})==TEXT("ask")
   &&Reply(.5,[](FDaleCall& Call){Call.bAtAsk=true;})==TEXT("ask")&&Reply(20.,[](FDaleCall& Call){Call.bAtAsk=true;Call.bDriving=true;})==TEXT("driving")
   &&Reply(20.,[](FDaleCall& Call){Call.bAtAsk=true;Call.Answered=3;})==TEXT("enough")&&Reply(4.,[](FDaleCall& Call){Call.bAtAsk=true;})==TEXT("-"),
   TEXT("DALEHINT: at the place he sent you to, his word comes before a grumble; not at the wheel, not when he has had enough, not asleep"));
  {
   FDaleAsk A;A.Kind=TEXT("carcass");A.Place=TEXT("land:playa");A.X=100;A.Z=200;A.Radius=45;
   const double Said=86400.+22*3600.;A.Until=NoonAfter(Said);
   const FVector2D There(110,190),Elsewhere(200,200);
   FDaleCall Call;Call.Hour=22.5;Call.bFarOut=true;
   Call.bAtAsk=AtAsk(A,Said+1800,There);const FString First=DaleReply(Call);
   A.bSaid=true;Call.bAtAsk=AtAsk(A,Said+3600,There);const FString Second=DaleReply(Call);
   A.bSaid=false;Call.bAtAsk=AtAsk(A,Said+1800,Elsewhere);const FString Away=DaleReply(Call);
   Check(First==TEXT("ask")&&Second==TEXT("far")&&Away==TEXT("far")&&AtAsk(A,Said,FVector2D(100,244))&&!AtAsk(A,Said,FVector2D(100,246)),
    TEXT("DALEHINT: the word only inside the place's radius, and only once; a second call there, or one from elsewhere, gets the grumble"));
   Check(NoonAfter(22*3600.)==86400.+12*3600.&&NoonAfter(86400.+2*3600.)==86400.+12*3600.&&NoonAfter(86400.+10*3600.)==2*86400.+12*3600.
    &&AskHolds(A,2*86400.)&&AskHolds(A,2*86400.+11.9*3600)&&!AskHolds(A,2*86400.+12*3600.)&&!AskHolds(FDaleAsk(),0.),
    TEXT("DALEHINT: an ask lapses at noon after it was said (one before 08:00 at that day's noon); none, none holds"));
   FS47Predecessor Mem(nullptr);
   FDaleAsk B=A;B.Kind=TEXT("missing");B.Until=0;
   Mem.TestAsk(A,Said);const bool bFirst=Mem.Ask().Kind==TEXT("carcass")&&!Mem.Ask().bSaid;
   Mem.TestAsk(B,Said+600);
   const bool bLatest=Mem.Ask().Kind==TEXT("missing")&&Mem.Ask().Until==NoonAfter(Said+600);
   FS47Predecessor::NoteAsk(nullptr,A);
   Mem.Begin(nullptr,false,1);
   Check(bFirst&&bLatest&&!Mem.Ask().IsSet(),TEXT("DALEHINT: the ask is remembered, the latest replaces the one before, and a game's start clears it"));
   // N-29 (s47.save.DaleTask): the open task over a Save and a Begin (a Continue), its noon dropping it; an older save has none
   {
    IConsoleVariable* DtCv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.save.DaleTask"));
    const int32 WasForce=ForceDaleTask;ForceDaleTask=1;
    FS47Predecessor Out(nullptr);Out.Begin(nullptr,false,3);FDaleAsk Mill=A;Mill.Kind=TEXT("mill");Mill.Place=TEXT("windmill");Mill.Region=TEXT("alderete");Mill.Radius=40;Mill.DueBy=Said+5400;
    Mill.Title=TEXT("Baca windmill");Mill.bFieldLead=true;
    Out.TestAsk(Mill,Said);
    const S47J::FObj Kept=S47J::Read(S47J::Write(Out.Save()));
    FS47Predecessor Back(nullptr);Back.Begin(Kept,false,3,Said+1200);
    const FDaleAsk& R=Back.Ask();
    const bool bRound=S47J::Obj(Kept,TEXT("daleAsk")).IsValid()&&R.Kind==TEXT("mill")&&R.Place==TEXT("windmill")&&R.Region==TEXT("alderete")&&R.X==Mill.X&&R.Z==Mill.Z&&R.Radius==40
     &&R.Until==Mill.Until&&R.DueBy==Mill.DueBy&&R.Title==Mill.Title&&R.bFieldLead&&!R.bSaid&&!R.bReached&&!R.bLapsed&&Back.ActiveAsk(Said+1200)==&R;
    FS47Predecessor Late(nullptr);Late.Begin(Kept,false,4,Mill.Until+1);
    FS47Predecessor Unknown(nullptr);Unknown.Begin(Kept,false,3);
    auto OldJ=S47J::Read(S47J::Write(Out.Save()));OldJ->RemoveField(TEXT("daleAsk"));FS47Predecessor Older(nullptr);Older.Begin(OldJ,false,3,Said+60);
    FS47Predecessor None(nullptr);None.Begin(nullptr,false,3);
    const bool bDrop=!Late.Ask().IsSet()&&Unknown.Ask().IsSet()&&!Older.Ask().IsSet()&&!None.Save()->HasField(TEXT("daleAsk"));
    ForceDaleTask=0;
    FS47Predecessor Off(nullptr);Off.Begin(Kept,false,3,Said+1200);
    const bool bOff=!Off.Ask().IsSet()&&!Out.Save()->HasField(TEXT("daleAsk"));
    ForceDaleTask=WasForce;
    Check(bRound,TEXT("N-29, a: Dale's open task survives a Save and a Begin (place, radius, noon, due-by, still open), nothing said again"));
    Check(bDrop,TEXT("N-29, b: a task past its noon at the load is dropped; an older save without the key, or none, starts with no task"));
    Check(bOff&&DtCv&&DtCv->GetInt()==1,TEXT("N-29, c: s47.save.DaleTask default 1; 0 neither saves nor restores it, as before"));
   }
   Check(!AskAt(nullptr,TEXT("lights"),TEXT("saucer_rock"),true,1,2).IsSet()&&!AskAt(nullptr,TEXT("lights"),TEXT("farm")).IsSet()
    &&AskAt(nullptr,TEXT("carcass"),TEXT("farm"),true,1,2).Radius==45&&AskAt(nullptr,TEXT("mill"),TEXT("windmill"),true,1,2,40).Radius==40
    &&!WillAsk(nullptr,FDaleAsk())&&static_cast<bool>(WillAsk(nullptr,AskAt(nullptr,TEXT("shack"),TEXT("shack"),true,1,2))),
    TEXT("DALEHINT: nothing is asked about the flat-top rock or a place it cannot find; a thing found has its own radius"));
  }
  {
   // His words for every kind he sends the player for: two or three each, fit a toast, his own (no brand, no British spelling, no
   // name, nothing Freeform keeps out), the place's own first.
   static const TCHAR* const NotSaid[]={TEXT("dale"),TEXT("chevy"),TEXT("chevrolet"),TEXT("ford"),TEXT("dodge"),TEXT("gmc"),TEXT("jeep"),TEXT("winnebago"),TEXT("coke"),TEXT("pepsi"),TEXT("tyre"),TEXT("tyres"),TEXT("windscreen"),TEXT("grey"),TEXT("programme"),TEXT("colour"),TEXT("metre"),TEXT("torch")};
   TMap<FString,int32> Per;bool bFit=true;TArray<FString> All;FString Bad;
   for(const X::FAskLine& L:X::AskLines())
   {
    if(!*L.Place)Per.FindOrAdd(L.Kind)++;
    const FString T=L.Line;All.Add(T);bFit&=T.Len()>20&&T.Len()<190;
    TArray<FString> Words;T.ToLower().ParseIntoArray(Words,TEXT(" "));
    for(FString& W:Words){W=W.TrimChar(TEXT('.')).TrimChar(TEXT(',')).TrimChar(TEXT('?')).TrimChar(TEXT(':'));for(const TCHAR* N:NotSaid)if(W==N)Bad+=T.Left(30)+TEXT(" ");}
   }
   bool bEach=true;
   for(const TCHAR* K:{TEXT("lights"),TEXT("marks"),TEXT("empty"),TEXT("trace"),TEXT("landing"),TEXT("carcass"),TEXT("stranded"),TEXT("missing"),TEXT("windmill_knock"),TEXT("mine_knock"),TEXT("school_swing"),TEXT("cairn_stones"),TEXT("trough_birds"),TEXT("mill"),TEXT("shack")})
    bEach&=Per.FindRef(K)>=2&&Per.FindRef(K)<=3&&!X::AskLine(K,FString(),FString(),0).IsEmpty();
   const FString Farm=X::AskLine(TEXT("lights"),TEXT("farm"),TEXT("farm"),0),Town=X::AskLine(TEXT("lights"),TEXT("church"),TEXT("caliche"),1),Land=X::AskLine(TEXT("lights"),TEXT("land:playa"),TEXT("land"),2);
   const FString Lint=S47Dossier::LintWords(All);
   Check(bEach&&bFit&&Bad.IsEmpty()&&Lint.IsEmpty()&&Farm.Contains(TEXT("Alderete"))&&Town.Contains(TEXT("town"))&&!Land.Contains(TEXT("Alderete"))&&!Land.Contains(TEXT("In town"))
    &&X::AskLine(TEXT("nothing"),FString(),FString(),0).IsEmpty()&&X::AskLine(TEXT("mill"),FString(),FString(),-3)==X::AskLine(TEXT("mill"),FString(),FString(),1),
    *(FString(TEXT("DALEHINT: two or three words of his for each kind he sends you for, the place's own first, his own words"))+(Bad.IsEmpty()&&Lint.IsEmpty()?FString():TEXT(": ")+Bad+Lint)));
  }
  // D45-20261110 (D45-26): the first day. After his hello the line about his bench (his own words, never a remote cable), and a
  // second line that day only for something the player went and did; never the jobs filed.
  {
   const FString Bench=X::WalkieLine(TEXT("bench"));
   bool bAnswers=true;for(const X::FBark& Each:X::Barks())bAnswers&=!DayOneSecond(Each.Id)||(Each.Needs&&FCString::Strlen(Each.Needs)>0&&Each.FromDay<=1);
   Check(Bench.Contains(TEXT("printer"))&&Bench.Contains(TEXT("my bench"))&&Bench.EndsWith(TEXT("Dale out."))&&!Bench.ToLower().Contains(TEXT("remote"))&&!Bench.ToLower().Contains(TEXT("cable"))
    &&DayOneSecond(TEXT("tag"))&&DayOneSecond(TEXT("locker"))&&DayOneSecond(TEXT("mine"))&&!DayOneSecond(TEXT("filed1"))&&!DayOneSecond(TEXT("hello"))&&!DayOneSecond(nullptr)&&bAnswers
    &&!Quiet.SecondBarkToday()&&!Quiet.HelloWaitsForWalkie()&&Quiet.BarksSaid()==0,
    TEXT("the first day: his bench after his hello, and a second line only for the tag, the locker or the mine; without a game neither"));
  }
  // D46-20261110 (D46-3): the second day's first line answers the array that turned by itself in the night; his bench was off.
  {
   const TArray<X::FBark>& All=X::Barks();
   const X::FBark* Turned=All.FindByPredicate([](const X::FBark& Q){return FCString::Strcmp(Q.Id,TEXT("turned"))==0;});
   const FString Said=Turned?FString(Turned->Line):FString();
   Check(Turned&&All.Num()>1&&FCString::Strcmp(All[1].Id,TEXT("turned"))==0&&Turned->FromDay==2&&Turned->Needs&&FCString::Strcmp(Turned->Needs,TEXT("turned1"))==0
    &&Said.StartsWith(TEXT("Not my bench."))&&Said.EndsWith(TEXT("Dale out."))&&!Said.ToLower().Contains(TEXT("remote"))&&!Said.ToLower().Contains(TEXT("cable"))&&!Said.Contains(TEXT("47"))
    &&!DayOneSecond(TEXT("turned"))&&!Quiet.Meets(TEXT("turned1")),
    TEXT("the second day: his first line is that the array was not his bench, and only once the turned array is on the record"));
  }
  FS47Predecessor NoGame(nullptr);
  Check(NoGame.AnswerWalkie().IsEmpty()&&NoGame.RelayLine(TEXT("A rancher reports lights.")).IsEmpty()&&NoGame.ServiceBand().IsEmpty(),TEXT("without a Freeform game there is no Dale on the walkie and no carrier on the band"));
 }
 // The assessment.
 FTally Grind;Grind.Filed=60;Grind.Clean=60;Grind.Photos=5;Grind.Dishes=14;
 Check(Decide(Grind)!=EOutcome::Stays,TEXT("sixty cards and nothing else carried through is not enough to stay"));
 FTally Good;Good.Filed=FiledFloor;Good.Clean=FiledFloor;Good.Concluded=2;Good.Field=1;Good.Dishes=14;
 Check(Decide(Good)==EOutcome::Stays,TEXT("two cases carried through and readable records: SARO stays"));
 FTally Mended;Mended.Filed=FiledFloor;Mended.Clean=FiledFloor;Mended.Concluded=1;Mended.Field=1;Mended.Dishes=25;
 Check(Decide(Mended)==EOutcome::Stays,TEXT("one case and a mended array: SARO stays too"));
 FTally Sloppy=Good;Sloppy.Clean=2;Check(Decide(Sloppy)!=EOutcome::Stays,TEXT("not on records nobody can read"));
 FTally Idle=Good;Idle.Filed=FiledFloor-1;Idle.Clean=Idle.Filed;Check(Decide(Idle)!=EOutcome::Stays,TEXT("not without the work itself"));
 {
  // Ward's Monday remark promises what the assessment will do.
  bool bTrue=true;
  for(const FTally& Ty:{Grind,Good,Mended,Sloppy})
  {
   const bool bStays=Decide(Ty)==EOutcome::Stays;
   const FString W=X::WeekNote(2,Ty.Filed,Ty.Concluded,Ty.Dishes,Ty.Clean,0,10,TEXT("MONDAY"),Points(Ty),PointsToStay,0,0,bStays);
   const bool bPraise=W.Contains(TEXT("I could defend it"));
   bTrue&=bPraise==bStays;
  }
  Check(bTrue,TEXT("Ward praises the week only when it would pass the assessment"));
  Check(X::WeekNote(2,5,0,14,5,0,10,TEXT("MONDAY"),0,PointsToStay,2).Contains(TEXT("somebody else on nights")),TEXT("the Monday sheet names the lost hours, and what a third would do"));
  // LOOP-GONE-LEGIBLE-20261113 (→ M7): her rule is said after the first stretch as well as after the second, by letter (the next round's
  // post), on the phone and on the Monday sheet; never after the third, never after "Not yet"; and the rule itself is as it was.
  Check(WarnLetter(0,0).IsEmpty()&&WarnLetter(1,0)==TEXT("ward-hours")&&WarnLetter(2,0)==TEXT("ward-taken")&&WarnLetter(3,0).IsEmpty()&&WarnLetter(4,0).IsEmpty()&&WarnLetter(3,3).IsEmpty()&&WarnLetter(4,3).IsEmpty(),
   TEXT("LOOP-GONE-LEGIBLE: Ward writes after the first and after the second stretch of lost time, and never once the third is in"));
  const FString Once=X::TakenWarning(TEXT("MONDAY"),1),Twice=X::TakenWarning(TEXT("MONDAY"),2);
  bool bSaid=Once.Contains(TEXT("It has happened once."))&&Once.Contains(TEXT("three times"))&&Once.Contains(TEXT("give the post to somebody else"))&&Twice.Contains(TEXT("It has happened twice."))&&Twice.Contains(TEXT("give the post to somebody else"))
   &&X::HoursSaid(1).Contains(TEXT("once"))&&X::HoursSaid(2).Contains(TEXT("twice"))&&X::HoursSaid(0).IsEmpty()&&X::HoursSaid(3).IsEmpty()&&X::WeekNote(1,3,0,20,3,0,20,TEXT("MONDAY"),1,PointsToStay,1).Contains(TEXT("If it comes to three times"));
  for(const FString& Said:{Once,Twice,X::HoursSaid(1),X::HoursSaid(2)})bSaid&=S47Script::LintText(Said).IsEmpty()&&!Said.ToLower().Contains(TEXT("taken"))&&!Said.ToLower().Contains(TEXT("abduct"))&&!Said.Contains(TEXT("47"));
  Check(bSaid&&TakenTooOften==3&&GoneDue(3,0,9,10)&&!GoneDue(2,0,9,10),TEXT("LOOP-GONE-LEGIBLE: her words say the hours, once or twice, and what three times does, never how; the rule and its count are unchanged"));
 }
 {
  // FELT-WEEK1-20261114: the still rule is in Reyes's hand before the first visit (the locker note), unfinished: it never says what
  // they are or what happens to anyone, and never tells the other two lamp rules beyond «not all of them».
  const S47PredecessorText::FDocDef* Note=S47PredecessorText::Doc(TEXT("note"));
  const FString Body=Note?FString(Note->Page):FString();
  Check(Note&&Body.Contains(TEXT("lamp OFF. don't move."))&&Body.Contains(TEXT("not all of them"))&&!Body.ToLower().Contains(TEXT("taken"))&&!Body.ToLower().Contains(TEXT("stand still"))
   &&!Body.ToLower().Contains(TEXT("tall"))&&!Body.ToLower().Contains(TEXT("pale"))&&S47Script::LintText(Body).IsEmpty()&&S47Script::LintText(Note->Summary).IsEmpty()&&FS47Predecessor::DayOneSecond(TEXT("locker")),
   TEXT("FELT-WEEK1: the locker's note tells the still rule half-finished, as Reyes's hearsay, on day one; nothing of the other two"));
 }
 FTally Owing=Good;Owing.Arrears=FS47FreeformSession::ArrearsCap;Check(Decide(Owing)!=EOutcome::Stays,TEXT("not with the sheet at its limit"));
 Check(FS47FreeformSession::ArrearsCap==80&&X::RulesSheet(FString(),FString()).Contains(TEXT("less than $80"))&&X::Letter(true,FString(),FString()).Contains(TEXT("less than $80")),TEXT("her assessment sheet (LOOP-R3A: no longer page one of the new letter) names the same limit as the code (CHAIN-5-20261109)"));
 { // LOOP-R3A-20261116: page one of the new game's letter is the way in, about 180 words at most, and sends the player to OPS (corner PC)
  TArray<FString> Words;X::Letter(false,TEXT("APRIL 25, 1986"),TEXT("MAY 28")).ParseIntoArrayWS(Words);
  const FString L=X::Letter(false,FString(),FString());
  Check(Words.Num()<=185&&L.Contains(TEXT("Start at OPS (corner PC)"))&&L.Contains(TEXT("photo lab"))&&L.Contains(TEXT("garage"))&&L.Contains(TEXT("Monday's post"))&&!L.Contains(TEXT("case board"))&&!L.Contains(TEXT("$80")),
   TEXT("the first letter: keys, lights, radio, camera, truck, start at OPS (corner PC), at most ~180 words; the assessment comes on its own sheet"));
  // WARD-LETTER-20261124 (s47.ward.LetterV2): the texts from before it are still there and hold what the code leans on: the phrase
  // MakeDoc turns into "in tomorrow's post" (s47.ward.RulesDay2), the limit on the sheet, the case board, why you got the job.
  const FString Old=X::LetterV1(false,FString(),FString()),OldRules=X::RulesSheetV1(FString(),TEXT("MAY 28")),NowRules=X::RulesSheet(FString(),TEXT("MAY 28"));
  Check(Old.Contains(TEXT("in Monday's post"))&&L.Contains(TEXT("in Monday's post"))&&Old.Contains(TEXT("Start at OPS (corner PC)"))&&X::LetterV1(true,FString(),FString()).Contains(TEXT("less than $80"))
   &&OldRules.Contains(TEXT("case board"))&&OldRules.Contains(TEXT("less than $80"))&&OldRules.Contains(TEXT("nobody else wanted it"))&&OldRules.Contains(TEXT("MAY 28"))
   &&NowRules.Contains(TEXT("case board"))&&NowRules.Contains(TEXT("nobody else wanted it"))&&NowRules.Contains(TEXT("MAY 28"))&&(L==Old||L.Contains(TEXT("\n~ P.S. "))),
   TEXT("WARD-LETTER: s47.ward.LetterV2 keeps the old letter and sheet reachable; both letters carry 'in Monday's post', both sheets the limit, the case board and why you got the job; the new letter ends on a pencilled P.S."));
 }
 FTally Knows;Knows.Known=KnownEnough;Knows.bWagon=Knows.bGap=true;Check(Decide(Knows)==EOutcome::KnowsEnough,TEXT("closed, but knowing what can be known"));
 FTally NoWagon=Knows;NoWagon.bWagon=false;NoWagon.Originals=1;Check(Decide(NoWagon)==EOutcome::ClosedOriginals,TEXT("without the wagon it is not enough; the originals remain"));
 Check(Decide(FTally())==EOutcome::ClosedNothing,TEXT("nothing done, nothing kept"));
 FTally Gone=Good;Gone.Taken=TakenTooOften;Check(Decide(Gone)==EOutcome::Gone,TEXT("taken too many times: somebody else starts the shift"));
 {
  // M7: routine alone does not keep the station. The whole month done by the card: three jobs a day, all of them clean, the array
  // at 27, every night sheet telexed, every weekly report whole, a few photographs, and no case carried through.
  FTally Routine;Routine.Filed=81;Routine.Clean=81;Routine.Dishes=27;Routine.Logs=27;Routine.Trust=4;Routine.Photos=4;Routine.Land=3;
  Check(Points(Routine)>=PointsToStay&&Decide(Routine)!=EOutcome::Stays,TEXT("the month done by the card, with no case carried through, does not keep SARO open"));
  FTally Guessed=Routine;Guessed.Guessed=2;Check(Decide(Guessed)!=EOutcome::Stays,TEXT("nor with two filings that have nothing behind them"));
  // CHAIN-2-20261109: and the case has to have something in it brought in from out on the land.
  FTally Desk=Routine;Desk.Concluded=1;Check(Decide(Desk)!=EOutcome::Stays,TEXT("CHAIN-2: with one case carried through on what the station saw from its desk, the same month does not"));
  FTally Carried=Desk;Carried.Field=1;Check(Decide(Carried)==EOutcome::Stays,TEXT("with one case carried through with something from out on the land, the same month does"));
  {const FString DeskNote=X::WeekNote(3,81,1,27,81,0,9,TEXT("MONDAY"),Points(Desk),PointsToStay,0,0,false,FString(),0,0);const FString FieldNote=X::WeekNote(3,81,1,27,81,0,9,TEXT("MONDAY"),Points(Carried),PointsToStay,0,0,true,FString(),0,1);
   Check(DeskNote.Contains(TEXT("brought in from out on the land: 0. I need one."))&&DeskNote.Contains(TEXT("What is not there yet is a case with something in it from out on the land"))&&FieldNote.Contains(TEXT("brought in from out on the land: 1. I need one."))&&X::WeekNote(1,0,0,14,0,0,20,TEXT("MONDAY"),0,PointsToStay,0).Contains(TEXT("out on the land: 0.")),
    TEXT("CHAIN-2: every Monday note has the line for a case with something from out on the land, and says when it is what is missing"));}
  const FString Note=X::WeekNote(3,81,0,27,81,0,9,TEXT("MONDAY"),Points(Routine),PointsToStay,0,0,false,FString());
  Check(!Note.Contains(TEXT("I could defend it"))&&Note.Contains(TEXT("case carried through")),TEXT("and Ward's Monday note says what is missing, not that it would pass"));
  // The third stretch of lost time: answered the morning after it is noticed; after "Not yet", only a further one does it.
  Check(!GoneDue(3,0,0,9)&&!GoneDue(3,0,9,9)&&GoneDue(3,0,9,10)&&!GoneDue(2,0,9,10)&&!GoneDue(3,3,9,10)&&GoneDue(4,3,9,10),TEXT("a third taking sends somebody else the morning after, and after a reprieve only a fourth"));
  FTally Reprieved=Good;Reprieved.Taken=TakenTooOften;Reprieved.Reprieved=TakenTooOften;
  Check(Decide(Reprieved)==EOutcome::Stays,TEXT("after \"Not yet\" with no new taking, the review goes by the work"));
  FTally Again=Reprieved;Again.Taken=TakenTooOften+1;Check(Decide(Again)==EOutcome::Gone,TEXT("and a further taking ends it"));
  Check(X::WeekNote(5,20,1,25,18,0,9,TEXT("MONDAY"),6,PointsToStay,3,0,false,FString(),3).Contains(TEXT("There will not be a second time"))&&!X::WeekNote(5,20,1,25,18,0,9,TEXT("MONDAY"),6,PointsToStay,3,0,false,FString(),3).Contains(TEXT("If it happens again")),TEXT("after the reprieve her Monday note does not promise what she has already done"));
  Check(X::WeekNote(5,20,1,25,18,0,9,TEXT("MONDAY"),6,PointsToStay,3).Contains(TEXT("I meant it"))&&!X::WeekNote(5,20,1,25,18,0,9,TEXT("MONDAY"),6,PointsToStay,3).Contains(TEXT("I did it")),TEXT("with the third noticed and no \"Not yet\" yet, she does not say she has already acted"));
  {FTally Owes=Routine;Owes.Concluded=1;const FString OwesNote=X::WeekNote(3,81,1,27,81,0,9,TEXT("MONDAY"),Points(Owes),PointsToStay,0,0,false,FString());
   Check(!OwesNote.Contains(TEXT("What is missing is a case")),TEXT("with a case carried through, her note does not say the case is missing"));}
  // Every lever she counts has her word on the Monday sheet; the carried line's limit is named from CarriedWarn.
  const FString Lev=X::Levers(false,false,0,false,1,CarriedWarn,FS47FreeformSession::ArrearsCap);
  Check(Lev.Contains(TEXT("night sheets"))&&Lev.Contains(TEXT("tape"))&&Lev.Contains(TEXT("weekly report"))&&Lev.Contains(TEXT("photographs"))&&Lev.Contains(TEXT("nothing behind it"))&&Lev.Contains(FString::Printf(TEXT("Past $%d"),FS47FreeformSession::ArrearsCap))
   &&!X::Levers(true,true,1,true,0,CarriedWarn-1,FS47FreeformSession::ArrearsCap).Contains(TEXT("Past $")),TEXT("her Monday sheet has a word for each lever, and names the carried line's limit from $40"));
  Check(X::Stays(TEXT("MONDAY"),20,1,25,0,false,X::Followed(true,true,true)).Contains(TEXT("wagon 23"))&&X::Followed(false,false,false).IsEmpty(),TEXT("the Stays letter says what came of what was found, and nothing when nothing was"));
 }
 {
  // M7: OPS does not give the outcome away before the letter is read.
  auto St=S47J::New();S47J::Set(St,TEXT("opens"),1);S47J::Set(St,TEXT("assess"),30);S47J::Set(St,TEXT("outcome"),TEXT("stays"));S47J::Set(St,TEXT("outcomeRead"),false);S47J::Set(St,TEXT("reprieve"),3);S47J::Set(St,TEXT("goneNoticed"),12);S47J::Set(St,TEXT("keptDay"),31);
  FS47Predecessor Unread(nullptr);Unread.Begin(S47J::Read(S47J::Write(St)),false,30);
  S47J::Set(St,TEXT("outcomeRead"),true);FS47Predecessor Read(nullptr);Read.Begin(S47J::Read(S47J::Write(St)),false,30);
  Check(Unread.StatusLine()==TEXT("UNDER REVIEW / ASSESSMENT MADE")&&!Unread.OutcomeRead()&&Read.StatusLine()==TEXT("KEPT OPEN")&&Read.KeptOpen(),TEXT("the status says ASSESSMENT MADE until the letter is read, and KEPT OPEN after"));
  const auto Back2=Read.Save();
  Check(S47J::Int(Back2,TEXT("reprieve"))==3&&S47J::Int(Back2,TEXT("goneNoticed"))==12&&S47J::Int(Back2,TEXT("keptDay"))==31&&S47J::Bool(Back2,TEXT("outcomeRead")),TEXT("the reprieve, a noticed taking and the day it was kept survive a Continue"));
  auto Old=S47J::New();S47J::Set(Old,TEXT("opens"),1);S47J::Set(Old,TEXT("outcome"),TEXT("closed"));S47J::Set(Old,TEXT("tray"),TArray<FString>{TEXT("assessment")});
  FS47Predecessor Older2(nullptr);Older2.Begin(S47J::Read(S47J::Write(Old)),false,31);
  Check(!Older2.OutcomeRead()&&Older2.StatusLine().Contains(TEXT("ASSESSMENT MADE")),TEXT("a save from before this, with the letter still in the tray, is not told the outcome either"));
  Check(Unread.TitleButton()==TEXT("Return to the title. This save stays"),TEXT("without a game, the title button does not claim the player is away"));
 }
 {
  // Critic round 5. "Not yet" once: a save with a reprieve in it offers no second one.
  auto Rp=S47J::New();S47J::Set(Rp,TEXT("opens"),1);S47J::Set(Rp,TEXT("assess"),44);S47J::Set(Rp,TEXT("reprieve"),3);
  FS47Predecessor Once(nullptr);Once.Begin(S47J::Read(S47J::Write(Rp)),false,31);
  FS47Predecessor NewGame(nullptr);NewGame.Begin(nullptr,false,1);
  Check(NewGame.OffersNotYet()&&!Once.OffersNotYet()&&Once.AssessmentDay()==44&&!Once.bLegacyReprieve,TEXT("\"Not yet\" is given once: after a reprieve the letter to the next operator has no second one"));
  // Saves from before M7: a "Not yet" without its reprieve keeps its nights; a KEPT OPEN read has its finale; one still in the box
  // at the road is not read.
  auto Old7=S47J::New();S47J::Set(Old7,TEXT("opens"),1);S47J::Set(Old7,TEXT("assess"),44);
  FS47Predecessor Reprieved7(nullptr);Reprieved7.Begin(S47J::Read(S47J::Write(Old7)),false,31);
  const bool bWaited=Reprieved7.bLegacyReprieve;Reprieved7.SettleLegacy(3,false,31);
  Check(bWaited&&Reprieved7.TakenAtReprieve==3&&!GoneDue(3,Reprieved7.TakenAtReprieve,31,32)&&GoneDue(4,Reprieved7.TakenAtReprieve,31,32)&&!Reprieved7.OffersNotYet(),TEXT("a \"Not yet\" from before M7 keeps its nights: only a further stretch of lost time ends it"));
  auto Kept7=S47J::New();S47J::Set(Kept7,TEXT("opens"),1);S47J::Set(Kept7,TEXT("assess"),30);S47J::Set(Kept7,TEXT("outcome"),TEXT("stays"));
  FS47Predecessor ReadKept(nullptr);ReadKept.Begin(S47J::Read(S47J::Write(Kept7)),false,33);ReadKept.SettleLegacy(0,false,33);
  FS47Predecessor Posted(nullptr);Posted.Begin(S47J::Read(S47J::Write(Kept7)),false,31);Posted.SettleLegacy(0,true,31);
  Check(ReadKept.KeptOpen()&&ReadKept.Found(TEXT("kept"))&&ReadKept.KeptDay==33&&!Posted.OutcomeRead()&&Posted.StatusLine()==TEXT("UNDER REVIEW / ASSESSMENT MADE")&&!Posted.Found(TEXT("kept")),
   TEXT("a KEPT OPEN read before M7 gets its finale, and one still in the box at the road is not read yet"));
  // The run up after KEPT OPEN is saved as where each dish goes back to, never as the zenith.
  FS47Predecessor Run(nullptr);Run.Begin(nullptr,false,30);
  FSaluteDish Dish;Dish.I=4;Dish.Az=123;Dish.El=37;Run.Salute.Add(Dish);Run.SaluteStage=1;
  double Az=0,El=0;const bool bRun=Run.SaluteTarget(4,Az,El);const double GotAz=Az,GotEl=El;const bool bOther=Run.SaluteTarget(5,Az,El);
  Run.SaluteStage=0;
  Check(bRun&&GotAz==123&&GotEl==37&&!bOther&&!Run.SaluteTarget(4,Az,El),TEXT("a save during the run up after KEPT OPEN keeps where each dish was pointed"));
  // Ward's first letter says what keeps the station open: a case carried through as well as the work.
  Check(X::RulesSheet(TEXT("MAY 1"),TEXT("MAY 28")).Contains(TEXT("case board"))&&X::RulesSheet(TEXT("MAY 1"),TEXT("MAY 28")).Contains(TEXT("MAY 28"))&&X::Letter(true,TEXT("MAY 1"),TEXT("MAY 28")).Contains(TEXT("case board")),TEXT("her first letter names the case board, not the routine alone"));
  // M7, weeks three and four (S47PredecessorLate.cpp).
  auto St=S47J::New();S47J::Set(St,TEXT("opens"),1);S47J::Set(St,TEXT("assess"),30);S47J::Set(St,TEXT("bulletin"),13);S47J::Set(St,TEXT("thermosDay"),18);S47J::Set(St,TEXT("postDay"),16);S47J::Set(St,TEXT("awayDay"),17);
  S47J::Set(St,TEXT("seen"),TArray<FString>{TEXT("trip"),TEXT("talk_attendant_thermos")});
  FS47Predecessor Late(nullptr);Late.Begin(S47J::Read(S47J::Write(St)),false,19);
  const double Minute=Late.MinuteClock();
  Check(FS47FreeformSession::NightOf(Minute)==15&&FMath::IsNearlyEqual(FMath::Fmod(Minute,86400.)/3600.,50/60.,1e-6),TEXT("the Sky Watch's printed minute is ten to one on the third night from the postmark"));
  const auto Back3=Late.Save();
  Check(S47J::Int(Back3,TEXT("bulletin"))==13&&S47J::Int(Back3,TEXT("thermosDay"))==18&&S47J::Int(Back3,TEXT("postDay"))==16&&S47J::Int(Back3,TEXT("awayDay"))==17&&Late.Known()==2,TEXT("the bulletin, the thermos, an emptied post and the trip meter survive a Continue, and the trail after wagon 23 counts in what is known"));
  FS47Predecessor None3(nullptr);None3.Begin(nullptr,false,1);
  Check(None3.MinuteClock()==0&&!None3.Save()->HasField(TEXT("bulletin")),TEXT("no printed minute before the bulletin"));
  // M7-SPREAD-20261113 (M7): a late case nobody has gone to see opens at the rack, never before its day.
  {
   constexpr int32 Post=FS47FreeformCases::PostLine,Raked=FS47FreeformCases::RakedLine;
   Check(!LateRackDue(Post,11,9,false,false)&&!LateRackDue(Post,12,12,false,false)&&LateRackDue(Post,12,10,false,false)&&LateRackDue(Post,16,15,false,false)&&!LateRackDue(Post,20,0,true,false),
    TEXT("the empty post's log prints by itself from day 12, the day after somebody went, never with nobody gone"));
   Check(!LateRackDue(Raked,17,0,true,false)&&LateRackDue(Raked,18,0,true,false)&&!LateRackDue(Raked,20,0,false,false)&&!LateRackDue(Raked,20,0,true,true)&&!LateRackDue(FS47FreeformCases::MinuteLine,25,3,true,false),
    TEXT("the raked ground's log from day 18, only after the military came and their ground was not read; the printed minute keeps its chart"));
   Check(BulletinBy>=LateCaseDay&&BulletinBy+2==17&&PostOpenBy==12&&RakedOpenBy==18,TEXT("the bulletin by day 15, its minute by the night of day 17 (LOOP-R11A)"));
   // LOOP-R11A-20261117 (the month's critic: day 15 and 22 crowded, 27 to 29 empty): from day 15 to 30, for any seed, never more than
   // two days in a row with nothing of the month's own: Ward's Monday sheet, a big night and its three days after, the printed minute,
   // her office's note of the big night, the inspector, the last week's and the last three days' word, the assessment.
   {
    constexpr int32 OpensDay1=1; // a new game's trail opens on day 1 (Begin)
    int32 Bad=0,Worst=0;
    for(int32 Seed=1;Seed<=500;++Seed)
    {
     TArray<int32> Days={BulletinBy+2,OpensDay1+InspectorAfter,FirstAssess-7,FirstAssess-3,FirstAssess};
     for(int32 D=15;D<=30;++D)if(D%7==1)Days.Add(D);
     const FS47Happenings::FBigPlan A=FS47Happenings::BigPlanFor(Seed);
     FS47Happenings::FBigPlan B=FS47Happenings::BigPlanAt(Seed,1,{A.Variant});B.Night=FS47Happenings::BigRoundNight(B.Night,1,A.Night);
     FS47Happenings::FBigPlan C=FS47Happenings::BigPlanAt(Seed,2,{A.Variant,B.Variant});C.Night=FS47Happenings::BigRoundNight(C.Night,2,B.Night);
     FS47Happenings::FBigPlan Dd=FS47Happenings::BigPlanAt(Seed,3,{A.Variant,B.Variant,C.Variant});Dd.Night=FS47Happenings::BigRoundNight(Dd.Night,3,C.Night);
     for(const int32 N:{B.Night,C.Night,Dd.Night})for(int32 K=0;K<=FS47Happenings::BigDaysAfter;++K)Days.Add(N+K);
     Days.Add(FMath::Max(C.Night+1,FS47SaroKnows::AheadAgainAfter+1));
     if(!FS47SaroKnows::SpreadOk(Days,15,30)){++Bad;Worst=Seed;}
    }
    Check(Bad==0&&InspectorAfter+OpensDay1==25,*FString::Printf(TEXT("LOOP-R11A: from day 15 to 30 never more than two quiet days in a row (500 seeds, %d over, the last seed %d); the inspector on day 25"),Bad,Worst));
   }
  }
  // The trail after wagon 23: the trip meter, the attendant's thermos once it has been read, and the letter that answers it.
  const X::FPerson* Att=X::Person(TEXT("attendant"));
  const X::FTopic* Thermos=Att?Att->Topics.FindByPredicate([](const X::FTopic& Q){return FString(Q.Id)==TEXT("thermos");}):nullptr;
  Check(X::Doc(TEXT("trip"))&&X::Doc(TEXT("ortiz_reply"))&&X::Doc(TEXT("skywatch"))&&Thermos&&Thermos->Needs&&FString(Thermos->Needs)==TEXT("trip")&&!None3.Meets(Thermos->Needs),TEXT("wagon 23's trip meter leads to the attendant's thermos, and its letter and the Sky Watch's bulletin have their papers"));
  Check(X::Followed(false,false,false,true).Contains(TEXT("thermos"))&&!X::Followed(true,true,true,false).Contains(TEXT("thermos")),TEXT("the Stays letter says the thermos went home only when it did"));
  // Dale, weeks two to four: a line for each thing that has really gone on, after the first week's.
  int32 Late2=0;for(const X::FBark& B:X::Barks())Late2+=B.FromDay>=5?1:0;
  bool bLateNeeds=true;for(const TCHAR* Id:{TEXT("skywatch"),TEXT("van"),TEXT("copter"),TEXT("away"),TEXT("filed"),TEXT("minute"),TEXT("post"),TEXT("raked"),TEXT("halfway"),TEXT("trip"),TEXT("thermos"),TEXT("inspector"),TEXT("week4"),TEXT("wiped")})
  {const X::FBark* B=X::Barks().FindByPredicate([Id](const X::FBark& Q){return FCString::Strcmp(Q.Id,Id)==0;});bLateNeeds&=B&&B->Needs&&!None3.Meets(B->Needs);}
  Check(Late2>=14&&bLateNeeds,TEXT("Dale has fourteen lines for weeks two to four, and each waits for what it answers"));
 }
 for(int32 I=0;I<6;++I)Check(OutcomeOf(NameOf(EOutcome(I)))==EOutcome(I),TEXT("the outcome's name comes back as itself"));
 // Saves.
 FS47Predecessor Fresh(nullptr);Fresh.Begin(nullptr,false,1);
 Check(Fresh.AssessmentDay()==FirstAssess&&Fresh.Result()==EOutcome::None&&!Fresh.HasLeft(),TEXT("a new game is assessed on day 30"));
 FS47Predecessor Older(nullptr);Older.Begin(nullptr,true,1);
 Check(Older.AssessmentDay()==3+FirstAssess,TEXT("a save from day 1 of the old calendar: nothing before the 14th has gone by"));
 FS47Predecessor Later(nullptr);Later.Begin(nullptr,true,12);
 Check(Later.AssessmentDay()==12+FirstAssess,TEXT("a save under way gets its thirty days from now"));
 Check(S47J::Bool(Later.Save(),TEXT("older"))&&S47J::Int(Later.Save(),TEXT("weekNoted"))==1,TEXT("and no back pay of Monday sheets"));
 auto O=S47J::New();S47J::Set(O,TEXT("opens"),1);S47J::Set(O,TEXT("assess"),30);S47J::Set(O,TEXT("seen"),TArray<FString>{TEXT("locker"),TEXT("wagon"),TEXT("gap"),TEXT("tag_mine")});S47J::Set(O,TEXT("outcome"),TEXT("closed-originals"));S47J::Set(O,TEXT("left"),true);S47J::Set(O,TEXT("leftDay"),9);S47J::Set(O,TEXT("radioOff"),8);
 FS47Predecessor Back(nullptr);Back.Begin(S47J::Read(S47J::Write(O)),true,20);
 Check(Back.Known()==4&&Back.Found(TEXT("tag_mine"))&&Back.Result()==EOutcome::ClosedOriginals&&Back.HasLeft(),TEXT("what was found, the outcome and leaving survive a Continue"));
 const auto Again=Back.Save();Check(S47J::Bool(Again,TEXT("left"))&&S47J::Str(Again,TEXT("outcome"))==TEXT("closed-originals"),TEXT("and are written again"));
 Check(Back.ClosingDay()==30+NoticeDays&&!Back.StationClosed(),TEXT("an older closing outcome gets its week's notice, not a date that has gone by"));
 S47J::Set(O,TEXT("closeDay"),37);S47J::Set(O,TEXT("closed"),true);
 FS47Predecessor Shut(nullptr);Shut.Begin(S47J::Read(S47J::Write(O)),true,40);
 Check(Shut.StationClosed()&&Shut.ClosingDay()==37&&S47J::Bool(Shut.Save(),TEXT("closed")),TEXT("a closed station stays closed after a Continue"));

 // Dr. Ward takes calls from 08:00 until 21:00 and never at night (WARD-PHONE-20261108); the clock runs on past midnight.
 const auto Stamp=[](int32 Day,double Hour){return double(Day)*86400.+Hour*3600.;};
 Check(WardHours(Stamp(0,8))&&WardHours(Stamp(3,12))&&WardHours(Stamp(3,20.99))&&!WardHours(Stamp(3,21))&&!WardHours(Stamp(3,23.5))&&!WardHours(Stamp(4,0))&&!WardHours(Stamp(4,7.99))&&WardHours(Stamp(4,8)),TEXT("Dr. Ward is on the phone from 08:00 to 21:00 and not at night, on any day"));
 Check(Shut.WardAvailable(),TEXT("without a game running the office is not claimed to be shut"));
 // LOOP-R11A-20261117: the assessment is decided in her hours on its day or after, never at night; her call before her letter
 {
  bool bHours=!AssessDue(29,FirstAssess,Stamp(29,12))&&!AssessDue(30,FirstAssess,Stamp(30,7.99))&&AssessDue(30,FirstAssess,Stamp(30,8))&&!AssessDue(31,FirstAssess,Stamp(31,22));
  for(int32 Day=25;Day<=35;++Day)for(int32 Q=0;Q<96;++Q){const double Clock=Stamp(Day,Q*.25);if(AssessDue(Day,FirstAssess,Clock)){const double H=Q*.25;bHours&=H>=8&&H<21&&Day>=FirstAssess;}}
  const TArray<FString> Told=AssessSteps(false),Muted=AssessSteps(true);
  bHours&=Told.Num()==2&&Told[0]==TEXT("call")&&Told[1]==TEXT("letter")&&Muted.Num()==1&&Muted[0]==TEXT("letter")&&FirstAssess==30;
  bHours&=AssessCall(true).Contains(TEXT("in the mail"))&&AssessCall(false).Contains(TEXT("tray"))&&!AssessCall(true).Contains(TEXT("47"));
  // only in the building, not driving, not over another ring; otherwise the word that a message waits, never the call
  bHours&=AssessRings(true,false,false)&&!AssessRings(false,false,false)&&!AssessRings(true,true,false)&&!AssessRings(true,false,true);
  // TOMTEST-20261125: the phone heard within its earshot only (500 m off at the farm: not), a little more to stay heard; 0 as before
  bHours&=InEarshot(12,40,false)&&InEarshot(40,40,false)&&!InEarshot(43,40,false)&&InEarshot(43,40,true)&&!InEarshot(500,40,true)&&InEarshot(500,0,false);
  bHours&=AssessNotice(true,true)==AssessCall(true)&&AssessNotice(false,true)==AwayNotice()&&AssessNotice(false,false)==AwayNotice()&&!FString(AwayNotice()).Contains(TEXT("phone"));
  Check(bHours,TEXT("LOOP-R11A: the assessment is decided on day 30 or after, from 08:00 to 21:00 only, and she rings before the letter, at the station only (else a waiting message)"));
 }
 // LOOP-R11A-20261117: Reyes had the nights until the night of the 13th, as everything else says; nothing says "until April 14"
 {
  bool bDate=X::WhatYouKnow().Contains(TEXT("until the night of April 13"))&&!X::WhatYouKnow().Contains(TEXT("April 14"));
  for(const FString& T:AllText())bDate&=!T.Contains(TEXT("until April 14"));
  Check(bDate,TEXT("LOOP-R11A: the end page and every paper of hers say the nights ended the night of April 13"));
 }
 // LOOP-R12A-20261117 (Tom, 17 November): ROUTING 7's telex after the letter, plain, by outcome and by the check; the credits and
 // Continue; INVASION once the letter is read.
 {
  const FString On=TEXT("Friday, May 30"),ShutOn=TEXT("Friday, June 6");
  bool bText=true;FString Why;
  for(const EOutcome Oc:{EOutcome::Stays,EOutcome::KnowsEnough,EOutcome::ClosedOriginals,EOutcome::ClosedNothing})for(const int32 Ch:{0,1,2,3})
  {
   const FString T=RoutingText(Oc,Ch,On,ShutOn);
   bool bOk=T.Contains(TEXT("FM   MERIDIAN / ROUTING 7"))&&T.Contains(TEXT("ABOVE THE DISTRICT OFFICE"))&&T.Contains(TEXT("MATCHES NO KNOWN SOURCE"))&&T.Contains(TEXT("APRIL 1 TO 13 WERE COLLECTED IN FULL"))
    &&T.Contains(TEXT("FRIDAY, MAY 30"))&&!T.Contains(TEXT("REYES"))&&T.EndsWith(TEXT("NNNN"));
   bOk&=Oc==EOutcome::Stays?T.Contains(TEXT("SERVICES CONTINUE"))&&!T.Contains(TEXT("SCHEDULE B")):T.Contains(TEXT("SCHEDULE B"))&&T.Contains(TEXT("FRIDAY, JUNE 6"))&&!T.Contains(TEXT("SERVICES CONTINUE"));
   bOk&=Ch==0?!T.Contains(TEXT("NO. 0002")):Ch==2?T.Contains(TEXT("HAS NOT BEEN PRESENTED")):Ch==1?T.Contains(TEXT("HAS BEEN CASHED. YOU ARE ON THE SCHEDULE")):T.Contains(TEXT("WAS PRESENTED. YOU ARE ON THE SCHEDULE"));
   bOk&=S47Script::LintText(T).IsEmpty();
   for(const TCHAR* W:{TEXT("alien"),TEXT("ufo"),TEXT("saucer"),TEXT("47"),TEXT("taken")})bOk&=!T.Contains(W);
   if(!bOk){bText=false;Why=FString(NameOf(Oc))+TEXT(" ")+FString::FromInt(Ch);}
  }
  Check(bText,*(TEXT("LOOP-R12A: ROUTING 7's telex says plainly who collects what and where April went, by outcome and by the check, lint-clean ")+Why));
  bool bWhen=RoutingDue(EOutcome::Stays,true,30,false,31,8)&&!RoutingDue(EOutcome::Stays,true,30,false,30,12)&&!RoutingDue(EOutcome::Stays,true,30,false,31,7.5)&&!RoutingDue(EOutcome::Stays,false,30,false,31,9)
   &&!RoutingDue(EOutcome::Stays,true,30,true,31,9)&&!RoutingDue(EOutcome::Gone,true,30,false,31,9)&&!RoutingDue(EOutcome::None,true,30,false,31,9)&&RoutingDue(EOutcome::ClosedNothing,true,30,false,33,15)&&!RoutingDue(EOutcome::Stays,true,0,false,31,9);
  Check(bWhen,TEXT("LOOP-R12A: the telex comes the morning after the letter is read (from 08:00), once, never unread, never after Gone"));
  // N-75 (s47.ward.YouOnFile): the operator on file. Pure texts, three variants, lint-clean, never 47; the telex with stage 0 is today's, point 7 only from stage 1
  {
   const FString L1=YouParagraph(3,2),L2=YouParagraph(5,3),L3=YouParagraph(47,0),L4=YouParagraph(47,3);
   bool bYou=YouParagraph(0,3).IsEmpty()&&YouParagraph(0,0).IsEmpty()&&L1.Contains(TEXT("put a light on the land on 3 nights"))&&YouParagraph(3,1)==L1&&L3.Contains(TEXT("on 48 nights"))
    &&L2.Contains(TEXT("as a sighting on 5 nights"))&&L2.Contains(TEXT("I am not counting it"))&&L4.Contains(TEXT("on 48 nights"));
   for(const FString& T:{L1,L2,L3,L4})
   {
    bYou&=S47Script::LintText(T).IsEmpty()&&!T.Contains(TEXT("47"));
    for(const TCHAR* W:{TEXT("alien"),TEXT("ufo"),TEXT("saucer"),TEXT("abduct"),TEXT("grey"),TEXT("jeep"),TEXT("dale"),TEXT("colour"),TEXT("silhouette"),TEXT("cable"),TEXT("thermos")})bYou&=!T.ToLower().Contains(W);
   }
   Check(bYou,TEXT("N-75: Ward's paragraph on the night sheets with a light: none without sheets, two variants by the file's stage, 47 written 48, lint-clean"));
   bool bTel=true;
   for(const EOutcome Oc:{EOutcome::Stays,EOutcome::KnowsEnough,EOutcome::ClosedOriginals,EOutcome::ClosedNothing})for(const bool bShut:{false,true})for(const int32 Ch:{0,1,2,3})
   {
    const FString Old=RoutingText(Oc,Ch,On,ShutOn,bShut),Zero=RoutingText(Oc,Ch,On,ShutOn,bShut,0);
    bTel&=Old==Zero&&!Old.Contains(TEXT("\n7. "))&&!Old.Contains(TEXT("\n6. "))==(Ch==0)&&Old.Contains(TEXT("\n6. "))==(Ch!=0);
    for(const int32 St:{1,2,3})
    {
     const FString T=RoutingText(Oc,Ch,On,ShutOn,bShut,St);
     const FString Seven=RoutingYou(St,Oc,Ch==0?6:7);
     bTel&=T==Old.Left(Old.Len()-5)+Seven+TEXT("\nNNNN")&&T.Contains(Seven)&&T.EndsWith(TEXT("\nNNNN"))&&S47Script::LintText(T).IsEmpty()&&!T.Contains(TEXT("47"))&&!Seven.Contains(TEXT("47"));
     bTel&=St<3?Seven.Contains(TEXT("INCOMPLETE. IT IS KEPT OPEN")):Seven.Contains(TEXT("ON FILE HERE AS A SOURCE. COPY 2 OF THE FILE CAME WITH THE NIGHT FILES"))&&(Oc==EOutcome::Stays?Seven.Contains(TEXT("COLLECTED AS BEFORE"))&&!Seven.Contains(TEXT("NOT BOXED")):Seven.Contains(TEXT("WHAT IS NOT BOXED IS COLLECTED ALSO")));
    }
   }
   Check(bTel,TEXT("N-75: ROUTING 7's point 7 by stage (INCOMPLETE under HABITS, on file at HABITS, as before or boxed by outcome), stage 0 is today's telex letter for letter"));
   {
    IConsoleVariable* Cv=CVarS47WardYouOnFile.AsVariable();const int32 Was=Cv->GetInt();
    Cv->Set(0,ECVF_SetByCode);const bool bOff=YouLetter(3).IsEmpty()&&YouStageInt()==0;
    Cv->Set(1,ECVF_SetByCode);const bool bOn=!YouLetter(3).IsEmpty();
    Cv->Set(Was,ECVF_SetByCode);
    Check(bOff&&bOn,TEXT("N-75: with s47.ward.YouOnFile 0 the letter has no paragraph and the stage is 0; with 1 it has"));
   }
   Check(RoutingYou(0,EOutcome::Stays,7).IsEmpty(),TEXT("N-75: no file, no point 7"));
  }
  // The flow, step by step through the rules Step goes by: the letter read on day 30 at 10:00; the telex the next morning; the credits
  // only after it, at the station by day with nothing on; once; then the Continue page; a Continue keeps every bit of it.
  {
   bool bFlow=true;FString Where;
   for(const EOutcome Oc:{EOutcome::Stays,EOutcome::ClosedOriginals})
   {
    const auto Calm=[](bool bRing,bool bThreat,bool bModal){return CreditsCalm(bModal,false,false,false,false,bRing,bThreat,false,false);};
    bool bRouted=false,bSeen=false;int32 Rolled=0,RouteDay=0;
    for(int32 Day=30;Day<=33;++Day)for(int32 Q=0;Q<48;++Q)
    {
     const double Hour=Q*.5;
     if(Day==30&&Hour<10)continue; // read at 10:00 on day 30
     if(RoutingDue(Oc,true,30,bRouted,Day,Hour)){bRouted=true;RouteDay=Day;bFlow&=Day==31&&Hour==8;}
     // At the station all day, but on day 31 a phone rings till noon and something visits at 15:00
     const bool bRing=Day==31&&Hour<12,bThreat=Day==31&&Hour==15;
     if(CreditsDue(Oc,true,bSeen,false,bRouted,true,Hour,Calm(bRing,bThreat,false)))
     {
      ++Rolled;bSeen=true;
      bFlow&=bRouted&&Day==31&&Hour==12; // not before the telex, not over the ringing
     }
    }
    bFlow&=Rolled==1&&RouteDay==31;
    // Never before the telex, never over a threat, a ring, a page, by night or away
    bFlow&=!CreditsDue(Oc,true,false,false,false,true,12,true)&&!CreditsDue(Oc,true,false,false,true,true,12,Calm(false,true,false))&&!CreditsDue(Oc,true,false,false,true,true,12,Calm(true,false,false))
     &&!CreditsDue(Oc,true,false,false,true,true,12,Calm(false,false,true))&&!CreditsDue(Oc,true,false,false,true,true,22,true)&&!CreditsDue(Oc,true,false,false,true,false,12,true)&&!CreditsDue(Oc,true,false,true,true,true,12,true);
    if(!bFlow&&Where.IsEmpty())Where=NameOf(Oc);
   }
   bFlow&=!CreditsDue(EOutcome::Gone,true,false,false,true,true,12,true)&&!CreditsDue(EOutcome::None,true,false,false,true,true,12,true)&&!CreditsCalm(false,false,false,false,false,false,false,false,true);
   // The page after: Stays goes on; a closing one keeps its notice (future), or says it closed (past); the telex likewise
   bFlow&=AfterCreditsText(EOutcome::Stays,ShutOn).Contains(TEXT("still yours"))&&AfterCreditsText(EOutcome::ClosedNothing,ShutOn).Contains(TEXT("SARO closes on Friday, June 6"))
    &&AfterCreditsText(EOutcome::ClosedNothing,ShutOn,true).Contains(TEXT("SARO closed on Friday, June 6"))&&!AfterCreditsText(EOutcome::ClosedNothing,ShutOn,true).Contains(TEXT("Until then"))
    &&RoutingText(EOutcome::KnowsEnough,0,On,ShutOn,true).Contains(TEXT("THE STATION CLOSED ON FRIDAY, JUNE 6"))&&!RoutingText(EOutcome::KnowsEnough,0,On,ShutOn,true).Contains(TEXT("CLOSES ON"))
    &&!RoutingText(EOutcome::KnowsEnough,0,On,ShutOn,true).Contains(TEXT("LAST DAY"))&&RoutingText(EOutcome::Stays,1,On,ShutOn).Contains(TEXT("HAS BEEN CASHED"))&&!RoutingText(EOutcome::Stays,1,On,ShutOn).Contains(TEXT("WAS PRESENTED"));
   // A Continue after it all: the outcome, the reading, the telex and the credits stand; nothing is reset or due again
   auto J=S47J::New();S47J::Set(J,TEXT("opens"),1);S47J::Set(J,TEXT("assess"),30);S47J::Set(J,TEXT("outcome"),FString(NameOf(EOutcome::ClosedOriginals)));S47J::Set(J,TEXT("outcomeRead"),true);
   S47J::Set(J,TEXT("readDay"),30);S47J::Set(J,TEXT("closeDay"),37);S47J::Set(J,TEXT("seen"),TArray<FString>{TEXT("routing7"),TEXT("end-credits")});
   FS47Predecessor After(nullptr);After.Begin(S47J::Read(S47J::Write(J)),false,32);
   const EOutcome Kept=After.Result();
   bFlow&=Kept==EOutcome::ClosedOriginals&&After.OutcomeRead()&&After.ClosingDay()==37&&After.ReadDay==30&&After.Found(TEXT("routing7"))&&After.Found(TEXT("end-credits"))
    &&!RoutingDue(After.Result(),After.OutcomeRead(),After.ReadDay,After.Found(TEXT("routing7")),33,9)&&!CreditsDue(After.Result(),After.OutcomeRead(),After.Found(TEXT("end-credits")),false,true,true,12,true);
   After.Stop();
   Check(bFlow,*(TEXT("LOOP-R12A: letter read, ROUTING 7 the next morning, the credits once after it at a calm daytime moment at the station, then Continue; past tense once closed; a Continue keeps it all ")+Where));
  }
  {
   // LOOP-R13B-20261117: the credits wait for ROUTING 7's telex to be torn off (read), not only queued; a pause over the roll does not
   // count it seen (it rolls again, then Continue), and the score stays paused under the pause menu.
   FS47FreeformSession X(nullptr);X.Begin(nullptr);
   const bool bQueued=X.QueueTelex(RoutingDoc(),TEXT("Telex: MERIDIAN / ROUTING 7"),TEXT("MERIDIAN / ROUTING 7"),TEXT("PAGE"));
   const bool bWaits=bQueued&&X.OnTelex(RoutingDoc())&&!RoutingRead(true,X.OnTelex(RoutingDoc()))
    &&!CreditsDue(EOutcome::Stays,true,false,false,RoutingRead(true,X.OnTelex(RoutingDoc())),true,12,true);
   X.Stop();
   const bool bRead=RoutingRead(true,false)&&!RoutingRead(false,false)&&!RoutingRead(true,true,30,31)&&RoutingRead(true,true,30,32)&&!RoutingRead(true,true,0,40)&&!RoutingRead(false,true,30,40)&&CreditsDue(EOutcome::Stays,true,false,false,RoutingRead(true,false),true,12,true);
   const bool bPause=!CreditsClosedSeen(false,true)&&CreditsClosedSeen(true,true)&&CreditsClosedSeen(false,false)&&CreditsClosedSeen(true,false)&&!CreditsScoreResumes(true)&&CreditsScoreResumes(false);
   // The sequence: roll (score paused by it) -> pause menu -> the roll closes under it (score kept) -> menu closes -> Step resumes it
   bool bFlag=true,bScore=true;const bool bMenu1=true;
   if(CreditsScoreResumes(bMenu1)){bScore=false;bFlag=false;}
   const bool bHeldUnderMenu=bScore&&bFlag&&!CreditsScoreDue(bFlag,false,bMenu1)&&!CreditsScoreDue(bFlag,true,false);
   if(CreditsScoreDue(bFlag,false,false)){bScore=false;bFlag=false;}
   const bool bSeq=bHeldUnderMenu&&!bScore&&!bFlag&&!CreditsScoreDue(false,false,false);
   Check(bWaits&&bRead&&bPause&&bSeq,TEXT("LOOP-R13B: the credits wait until ROUTING 7's telex is torn off (or two days after the letter); a pause over the roll rolls it again; the score stays paused under the menu and comes back after it"));
  }
  // Saved: the day it was read, and what has come of it; INVASION's unlock only once the letter is read
  const auto Make=[](bool bRead,bool bDay){auto J=S47J::New();S47J::Set(J,TEXT("opens"),1);S47J::Set(J,TEXT("assess"),30);S47J::Set(J,TEXT("outcome"),FString(NameOf(EOutcome::Stays)));S47J::Set(J,TEXT("outcomeRead"),bRead);if(bDay)S47J::Set(J,TEXT("readDay"),31);return J;};
  FS47Predecessor Unread(nullptr);Unread.Begin(S47J::Read(S47J::Write(Make(false,false))),false,31);
  FS47Predecessor ReadNow(nullptr);ReadNow.Begin(S47J::Read(S47J::Write(Make(true,true))),false,32);
  FS47Predecessor ReadOld(nullptr);ReadOld.Begin(S47J::Read(S47J::Write(Make(true,false))),false,32);
  const bool bSave=Unread.ReadDay==0&&!Unread.Save()->HasField(TEXT("readDay"))&&ReadNow.ReadDay==31&&S47J::Int(ReadNow.Save(),TEXT("readDay"))==31&&ReadOld.ReadDay==30;
  const bool bUnlock=!S47Unlocks::AssessUnlockDue(Unread.OutcomeRead(),false,false)&&S47Unlocks::AssessUnlockDue(ReadNow.OutcomeRead(),false,false)&&S47Unlocks::AssessUnlockDue(ReadOld.OutcomeRead(),false,false);
  Check(bSave&&bUnlock,TEXT("LOOP-R12A: the day the letter was read survives a Continue (an older save: its assessment day); INVASION unlocks only once it is read"));
  // TOM-1127-23: the day the credits were seen survives a Continue; an older save has none (StepAfterAssess counts its load day)
  auto WithCredits=Make(true,true);S47J::Set(WithCredits,TEXT("creditsDay"),31);
  FS47Predecessor Rolled(nullptr);Rolled.Begin(S47J::Read(S47J::Write(WithCredits)),false,32);
  Check(Rolled.CreditsDay==31&&S47J::Int(Rolled.Save(),TEXT("creditsDay"))==31&&ReadNow.CreditsDay==0&&!ReadNow.Save()->HasField(TEXT("creditsDay")),
   TEXT("TOM-1127-23: the day the end credits were seen survives a Continue (ROUTING 7's point 4 the morning after); an older save loads without it"));
  Rolled.Stop();Unread.Stop();ReadNow.Stop();ReadOld.Stop();
 }
 // LOOP-R10A (9): a desk-stayer on the big night (its seeded hour, FS47Happenings::BigPlanFor) hears his empty channel once, at the
 // hour his bench goes empty (0.75 h before), stepped a minute at a time as StepDale asks; away from the desk, not at all.
 {
  int32 Games=0,Right=0;double Worst=0;FString First;
  for(int32 Seed=1;Seed<=50;++Seed)
  {
   const FS47Happenings::FBigPlan P=FS47Happenings::BigPlanFor(Seed);
   int32 Heard=0,HissNight=0,Away=0;double At=-1;
   for(double H=19.;H<29.5;H+=1./60.)
   {
    if(BigHissDue(H,P.Hour,true,HissNight,P.Night)){++Heard;HissNight=P.Night;if(At<0)At=H;}
    Away+=BigHissDue(H,P.Hour,false,0,P.Night)?1:0;
   }
   const double Before=P.Hour-At;Worst=FMath::Max(Worst,FMath::Abs(Before-FS47Happenings::BigDaleLead));
   if(First.IsEmpty())First=FString::Printf(TEXT("big night %d at %.2f h, the hiss at %.2f h (%.2f h before)"),P.Night,P.Hour,At,Before);
   ++Games;Right+=Heard==1&&Away==0&&FMath::Abs(Before-FS47Happenings::BigDaleLead)<1.5/60.?1:0;
  }
  const FString Why=FString::Printf(TEXT("LOOP-R10A: on the big night his empty channel at the desk once, %d of %d games at -0.75 h (worst %.1f min off; %s); away from the desk not at all"),Right,Games,Worst*60.,*First);
  Check(Right==Games,*Why);
 }
 OK&=Room6SelfTest(Lines); // ROOM6-FREEFORM-20261122 (A9): room 6 at the Sierra (S47PredecessorRoom6.cpp)
 return OK;
}

// LOOP-R4A-20261117: her standing, the week's order and its save, the middle of the month's day
bool FS47Predecessor::HorizonSelfTest(TArray<FString>& Lines)
{
 bool bAll=true;
 const auto Check=[&](bool bOk,const TCHAR* What){bAll&=bOk;Lines.Add(FString(bOk?TEXT("PASS "):TEXT("FAIL "))+TEXT("LOOP-R4A: ")+What);};
 FTally T;T.Concluded=1;T.Field=0;T.Filed=12;T.Clean=12;T.Dishes=24;
 FTally Good=T;Good.Field=1;Good.Land=4;
 Check(StandingText(30,T)==FString::Printf(TEXT("DR. WARD / DAY 30: %d OF 6. MISSING: A CASE FROM THE LAND."),Points(T))&&StandingText(30,Good).EndsWith(TEXT("NOTHING MISSING."))&&MissingWords(FTally()).Contains(TEXT("case carried")),
  TEXT("2: Dr. Ward's standing every day: DAY 30, points of 6, and the first thing missing"));
 FTally W;W.Concluded=1;W.Field=1;W.Filed=4;W.Clean=4;W.Dishes=24; // the floor of filed work is the weakest
 FTally More=W;More.Filed=6;
 FS47Predecessor P(nullptr);P.Begin(nullptr,false,1);P.PlaceOrder(1,W,15);
 const bool bPlaced=P.WeekOrder().Kind==2&&P.WeekOrder().Base==4&&P.WeekOrder().Due==15&&P.OrderLine().StartsWith(TEXT("WEEK / DR. WARD ASKS FOR MORE OBSERVATIONS FILED BY DAY 15."));
 const bool bNotYet=!P.StepOrder(W,10);
 FS47Predecessor Q(nullptr);Q.Begin(nullptr,false,1);Q.PlaceOrder(1,W,15);const bool bLate=!Q.StepOrder(More,16)&&Q.OrdersKept()==0;
 // LOOP-R6B-20261116 (sekvenstest 5): the note says «by Monday, day 15»: brought up on the Monday itself it is met
 FS47Predecessor Mon(nullptr);Mon.Begin(nullptr,false,1);Mon.PlaceOrder(1,W,15);const bool bMonday=Mon.StepOrder(More,15)&&Mon.OrdersKept()==1;
 FS47Predecessor R(nullptr);R.Begin(S47J::Read(S47J::Write(P.Save())),false,9);
 const bool bSaved=R.WeekOrder().Kind==2&&R.WeekOrder().Base==4&&R.WeekOrder().Due==15&&!R.WeekOrder().bDone;
 const bool bPaid=R.StepOrder(More,12)&&R.OrdersKept()==1&&!R.StepOrder(More,13)&&R.OrderLine().IsEmpty();
 FS47Predecessor Back(nullptr);Back.Begin(S47J::Read(S47J::Write(R.Save())),false,12);
 FS47Predecessor Old(nullptr);Old.Begin(nullptr,false,12);const auto OldSave=Old.Save();
 Check(bPlaced&&bNotYet&&bLate&&bMonday&&bSaved&&bPaid&&Back.OrdersKept()==1&&Back.WeekOrder().bDone&&Old.WeekOrder().Kind<0&&!OldSave->HasField(TEXT("order"))&&!OldSave->HasField(TEXT("ordersKept")),
  TEXT("6: the Monday order asks for the weakest point; brought up by Monday it is met once (on the Monday too, the day after not); kept over a Continue; an older save has none"));
 FTally Met=W;Met.Trust=0;
 Check(Weakest(FTally())==0&&OrderMeasure(W,3)==-W.Arrears&&FCString::Strlen(OrderWords(5))>10&&OrderPay==20&&FS47WardReport::PointsFor(Met.Trust+2)>FS47WardReport::PointsFor(Met.Trust),
  TEXT("6: the order's measure and words for every weak point; $20, and kept orders count as trust"));
 auto Seen=S47J::New();S47J::Set(Seen,TEXT("seen"),TArray<FString>{TEXT("midterm"),TEXT("midterm-not")});
 FS47Predecessor N(nullptr);N.Begin(Seen,false,16);FS47Predecessor K(nullptr);K.Begin(nullptr,false,16);
 Check(N.LateCatalogDay()==22&&N.MidDone()&&K.LateCatalogDay()==15&&!K.MidDone(),TEXT("4: the letter at the middle of the month decides the surplus sale's day, saved with what she has seen"));
 // LOOP-R6B-20261116 (sekvenstest 8): a rest over days 14 and 15 does not lose the letter: it comes at the first open hour from day 14
 Check(!MidDue(13,false,false,false)&&MidDue(14,false,false,false)&&MidDue(15,false,false,false)&&MidDue(16,false,false,false)&&!MidDue(16,true,false,false)&&!MidDue(16,false,true,false)&&!MidDue(16,false,false,true)
  &&MidText(TEXT("June 16"),true,6,6,FString(),16).Contains(TEXT("open to you now"))&&MidText(TEXT("June 14"),true,6,6,FString(),14).Contains(TEXT("from tomorrow, day 15"))&&MidText(TEXT("June 16"),false,2,6,TEXT("x"),16).Contains(TEXT("waits until day 22")),
  TEXT("LOOP-R6B 8: resting over days 14 and 15, Dr. Ward's letter at the middle of the month comes on day 16, and says the sale's day as it is then"));
 return bAll;
}
