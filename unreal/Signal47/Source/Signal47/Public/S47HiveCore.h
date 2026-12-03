#pragma once

// HIVE-20261125 (Tom, 25 November: «Is it possible to make the AI aliens go through the events and scenarios in the game for all weeks so
// they make a plan and act accordingly, thinking like a mini-LLM alien hivemind, making the game different every time but still following
// the basic week 1-4 gradual reveal pattern»; and the same day: «the hive mind should log itself in game for testing purposes and
// possibility for self improvement»). Docs/Design/World/HIVE.md.
//
// The planner itself, as plain C++: no engine types but the integer names (int32, uint8, ...) and TCHAR, no allocation, no global state, no
// dice but the seed's. The game's side (S47Hive.h) fills the catalog from the code that already exists (the rhythm's events, the scenarios'
// own night rules, the agenda's pulls) and feeds what the plan says back into those systems as weights; a console harness
// (Tools/hive/harness) includes this same file and plays thirty-night months without the engine.
//
//   the catalog   FAct: one row for each thing that already exists: who fires it, when and where it can, how much it shows (Tier 1 to 4),
//                 what it is for (Intents), what it costs them (Risk) and what it does to the player (Attention, Fear, Evidence).
//   the mind      FMind, one a save: a temperament drawn from the seed (cautious, curious, bold), what the player does (FMemory), what
//                 has been shown and when, how much they think they have been noticed, and what they have learned works on this player
//                 (React: one number an act, one a tactic).
//   the plan      PlanNight: the week's phase sets the goals, a tactic is chosen by utility from the mind, then 2 to 6 acts are chosen and
//                 ordered quiet, hint, beat. Tier <= week (once a week, seldom, one tier ahead), never the same act two nights running,
//                 never an empty night, nothing while the crew is gone.
//   the feed      Boost: a factor on an act's chance tonight for the systems that already draw it. Never 0, never above BoostMax, a danger
//                 never above DangerMax, what the hive cannot plan always 1. Every gate of the systems themselves stays as it is.
//
// Same seed and same player behaviour: the same month. Another seed or another player: another month.
namespace S47HiveCore
{
 inline constexpr int32 MaxActs=160,MaxPlan=6,MinPlan=2,MaxFixed=4,TacticN=7,PhaseGone=4;
 // what an act is for (FAct::Intents, a mask)
 enum : uint8 { ISurvey=1,ISample=2,IListen=4,IRetrieve=8,IScare=16,ILure=32,IHide=64 };
 // where the player must be to notice it (FAct::Where, a mask)
 enum : uint8 { WSaro=1,WLand=2,WRoad=4,WTown=8,WAny=16 };
 enum : uint8 { LHint,LObservation,LPresence,LDanger };       // the rhythm's level
 enum : uint8 { RQuiet,RHint,RBeat };                         // an act's place in the night
 enum : uint8 { MCautious,MCurious,MBold };                   // the night's mood
 enum : uint8 { TWatchFar,TWorkStation,TWorkLand,TDrawOut,TTestOperator,TCoverTracks,TTakeKept }; // the tactics
 enum : uint8 { EPSurvey,EPSample,EPListen,EPRetrieve,EPLure };  // an emission's pattern, by what its act is for
 enum : uint8 { EHNone,EHCaught,EHFollowed,EHIgnored };          // what the player made of an emission
 enum : uint8 { SDirector,SNight,SIndoor,SSite,SSky,SHighway,STaken,SWeek,SScenario,SAttention,SAgenda,SOther }; // who fires it
 // why the plan is what it is (FPlan::Why, a mask; the game's side has the words)
 enum : uint32 { YHidesLit=1,YKeeps=2,YAway=4,YHome=8,YNoticed=16,YPhotographed=32,YProvoked=64,YQuiet=128,YYield=256,YForeshadow=512,
  YRest=1024,YAnswers=2048,YLearned=4096,YInvestigates=8192,YCallsDale=16384,YReplan=32768,YLureSignal=65536,YListens=131072,YMoreLure=262144 };
 inline constexpr uint32 YAll=YMoreLure*2u-1u; // every Y bit (a save's mask is read back within it; LURES-20261203 review)

 // ---- the knobs (Tom tunes these; HIVE.md lists them) ----
 inline constexpr float BoostBeat=2.f,BoostHint=1.6f,BoostQuiet=1.3f; // a planned act's chance tonight, times this
 inline constexpr float Urgent=1.4f,UrgentFromH=25.f;                 // nothing of the plan shown by 01:00: the rest of it times this
 inline constexpr float HoldOver=.75f;                                // an act two tiers or more above the week: held back
 inline constexpr float Rest=.7f;                                     // an act planned or shown last night and not planned tonight
 inline constexpr float BoostMax=2.8f,BoostMin=.5f,DangerMax=1.25f;   // the bounds, whatever the rest says
 inline constexpr float ForeshadowBase=.10f,ForeshadowBold=.12f;      // a night's chance of one act a tier ahead; at most one in six nights
 inline constexpr int32 ForeshadowGap=6,ForeshadowFromNight=3;
 inline constexpr float LearnRate=.35f,LearnK=.3f,TacticLearnK=.12f;  // how fast a reaction moves a belief, and how far a belief moves a score
 inline constexpr int32 LearnFrom=3;                                  // a belief counts in full from this many trials
 inline constexpr float IgnoresAt=.25f,ReactsAt=.7f,ForgetLow=.35f,ForgetHigh=.6f; // when a belief is said, and when it is let go
 inline constexpr float MemoryRate=.35f,NoticedKeep=.88f;
 inline constexpr int32 MaxReplans=2;
 inline constexpr float MoodTurn=.5f;                                 // how far a night's own turn can move the mood from the temperament
 inline constexpr int32 HeavyMax=2,DangerPlanMax=1;                   // a plan holds at most this many acts of tier 3 or 4, and this many dangers
 inline constexpr float AgainK=.35f;                                  // each time an act has been shown makes it this much less wanted again
 // the emissions (HIVE-SIGNALS-20261125): a planned act may leak a radio emission ahead of time, for the receiver at SARO to catch.
 // By the week (rows survey, sample, listener, retrieve): how often an act leaks, and how strong; no usable bearing in the first week.
 inline constexpr float EmitChance[4]={.5f,.65f,.8f,.9f},EmitStrength[4]={.2f,.45f,.65f,.9f};
 inline constexpr float EmitLeadMinH=.5f,EmitLeadMaxH=3.f,EmitFromH=18.5f; // half an hour to three hours ahead, never before dusk
 inline constexpr int32 EmitBearingFromPhase=1;                          // a bearing can be taken from week two
 inline constexpr float EmitListenShy=.7f,EmitListenBold=1.2f;           // from week three, with the player listening: a cautious mind fainter, another plainer
 inline constexpr float EmitCaughtK=1.25f;                               // an act whose emission the player caught comes this much more readily
 inline constexpr float EmitLearnK=.15f,LureBold=.45f,LureBoldChance=.3f; // what catching them moves the lure tactic by; how bold a mind lures by signal, and how often
 // LURES-20261203 (s47.hive.MoreLures, FMind::bMoreLures; owner 3 Dec: «more traps from the aliens over time, if they want to try to lure
 // the player / kidnapping»): the share of lure nights and lure acts rises by the week, inside the same plan. Week one none (the planner
 // never sends a lure in week one; these rows add nothing there), week two some, weeks three and four clearly more. Nothing is added to a
 // night: an extra lure night only marks the night's own plan as luring (its hook then asks the night's loud slots as every hook does),
 // and a lure act's worth replaces another act in the same count. Never on a calm night, a rest night, a night covering tracks, nor from
 // MoreLureLast + 1 (the finale and the cinema's night are the story's). Off (bMoreLures false): exactly as before.
 inline constexpr float MoreLureTactic[4]={0.f,.08f,.2f,.28f};  // the tactic "draw the operator out" worth this much more
 inline constexpr float MoreLureChance[4]={0.f,.2f,.4f,.5f};    // a night with no lure of the planner's own: sent one all the same
 inline constexpr float MoreLureActK[4]={1.f,1.1f,1.3f,1.45f};  // a lure act's worth (FAct::Intents has ILure)
 inline constexpr int32 MoreLureLast=27;
 // what each phase is after: rows survey, sample, listener, retrieve; columns survey, sample, listen, retrieve, scare, lure, hide
 inline constexpr float Goals[4][7]={
  {1.f,.2f,.3f,0.f,.25f,.35f,.5f},
  {.4f,1.f,.25f,0.f,.45f,.5f,.35f},
  {.3f,.35f,1.f,.3f,.55f,.35f,.3f},
  {.25f,.35f,.6f,1.f,.7f,.3f,.35f},
 };
 // what each tactic leans on: intents, where, and how much more risk it takes (rows as the tactics)
 struct FTactic{uint8 Intents,Where;float Risk;};
 inline constexpr FTactic Tactics[TacticN]={
  {ISurvey|ILure,WAny|WLand,-.2f},        // watch from afar
  {IListen|ISurvey,WSaro,0.f},            // work the station
  {ISample|ISurvey,WLand|WRoad,0.f},      // work the land
  {ILure,WAny|WLand|WRoad,.05f},          // draw the operator out
  {IScare,0,.25f},                        // test the operator (where the operator is)
  {IHide|ISurvey,WAny,-.3f},              // cover the tracks
  {IRetrieve|IListen,WSaro,.15f},         // take what is kept at the station
 };
 // each tactic's base worth by the phase (rows as the tactics)
 inline constexpr float TacticBase[TacticN][4]={
  {.5f,.2f,.15f,.1f},{.35f,.15f,.55f,.35f},{.25f,.6f,.2f,.3f},{.1f,.3f,.3f,.25f},{.05f,.25f,.35f,.45f},{.05f,.05f,.05f,.05f},{0.f,0.f,.4f,.6f},
 };

