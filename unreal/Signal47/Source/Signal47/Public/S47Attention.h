#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Rumble.h"
class US47Main;

// N1110 (N1110-1 and N1110-2, Tom 10 November: "søker man litt for mye et punkt på himmelen eller plager noen Aliens for mye får man
// besøk på saro av noen som vil bortføre spiller, Aliens kan sabotere utstyr"). A hidden number for how much the player has been
// bothering them, 0 to 100. Freeform only, never shown as a number; the rule is told by the world (Dale's walkie, the field records).
//
// What raises it (all from public state that is already there; nothing new to do):
//   staring       the view held on a light out there (FS47Omen's sources) for more than a few seconds; faster through the raised
//                 field camera
//   the lamp      the flashlight on one of them, near (a body's source)
//   chasing       closing on one of them on foot
//   going back    walking into fresh marks again the same night (a residual source: the first time is the job, again is not)
//   photographs   a new claim of something strange (FS47FreeformDirector::PhotoClaims), more for a frame that fills the print
//   the array     an anomalous card recorded, more when the same source was recorded in the last three days, and a little for
//                 each second the array integrates on an anomaly
// It falls by itself, FallPerDay a day of the game's clock (a rest falls it as much as the hours it skips).
//
// What it does, each at most once a night, in the hours of its tier (S47NightTiers):
//   TellAt      (N1110 pace) from 12, once a night in the warning hours: the ambience dips for a second (attention_tell), nothing else
//   HintDay     (N1110 pace) on day 3, Dale's word on the stare (attention_hint_dale) is said if the first warning has not brought it
//   WarnAt      a warning (event scripts attention_warn_*: the TV in snow, two rings and nobody, the dog stopping, lights over
//               the station, a thought), the first with Dale's word (attention_hint_dale): don't stare at them too long
//   SabotageAt  one piece of equipment, never two at once, from day 2, 23:30 to 05:00 (the evenings stay deniable): a relay fault on the array, the mains
//               (the sky cut, which the standby generator rides), the flashlight's cell, the truck that wants the key. Each has
//               its existing repair, and a trace (attention_sab_*: frost on the cabinet logged by the printer, a scorched smell,
//               warm cells). The first sabotage brings Dale's second word (attention_hint_visit): lights on and stay inside.
//   VisitAt     a visit at SARO, from day 2, at most one in two nights, only in the full tier (after two; a visit script with
//               gates.early is the authored escalation). It comes as the mains sag (attention_visit), and when they are out
//               it looks: inside with power (mains or the generator) it holds and goes (attention_visit_held); inside in the
//               dark the light comes for the player as being taken always does (FS47Taken::Begin: steps on the roof, then
//               the light through the windows, out of which the player can keep); in the yard the light stands over them
//               first (FS47Taken::BeginOver). Elsewhere it finds nobody. Afterwards the number falls to AfterVisit.
// POWER-CHOICE-20261112 (Tom 12 November: "nødaggregatet brukes når noe har skjedd med trafoen ... spilleren velger mellom å reparere
// trafoen om natta med risiko, eller kjøre aggregatet"). The mains sabotage is the one on the transformer: when the mains it took come
// back the feeder locks out (FS47FreeformSession::StepSky, FIX10-10), and while that fault stands it is still this sabotage (FeederFault;
// "sab" stays "mains" in the save). Then the night's choice is made of what is already there:
//   at the feeder  the lights site's marks are put at the remote feeder (FS47FarmSite::Arm at the place "feeder", once a night, never over
//                  marks standing elsewhere): pressed ground, haze, a sound, the arrival record, and by the hour (S47NightTiers, the
//                  rhythm) a figure far off past them, or the site's visit after two. The first time the player is on foot at the panel
//                  the night goes still and the feeder's own trace is kept (attention_sab_feeder): not a normal trip.
//   the generator  loud: while it runs in the warning hours it adds GenPerSec, heard out there as a long look is, and says so once a
//                  night at SARO. Until the county crew comes (SkyFaultMinutes) that nears a visit from the sabotage's level, not past it.
//   neither        the county crew restores the feeder as before.
// ATTENTION-KINDS-20261114 (TODO FIELD-SOURCES «Senere: oppmerksomhet per fenomen med skumlere besøk ved provokasjon»; Tom 14 November:
// «Andre aliens kan komme med skumlere hensikt ved gjentatte provokasjoner mot dem»). Beside the one number, a small one for each kind
// the game already tells apart (S47Dossier's kinds, S47AlienKinds' tempers): the small ones, the low one, the tall one, and the lights
// (the far two and every light out there no body is known for). The same deeds raise it when they are aimed at that kind, by the same
// points (the one number rises as before): the stare and the lamp on a body of it (FS47Omen's ids, S47Dossier::KindOfOmen), closing on
// it, going back into its marks (the site's visitor, FS47FarmSite::VisitKind; a landing ring is the lights'), a new photograph of it
// (S47Dossier::ClaimKind), an anomalous card (the take carries the night's lean, S47AlienKinds::NightLean) and the same card again. A deed
// with no known kind (the generator, an instrument card) raises only the one number. Each falls as the one does; none above it.
//   the visit   who comes is the one most bothered (LeadOf; below LeadMin, nobody in particular: as before). The small ones come curious,
//               as before. The low one or the tall one, at ProvokedAt or more, comes meaning harm (VisitorFor): its own signs first
//               (attention_visit_low / _tall: the steps on the roof, something at the window, ScaryCutAt seconds before the mains go),
//               then the existing way, the taker its own (FS47Taken: ES47Taker::Crab, ES47Taker::Tall). Never over the night's one
//               danger (FS47FreeformDirector::DangerTonight, BigThingToday; FS47Taken's own rhythm gate stays): then the small ones come
//               instead, who come besides it. The tall one waits for three in the morning (its hour, S47AlienKinds). The way out is
//               the same: inside with power it holds and goes.
//   sabotage    follows the one most bothered (PickSabFor): the small ones tamper with the lamp or the truck, the tall one takes the
//               mains; otherwise the draw. Never the kind before, never what cannot be done.
// FELT-0212 (Tom 2 Dec: «mye skjer, men merkes ikke»; audit 2: attention never shown, and punished somewhere else later). s47.attention.Felt
// (1): where it is earned it is felt, and where it costs it is named.
//   on site      what the player earns by their own deeds out there (the stare, the lamp, closing in, going back, a photograph) is counted
//                for the place they are at (the nearest place on the list, else "out there"). At FeltAt1, FeltAt2 and FeltAt3 of it, once
//                each a stay, the place answers (FeltStep), each step stronger, all before the first warning: a hiss swells on the set
//                and the night dips (FS47Omen, as a sign near); then the lamp browns out, the wind and the crickets drop, the breath
//                comes (FS47Stress), the pad rumbles and the thought «I've been at this too long»; then a far sound out of the dark,
//                the view starts and the thought that something is looking back. Nothing is a number.
//   the cost     when the warning, the sabotage or the visit comes (at SARO or wherever), once a night, the place most was earned at
//                (TieBackPlace, falling as the number does) is named: a thought and a line in the field records, «It followed me back
//                from <place>.» (FollowedLine). Saved under "earned" (optional; an older save has none).
// 0: none of it, as before.
// Saved under "attention" (all keys optional; an older save starts at nothing; "kinds": {"small", "low", "tall", "lights"}, optional, an
// older save's are 0). Nothing of a visit under way is saved.
class SIGNAL47_API FS47Attention
{
public:
 explicit FS47Attention(US47Main* Main):M(Main){}
 void Begin(const S47J::FObj& Saved);
 void Stop();
 // Active seconds, while the session is not held.
 void Step(double Dt);
 S47J::FObj Save() const;

