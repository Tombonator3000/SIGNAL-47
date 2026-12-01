#pragma once
#include "CoreMinimal.h"

class US47Main;
class FS47DevEvents;
class FS47DevWaves;
class FS47FreeformSession;
class SWidget;
struct FS47PlaceNeed;

// F10 in Freeform (Tom, 7 November: "F10 must be able to test everything"). Every event starts from its own line: the clock and the
// place are set so that it can be seen, the screen says what it does, and a refusal says why. Natural() runs the night by its own
// rules instead, the ones a developer run otherwise switches off, with the clock at speed, so that whole nights can be watched.
// Nothing here is saved, and the test hooks it uses are the ones the scenario tests use.
class FS47DevFreeform
{
public:
 explicit FS47DevFreeform(US47Main* InM):M(InM){}
 ~FS47DevFreeform();
 void AddEntries(FS47DevEvents& Events);
 void Step(double Dt);
 void Stop();
 // Whatever is running is over, at once.
 void ClearRunning();
 // The line above the menu.
 FString MenuNote() const;
 bool Natural() const{return bNatural;}
 // A sheet left open UnreadSeconds is put down only in a natural night nobody plays (started by -S47NaturalNight); never in one a
 // player turned on from F10, where it closed F10 itself after six seconds (F10-CLOSES-20261112).
 static constexpr double UnreadSeconds=6;
 static bool PutsDownUnread(bool bNaturalOn,bool bNobodyPlays,bool bSheetOpen){return bNaturalOn&&bNobodyPlays&&bSheetOpen;}
 static bool SelfTest(TArray<FString>& Lines);
 double SpeedNow() const{return SpeedUsed;}
 // The text of the panel on the screen.
 FString PanelText() const;
 // DEV TOY (Tom, 13 November): the F10 wave shooter at SARO (S47DevWaves.h). Its lines, its step and its stop go through here.
 TSharedPtr<FS47DevWaves> Waves;
private:
 US47Main* M=nullptr;
 FS47DevEvents* Menu=nullptr;
 // ---- starting things ----
 // A window of hours: inside it the clock stays where it is, outside it the clock goes forward to From. From<0: as it is.
 struct FStage { double From=-1,To=-1; int32 Day=0; FString Area; TFunction<FVector2D()> Where; double Yaw=0,Pitch=0; bool bStay=false; bool bNeedsDev=false; };
 void Go(const FStage& Stage,TFunction<void()> Then);
 void After(double Seconds,TFunction<void()> Fn);
 void WaitFor(TFunction<bool()> Cond,double Timeout,TFunction<void()> Then,TFunction<void()> Else);
 void ToHour(double From,double To);
 void AimAt(const FVector& At);
 void Tell(bool bStarted,const FString& Text,float Seconds=7);
 void StartDirector(const FString& Id,const FStage& Stage,bool bAim,const FString& Say,TFunction<void()> Before=nullptr);
 FString WhyRefused(const FString& Id) const;
 FS47FreeformSession* Session() const;
 bool DevRun() const;
 // TOM-1127-20: a line that the Director only runs in a developer run is refused before it moves the player or the clock, and shown locked in F10
 static bool DevGateRefuses(bool bFix,bool bDevRun,bool bNeedsDev);
 void AddDev(FS47DevEvents& E,const FString& Group,const FString& Label,const FString& Note,TFunction<void()> Fn);
 void AddDirector(FS47DevEvents& E);
 // ARRAY-WORK-20261120: sabotage, the three faults, the worn branches, the alarm, a burst against the sectors; S47ArrayWorkDev.cpp
 void AddArrayWork(FS47DevEvents& E);
 // FIRSTHOUR-20261122: "First hour (M1)": a jump to each beat of night 1 on one line (s47.loop.FirstHour); S47FirstHourDev.cpp
 void AddFirstHour(FS47DevEvents& E);
 void AddIndoors(FS47DevEvents& E);
 void AddIndoorQuiet(FS47DevEvents& E); // INDOOR-QUIET-20261120: "Indoor quiet (T)" (S47IndoorAudio.cpp)
 void AddSites(FS47DevEvents& E);
 void AddHighway(FS47DevEvents& E);
 void AddTaken(FS47DevEvents& E);
 void AddAfter(FS47DevEvents& E);
 void AddRunNight(FS47DevEvents& E);
 void AddTimePlace(FS47DevEvents& E);
 void AddGrade(FS47DevEvents& E); // SCEN-GRADE-20261122: "Scenarios after night 30 (J to N)", scenario J on the old grade (S47GradeDev.cpp)
 void AddLand(FS47DevEvents& E);
 void AddReyes(FS47DevEvents& E);
 // The mailbox at the road and the post (S47Mail.h): the carrier now, the flag, fetching, the paper, a parcel; S47MailDev.cpp.
 void AddMail(FS47DevEvents& E);
 // M7: the late cases and Reyes's trail after wagon 23 (S47PredecessorLate.cpp); S47LateCasesDev.cpp.
 void AddLateCases(FS47DevEvents& E);
 // Night events (S47Happenings.h), each from its own line; S47HappeningsDev.cpp.
 void AddHappenings(FS47DevEvents& E);
 // M2: the gear failing, the night's sounds and their silence, the animals (S47Omen.h and its readers); S47OmenDev.cpp.
 void AddOmens(FS47DevEvents& E);
 // M3: the survey map's accuracy place by place, and the night's typed log (MAP-20261108, NIGHTLOG-20261108); S47FieldMapDev.cpp.
 void AddMapLog(FS47DevEvents& E);
 // M4: the temporary boxes and Caliche's counters (NEW-PLACES-20261108, TOWN-USE-20261108); S47TownDev.cpp.
 void AddTown(FS47DevEvents& E);
 // M5: the day's weather on the world and the hours awake (WEATHER-20261108, FATIGUE-20261108); S47WeatherDev.cpp.
 void AddWeather(FS47DevEvents& E);
 // WEATHER-ALL-20261125: "Weather (all)": every weather, day and night, at SARO's yard, the highway and the main street, each checked (S47WeatherSweepDev.cpp)
 void AddWeatherAll(FS47DevEvents& E);
 TFunction<void()> WeatherAllClear;
 // M5: loose things picked up, carried, thrown and heard, and the cot at SARO (PHYSICS-20261108, SARO-COT); S47PhysicsDev.cpp.
 void AddPhysics(FS47DevEvents& E);
 // M6: what goes into SARO's walls, what stops one with nothing drawn, the street lamps' feet, and the views of Dale's window, the
 // substation and the lamps (SARO-CLIP, DALE-WINDOW, FENCES-INVISIBLE, STREETLAMPS-20261108); S47LooksDev.cpp.
 void AddLooks(FS47DevEvents& E);
 // M7 (Tom, 9 November): money, the stores list and the truck's upgrades in numbers (the loop money, upgrades, going out); S47EconomyDev.cpp.
 void AddEconomy(FS47DevEvents& E);
 // ALIEN-EYES (Tom, 9 November): the faint dot in every alien's eyes, each body at night at 5, 15, 40 and 55 m, by day, close up,
 // and switched off; S47EyeGlintDev.cpp. EyeGlintClear puts its body away when another line starts.
 void AddEyeGlint(FS47DevEvents& E);
 TFunction<void()> EyeGlintClear;
 // TRIPO-NEW (Tom's nine Tripo models of 9 November): each by day and night in the world, all nine in a row, the aliens' eyes close;
 // a stand-in where a private model is missing. S47TripoNewDev.cpp. TripoNewClear puts them away when another line starts.
 void AddTripoNew(FS47DevEvents& E);
 TFunction<void()> TripoNewClear;
 // TRIPO5-20261121 (Tom's five figures of the encounter sheets): each in SARO's yard by day and by night with the flashlight, and
 // all five in a row; S47Tripo5Dev.cpp. Tripo5Clear puts them away when another line starts.
 void AddTripo5(FS47DevEvents& E);
 TFunction<void()> Tripo5Clear;
 // SCEN-REDHILL-20261122: scenario M from F10, in "Scenarios after night 30 (J-N)": the red point from SARO's yard, the foot, the mist, the
 // stripe by daylight, each at its hour at the scenario's place (S47RedHillDev.cpp).
 void AddRedHill(FS47DevEvents& E);
 void AddHaulroad(FS47DevEvents& E); // SCEN-HAULROAD-20261122: "Scenarios", scenario N on the road south of Caliche (S47HaulroadDev.cpp)
 // T16 (Tom's test, 7 November): how far one gets from the farm every way on foot and at the wheel, and what stops it; the sky's
 // formations and preview, the highway both ways, the Pale One, each by the menu's own line and read back; S47ReachDev.cpp.
 void AddReach(FS47DevEvents& E);
 // PT-MOON, PT-ROCKS, PT-RANGE-FAR (Tom's test of d36, 9 November): the moon at its phases, by day and behind clouds, before and now;
 // the roadside rocks group by group from the road and from behind, before and now, with and without ray tracing; the far ranges
 // from the highway, wide and close. S47WorldFixesDev.cpp. WorldFixesClear gives the moon and the rocks back when another line starts.
 void AddWorldFixes(FS47DevEvents& E);
 TFunction<void()> WorldFixesClear;
 float SavedFov=-1; // the view's own while a World fixes line looks close
 // Tom's test of d36 at SARO: the ramp, walks, stop sign, hall, switches, Dale's light and records, before and after; S47SaroFixesDev.cpp.
 void AddSaroFixes(FS47DevEvents& E);
 // FARM-LIGHTS (Tom, 9 November): the barn's swinging bulb, the yard's lamp and the old house's lit room; S47FarmLightsDev.cpp.
 void AddFarmLights(FS47DevEvents& E);
 // TEXTURES-PHOTO-20261112 round two: "Photo textures 2 (M6)", each dressed surface before and after (S47PhotoTex2Dev.cpp).
 void AddPhotoTex2(FS47DevEvents& E);
 // FARM-GATE-20261109: "Farm gate (T)": the Jeep and the walker through the farm's open gate, both ways (S47FarmGateDev.cpp).
 void AddFarmGate(FS47DevEvents& E);
 // DREAD-20261110: "Dread sound (T)": the bought ground and each hit by itself, to set their levels by ear (S47DreadDev.cpp).
 void AddDread(FS47DevEvents& E);
 // SIDEBAND-20261113: "Sideband (music)": each band at a value, a flare of each tier, the 80 s night scene, the bus as a WAVE file (S47SidebandDev.cpp).
 void AddSideband(FS47DevEvents& E);
 // TV-CHANNEL-20261110: "Television (T)": the sign-off at any hour, something on the air near the sets, Dale's switch (S47TvDev.cpp).
 void AddTv(FS47DevEvents& E);
 // WEEKLY-CASE-20261109: "Week case (T)": start now, way out A to the morning, stop and clean (S47WeekCaseDev.cpp).
 void AddWeekCase(FS47DevEvents& E);
 void AddTownDay(FS47DevEvents& E); // NPC-DAY: "Town day (T)" (S47TownDayDev.cpp)
 void AddWorldLife(FS47DevEvents& E); // WORLD-LIFE-20261114, TOWN-HUMOUR-20261122: "World life (L)" (S47WorldLifeDev.cpp)
 void AddDossier(FS47DevEvents& E); // EVIDENCE-DOSSIER-20261113: "Evidence dossier (M3)": sample evidence for three files (S47DossierDev.cpp)
 void AddSiege(FS47DevEvents& E); // SCEN-SIEGE-20261122: "Scenarios J to N (after night 30)": scenario L, the siege (S47SiegeDev.cpp)
 void AddPump(FS47DevEvents& E); // SCEN-PUMP-20261122: "Scenarios after the month (J to N)", K the pump at the water (S47PumpDev.cpp)
 // Every event at a place from the list (S47EventPlaces), the one chosen on the menu or the draw's own (Tom, 8 November).
 void AddAnywhere(FS47DevEvents& E);
 void ToPlace(const FString& Id,double Off,double From,double To,TFunction<void()> Then,bool bNeedsDev=false);
 // The chosen place if it fits this need, else where the game's own draw puts it from here. Empty: nothing fits.
 FString ChoosePlace(const FS47PlaceNeed& Need) const;
 FString ChosenPlace;
 void GoReyes(const FString& Id,const FString& Say);
 void ToLandPlace(const FString& Id,double Off,double From,double To,TFunction<void(double,double)> Then,bool bNeedsDev=false);
 void StartHighway(bool bNorth,bool bFollow,bool bQuiet=false);
 void StartRoomLight();
 void StartDoor(const FString& Place,bool bLight);
 void StartPeek(const FString& Place);
 void StartFieldTest(int32 Test);
 void PlaceRoom(const FString& Place,TFunction<void()> Then);
 struct FWait { double Left=0; TFunction<void()> Fn; TFunction<bool()> Cond; TFunction<void()> Else; };
 TArray<FWait> Waiting;
 bool bLastOk=true;
 FString LastText;
 // ---- the night by its own rules ----
 void SetNatural(bool bOn);
 void StepNatural(double Dt);
 FString HoldFor() const;
 void ShowPanel(bool bShow);
 bool bNatural=false,bUnattended=false,bHold=true,bPanelWanted=false,bPanelFull=false,bFlagRead=false;
 bool bPanelTonight=false; // TONIGHT-20261201 (slice 8): the panel shows «I kveld» (FS47Rhythm::TonightText): off, short, full, tonight
 double Speed=1,SpeedUsed=1;
 // FLERNATT-LENGRE-20261120: one line per night of a natural run (what came, money, attention, takings, death), and
 // -S47NaturalUntil=N: an unattended run ends by itself, cleanly, once night N is summed up (a long run was cut by the wall clock).
 void StepNightSummary();
 int32 SummaryNight=0,SummaryCash=0,SummaryTaken=0,UntilNight=0;bool bSummaryDead=false;double ExitAt=0;
 // LOOP-CASH-20261123 (s47.dev.SummaryAfterReview, 1 = new, 0 = at once as before): the night's line waits for the session's own 08:00
 // step, so that the weekly sheet the turn charges is in the week it bills (0.9.193 wrote night 7 one frame before the week-1 sheet, so the
 // proof's week one had no sheet and week two two). It waits at most SummaryWaitMax real seconds (a held clock, no rules).
 static bool SummaryWaits(bool bOn,bool bLive,int32 Day,int32 NextReviewDay,double Waited){return bOn&&bLive&&Day>=NextReviewDay&&Waited<SummaryWaitMax;}
 static constexpr double SummaryWaitMax=3.;
 double SummaryWaitFrom=-1;
 // -S47NaturalStand=house|field|town|road (town: Caliche's street and the gas station's shop in turns every 90 game minutes; road: the truck idling on the highway, then rolling a short way, in turns): where the player stands each night from 21:00, as a player might choose to; nothing is started.
 void StepStand();
 FString StandPlace;
 int32 StandNight=0;
 // -S47NaturalStand=tour: through each night the player goes where a player would be (control room, Caliche, the wheel, the farm,
 // the open land), so that what fits each place can come by itself. Nothing is started or cleared.
 void StepTour();
 // -S47NaturalStand=town|road: Caliche's street and shop in turns, or the truck idling and rolling a short way; StepAreaLog writes
 // the player's place every 15 game minutes. GoLeg is the move the tour and the fixed stands share.
 void GoLeg(int32 To);
 void StepFixed();
 void StepAreaLog();
 FString StandLabel;int64 AreaLogKey=-1;
 // -S47NaturalCards=1: each evening the slot-1 card is run through the session as a player would (point, record, control, both
 // reels, register), so that a run over many nights shows what the card and the bearing slip said. Logs only.
 void StepCards();
 int32 CardsNight=0,CardsStage=0,CardsJob=-1,CardsTries=0;bool bCards=false;double CardsWait=0;
 // GAMEPLAY-LOOP-01: the job followed (by id), what kind (0 reference, 1 pulsar, 2 case test), when it began and last spoke, the
 // printer's older sheets and reel presses, tonight's refused case tests (line*10+test) and finished jobs, an instrument conclusion.
 FString CardsId,CardsConclusion;int32 CardsKind=0,CardsOlder=0;double CardsFrom=0,CardsSaid=0;TSet<int32> CardsRefused;TSet<FString> CardsDone;
 int32 TourNight=0,TourLeg=-1;
 double ScheduleHeld=0; // a line has set the Director's schedule by itself for this long
 FString Holding;
 TSharedPtr<SWidget> Panel;
 // ---- every line in turn, for a log: -S47DevSweep=/tmp/dir ----
 void StepSweep(double Dt);
 bool bSweepInit=false;
 FString SweepDir,SweepOnly;
 int32 SweepIndex=0,SweepGood=0,SweepBad=0;
 double SweepWait=0;
 bool bSweepPending=false;
 // ---- WORLD-04 (26 November): -S47World04Probe=/tmp/dir, the records front at 21:30, 23:30 and 23:49 and after a real Rest (S47World04Probe.cpp) ----
 void StepWorld04(double Dt);
 bool bW04Init=false,bW04Busy=false,bW04Rested=false,bW04Away=false,bW04Sim=false;
 FString W04Dir;
 int32 W04Step=0;
 double W04Wait=0;
};