 struct FAct
 {
  const TCHAR* Id=nullptr;
  uint8 Source=SOther,Level=LHint,Tier=1,Intents=0,Where=WAny,Pull=255;
  bool bCrew=true,bPlannable=false,bFixed=false; // bFixed: its nights are its own (a scenario's, a schedule's): the hive plans around it
  int16 FromNight=1,ToNight=0,CoolMin=0,CoolMax=0,MinNights=0;
  float HourFrom=-1,HourTo=-1,PerNight=-1;
  float Risk=0,Attention=0,Fear=0,Evidence=0;
 };
 // what the code says of an event, before the hive reads it (the game's side fills one from FS47RhythmEvent)
 struct FRaw
 {
  const TCHAR* Id=nullptr;
  uint8 Source=SOther,Level=LHint,Pull=255;
  bool bSaroOnly=false,bDriving=false,bOnFoot=false,bOutdoors=false,bIndoors=false,bFixedTable=false;
  int16 FromNight=1,CoolMin=0,CoolMax=0,MinNights=0;
  float HourFrom=-1,HourTo=-1,PerNight=-1;
 };
 // The hive's reading of the ids it knows: how much it shows, what it is for, what it costs them, what it does. Intents 0: not theirs
 // (the world's own oddities, an authored night, a taking): catalogued, never planned.
 struct FNote{const TCHAR* Id;uint8 Tier,Intents;float Risk,Attention,Fear,Evidence;};
 inline constexpr FNote Notes[]={
  {TEXT("extra_pulse"),1,IListen,.05f,.3f,.1f,.2f},{TEXT("wrong_source"),1,IListen,.05f,.3f,.1f,.2f},
  {TEXT("time_disagreement"),1,IListen|IHide,.05f,.25f,.15f,.2f},{TEXT("duplicate_print"),1,IListen,.05f,.2f,.1f,.2f},
  {TEXT("unsigned_telex"),1,IListen|ILure,.1f,.3f,.15f,.2f},{TEXT("feeder_fault"),1,IListen|IHide,.1f,.3f,.15f,.15f},
  {TEXT("landing_trace"),2,ISurvey|ISample,.45f,.5f,.25f,.7f},{TEXT("s03_failure"),1,IListen|IHide,.1f,.35f,.15f,.15f},
  {TEXT("roof_steps"),1,ISurvey|IScare,.25f,.4f,.5f,.1f},{TEXT("empty_car"),1,ISurvey|ILure,.2f,.35f,.35f,.15f},
  {TEXT("flyover"),2,ISurvey,.35f,.5f,.35f,.35f},{TEXT("roomlight_return"),1,ISurvey|IHide,.15f,.3f,.35f,.05f},
  {TEXT("phone_one_ring"),1,IScare|IListen,.05f,.25f,.3f,0.f},{TEXT("printer_line"),1,IListen,.05f,.25f,.2f,.15f},
  {TEXT("rack_click"),1,ISurvey,.05f,.15f,.2f,0.f},{TEXT("radio_crackle"),1,IListen,.05f,.2f,.2f,.05f},
  {TEXT("service_door_open"),1,ISurvey,.2f,.35f,.4f,.1f},{TEXT("antenna_creak"),1,ISurvey|IListen,.15f,.25f,.3f,.05f},
  {TEXT("fence_tap"),1,ISurvey|ILure,.15f,.3f,.35f,.05f},{TEXT("night_hush"),1,IHide|IScare,.05f,.2f,.35f,0.f},
  {TEXT("roof_tick"),1,ISurvey|IScare,.1f,.2f,.3f,0.f},{TEXT("response_lights"),2,ILure|IListen,.35f,.55f,.3f,.4f},
  {TEXT("quiet_zone"),2,IHide|IListen,.2f,.4f,.3f,.3f},{TEXT("observer"),2,ISurvey|IListen,.5f,.6f,.55f,.5f},
  {TEXT("service_presence"),3,IListen|IScare,.7f,.7f,.8f,.5f},{TEXT("close_pass"),3,ISurvey|IScare,.7f,.8f,.7f,.7f},
  {TEXT("feeder_presence"),3,ISurvey|IScare,.65f,.7f,.75f,.5f},{TEXT("array_presence"),3,IListen|IScare,.65f,.7f,.75f,.5f},
  {TEXT("farm_lights"),1,ISurvey|ILure,.25f,.45f,.2f,.3f},{TEXT("town_lights"),1,ISurvey|ILure,.25f,.45f,.2f,.3f},
  {TEXT("door_visit"),3,IScare|IListen|IRetrieve,.75f,.8f,.9f,.4f},{TEXT("peek"),2,ISurvey|IScare,.5f,.55f,.65f,.35f},
  {TEXT("town_peek"),2,ISurvey|IScare,.5f,.5f,.6f,.35f},{TEXT("lit_room"),4,IScare|IRetrieve,.85f,.85f,.95f,.5f},
  {TEXT("site_visit"),3,ISample|IScare,.75f,.8f,.9f,.6f},{TEXT("field_visit"),3,ISample|IScare,.75f,.8f,.9f,.6f},
  {TEXT("highway_ufo"),3,ILure|ISurvey,.6f,.8f,.6f,.7f},{TEXT("sky_high"),1,ISurvey,.1f,.3f,.1f,.2f},
  {TEXT("car_dies"),2,ISample|IHide,.3f,.5f,.55f,.1f},{TEXT("clock_ahead"),2,ISample|IHide,.2f,.35f,.4f,.15f},
  {TEXT("cattle_ring"),2,ISample,.35f,.5f,.4f,.6f},{TEXT("landing"),4,IRetrieve|ISample,.8f,.85f,.6f,.9f},
  {TEXT("dogs_hush"),1,ISurvey|ISample,.05f,.2f,.3f,0.f},{TEXT("phone_empty"),1,IScare|IListen,.05f,.25f,.35f,0.f},
  {TEXT("carcass"),2,ISample,.4f,.55f,.5f,.8f},{TEXT("horizon_figure"),2,ISurvey,.4f,.55f,.5f,.4f},
  {TEXT("eyes_window"),3,ISurvey|IScare,.6f,.65f,.85f,.2f},{TEXT("beam_figure"),3,IScare|ISurvey,.6f,.7f,.8f,.4f},
  {TEXT("dish_lights"),2,IListen|ILure,.4f,.6f,.35f,.5f},{TEXT("road_glimpse"),2,ISample|IScare,.45f,.6f,.6f,.45f},
  {TEXT("town_blackout"),4,IRetrieve|IHide,.5f,.7f,.6f,.3f},{TEXT("array_burst"),1,IListen,.1f,.4f,.15f,.35f},
  {TEXT("hood_warm"),1,ISurvey,.15f,.25f,.3f,.1f},{TEXT("truck_tracks"),2,ISample,.3f,.4f,.3f,.55f},
  {TEXT("animals_flee"),1,ISample|ISurvey,.05f,.25f,.3f,.05f},{TEXT("car_light"),3,ILure|IScare,.7f,.75f,.85f,.4f},
  {TEXT("figure_near"),3,IScare|ISample,.75f,.8f,.9f,.5f},{TEXT("missing_person"),2,ISample,.3f,.4f,.4f,.4f},
  {TEXT("windmill_knock"),1,ISurvey|ILure,.1f,.3f,.35f,0.f},{TEXT("school_swing"),1,ISurvey|IScare,.1f,.3f,.4f,0.f},
  {TEXT("bay_door"),1,ISurvey,.15f,.3f,.35f,.05f},{TEXT("cairn_stones"),2,ISurvey|ILure,.25f,.4f,.3f,.45f},
  {TEXT("trough_birds"),2,ISample,.3f,.4f,.4f,.5f},{TEXT("grey_errand"),1,ISurvey,.35f,.45f,.35f,.3f},
  {TEXT("cb_echo"),3,ILure|IScare,.5f,.6f,.8f,.2f},{TEXT("hitchhiker"),3,ILure|ISample,.6f,.7f,.8f,.3f},
  {TEXT("unease"),1,IScare,0.f,.1f,.3f,0.f},
  // not theirs, or not the hive's to move: the world's own oddities, the authored nights, a taking (only ever FS47Taken::Gate's), the schedules
  {TEXT("humor"),1,0,0.f,.3f,0.f,0.f},{TEXT("stranded_rv"),1,0,0.f,.3f,.1f,0.f},{TEXT("cinema_film"),1,0,0.f,.3f,.2f,.1f},
  {TEXT("room6_tv"),1,0,0.f,.3f,.3f,.1f},{TEXT("am_caller"),1,0,0.f,.3f,.2f,0.f},{TEXT("cb_stranded"),1,0,0.f,.4f,.2f,0.f},
  {TEXT("road_flare"),1,0,0.f,.4f,.2f,.1f},{TEXT("shack_lamp"),1,0,0.f,.3f,.2f,0.f},{TEXT("house_lit"),1,0,0.f,.3f,.2f,0.f},
  {TEXT("cemetery_lamp"),1,0,0.f,.3f,.3f,0.f},{TEXT("dust_devil"),1,0,0.f,.3f,.2f,0.f},{TEXT("mine_knock"),2,0,0.f,.4f,.4f,0.f},
  {TEXT("mystery"),1,0,0.f,.4f,.2f,.2f},{TEXT("big_night"),3,0,.7f,.9f,.8f,.6f},{TEXT("week_case"),3,0,.6f,.8f,.7f,.6f},
  {TEXT("taken"),4,0,1.f,1.f,1.f,.6f},
  // theirs, on their own written-out schedules (never planned: bFixed)
  {TEXT("dusk_orb"),1,ISurvey|IListen,.3f,.5f,.3f,.4f},{TEXT("sky_formation"),1,ISurvey,.1f,.4f,.1f,.3f},
 };