 // ---- the rule, pure ----
 static constexpr double WarnAt=18,SabotageAt=50,VisitAt=75,Top=100,FallPerDay=20; // N1110 (critic): calm play must not creep up; N1110 (pace): the first warning at 18, so the rule is met in week 1
 static constexpr double TellAt=12; // N1110 (pace): below the warnings, once a night, the night's sound dips for a second and nothing else
 static constexpr double HintQuiet=10; // N1110 (pace, critic 2): game minutes since the night began and since Dale last spoke, before the day-3 hint
 static constexpr int32 HintDay=3; // N1110 (pace): Dale's word on the stare, said on day 3 if it has not been heard
 static constexpr double StareGrace=4,CameraGrace=2,StarePerSec=.25,CameraPerSec=.6,LampPerSec=1.5,ChasePerSec=.8,ChaseMps=1.5;
 static constexpr double ReturnAgain=6,PhotoBase=1,PhotoClose=6,TrackRecorded=5,TrackAgain=5,TrackPerSec=.04;
 static constexpr double WarnDelay=15,SabotageDelay=90,VisitDelay=30,VisitSag=30,VisitOut=150,VisitLook=VisitSag+6;
 static constexpr int32 FirstDay=2,RepeatDays=3;
 // POWER-CHOICE-20261112: the generator heard in the dark (a second of play), when its word is said (seconds running), and how near the
 // panel the feeder's trace is met (metres).
 static constexpr double GenPerSec=.03,GenWordAfter=20,FeederNear=14;
 // 0 calm, 1 warnings, 2 sabotage, 3 a visit.
 static int32 TierOf(double Score);
 // HORROR-MORE-20261130 (s47.horror.AttentionFloor): the tier with Score measured above that switch's own part of Night's floor
 // (S47WeekCurve::HorrorLift); LiveLift: that part on the night the game's attention last stepped (0 with no game), for callers with
 // only a score (S47LoopLedger::HotFrame, the haul road's provocation).
 static int32 TierAt(double Score,int32 Night);
 static double LiveLift();
 // INTEG-FIX-20261201: the visit measured above that part too (VisitAt with the switch off), as the warnings and sabotage are.
 static double VisitLevel(int32 Night);
 static double Fall(double Score,double GameSeconds);
 // LOOP-ATTN-20261124 (s47.loop.WeekAttention, S47WeekCurve.h): the fall at PerDay a game day; and what Night's fall and floor are.
 static double Fall(double Score,double GameSeconds,double PerDay);
 static double FallPerDayOn(int32 Night);
 static double FloorOn(int32 Night);
 // What a held stare adds over Dt, HeldFor seconds into it.
 static double StareGain(double HeldFor,double Dt,bool bCamera);
 // What walking into the same fresh marks adds, the Nth time that night (1: the first, nothing).
 static double ReturnGain(int32 Times);
 static double PhotoGain(double Quality);
 // N1110 (pace, critic 2): the hint comes in a quiet moment (pure): minutes since 18:00 and since Dale's last line.
 // N1110 (pace, critic 3): Dale's word is not skippable: if the quiet never came it is said anyway after 02:00 on day 3, and at the first quiet moment (the other gates still hold) on day 4 or later.
 static bool HintForced(int32 Day,double Hour){return Day>HintDay||(Day==HintDay&&Hour>=2&&Hour<5.5);}
 static bool HintQuietEnough(double MinutesIntoNight,double MinutesSinceDale){return MinutesIntoNight>=HintQuiet&&MinutesSinceDale>=HintQuiet;}
 static bool WarnHours(double Hour);     // 18:00 to 05:30
 static bool SabotageHours(double Hour); // 23:30 to 05:00
 // The visit's own hours: the full tier to 05:30 (bEarly: the authored escalation, from midnight).
 static bool VisitHours(double Hour,int32 Night,bool bEarly);
 static bool VisitMay(int32 Day,int32 Night,int32 LastVisitNight);
 enum class EOutcome : uint8 { Gone, Held, Flood, Over };
 static EOutcome OutcomeFor(bool bAtSaro,bool bInside,bool bPower);
 // Where the number falls to after a visit: bTaken only for Flood and Over.
 static double AfterVisit(EOutcome O,bool bTaken,double Score);
 enum class ESab : uint8 { None, Relay, Mains, Lamp, Truck };
 static const TCHAR* SabName(ESab K);
 static ESab SabFrom(const FString& Name);
 // POWER-CHOICE-20261112 (pure): a fault on the feeder is the sabotage's when the mains it took have locked out (the cut is over).
 static bool FeederSabotaged(ESab K,bool bFault,bool bSkyLive){return K==ESab::Mains&&bFault&&!bSkyLive;}
 // N1110 (critic, sabvar): a draw from the kinds Can allows, never the kind Last: at SARO the relay, the mains, the lamp; away the truck, the lamp.
 // Drawn from the game's seed and the turn (the sabotages so far), so a Continue gives the same. None when nothing else can be done.
 static ESab PickSab(bool bAtSaro,int32 Seed,int32 Turn,ESab Last,TFunctionRef<bool(ESab)> Can);
 // N1110 (critic, sabvar): the wording of a kind's script for a night: attention_sab_<kind>, or attention_sab_<kind>_b.
 static bool SabVariantB(int32 Seed,int32 Night);
 static FString SabScript(ESab K,bool bB);
 // The warning scripts, in turn; the last is a thought and plays anywhere.
 static const TArray<FString>& WarnScripts();

