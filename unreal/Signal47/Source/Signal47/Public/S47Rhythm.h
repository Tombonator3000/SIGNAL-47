#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47NightTiers.h"
#include "S47Tension.h"

class US47Main;

// The rhythm of a Freeform night as data (Content/Director/director.json; Docs/Design/Director/DIRECTOR-FORSLAG.md, Tom 7 November): one set of
// rules for "may this start now, and if not, why". May has no dice and changes nothing. Each system keeps its own dice and what it
// does. Nothing asks May to decide yet unless its "enforce" says so, and until that is wired it only says what it would have done.
struct FS47Verdict { bool bMay=true; FName Why=NAME_None; FString Detail; double RetryClock=-1; };

enum class ES47RhythmLevel:uint8{Hint,Observation,Presence,Danger};
enum class ES47RhythmHours:uint8{Any,Night,Theirs,Window};

struct FS47RhythmEvent
{
 FName Id;
 FString System,Budget,DrawState;
 bool bGround=true,bEnforce=false,bFixedTable=false;
 ES47RhythmLevel Level=ES47RhythmLevel::Hint;
 // TIERS-20261109: what it is (tier: hint, glimpse, full; absent: full for their_hours, else hint), and early: an authored start that
 // may come before its tier's hour on purpose (S47NightTiers).
 ES47Allowed Tier=ES47Allowed::Hint;
 bool bEarly=false;
 ES47RhythmHours Hours=ES47RhythmHours::Any;
 double From=0,To=0,PerNight=-1;
 // draw.at: the hours of the night it is drawn in, 19 to 30 (past midnight over 24); -1: the system's own.
 double DrawFrom=-1,DrawTo=-1;
 int32 FromDay=1,CoolMin=-1,CoolMax=-1,MinNights=0;
 // later: the same event, more often from a day on (M7: the content ran out after day 8): its per_night from that day, in order.
 TArray<TPair<int32,double>> Later;
 TArray<FString> Areas;
 TArray<FName> Needs;
};
// The build-up over the game (Tom's critics, 8 November: the chances were flat from the first night to the thirtieth): one row a week,
// from its day. What each level of a night event is worth that week (a factor on its per_night), how likely the night's one
// danger slot is (FS47Happenings), and how near things come (a factor on the distances they keep). The last row holds to the end.
// DangerPerNight: that week's limit (-1: globals.danger_per_night). M7: the finale is a row of its own, from AssessDay-BeforeAssess
// to the assessment, so that the last nights before Dr. Ward comes are the fullest.
// LOOP-R8B-20261117 (the week-two critic: week two drew the same small things as week one): invest, the day's budget of investigation
// hints from the row's day on ([min, max], 0 to 2); a row without it keeps the one before it, and with none the globals' (InvestRange).
// TUNE-20261117 (Tom, 17 November: more frequent glimpses): Glimpse, what a presence in the glimpse tier (the figure on the rise, in
// the beam, across the road, the lights over the dishes) is worth that week; -1 (the row has none): the row's presence.
struct FS47RhythmWeek{int32 FromDay=1;float Hint=1,Observation=1,Presence=1,Glimpse=-1,Danger=.35f;double Near=1;int32 DangerPerNight=-1;int32 InvestMin=-1,InvestMax=-1;bool bFinale=false;};
struct FS47RhythmData
{
 // RestDanger: a pause after a danger, not the rest of the night (Tom's critics, 8 November: was 480 s, two hours of the clock).
 double Earliest=1,Latest=3,End=6,DevFixed=2,TickMin=240,TickMax=420,RestDanger=170,RestOther=45,RestTaken=1800;
 // globals.tiers, clock hours (S47NightTiers has the same; the self-test holds them equal): glimpses from, full from, and the same
 // from the fourth week's first night.
 double TierGlimpse=0,TierFull=2,TierLateGlimpse=23,TierLateFull=1;int32 TierLateNight=22;
 // LOOP-R7B-20261116 (the tempo critic: 20:45 to 01:15 often empty from night 2): globals.tick_evening, a shorter longest wait between
 // the Director's ticks from its day, between its hours (21:00 to 23:30); absent: TickMax all night. After midnight unchanged.
 double EveningFrom=21,EveningTo=23.5,EveningTickMax=300;int32 EveningFromDay=2;
 double TickMaxAt(int32 Day,double Clock) const{const double H=FMath::Fmod(FMath::Max(Clock,0.),86400.)/3600.;return Day>=EveningFromDay&&H>=EveningFrom&&H<EveningTo?FMath::Max(TickMin,FMath::Min(TickMax,EveningTickMax)):TickMax;}
 int32 MinorMin=3,MinorMax=4,InvestMin=0,InvestMax=2,SkyMin=0,SkyMax=1,DangerPerNight=-1; // -1: no limit
 // LOOP-1-20261109: how many times a night something at SARO points the player out at the land (the bearing slip;
 // FS47FreeformDirector::MayPointOut). FIELD-SOURCES-20261114 trinn 2: globals.point_out_cap, the night's cap with one bearing per
 // source (an older file's point_out_per_night when it has no cap). 0 to 3; absent: 1.
 int32 PointOutPerNight=1;
 TArray<FS47RhythmEvent> Events;
 TArray<FS47RhythmWeek> Weeks; // in order of FromDay; empty: every level at its own chance, everything as near as it is
 // curve.finale: the nights from the assessment day less FinaleBefore up to it. Absent: the weeks to the end.
 FS47RhythmWeek Finale;bool bHasFinale=false;int32 FinaleBefore=3;
 // The assessment's day while it is still ahead (FS47Predecessor; FS47RhythmNow::AssessDay reads the same). Unset or 0: no finale.
 TFunction<int32()> AssessOf;
 int32 AssessNow() const{return AssessOf?AssessOf():0;}
 // The moon (MOON-20261108, globals.moon): what a night's levels and its danger are worth at a full moon and at a new one, the
 // nights between in proportion to the share of the moon lit. 1 and 1: the moon changes nothing. LitOf: the share lit on a shift
 // day's night (the game sets it; unset, a pure parse: no moon). M7: the moon moves the nights within their row, never the row
 // itself (MoonIn): every game starts on 28 April 1986, and a full moon over the fourth week made it quieter than the second.
 float MoonFull=1,MoonNew=1;
 TFunction<double(int32)> LitOf;
 float MoonOn(int32 Day) const;
 // The moon's factor on a night against the mean of its row's nights (1 when there is no moon).
 float MoonIn(int32 Day,int32 Assess) const;
 // WEATHER-20261108: a night the wind holds into (S47Weather::Day().NightStorm, 0 to 1) is a little busier: what comes near and the
 // danger are worth up to StormNight times as much. StormOf: the game sets it (since M5 critic 3 only for a night whose wind blows on
 // through the small hours, NightStorm over a half); unset, no weather.
 float StormNight=1.15f;
 TFunction<double(int32)> StormOf;
 float StormOn(int32 Day) const;
 const FS47RhythmEvent* Find(FName Id) const{return Events.FindByPredicate([Id](const FS47RhythmEvent& E){return E.Id==Id;});}
 // This week's row with the night's moon in it (a copy); the finale's from AssessNow()-FinaleBefore.
 FS47RhythmWeek Week(int32 Day) const;
 // The same with the presence lift on or off (WeekWith(Day,PresenceLift()) is Week).
 FS47RhythmWeek WeekWith(int32 Day,bool bLift) const;
 // HORROR-MORE-20261130 (s47.horror.Presence 1; Tom 30 Nov: too boring, more aliens): the presence worth of every row doubled up to 1,
 // before the moon and the wind; danger and near as the file has them. HorrorPresence: -1 the switch, 0 off, 1 on (a self-test's
 // reference). Pure with bOn. TOM-0112-20261201 (Tom 1 Dec: on, SARO still the safer place): an event's worth (WorthOf) has the lift
 // only when it is away from SARO (PresenceAway); SARO's own, indoor ones and those without a place keep the file's worth.
 static constexpr float PresenceW1=.7f,PresenceW1b=.8f;static constexpr int32 PresenceUntil=8,PresenceSecondRow=5;
 int8 HorrorPresence=-1;
 static float HorrorPresenceWith(bool bOn,const FS47RhythmWeek& Row,float Was);
 static bool HorrorPresenceOn();
 bool PresenceLift() const;
 static bool PresenceAway(const FS47RhythmEvent& E);
 // The row as the file has it, without moon or weather, for an assessment day (0: none), and the days it covers.
 const FS47RhythmWeek& Row(int32 Day,int32 Assess,int32* SpanFrom=nullptr,int32* SpanTo=nullptr) const;
 // How many dangers a night may have: the row's own limit, or the file's; -1 none.
 int32 DangerLimit(int32 Day,int32 Assess) const;
 // What a level is worth that night. A danger (M7: the curve reached only the night system): the row's danger against the third
 // week's .6, so that week one (0) shuts the door, the lit room and the yard's presence, and week four is worth more than its chance.
 // (TUNE-20261117: the pivot stays the old third week's .6 while the rows' danger rose, so that every week's doors and yards rise too.)
 static constexpr float DangerPivot=.6f;
 float Worth(ES47RhythmLevel Level,int32 Day) const;
 // TUNE-20261117: an event's worth that night: a presence in the glimpse tier by the row's glimpse (FS47RhythmWeek::Glimpse), the rest by Worth.
 // bSaroOnly: as the event would be at SARO (no presence lift whatever its place).
 float WorthOf(const FS47RhythmEvent& E,int32 Day,bool bSaroOnly=false) const;
 // LOOP-R8B-20261117: the day's investigation budget, from the curve's rows (FS47RhythmWeek::InvestMin) or the globals'.
 void InvestRange(int32 Day,int32& Min,int32& Max) const;
 // LOOP-R8B-20261117: what an event without a draw of its own (the Director's small things and hints, picked from what may come) is
 // worth in that pick on a day: its "later" row's per_night from that day, 1 before it or without one. A drawn event's later rows are
 // its night's chance (PerNight), never this.
 float PickWeight(FName Id,int32 Day) const;
 // Which of these weights a draw U (0 to 1) falls on; -1 when none is above zero.
 static int32 PickIndex(const TArray<float>& Weights,float U);
};