 inline float Min2(float A,float B){return A<B?A:B;}
 inline float Max2(float A,float B){return A>B?A:B;}
 inline float Clamp01(float V){return V<0?0:V>1?1:V;}
 inline float ClampF(float V,float A,float B){return V<A?A:V>B?B:V;}
 inline bool SameId(const TCHAR* A,const TCHAR* B){if(!A||!B)return false;while(*A&&*A==*B){++A;++B;}return *A==*B;}
 inline uint32 Mix(uint32 V){V^=V>>16;V*=0x7feb352du;V^=V>>15;V*=0x846ca68bu;return V^(V>>16);}
 // 0 to 1, always the same for this seed, night and purpose (as FS47NightRhythm::Roll, with the hive's own salt in it)
 inline float Roll(int32 Seed,int32 Night,uint32 Salt){return float(Mix(uint32(Seed)^Mix(uint32(Night)+0x48495645u)^Mix(Salt+0x9e3779b9u))%100000u)/100000.f;}
 // the agenda's pull (ES47AgendaPull as a number) as what it is for; 0 for none
 inline uint8 IntentsOfPull(uint8 Pull)
 {
  switch(Pull)
  {
  case 0:return ISurvey;case 1:return ISurvey|IScare;case 2:return ISurvey;case 3:return ISurvey|ILure;case 4:return ISample;case 5:return ISample;
  case 6:return IListen;case 7:return IListen|IScare;case 8:return IRetrieve;case 9:return ISample;case 10:return ISurvey;case 11:return ISurvey|IListen;
  default:return 0;
  }
 }
 // An event of the rhythm as the hive reads it: the code's own facts kept, the hive's reading from Notes, or for an id Notes does not
 // know (an event added later) from its level and its pull.
 inline FAct ActOf(const FRaw& R)
 {
  FAct A;
  A.Id=R.Id;A.Source=R.Source;A.Level=R.Level;A.Pull=R.Pull;A.bFixed=R.bFixedTable;
  A.FromNight=R.FromNight;A.CoolMin=R.CoolMin;A.CoolMax=R.CoolMax;A.MinNights=R.MinNights;A.HourFrom=R.HourFrom;A.HourTo=R.HourTo;A.PerNight=R.PerNight;
  A.Where=R.bSaroOnly?uint8(WSaro):R.bDriving?uint8(WRoad):R.bOnFoot?uint8(WLand):R.bOutdoors?uint8(WLand|WSaro):R.bIndoors?uint8(WSaro|WTown):uint8(WAny);
  const FNote* N=nullptr;
  for(const FNote& One:Notes)if(SameId(One.Id,R.Id)){N=&One;break;}
  if(N){A.Tier=N->Tier;A.Intents=N->Intents;A.Risk=N->Risk;A.Attention=N->Attention;A.Fear=N->Fear;A.Evidence=N->Evidence;}
  else
  {
   A.Tier=R.Level==LHint?1:R.Level==LObservation?2:3;A.Intents=IntentsOfPull(R.Pull);
   A.Risk=R.Level==LHint?.1f:R.Level==LObservation?.3f:R.Level==LPresence?.6f:.75f;A.Attention=.3f+.15f*float(R.Level);A.Fear=.2f+.2f*float(R.Level);A.Evidence=.1f+.15f*float(R.Level);
  }
  A.bCrew=A.Intents!=0;
  A.bPlannable=A.Intents!=0&&!A.bFixed&&A.Source!=STaken&&A.Source!=SWeek;
  return A;
 }

 // ---- the mind ----
 // What the player does, each 0 to 1, moving a little every night (MemoryRate).
 struct FMemory{float AtSaro=.5f,Away=.5f,HidesLit=0,Photographs=0,Provokes=0,KeepsOriginals=0,Investigates=0,CallsDale=0,Answers=0,Listens=0;};
 // Tonight's count of the same, before it is taken into the memory (EndNight).
 struct FTonight{float SaroSeconds=0,AwaySeconds=0,LitSeconds=0,Provoke=0,Listen=0;int32 Caught=0,Followed=0,Photos=0,Investigates=0,Calls=0,Answers=0,Held=0,Sabotages=0,Taken=0,Kept=0;};
 struct FPlan
 {
  int32 Night=0;
  uint8 Phase=0,Mood=0,Tactic=0,Count=0,FixedCount=0,Replans=0;
  int16 Act[MaxPlan]={-1,-1,-1,-1,-1,-1};uint8 Role[MaxPlan]={};bool bShown[MaxPlan]={};
  int16 Fixed[MaxFixed]={-1,-1,-1,-1};
  int16 Foreshadow=-1; // the act a tier ahead of the week, or none
  bool bLure=false;    // HIVE-SIGNALS: tonight an emission is sent out on purpose, to draw the operator (Emissions' last slot)
  uint8 EmitHeard[MaxPlan+1]={}; // what the player made of each slot's emission (EHNone, EHCaught, EHFollowed, EHIgnored)
  uint32 Why=0;
 };
 struct FMind
 {
  int32 Seed=0;
  float Cautious=.34f,Curious=.33f,Bold=.33f;
  FMemory Mem;FTonight Now;
  float Noticed=0;
  int16 LastShown[MaxActs]={},LastPlanned[MaxActs]={};uint8 Times[MaxActs]={};
  // what they have learned of this player: a reaction 0 (ignored) to 1 (it worked) an act and a tactic, and what has been said of it
  float React[MaxActs]={};uint8 Trials[MaxActs]={},Belief[MaxActs]={}; // Belief: 0 none, 1 the operator ignores it, 2 the operator reacts to it
  float TacticReact[TacticN]={};uint8 TacticTrials[TacticN]={};
  float EmitReact=.5f;uint8 EmitTrials=0; // HIVE-SIGNALS: whether this player catches and follows their emissions
  FPlan Plan;
  uint8 LastTactic=255,TacticRun=0;
  int32 ForeshadowNight=0,TakenNight=0;
  bool bLearn=true; // what worked on this player moves the scores (the game's s47.alien.HiveLearn); the beliefs are kept either way
  bool bMoreLures=false; // LURES-20261203: the game's s47.hive.MoreLures, set before each plan (Reset clears it: the harness as before)
 };
 // A fresh mind for a seed: the temperament is the seed's, one trait usually the plain leader.
 inline void Reset(FMind& M,int32 Seed)
 {
  M=FMind();M.Seed=Seed;
  float A=.2f+Roll(Seed,0,0x544d5031u),B=.2f+Roll(Seed,0,0x544d5032u),C=.2f+Roll(Seed,0,0x544d5033u);
  A*=A;B*=B;C*=C;
  const float S=A+B+C;
  M.Cautious=A/S;M.Curious=B/S;M.Bold=C/S;
  for(int32 I=0;I<MaxActs;++I)M.React[I]=.5f;
  for(int32 I=0;I<TacticN;++I)M.TacticReact[I]=.5f;
 }
 inline int32 CapOf(uint8 Phase){return Phase>=PhaseGone?0:int32(Phase)+1;}
 // The memory as it stands with tonight in it (a replan in the night reads this; the evening's plan reads the memory itself).
 inline FMemory View(const FMind& M)
 {
  FMemory V=M.Mem;const FTonight& T=M.Now;
  const float Dark=T.SaroSeconds+T.AwaySeconds;
  if(Dark>60.f){const float S=T.SaroSeconds/Dark;V.AtSaro+=MemoryRate*(S-V.AtSaro);V.Away+=MemoryRate*(1.f-S-V.Away);}
  if(T.Held>0)V.HidesLit+=MemoryRate*(1.f-V.HidesLit);
  if(T.Photos>0)V.Photographs+=MemoryRate*(Min2(1.f,float(T.Photos)*.5f)-V.Photographs);
  if(T.Provoke>0)V.Provokes+=MemoryRate*(Min2(1.f,T.Provoke/12.f)-V.Provokes);
  if(T.Kept>0)V.KeepsOriginals=Max2(V.KeepsOriginals,Min2(1.f,float(T.Kept)/3.f));
  if(T.Listen>0)V.Listens+=MemoryRate*(Min2(1.f,T.Listen/10.f)-V.Listens);
  return V;
 }
 // How likely the player is where an act shows itself.
 inline float ReachOf(uint8 Where,const FMemory& V)
 {
  float R=0;
  if(Where&WAny)R=1.f;
  if(Where&WSaro)R=Max2(R,.3f+.7f*V.AtSaro);
  if(Where&WLand)R=Max2(R,.25f+.75f*V.Away);
  if(Where&WRoad)R=Max2(R,.45f+.4f*V.Away);
  if(Where&WTown)R=Max2(R,.25f+.5f*V.Away);
  return R;
 }
 inline void NoteShown(FMind& M,int32 I,int32 Night)
 {
  if(I<0||I>=MaxActs)return;
  M.LastShown[I]=int16(Night);if(M.Times[I]<250)++M.Times[I];
  if(M.Plan.Night==Night)for(int32 K=0;K<M.Plan.Count;++K)if(M.Plan.Act[K]==I)M.Plan.bShown[K]=true;
 }
 // What came of an act the player could have noticed: Score 0 (ignored) to 1 (it worked: looked, photographed, went to it, fled, called).
 // Moves the act's number and tonight's tactic's. True when what they believe of the act changed (the game says it in the log).
 inline bool NoteOutcome(FMind& M,int32 I,float Score)
 {
  if(I<0||I>=MaxActs)return false;
  const float S=Clamp01(Score);
  M.React[I]=M.Trials[I]==0?S:M.React[I]+LearnRate*(S-M.React[I]);if(M.Trials[I]<250)++M.Trials[I];
  const uint8 T=M.Plan.Tactic;
  if(T<TacticN){M.TacticReact[T]=M.TacticTrials[T]==0?.5f+.5f*(S-.5f):M.TacticReact[T]+LearnRate*.5f*(S-M.TacticReact[T]);if(M.TacticTrials[T]<250)++M.TacticTrials[T];}
  const uint8 Was=M.Belief[I];uint8 Is=Was;
  if(M.Trials[I]>=LearnFrom)
  {
   if(M.React[I]<=IgnoresAt)Is=1;else if(M.React[I]>=ReactsAt)Is=2;
   else if((Was==1&&M.React[I]>ForgetLow)||(Was==2&&M.React[I]<ForgetHigh))Is=0;
  }
  M.Belief[I]=Is;
  return Is!=Was;
 }
 // What a belief does to an act's score: 1 with nothing learned, never outside 1 +/- LearnK.
 inline float LearnOf(const FMind& M,int32 I)
 {
  if(!M.bLearn)return 1.f;
  const float K=Min2(1.f,float(M.Trials[I])/float(LearnFrom));
  return ClampF(1.f+LearnK*K*(M.React[I]-.5f)*2.f,1.f-LearnK,1.f+LearnK);
 }
 // The night is over: tonight's count into the memory, and how much they think they were noticed.
 inline void EndNight(FMind& M,const FAct* A,int32 N)
 {
  const FTonight T=M.Now;FMemory& V=M.Mem;
  const float Dark=T.SaroSeconds+T.AwaySeconds;
  if(Dark>60.f){const float S=T.SaroSeconds/Dark;V.AtSaro+=MemoryRate*(S-V.AtSaro);V.Away+=MemoryRate*(1.f-S-V.Away);}
  const float Lit=Dark>60.f?T.LitSeconds/Dark:0.f;
  V.HidesLit+=MemoryRate*((T.Held>0?1.f:Lit>.8f?.35f:0.f)-V.HidesLit);
  V.Photographs+=MemoryRate*(Min2(1.f,float(T.Photos)*.5f)-V.Photographs);
  V.Provokes+=MemoryRate*(Min2(1.f,T.Provoke/12.f)-V.Provokes);
  V.Investigates+=MemoryRate*(Min2(1.f,float(T.Investigates)*.5f)-V.Investigates);
  V.CallsDale+=MemoryRate*(Min2(1.f,float(T.Calls)*.5f)-V.CallsDale);
  V.Answers+=MemoryRate*(Min2(1.f,float(T.Answers))-V.Answers);
  V.KeepsOriginals=Min2(1.f,float(T.Kept)/3.f);
  V.Listens+=MemoryRate*(Min2(1.f,T.Listen/10.f)-V.Listens);
  float Seen=0;
  for(int32 K=0;K<M.Plan.Count;++K){const int32 I=M.Plan.Act[K];if(I>=0&&I<N&&M.Plan.bShown[K])Seen+=A[I].Evidence*.06f;}
  M.Noticed=Clamp01(M.Noticed*NoticedKeep+Seen+float(T.Photos)*.08f+Min2(T.Provoke,20.f)*.008f);
  if(T.Taken>0)M.TakenNight=M.Plan.Night;
  M.Now=FTonight();
 }