 // ---- ATTENTION-KINDS-20261114: the number per kind (pure) ----
 enum class EKind : uint8 { Small, Low, Tall, Lights, Num };
 static constexpr int32 KindN=int32(EKind::Num);
 // Below LeadMin nobody in particular leads; the low one and the tall one come meaning harm from ProvokedAt (of theirs).
 static constexpr double LeadMin=5,ProvokedAt=30;
 // A visit meaning harm: its signs, then the mains this many seconds in (the visit's own sag and outage after).
 static constexpr double ScaryCutAt=24,ScaryLook=ScaryCutAt+VisitLook;
 static const TCHAR* KindName(EKind K); // "small", "low", "tall", "lights"; "" for none
 static EKind KindFrom(const FString& Name);
 static EKind KindOfDossier(int32 DossierKind); // S47Dossier::EKind as an int: Small, Low, Tall; Silver and Shining are the lights
 static EKind KindOfAlien(int32 AlienKind);     // ES47AlienKind as an int
 // The kind a sign out there is (FS47Omen's id): a body the dossier knows, the site's marks (VisitWho), a light; Num: not known.
 static EKind KindOfSource(const FString& SourceId,int32 VisitWho);
 // The one most bothered: the highest at LeadMin or more; a tie goes to the milder (small, lights, low, tall). Num: nobody.
 static EKind LeadOf(const double* Of);
 // Who comes to SARO, as ES47Taker (0 the small ones, 1 the low one, 2 the tall one), and whether meaning harm. bMay: the night's one
 // danger is still to be had; NightHour: S47NightTiers::NightHour. Who -1: the tall one waits for three. Nobody leading: as before
 // (the tall one's light past 95 of the one number, else the small ones), whatever bMay. A visit meaning harm never comes as the door
 // loop (FS47DoorLoop::TakeVisit): its signs come first, always.
 struct FVisitor{int32 Who=0;bool bScary=false;EKind Lead=EKind::Num;};
 static FVisitor VisitorFor(const double* Of,double Total,bool bMay,double NightHour);
 static FString VisitScript(const FVisitor& V); // attention_visit, or attention_visit_low / _tall
 // T16-14 (s47.look.OutsideShafts, S47OutsideLight.h): a visit held off with the lights on looks in at the windows first. Out over the
 // station, beyond a window of the room the player is in, the massive light of 7 November (FS47OutsideLight, as when being taken, but the
 // lamps left on): it comes on in ShaftsIn seconds, its shafts sweep through the rooms' haze and over the player for ShaftsFor while the
 // lamps hold, then it lifts away over ShaftsLift as the held visit's own script says it goes. Gone out to it, or the power gone, it is
 // that outcome at once (the light over the yard, or the light that comes in). No way in from any window: as before, it only holds.
 // Nothing of it is saved. ShaftsK: its strength T seconds in, LiftT seconds into the lift (below 0: not lifting), pure.
 static constexpr double ShaftsIn=2.5,ShaftsFor=11,ShaftsLift=4;
 static double ShaftsK(double T,double LiftT);
 // The sabotage by who leads (Small: the lamp or the truck; Tall: the mains at SARO), else PickSab; never Last, only what Can allows.
 static ESab PickSabFor(EKind Lead,bool bAtSaro,int32 Seed,int32 Turn,ESab Last,TFunctionRef<bool(ESab)> Can);