// Everything May looks at, read before the question. Pure data, so that the same answer can be had from a test.
struct FS47RhythmNow
{
 bool bFreeform=true,bTutorial=false,bTheirHours=false,bQuiet=false;
 // DARK-OUT-20261117: the player out in the county (FS47FreeformSession::AwayOutdoorsNow): the tier is the place's (S47NightTiers::AtPlace),
 // and their hours are the county's (bTheirHoursAway, FS47FreeformSession::TheirHoursNow with the place), except for what the file holds
 // to SARO's area alone (FS47Rhythm::HeldToSaro: SARO's yard, its car, its array), which keeps SARO's.
 bool bAwayOutdoors=false,bTheirHoursAway=false;
 // Something humorous came tonight (FS47Happenings): Tom, 8 November, never on the same night as a danger.
 bool bHumorTonight=false;
 int32 Day=1,MinorLeft=0,InvestLeft=0,SkyLeft=0,DangerTonight=0;
 // NEAR-CONTACT-20261117: the game's seed (FS47FreeformSession::Seed), for the night's draw of near contact before 22:00.
 int32 Seed=0;
 // NEAR-CONTACT-20261117: a forced near contact (a test's, F10's): first_days and near_rare are not asked; everything else is.
 bool bNearForced=false;
 // The assessment's day while it is ahead (0: none, or decided): the finale row and its danger limit.
 int32 AssessDay=0;
 double Clock=0,RestLeft=0;
 // Since the last start of anything, and how long the one after it waits (FS47Rhythm::Began).
 double SinceStart=1e9,StartGap=0;
 FString Area;
 FName Busy=NAME_None; // what holds the ground now
 TMap<FName,int32> LastDays;
 // draw state -> 1 drawn for tonight, 0 thrown and not drawn. Absent: not thrown yet.
 TMap<FString,int32> Draws;
};