 // ---- the plan ----
 // Tonight's plan into M.Plan. On: for each act, whether a fixed one (a scenario's, by its own night rule) is on tonight; may be null.
 // bReplan: something big happened in the night: what is already shown stays, the rest is thought over with tonight in mind.
 inline void PlanNight(const FAct* A,int32 N,FMind& M,int32 Night,uint8 Phase,bool bQuiet,const bool* On,bool bReplan=false,uint32 WhyAdd=0)
 {
  if(N>MaxActs)N=MaxActs;
  const FPlan Old=M.Plan;
  FPlan P;P.Night=Night;P.Phase=Phase;
  bReplan=bReplan&&Old.Night==Night;
  if(bReplan)P.Replans=uint8(Old.Replans+1);
  // the fixtures: what is on tonight by its own rule, theirs or not
  bool bCryptidOut=false;
  if(On)for(int32 I=0;I<N;++I)if(A[I].bFixed&&On[I])
  {
   if(P.FixedCount<MaxFixed)P.Fixed[P.FixedCount++]=int16(I);
   if(!A[I].bCrew&&(A[I].Where&(WLand|WRoad)))bCryptidOut=true;
  }
  if(Phase>=PhaseGone){M.Plan=P;return;} // the crew is gone: nothing of theirs is planned
  const FMemory V=bReplan?View(M):M.Mem;
  const bool bRest=M.TakenNight>0&&Night-M.TakenNight<=1; // the sample is taken: they never take more than they need
  const uint32 NightSalt=uint32(P.Replans)*0x1000u;
  // the mood: the temperament, moved by what has happened, with the night's own small turn
  {
   const float C=M.Cautious+.45f*M.Noticed+.2f*V.Photographs+(bRest?.3f:0.f)+(Roll(M.Seed,Night,0x4d4f4f31u+NightSalt)-.5f)*MoodTurn;
   const float Q=M.Curious+.3f*V.Answers+.2f*V.Investigates+(Phase==0?.15f:Phase==2?.1f:0.f)+(Roll(M.Seed,Night,0x4d4f4f32u+NightSalt)-.5f)*MoodTurn;
   const float B=M.Bold+.35f*V.Provokes+(Phase==3?.2f:Phase==1?.05f:0.f)+(Roll(M.Seed,Night,0x4d4f4f33u+NightSalt)-.5f)*MoodTurn;
   P.Mood=C>=Q&&C>=B?uint8(MCautious):Q>=B?uint8(MCurious):uint8(MBold);
  }
  // the tactic: each one's worth from the phase, the temperament, the memory and what has worked; the best one
  {
   float U[TacticN];
   U[TWatchFar]=TacticBase[TWatchFar][Phase]+.5f*M.Cautious+.2f*M.Noticed;
   U[TWorkStation]=TacticBase[TWorkStation][Phase]+.35f*V.AtSaro+.15f*M.Curious+(Phase>=2?.15f*V.Listens:0.f);
   U[TWorkLand]=(TacticBase[TWorkLand][Phase]+.25f*V.Away*(M.Bold+M.Curious)+.25f*V.AtSaro*M.Cautious)*(bCryptidOut?.6f:1.f);
   U[TDrawOut]=TacticBase[TDrawOut][Phase]+.5f*V.HidesLit*(1.f-M.Cautious)+.25f*V.AtSaro*M.Curious+.2f*V.Answers+(Phase>=2?.15f*V.Listens:0.f)
    +(M.bLearn&&M.EmitTrials>=2?EmitLearnK*(M.EmitReact-.5f)*2.f:0.f); // (a player who catches their emissions is worth luring by them)
   if(M.bMoreLures&&Night<=MoreLureLast)U[TDrawOut]+=MoreLureTactic[Phase]; // LURES-20261203: drawing out is worth more as the weeks go
   U[TTestOperator]=TacticBase[TTestOperator][Phase]+.45f*M.Bold+.35f*V.Provokes+.2f*V.Photographs*M.Bold-.3f*M.Cautious;
   U[TCoverTracks]=TacticBase[TCoverTracks][Phase]+.55f*M.Noticed*(M.Cautious+.3f)+.3f*V.Photographs*M.Cautious+(bRest?.6f:0.f);
   U[TTakeKept]=Phase>=2?TacticBase[TTakeKept][Phase]*(.3f+.7f*V.KeepsOriginals)+.25f*V.HidesLit*M.Bold:-1.f;
   int32 Best=0;
   for(int32 T=0;T<TacticN;++T)
   {
    if(U[T]<0)continue;
    U[T]+=(Roll(M.Seed,Night,0x54414300u+uint32(T)+NightSalt)-.5f)*.25f;
    if(M.bLearn)U[T]+=TacticLearnK*Min2(1.f,float(M.TacticTrials[T])/float(LearnFrom))*(M.TacticReact[T]-.5f)*2.f; // what has worked on this player
    if(M.LastTactic==T)U[T]+=M.TacticRun>=2?-.2f:.05f; // a little inertia, then a change
    if(U[T]>U[Best]||U[Best]<0)Best=T;
   }
   if(bReplan&&(WhyAdd&YRest))Best=TCoverTracks;
   P.Tactic=uint8(Best);
  }
  const FTactic& Tac=Tactics[P.Tactic];
  // a mind that is drawing the operator out sends a signal to be found; a bold one does it now and then whatever the tactic
  P.bLure=Phase>=1&&!bQuiet&&!bRest&&((P.Tactic==TDrawOut&&P.Mood!=MCautious)||(P.Mood==MBold&&M.Bold>=LureBold&&Roll(M.Seed,Night,0x4c555249u)<LureBoldChance));
  // LURES-20261203: by the week, a night the planner sends none may lure all the same (the night's own roll: a replan says the same)
  if(M.bMoreLures&&!P.bLure&&Phase>=1&&Night<=MoreLureLast&&!bQuiet&&!bRest&&P.Tactic!=TCoverTracks&&!(bReplan&&(WhyAdd&YRest))
   &&Roll(M.Seed,Night,0x4d4c5552u)<MoreLureChance[Phase]){P.bLure=true;P.Why|=YMoreLure;}
  const uint8 TacWhere=P.Tactic==TTestOperator?(V.AtSaro>=V.Away?uint8(WSaro):uint8(WLand|WRoad)):Tac.Where;
  // the cap: tier <= week; a calm night, a night after a taking and covering tracks hold lower
  const int32 Cap=CapOf(Phase);
  int32 CapNow=Cap;
  if(P.Tactic==TCoverTracks||bRest)CapNow=Cap>1?Cap-1:1;
  if(bQuiet||(bReplan&&(WhyAdd&YRest)))CapNow=1;
  bool bAhead=false;
  if(!bQuiet&&!bRest&&!bReplan&&Cap<4&&Night>=ForeshadowFromNight&&P.Tactic!=TCoverTracks&&P.Mood!=MCautious&&(M.ForeshadowNight<=0||Night-M.ForeshadowNight>=ForeshadowGap))
   bAhead=Roll(M.Seed,Night,0x41484541u)<ForeshadowBase+ForeshadowBold*M.Bold;
  // how many: more as the weeks go and for a bold mind, fewer for a cautious one; a calm night the least
  int32 Want=MinPlan;
  if(!bQuiet)
  {
   const float Intensity=.2f+.2f*float(Phase)+.25f*M.Bold-.2f*M.Cautious-(P.Mood==MCautious?.1f:0.f)+(Roll(M.Seed,Night,0x434f554eu)-.5f)*.35f;
   Want=MinPlan+int32(Clamp01(Intensity)*float(MaxPlan-MinPlan)+.5f);
   if(Want>MaxPlan)Want=MaxPlan;
  }
  // each act's worth tonight (0: not tonight)
  float U[MaxActs];bool bCool[MaxActs];
  const float RiskTol=(P.Mood==MCautious?.35f:P.Mood==MCurious?.6f:.9f)+Tac.Risk-.3f*M.Noticed*M.Cautious;
  for(int32 I=0;I<N;++I)
  {
   const FAct& X=A[I];U[I]=0;bCool[I]=false;
   if(!X.bPlannable||!X.bCrew||Night<X.FromNight||(X.ToNight>0&&Night>X.ToNight))continue;
   if(M.LastPlanned[I]>0&&M.LastPlanned[I]==Night-1)continue; // never the same act two nights running
   if(M.LastShown[I]>0&&M.LastShown[I]==Night-1)continue;
   if(M.LastShown[I]>0&&M.LastShown[I]==Night&&!bReplan)continue;
   if(M.LastShown[I]>0&&Night-M.LastShown[I]<=(X.MinNights>X.CoolMin?X.MinNights:X.CoolMin))bCool[I]=true; // its own rule would hold it anyway
   float Fit=.08f;
   for(int32 B=0;B<7;++B)if(X.Intents&(1<<B))Fit=Max2(Fit,Goals[Phase][B]);
   const float TacFit=1.f+((X.Intents&Tac.Intents)?.8f:0.f)+((X.Where&TacWhere)?.6f:(X.Where&WAny)?.3f:0.f);
   const float RiskK=X.Risk<=RiskTol?1.f:Max2(.15f,1.f-2.f*(X.Risk-RiskTol));
   const float Since=float(Night-(M.LastPlanned[I]>M.LastShown[I]?M.LastPlanned[I]:M.LastShown[I]));
   const float Fresh=(M.LastShown[I]<=0&&M.LastPlanned[I]<=0?1.35f:Min2(1.2f,.3f+.12f*Since))/(1.f+AgainK*float(M.Times[I]));
   const float Exec=X.PerNight<0?.8f:ClampF(.35f+X.PerNight*1.3f,.35f,1.f);
   U[I]=Fit*TacFit*RiskK*Fresh*ReachOf(X.Where,V)*Exec*LearnOf(M,I)*(.85f+.3f*Roll(M.Seed,Night,0x41435400u+uint32(I)*7u+NightSalt));
   if(M.bMoreLures&&(X.Intents&ILure)&&Night<=MoreLureLast)U[I]*=MoreLureActK[Phase]; // LURES-20261203: a lure act in place of another
  }
  // choose: what is already shown stays (a replan); one a tier ahead on such a night; the beat; then the rest, no two of one pull alike
  int32 Chosen[MaxPlan];float ChosenU[MaxPlan];int32 Count=0;int32 PullSeen[16]={};int32 Heavy=0,Dangers=0;
  const auto Take=[&](int32 I,float Worth){Chosen[Count]=I;ChosenU[Count]=Worth;++Count;if(A[I].Pull<16)++PullSeen[A[I].Pull];Heavy+=A[I].Tier>=3?1:0;Dangers+=A[I].Level==LDanger?1:0;U[I]=0;};
  if(bReplan)for(int32 K=0;K<Old.Count&&Count<MaxPlan;++K)if(Old.bShown[K]&&Old.Act[K]>=0&&Old.Act[K]<N){Take(Old.Act[K],1e9f);P.bShown[Count-1]=true;}
  if(Want<Count)Want=Count;
  if(Want<MinPlan)Want=MinPlan;
  const auto Best=[&](int32 TierMin,int32 TierMax,bool bCooling,float CapK,float UnderK)->int32
  {
   int32 At=-1;float Top=0;
   for(int32 I=0;I<N;++I)
   {
    if(U[I]<=0||A[I].Tier<TierMin||A[I].Tier>TierMax||(bCool[I]&&!bCooling))continue;
    if((A[I].Tier>=3&&Heavy>=HeavyMax)||(A[I].Level==LDanger&&Dangers>=DangerPlanMax))continue; // one beat and its shadow, not a heap
    float W=U[I]*(A[I].Tier==TierMax?CapK:A[I].Tier==TierMax-1?UnderK:.6f);
    if(A[I].Pull<16)for(int32 S=0;S<PullSeen[A[I].Pull];++S)W*=.5f;
    if(W>Top){Top=W;At=I;}
   }
   return At;
  };
  if(bAhead&&Count<Want)
  {
   const int32 I=Best(Cap+1,Cap+1,false,1.f,1.f);
   if(I>=0){P.Foreshadow=int16(I);Take(I,U[I]);P.Why|=YForeshadow;}
  }
  const bool bLow=P.Mood==MCautious||P.Tactic==TCoverTracks||P.Tactic==TWatchFar;
  if(P.Foreshadow<0&&Count<Want){const int32 I=Best(1,CapNow,false,bLow?1.f:1.6f,bLow?1.3f:1.f);if(I>=0)Take(I,U[I]);}
  for(int32 Pass=0;Pass<2&&Count<Want;++Pass)while(Count<Want)
  {
   const int32 I=Best(1,CapNow,Pass==1,1.f,1.f); // (the second pass lets in what its own cooldown would hold: better a thin plan than none)
   if(I<0)break;
   Take(I,U[I]);
  }
  // one of them at least where this player usually is, so that the night is not empty for them
  {
   bool bNear=false;
   for(int32 K=0;K<Count;++K)bNear|=ReachOf(A[Chosen[K]].Where,V)>=.6f;
   if(!bNear&&Count>0)
   {
    int32 At=-1;float Top=0;
    for(int32 I=0;I<N;++I)if(U[I]>Top&&A[I].Tier<=CapNow&&A[I].Tier<3&&ReachOf(A[I].Where,V)>=.6f){Top=U[I];At=I;}
    int32 Low=-1;
    for(int32 K=0;K<Count;++K)if(!P.bShown[K]&&Chosen[K]!=P.Foreshadow&&(Low<0||ChosenU[K]<ChosenU[Low]))Low=K;
    if(At>=0&&Low>=0){if(Count<MaxPlan&&Count<Want+1)Take(At,U[At]);else{Chosen[Low]=At;ChosenU[Low]=U[At];U[At]=0;}}
   }
  }
  // the order: quiet, hint, beat (the lowest tiers first; the highest tier, the best of them, last)
  for(int32 K=1;K<Count;++K)for(int32 J=K;J>0;--J)
  {
   const FAct& L=A[Chosen[J-1]];const FAct& R=A[Chosen[J]];
   const bool bSwap=L.Tier>R.Tier||(L.Tier==R.Tier&&ChosenU[J-1]>ChosenU[J]);
   if(!bSwap)break;
   const int32 T=Chosen[J-1];Chosen[J-1]=Chosen[J];Chosen[J]=T;const float F=ChosenU[J-1];ChosenU[J-1]=ChosenU[J];ChosenU[J]=F;
  }
  P.Count=uint8(Count);
  const int32 Quiet=(Count-1)/2;
  for(int32 K=0;K<Count;++K)
  {
   P.Act[K]=int16(Chosen[K]);P.Role[K]=K==Count-1?uint8(RBeat):K<Quiet?uint8(RQuiet):uint8(RHint);
   P.bShown[K]=bReplan&&M.LastShown[Chosen[K]]==Night;
   M.LastPlanned[Chosen[K]]=int16(Night);
   if(M.Belief[Chosen[K]]==2)P.Why|=YLearned;
  }
  if(P.Foreshadow>=0)M.ForeshadowNight=Night;
  // why, for the log
  if(bQuiet)P.Why|=YQuiet;
  if(bRest)P.Why|=YRest;
  if(bCryptidOut)P.Why|=YYield;
  if(V.HidesLit>.3f&&(P.Tactic==TDrawOut||P.Tactic==TTakeKept||P.Tactic==TWorkLand))P.Why|=YHidesLit;
  if(V.KeepsOriginals>.3f&&Phase>=2&&(P.Tactic==TTakeKept||P.Tactic==TWorkStation))P.Why|=YKeeps;
  if(V.Away>.6f&&(P.Tactic==TWorkLand||P.Tactic==TTestOperator||P.Tactic==TWatchFar))P.Why|=YAway;
  if(V.AtSaro>.6f&&(P.Tactic==TWorkStation||P.Tactic==TDrawOut||P.Tactic==TTestOperator||P.Tactic==TWorkLand))P.Why|=YHome;
  if(M.Noticed>.35f&&(P.Tactic==TCoverTracks||P.Tactic==TWatchFar||P.Mood==MCautious))P.Why|=YNoticed;
  if(V.Photographs>.3f&&(P.Tactic==TCoverTracks||P.Tactic==TTestOperator))P.Why|=YPhotographed;
  if(V.Provokes>.3f&&P.Tactic==TTestOperator)P.Why|=YProvoked;
  if(V.Answers>.3f&&P.Tactic==TDrawOut)P.Why|=YAnswers;
  if(P.bLure)P.Why|=YLureSignal;
  if(V.Listens>.3f&&Phase>=2&&(P.Tactic==TDrawOut||P.Tactic==TWorkStation||P.Tactic==TTakeKept))P.Why|=YListens;
  if(V.Investigates>.4f&&P.Tactic==TWorkLand)P.Why|=YInvestigates;
  for(int32 T=0;T<TacticN;++T)if(T==P.Tactic&&M.TacticTrials[T]>=LearnFrom&&M.TacticReact[T]>=.6f)P.Why|=YLearned;
  P.Why|=WhyAdd;
  if(bReplan)P.Why|=YReplan;
  else{M.TacticRun=M.LastTactic==P.Tactic?uint8(M.TacticRun+1):uint8(0);M.LastTactic=P.Tactic;}
  // REVIEW5-20261125: a replan keeps what the player made of an emission whose act stays (in whatever slot it now has; its emission is
  // the act's own draw, the same), so a caught one still leads to its act and is not caught a second time; the lure's, while it lures
  if(bReplan)
  {
   for(int32 K=0;K<P.Count;++K)for(int32 J=0;J<Old.Count;++J)if(Old.Act[J]>=0&&Old.Act[J]==P.Act[K]){P.EmitHeard[K]=Old.EmitHeard[J];break;}
   if(P.bLure&&Old.bLure)P.EmitHeard[MaxPlan]=Old.EmitHeard[MaxPlan];
  }
  M.Plan=P;
 }
 // Something big happened in the night (a taking, a visit held off with the lights on, a photograph): the rest of the plan thought over,
 // at most MaxReplans times a night. False: not replanned (no plan tonight, or often enough already).
 inline bool Replan(const FAct* A,int32 N,FMind& M,int32 Night,uint8 Phase,bool bQuiet,const bool* On,uint32 Why)
 {
  if(M.Plan.Night!=Night||M.Plan.Replans>=MaxReplans||Phase>=PhaseGone)return false;
  PlanNight(A,N,M,Night,Phase,bQuiet,On,true,Why);
  return true;
 }