 // ---- read, and the developer's ----
 double Score() const{return Value;}
 int32 Tier() const; // HORROR-MORE-20261130: TierAt(Value, the night)
 ESab Sabotage() const{return Sab;}
 // POWER-CHOICE-20261112: the feeder's lockout standing now is this sabotage's (FeederSabotaged).
 bool FeederFault() const;
 bool Visiting() const{return Visit!=EVisit::None;}
 int32 Warnings() const{return WarnCount;}
 int32 Sabotages() const{return SabCount;}
 int32 Visits() const{return VisitCount;}
 // N-33: the night of the last visit's start (0: none yet)
 int32 LastVisitNightOf() const{return VisitNight;}
 // AGENDA-W3W4-20261125: how the last visit at SARO ended (not saved: Gone before any this session)
 EOutcome LastVisitOutcome() const{return LastOutcome;}
 FString Status() const;
 // TOM-1127-22 (s47.spine.Weeks24, S47SpineWeek1.h): night 16's row on TONIGHT/NOW (be at the station from 23:30; empty: none, or it came).
 FString SpineRow(double Clock) const;
 // INTEG-FIX-20261201: night 16's certain sabotage is still to come on Night (a rest at SARO wakes for it, FS47FreeformSession::StoryRest).
 bool SpineSabPending(int32 Night) const;
 // INTEG-FIX-20261201: a rest from From to To (world clock) that skipped night 16's window with the sabotage not come: the relay is
 // taken now, as at 04:00 with nobody at SARO, and the morning slip follows (Spine16). True when it was applied.
 bool SpineSabSkipped(double From,double To);
 // Points to the one number, and to Kind's (Num: none known).
 void Add(double Points,const TCHAR* Why,EKind Kind=EKind::Num);
 // SCEN-CAIRN-20261121: a quiet that counts, as GameSeconds of the clock would (the one number and each kind's fall as by themselves).
 void Ease(double GameSeconds){if(GameSeconds>0)FallBy(GameSeconds);}
 // SCEN-CE5-20261121 (S47Exposed.h): the exposed night holds the one number and Kind's at Floor or more, and nothing falls, until the
 // game clock UntilClock (06:00 of that night). Asked again every frame of it by the happenings (not saved here: FS47Exposed is).
 void Hold(double Floor,EKind Kind,double UntilClock);
 bool Held(double Clock) const{return Clock<HoldUntil;}
 double KindScore(EKind K) const{return K<EKind::Num?Kinds[int32(K)]:0.;}
 EKind Lead() const{return LeadOf(Kinds);}
 bool VisitScary() const{return Visit!=EVisit::None&&bScary;}
 void TestSet(double Score){Value=FMath::Clamp(Score,0.,Top);CapKinds();}
 static bool SelfTest(TArray<FString>& Lines);
 // ---- FELT-0212 (s47.attention.Felt), pure ----
 static constexpr double FeltAt1=2.5,FeltAt2=6,FeltAt3=11,TieBackMin=2,FeltGap=2.5;
 static bool FeltOn();
 static int32 FeltStep(double SiteGain);
 static FString FollowedLine(const FString& Place);
 static FString TieBackPlace(const TMap<FString,double>& By);
 int32 FeltSteps() const{return SiteStep;}
 // HORROR-LADDER-20261202 (S47Rumble.h, S47Felt): a teaching line said once in a save (S47Felt::FirstTime): true the first time for
 // Key, kept and saved under "feltSaid" (optional; an older save has said none).
 bool FeltSayOnce(const FString& Key){if(Key.IsEmpty()||FeltSaid.Contains(Key))return false;FeltSaid.Add(Key);return true;}
 // HORROR-LADDER-20261202: the place's ladder, pure. The step felt for SiteGain with the marks times AtScale (week 3 on: 0.8).
 static int32 FeltStepScaled(double SiteGain,double AtScale);
 bool FeltHushing() const{return HushStepIn>=0;}
private:
 enum class EVisit : uint8 { None, Coming, Taking };
 US47Main* M=nullptr;
 double Value=0,LastClock=-1;
 double HoldUntil=-1,HoldFloor=0;EKind HoldKind=EKind::Num; // SCEN-CE5-20261121
 void ApplyHold();
 int32 WarnNight=0,WarnCount=0,SabNight=0,SabCount=0,VisitNight=0,VisitCount=0,TakenBefore=0;
 // TOM-1127-22 (s47.spine.Weeks24): night 16's sabotage came with nobody at SARO (1), and its slip the next morning was read (2). Saved "spine16".
 int32 Spine16=0;
 EOutcome LastOutcome=EOutcome::Gone; // AGENDA-W3W4-20261125
 ESab Sab=ESab::None,LastSab=ESab::None; // LastSab: the kind before, so it is not drawn twice in a row (saved as lastSab, optional)
 bool bSabB=false;
 bool bBaseline=false,bDev=false,bTruckArmed=false,bLinesAdded=false;
 double WarnWait=0,SabWait=0,VisitWait=0,StareFor=0,VisitT=0,ChaseDist=-1,SpareIn=-1;
 int32 TellNight=0; // N1110 (pace): the night the tell was played (not saved)
 bool bHintSaid=false; // N1110 (pace): Dale's word has been played this session
 int32 LearnNight=0; // N1110 (critic): the night the weak gear flicker for a long stare was played (not saved)
 // POWER-CHOICE-20261112 (none saved: the marks are FS47FarmSite's own, and a Continue finds them standing): the night the marks were
 // put at the feeder, the night its trace was met, the night the generator's word was said, and how long it has run in the dark.
 int32 MarkNight=0,FeederNight=0,GenNight=0;
 double GenFor=0;
 void StepFeeder(int32 Night);
 bool ArmFeeder();
 EVisit Visit=EVisit::None;
 int32 Who=0; // ES47Taker of the visit under way
 // ATTENTION-KINDS-20261114: the number per kind (saved "kinds"), the visit's meaning harm and its lead, the signs posted.
 double Kinds[KindN]={0,0,0,0};
 bool bScary=false;EKind VisitLead=EKind::Num;int32 SignsDone=0;
 void CapKinds(){for(double& K:Kinds)K=FMath::Clamp(K,0.,Value);}
 // LOOP-ATTN-20261124: the night the fall is at (its week's rate, FallPerDayOn; 0: week 1's), and the night the week's floor was last
 // said in the log (not saved).
 int32 FallNight=0,FloorNight=0;
 void FallBy(double GameSeconds);
 void StepFloor(int32 Night);
 // LOOP-ATTN-20261124 (s47.loop.LookedBackOnce): the full "they looked back" line said (saved "lookedBack"), and the week the full or a
 // short line was last said (saved "lookedBackWeek"); an older save's per-night records say it was (LoudWarn).
 bool bLookedFull=false;int32 LookedWeek=0;
 void LoudWarn(int32 Night);
 bool DangerFree() const;
 void StepScarySigns();
 // What has been counted already: anomalous cards recorded, photo claims. Saved, so a Continue does not count them again.
 TSet<FString> Tracked,Claims;
 // This night's fresh marks walked into, by where they lie (not saved: a night).
 TMap<FString,int32> Returns;TSet<FString> NearMarks;int32 ReturnNight=0;
 bool Live() const;
 void TakeBaseline();
 void Gains(double Dt);
 void StepWarn(double Dt,double Hour,int32 Night);
 // HORROR-MORE-20261130: WarnAt and TellAt measured above s47.horror.AttentionFloor's own part of Night's floor (S47WeekCurve::HorrorLift).
 static double WarnLevel(int32 Night);
 static double TellLevel(int32 Night);
 void StepTell(double Hour,int32 Night);
 void StepHint(double Hour,int32 Day);
 void StepSabotage(double Dt,double Hour,int32 Night,int32 Day);
 void StepSpineSlip(double Hour,int32 Night); // TOM-1127-22: night 16's slip the morning after
 void StepVisitDraw(double Dt,double Hour,int32 Night,int32 Day);
 void StepVisit(double Dt);
 bool Play(const FString& Id) const;
 bool Gated(const FString& Id) const;
 // Want: that kind only (F10), if it can be done; None: the draw.
 bool DoSabotage(bool bForced,ESab Want=ESab::None);
 bool CanSab(ESab K) const;
 bool SabOver() const;
 // bChoose: who comes by the kinds (VisitorFor); false (the story's): the small ones' visit as before.
 void BeginVisit(bool bChoose=true);
 void EndVisit(EOutcome O,bool bTaken);
 // T16-14: the held visit's look in at the windows (ShaftsK). ShaftT below 0: none; ShaftLiftT below 0: not lifting yet.
 TSharedPtr<class FS47OutsideLight> Shafts;
 double ShaftT=-1,ShaftLiftT=-1,ShaftAir=0,ShaftFind=0,ShaftCheck=0; // ShaftCheck: the outcome asked again from this ShaftT
 FVector ShaftFrom=FVector::ZeroVector,ShaftFoundAt=FVector::ZeroVector;
 bool bShaftTried=false;
 bool ShaftsLook();   // true while the look holds the visit before its outcome
 bool BeginShafts();
 void StepShafts(double Dt);
 void EndShafts();
 bool AtSaro() const;
 void AddDevLines();
 // FELT-0212 (s47.attention.Felt): the place the player is at (its title, else "out there"; asked every half second), what was
 // earned there this stay, the steps felt, the wait between two; what was earned by place (falls with the number; saved "earned");
 // the night the cost was last named.
 FString SitePlace;double SiteGain=0,SiteTellWait=0,SiteAsk=0;int32 SiteStep=0,SiteNight=0,TiedNight=0;
 TMap<FString,double> EarnedBy;
 bool bOnSiteDeed=false; // set while Gains adds the player's own deeds out there
 void StepFelt(double Dt,int32 Night,double Hour);
 void FeltTell(int32 Step);
 // HORROR-LADDER-20261202 (s47.felt.*): tonight's shape (S47Felt::FPlan), the hush before the last step (seconds left; -1 none),
 // the teaching lines said in this save
 S47Felt::FPlan SitePlan;double HushStepIn=-1;
 TSet<FString> FeltSaid;
 void TieBack(const TCHAR* What);
 FString TieLine;double TieIn=-1; // said a few seconds after the cost's own first beat
};