class SIGNAL47_API FS47Rhythm
{
public:
 explicit FS47Rhythm(US47Main* Main):M(Main){}
 // DARK-OUT-20261117: an event the file holds to SARO's area alone ("areas": ["saro"]) happens at SARO and keeps SARO's tiers and
 // hours wherever the player is; everything else is asked by the player's place (S47NightTiers::AtPlace).
 static bool HeldToSaro(const FS47RhythmEvent* E){return E&&E->Areas.Num()==1&&E->Areas[0]==TEXT("saro");}
 // Whether an event is asked by the county's tiers now: the player away outdoors and the event not held to SARO.
 static bool OutThere(const FS47RhythmEvent* E,bool bAwayOutdoors){return bAwayOutdoors&&!HeldToSaro(E);}
 // NEAR-CONTACT-20261117: near contact, one of them coming toward the player on foot (FS47FarmSite's two visits): held to the week's
 // danger curve and rare before 22:00 (S47NightTiers::NearContactMay). Glimpses, hints, unease and the far figure are not.
 static bool IsNearContact(FName Id){return Id==TEXT("field_visit")||Id==TEXT("site_visit");}
 // From the packaged file, or what is embedded if that is missing or broken. An override only with -S47DirectorOverride.
 void Load();
 void LoadRules();
 // F10, in a test run: Saved/Director/director.override.json, asked for by hand. False: why not, in Why.
 bool LoadOverride(FString& Why);
 bool OverrideOn() const{return bOverride;}
 const FString& Source() const{return SourceName;}
 const FS47RhythmData& Data() const{return Rules;}
 static bool Parse(const FString& Json,FS47RhythmData& Out,FString& Why);
 // Days before an event comes again: from Min to Max (cooldown_days), always the same answer for one event's one last day. The
 // Director asks this too (FS47FreeformDirector::CoolFor), so that the panel and the night agree.
 static int32 CoolDays(const FString& Id,int32 Last,int32 Min=2,int32 Max=4);
 // Fixed order, so that the panel and the log say the same: off, tutorial, too_early_day, outside_hours, tier, first_days, near_rare (NEAR-CONTACT-20261117), cooldown, slot_taken:<id>, rest,
 // budget, danger_night, humor_night, not_here, needs:<name>, not_drawn_tonight. Need answers for a name; unset: every need holds.
 // bLoosened (critic 12 Nov): what Loosens names is not asked at all, so that the verdict says the first of the hard rules that holds it.
 FS47Verdict May(FName Id,const FS47RhythmNow& Now,TFunction<bool(FName)> Need=nullptr,bool bLoosened=false) const;
 // The event's tier as the file has it (an unknown id: full, so that nothing unclassified comes early).
 ES47Allowed TierOf(FName Id) const{const auto* E=Rules.Find(Id);return E?E->Tier:ES47Allowed::Full;}
 // The world's answers, from what each system lets be read.
 FS47RhythmNow ReadNow() const;
 // A system's own question, at the moment it would start, after its dice. True when nothing stops it or its "enforce" is off; with it off,
 // what would have stopped it goes to the log. Fixtures on a developer run's fixed rules are not asked.
 // Within: the event that this one is part of (the car whose light it is), whose ground does not count against it either.
 // bNearForced (NEAR-CONTACT-20261117): a test's or F10's forced near contact (FS47FarmSite::TestReadyVisit) passes first_days and near_rare.
 bool Allow(FName Id,FName Within=NAME_None,bool bNearForced=false);
 // M1-FLOOR-20261112 (FS47Happenings::StepFloor): a night with nothing noticed by two (until 13 Nov: three) loosens the rhythm for one small thing. What
 // it loosens: the event's cooldown, the night's budgets and its draw. Never the tier, the hours, the rest after something, the spacing
 // after a start, what holds the ground, the danger limits or where it may be.
 static bool Loosens(FName Why){return Why==TEXT("cooldown")||Why==TEXT("budget")||Why==TEXT("not_drawn_tonight");}
 // Allow, with what Loosens names let through (and said in the log): May asked loosened must come back clean; any hard rule holds it.
 // M1-FLOOR-20261113: held so, the log says the hard rule that holds it (the rest, the spacing, the ground), not the cooldown it gave way on.
 bool AllowFloor(FName Id);
 // M1-FLOOR-20261113 (self-tests): the embedded standard values, as LoadRules falls back to them, without a game.
 void UseEmbedded();
 // It has started, or is over: a danger is counted for the night, and the rest after it runs for everyone.
 // Every start is also the one common log of starts (Tom's critics, 8 November): after one, the next waits two to six minutes of the
 // clock, whatever system it is, so that nothing comes in a heap when a rest lets go. bMet false: a danger nobody met, the short rest.
 void Began(FName Id);
 void Ended(FName Id,bool bMet=true);
 // The clock of the last start of anything, for those that keep their own distance from it too (FS47Happenings' unease).
 double LastStart() const{return LastStartClock;}
 // The night's chance from the file (its "later" row from that day), with the code's own number if the file does not have it,
 // worth what its level is worth that night (the curve, moon and wind), never above one, and nothing before its from_day. M7: for
 // every system, not only the night's. Day 0: today, as FS47RhythmNow reads it (so the Director's calls need no day); without a
 // game, the file's number. Day -1: the file's number only (the shapes of the night's one danger slot, whose chance is the slot's).
 // bSaroOnly (TOM-0112-20261201): the chance as it would be at SARO, without the presence lift (FS47RhythmData::WorthOf).
 float PerNight(FName Id,float Otherwise,int32 Day=0,bool bSaroOnly=false) const;
 // The night's one danger slot (FS47Happenings::PlanTonight draws it; the same dice here): its hour of the night, 24 and over past
 // midnight, -1 none. Open: its hour has come, it is not five yet, and no danger has begun tonight: whatever fits where the player is
 // may take it (FS47DoorVisit at a door indoors, the peek at SARO; the Director's service_presence, B2). Pure on its inputs.
 // Taken: the first that comes near the ground while it is open (Began, presence or danger), or any danger tonight. Grace: hours
 // after its hour before this asker may have it, so that what fits better goes first (the peek waits for the yard's presence).
 // LOOP-R10A (5): AtLeast, as an event's own AtLeast (FS47Happenings::PlanTonight's Draw): the slot's chance is at least this much.
 // LOOP-R13A (11): OwedFrom, the night hour an owed slot (AtLeast) is never before: SARO's full hour, the county's out there.
 static double DangerSlotHour(int32 Seed,int32 Night,float SlotChance,double StartHour,bool bCalm,float AtLeast=0.f,double OwedFrom=26.);
 // LOOP-R10A (5, the critic: half of all games met no danger slot in nights five to seven): week one owes one. On night seven when
 // five and six had none (night six instead when seven is calm, and five had none), the slot's own roll is made sure (AtLeast 1),
 // after two as always. ChanceOf: the week's danger for a night; CalmOf: whether a night is calm. Pure.
 static bool SlotOwed(int32 Seed,int32 Night,TFunctionRef<float(int32)> ChanceOf,TFunctionRef<bool(int32)> CalmOf);
 // The same for this game (FS47Happenings::PlanTonight and SlotHourTonight ask it alike).
 float SlotAtLeast(int32 Seed,int32 Night) const;
 double SlotHourTonight() const;
 bool DangerSlotOpen(double Grace=0) const;
 // The night (FS47FreeformSession::NightOf) this last began on in this game, 0 never (not saved: for tonight's questions). The peek
 // is the Director's, saved with the danger slot (critic round 5), so that a load or a Continue answers for the night it is.
 int32 BeganOn(FName Id) const;
 // The hours of the night it is drawn in (draw.at), 19 to 30; From and To untouched when the file has none.
 bool DrawHours(FName Id,double& From,double& To) const;
 bool NeedHolds(FName Name) const;
 // Watches who starts while the panel or a log is on, for the log: what started, and what the rules would have said just before it.
 void Observe(double Dt);
 void SetWatching(bool bOn);
 bool Watching() const{return bWatching;}
 FString PanelText(bool bFull) const;
 void LogPanel() const;
 // TENSION-20261127 slice 1 (s47.tension.Meter, S47Tension.h): what the player noticed, into tonight's meter (FS47Happenings::Noticed,
 // OtherNoticed), stepped each frame from Observe whether or not the panel watches, its line in the log at the night's end. Measures only.
 void TensionFelt(const FString& Id,double Dist,const FString& How);
 void TensionOther(const FString& Kind);
 const S47Tension::FMeter& TensionNow() const{return Tension;}
 // TONIGHT-20261201 (slice 8): F10's «I kveld» (S47Tension::TonightText): the meter in full, the night's row and curve, the last few
 // starts slice 3 would have held back and why. Empty with the meter off or not on tonight.
 FString TonightText() const;
 static bool SelfTest(TArray<FString>& Lines);
private:
 US47Main* M=nullptr;
 // Today's shift day where the night's rules run (FS47RhythmNow::Day), 0 elsewhere.
 int32 DayNow() const;
 FS47RhythmData Rules;
 bool bOverride=false,bWatching=false,bWatchInit=false;
 FString SourceName;
 double Since=1;
 FS47RhythmNow Before;
 TMap<FName,bool> WasOn;
 // A night's tally for its line in the log, and what the panel has to say about the last few.
 struct FTally{int32 Night=0,Hint=0,Observation=0,Presence=0,Danger=0,WouldStop=0,Minor=0,Invest=0,Sky=0;double FirstClock=-1,LastClock=-1;};
 FTally Tally;
 TArray<FString> Recent;
 void Observed(FName Id,const FS47RhythmNow& At);
 TMap<FName,FName> ShadowSaid;
 void CloseNight(int32 NewNight);
 double LastStartClock=-1e9,StartGap=0;
 // Tonight's answers, for the game whose seed they were had in (a new game in the same run starts clean). The night the danger
 // slot was taken and the peek's are kept by the Director, and saved (critic round 5: FS47FreeformDirector::SlotNight, PeekNight).
 TMap<FName,int32> BeganNight;
 int32 BeganSeed=0;
 // TENSION-20261127: tonight's meter, for the game whose seed it was begun in (not saved).
 S47Tension::FMeter Tension;
 int32 TensionSeed=0;
 // TONIGHT-20261201: the last TensionHoldsMost starts the meter would have held back tonight (TensionHoldsNight), for «I kveld».
 TArray<FString> TensionHolds;
 int32 TensionHoldsNight=0;
 static constexpr int32 TensionHoldsMost=6;
 // True with a live night for the meter: the game's clock, and the meter on tonight (a new night's line said, a new game begun clean).
 bool TensionTonight(double& OutClock);
 bool SameGame() const;
 // The game's own moon, wind and assessment on the rules (critic round 5: after a reload by hand too, not only Load()).
 void BindRules();
};