 // ---- the feed ----
 // The factor on act I's chance on Night at NightHour (24 and over past midnight). 1 for anything the hive does not plan, with no plan
 // for the night, and while the crew is gone.
 inline float Boost(const FAct* A,int32 N,const FMind& M,int32 I,int32 Night,float NightHour)
 {
  const FPlan& P=M.Plan;
  if(I<0||I>=N||I>=MaxActs||P.Night!=Night||P.Phase>=PhaseGone||Night<=0)return 1.f;
  const FAct& X=A[I];
  if(!X.bPlannable||!X.bCrew)return 1.f;
  bool bAny=false;
  for(int32 K=0;K<P.Count;++K)bAny|=P.bShown[K];
  for(int32 K=0;K<P.Count;++K)if(P.Act[K]==I)
  {
   if(P.bShown[K])return 1.f; // done: its own cooldown has it now
   float B=P.Role[K]==RBeat?BoostBeat:P.Role[K]==RHint?BoostHint:BoostQuiet;
   if(!bAny&&NightHour>=UrgentFromH)B*=Urgent;
   if(P.EmitHeard[K]==EHCaught||P.EmitHeard[K]==EHFollowed)B*=EmitCaughtK; // the player caught its emission: it leads to it
   if(X.Level==LDanger)B=Min2(B,DangerMax);
   return ClampF(B,BoostMin,BoostMax);
  }
  if(int32(X.Tier)>=CapOf(P.Phase)+2)return HoldOver;
  if((M.LastPlanned[I]>0&&M.LastPlanned[I]==Night-1)||(M.LastShown[I]>0&&M.LastShown[I]==Night-1))return Rest;
  return 1.f;
 }

 // FELT-0212 (s47.hive.PlaceMemory): a planned act at a place the player has come back to on PlaceFromNights earlier nights or more
 // comes PlaceK more readily: never past BoostMax, a danger never past DangerMax, an act not planned (B 1 or under) as it is. Pure.
 inline constexpr float PlaceK=1.2f;
 inline constexpr int32 PlaceFromNights=2;
 inline float PlaceBoost(float B,bool bDanger,int32 NightsThere)
 {
  if(NightsThere<PlaceFromNights||!(B>1.f))return B;
  B=Min2(B*PlaceK,BoostMax);
  return bDanger?Min2(B,DangerMax):B;
 }

 // ---- the emissions (HIVE-SIGNALS-20261125): what tonight's plan leaks on the air, for the receiver's side to show and the player to catch ----
 // One for a plan slot at most (Slot 0 to MaxPlan-1: that slot's act), and the lure's own in the last slot (Slot MaxPlan) on a night a
 // bold mind draws the operator out by signal. Hours of the night (24 and over past midnight). Pure on the plan: the same every call.
 //   week one    faint, no usable bearing          week three  the mind answers the player's own listening (fainter if cautious, plainer if not)
 //   week two    a bearing can be taken            week four   strong and direct
 inline constexpr int32 MaxEmit=MaxPlan+1;
 struct FEmission
 {
  int32 Night=0;
  int16 Slot=-1,Act=-1;        // Act -1: the lure alone, tied to no act
  float StartH=0,EndH=0,ActH=0; // when it is on the air, and about when its act is due
  float Strength=0;            // 0 to 1
  float Dir=0,Far=0;           // 0 to 1 each, the seed's: for the game's side to turn into a bearing and a distance where no place is known
  uint8 Pattern=EPSurvey,Tier=1,Heard=EHNone;
  bool bBearing=false,bLure=false,bAtSaro=false; // bAtSaro: its act is at the station itself (overhead, no bearing to take)
 };
 inline uint8 PatternOf(uint8 Intents,uint8 Phase)
 {
  if(Phase<4&&(Intents&(1<<Phase)))return Phase; // what the week is after, when the act serves it
  if(Intents&ILure)return EPLure;
  if(Intents&IRetrieve)return EPRetrieve;
  if(Intents&IListen)return EPListen;
  if(Intents&ISample)return EPSample;
  if(Intents&ISurvey)return EPSurvey;
  return Phase<4?Phase:uint8(EPSurvey);
 }
 inline int32 Emissions(const FAct* A,int32 N,const FMind& M,FEmission* Out)
 {
  const FPlan& P=M.Plan;
  if(P.Night<=0||P.Phase>=PhaseGone)return 0;
  int32 Count=0;
  const float ListenK=P.Phase>=2&&M.Mem.Listens>.3f?(P.Mood==MCautious?EmitListenShy:EmitListenBold):1.f;
  for(int32 K=0;K<P.Count;++K)
  {
   const int32 I=P.Act[K];
   if(I<0||I>=N)continue;
   const uint32 Salt=0x454d4954u+uint32(I)*31u;
   if(Roll(M.Seed,P.Night,Salt)>=EmitChance[P.Phase])continue;
   const FAct& X=A[I];
   FEmission E;
   E.Night=P.Night;E.Slot=int16(K);E.Act=int16(I);E.Tier=X.Tier;E.Pattern=PatternOf(X.Intents,P.Phase);E.Heard=P.EmitHeard[K];
   const float R=Roll(M.Seed,P.Night,Salt+1u);
   E.ActH=X.HourFrom>=0?X.HourFrom+R*(X.HourTo-X.HourFrom):P.Role[K]==RBeat?25.5f+2.5f*R:P.Role[K]==RHint?23.f+2.5f*R:21.5f+1.5f*R;
   const float Lead=EmitLeadMinH+Roll(M.Seed,P.Night,Salt+2u)*(EmitLeadMaxH-EmitLeadMinH);
   E.StartH=Max2(EmitFromH,E.ActH-Lead);
   E.EndH=Min2(E.StartH+.17f+.5f*Roll(M.Seed,P.Night,Salt+3u),Max2(E.ActH,E.StartH+.1f));
   E.Strength=ClampF(EmitStrength[P.Phase]*(.8f+.4f*Roll(M.Seed,P.Night,Salt+4u))*ListenK,.05f,1.f);
   E.bAtSaro=(X.Where&WSaro)&&!(X.Where&(WLand|WRoad|WTown));
   E.bBearing=P.Phase>=EmitBearingFromPhase&&!E.bAtSaro;
   E.Dir=Roll(M.Seed,P.Night,Salt+5u);E.Far=Roll(M.Seed,P.Night,Salt+6u);
   Out[Count++]=E;
  }
  if(P.bLure)
  {
   FEmission E;
   E.Night=P.Night;E.Slot=int16(MaxPlan);E.bLure=true;E.Pattern=EPLure;E.Heard=P.EmitHeard[MaxPlan];
   const int32 Beat=P.Count>0?P.Act[P.Count-1]:-1;
   if(Beat>=0&&Beat<N&&(A[Beat].Where&(WLand|WRoad))){E.Act=int16(Beat);E.Tier=A[Beat].Tier;}
   E.StartH=20.f+3.f*Roll(M.Seed,P.Night,0x4c555245u);E.EndH=E.StartH+.6f+.6f*Roll(M.Seed,P.Night,0x4c555246u);E.ActH=E.EndH+.5f;
   E.Strength=ClampF(EmitStrength[P.Phase]+.2f,.05f,1.f);
   E.bBearing=P.Phase>=EmitBearingFromPhase;
   E.Dir=Roll(M.Seed,P.Night,0x4c555247u);E.Far=Roll(M.Seed,P.Night,0x4c555248u);
   Out[Count++]=E;
  }
  return Count;
 }
 // What the player made of the emission in Slot (the receiver's side says it): caught at the receiver, followed out to its bearing, or
 // ignored while it could have been caught. Moves the one number for it; a caught one brings its act a little more readily (Boost).
 inline void NoteEmission(FMind& M,int32 Slot,uint8 Heard)
 {
  if(Slot<0||Slot>MaxPlan||Heard==EHNone||Heard>EHIgnored)return;
  M.Plan.EmitHeard[Slot]=Heard;
  const float S=Heard==EHFollowed?1.f:Heard==EHCaught?.7f:0.f;
  M.EmitReact=M.EmitTrials==0?S:M.EmitReact+LearnRate*(S-M.EmitReact);if(M.EmitTrials<250)++M.EmitTrials;
  if(Heard==EHCaught)++M.Now.Caught;else if(Heard==EHFollowed)++M.Now.Followed;
 }

 // ---- a played month, for the self-tests and the harness ----
 // Four ways of playing: the homebody (sits it out at SARO with the lights on, keeps the originals), the roamer (out on the land,
 // goes to what happens, sends the originals up), the photographer (everywhere, photographs and chases, calls Dale), the sceptic (at
 // SARO, looks at nothing).
 inline constexpr int32 StyleN=4;
 // One night of it after PlanNight: which of the plan's acts came (the seed's, by where this player is), what the player did, the night's
 // end. OutShown/OutScore (MaxPlan each, may be null): which came and what came of them.
 inline void SimNight(const FAct* A,int32 N,FMind& M,int32 Night,int32 Style,bool* OutShown=nullptr,float* OutScore=nullptr)
 {
  FMemory Habit;
  Habit.AtSaro=Style==0?.95f:Style==1?.25f:Style==2?.5f:.85f;Habit.Away=1.f-Habit.AtSaro;
  FTonight& T=M.Now;
  T.SaroSeconds=Habit.AtSaro*30000.f;T.AwaySeconds=Habit.Away*30000.f;T.LitSeconds=Style==0?29000.f:Style==3?20000.f:8000.f;
  T.Kept=Night>=15&&(Style==0||Style==2)?3:0;
  const FPlan P=M.Plan;
  for(int32 K=0;K<P.Count;++K)
  {
   const int32 I=P.Act[K];
   if(OutShown)OutShown[K]=false;
   if(OutScore)OutScore[K]=-1.f;
   if(I<0||I>=N)continue;
   const FAct& X=A[I];
   const float Reach=ReachOf(X.Where,Habit);
   const float Chance=ClampF((X.PerNight<0?.6f:X.PerNight)*(P.Role[K]==RBeat?BoostBeat:P.Role[K]==RHint?BoostHint:BoostQuiet),0.f,1.f)*(.4f+.6f*Reach);
   if(Roll(M.Seed^0x51a7,Night,0x53494d00u+uint32(K))>=Chance)continue;
   NoteShown(M,I,Night);
   if(OutShown)OutShown[K]=true;
   const bool bThere=Roll(M.Seed^0x51a7,Night,0x53494d40u+uint32(K))<Reach;
   if(!bThere)continue;
   float Score=0;
   if(Style==0){Score=(X.Where&(WSaro|WAny))?.8f:.1f;if(X.Level>=LPresence&&(X.Where&WSaro))++T.Held;}
   else if(Style==1){Score=(X.Where&(WLand|WRoad|WTown))?.85f:.3f;if(X.Evidence>=.4f)++T.Investigates;}
   else if(Style==2){Score=.9f;if(X.Tier>=2){++T.Photos;T.Provoke+=4.f;}if(X.Fear>=.6f)++T.Calls;}
   else Score=X.Fear>=.8f?.4f:.08f;
   if(OutScore)OutScore[K]=Score;
   NoteOutcome(M,I,Score);
  }
  EndNight(M,A,N);
 }

 // ---- what is not an event of the rhythm: the scenarios (their nights are their own, by the seed), the attention's two answers, the
 // agenda's own. Catalogued so that the hive knows what else is out on a night; never moved by it (bFixed). The game's side takes the
 // nights from each one's own header and whether it is the crew's from S47AlienAgenda::IsCryptid; the numbers here are the month's. ----
 struct FScen{const TCHAR* Id;const TCHAR* Letter;uint8 Source,Tier,Intents,Where;bool bCrew;int16 FromNight,ToNight;float Risk,Attention,Fear,Evidence;};
 inline constexpr FScen Scens[]={
  {TEXT("scen_arrayorbs"),TEXT("A"),SScenario,2,ISurvey|IListen,WSaro,true,2,7,.4f,.6f,.35f,.5f},
  {TEXT("scen_cattleguard"),TEXT("B"),SScenario,2,ISample|IScare,WRoad,true,3,7,.45f,.6f,.6f,.4f},
  {TEXT("scen_arroyo"),TEXT("C"),SScenario,3,ISample,WLand,true,8,14,.6f,.7f,.75f,.5f},
  {TEXT("scen_schoolyard"),TEXT("D"),SScenario,2,ISurvey,WTown,true,8,14,.5f,.6f,.6f,.4f},
  {TEXT("scen_cairn"),TEXT("E"),SScenario,3,ISurvey|ILure,WLand,true,8,21,.55f,.65f,.7f,.4f},
  {TEXT("scen_tank"),TEXT("F"),SScenario,3,ISample,WLand,true,15,21,.6f,.7f,.7f,.6f},
  {TEXT("scen_feed"),TEXT("G"),SScenario,3,ISample|IScare,WTown,true,18,24,.65f,.7f,.8f,.5f},
  {TEXT("scen_ce5"),TEXT("H"),SScenario,3,IListen|ILure,WLand,true,15,30,.6f,.8f,.6f,.7f},
  {TEXT("shadow_man"),TEXT("I"),SScenario,3,IScare,WTown,false,22,30,.6f,.7f,.9f,.3f},
  {TEXT("grade"),TEXT("J"),SScenario,3,IScare,WLand,false,8,14,.6f,.7f,.85f,.4f},
  {TEXT("pump"),TEXT("K"),SScenario,3,IScare,WLand,false,15,21,.6f,.7f,.85f,.4f},
  {TEXT("siege"),TEXT("L"),SScenario,4,IScare,WLand,false,22,30,.8f,.9f,.95f,.5f},
  {TEXT("redhill"),TEXT("M"),SScenario,3,IScare|ILure,WLand,false,8,14,.6f,.75f,.8f,.5f},
  {TEXT("haulroad"),TEXT("N"),SScenario,4,IScare,WRoad,false,22,30,.75f,.85f,.9f,.5f},
  {TEXT("scen_tafoya"),TEXT(""),SScenario,2,ISurvey|ISample,WLand,true,1,0,.3f,.6f,.5f,.6f},   // Tafoya Flat in a storm: the weather's
  {TEXT("scen_wagon"),TEXT(""),SScenario,2,IListen|ILure,WLand,true,1,0,.2f,.5f,.4f,.5f},      // wagon 23 with its set keyed open: the player's
  {TEXT("sabotage"),TEXT(""),SAttention,2,IListen|IHide,WSaro,true,2,0,.4f,.7f,.5f,.4f},       // FS47Attention: by how much the player bothers them
  {TEXT("saro_visit"),TEXT(""),SAttention,3,IScare|IRetrieve,WSaro,true,2,0,.8f,.9f,.9f,.4f},
  {TEXT("eyes_away"),TEXT(""),SAgenda,1,ISurvey,WLand|WRoad,true,1,0,.25f,.5f,.25f,.4f},       // S47AlienAgenda::EyesAwayNight
  {TEXT("originals_out"),TEXT(""),SAgenda,3,IListen|IRetrieve,WSaro,true,15,0,.5f,.6f,.5f,.5f},
  {TEXT("originals_gone"),TEXT(""),SAgenda,4,IRetrieve,WSaro,true,22,0,.6f,.7f,.5f,.6f},
  {TEXT("leaving"),TEXT(""),SAgenda,4,IRetrieve,WAny,true,30,30,.5f,.8f,.3f,.6f},
 };
 inline FAct ActOf(const FScen& S)
 {
  FAct A;
  A.Id=S.Id;A.Source=S.Source;A.Level=S.Tier>=3?uint8(LDanger):uint8(LPresence);A.Tier=S.Tier;A.Intents=S.Intents;A.Where=S.Where;
  A.bCrew=S.bCrew;A.bPlannable=false;A.bFixed=true;A.FromNight=S.FromNight;A.ToNight=S.ToNight;
  A.Risk=S.Risk;A.Attention=S.Attention;A.Fear=S.Fear;A.Evidence=S.Evidence;
  return A;
 }

 // ---- a whole month played and checked (the self-test's and the harness's one proof) ----
 inline constexpr int32 MonthNights=35;
 inline uint8 PhaseOfMonth(int32 Night){return Night>30?uint8(PhaseGone):Night>=22?uint8(3):uint8(Night<1?0:(Night-1)/7);}
 struct FMonth
 {
  int16 Act[MonthNights+1][MaxPlan]={};uint8 Count[MonthNights+1]={},Tactic[MonthNights+1]={},Mood[MonthNights+1]={},BeatTier[MonthNights+1]={},Shown[MonthNights+1]={};
  // the rules, held every night: tier <= week (one a tier ahead at most every ForeshadowGap nights), 2 to 6 acts, never the same act two
  // nights running, nothing planned once gone, every factor within its bounds
  bool bCaps=true,bCount=true,bNoRepeat=true,bGone=true,bBoost=true,bEmit=true; // bEmit: the emissions in their hours and bounds, week one without a bearing
  int32 Emits=0,Lures=0;float WeekEmit[4]={};
  int32 Ahead=0,Distinct=0,Beliefs=0,TacticsUsed=0;
  float WeekBeat[4]={};
  // LURES-20261203: by the week (nights up to MoreLureLast): nights planned, nights with a lure, acts planned and lure acts among them
  int32 WeekNights[4]={},WeekLureNights[4]={},WeekActs[4]={},WeekLureActs[4]={};
 };
 inline void RunMonth(const FAct* A,int32 N,int32 Seed,int32 Style,bool(*Quiet)(int32,int32),void(*FixedOn)(int32,int32,bool*),FMonth& Out,FMind* Keep=nullptr,bool bMoreLures=false)
 {
  FMind Own;FMind& M=Keep?*Keep:Own;
  Reset(M,Seed);
  M.bMoreLures=bMoreLures; // LURES-20261203
  Out=FMonth();
  bool Used[MaxActs]={};bool TacUsed[TacticN]={};
  int32 LastAhead=-100;int32 WeekN[4]={},WeekEmN[4]={};
  for(int32 Night=1;Night<=MonthNights;++Night)
  {
   bool On[MaxActs]={};
   if(FixedOn)FixedOn(Seed,Night,On);
   const uint8 Phase=PhaseOfMonth(Night);
   PlanNight(A,N,M,Night,Phase,Quiet?Quiet(Seed,Night):false,On);
   const FPlan& P=M.Plan;
   Out.Count[Night]=P.Count;Out.Tactic[Night]=P.Tactic;Out.Mood[Night]=P.Mood;
   if(Phase>=PhaseGone){Out.bGone&=P.Count==0;}
   else
   {
    Out.bCount&=P.Count>=MinPlan&&P.Count<=MaxPlan;
    TacUsed[P.Tactic]=true;
    const int32 Cap=CapOf(Phase);
    for(int32 K=0;K<P.Count;++K)
    {
     const int32 I=P.Act[K];
     Out.Act[Night][K]=int16(I);
     if(I<0||I>=N){Out.bCount=false;continue;}
     Used[I]=true;
     if(A[I].Tier>Out.BeatTier[Night])Out.BeatTier[Night]=A[I].Tier;
     if(int32(A[I].Tier)>Cap)
     {
      Out.bCaps&=int32(A[I].Tier)==Cap+1&&P.Foreshadow==I&&Night-LastAhead>=ForeshadowGap;
      if(P.Foreshadow==I){LastAhead=Night;++Out.Ahead;}
     }
     Out.bCaps&=A[I].bPlannable&&A[I].bCrew&&Night>=A[I].FromNight;
     for(int32 J=0;J<Out.Count[Night-1];++J)Out.bNoRepeat&=Out.Act[Night-1][J]!=I;
     for(int32 J=0;J<K;++J)Out.bNoRepeat&=P.Act[J]!=I;
    }
    Out.WeekBeat[Phase]+=float(Out.BeatTier[Night]);++WeekN[Phase];
    if(Night<=MoreLureLast)
    {
     ++Out.WeekNights[Phase];Out.WeekLureNights[Phase]+=P.bLure?1:0;Out.WeekActs[Phase]+=P.Count;
     for(int32 K=0;K<P.Count;++K)if(P.Act[K]>=0&&P.Act[K]<N&&(A[P.Act[K]].Intents&ILure))++Out.WeekLureActs[Phase];
    }
    FEmission Em[MaxEmit];const int32 EmN=Emissions(A,N,M,Em);
    Out.bEmit&=EmN>=0&&EmN<=MaxEmit;
    for(int32 E=0;E<EmN;++E)
    {
     const FEmission& X=Em[E];
     Out.bEmit&=X.Night==Night&&X.StartH>=EmitFromH&&X.EndH>X.StartH&&X.EndH<=30.5f&&X.Strength>=.05f&&X.Strength<=1.f&&X.Pattern<=EPLure&&(Phase>=EmitBearingFromPhase||!X.bBearing)&&(Phase>0||X.Strength<=.3f);
     Out.bEmit&=X.bLure?(X.Slot==MaxPlan&&P.bLure&&Phase>=1):(X.Slot>=0&&X.Slot<P.Count&&X.Act==P.Act[X.Slot]&&X.ActH-X.StartH<=EmitLeadMaxH+.01f);
     ++Out.Emits;Out.Lures+=X.bLure?1:0;Out.WeekEmit[Phase]+=X.Strength;++WeekEmN[Phase];
    }
    if(Style==2&&EmN>0&&Phase>=1)NoteEmission(M,Em[0].Slot,(Night&1)?uint8(EHFollowed):uint8(EHCaught)); // the photographer listens for them
   }
   for(int32 I=0;I<N;++I)for(int32 H=0;H<2;++H)
   {
    const float B=Boost(A,N,M,I,Night,H?26.f:21.f);
    Out.bBoost&=B>=BoostMin&&B<=BoostMax&&(A[I].bPlannable||B==1.f)&&(A[I].Level!=LDanger||B<=DangerMax)&&(Phase<PhaseGone||B==1.f);
   }
   bool Shown[MaxPlan];
   SimNight(A,N,M,Night,Style,Shown,nullptr);
   for(int32 K=0;K<P.Count;++K)Out.Shown[Night]+=Shown[K]?1:0;
  }
  for(int32 I=0;I<N;++I){Out.Distinct+=Used[I]?1:0;Out.Beliefs+=M.Belief[I]!=0?1:0;}
  for(int32 T=0;T<TacticN;++T)Out.TacticsUsed+=TacUsed[T]?1:0;
  for(int32 W=0;W<4;++W)if(WeekN[W]>0)Out.WeekBeat[W]/=float(WeekN[W]);
  for(int32 W=0;W<4;++W)if(WeekEmN[W]>0)Out.WeekEmit[W]/=float(WeekEmN[W]);
 }
 // How unlike two months are, 0 (the same acts on the same nights) to 1 (nothing shared): over the first thirty nights.
 inline float MonthsApart(const FMonth& X,const FMonth& Y)
 {
  int32 Both=0,Either=0;
  for(int32 Night=1;Night<=30;++Night)
  {
   for(int32 K=0;K<X.Count[Night];++K){bool bIn=false;for(int32 J=0;J<Y.Count[Night];++J)bIn|=Y.Act[Night][J]==X.Act[Night][K];Both+=bIn?1:0;++Either;}
   for(int32 J=0;J<Y.Count[Night];++J){bool bIn=false;for(int32 K=0;K<X.Count[Night];++K)bIn|=X.Act[Night][K]==Y.Act[Night][J];Either+=bIn?0:1;}
  }
  return Either>0?1.f-float(Both)/float(Either):0.f;
 }
 inline bool SameMonth(const FMonth& X,const FMonth& Y)
 {
  for(int32 Night=1;Night<=MonthNights;++Night)
  {
   if(X.Count[Night]!=Y.Count[Night]||X.Tactic[Night]!=Y.Tactic[Night]||X.Mood[Night]!=Y.Mood[Night])return false;
   for(int32 K=0;K<X.Count[Night];++K)if(X.Act[Night][K]!=Y.Act[Night][K])return false;
  }
  return true;
 }

 // ---- HIVE-AUTHOR-20261203 (s47.hive.Author; Tom 2 Dec: «Hive må være hjernen»): the dread ledger's signature beats as the hive reads
 // them. Catalogued beside the acts, never planned by PlanNight (the month above is the same with or without this table): S47HiveAuthor
 // turns tonight's tactic into the list of beats the ledger (S47Dread30) may fire. Beat: the ledger's name. bSaroWrong: something wrong
 // at the station, the kind that comes while the operator is drawn away from it (s47.hive.LureAway). The taking's own two consequences
 // (GapTape, QuietGap) are not here: they are the taking's, never the plan's.
 struct FDreadNote{const TCHAR* Beat;uint8 Intents,Where,Tier;bool bSaroWrong;};
 inline constexpr FDreadNote DreadNotes[]={
  {TEXT("WrongCall"),ILure|IListen,WSaro,1,true},       // 0
  {TEXT("ArrayFaces"),IListen|ISurvey,WSaro,2,true},    // 1
  {TEXT("NightOperator"),IRetrieve|IHide,WSaro,2,true}, // 2
  {TEXT("LightsFail"),IScare|IRetrieve,WSaro,3,true},   // 3
  {TEXT("EmptyChair"),IRetrieve|IScare,WSaro,2,true},   // 4
  {TEXT("WalkieEcho"),ILure|IListen,WLand|WRoad,1,false},// 5
  {TEXT("TruckPulse"),ISample|ILure,WRoad,2,false},     // 6
  {TEXT("FalseRelief"),IHide|IScare,WAny,2,false},      // 7
  {TEXT("AheadNote"),ILure|IRetrieve,WAny,2,false},     // 8
  {TEXT("NearGap"),IScare|ISample,WLand,3,false},       // 9
 };
 inline constexpr int32 DreadN=int32(sizeof(DreadNotes)/sizeof(DreadNotes[0]));
 // Which beats each tactic writes into the night (bits as DreadNotes; rows as the tactics): watching from afar and working the station
 // want the station's wrongness, drawing out wants the lure and what happens while the operator is away, testing wants the field.
 inline constexpr uint16 DreadTactic[TacticN]={
  uint16((1<<0)|(1<<1)|(1<<4)|(1<<7)),          // watch from afar: the wrong call, the dishes, the empty chair, the false relief
  uint16((1<<0)|(1<<1)|(1<<2)|(1<<3)),          // work the station: the call, the dishes, the night operator, the lights
  uint16((1<<5)|(1<<6)|(1<<8)|(1<<9)),          // work the land: the walkie, the truck, the note ahead, the near gap
  uint16((1<<5)|(1<<6)|(1<<8)|(1<<0)|(1<<2)),   // draw out: the walkie, the truck, the note ahead, the call, the operator while away
  uint16((1<<9)|(1<<5)|(1<<6)|(1<<7)|(1<<3)),   // test the operator: the near gap, the walkie, the truck, the false relief, the lights
  uint16((1<<7)|(1<<2)|(1<<4)),                 // cover the tracks: the false relief, the operator, the chair
  uint16((1<<2)|(1<<4)|(1<<3)|(1<<1)),          // take what is kept: the operator, the chair, the lights, the dishes
 };
}
