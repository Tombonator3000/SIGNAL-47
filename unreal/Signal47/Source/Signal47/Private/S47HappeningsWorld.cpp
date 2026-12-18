#include "S47HappeningsInternal.h"

void FS47Happenings::MoveLeads(TMap<FString,double>& InPlan,const TSet<FString>& InLeads,TArray<FCue>& InCues,double H,double To)
{
 // What has come (its hour gone by) stays where it was; what is still ahead goes to the hour here, never into the past.
 for(const TCHAR* Lead:{TEXT("dogs_hush"),TEXT("animals_flee")})
  if(double* At=InLeads.Contains(Lead)?InPlan.Find(Lead):nullptr)
   if(*At>H)*At=FMath::Max(H,To-(FCString::Strcmp(Lead,TEXT("dogs_hush"))==0?BigDogsLead:BigAnimalsLead));
 for(FCue& C:InCues)if(!C.bDone&&C.Before>0&&C.Hour>H)C.Hour=FMath::Max(H,To-C.Before);
 InCues.Sort([](const FCue& A,const FCue& B){return A.Hour<B.Hour;});
}
void FS47Happenings::StepLeadsWhere(double H)
{
 if(!bLeadsMove||DangerAt<=0||!M||!M->Freeform)return;
 const bool bAway=LeadOutAt>0&&M->Freeform->AwayOutdoorsNow();
 if(bAway==bLeadAway)return;
 bLeadAway=bAway;
 const double To=LeadWhere(DangerAt,LeadOutAt,bAway);
 MoveLeads(Plan,Leads,Cues,H,To);
 UE_LOG(LogS47Happen,Display,TEXT("S47: happenings: the build-up leads to %s now (%s)"),*S47Hap::ClockText(FMath::Fmod(To,24.)*3600.),bAway?TEXT("out in the county"):TEXT("SARO's hour"));
}
void FS47Happenings::DangerLead(TMap<FString,double>& InPlan,TSet<FString>& InLeads,double InDangerAt,int32 Night)
{
 if(InDangerAt<=0)return;
 if(!InPlan.Contains(TEXT("dogs_hush"))){InPlan.Add(TEXT("dogs_hush"),InDangerAt-BigDogsLead);InLeads.Add(TEXT("dogs_hush"));}
 if(!InPlan.Contains(TEXT("animals_flee"))&&Night>=4){InPlan.Add(TEXT("animals_flee"),InDangerAt-BigAnimalsLead);InLeads.Add(TEXT("animals_flee"));}
}
// Before each danger drawn tonight, one or two small things twenty to forty minutes ahead of it, the second closer; before what can
// be seen or comes near, now and then one far off. On some other nights the same with nothing after, so that they promise nothing.
void FS47Happenings::PlanCues(int32 Night)
{
 Cues.Reset();
 auto* F=M->Freeform.Get();const int32 Seed=F->Seed();
 bool bAny=false;
 if(DangerAt>0)
 {
  const double Lead=(20.+20.*FS47NightRhythm::Roll(Seed,Night,0x43554531u))/60.;
  // LOOP-R13A (3): from the slot's own hour where the player is (StepLeadsWhere moves them as the leads move).
  const double Here=LeadWhere(DangerAt,LeadOutAt,bLeadAway);
  FCue Far;Far.Hour=Here-Lead;Far.Kind=0;Far.Before=Lead;Cues.Add(Far);
  if(FS47NightRhythm::Roll(Seed,Night,0x43554532u)<.6f){FCue Close;Close.Hour=Here-Lead*.4;Close.Kind=1;Close.Before=Lead*.4;Cues.Add(Close);}
  bAny=true;
 }
 for(const auto& KV:Plan)
 {
  const FS47RhythmEvent* E=M->Rhythm?M->Rhythm->Data().Find(FName(*KV.Key)):nullptr;
  if(!E||IsDanger(KV.Key)||(E->Level!=ES47RhythmLevel::Observation&&E->Level!=ES47RhythmLevel::Presence))continue;
  if(FS47NightRhythm::Roll(Seed,Night,S47Hap::SaltOf(KV.Key)^0x43554536u)>=.45f)continue;
  FCue Far;Far.Hour=KV.Value-(10.+15.*FS47NightRhythm::Roll(Seed,Night,S47Hap::SaltOf(KV.Key)^0x43554537u))/60.;Far.Kind=0;
  Far.bCounty=!S47NightTiers::Allows(E->Tier,FMath::Fmod(KV.Value,24.),Night,E->bEarly);Cues.Add(Far);
 }
 if(!bAny&&FS47NightRhythm::Roll(Seed,Night,0x43554533u)<.3f)
 {
  const double At=24.+4.*FS47NightRhythm::Roll(Seed,Night,0x43554534u);
  FCue Far;Far.Hour=At;Cues.Add(Far);
  if(FS47NightRhythm::Roll(Seed,Night,0x43554535u)<.5f){FCue Close;Close.Hour=At+.25;Close.Kind=1;Cues.Add(Close);}
 }
 Cues.Sort([](const FCue& A,const FCue& B){return A.Hour<B.Hour;});
}
void FS47Happenings::StepCues()
{
 US47Audio* A=M->Audio.Get();
 // What a cue dipped comes back.
 if(ToneBack>=0&&M->T>=ToneBack)
 {
  ToneBack=-1;
  if(A&&Uneasy.I!=9&&Uneasy.I!=16)A->HoldRoomTone(1.f,.8f);
  if(M->Night&&M->Night->Flashlight&&Uneasy.I!=15)M->Night->Flashlight->Flicker(0,TEXT("cue"));
 }
 const double H=HourOfNight(M->Freeform->Clock());
 for(FCue& C:Cues)
 {
  if(C.bDone||H<C.Hour)continue;
  C.bDone=true;
  // Slept through, or something else had the night: gone, not made up for. Round 12d: one before a glimpse of the county's dark is not
  // heard at SARO or under a roof, where that glimpse does not come.
  if(H>C.Hour+.5||!Now.Id.IsEmpty()||(C.bCounty&&!M->Freeform->AwayOutdoorsNow()))continue;
  if(C.Kind==0)
  {
   // Far off first: the crickets go quiet a while.
   S47HapOmen::Forewarn(M,TEXT("happen:cue_far"),Eye(),nullptr,130,.45,45);
  }
  else if(Driving())M->World->Trouble.Start(ES47Trouble::Flicker,[]{FS47TroubleOpts O;O.Len=.6;return O;}());
  else if(!Outdoors()){if(A){FS47Sound O;O.Gain=.12f;O.Rate=.8f;A->Sfx(TEXT("switch"),O);A->HoldRoomTone(.2f,.15f);}ToneBack=M->T+1.4;}
  else if(M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn){M->Night->Flashlight->Flicker(.7,TEXT("cue"));ToneBack=M->T+1.1;}
  else S47HapOmen::Forewarn(M,TEXT("happen:cue_near"),Eye(),nullptr,70,.45,20);
  UE_LOG(LogS47Happen,Display,TEXT("S47: happenings cue %s at %s"),C.Kind==0?TEXT("far"):TEXT("near"),*S47Hap::ClockText(M->Freeform->Clock()));
 }
}
bool FS47Happenings::Due(const FString& Id) const
{
 const double* From=Plan.Find(Id);if(!From||!M||!M->Freeform)return false;
 // An hour the night never reaches is a fault, said once, not a draw that quietly never comes.
 if(*From>=30){if(!LateDrawSaid.Contains(Id)){LateDrawSaid.Add(Id);UE_LOG(LogS47Happen,Warning,TEXT("S47: happening %s drawn for an hour the night never reaches (%.2f): it cannot start"),*Id,*From);}return false;}
 const double H=HourOfNight(M->Freeform->Clock());
 if(const TCHAR* Lead=SpineLeadOf(PlanNight);Lead&&Id==Lead)
  return S47Hap::DueAt(H,SpineLeadFrom(PlanNight),SpineLeadUntil(PlanNight))&&!SpineLeadStarted(PlanNight);
 const int32* Last=LastDays.Find(Id);
 // The night's danger waits in its slot until five for something that fits; the rest have an hour and a half.
 // CHAIN-1-20261109: the lead a slip has pointed at waits as long, so that what the slip said is out there comes to be there.
 const bool bPromised=LeadNow.bPointed&&LeadNow.Night==PlanNight&&LeadNow.Kind==Id;
 // LEAD-FELT-20261110: and from now, once the player is out near its place (S47Hap::LeadEarly): who went at once does not stand waiting.
 double Start=*From;
 // DARK-OUT-20261117: a landing's lit ground is a glimpse: from midnight, or from dark for one out there at its place (S47NightTiers::AtPlace).
 bool bOutAtIt=false;
 if(bPromised&&H<Start&&M->Freeform->EventPlaces)if(const FS47EventPlace* E=M->Freeform->EventPlaces->Find(LeadNow.Place))
 {
  double Px=0,Pz=0;
  const bool bNear=PlayerRoad(Px,Pz)&&S47Hap::LeadEarly(FVector2D::Distance(FVector2D(E->X,E->Z),FVector2D(Px,Pz)),FS47FieldRadio::InSaroBuilding(M),H);
  bOutAtIt=bNear&&M->Freeform->AwayOutdoorsNow();
  if(bNear&&(LeadNow.Kind!=TEXT("landing")||H>=(bOutAtIt?S47NightTiers::AwayGlimpseHour(PlanNight):24.)))Start=H; // (a landing never before its glimpse: the evening at SARO has hints only)
 }
 // NIGHT-20261110: the landing a slip pointed at sits lit on the ground; drawn for the evening it waits for midnight (hints only before).
 if(bPromised&&LeadNow.Kind==TEXT("landing"))Start=FMath::Max(Start,bOutAtIt?S47NightTiers::AwayGlimpseHour(PlanNight):24.);
 // LEAD-FIX-20261110: and as long again as a pointed landing sitting on the ground held it back (SitHeld): it comes after, not never.
 // D45-20261110 (D45-26): the first night's burst waits for the player in the building until half past one (FirstBurstUntil).
 // TRIGGERS-20261201 (s47.tension.Triggers): a draw turned away tonight for where the player was waits at its place as an offer, on to
 // DangerUntil; it still starts only when MayStart and its own place checks let it (OfferUntil).
 const double Window=S47Tension::OfferUntil(S47Tension::TriggersOn(),PlaceWaits.Contains(Id),IsDanger(Id)||bPromised?DangerUntil:*From+DrawWindow(),DangerUntil);
 const double Gone=Id==TEXT("array_burst")&&PlanNight==1?FMath::Max(Window,FirstBurstUntil):Window;
 return S47Hap::DueAt(H,Start,Gone+SitHeld.FindRef(Id))&&!(Last&&*Last==M->Freeform->Day());
}
bool FS47Happenings::SpineLeadStarted(int32 Night) const
{
 const TCHAR* Lead=SpineLeadOf(Night);
 if(!Lead)return false;
 if(Now.Id==Lead&&!Now.bForced&&FS47FreeformSession::NightOf(Now.Clock)==Night)return true;
 if(LastDays.FindRef(Lead)==Night)return true;
 // TOM-1127-22: the spine's own rows: begun tonight (StartEvent), or already given up as missed
 if(SpineDone.Contains(Night)||SpineMissed.Contains(Night))return true;
 if(Night!=6&&Night!=7)return false;
 return Sites.ContainsByPredicate([Night](const FSite& Site)
 {
  return Site.Night==Night&&Site.Kind==(Night==6?TEXT("landing"):TEXT("roadtracks"));
 });
}
// ---------------------------------------------------------------- TOM-1127-22: the spine's own rows (S47SpineWeek1.h)
double FS47Happenings::SpineLeadFrom(int32 Night)
{
 if(Night==6||Night==7)return Night==6?23.:24.25;
 const S47SpineWeek1::FRow* R=S47SpineWeek1::RowOf(Night);
 return R?R->From:-1.;
}
double FS47Happenings::SpineLeadUntil(int32 Night)
{
 if(Night==6||Night==7)return Night==6?27.5:26.;
 const S47SpineWeek1::FRow* R=S47SpineWeek1::RowOf(Night);
 return R?R->Until:-1.;
}
int32 FS47Happenings::SpineBigNight() const
{
 const int32 Had=BigHappened();
 if(Had>0)return Had;
 return M&&M->Freeform?BigPlanFor(M->Freeform->Seed()).Night:0;
}
const S47SpineWeek1::FRow* FS47Happenings::SpineRowOf(int32 Night) const
{
 if(!S47Tension::NightSpineOn()||Night==6||Night==7)return nullptr;
 const S47SpineWeek1::FRow* R=S47SpineWeek1::Scheduled(Night,SpineBigNight(),S47SpineWeek1::On(),S47SpineWeek1::WeeksOn());
 // TOM-1127-22 (slice 2 rest): a Weeks24 row never on a big night's night (planned now, or one that came on it)
 if(R&&!R->bWeek1b)
 {
  int32 Came=BigNight==Night?Night:0;
  for(const FBigPast& Was:BigPast)if(Was.Night==Night)Came=Night;
  // (review: BigPlan cached per night, round, past rounds and first night; cleared in PlanTonight)
  if(SpineBigKeyNight!=Night||SpineBigKeyRound!=BigRound||SpineBigKeyPast!=BigPast.Num()||SpineBigKeyFirst!=BigNight)
  {
   SpineBigKeyNight=Night;SpineBigKeyRound=BigRound;SpineBigKeyPast=BigPast.Num();SpineBigKeyFirst=BigNight;SpineBigPlanned=BigPlan().Night;
  }
  if(S47SpineWeek1::BigHolds(Night,SpineBigPlanned,Came))return nullptr;
 }
 // Review (1 Dec): the night's planned mission at the row's place takes the night from it (any row with a place)
 const auto* F=M?M->Freeform.Get():nullptr;
 if(R&&F&&F->Director&&S47SpineWeek1::MissionTakes(*R,F->Director->MissionPlaces(Night)))return nullptr;
 return R;
}
const TCHAR* FS47Happenings::SpineLeadOf(int32 Night) const
{
 if(const TCHAR* Old=S47Hap::SpineLeadId(Night))return Old;
 const S47SpineWeek1::FRow* R=SpineRowOf(Night);
 return R?R->Happening:nullptr;
}
bool FS47Happenings::SpineLeadWakes(int32 Night) const
{
 if(!SpineLeadOf(Night)||SpineLeadStarted(Night))return false;
 // The cow lies there until dawn and room 6 is past the station's rest nights (14): only the windmill's hour is short enough to wake for.
 return Night==6||Night==7||Night==2;
}
FString FS47Happenings::SpineRowText(double Clock) const
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->RulesLive()||F->InTutorial())return FString();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 const S47SpineWeek1::FRow* R=SpineRowOf(Night);
 if(!R)return FString();
 const double Hour=NightHour(Clock);
 if(SpineMissed.Contains(Night)||Clock>=S47SpineWeek1::MissAt(Night))return FString();
 if(R->Place)
 {
  // Out at its place: from 18:00 until it has begun or its hours are over (then the miss is pencilled at dawn).
  return Hour>=18.&&Hour<R->Until&&!SpineLeadStarted(Night)?S47SpineWeek1::RowText(*R,FString()):FString();
 }
 // What it leaves (the cow): once she is down, until she is looked at.
 const TCHAR* Kind=S47Hap::SiteKindOf(R->Happening);
 const FSite* S=SpineDone.Contains(Night)&&*Kind?SiteOf(Kind):nullptr;
 if(!S||S->bFound||S->MissedAt>=0)return FString();
 return S47SpineWeek1::RowText(*R,S->Title);
}
bool FS47Happenings::SpineVoicesBusy() const
{
 const auto* F=M?M->Freeform.Get():nullptr;
 if(F&&F->WeekCase&&(F->WeekCase->HookPending()||F->WeekCase->DaleTalking()))return true;
 return !BigDaleLines.IsEmpty()||(M&&M->FieldRadio.IsValid()&&(M->FieldRadio->DaleSpeaking()||M->FieldRadio->Hailing()));
}
bool FS47Happenings::SpineSabHeld(int32 Night,double ClockHour) const
{
 if(BigLive())return true;
 const FBigPlan P=BigPlan();
 return S47SpineWeek1::SabHeldForBig(Night,P.Night,P.Hour,ClockHour);
}
void FS47Happenings::MissSpineRow(const S47SpineWeek1::FRow& R,int32 Night)
{
 auto* F=M->Freeform.Get();
 const double Clock=F->Clock();
 FString Title;
 // Pencilled at its place on the survey sheet, "<pin>, missed", as a reported place missed at dawn (S47EventsWait, FillMap).
 if(const FS47EventPlace* E=R.Place&&F->EventPlaces?F->EventPlaces->Find(R.Place):nullptr)
 {
  Title=E->Title;
  FSite P;P.Kind=S47Hap::SpineMissKind;P.Variant=R.Pin?R.Pin:TEXT("lead");P.Place=E->Id;P.Title=E->Title;P.Night=Night;P.Serial=++Serial;P.X=E->X;P.Z=E->Z;
  P.MissedAt=Clock;P.bDone=true;P.Until=Clock+S47EventsWait::MissedKeepS;
  Sites.Add(P);
  S47HiveAuthor::DebtNoteSpineMissed(Night,E->X,E->Z); // SPINE-DEBT-20261205 (s47.hive.SpineDebt): the place never gone to comes back
 }
 SpineMissed.Add(Night,Title);
 // A row of what it leaves (the cow) that never came down: nothing lies out there, so no slip says it does.
 if(!R.Place)SpineSlipsRead.Add(Night);
 if(R.Happening)LastDays.Add(R.Happening,Night);
 UE_LOG(LogS47Happen,Display,TEXT("S47: spine night %d: %s (%s) not met by dawn: missed, pencilled at '%s'"),Night,R.Lead?R.Lead:TEXT(""),R.Happening?R.Happening:TEXT(""),*Title);
 M->RequestAutosave();
}
S47SpineWeek1::FHeldBy FS47Happenings::SpineHeldBy(const S47SpineWeek1::FRow& R,int32 Night) const
{
 S47SpineWeek1::FHeldBy H;
 H.bScenario=ScenarioHolds();
 H.bBig=BigLive();
 const auto* F=M?M->Freeform.Get():nullptr;
 H.bMission=F&&F->Director&&S47SpineWeek1::MissionTakes(R,F->Director->MissionPlaces(Night));
 H.bCase=M&&(FS47WeekCase::HoldsFarm(M)||FS47WeekCasePost::HoldsPlace(M));
 H.bOtherOn=!Now.Id.IsEmpty()&&(!R.Happening||Now.Id!=R.Happening)&&!S47Hap::Background(Now.Id);
 return H;
}
void FS47Happenings::StepSpineRows()
{
 auto* F=M->Freeform.Get();
 const double Clock=F->Clock();
 const int32 Tonight=FS47FreeformSession::NightOf(Clock);
 // HOOK-WAITS-20261203 (s47.hive.HookWaits): one night, one place: tonight's row, not yet begun, yields to a lure caught tonight whose hook met the player (skipped,
 // the spine has no later night for it: given up as a row held by others is, no pencil, no slip; saved as such)
 // (review: only once the hook has met the player, and only with the rules live, as the lapse at dawn asks)
 if(S47Crosstalk::HookWaitsOn()&&F->RulesLive()&&!F->InTutorial())if(const S47SpineWeek1::FRow* Y=SpineRowOf(Tonight);Y&&!SpineLeadStarted(Tonight))
 {
  FName LureHook;FString LurePlace;bool bLureCaught=false,bLureOpen=false,bLureMet=false;
  const bool bLure=F->CrosstalkLureTonight(Tonight,LureHook,LurePlace,bLureCaught,bLureOpen,&bLureMet)&&bLureCaught;
  if(S47SpineWeek1::YieldsToLure(true,Y,bLure,bLureMet,false))
  {
   SpineMissed.Add(Tonight,FString());SpineSlipsRead.Add(Tonight);
   UE_LOG(LogS47Happen,Display,TEXT("S47: spine night %d: %s yields to tonight's caught lure (%s): skipped, not missed"),Tonight,Y->Lead?Y->Lead:TEXT(""),LurePlace.IsEmpty()?TEXT("a point on the land"):*LurePlace);
   M->RequestAutosave();
  }
 }
 // Review (1 Dec): tonight's row open at this moment (only the player's absence keeps it back): a miss at dawn is then fair
 if(!SpineOpen.Contains(Tonight))if(const S47SpineWeek1::FRow* Open=SpineRowOf(Tonight))
  if(S47SpineWeek1::OpenNow(*Open,NightHour(Clock),SpineLeadStarted(Tonight),SpineHeldBy(*Open,Tonight)))
  {
   SpineOpen.Add(Tonight);
   UE_LOG(LogS47Happen,Display,TEXT("S47: spine night %d: %s open for the player"),Tonight,Open->Lead?Open->Lead:TEXT(""));
  }
 // The cow (or any row whose happening leaves a site): begun, and not looked at by the dawn ending its night.
 for(const int32 N:{Tonight,Tonight-1})
 {
  const S47SpineWeek1::FRow* R=SpineRowOf(N);
  if(!R||R->Place||!SpineDone.Contains(N)||SpineMissed.Contains(N)||Clock<S47SpineWeek1::MissAt(N))continue;
  const TCHAR* Kind=S47Hap::SiteKindOf(R->Happening);
  FSite* S=*Kind?SiteOf(Kind):nullptr;
  if(!S||S->bFound||S->MissedAt>=0||S->Night<N||S->Night>N+1)continue;
  S->MissedAt=Clock;S->bDone=true;S->Until=Clock+S47EventsWait::MissedKeepS;
  SpineMissed.Add(N,S->Title);
  UE_LOG(LogS47Happen,Display,TEXT("S47: spine night %d: %s at %s not looked at by dawn: missed"),N,R->Lead,*S->Title);
  M->RequestAutosave();
 }
 // The slip by the phone the morning after, read at the station indoors, with nobody talking (as the big night's aftermath has it).
 for(const TPair<int32,FString>& Miss:SpineMissed)
 {
  if(SpineSlipsRead.Contains(Miss.Key)||!S47SpineWeek1::SlipDue(Miss.Key,Clock))continue;
  const S47SpineWeek1::FRow* R=S47SpineWeek1::RowOf(Miss.Key);
  if(!R&&Miss.Key!=6&&Miss.Key!=7)continue;
  if(!R&&Sites.ContainsByPredicate([&Miss](const FSite& S){return S.Night==Miss.Key&&S.bFound&&(S.Kind==(Miss.Key==6?TEXT("landing"):TEXT("roadtracks")));})){SpineSlipsRead.Add(Miss.Key);continue;}
  if(!M->UI||M->ModalOpen()||!M->Web||M->Web->Area()!=TEXT("saro")||Outdoors()||SpineVoicesBusy())return;
  // (review: only into a quiet line, so that it is seen when it is marked read)
  if(!M->UI->ToastsQuiet())return;
  FString SlipText;
  if(R)SlipText=S47SpineWeek1::SlipText(*R,Miss.Value);
  else if(Miss.Key==6)SlipText=FString::Printf(TEXT("By the phone: last night's marks out by %s. Go look before dusk."),Miss.Value.IsEmpty()?TEXT("the windmill"):*Miss.Value);
  else SlipText=FString::Printf(TEXT("By the phone: tracks across the gravel near %s. Go look before dusk."),Miss.Value.IsEmpty()?TEXT("the highway turnoff"):*Miss.Value);
  M->UI->Toast(SlipText,11);
  SpineSlipsRead.Add(Miss.Key);
  UE_LOG(LogS47Happen,Display,TEXT("S47: spine night %d: the slip about the miss read"),Miss.Key);
  M->RequestAutosave();
  return;
 }
}
bool FS47Happenings::ScenarioHolds() const
{
 return GradeHolds() // SCEN-GRADE-20261122: nothing starts on top of it (or in its test)
  ||SMan.Up()        // SCEN-SHADOWMAN-20261121: nothing starts on top of him
  ||SiegeS.Holds()   // SCEN-SIEGE-20261122: nor on top of the siege
  ||RHill.Up()       // SCEN-REDHILL-20261122: nor on top of the red light's meeting
  ||HaulHolds();     // SCEN-HAULROAD-20261122: nothing starts on top of them, nor in its test's night
}
bool FS47Happenings::PlayPromised(const FString& Id,FString& Why)
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->Active()){Why=TEXT("no game");return false;}
 const bool bOn=Now.Id==Id;
 const int32* Last=LastDays.Find(Id);
 // (on already, where the player is: kept, nothing new started; MayStart last, so that it is asked only for a start)
 const TCHAR* No=S47Tension::PlayRefusal(bOn,!bOn&&Last&&*Last==F->Day(),IsDanger(Id),Plan.Contains(Id),!bOn&&Now.bDanger&&!Now.Id.IsEmpty(),true);
 if(!No&&!bOn&&!MayStart(Id))No=S47Tension::PlayRefusal(false,false,false,false,false,false);
 if(No){Why=No;return false;}
 if(bOn)return true;
 S47Cryptid::ExemptNext(true); // CRYPTID-QUIET-20261203: a circled promise is kept whatever the quiet
 const bool bPlayed=StartEvent(Id,FString(),false,Why);
 S47Cryptid::ExemptNext(false);
 return bPlayed;
}
double FS47Happenings::MustFeelBetween(double From,double To,FString& OutId) const
{
 OutId.Empty();
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F)return -1.;
 double Best=-1.;
 const auto Take=[&](double At,const TCHAR* Id){if(At>From&&At<To&&S47Tension::MustFeel(Id)&&(Best<0||At<Best)){Best=At;OutId=Id;}};
 // night 1's turn (S47FirstDay.cpp: hours from the first day's midnight), still to come
 if(Night1On()&&!FirstDay.Done.Contains(TEXT("array_turn"))&&!F->HasFinding(FirstTurnKey)&&!BigOwns(1))Take(FirstTurnHour*3600.,TEXT("array_turn"));
 // tonight's drawn burst, not come today (its hour is the night's: past midnight over 24, from its day's midnight)
 if(const double* At=Plan.Find(TEXT("array_burst"));At&&PlanNight>0&&*At<30)
 {
  const double Clock=double(PlanNight-1)*86400.+*At*3600.;
  const int32* Last=LastDays.Find(TEXT("array_burst"));
  if(!(Last&&*Last==FS47FreeformSession::NightOf(Clock)))Take(Clock,TEXT("array_burst"));
 }
 return Best;
}
double FS47Happenings::PromiseOwnEnd(const FString& Id) const
{
 if(IsDanger(Id))return DangerUntil;
 const double* From=Plan.Find(Id);
 return From?S47Tension::OfferUntil(S47Tension::TriggersOn(),PlaceWaits.Contains(Id),*From+DrawWindow(),DangerUntil)+SitHeld.FindRef(Id):-1.; // (TRIGGERS-20261201, as Due)
}
bool FS47Happenings::MayStart(const FString& Id)
{
 if(ScenarioHolds())return false; // SCEN-N-FIX3-20261122: the same list FS47Calm asks
 // TENSION-20261127 slice 2: an act a CROSSTALK circle promised waits for the player there (not started elsewhere while it is open).
 if(M&&M->Freeform&&M->Freeform->CrosstalkHolds(Id,PromiseOwnEnd(Id)))return false;
 if(!M||!M->Rhythm)return true;
 // M1-FLOOR-20261112: the night's floor asks it loosened (FS47Rhythm::Loosens), only while it tries.
 // A scheduled lead may outlive a random draw's cooldown. The rhythm still owns the ground, rest and tiers.
 const TCHAR* Lead=SpineLeadOf(PlanNight);
 return bFloorTry||(Lead&&Id==Lead)?M->Rhythm->AllowFloor(FName(*Id)):M->Rhythm->Allow(FName(*Id));
}
void FS47Happenings::Say(const FString& Text,double In,float Secs){FSay S;S.Text=Text;S.In=In;S.Secs=Secs;Says.Add(S);}
void FS47Happenings::StepSays(double Dt)
{
 if(Says.IsEmpty())return;
 Says[0].In-=Dt;
 if(Says[0].In>0)return;
 const FSay S=Says[0];Says.RemoveAt(0);
 if(M&&M->UI)M->UI->Toast(S.Text,S.Secs);
}
void FS47Happenings::Deed(const FString& Text,bool bEcho)
{
 // Humour and F10 are never said back (cb_echo): only what the player really did.
 if(!bEcho||Now.bForced)return;
 Deeds.Remove(Text);Deeds.Add(Text);
 while(Deeds.Num()>5)Deeds.RemoveAt(0);
}
void FS47Happenings::Cb(const TArray<FString>& Lines,const FString& Voice,bool bWrong,TFunction<void()> OnHeard)
{
 if(!M||Lines.IsEmpty())return;
 static_cast<void>(bWrong);
 // ANYWHERE-20261108: OnHeard goes with the call wherever it waits, and is called once its first line is really heard; a call let
 // go unheard never calls it (S47Hap::CallMarks: nothing goes on the map for what nobody heard).
 const auto Hold=[this,&Lines,&Voice](TFunction<void()> Then){FHeldTip Held;Held.Lines=Lines;Held.Voice=Voice;Held.Until=Paced+240;Held.OnHeard=MoveTemp(Then);if(HeldTips.Num()>=3)HeldTips.RemoveAt(0);HeldTips.Add(MoveTemp(Held));};
 // CB-TRUCK-20261109: the CB is under the truck's dash and nowhere else. Away from it, a call waits a while for the player to sit in
 // the truck (StepTips), as a stranger's tip does; it is never put on the screen as a CB line out of the truck.
 if(!CanHearCb()){Hold(MoveTemp(OnHeard));return;}
 // The set's own sound and its HUD line, from the dash.
 if(FS47FieldRadio::CbSay(M,Lines,Voice,OnHeard))return;
 // MSG-ONE-20261109: Dale's voice on the walkie: the call waits for him (StepTips), as one away from the CB does, not as text over him.
 if(FS47FieldRadio::DaleOnAir(M)){Hold(MoveTemp(OnHeard));return;}
 // Busy, or no sound to play it with: the words, one after another.
 double In=0;for(const FString& L:Lines){Say(TEXT("CB: ")+L,In,float(S47CB::SecsOf(L))+1.5f);In+=S47CB::SecsOf(L)+.6;}
 if(OnHeard)OnHeard();
}
// DALEHINT-20261117: what is called once Dale has passed a report on (Report's OnHeard): the call's own, then his ask.
static TFunction<void()> S47HapByDale(TFunction<void()> OnHeard,TFunction<void()> OnDale)
{
 if(!OnDale)return OnHeard;
 if(!OnHeard)return OnDale;
 return [OnHeard,OnDale]{OnHeard();OnDale();};
}
void FS47Happenings::Tip(const TArray<FString>& Lines,const FString& Voice,const FString& Passed,TFunction<void()> OnHeard,TFunction<void()> OnDale)
{
 // CB-WALKIE: on the CB a stranger says it himself, in his own words; away from any CB Dale passes the gist on over the walkie.
 // With neither, it waits a while here for one of them: the gist is never read out over the CB in a driver's voice (the text critic).
 if(CanHearCb()){Cb(Lines,Voice,false,MoveTemp(OnHeard));return;}
 if(M&&M->FieldRadio.IsValid()&&M->FieldRadio->CarriedOrDesk(M)&&!Passed.IsEmpty()){FS47FieldRadio::Report(M,Passed,S47HapByDale(MoveTemp(OnHeard),MoveTemp(OnDale)));return;}
 FHeldTip H;H.Lines=Lines;H.Voice=Voice;H.Passed=Passed;H.Until=Paced+240;H.OnHeard=MoveTemp(OnHeard);H.OnDale=MoveTemp(OnDale);
 if(HeldTips.Num()>=3)HeldTips.RemoveAt(0);
 HeldTips.Add(MoveTemp(H));
}
void FS47Happenings::StepTips()
{
 if(HeldTips.IsEmpty()||!M||M->ModalOpen())return;
 if(HeldTips[0].Until<Paced){HeldTips.RemoveAt(0);return;}
 if(CanHearCb()&&!(M->CB.IsValid()&&M->CB->bBusy)&&!FS47FieldRadio::DaleOnAir(M)){FHeldTip H=MoveTemp(HeldTips[0]);HeldTips.RemoveAt(0);Cb(H.Lines,H.Voice,false,MoveTemp(H.OnHeard));}
 else if(M->FieldRadio.IsValid()&&M->FieldRadio->CarriedOrDesk(M)&&!HeldTips[0].Passed.IsEmpty()){FHeldTip H=MoveTemp(HeldTips[0]);HeldTips.RemoveAt(0);FS47FieldRadio::Report(M,H.Passed,S47HapByDale(MoveTemp(H.OnHeard),MoveTemp(H.OnDale)));}
}
FString FS47Happenings::Spoken(const FString& Title)
{
 // A sign's capitals are not what a driver calls a place (STATION 01 in the catalogue).
 if(Title.Contains(TEXT("STATION")))return TEXT("the old survey station up the track");
 bool bCaps=Title.Len()>3;for(const TCHAR C:Title)if(FChar::IsLower(C)){bCaps=false;break;}
 if(bCaps)return Title.ToLower();
 // Nobody on nineteen says the whole of "the salt lick and trough": the first of it does (the text critic, 8 November).
 FString Short=Title;int32 And=Short.Find(TEXT(" and "));
 if(And>4)Short=Short.Left(And);
 return Short;
}
void FS47Happenings::Noticed(const FString& Id,double Dist,const TCHAR* How,int32 Ser)
{
 if(!M||!M->Freeform)return;
 const bool bNear=Dist<0||Dist<S47Hap::NearByM;
 const double H=HourOfNight(M->Freeform->Clock());
 // Between eleven and one only what came near counts: a light far off or a word on the radio does not (StepLate).
 if(H>=23&&H<25&&bNear)bLate=true;
 const int32 Key=Ser>0?Ser:Now.Serial;
 if(Key<=0||NoticedSerials.Contains(Key))return;
 NoticedSerials.Add(Key);
 // DREAD-20261110: what is first seen out there is felt too (a bought hit; nothing without the files, and never twice for one thing).
 if(How&&FCString::Strstr(How,TEXT("sight"))&&M->FieldRadio)
 {
  const int32 Scare=FS47EncounterSound::ScareFor(Id.IsEmpty()?Now.Id:Id,Dist);
  if(Scare>=0)M->FieldRadio->Scare(Scare,Dist<0?1.:FMath::Clamp(1.-Dist/600.,.3,1.));
 }
 const bool bForced=Ser<=0&&Now.bForced;
 if(!bForced){++Tally.NNoticed;NoticedNight=FS47FreeformSession::NightOf(M->Freeform->Clock());if(bNear)++Tally.NNear;if(Dist<1e5)Tally.Nearest=FMath::Min(Tally.Nearest,FMath::Max(0.,Dist));LullNoticed();} // M1-LULL-20261122
 // FELT-WEEK1-REST-20261114 (8): what he took in leaves one plain line on tonight's sheet (FS47NightLog::NoteFelt keeps it to one)
 if(!bForced&&M->Freeform->NightLog)
 {
  const FString Kind=How?FString(How):FString();
  M->Freeform->NightLog->NoteFelt(Kind.Contains(TEXT("sight"))?TEXT("Something out there caught my eye. I could not say what it was.")
   :Kind.Contains(TEXT("radio"))?TEXT("Something on the radio I could not place.")
   :TEXT("Heard something out there I could not place."));
 }
 if(!bForced&&M->Rhythm)M->Rhythm->TensionFelt(Id.IsEmpty()?Now.Id:Id,Dist,How?FString(How):FString(TEXT("here"))); // TENSION-20261127 slice 1: felt, not fired
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening %s noticed day %d %s %s by %s%s"),Id.IsEmpty()?*Now.Id:*Id,M->Freeform->Day(),*S47Hap::ClockText(M->Freeform->Clock()),Dist<0?TEXT("at the player"):Dist>=1e5?TEXT("far off"):*FString::Printf(TEXT("at %.0f m"),Dist),How?How:TEXT("here"),bForced?TEXT(", F10"):TEXT(""));
}
void FS47Happenings::CloseTally(int32 NewNight)
{
 if(Tally.Night>0&&Tally.Night!=NewNight)
 {
  UE_LOG(LogS47Happen,Display,TEXT("%s"),*SummaryText());
 }
 if(Tally.Night!=NewNight){Tally=FTally();Tally.Night=NewNight;NoticedSerials.Reset();}
}
// The tour greps "summary: N started, N noticed": those first fields keep their meaning (happenings alone); what the other
// systems met follows them (M1-MEASURE-20261113), then the two together.
FString FS47Happenings::SummaryText() const
{
 FString Line=FString::Printf(TEXT("S47: happenings night %d summary: %d started, %d noticed, %d of them near (under %.0f m), %d dangers met, nearest %s, %d refusals"),Tally.Night,Tally.NStarted,Tally.NNoticed,Tally.NNear,S47Hap::NearByM,Tally.NMet,Tally.Nearest<1e8?*FString::Printf(TEXT("%.0f m"),Tally.Nearest):TEXT("none"),Tally.NRefused);
 Line+=FString::Printf(TEXT(", other noticed: %d"),Tally.NOther);
 if(Tally.Other.Num())
 {
  TArray<FString> Parts;for(const TPair<FString,int32>& O:Tally.Other)Parts.Add(FString::Printf(TEXT("%s %d"),*O.Key,O.Value));
  Line+=TEXT(" (")+FString::Join(Parts,TEXT(", "))+TEXT(")");
 }
 Line+=FString::Printf(TEXT(", all noticed: %d"),Tally.NNoticed+Tally.NOther);
 return Line;
}
void FS47Happenings::OtherNoticed(const TCHAR* Kind,const FString& Key)
{
 if(!Kind||!*Kind)return;
 const FString Once=FString(Kind)+TEXT("|")+Key;
 if(Tally.OtherKeys.Contains(Once))return;
 Tally.OtherKeys.Add(Once);++Tally.NOther;LullNoticed(); // M1-LULL-20261122
 const FString KindText(Kind);
 if(M&&M->Rhythm)M->Rhythm->TensionOther(KindText); // TENSION-20261127 slice 1
 Tally.LastOther=KindText; // SAVE-VHS-20261122: the last kind noticed (a repeated kind moves no row), for the save sleeve
 TPair<FString,int32>* Row=Tally.Other.FindByPredicate([&KindText](const TPair<FString,int32>& O){return O.Key==KindText;});
 if(Row)++Row->Value;
 else Tally.Other.Emplace(KindText,1);
 UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d: other noticed, %s (%s)"),Tally.Night,Kind,Key.IsEmpty()?TEXT("-"):*Key);
}
void FS47Happenings::TellOther(US47Main* Main,const TCHAR* Kind,const FString& Key)
{
 if(Main&&Main->IsFreeform()&&Main->Freeform&&Main->Freeform->Happenings)Main->Freeform->Happenings->OtherNoticed(Kind,Key);
}
void FS47Happenings::Refused(const FString& Id,const FString& InWhy)
{
 // TRIGGERS-20261201 (s47.tension.Triggers): turned away for where the player is, a draw becomes an offer that waits at its place (Due)
 if(S47Tension::TriggersOn()&&PlaceRefusal(InWhy)&&Plan.Contains(Id)&&!PlaceWaits.Contains(Id))
 {
  PlaceWaits.Add(Id);
  UE_LOG(LogS47Happen,Display,TEXT("S47: tension night %d: offer %s waits at its place until %s (%s)"),PlanNight,*Id,*S47Hap::ClockText(FMath::Fmod(DangerUntil,24.)*3600.),*InWhy);
 }
 // SUBSTITUTE-20261127: "the rhythm says not now" names the rhythm's own reason, and the last refusal is kept for the night's end
 FString Why=InWhy;
 if(S47Tension::SubstituteOn())
 {
  if(Why==TEXT("the rhythm says not now")&&M&&M->Rhythm)
  {
   const FS47Verdict V=M->Rhythm->May(FName(*Id),M->Rhythm->ReadNow());
   if(!V.bMay)Why+=FString::Printf(TEXT(" (%s)"),*V.Why.ToString());else if(ScenarioHolds())Why+=TEXT(" (a scenario holds the night)");else if(M->Freeform&&M->Freeform->CrosstalkHolds(Id,PromiseOwnEnd(Id)))Why+=TEXT(" (held for a CROSSTALK promise)");
  }
  LastNo.Add(Id,Why);
 }
 // Each reason a draw is turned away for, once a night, so that a draw never dies without the log saying why.
 const FString Key=Id+TEXT("|")+Why;
 if(RefusedSaid.Contains(Key))return;
 RefusedSaid.Add(Key,Why);++Tally.NRefused;
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening %s refused day %d %s: %s"),*Id,M&&M->Freeform?M->Freeform->Day():0,M&&M->Freeform?*S47Hap::ClockText(M->Freeform->Clock()):TEXT("--:--"),*Why);
}
FVector FS47Happenings::PlayerAt() const
{
 if(!M||!M->Player)return FVector::ZeroVector;
 if(const FS47DriveController* D=Driving()?M->World->CabDrive():nullptr)return D->Pos;
 return M->Player->Pos;
}
double FS47Happenings::AwayFrom(const FVector& At) const{const FVector P=PlayerAt();return FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(P.X,P.Z));}
double FS47Happenings::AwayNow(const FString& Id) const
{
 FVector At;
 if(Now.Id==Id&&LiveAt(At))return AwayFrom(At);
 if(const TCHAR* Kind=S47Hap::SiteKindOf(Id);*Kind)
 {
  const FSite* S=SiteOf(Kind);if(!S)return -1;
  if(WorldOf(S->X,S->Z,At))return AwayFrom(At);
  // On another ground: road-local, as far as the land goes.
  double Px=0,Pz=0;if(PlayerRoad(Px,Pz))return FVector2D::Distance(FVector2D(S->X,S->Z),FVector2D(Px,Pz));
 }
 return -1;
}
bool FS47Happenings::TakePointOut(FS47FreeformDirector* Director,int32 Night)
{
 if(!Director)return true;
 if(!Director->MayPointOut(Night))return false;
 Director->NotePointOut(Night);return true;
}
// D45-20261110 (D45-26): the first night's burst and unease, from the seed, the same in any Continue.
double FS47Happenings::FirstBurstHour(int32 Seed){return FirstBurstHourFor(Seed,FirstHourOn());}
// FIRSTHOUR-20261122: with the first hour, 22:00 to 22:15 (the same roll), so that it comes before the hiss's lesson is forgotten
double FS47Happenings::FirstBurstHourFor(int32 Seed,bool bFirstHour){return FirstBurstFrom+(bFirstHour?.25:FirstBurstSpan)*FS47NightRhythm::Roll(Seed,1,0x42555253u+1u);}
double FS47Happenings::FirstUneaseHour(int32 Seed)
{
 const double Burst=FirstBurstHour(Seed),Own=FirstBurstFrom+FirstBurstSpan*FS47NightRhythm::Roll(Seed,1,0x55415400u);
 // Not on top of the burst: half an hour off it, still inside the same window.
 if(FMath::Abs(Own-Burst)>=.4)return Own;
 return Burst<FirstBurstFrom+FirstBurstSpan*.5?Burst+.5:Burst-.5;
}
bool FS47Happenings::FirstBurstOwed(int32 Night) const
{
 static const FString BurstId(TEXT("array_burst")); // (FIRSTHOUR-20261122: asked each frame by the mission on the first night: no string made)
 if(Night!=1||PlanNight!=1||!Plan.Contains(BurstId)||LastDays.Contains(BurstId)||Now.Id==BurstId||!M||!M->Freeform)return false;
 return HourOfNight(M->Freeform->Clock())<FirstBurstUntil;
}
bool FS47Happenings::Stirred(const TArray<FStir>& Near,double X,double Z,int32 Day)
{
 for(const FStir& S:Near)if(S.Night<=Day&&S.Night>=Day-StirNights&&FVector2D::Distance(FVector2D(S.X,S.Z),FVector2D(X,Z))<=StirReach)return true;
 return false;
}
bool FS47Happenings::StirredNear(double X,double Z) const
{
 if(!M||!M->Freeform)return false;
 TArray<FStir> Near=Past;
 for(const FSite& S:Sites)Near.Add({S.X,S.Z,S.Night});
 return Stirred(Near,X,Z,M->Freeform->Day());
}
bool FS47Happenings::IsNightFinding(const FString& Id)
{
 for(const TCHAR* K:S47Hap::NightKeys)if(Id.StartsWith(K)&&(S47M1::Reach()||!S47Hap::ReachKey(K)))return true;
 return false;
}
TArray<FString> FS47Happenings::NightFindingKinds()
{
 TArray<FString> Out;
 for(const TCHAR* K:S47Hap::NightKeys){FString Kind=K;Kind.RemoveFromEnd(TEXT("_d"));Kind.RemoveFromEnd(TEXT("_"));Out.AddUnique(Kind);}
 return Out;
}
FString FS47Happenings::NightFindingKind(const FString& Id)
{
 for(const TCHAR* K:S47Hap::NightKeys)if(Id.StartsWith(K)&&(S47M1::Reach()||!S47Hap::ReachKey(K))){FString Kind=K;Kind.RemoveFromEnd(TEXT("_d"));Kind.RemoveFromEnd(TEXT("_"));return Kind;}
 return FString();
}
FString FS47Happenings::RestBlock() const
{
 if(Now.Id==TEXT("big_night"))return TEXT("Not now. Not with every light in the place doing that.");
 if(!Now.bDanger||!Now.bMet)return FString();
 if(Now.Id==TEXT("car_light"))return TEXT("Not with that light still over the truck.");
 if(Now.Id==TEXT("hitchhiker"))return TEXT("Not with her out there.");
 if(Now.Id==TEXT("figure_near"))return TEXT("Not with that out there in the dark.");
 return TEXT("Not with that voice on the set.");
}
bool FS47Happenings::HoldsTaking() const{return (!Now.Id.IsEmpty()&&Now.bDanger&&Now.Watch>Now.Age)||bSiegeTaking||bGradeTaking;}
 // (SCEN-SIEGE-20261122: the siege's own taking is the siege's meeting) (SCEN-GRADE-20261122: and the grade's held legs)
void FS47Happenings::MeetDanger()
{
 if(Now.bMet||!Now.bDanger||Now.Id.IsEmpty())return;
 Now.bMet=true;
 if(!Now.bForced){++MetTotal;++Tally.NMet;}
 if(M&&M->Rhythm)M->Rhythm->Began(FName(*Now.Id));
 const double Away=AwayNow(Now.Id);
 Noticed(Now.Id,Away,TEXT("meeting it"));
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening %s met after %.0f s, %s: the night's danger"),*Now.Id,Now.Age,Away<0?TEXT("at the player"):*FString::Printf(TEXT("%.0f m from the player"),Away));
}
// Out on foot while it watches: the light comes down over the player, and that is this meeting (S47Taken::RulesAllow, SameMeeting).
void FS47Happenings::StepWatch()
{
 if(Now.Id.IsEmpty()||Now.Watch<=Now.Age||Now.Stage>=7||!M->Freeform)return;
 auto* F=M->Freeform.Get();
 if(Driving()||!Outdoors()||!F->Taken||F->Taken->Busy()||!M->Player)return;
 // The light over the figure comes down where it stood: run far enough from there and it does not reach (StepFigure ends it).
 if(Now.Id==TEXT("figure_near")&&AwayFrom(Now.At)>75)return;
 const FVector Above(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 MeetDanger();
 // CLOSE-ENCOUNTERS-20261118 (CE-4, the rarest): the light takes only on a taking night, or when they have been provoked (their attention
 // at its visit level, an answer tonight); otherwise it goes up and away, as when the rules would not have it.
 const bool bTakes=Now.bForced||S47CloseEncounter::LightTakes(F->Seed(),FS47FreeformSession::NightOf(F->Clock()),NightHour(F->Clock()),F->Provoked(),F->Taken->CaseTakeHere(F)); // WEEKCASE-E-20261127: the case's own place
 if(bTakes&&F->Taken->BeginOver(ES47Taker::Roswell,Now.Title.IsEmpty()?FString(TEXT("the road")):Now.Title,Above,Now.bForced))
 {
  Now.Stage=8;
  UE_LOG(LogS47Happen,Display,TEXT("S47: happening %s: out on foot under it, the light comes down"),*Now.Id);
 }
 else
 {
  // The rules would not have it (or it could not be): the light goes up and away instead.
  Now.Stage=7;Now.Watch=-1;
  UE_LOG(LogS47Happen,Display,TEXT("S47: happening %s: out on foot under it, and it goes up"),*Now.Id);
 }
}
void FS47Happenings::PutAway(const FString& Id)
{
 static const TCHAR* const What[][2]={{TEXT("car_dies"),TEXT("passer")},{TEXT("landing"),TEXT("lander")},{TEXT("car_light"),TEXT("lander")},{TEXT("cb_echo"),TEXT("lander")},{TEXT("hitchhiker"),TEXT("hitcher")},
  {TEXT("humor"),TEXT("car")},{TEXT("humor"),TEXT("singer")},{TEXT("humor"),TEXT("hairy")},{TEXT("humor"),TEXT("zet")},{TEXT("phone_empty"),TEXT("phone")},{TEXT("horizon_figure"),TEXT("shade")},
  {TEXT("room6_tv"),TEXT("tvlight")},{TEXT("town_blackout"),TEXT("townglow")},{TEXT("animals_flee"),TEXT("rabbits")},{TEXT("dust_devil"),TEXT("devil")},{TEXT("figure_near"),TEXT("shade")},{TEXT("figure_near"),TEXT("lander")},
  {TEXT("big_night"),TEXT("bigglow_column")},{TEXT("big_night"),TEXT("bigglow_fall")},{TEXT("big_night"),TEXT("bigglow_rise")},{TEXT("big_night"),TEXT("bigflash")},
  {TEXT("eyes_window"),TEXT("eyes")},{TEXT("beam_figure"),TEXT("shade")},{TEXT("dish_lights"),TEXT("lander")}, // (N1110: the camera moments')
  {TEXT("cemetery_lamp"),TEXT("lantern")},{TEXT("shack_lamp"),TEXT("shacklamp")},{TEXT("road_flare"),TEXT("flare")}}; // NIGHT31-PLACES-20261114
 if(M&&IsValid(M->Web.Get()))for(const auto& W:What)if(Id==W[0])for(const auto& P:Props)if(P&&P->Kind==W[1])ShowProp(*P,false);
 // The body a figure or a glimpse was given (glimpse_*), whichever it was.
 if((Id==TEXT("horizon_figure")||Id==TEXT("figure_near")||Id==TEXT("road_glimpse")||Id==TEXT("beam_figure"))&&M&&IsValid(M->Web.Get()))for(const auto& P:Props)if(P&&P->Kind.StartsWith(TEXT("glimpse_")))ShowProp(*P,false);
 if(Id==TEXT("room6_tv")&&M&&IsValid(M->Audio))M->Audio->TvHiss({});
 if(Id==S47ArcadeWakes::Id)PutAwayArcade(); // ARCADE-WAKES-20261122: the tune stopped, the cabinet let go
}
bool FS47Happenings::StartEvent(const FString& Id,const FString& Variant,bool bForced,FString& Why)
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->Active()||!M->IsFreeform()){Why=TEXT("Freeform only");return false;}
 if(!bForced&&F->InTutorial()){Why=TEXT("the first shift");return false;}
 // UFO-CLOSE-20261203: a craft pass or the light at SARO's windows holds the night (and every stall these events start)
 if(!bForced&&S47UfoClose::CraftNow()){Why=TEXT("a craft holds the night");return false;}
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 const TCHAR* SpineLead=SpineLeadOf(Night);
 const bool bSpine=!bForced&&SpineLead&&Id==SpineLead;
 if(bSpine&&!Due(Id)){Why=TEXT("outside the lead's window or already played");return false;}
 // CRYPTID-QUIET-20261203 (S47Cryptid): in a cryptid's quiet none of the crew's things start (the Hive keeps off; no clock runs ahead),
 // and with s47.cryptid.Arc the woman by the road only on her one night of week three. Never the spine's lead, a big night or a promise kept.
 if(!bForced&&!bSpine&&S47Cryptid::Refuses(Id,F->Seed(),Night,S47Cryptid::Yields()?1.:S47Cryptid::Here(),Why))return false;
 // LOUD-SLOTS-20261203 (s47.hive.LoudSlots, review A): the Hive's hook act only with room in the night's loud budget (counted when shown)
 if(!bForced&&!bSpine&&!S47HiveAuthor::HookMay(Id,Night,NightHour(F->Clock()))){Why=S47NightShape::Holds(S47LoudSlots::ESys::Hook,Night,NightHour(F->Clock()),false,Id)?TEXT("waiting for the night's peak"):TEXT("no loud slot left tonight");return false;} // (NIGHT-SHAPE-20261203)
 const bool bGround=!S47Hap::Background(Id);
 if(Id==TEXT("big_night")&&!bForced)
 {
  FS47FieldTicker::CancelForTest();
  FS47HiveFieldManifest::CancelForTest();
 }
 if(bGround&&!Now.Id.IsEmpty()){Why=FString::Printf(TEXT("%s is on"),*Now.Id);return false;}
 if(!bForced&&bGround&&Id!=TEXT("big_night")&&S47NightTally::Busy()){Why=TEXT("another loud act is under way");return false;}
 // CRIT9-20261109: from ten to two the night is the week's case's (FS47WeekCase::HoldsFarm): nothing on the ground but the humor.
 const bool bRoadToCase=bSpine&&Night==7&&F->WeekCase&&!F->WeekCase->HoldsGround();
 // HUMOR-LATE-20261203 (s47.happen.HumorLate): the humour's exception is gone; the week's case holds its night from it too
 if(!bForced&&bGround&&(Id!=TEXT("humor")||S47HumorLate::On())&&((!bRoadToCase&&FS47WeekCase::HoldsFarm(M))||FS47WeekCasePost::HoldsPlace(M))){Why=TEXT("the week's case has the night");return false;}
 // D46-20261110 (D46-11): the event's script may hold it back by its gates (Content/Director/Events/<id>.json); never an F10 start.
 if(!bForced&&!S47EventScript::Allows(M,Id,Why))return false;
 // N1110 (ANIMALS-20261108): out on foot, the animals go first (a covey up all at once, a coyote stopped and staring) and the event follows
 // a few seconds later (FS47AnimalWarn, its scripts animals_warn_*.json); once a night at most, and only when the event is likely to come.
 if(!bForced&&FS47AnimalWarn::Warned(Id))
 {
  if(!AnimalWarn)AnimalWarn=MakeShared<FS47AnimalWarn>(M);
  const bool bLamp=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn;
  const bool bFit=(SituationNow()&S47Hap::NeedFoot)&&(Id!=TEXT("beam_figure")||bLamp)&&(Id!=TEXT("dish_lights")||M->Web->Area()==TEXT("saro"));
  // M1-FLOOR-20261113: the rhythm first (loosened as the floor asks it), so that the animals never go up for what may not follow. The
  // tour's night 12: the floor's figure was held for the animals during a rest at 03:00, and came back refused at 03:23.
  if(bFit&&AnimalWarn->WouldAsk(Id,FS47FreeformSession::NightOf(F->Clock()))&&!MayStart(Id)){Why=TEXT("the rhythm says not now");return false;}
  if(!AnimalWarn->Hold(Id,Variant,bFit,Why))return false;
 }
 bool bOk=false;const int32 SitesBefore=Sites.Num();
 if(Id==TEXT("car_dies"))bOk=BeginCar(bForced,Why);
 else if(Id==TEXT("clock_ahead"))bOk=BeginAhead(bForced,Why);
 else if(Id==TEXT("cattle_ring"))bOk=BeginCattle(bForced,Why);
 else if(Id==TEXT("cb_stranded"))bOk=BeginStranded(Variant,bForced,Why);
 else if(Id==TEXT("cb_echo"))bOk=BeginEcho(bForced,Why);
 else if(Id==TEXT("landing"))bOk=BeginLanding(bForced,Why);
 else if(Id==TEXT("hitchhiker"))bOk=BeginHitcher(bForced,Why);
 else if(Id==TEXT("stranded_rv"))bOk=BeginRv(bForced,Why);
 else if(Id==TEXT("humor"))bOk=BeginHumor(Variant,bForced,Why);
 else if(Id==TEXT("figure_near"))bOk=BeginFigure(Variant,bForced,Why);
 else if(Id==TEXT("big_night"))bOk=BeginBig(Variant,bForced,Why);
 else bOk=BeginMore(Id,Variant,bForced,Why);
 if(!bOk)return false;
 if(bSpine&&Night!=6&&Night!=7){SpineDone.Add(Night);UE_LOG(LogS47Happen,Display,TEXT("S47: spine night %d: %s begins, the night's lead"),Night,*Id);} // TOM-1127-22
 ++Serial;TryAt.Remove(Id);
 // Its start on the night's clock, for what is measured in the night's minutes.
 if(Now.Id==Id&&Now.Clock<=0)Now.Clock=F->Clock();
 if(!bForced)++Tally.NStarted;
 // What stays out on the land is saved from now, so its day is too. What holds the ground counts its day when it is over
 // (EndEvent): one cut short by a Continue may be drawn again (or carries on, S47Hap::Resumable).
 const FSite* Made=Sites.Num()>SitesBefore?&Sites.Last():nullptr;
 if(Now.Id!=Id||bForced)LastDays.Add(Id,F->Day());
 // A danger is counted when the player meets it (MeetDanger), not when it is drawn.
 // NIGHT31-PLACES review: one of the places' that holds the ground is counted when the player notices it (S47NightPlaces.cpp), so that
 // one never noticed spends neither the night's start nor its cooldown.
 // ARCADE-WAKES-20261122: so is the cabinet outside the diner (S47ArcadeWakes.cpp), counted as it is seen or heard.
 if(M->Rhythm&&!IsDanger(Id)&&!(PlaceDef(Id)&&!S47Hap::Background(Id))&&Id!=S47ArcadeWakes::Id)M->Rhythm->Began(FName(*Id));
 // Between 23 and 01 only what was noticed near counts (StepLate): these are heard or felt as they start, the others when seen.
 // A word on the radio is noticed, but far: it does not count as something near.
 const double Away=AwayNow(Id);
 static const TCHAR* const AtOnce[]={TEXT("car_dies"),TEXT("clock_ahead"),TEXT("dogs_hush"),TEXT("town_blackout"),TEXT("hood_warm"),TEXT("truck_tracks"),TEXT("animals_flee")};
 for(const TCHAR* A:AtOnce)if(Id==A&&!(Id==TEXT("town_blackout")&&Now.Id==Id&&Now.Variant==TEXT("horizon")))Noticed(Id,Id==TEXT("dogs_hush")?Away:-1.,Id==TEXT("dogs_hush")?TEXT("sound"):TEXT("here"),Serial);
 // (ANYWHERE-20261108: a stuck driver passed on by Dale is noticed when Dale has said it, CallHeard; his truck is not heard of till then.)
 const FSite* Rig=Id==TEXT("cb_stranded")?SiteOf(TEXT("truck")):nullptr;
 if((Id==TEXT("cb_stranded")&&!(Rig&&!Rig->bHeard))||Id==TEXT("array_burst")||Id==TEXT("am_caller"))Noticed(Id,1e6,TEXT("the radio"),Serial);
 if(Made&&Made->bHeard)Noticed(Id,1e6,TEXT("the radio"),Made->Serial);
 if(Id==TEXT("phone_empty")&&Away>=0&&Away<60)Noticed(Id,Away,TEXT("sound"),Serial);
 // Where it is: the place it stands at or was heard of, for the log (the catalogue logs its own draws).
 const FString AtTitle=Made?FString::Printf(TEXT("%s (%s)"),*Made->Title,*Made->Place):Now.Id==Id&&!Now.Title.IsEmpty()?FString::Printf(TEXT("%s (%s)"),*Now.Title,*Now.Place):FString(TEXT("where the player is"));
 const FString& PlaceId=Made?Made->Place:Now.Place;
 if(!PlaceId.IsEmpty()&&F->EventPlaces)FS47EventPlaces::LogPick(Id,F->EventPlaces->Find(PlaceId),TEXT("night event"));
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening start %s%s day %d %s in %s at %s, %s%s"),*Id,Now.Id==Id&&!Now.Variant.IsEmpty()?*FString::Printf(TEXT(" (%s)"),*Now.Variant):TEXT(""),F->Day(),*S47Hap::ClockText(F->Clock()),*M->Web->Area(),*AtTitle,Away<0?TEXT("no distance"):*FString::Printf(TEXT("%.0f m from the player"),Away),bForced?TEXT(", F10"):TEXT(""));
 // D46-5-20261110: the player's own thought as it starts (S47Thoughts: its own pool, one in 90 real seconds, through the one queue).
 // PLAYTEST-D74-20261115 (Tom: the text came before anything was seen): the rabbits' thought comes once they have gone by (StepMore).
 // ANCHOR-ROAD-20261203: a crossing the bend holds out of sight thinks when it shows (StepMore), not now.
 if(Id!=TEXT("animals_flee")&&!(Id==TEXT("road_glimpse")&&Now.Id==Id&&S47RoadAnchors::GlimpseWaiting(Now.Serial)))S47Thoughts::Think(M,Id);
 M->RequestAutosave();
 return true;
}
void FS47Happenings::EndEvent(bool bEvidence)
{
 if(Now.Id.IsEmpty())return;
 const FString Id=Now.Id;const bool bDanger=Now.bDanger,bMet=Now.bMet,bForced=Now.bForced;
 const double Away=AwayNow(Id);const bool bNoticed=NoticedSerials.Contains(Now.Serial);
 if(Id==TEXT("road_glimpse")&&bGuardLive){bGuardLive=false;GuardCrossed(Now.bSeen);} // SCEN-CATTLEGUARD-20261121
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening end %s after %.0f s (%.0f min of the night)%s%s, %s, %s"),*Id,Now.Age,M&&M->Freeform&&Now.Clock>0?(M->Freeform->Clock()-Now.Clock)/60.:0.,bEvidence?TEXT(", kept"):TEXT(""),bDanger?(bMet?TEXT(", met"):TEXT(", never met")):TEXT(""),bNoticed?TEXT("noticed"):TEXT("not noticed"),Away<0?TEXT("no distance"):*FString::Printf(TEXT("%.0f m from the player"),Away));
 PutAway(Id);
 if(Id==TEXT("big_night"))EndBigEffects();
 if(M&&M->Audio)M->Audio->Stop(TEXT("hapEngine"),.6f);
 // The truck's lights are never left out by an event cut short.
 if(bDimmed&&M&&M->World){M->World->Trouble.Dim=1;bDimmed=false;}
 if(M&&M->Freeform&&!bForced)LastDays.Add(Id,M->Freeform->Day());
 // The voice is spent once it has been heard; unheard, it may still come.
 if(Id==TEXT("cb_echo")&&bMet)bEchoArmed=false;
 if(PlaceDef(Id))S47Gaze::ClosePrefix(TEXT("place:")); // GAZE-20261203: a place ended by any way: its gaze line (EndPlace's already closed it)
 S47RoadAnchors::CloseAct(Id); // ANCHOR-ROAD-20261203: ended by any way: the bend's or the mirror's hold dropped, its gaze line written
 Now=FActive();
 // A danger nobody met is followed by the short rest, not the long one.
 if(M&&M->Rhythm)M->Rhythm->Ended(FName(*Id),!bDanger||bMet);
 if(M)M->RequestAutosave();
}
void FS47Happenings::Step(double Dt)
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->Active()||!M->IsFreeform()||!M->Web||!M->Player||!M->World||!Life.IsValid())return;
 S47Unlocks::Watch(M,BigRound,BigNight,BigLive(),BigHas(TEXT("unseen")),BigHas(TEXT("forced"))); // INVASION-UNLOCK-20261116 (the rule behind its switch)
 if(Scene.Get()!=M->Web.Get()){Props.Reset();Scene=M->Web;Sight.Init(M);if(M->Audio)for(const FString& K:LoopsOn)M->Audio->Stop(K,.3f);LoopsOn.Reset();} // (AFTER-TAKEN-20261109: a new scene stops what was looping, the projector or the generator, instead of forgetting it still plays)
 // The Cosmic one breathes and its stars drift while it is out there.
 for(const auto& P:Props)if(P&&P->bShown)for(S47TripoNew::FCosmicGlow& G:P->Cosmic)S47TripoNew::StepCosmicGlow(G,Dt);
 // UFO-TWINKLE-20261110: the glow of passer / lander / bigglow_fall twinkles as the sky lights do (FS47SkyGlint at a quarter pace, one phase per
 // lamp): a slow size drift on the glow balls of passer and lander, and colour on the point lights. Calm flashes damp it.
 if(!FS47SkyGlint::Plain())for(int32 Pi=0;Pi<Props.Num();++Pi)if(const auto& P=Props[Pi];P&&P->bShown&&(P->Kind==TEXT("passer")||P->Kind==TEXT("lander")||P->Kind==TEXT("bigglow_fall")))
 {
  const double Damp=M->Flow&&M->Flow->bCalmFlash?.2:1.;
  if(P->Kind!=TEXT("bigglow_fall")&&!P->Lamps.IsEmpty())
  {
   double Swell=1.;FS47SkyGlint::Gains(M->T*.25,200+Pi*4,FMath::DegreesToRadians(20.),&Swell);
   P->GlowK=1.+Damp*(Swell-1.);P->bPosed=false; // posed again at this size (PoseProp)
  }
  for(int32 Li=0;Li<P->Lamps.Num();++Li)if(UPointLightComponent* Lc=P->Lamps[Li].L.Get())
  {
   const FVector Gain=FS47SkyGlint::Gains(M->T*.25,200+Pi*4+Li,FMath::DegreesToRadians(20.));
   const double Mean=(Gain.X+Gain.Y+Gain.Z)/3.;
   Lc->SetLightColor(P->Lamps[Li].Base*FLinearColor(float(1.+Damp*(Gain.X/Mean-1.)),float(1.+Damp*(Gain.Y/Mean-1.)),float(1.+Damp*(Gain.Z/Mean-1.))));
  }
 }
 // Tom 12 Nov (d60): a running tap does not run on while the night is held (the reel deck, a console): its 22 s are night seconds,
 // so it was heard for as long as the hold lasted. It stops with the hold.
 if(F->Held()){if(Uneasy.I==5)EndUneasy();StepGeiger(0);StopDriveOutIdle(.3);return;} // (PLAY-1126-08: the drive-out's idle is not held on; it comes back with the step)
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 if(Night!=PlanNight)PlanTonight(Night);
 // What lasts is measured at the night's pace (NightPace): at x1 in play nothing changes.
 const double Pc=NightPace();Paced+=Dt*Pc;
 if(AheadSeconds>0&&AheadNight!=Night){AheadSeconds=0;UE_LOG(LogS47Happen,Display,TEXT("S47: happening clock_ahead over: the dash agrees again"));}
 const FString Area=M->Web->Area();
 if(Area!=LastArea){LastArea=Area;HideAll();for(const auto& P:Props)if(P)P->bPosed=false;}
 StepSays(Dt);
 if(!Now.Id.IsEmpty())StepEvent(Dt*Pc);
 StepSignal(); // CLOSE-ENCOUNTERS-20261118 (CE-5)
 StepSites(Dt);
 SiteSounds();
 StepTips();
 StepCalls(); // ANYWHERE-20261108
 StepReach(); // M1-REACH-20261121 (S47M1Reach.cpp): what lies out on the land, told of to a player under a roof
 StepAmWord(); // and 1420's caller, said again by Dale at SARO
 StepGrade(Dt); // SCEN-GRADE-20261122 (S47GradePlay.cpp): its own nights (31 to 40) and hours; its held legs are the night's danger and ask for it
 StepCattleGuard(Dt); // SCEN-CATTLEGUARD-20261121 (S47CattleGuardPlay.cpp): it keeps to its own nights, hours and rules
 StepSiege(Dt); // SCEN-SIEGE-20261122 (S47SiegePlay.cpp): scenario L, nights 34 to 45; the siege is the night's danger and asks for it, a taking the gate
 StepFarSigns(Dt); // M1-FARSIGNS-20261121 (S47FarSignsPlay.cpp): the far signs of C, E, F and G for the player at SARO or on the road
 StepDriveOut(Dt); // PHOTO-LOOP-20261122 (S47DriveOut.cpp): once in four nights, two lights by a far gate, called in; harmless
 StepFigureBack(); // PHOTO-SNEAK-20261130 (4): figure_near's second look, once a night
 StepPump(Dt); // SCEN-PUMP-20261122 (S47PumpPlay.cpp): its own nights (33 to 42), hours and tiers; its coming at the player is the night's danger and asks for it
 StepCairn(Dt); // SCEN-CAIRN-20261121 (S47CairnPlay.cpp): it keeps to its own nights, hours and rules, and is never a danger
 StepSchoolYard(Dt); // SCEN-SCHOOLYARD-20261121 (S47SchoolYardPlay.cpp): its forewarnings are never a danger; its visit asks the rhythm for the night's one
 StepShadowMan(Dt); // SCEN-SHADOWMAN-20261121 (S47ShadowManPlay.cpp): its own nights (22 to 30), hours and rules; the chase and the lost time are the night's danger and ask for it
 StepHaulroad(Dt); // SCEN-HAULROAD-20261122 (S47HaulroadPlay.cpp): scenario N, nights 36 to 46 from 22:00; the lift and the lunge are the night's danger and ask for it
 StepCe5(Dt); // SCEN-CE5-20261121 (S47ExposedPlay.cpp): scenario H, its own nights and hours; its answer makes the night exposed
 StepExposed(Dt); // the exposed night and its dread ladder, until the morning's traces
 StepRedHill(Dt); // SCEN-REDHILL-20261122 (S47RedHillPlay.cpp): scenario M, nights 35 to 45, 22:00 to 03:00; its faint and its taking are the night's danger and ask for it
 StepBigAfter();
 // The night by its own rules: only where a real game is played (or a test asks for them), never in the first shift.
 // The first big night asks for itself in the first shift too (it waits for the shift to end, and is never lost to it).
 if(F->RulesLive()||bBigDevNatural)StepBigDue();
 // (SCEN-CATTLEGUARD-20261121: the cattle guard's game test keeps the night to its scenario alone.)
 // (SCEN-CAIRN-20261121: the cairn's game test keeps the night to its scenario alone.)
 // (SCEN-SCHOOLYARD-20261121: so does the schoolyard's.)
 // (SCEN-SHADOWMAN-20261121: so does the shadow man's.)
 // (SCEN-CE5-20261121: so does the exposed night's.)
 // (SCEN-REDHILL-20261122: and the red light's.)
 if(F->RulesLive()&&!F->InTutorial()&&!bGuardTest&&!bCairnTest&&!bYardTest&&!bCe5Test&&!bShadowTest&&!bRedHillTest)
 {
  LeaveMissedSpineTrace(Night);
  StepSpineRows(); // TOM-1127-22: the cow not looked at by dawn, the slip the morning after a miss
  StepSpineBeats(Dt); // TOM-1127-22 (s47.spine.Weeks24b): the chain's beats on nights 10, 19, 21 and 25, their misses and slips
  StepSwap();
  // LEAD-FIX-20261110: a landing a slip pointed at, sitting (StartLanding gave it more than a landing's own length): what it holds back
  // below is held for that long more (SitHeld, Due), one at a time and right after, never two on the ground at once.
  const bool bSitHolds=Now.Id==TEXT("landing")&&!Now.bForced&&Now.Len>S47Hap::LandingLen;
  const double SitDt=bSitHolds?S47Hap::SitHold(SitHeldClock,F->Clock()):0.;
  SitHeldClock=bSitHolds?F->Clock():-1.;
  static const TCHAR* const Order[]={TEXT("figure_near"),TEXT("hitchhiker"),TEXT("cb_echo"),TEXT("car_light"),TEXT("car_dies"),TEXT("road_glimpse"),TEXT("cb_stranded"),TEXT("landing"),TEXT("humor"),TEXT("array_burst"),
   TEXT("dogs_hush"),TEXT("phone_empty"),TEXT("horizon_figure"),TEXT("eyes_window"),TEXT("beam_figure"),TEXT("dish_lights"),TEXT("room6_tv"),TEXT("town_blackout"),TEXT("animals_flee"),TEXT("dust_devil"),
   TEXT("cattle_ring"),TEXT("stranded_rv"),TEXT("carcass"),TEXT("house_lit"),TEXT("cinema_film"),TEXT("missing_person"),TEXT("truck_tracks"),TEXT("hood_warm"),TEXT("am_caller"),
   // NIGHT31-PLACES-20261114
   TEXT("road_flare"),TEXT("bay_door"),TEXT("school_swing"),TEXT("windmill_knock"),TEXT("mine_knock"),TEXT("cemetery_lamp"),TEXT("shack_lamp"),TEXT("cairn_stones"),TEXT("trough_birds"),
   S47ArcadeWakes::Id}; // ARCADE-WAKES-20261122
  for(const TCHAR* Id:Order)
  {
   if(!Due(Id)||Paced<TryAt.FindRef(Id))continue;
   if(FString(Id)==TEXT("school_swing")&&SchoolYardHolds(F->Seed(),Night))continue; // SCEN-SCHOOLYARD-20261121: the scenario's own swing moves on its nights
   const bool bGround=!S47Hap::Background(FString(Id));
   if(bGround&&PumpS.Up())continue; // SCEN-PUMP-20261122: nothing else takes the ground while it stands at the water
   // Nothing else, not even a word on the CB, while a danger holds the ground.
   if((bGround||Now.bDanger)&&!Now.Id.IsEmpty()){if(bGround&&SitDt>0&&Now.Id!=Id)SitHeld.FindOrAdd(FString(Id))+=SitDt;continue;}
   FString Why;
   if(StartEvent(Id,FString(),false,Why))break;
   // Not here, not now: said once for each reason, and asked again in a few seconds of the night's pace, not every frame.
   Refused(Id,Why);
   TryAt.Add(Id,Paced+3.);
   if(RedrawForPlace(Id,Why))break; // M1-WHEREIAM-20261122
  }
  StepLate();
  StepFloor(); // M1-FLOOR-20261112
  StepLull(); // M1-LULL-20261122
  StepCues();
  // CHAIN-5B-20261109: the word of tonight on the CB (WordOfTonight), now and then while the player sits at it and the channel is quiet.
  if(CanHearCb()&&Now.Id.IsEmpty()&&HeldTips.IsEmpty()&&WordNight!=Night&&Paced>=WordTry&&!(M->CB.IsValid()&&M->CB->bBusy)&&!FS47FieldRadio::DaleOnAir(M))
  {
   WordTry=Paced+120;
   if(FS47NightRhythm::Roll(F->Seed(),int32(F->Clock()/600.),0x574f5244u)<.35f){const FString Said=WordOfTonight(TEXT("cb"));if(!Said.IsEmpty())Cb({Said},TEXT("man"),false);}
  }
 }
 StepWatch();
 StepReport();
 StepUnease(Dt);
 StepGeiger(Dt);
 StepFirstDay(); // D46-20261110 (D46-3): the first day's script (S47FirstDay.cpp)
 // N1110 (ANIMALS-20261108): an event the animals went ahead of, its few seconds up
 // M1-FLOOR-20261112: the one the floor offered is let through as loosened as it was asked.
 if(AnimalWarn){FString WId,WVar;while(AnimalWarn->Due(WId,WVar)){FString WWhy;bFloorTry=!FloorWarned.IsEmpty()&&WId==FloorWarned;if(bFloorTry)FloorWarned.Empty();const bool bFloorIt=bFloorTry;const bool bWent=StartEvent(WId,WVar,false,WWhy);bFloorTry=false;if(!bWent)Refused(WId,WWhy);else if(bFloorIt){FloorStarted(FS47FreeformSession::NightOf(M->Freeform->Clock()));LeaveFloorTrace(WId);}}}
 // N1110 (rhythm): a false alarm in the evening, the ease eight to ten minutes after a danger
 if(!Calm)Calm=MakeShared<FS47Calm>(M);
 Calm->Step(Dt);
 // RIG-NORDIC-COSMIC-20261122: the Nordic and the Cosmic one on their own clips while shown (S47FigureRig), last, after every scenario
 // has posed its props this frame: turned to where the prop is turned, the head first, walking or running only when it really goes.
 {
  bool bEye=false;FVector EyeAt=FVector::ZeroVector;
  for(const auto& P:Props)if(P&&P->bShown&&P->Rig&&P->Rig->Drawn())
  {
   if(!bEye){bEye=true;EyeAt=FS47Cam::Of(M->Player).Pos;}
   P->Rig->Step(Dt,P->Yaw,P->Foot,EyeAt,false);
  }
 }
}
// Tom, 8 November: something every night, also between eleven and one. If nothing has come by half past twelve, the best of these that
// fits where the player is now comes, still asking the rhythm.
void FS47Happenings::StepLate()
{
 auto* F=M->Freeform.Get();
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 const double H=HourOfNight(F->Clock());
 if(H<23||H>=25||LateNight==Night)return;
 // Something near the ground between eleven and one, of this or any other system, or a piece of unease. Lights in the sky or far
 // off do not count (Tom's coordinator, 8 November): the watch is for what comes close.
 if(!bLate)
 {
  static const TCHAR* const Sky[]={TEXT("flyover"),TEXT("response_lights"),TEXT("farm_lights"),TEXT("town_lights"),TEXT("dusk_orb"),TEXT("sky_formation"),TEXT("sky_high")};
  FName Busy=NAME_None;if(M->Rhythm)Busy=M->Rhythm->ReadNow().Busy;
  // Our own are counted only once noticed (Noticed), not because they hold the ground.
  if(!Now.Id.IsEmpty()&&Busy==FName(*Now.Id))Busy=NAME_None;
  if(F->Director&&F->Director->Busy()&&Busy.IsNone())Busy=FName(*F->Director->ActiveEvent());
  bool bSky=false;for(const TCHAR* S:Sky)bSky|=Busy==FName(S);
  bLate=!Busy.IsNone()&&!bSky;
 }
 if(bLate){LateNight=Night;return;}
 // From tonight's hour (half past eleven to ten to one), the first that fits where the player is now, in tonight's order, tried
 // again every ten minutes until one. Some nights it is a hush instead: the crickets stop, and nothing comes.
 if(H<LateAt||F->Clock()<LateTryClock)return;
 LateTryClock=F->Clock()+600;
 if(bLateHush)
 {
  S47HapOmen::Forewarn(M,TEXT("happen:late_hush"),Eye(),nullptr,150,.45,150);
  LateNight=Night;
  UE_LOG(LogS47Happen,Display,TEXT("S47: happenings: between 23:00 and 01:00 on night %d, a hush"),Night);
  return;
 }
 // A calm night (FS47NightRhythm::Quiet) has no lights and no calls that lead anywhere: only the small ones then.
 // Only what happens at the player, seen or heard where they stand (NeedNear): never a camper or a cinema kilometres off (critics).
 const bool bQuiet=F->QuietNight(Night);
 const uint32 Sit=SituationNow();
 for(const FString& Id:SwapOrder(Night))
 {
  if(LastDays.FindRef(Id)==F->Day()||!(NeedMask(Id)&Sit)||!(NeedMask(Id)&S47Hap::NeedNear))continue;
  if(bQuiet&&!(NeedMask(Id)&S47Hap::NeedSmall))continue;
  FString Why;
  if(StartEvent(Id,FString(),false,Why))
  {
   const double Away=AwayNow(Id);
   LateNight=Night;UE_LOG(LogS47Happen,Display,TEXT("S47: happenings: nothing near between 23:00 and 00:30 on night %d, so %s, %s"),Night,*Id,Away<0?TEXT("where the player is"):*FString::Printf(TEXT("%.0f m from the player"),Away));
   return;
  }
 }
 // Or a piece of unease, which needs no more than the player being somewhere.
 if(Uneasy.I<0&&!UneasePool.IsEmpty())for(const int32 I:UneasePool)
 {
  if(UneaseDone.Contains(I)||I==11||I==12||I==14||I==2||I==19)continue;
  FString Why;
  if(FireUnease(I,false,Why)){LateNight=Night;UE_LOG(LogS47Happen,Display,TEXT("S47: happenings: nothing near between 23:00 and 00:30 on night %d, so unease %d"),Night,I+1);return;}
 }
 if(H>=24.8)UE_LOG(LogS47Happen,Display,TEXT("S47: happenings: nothing between 23:00 and 01:00 on night %d, and nothing fits here"),Night);
}
// M1-FLOOR-20261112 (TODO «Milepæler for Freeform», M1). The 12 November natural tour of 24 nights: nights 7 and 12 started nothing,
// nights 4 and 11 nothing the player noticed. By two (until 13 Nov: three), a night that has had nothing noticed is given one small thing where the player
// is, by the event's own conditions; the rhythm gives way only on its cooldowns, budgets and draws (FS47Rhythm::Loosens).
bool FS47Happenings::FloorOpen(double Hour,int32 Night,bool bNoticedTonight,int32 FloorDone,bool bAuthored)
{
 return !bAuthored&&Night>=S47WeekCurve::FloorFirstNight()&&FloorDone!=Night&&!bNoticedTonight&&Hour>=FloorFrom&&Hour<FloorUntil; // (WEEK-CURVE-20261122: the first night too)
}
// M1-LULL-20261122 (critic d165, night 2, the player at the SARO desk: nothing noticed 02:44-05:48, and 00:00-02:00 but one instrument fault).
// The floor (StepFloor) only opens once a night and only while nothing at all has been noticed; this is its sibling for the stretches in
// between: 75 game minutes with nothing noticed (since the last notice, or since the night's own hours were first seen), between 19:00
// and 05:30, nothing on the ground, and ONE small thing that fits where the player is, at most two a night. Same skips as RedrawForPlace:
// the night's tier and the rhythm's own say (MayStart, asked last), a calm night only the small, not twice in a day, never a danger.
bool FS47Happenings::LullDue(double Hour,double LastNoticedHour,int32 Done,double Minutes,int32 Most)
{
 return Hour>=19.&&Hour<FloorUntil&&Done<Most&&LastNoticedHour>=0&&Hour>=LastNoticedHour&&(Hour-LastNoticedHour)*60.>=Minutes;
}
void FS47Happenings::LullNoticed()
{
 if(!M||!M->Freeform)return;
 const double Clock=M->Freeform->Clock();
 LullLastNight=FS47FreeformSession::NightOf(Clock);LullLastH=HourOfNight(Clock);
}
void FS47Happenings::StepLull()
{
 if(!S47M1::Lull()||!M||!M->Freeform||!M->Web)return;
 auto* F=M->Freeform.Get();
 const double Clock=F->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 const double H=HourOfNight(Clock);
 // TAPE-LULL-20261124 (s47.loop.TapeLull): the tape's twelve minutes count from the running take's own start (FS47Tape::RecordingSince),
 // not from when this step first saw it, so a stop and a new start while this step was held back count from the new take.
 const bool bTapeRuns=TapeLullOn()&&F->Tape.IsValid()&&F->Tape->Recording()&&F->Tape->RecordingSince()>=0;
 TapeFromH=bTapeRuns?FMath::Min(HourOfNight(F->Tape->RecordingSince()),H):-1.;
 if(Clock<LullTryClock)return;
 if(H<19.||H>=FloorUntil||Night<2)return;
 // The night's first look (also after a Continue): the quiet is counted from the last notice tonight, else from here, never from before.
 if(LullNight!=Night){LullNight=Night;LullCount=0;LullBaseH=H;LullHoldH=-1;}
 if(TapeLullNight!=Night){TapeLullNight=Night;TapeLullDone=0;}
 double Last=LullBaseH;
 if(LullLastNight==Night&&LullLastH>Last)Last=LullLastH;
 if(LullHoldH>Last)Last=LullHoldH; // a fill's own 75 minutes, whether it was noticed or only to be seen
 const int32 Most=S47WeekCurve::LullMaxFor(Night,LullMax);
 const bool bLullDue=LullDue(H,Last,LullCount,S47WeekCurve::LullMinutesFor(Night,LullMinutes),Most); // (LOOP-CURVE-20261123: sooner and more often in weeks 3-4)
 // TAPE-LULL-20261124: or the tape's own, sooner, while it runs (only what is heard at the player below, so it is on the tape).
 const bool bTape=!bLullDue&&bTapeRuns&&TapeLullDue(Night,H,Last,TapeFromH,LullCount,Most,TapeLullDone,FS47NightRhythm::Roll(F->Seed(),Night,SaltTapeLull));
 if(!bLullDue&&!bTape)return;
 LullTryClock=Clock+90;
 const FBigPlan BigTonight=BigPlan();
 if(FloorBigHolds(BigOwns(Night),BigLive(),H,BigTonight.Night==Night?BigTonight.Hour:0.))return; // the big night's own night is authored
 if(!Now.Id.IsEmpty()||Uneasy.I>=0||!FloorWarned.IsEmpty()||!Says.IsEmpty()||!HeldTips.IsEmpty())return; // one at a time
 if(M->Rhythm&&!M->Rhythm->ReadNow().Busy.IsNone())return;
 const uint32 Sit=SituationNow();
 const bool bAway=F->AwayOutdoorsNow();
 const int32 Mins=int32((H-Last)*60.+.5);
 const FString Place=M->Web->Area();
 const auto Done=[&](const FString& Id)
 {
  ++LullCount;LullHoldH=H;if(bTape)++TapeLullDone;
  UE_LOG(LogS47Happen,Display,TEXT("S47: happening %s fill %s after %d min with nothing noticed, %s"),bTape?TEXT("tape"):TEXT("lull"),*Id,Mins,*Place);
 };
 // M1 proof 22 Nov (s47.m1.LullHeard): what is heard at the player here (the floor's own table, S47HapFloor::Fits), then unease, then
 // what is only to be seen; before, tonight's order took cattle 228 m out in the street, and nobody heard or saw it.
 const bool bHeardFirst=S47M1::LullHeard();
 const auto HeardHere=[Sit](const FString& Id)
 {
  for(const S47HapFloor::FFit& Fit:S47HapFloor::Fits)if(Id==Fit.Id&&(Sit&Fit.Where)==Fit.Where&&Fit.bHeard&&(!Fit.bReach||S47M1::Reach()))return true;
  return false;
 };
 // A small event that fits here (SwapOrder's tonight order), by the rules of RedrawForPlace. (Small covers a calm night's rule.)
 // LOOP-CURVE-20261123 (s47.loop.WeekRise, pass 3): from week 3 a stronger thing at the player first: not a small one, never a danger, one
 // that is at the player by its own need (NeedNear: the phone in an empty building, room 6, the mine's knock, the flare) or by sight
 // from where one stands (the eyes at a SARO window, the lights over the dishes, the figure in the beam, the one on the horizon).
 const auto Strong=[](const FString& Id,uint32 Need)
 {
  return !(Need&S47Hap::NeedSmall)&&((Need&S47Hap::NeedNear)||Id==TEXT("eyes_window")||Id==TEXT("dish_lights")||Id==TEXT("beam_figure")||Id==TEXT("horizon_figure"));
 };
 const auto TrySmall=[&](int32 Pass)->bool // 0: all (as before), 1: heard here, 2: the rest, 3: a stronger one (LOOP-CURVE-20261123)
 {
  for(const FString& Id:SwapOrder(Night))
  {
   const uint32 Need=NeedMask(Id);
   const bool bKind=Pass==3?Strong(Id,Need):((Need&S47Hap::NeedSmall)&&(Need&S47Hap::NeedNear));
   if(!(Need&Sit)||!bKind||IsDanger(Id)||Plan.Contains(Id)||Leads.Contains(Id)||LastDays.FindRef(Id)==F->Day())continue;
   if((Pass==1||Pass==2)&&HeardHere(Id)!=(Pass==1))continue;
   if(!bAway&&M->Rhythm)if(const FS47RhythmEvent* Ev=M->Rhythm->Data().Find(FName(*Id)))if(!S47NightTiers::Allows(Ev->Tier,FMath::Fmod(H,24.),Night,Ev->bEarly))continue;
   if(!MayStart(Id))continue; // asked last
   FString Why;
   if(StartEvent(Id,FString(),false,Why)){Done(Id);return true;}
  }
  return false;
 };
 if(!bTape&&S47WeekCurve::LullStrongFirst(Night,F->QuietNight(Night))&&TrySmall(3))return; // LOOP-CURVE-20261123 (not the tape's: it is heard only)
 if(TrySmall(bTape||bHeardFirst?1:0))return; // TAPE-LULL-20261124: the tape's fill takes only what is heard here
 // Or a piece of unease at the player (the printer line, the phone, a knock or tap on the wall, the radio): small, heard where one sits.
 for(const int32 I:UneasePool)
 {
  if(UneaseDone.Contains(I)||I==2||I==19||!(FloorUneaseWhere(I)&Sit))continue;
  if(bTape&&!UneaseHeard(I))continue; // TAPE-LULL-20261124 review: the tape's fill only by ear, so it is on the cassette
  FString Why;
  if(FireUnease(I,false,Why)){Noticed(UneaseId(I),-1,TEXT("unease"),S47M1::UneaseNoticed()?UneaseSerial:++Serial);Done(UneaseId(I));return;}
 }
 if(bHeardFirst&&!bTape)TrySmall(2); // (the tape's: nothing only to be seen)
}
// TAPE-LULL-20261124 (S47Happenings.h): the tape's fill.
bool FS47Happenings::UneaseHeard(int32 I)
{
 switch(I){case 0:case 1:case 3:case 4:case 5:case 6:case 7:case 8:case 9:return true;default:return false;}
}
bool FS47Happenings::TapeLullOn(){return true;}
bool FS47Happenings::TapeLullDue(int32 Night,double Hour,double LastNoticedHour,double RecFromH,int32 Done,int32 Most,int32 TapeDone,float Roll)
{
 if(Night<2||RecFromH<0||TapeDone>=TapeLullMost||Roll>=TapeLullChance(Night)||Hour<RecFromH)return false;
 // the same window and the same "nothing noticed" as the lull, counted from the later of the last notice and the recording's start
 return LullDue(Hour,FMath::Max(LastNoticedHour,RecFromH),Done,TapeLullMinutes,Most+TapeLullMost);
}
bool FS47Happenings::FloorHeard(const FString& Id)
{
 for(const S47HapFloor::FFit& Fit:S47HapFloor::Fits)if(Id==Fit.Id)return Fit.bHeard;
 for(const S47HapFloor::FFit& Fit:S47HapFloor::DangerFits)if(Id==Fit.Id)return Fit.bHeard;
 return false;
}
TArray<FString> FS47Happenings::FloorOrder(uint32 Sit,bool bQuiet,int32 Seed,int32 Night,bool bDangerFirst,bool bEcho)
{
 TArray<FString> Dangers,ByEar,ByEye;
 if(bDangerFirst&&!bQuiet)for(const S47HapFloor::FFit& Fit:S47HapFloor::DangerFits)
 {
  if((Sit&Fit.Where)!=Fit.Where||(!bEcho&&FString(Fit.Id)==TEXT("cb_echo")))continue;
  Dangers.AddUnique(Fit.Id);
 }
 for(const S47HapFloor::FFit& Fit:S47HapFloor::Fits)
 {
  const FString Id=Fit.Id;
  if((Sit&Fit.Where)!=Fit.Where||IsDanger(Id)||(Fit.bReach&&!S47M1::Reach()))continue;
  // A calm night has no lights, no bodies and no calls that lead anywhere: only the small ones (as StepSwap and StepLate).
  if(bQuiet&&!(NeedMask(Id)&S47Hap::NeedSmall))continue;
  if(Fit.bHeard)ByEar.AddUnique(Id);else ByEye.AddUnique(Id);
 }
 const auto ByNight=[Seed,Night](const FString& A,const FString& B){return FS47NightRhythm::Roll(Seed,Night,S47Hap::SaltOf(A)^0x464c4f52u)<FS47NightRhythm::Roll(Seed,Night,S47Hap::SaltOf(B)^0x464c4f52u);};
 Dangers.Sort(ByNight);ByEar.Sort(ByNight);ByEye.Sort(ByNight);
 Dangers.Append(ByEar);Dangers.Append(ByEye);
 return Dangers;
}
// WARNING-KEPT-20261124 (S47Happenings.h)
bool FS47Happenings::WarningKeptOn(){return true;}
bool FS47Happenings::WarningKeptDue(bool bStayIn,int32 Night,double Hour,double StayInClockHour,bool bAway,bool bDangerMet,int32 KeptNight)
{
 if(!bStayIn||Night<WarningKeptFrom||KeptNight==Night||!bAway||bDangerMet||!FMath::IsFinite(StayInClockHour))return false;
 const double From=24.+FMath::Clamp(StayInClockHour,0.,6.);
 return Hour>=From&&Hour<FloorUntil;
}
bool FS47Happenings::FloorLeansDanger(float WeekDanger,bool bQuiet,int32 Seed,int32 Night)
{
 return !bQuiet&&WeekDanger>0.f&&FS47NightRhythm::Roll(Seed,Night,0x464c4447u)<WeekDanger;
}
const TCHAR* FS47Happenings::FloorKind(const FString& Id){return IsDanger(Id)?TEXT("dangerous"):TEXT("calm");}
bool FS47Happenings::FloorLeansTonight(const FS47RhythmData& Rules,bool bQuiet,int32 Seed,int32 Night)
{
 return FloorLeansDanger(Rules.Week(Night).Danger,bQuiet,Seed,Night);
}
double FS47Happenings::FloorWakeAt(double SleptFrom,double Target,double Midnight,int32 Night,bool bWants,int32 Seed,double FromHour)
{
 if(!bWants||Night<2||!FMath::IsFinite(FromHour))return -1;
 const double Off=20.*60.*FS47NightRhythm::Roll(Seed,Night,0x464c5741u);
 double At=Midnight+(FMath::Max(FromHour,FloorFrom)-24.)*3600.+Off;
 if(At<=SleptFrom)At=SleptFrom+600.+Off;
 const double Latest=Midnight+(FloorUntil-24.)*3600.-15.*60.;
 return At>Latest||At>=Target?-1.:At;
}
double FS47Happenings::FloorWakeRule(bool bRulesLive,bool bTutorial,bool bNoticed,int32 Night,int32 FloorDone,bool bBigOwns,bool bBigLive,double BigHour,bool bQuiet)
{
 // CALM-SLEEP-20261117: a calm night is left in peace; nobody is woken for its floor.
 if(!bRulesLive||bTutorial||bQuiet||bBigLive||Night<2||!FloorOpen(FloorFrom,Night,bNoticed,FloorDone,false))return -1; // (WEEK-CURVE-20261122: the first night's floor wakes nobody)
 // FLOOR-BIG-20261117 (review): the big night's own night opens to the floor at its cut, as StepFloor has it; asleep, from then.
 return bBigOwns?FMath::Max(FloorFrom,FloorBigCut(BigHour)):FloorFrom;
}
double FS47Happenings::FloorWakeFrom(int32 Night) const
{
 if(!M||!M->Freeform)return -1;
 const FBigPlan Big=BigPlan();
 const bool bNoticed=NoticedNight==Night||(Tally.Night==Night&&Tally.NNoticed>0);
 return FloorWakeRule(M->Freeform->RulesLive(),M->Freeform->InTutorial(),bNoticed,Night,FloorNight,BigOwns(Night),BigLive(),Big.Night==Night?Big.Hour:0.,M->Freeform->QuietNight(Night));
}
double FS47Happenings::FloorBigCut(double BigHour){return BigHour>0?FMath::Min(BigHour+1.,28.5):27.5;}
bool FS47Happenings::FloorBigHolds(bool bBigOwns,bool bBigLive,double Hour,double BigHour){return bBigLive||(bBigOwns&&Hour<FloorBigCut(BigHour));}
bool FS47Happenings::FloorUneaseFits(int32 I){return FloorUneaseWhere(I)!=0;}
uint32 FS47Happenings::FloorUneaseWhere(int32 I)
{
 // The truck's alarm, knocks, steps, the dog cut off, the tap, the radio's song, the phone's breathing, the laugh far out, the hum
 // stopping, the shadow under the door, Caliche's lamps, the birds: each at the player, by ear or in plain sight. Where each can be
 // had, as FireUnease asks it (out on foot, under a roof, in the seat, in SARO, in Caliche's street).
 using S47Hap::NeedDrive;using S47Hap::NeedFoot;using S47Hap::NeedIndoors;using S47Hap::NeedSaro;using S47Hap::NeedTown;
 switch(I)
 {
 case 0:case 3:case 4:case 8:case 24:return NeedFoot;
 case 1:case 5:case 9:case 13:return NeedIndoors;
 case 6:return NeedDrive;
 case 7:return NeedIndoors|NeedSaro;
 case 22:return NeedTown;
 default:return 0;
 }
}
void FS47Happenings::FloorStarted(int32 Night)
{
 FloorNight=Night;
 if(M)M->RequestAutosave();
}
void FS47Happenings::StepFloor()
{
 auto* F=M->Freeform.Get();
 const double Clock=F->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 const double H=HourOfNight(Clock);
 // A Story night, the big night's own night and the first night are authored: left as they are.
 // FLOOR-BIG-20261117: the big night's own night only until it has had its chance (FloorBigCut); not come by then, the floor may open.
 const FBigPlan BigTonight=BigPlan();
 const bool bAuthored=FloorBigHolds(BigOwns(Night),BigLive(),H,BigTonight.Night==Night?BigTonight.Hour:0.);
 const bool bNoticed=NoticedNight==Night||(Tally.Night==Night&&Tally.NNoticed>0);
 // WEEK-CURVE-20261122 (S47WeekCurve.h): in the first week one thing noticed is not yet enough: a second, calm offer, 45 minutes after
 // the last notice or piece of unease (a calm night keeps its one; sleep is still broken only for a night with nothing, FloorWakeRule)
 const bool bSecond=bNoticed&&S47WeekCurve::FloorSecond(Night,F->QuietNight(Night),Tally.Night==Night?Tally.NNoticed+Tally.NOther:1,
  FMath::Min(LullLastNight==Night?H-LullLastH:99.,(Clock-UneaseClock)/3600.));
 if(Clock<FloorTryClock)return;
 // WARNING-KEPT-20261124: the floor shut (something noticed, or its offer had), and the read said stay in: the dangers only, if one fits
 bool bKept=false;
 const bool bFloor=FloorOpen(H,Night,bNoticed&&!bSecond,FloorNight,bAuthored);
 if(!bFloor&&!bAuthored&&WarningKeptOn()&&FS47FreeformSession::DirectionOn()&&F->RulesLive()&&!F->InTutorial())
 {
  // review: the cheap conditions first (the floor is shut most of the night and this runs every frame): the night, the hour, none
  // kept or met tonight; the night read and the place only then
  if(Night>=WarningKeptFrom&&KeptNight!=Night&&H>=24.&&H<FloorUntil)
  {
   const bool bMet=(Tally.Night==Night&&Tally.NMet>0)||(F->Director&&F->Director->DangerTonight()>0);
   if(!bMet&&F->AwayOutdoorsNow())
   {
    double StayH=2;
    const bool bStayIn=F->NightReadTonight(nullptr,&StayH)==FS47FreeformSession::ENightRead::StayIn;
    bKept=WarningKeptDue(bStayIn,Night,H,StayH,true,false,KeptNight);
   }
  }
 }
 if(!bFloor&&!bKept)return;
 // Asked again every minute and a half of the clock: what holds the ground now, or a rest, may let go.
 FloorTryClock=Clock+90;
 // Critic 12 Nov: the one the animals went ahead of is no longer waiting (a load, a reset): the floor may offer again.
 if(!FloorWarned.IsEmpty()&&!(AnimalWarn&&AnimalWarn->Waiting()))FloorWarned.Empty();
 if(!Now.Id.IsEmpty()||Uneasy.I>=0||!FloorWarned.IsEmpty())return;
 // Critic 12 Nov: nor on top of what holds the ground elsewhere: a visit at the farm or the field, a director script, a capture, the
 // week's case, a door visit, the highway's lights (FS47Rhythm::ReadNow says who).
 if(M->Rhythm)
 {
  const FName Holder=M->Rhythm->ReadNow().Busy;
  if(!Holder.IsNone())return;
 }
 const uint32 Sit=SituationNow();
 // FLOOR-DANGER-20261117: some nights, by the week's danger, the floor first asks the dangers that fit here; refused, the calm order.
 const bool bQuiet=F->QuietNight(Night);
 const bool bDangerFirst=bKept||(!bSecond&&M->Rhythm&&FloorLeansTonight(M->Rhythm->Data(),bQuiet,F->Seed(),Night));
 const bool bEcho=bEchoArmed&&Night>EchoFrom&&Night<=EchoFrom+3;
 const TArray<FString> Order=FloorOrder(Sit,bQuiet,F->Seed(),Night,bDangerFirst,bEcho);
 TArray<FString> Tried;
 // Critic 12 Nov: the night has had its floor only once something has started. The one the animals go ahead of is marked when it
 // comes (Step, FloorStarted); refused then, or lost to a Continue during the lead, the floor offers again.
 const auto Offer=[&](const FString& What,const TCHAR* How,bool bStarted,const TCHAR* Kind)
 {
  if(bStarted)FloorStarted(Night);
  if(bKept){if(bStarted)KeptNight=Night;UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d: the read said stay in, the player is out at %s: the warning is kept, %s (%s, day %d in %s), %s"),Night,*S47Hap::ClockText(Clock),*What,How,F->Day(),*M->Web->Area(),Kind);return;}
  UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d: quiet so far, the floor offers %s (%s, day %d %s in %s), %s%s"),Night,*What,How,F->Day(),*S47Hap::ClockText(Clock),*M->Web->Area(),Kind,
   bDangerFirst?TEXT(", tonight leans dangerous"):TEXT(""));
 };
 const auto TryEvent=[&](const FString& Id)
 {
  if(LastDays.FindRef(Id)==F->Day()){Tried.Add(Id+TEXT(": today already"));return false;}
  // M7-SPREAD-20261113: one held back to a later week is simply not offered yet (the rhythm would say too_early_day).
  if(M->Rhythm)if(const FS47RhythmEvent* Ev=M->Rhythm->Data().Find(FName(*Id)))if(F->Day()<Ev->FromDay){Tried.Add(FString::Printf(TEXT("%s: from day %d"),*Id,Ev->FromDay));return false;}
  FString Why;
  bFloorTry=true;const bool bWent=StartEvent(Id,FString(),false,Why);bFloorTry=false;
  if(bWent){Offer(Id,FloorHeard(Id)?TEXT("heard at the player"):TEXT("to be seen"),true,FloorKind(Id));LeaveFloorTrace(Id);return true;}
  // The animals go first (S47AnimalWarn): that is the thing noticed, and the event follows, let through as loosened (Step).
  if(Why==TEXT("the animals first")){FloorWarned=Id;Offer(Id,TEXT("the animals first"),false,FloorKind(Id));return true;}
  Tried.Add(Id+TEXT(": ")+Why);return false;
 };
 int32 K=0;
 for(;K<Order.Num()&&IsDanger(Order[K]);++K)if(TryEvent(Order[K]))return;
 // WARNING-KEPT-20261124: the kept warning is a danger or nothing; said once a night, with why each could not
 if(bKept)
 {
  if(KeptNoneNight!=Night){KeptNoneNight=Night;UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d: the read said stay in, the player is out at %s, and no danger fits here yet: %s"),Night,*S47Hap::ClockText(Clock),Tried.IsEmpty()?TEXT("none for this place"):*FString::Join(Tried,TEXT("; ")));}
  return;
 }
 for(;K<Order.Num()&&FloorHeard(Order[K]);++K)if(TryEvent(Order[K]))return;
 // Then a piece of unease at the player, in tonight's order. Unease is not counted by the tally of its own (it has no serial):
 // the floor's is, so that the night's summary says what the player met.
 // UNEASE-WARN-20261117: the floor always wins: a forewarning's hold never keeps its unease from an open floor on an unnoticed night
 // (FloorUneaseHeld; the floor is only here when that is so, the hold is for nights where something has been noticed).
 const bool bWarnHolds=FloorUneaseHeld(UneaseWarnHeld(UneaseWarnNow(Clock)),true,bNoticed);
 if(bWarnHolds)Tried.Add(FString::Printf(TEXT("unease held for the forewarning of %s"),*UneaseWarn.Event));
 if(!bWarnHolds)for(const int32 I:UneasePool)
 {
  if(UneaseDone.Contains(I)||!FloorUneaseFits(I))continue;
  FString Why;
  bFloorTry=true;const bool bWent=FireUnease(I,false,Why);bFloorTry=false;
  if(bWent){Noticed(UneaseId(I),-1,TEXT("unease"),S47M1::UneaseNoticed()?UneaseSerial:++Serial);Offer(FString::Printf(TEXT("unease %d %s"),I+1,UneaseId(I)),TEXT("at the player"),true,TEXT("unsettling"));LeaveFloorTrace(UneaseId(I));return;}
  Tried.Add(FString::Printf(TEXT("unease %d: %s"),I+1,*Why));
 }
 for(;K<Order.Num();++K)if(TryEvent(Order[K]))return;
 // Said once a night: what was asked and why each could not.
 if(FloorNoneNight!=Night)
 {
  FloorNoneNight=Night;
  UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d: quiet so far, and nothing the floor has fits here yet (%s): %s"),Night,*S47Hap::ClockText(Clock),Tried.IsEmpty()?TEXT("nothing for this place"):*FString::Join(Tried,TEXT("; ")));
 }
}
// Where the player is, as the events ask for it: at the wheel, on foot outside, under a roof, at SARO, in Caliche, at the motel.
uint32 FS47Happenings::SituationNow() const
{
 using S47Hap::NeedDrive;using S47Hap::NeedFoot;using S47Hap::NeedIndoors;using S47Hap::NeedSaro;using S47Hap::NeedTown;using S47Hap::NeedMotel;using S47Hap::NeedSmall;
 uint32 Sit=0;
 if(Driving())Sit|=NeedDrive;else if(Outdoors())Sit|=NeedFoot;else Sit|=NeedIndoors;
 if(!Driving()&&M&&M->FieldRadio.IsValid()&&M->FieldRadio->HearsDaleNow())Sit|=S47Hap::NeedWalkie; // ANYWHERE-20261108
 const FString Area=M&&M->Web?M->Web->Area():FString();
 if(Area==TEXT("saro"))Sit|=NeedSaro;
 double X=0,Z=0;
 if(PlayerRoad(X,Z))
 {
  if((Area==TEXT("road")||Area==TEXT("diner"))&&Z>1800&&Z<2450&&FMath::Abs(X)<320&&!Driving())Sit|=NeedTown;
  if(M->Freeform&&M->Freeform->EventPlaces)if(const FS47EventPlace* Mo=M->Freeform->EventPlaces->Find(TEXT("motel")))if(FVector2D::Distance(FVector2D(Mo->X,Mo->Z),FVector2D(X,Z))<160&&!Driving())Sit|=NeedMotel;
 }
 return Sit;
}
// What each of them needs of where the player is (SituationNow), any one of these bits. Small: it may come on a calm night.
uint32 FS47Happenings::NeedMask(const FString& Id)
{
 using S47Hap::NeedDrive;using S47Hap::NeedFoot;using S47Hap::NeedIndoors;using S47Hap::NeedSaro;using S47Hap::NeedTown;using S47Hap::NeedMotel;using S47Hap::NeedSmall;
 using S47Hap::NeedNear;
 if(Id==TEXT("car_dies")||Id==TEXT("hitchhiker")||Id==TEXT("car_light")||Id==TEXT("am_caller"))return NeedDrive|(Id==TEXT("car_dies")?NeedSmall|NeedNear:0u);
 if(Id==TEXT("cattle_ring")||Id==TEXT("animals_flee")||Id==TEXT("dust_devil"))return NeedFoot|NeedSmall|NeedNear;
 if(Id==TEXT("dogs_hush"))return NeedFoot|NeedTown|NeedSmall|NeedNear;
 if(Id==TEXT("horizon_figure")||Id==TEXT("figure_near"))return NeedFoot;
 // N1110 (N1110-3): the eyes at a SARO window, the figure in the beam on foot, the lights over the dishes from SARO's room or its yard.
 if(Id==TEXT("eyes_window"))return NeedIndoors|NeedSaro;
 if(Id==TEXT("beam_figure"))return NeedFoot;
 if(Id==TEXT("dish_lights"))return NeedFoot|NeedIndoors|NeedSaro;
 // ANYWHERE-20261108: under a roof away from SARO a landing can still come when Dale can call it in (CallInLanding).
 if(Id==TEXT("landing"))return NeedFoot|NeedDrive|NeedSaro|S47Hap::NeedWalkie;
 // CB-TRUCK-20261109: the stuck driver and the voice come over the CB, and the CB is in the truck only. The missing man's word can
 // also come from Dale over the walkie at SARO.
 if(Id==TEXT("missing_person"))return NeedDrive|NeedSaro;
 // ANYWHERE-20261108: the stuck driver also reaches one on foot through Dale on the walkie; the voice is the CB's own.
 if(Id==TEXT("cb_stranded"))return NeedDrive|S47Hap::NeedWalkie;
 if(Id==TEXT("cb_echo"))return NeedDrive;
 if(Id==TEXT("stranded_rv")||Id==TEXT("carcass")||Id==TEXT("cinema_film"))return NeedFoot|NeedDrive|NeedIndoors|NeedSaro|NeedTown;
 if(Id==TEXT("house_lit"))return NeedFoot|NeedDrive|NeedTown;
 // M1-REACH-20261121: the blackout also from SARO (the town's glow going out), room 6's window also from the road or on foot near the motel.
 if(Id==TEXT("phone_empty")||Id==TEXT("town_blackout"))return NeedTown|NeedNear|(Id==TEXT("town_blackout")?NeedSmall:0u)|(Id==TEXT("town_blackout")&&S47M1::Reach()?NeedSaro:0u);
 if(Id==TEXT("room6_tv"))return NeedMotel|NeedNear|(S47M1::Reach()?NeedDrive|NeedFoot:0u);
 if(Id==TEXT("array_burst"))return NeedSaro;
 if(Id==TEXT("humor"))return NeedTown|NeedMotel|NeedDrive;
 if(Id==TEXT("road_glimpse"))return NeedDrive;
 // NIGHT31-PLACES-20261114: heard at the player near its place (small: a calm night may have them), seen from off, or left out there.
 if(Id==TEXT("windmill_knock"))return NeedFoot|NeedSmall|NeedNear;
 if(Id==TEXT("mine_knock"))return NeedFoot|NeedNear;
 if(Id==TEXT("school_swing")||Id==TEXT("bay_door"))return NeedTown|NeedSmall|NeedNear;
 if(Id==TEXT("cemetery_lamp"))return NeedTown;
 if(Id==TEXT("shack_lamp"))return NeedFoot|NeedDrive;
 if(Id==TEXT("road_flare"))return NeedDrive|NeedNear;
 if(Id==TEXT("cairn_stones")||Id==TEXT("trough_birds"))return NeedFoot|NeedDrive|NeedIndoors|NeedSaro|NeedTown;
 // ARCADE-WAKES-20261122: the cabinet outside the diner, seen or heard in Caliche's street (S47ArcadeWakes.cpp); a light, never a calm night's.
 if(Id==S47ArcadeWakes::Id)return NeedTown|NeedNear;
 // What follows from something else (the clock, the hood, the tracks) is never drawn in another's place.
 return 0;
}
// Tonight's order for whatever stands in for a draw that cannot happen where the player is: from the seed, the same in any Continue.
TArray<FString> FS47Happenings::SwapOrder(int32 Night) const
{
 TArray<FString> Out;
 // Humour and the crossing far ahead are rare by the week, from the seed: never drawn in another's place. ARCADE-WAKES-20261122: nor the
 // diner's cabinet (the seed's one night a week), so neither the late reserve, the lull nor a redraw puts it on another night.
 for(const FString& Id:Ids())if(NeedMask(Id)!=0&&!IsDanger(Id)&&Id!=TEXT("humor")&&Id!=TEXT("road_glimpse")&&Id!=S47ArcadeWakes::Id)Out.Add(Id);
 const int32 Seed=M&&M->Freeform?M->Freeform->Seed():47;
 Out.Sort([Seed,Night](const FString& A,const FString& B){return FS47NightRhythm::Roll(Seed,Night,S47Hap::SaltOf(A)^0x53574150u)<FS47NightRhythm::Roll(Seed,Night,S47Hap::SaltOf(B)^0x53574150u);});
 return Out;
}
// A draw that cannot happen where the player is waits for its own turn; one that has waited an hour past its time, with the player
// still somewhere it cannot happen, gives its place to one that can. Same number of things in the night either way.
void FS47Happenings::StepSwap()
{
 auto* F=M->Freeform.Get();
 if(Paced<SwapTry)return;
 SwapTry=Paced+5;
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 const double H=HourOfNight(F->Clock());
 // Only in the night's own hours: in the morning, when the night is drawn, nothing is stale yet (S47Hap::StaleAt).
 if(H<19||H>=29.5)return;
 StepLeadsWhere(H); // LOOP-R13A (3)
 const uint32 Sit=SituationNow();
 if(StepLeadIndoors(H,Sit,Night,F->Day()))return;
 FString Stale;double StaleFrom=H;
 // DARK-OUT-20261117, round 12d: a glimpse drawn for the county's dark (before SARO's own glimpse hour, director.json draw.at) is not
 // handed on at SARO or under a roof: there it does not come at all, so that SARO's evening is what it was.
 const bool bAway=F->AwayOutdoorsNow();
 for(const auto& KV:Plan)
 {
  const uint32 Need=NeedMask(KV.Key);
  if(Need==0||IsDanger(KV.Key)||LastDays.FindRef(KV.Key)==F->Day()||!S47Hap::StaleAt(H,KV.Value)||(Need&Sit))continue;
  if(Night==1&&KV.Key==TEXT("array_burst"))continue; // D45-20261110: the first night's burst waits at SARO (Due), never given away
  if(const TCHAR* Lead=SpineLeadOf(Night);Lead&&KV.Key==Lead)continue;
  if(!bAway&&M->Rhythm)if(const FS47RhythmEvent* Ev=M->Rhythm->Data().Find(FName(*KV.Key)))if(!S47NightTiers::Allows(Ev->Tier,FMath::Fmod(KV.Value,24.),Night,Ev->bEarly))continue;
  Stale=KV.Key;StaleFrom=KV.Value;break;
 }
 if(Stale.IsEmpty())return;
 const bool bQuiet=F->QuietNight(Night);
 if(S47Tension::SubstituteOn()&&M->Rhythm)
 {
  // SUBSTITUTE-20261127 (PLAY-1127-A): only a stand-in the rhythm would let start now, or after a moment's wait; with none the draw
  // keeps its place and waits for the player (its own window), and that is said once.
  const FS47RhythmNow RNow=M->Rhythm->ReadNow();
  TMap<FString,FString> Said;
  // HORROR-MORE-20261130 (s47.horror.StandInPlace): and not one its own start would turn away here (PlaceGate), said with the rest.
  const bool bGate=StandInPlace();const FPlaceNow PNow=bGate?PlaceNow():FPlaceNow();
  const auto Skip=[&](const FString& Alt)
  {
   if(Plan.Contains(Alt)||LastDays.FindRef(Alt)==F->Day()||(bQuiet&&!(NeedMask(Alt)&S47Hap::NeedSmall))||ScenarioHolds())return true;
   if(!bGate)return false;
   const FString Gate=PlaceGate(Alt,PNow);
   if(Gate.IsEmpty())return false;
   Said.Add(Alt,Gate);
   return true;
  };
  const auto Why=[&](const FString& Alt)
  {
   const FS47Verdict V=M->Rhythm->May(FName(*Alt),RNow);
   const FString W=V.bMay?FString():V.Why.ToString();
   Said.Add(Alt,W);
   return W;
  };
  const FString Alt=PickStandIn(SwapOrder(Night),Sit,Skip,Why);
  if(Alt.IsEmpty())
  {
   if(!SwapSaid.Contains(Stale))
   {
    SwapSaid.Add(Stale);
    TArray<FString> Parts;for(const TPair<FString,FString>& P:Said)if(Parts.Num()<4)Parts.Add(FString::Printf(TEXT("%s %s"),*P.Key,*P.Value));
    UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d: %s cannot happen where the player is, and nothing that may come now stands in (%s): it waits for its own place"),Night,*Stale,Parts.IsEmpty()?TEXT("nothing fits here"):*FString::Join(Parts,TEXT(", ")));
   }
   return;
  }
  Plan.Remove(Stale);Plan.Add(Alt,FMath::Max(H,StaleFrom));TryAt.Remove(Alt);
  LastNo.Remove(Alt);
  UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d: %s cannot happen where the player is, so %s instead, from %s (the rhythm: %s)"),Night,*Stale,*Alt,*S47Hap::ClockText(F->Clock()),Said.FindRef(Alt).IsEmpty()?TEXT("may start"):*Said.FindRef(Alt));
  return;
 }
 const bool bGateOld=StandInPlace();const FPlaceNow PNowOld=bGateOld?PlaceNow():FPlaceNow(); // HORROR-MORE-20261130
 for(const FString& Alt:SwapOrder(Night))
 {
  if(Plan.Contains(Alt)||LastDays.FindRef(Alt)==F->Day()||!(NeedMask(Alt)&Sit))continue;
  if(bQuiet&&!(NeedMask(Alt)&S47Hap::NeedSmall))continue;
  if(bGateOld&&!PlaceGate(Alt,PNowOld).IsEmpty())continue;
  // From now, never from an hour gone by: it may start at once, and has its own hour and a half.
  Plan.Remove(Stale);Plan.Add(Alt,FMath::Max(H,StaleFrom));
  UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d: %s cannot happen where the player is, so %s instead, from %s"),Night,*Stale,*Alt,*S47Hap::ClockText(F->Clock()));
  return;
 }
}
// M1-WHEREIAM-20261122 (critic d165, night 1: five refusals and nothing started while the player sat in the SARO yard and control room):
// the refusals that are about WHERE the player is. The rhythm's, the day's and the tier's are not in this list: they stand.
bool FS47Happenings::PlaceRefusal(const FString& Why)
{
 static const TCHAR* const Starts[]={TEXT("not driving"),TEXT("not in the truck"),TEXT("not in the SARO building"),TEXT("not in SARO"),TEXT("not outside"),TEXT("not indoors"),
  TEXT("not out on foot"),TEXT("not out on the land"),TEXT("not on the highway"),TEXT("not at speed"),TEXT("not at SARO"),TEXT("not looking out of a SARO window"),
  TEXT("no ground there"),TEXT("no open ground"),TEXT("no town here"),TEXT("no door near"),TEXT("no empty house in sight"),TEXT("no phone in an empty building near"),
  TEXT("no CB to hear it"),TEXT("nothing to hear it on"),TEXT("indoors"),TEXT("in the truck")};
 for(const TCHAR* S:Starts)if(Why.StartsWith(S))return true;
 return false;
}
// The refusals that say this place has nothing of the happening's own (a house, a phone, ground, a door), not that the moment is wrong.
bool FS47Happenings::SiteMissing(const FString& Why)
{
 static const TCHAR* const Starts[]={TEXT("no empty house in sight"),TEXT("no phone in an empty building near"),TEXT("no ground there"),TEXT("no open ground"),TEXT("no door near")};
 for(const TCHAR* S:Starts)if(Why.StartsWith(S))return true;
 return false;
}
FString FS47Happenings::PickRedraw(const TArray<FString>& Order,uint32 Sit,const TSet<FString>& Skip)
{
 for(const FString& Alt:Order)if(!Skip.Contains(Alt)&&(NeedMask(Alt)&Sit))return Alt;
 return FString();
}
bool FS47Happenings::RedrawForPlace(const FString& Id,const FString& Why)
{
 if(!S47M1::WhereIAm()||!PlaceRefusal(Why)||!M||!M->Freeform||!Plan.Contains(Id)||IsDanger(Id))return false;
 auto* F=M->Freeform.Get();
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 if(Night==1&&Id==TEXT("array_burst"))return false; // D45-20261110: the first night's burst waits at SARO, never given away
 if(const TCHAR* Lead=SpineLeadOf(Night);Lead&&Id==Lead)return false;
 // The danger's forewarning lead (dogs_hush, animals_flee, or a slip-promised event) keeps its own indoor path (StepLeadIndoors, LOOP-R10A): not stolen here.
 if(Leads.Contains(Id)||(LeadNow.IsSet()&&LeadNow.Night==Night&&LeadNow.Kind==Id))return false; // M1-WHEREIAM-20261122 review
 const double H=HourOfNight(F->Clock());
 if(H<19||H>=29.5)return false;
 if(RedrawNight!=Night){RedrawNight=Night;RedrawCount=0;SiteRefused.Reset();}
 if(RedrawCount>=3)return false; // bounded: three a night
 const uint32 Sit=SituationNow();
 // the player is where it fits: the refusal is something finer than the place, it stands; but not a site that is not there at all
 // (M1 proof 22 Nov: house_lit in Caliche's street, "no empty house in sight", planned and refused all night, nights 6-8)
 const bool bSite=S47M1::RedrawSite()&&SiteMissing(Why);
 if((NeedMask(Id)&Sit)&&!bSite)return false;
 // Review: house_lit -> phone_empty -> house_lit in the street spent the night's three redraws on sites that are not there.
 if(bSite)SiteRefused.Add(Id);
 const bool bQuiet=F->QuietNight(Night),bAway=F->AwayOutdoorsNow();
 const bool bGate=StandInPlace();const FPlaceNow PNow=bGate?PlaceNow():FPlaceNow(); // HORROR-MORE-20261130 (s47.horror.StandInPlace)
 TSet<FString> Skip;
 for(const FString& Alt:SwapOrder(Night))
 {
  if(!(NeedMask(Alt)&Sit))continue; // only what fits here is asked: MayStart logs and keeps the rhythm's last answer (lead review)
  bool bNo=Plan.Contains(Alt)||SiteRefused.Contains(Alt)||LastDays.FindRef(Alt)==F->Day()||(bQuiet&&!(NeedMask(Alt)&S47Hap::NeedSmall));
  if(!bNo&&bGate)bNo=!PlaceGate(Alt,PNow).IsEmpty();
  if(!bNo&&!bAway&&M->Rhythm)if(const FS47RhythmEvent* Ev=M->Rhythm->Data().Find(FName(*Alt)))bNo=!S47NightTiers::Allows(Ev->Tier,FMath::Fmod(H,24.),Night,Ev->bEarly);
  if(!bNo)bNo=!MayStart(Alt);
  if(bNo)Skip.Add(Alt);else break; // the first that fits and may start is PickRedraw's answer
 }
 const FString Alt=PickRedraw(SwapOrder(Night),Sit,Skip);
 if(Alt.IsEmpty())return false;
 Plan.Remove(Id);Plan.Add(Alt,H);++RedrawCount;TryAt.Remove(Alt);
 PlaceWaits.Remove(Id);PlaceWaits.Remove(Alt); // TRIGGERS-20261201: the offer went with its draw; the stand-in keeps its own window
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening redraw %s -> %s: %s"),*Id,*Alt,*Why);
 return true;
}
const TCHAR* FS47Happenings::LeadIndoorAlt(const FString& Id,double H,double At,uint32 Sit)
{
 using S47Hap::NeedIndoors;using S47Hap::NeedSaro;
 // Its own hour has come (and not gone by: an hour past it the old swap has it, StaleAt), and the player is under a roof, where
 // neither the dogs nor the animals are heard (NeedMask: out on foot).
 if(At<19||H<At||H>=At+1.||!(Sit&NeedIndoors)||(NeedMask(Id)&Sit))return nullptr;
 if(Id==TEXT("dogs_hush"))return TEXT("night_hush");
 if(Id==TEXT("animals_flee"))return (Sit&NeedSaro)?TEXT("fence_tap"):TEXT("roof_tick");
 return nullptr;
}
bool FS47Happenings::StepLeadIndoors(double H,uint32 Sit,int32 Night,int32 Day,FString* OutAlt,FString* OutLead)
{
 for(const TCHAR* Lead:{TEXT("dogs_hush"),TEXT("animals_flee")})
 {
  const double* At=Leads.Contains(Lead)?Plan.Find(Lead):nullptr;
  const TCHAR* Alt=At?LeadIndoorAlt(Lead,H,*At,Sit):nullptr;
  if(!Alt||LastDays.FindRef(Lead)==Day)continue;
  const double Planned=*At;
  Plan.Remove(Lead);Leads.Remove(Lead);
  // Spent for today, as StartEvent spends what starts: the plan is drawn again on a Continue, its lead with it.
  LastDays.Add(Lead,Day);
  if(OutAlt)*OutAlt=Alt;
  if(OutLead)*OutLead=Lead;
  auto* F=M?M->Freeform.Get():nullptr;
  if(!F)return true;
  const FVector Anchor=S47SmallHints::AnchorOf(M,Alt);
  S47SmallHints::Play(M,Alt,Anchor);
  // The night's signs answer it as they answer every forewarning (the crickets, the animals, the gear), each in its own way.
  const bool bHush=FCString::Strcmp(Alt,TEXT("night_hush"))==0;
  S47HapOmen::Forewarn(M,FString(TEXT("happen:lead_"))+Alt,Eye(),bHush?nullptr:&Anchor,bHush?130:60,.45,bHush?60:30);
  Noticed(Lead,-1,TEXT("sound"),++Serial);
  UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d: the lead %s (%s) cannot be heard indoors, so %s at its own hour, %s"),Night,Lead,*S47Hap::ClockText(FMath::Fmod(Planned,24.)*3600.),Alt,*S47Hap::ClockText(F->Clock()));
  M->RequestAutosave();
  return true;
 }
 return false;
}
void FS47Happenings::StepEvent(double Dt)
{
 Now.Age+=Dt;
 if(Now.Id==TEXT("car_dies"))StepCar(Dt);
 else if(Now.Id==TEXT("landing"))StepLanding(Dt);
 else if(Now.Id==TEXT("hitchhiker"))StepHitcher(Dt);
 else if(Now.Id==TEXT("humor"))StepHumor(Dt);
 else if(Now.Id==TEXT("figure_near"))StepFigure(Dt);
 else if(Now.Id==TEXT("big_night"))StepBig(Dt);
 else if(Now.Id==TEXT("cb_stranded"))
 {
  if(Now.Age>=Now.Len)EndEvent(true);
 }
 else if(Now.Id==TEXT("cb_echo"))
 {
  // Heard, it is the night's danger. When the voice stops the set goes dead and for a while it is out there: in the truck the engine
  // and the lights die (CB-TRUCK-20261109: the CB is only in the truck). Out of the cab by then the night goes quiet, and at SARO
  // something knocks. Out on foot in that while, the light comes down.
  if(!Now.bMet&&Now.Age>1.2&&CanHearCb())MeetDanger();
  if(Now.Stage==0&&Now.Age>=Now.Yaw)
  {
   Now.Stage=1;Now.Watch=Now.Age+24;Now.Len=Now.Age+26;
   if(Driving()){FS47TroubleOpts O;O.bKey=true;M->World->Trouble.Start(ES47Trouble::Stall,O);M->World->Trouble.Dim=.05;bDimmed=true;}
   else if(US47Audio* A=M->Audio.Get())
   {
    if(A->Night)A->Night->Hush(40,.02,.2,3.);
    const FS47Obj EastDoor=M->Web->Area()==TEXT("saro")?M->Web->Obj(TEXT("room.objs.doorEast")):FS47Obj();
    if(EastDoor)for(int32 K=0;K<3;++K){FS47Sound O;O.At=EastDoor.WorldPosition()+FVector(0,1.3,0);O.Gain=.75f;O.Rate=1.1f;O.When=2.f+.42f*K;O.Lp=2200;A->Sfx(TEXT("thudSoft"),O);}
   }
  }
  if(Now.Stage==1&&bDimmed&&Now.Age>Now.Len-5){M->World->Trouble.Dim=1;bDimmed=false;}
  if(Now.Age>=Now.Len)EndEvent(true);
 }
 else if(!StepMore(Dt))EndEvent(false);
}
bool FS47Happenings::SiteTold(const FSite& S)
{
 const EReach K=ReachKindOf(S.Kind);
 if(K==EReach::No)return false;
 return (K==EReach::Rv||K==EReach::Carcass)?S.bHeard:S.bKnown;
}
void FS47Happenings::StepSites(double Dt)
{
 static_cast<void>(Dt);
 auto* F=M->Freeform.Get();
 const double Clock=F->Clock();
 // What has had its time goes, but never in front of the player.
 for(int32 I=Sites.Num()-1;I>=0;--I)
 {
  FSite& S=Sites[I];
  // EVENTS-WAIT-20261127 (S47EventsWait.h): told of and not found, it waits for the player past its time, until dawn; then it is missed.
  if(S.Until>0&&Clock>=S.Until&&S47EventsWait::On()&&S.MissedAt<0)
  {
   const S47EventsWait::ESite Fate=S47EventsWait::SiteFate(S.Until,Clock,SiteTold(S),S.bFound,S.bDone,false,true);
   if(Fate==S47EventsWait::ESite::Hold)
   {
    if(!HeldSiteSaid.Contains(S.Serial)){HeldSiteSaid.Add(S.Serial);UE_LOG(LogS47Happen,Display,TEXT("S47: events wait: %s at %s was told of and is not found: it waits for the player until dawn (%s)"),*S.Kind,*S.Title,*S47Hap::ClockText(Clock));}
    continue;
   }
   if(Fate==S47EventsWait::ESite::Missed)
   {
    S.MissedAt=Clock;S.bDone=true;S.Until=Clock+S47EventsWait::MissedKeepS;
    UE_LOG(LogS47Happen,Display,TEXT("S47: events wait: %s at %s was told of and nobody came by dawn: missed (%s), on the sheet until %s"),*S.Kind,*S.Title,*S47Hap::ClockText(Clock),*S47Hap::ClockText(S.Until));
    M->RequestAutosave();continue;
   }
  }
  if(S.Until>0&&Clock>=S.Until)
  {
   FVector At;double Away=1e9;
   if(WorldOf(S.X,S.Z,At))Away=FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z));
   if(Away>250||(S.Kind==TEXT("cattle")&&!Seen(At,400,50)))
   {
    UE_LOG(LogS47Happen,Display,TEXT("S47: happening site %s at %s gone"),*S.Kind,*S.Title);
    Past.Add({S.X,S.Z,S.Night});while(Past.Num()>MostPast)Past.RemoveAt(0); // LOOP-4-20261109: the needle remembers it
    Sites.RemoveAt(I);M->RequestAutosave();continue;
   }
  }
 }
 PlaceSites();
 // Noticed from where the player is: seen in fact (SeenLit), or heard (SiteSounds). Nothing is told; what is kept is what was seen.
 TArray<S47ReadableFar::FPoint> FarDoors; // READABLE-FAR-20261127 (PLAY-1126-03): the Plaza's flicker from far off
 for(FSite& S:Sites)
 {
  if(S.MissedAt>=0)continue; // EVENTS-WAIT-20261127: missed, it is over
  FVector At;if(!WorldOf(S.X,S.Z,At))continue;
  const double Away=AwayFrom(At);
  const double H=HourOfNight(Clock);
  if(S.Kind==TEXT("cinema")&&!S.bFound&&!S.bDone&&H>=19.5&&H<30&&S47ReadableFar::OnLeg(M)&&S47ReadableFar::FarWanted(S47ReadableFar::On(),false,Away,S47ReadableFar::FarFromM))
  {
   // a projector's light through glass doors: blue-white, never steady (two slow waves and a stutter)
   const double FarT=FPlatformTime::Seconds();
   const double Flick=.55+.25*FMath::Sin(FarT*7.3)+.2*FMath::Sin(FarT*2.1+1.3)*(FMath::Frac(FarT*.9)<.85?1.:.2);
   S47ReadableFar::FPoint FarP;FarP.At=At+FVector(0,2.5,0);FarP.Colour=FLinearColor(.72f,.82f,1.f);FarP.Glow=FMath::Clamp(Flick,.15,1.)*S47ReadableFar::HandIn(Away,S47ReadableFar::FarFromM);FarDoors.Add(FarP);
  }
  // The ring of cattle: made out only in light, the lamp's or the truck's or the day's. Heard before that (SiteSounds).
  if(S.Kind==TEXT("cattle")&&!S.bFound&&Away<170&&SeenLit(At+FVector(0,1,0),170,34,LitGround,TEXT("cattle")))
  {
   S.bFound=true;
   Noticed(TEXT("cattle_ring"),Away,TEXT("sight"),S.Serial);
   const FString Way=S47Hap::Compass(S.Az);
   const FSite* Ring=SiteOf(TEXT("landing"));
   const bool bRing=Ring&&Ring->Night>=S.Night-3&&Ring->bKnown&&Ring->Az>=0;
   // What was there, in numbers: the way their heads were turned, and (when one is on the map) the bearing of the last lights.
   F->RecordEvidence(FString::Printf(TEXT("cattle_ring_d%d"),S.Night),FString::Printf(TEXT("At %s, out by %s: seven head of cattle close in a ring, heads all one way, about %.0f degrees (%s). A bell on one of them. None of them grazing.%s"),*S47Hap::ClockText(Clock),*S.Title,S.Az,*Way,bRing?*FString::Printf(TEXT(" The landing bearing on the map from night %d is %.0f degrees from SARO."),Ring->Night,Ring->Az):TEXT("")));
   Deed(FString::Printf(TEXT("You stood and looked at the cattle out by %s."),*S.Title));
   UE_LOG(LogS47Happen,Display,TEXT("S47: happening cattle_ring seen at %.0f m, facing %.0f%s"),Away,S.Az,S.Variant==TEXT("landing")?TEXT(", toward the landing"):TEXT(""));
   M->RequestAutosave();
  }
  // GLIMPSE-ROAD-20261109: the prints on the shoulder, found on foot close by and looked at, in the day or in the lamp.
  if(S.Kind==TEXT("roadtracks")&&!S.bFound&&Away<9&&!Driving()&&SeenLit(At+FVector(0,.1,0),10,40,LitGround,S.Variant==TEXT("low")?TEXT("roadtracks_low"):TEXT("roadtracks_tall")))
  {
   S.bFound=true;
   const double Hr=S47Hap::HourOf(Clock);
   Noticed(TEXT("road_glimpse"),Away,TEXT("sight"),S.Serial);
   F->RecordEvidence(FString::Printf(TEXT("road_tracks_d%d"),S.Night),S47RoadGlimpse::TracksRecord(S.Variant==TEXT("low"),S47Hap::ClockText(Clock),Hr>=6.2&&Hr<19.6));
   // EVIDENCE-DOSSIER: prints in fours are the low one's, the long narrow ones the tall one's (Tom, 13 November): the ground, in its file.
   F->TagEvidence(FString::Printf(TEXT("road_tracks_d%d"),S.Night),S.Variant==TEXT("low")?S47Dossier::EKind::Low:S47Dossier::EKind::Tall,S47Dossier::EType::Ground);
   Deed(TEXT("You looked at the prints on the shoulder of the highway."));
   UE_LOG(LogS47Happen,Display,TEXT("S47: happening road_glimpse: the prints on the shoulder found at %.0f m (%s)"),Away,*S.Variant);
   M->RequestAutosave();
  }
  if(S.Kind==TEXT("rv")&&!S.bHeard&&!S.bFound&&(H>=19.5&&H<30))
  {
   // Its windows give their own light: seen from far off where nothing stands between.
   if(Outdoors()&&Away<1100&&SeenLit(At+FVector(0,2,0),1150,26,LitOwn,TEXT("rv")))
   {
    S.bHeard=true;Noticed(TEXT("stranded_rv"),Away,TEXT("sight"),S.Serial);
    UE_LOG(LogS47Happen,Display,TEXT("S47: happening stranded_rv seen at %.0f m"),Away);
    M->RequestAutosave();
   }
   else if(CanHearCb()&&Now.Id.IsEmpty()&&FS47NightRhythm::Roll(F->Seed(),int32(Clock/600.),0x52564342u)<.25f)
   {
    S.bHeard=true;Noticed(TEXT("stranded_rv"),1e6,TEXT("the radio"),S.Serial);
    Cb({FString::Printf(TEXT("Breaker one-nine. Who's camping way out past %s? Every light burning, plain as day from the blacktop. Party I wasn't asked to, I guess."),*Spoken(S.Title))},TEXT("old"),false);
    UE_LOG(LogS47Happen,Display,TEXT("S47: happening stranded_rv heard of on the CB"));
    M->RequestAutosave();
   }
  }
  if(S.Kind==TEXT("houselit")&&!S.bDone)
  {
   const FVector Win=At+FVector(0,1.7,0);
   if(!S.bFound&&Away>35&&Away<1300&&SeenLit(Win,1300,6,LitOwn,TEXT("litwin")))
   {
    S.bFound=true;Noticed(TEXT("house_lit"),Away,TEXT("sight"),S.Serial);
    F->RecordEvidence(FString::Printf(TEXT("house_lit_d%d"),S.Night),FString::Printf(TEXT("At %s a light was on in a window at %s."),*S47Hap::ClockText(Clock),*S.Title));
    UE_LOG(LogS47Happen,Display,TEXT("S47: happening house_lit seen at %.0f m"),Away);
    M->RequestAutosave();
   }
   if(Away<18)
   {
    // Out as the player comes up to it, with a screen door's slap somewhere at the back of the house.
    S.bDone=true;
    if(M->Audio){FS47Sound O;O.At=At+FVector(-3,1,4);O.Gain=.5f;O.Rate=1.15f;O.Lp=2600;M->Audio->Sfx(TEXT("thudSoft"),O);FS47Sound C=O;C.Gain=.25f;C.When=.18f;M->Audio->Sfx(TEXT("doorCreak0"),C);}
    if(S.bFound)F->RecordEvidence(FString::Printf(TEXT("house_lit_d%d_out"),S.Night),FString::Printf(TEXT("The light at %s went out as I came up to it. A door banged somewhere at the back."),*S.Title));
    Deed(FString::Printf(TEXT("You walked up to the lit window at %s."),*S.Title));
    M->RequestAutosave();
   }
  }
  // Seen from the street, the doors flickering, or found at them; heard through the doors before that (SiteSounds).
  if(S.Kind==TEXT("cinema")&&!S.bFound&&(Away<40||(Away<300&&SeenLit(At+FVector(0,2,0),320,18,LitOwn,TEXT("cinemalight")))))
  {
   S.bFound=true;Noticed(TEXT("cinema_film"),Away,Away<40?TEXT("sound"):TEXT("sight"),S.Serial);
   F->RecordEvidence(FString::Printf(TEXT("cinema_film_d%d"),S.Night),FString::Printf(TEXT("At %s the Plaza's doors were flickering blue-white, after the last show.%s"),*S47Hap::ClockText(Clock),Away<40?TEXT(" Through the doors, a projector running. The lobby lights were off."):TEXT("")));
   Deed(Away<40?TEXT("You listened at the cinema's doors."):TEXT("You saw the cinema's doors flicker from down the street."));
   M->RequestAutosave();
  }
 }
 StepRumors(Clock);
 S47ReadableFar::Show(M,TEXT("plaza"),FarDoors);
 StepPlaceMarks(); // NIGHT31-PLACES-20261114: the cairn's ring and the birds at the trough, found, or talked of
 StepPlaceWords(); // and the heard ones, told of on the CB or the walkie to one too far off to hear them
}
bool FS47Happenings::RumorOpen(const FSite& S,double Clock)
{
 const double H=NightHour(Clock);
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 const bool bKind=(S.Kind==TEXT("landing")&&!S.bKnown)||S.Kind==TEXT("carcass");
 return bKind&&S.Night<Night&&H>=20&&H<23&&!S.bHeard&&!S.bFound&&!S.bDone&&S.MissedAt<0&&(S.Until<=0||Clock<S.Until);
}
bool FS47Happenings::LandingRumorDue(double Clock) const
{
 const FSite* S=SiteOf(TEXT("landing"));
 return S&&RumorOpen(*S,Clock);
}
FString FS47Happenings::LandingRumorLead(double Clock) const
{
 const FSite* S=SiteOf(TEXT("landing"));
 if(!S||!S->bRumored||S->bFound||S->bDone||S->MissedAt>=0||(S->Until>0&&Clock>=S->Until))return FString();
 return Spoken(S->Title);
}
void FS47Happenings::StepRumors(double Clock)
{
 if(!M||M->ModalOpen()||!Now.Id.IsEmpty()||Uneasy.I>=0||Paced<RumorTry)return;
 const FSite* S=SiteOf(TEXT("landing"));
 if(!S||!RumorOpen(*S,Clock))S=SiteOf(TEXT("carcass"));
 if(!S||!RumorOpen(*S,Clock))return;
 RumorTry=Paced+4;
 const bool bLanding=S->Kind==TEXT("landing");
 const FString Where=Spoken(S->Title);
 const FString Line=bLanding
  ?FString::Printf(TEXT("Anybody else see something come down out past %s last night? I sure did. Slow, like it was being let down on a rope. I'm not going out there to look, either."),*Where)
  :FString::Printf(TEXT("Lost a heifer out by %s. Vet took one look at her and got back in his truck. I'd like to know what he saw."),*Where);
 const FString Report=bLanding
  ?FString::Printf(TEXT("A driver says he saw lights come down out past %s last night. Check the ground if you go. I'll pencil the bearing on your map."),*Where)
  :FString::Printf(TEXT("A rancher lost a heifer out by %s. The vet looked at her and would not say."),*Where);
 const TWeakObjectPtr<US47Main> WeakMain=M;
 const auto Heard=[WeakMain,Ser=S->Serial,Gen=CallGen,Clock]
 {
  if(WeakMain.IsValid()&&WeakMain->Freeform&&WeakMain->Freeform->Happenings)WeakMain->Freeform->Happenings->RumorHeard(Ser,Gen,Clock);
 };
 if(CanHearCb()){FS47FieldRadio::CbSay(M,{Line},bLanding?TEXT("man"):TEXT("old"),Heard);return;}
 if(M->FieldRadio)M->FieldRadio->TryReportLead(Report,Heard);
}
void FS47Happenings::RumorHeard(int32 Ser,uint32 Gen,double Clock)
{
 if(Gen!=CallGen)return;
 auto* F=M?M->Freeform.Get():nullptr;
 if(F&&FS47FreeformSession::NightOf(F->Clock())!=FS47FreeformSession::NightOf(Clock))return;
 const double At=F?F->Clock():Clock;
 FSite* S=Sites.FindByPredicate([Ser](const FSite& X){return X.Serial==Ser;});
 if(!S||!RumorOpen(*S,Clock)||(S->Until>0&&At>=S->Until))return;
 S->bHeard=S->bRumored=true;
 if(S->Kind==TEXT("landing")){S->bKnown=true;S->Spread=FMath::Max(S->Spread,30.);}
 if(!F)return;
 auto Ask=FS47Predecessor::AskAt(M,*S->Kind,S->Place,true,S->X,S->Z);
 Ask.Title=Spoken(S->Title);Ask.bFieldLead=S->Kind==TEXT("landing");
 bool bMissionHasPriority=false;
 if(F->Director&&Ask.bFieldLead)
 {
  const FS47Missions* Missions=F->Director->Mission();
  const FS47MissionMine* Mine=Missions?Missions->Mine():nullptr;
  const bool bShackYields=Mine&&Mine->LandingOwnsOpening(FS47FreeformSession::NightOf(At));
  const auto ShackRows=bShackYields?Mine->Rows():TArray<TPair<FString,bool>>();
  for(const auto& Row:F->Director->MissionRows())
   if(!Row.Value&&!ShackRows.ContainsByPredicate([&Row](const auto& Shack){return Row.Key==Shack.Key;})){bMissionHasPriority=true;break;}
 }
 const bool bMain=!bMissionHasPriority&&FS47Predecessor::NoteAsk(M,Ask);
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening %s at %s: rumor delivered as %s"),*S->Kind,*S->Place,bMain?TEXT("main lead"):TEXT("side lead"));
 M->RequestAutosave();
}
// What a lasting thing sounds like, from near enough to hear it: the herd's lowing and its bell, the camper's generator, the
// projector through the Plaza's doors. Started as the player comes near, stopped as they go (Tom's critics: sound, not a caption).
void FS47Happenings::SiteSounds()
{
 US47Audio* A=M->Audio.Get();if(!A)return;
 TSet<FString> Want;
 const bool bTime=Paced>=SoundNext;
 if(bTime)SoundNext=Paced+FMath::FRandRange(7.f,14.f);
 for(const FSite& S:Sites)
 {
  if(S.MissedAt>=0)continue; // EVENTS-WAIT-20261127: missed, silent
  FVector At;if(!WorldOf(S.X,S.Z,At))continue;
  const double Away=AwayFrom(At);
  if(S.Kind==TEXT("cattle")&&Away<220&&bTime)
  {
   // Now and then one of them lows, and the bell knocks as she shifts; nearer, more of them.
   if(FMath::FRand()<(Away<90?.7f:.4f)){FS47Sound O;O.At=At+FVector(FMath::FRandRange(-4.f,4.f),1.2,FMath::FRandRange(-4.f,4.f));O.Gain=.55f;O.Rate=FMath::FRandRange(.88f,1.08f);A->Sfx(Synth(TEXT("low")),O);}
   if(FMath::FRand()<.6f){FS47Sound B;B.At=At+FVector(1,1,-1);B.Gain=.35f;B.When=FMath::FRandRange(.5f,2.f);A->Sfx(Synth(TEXT("bell")),B);}
   if(!S.bFound)Noticed(TEXT("cattle_ring"),Away,TEXT("sound"),S.Serial);
  }
  if(S.Kind==TEXT("rv")&&!S.bDone&&Away<160)
  {
   const FString Key=FString::Printf(TEXT("hapRv%d"),S.Serial);Want.Add(Key);
   if(!LoopsOn.Contains(Key)){FS47Sound O;O.At=At+FVector(-1.5,.6,2.5);O.Gain=.3f;O.Rate=.62f;O.Lp=900;O.bLoop=true;A->LoopSfx(Key,A->Or(TEXT("obsGenerator"),TEXT("engineIdle")),O);LoopsOn.Add(Key);}
  }
  if(S.Kind==TEXT("cinema")&&Away<120)
  {
   const FString Key=FString::Printf(TEXT("hapCinema%d"),S.Serial);Want.Add(Key);
   if(!LoopsOn.Contains(Key)){FS47Sound O;O.At=At+FVector(0,1.5,-3);O.Gain=.4f;O.Lp=3200;O.bLoop=true;A->LoopSfx(Key,Synth(TEXT("projector")),O);LoopsOn.Add(Key);}
  }
  // D45-20261110: a ring's coals crackle, quietly and only close to (the panner's falloff does the rest), less as they go out.
  if(S.Kind==TEXT("landing")&&Away<22&&M->Freeform&&!S47HapRakedSite(M,S.Place,S.Night))
  {
   const double Hot=S47Hap::EmberHeat(M->Freeform->Clock()-(S.Until-S47Hap::RingLastS));
   if(Hot>.06)
   {
    const FString Key=FString::Printf(TEXT("hapEmbers%d"),S.Serial);Want.Add(Key);
    const float Level=float(.28*FMath::Pow(Hot,.8));
    if(!LoopsOn.Contains(Key)){FS47Sound O;O.At=At+FVector(0,.2,0);O.Gain=Level;O.bLoop=true;A->LoopSfx(Key,Synth(TEXT("crackle")),O);LoopsOn.Add(Key);}
    else A->LoopLevel(Key,Level,1.f);
   }
  }
  // IMPACT-SITE-20261117: the big night's mark the same while its coals last, a little louder (there are more of them) and from further.
  if(S.Kind==TEXT("bigmark")&&Away<32&&M->Freeform&&S47ImpactSite::ShapeOf(S.Variant).bHeat)
  {
   const double Hot=S47ImpactSite::LevelsOf(S47ImpactSite::AgeOf(M->Freeform->Clock(),S.Until)).Heat;
   if(Hot>.06)
   {
    const FString Key=FString::Printf(TEXT("hapImpact%d"),S.Serial);Want.Add(Key);
    const float Level=float(.36*FMath::Pow(Hot,.8));
    if(!LoopsOn.Contains(Key)){FS47Sound O;O.At=At+FVector(0,.2,0);O.Gain=Level;O.bLoop=true;A->LoopSfx(Key,Synth(TEXT("crackle")),O);LoopsOn.Add(Key);}
    else A->LoopLevel(Key,Level,1.f);
   }
  }
 }
 // The singer by the pool, while he sings.
 if(Now.Id==TEXT("humor")&&Now.Variant==TEXT("singer"))
 {
  FVector At;if(WorldOf(Now.X,Now.Z,At)&&AwayFrom(At)<140)
  {
   Want.Add(TEXT("hapSinger"));
   if(!LoopsOn.Contains(TEXT("hapSinger"))){FS47Sound O;O.At=At+FVector(0,1.6,0);O.Gain=.45f;O.bLoop=true;A->LoopSfx(TEXT("hapSinger"),Synth(TEXT("croon")),O);LoopsOn.Add(TEXT("hapSinger"));}
  }
 }
 for(auto It=LoopsOn.CreateIterator();It;++It)if(!Want.Contains(*It)){A->Stop(*It,.6f);It.RemoveCurrent();}
}
// Every lasting thing, drawn where it stands when the player is near enough to see it, in this area's terms.
void FS47Happenings::PlaceSites()
{
 const FString Area=M->Web->Area();
 const bool bLand=Area==TEXT("road")||Area==TEXT("diner");
 TSet<FString> Want;
 // LAND-PLACES-FIXES-20261114: a ring laid round the cairn is where the cairn stands today, if it has drifted since. (This writes the
 // site's own X and Z, which are saved: idempotent, and only the values change in the save, not its fields.)
 for(FSite& S:Sites)if(S.Kind==TEXT("cairnring"))S47LandPlaceFixes::Follow(M,S.Place,S.X,S.Z);
 bool bHooves=false; // HOOF-PRINTS-20261115
 bool bImpact=false; // IMPACT-SITE-20261117
 for(const FSite& S:Sites)
 {
  // EVENTS-WAIT-20261127: missed, what was the thing itself is over (the film, the herd); what lies there stays as its trace.
  if(S.MissedAt>=0&&(S.Kind==TEXT("cinema")||S.Kind==TEXT("cattle")))continue;
  FVector At;if(!WorldOf(S.X,S.Z,At))continue;
  const double Away=FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z));
  const bool bSameLand=bLand||S47OpenLand::LegFor(Area,S.X,S.Z)==Area;
  if(S.Kind==TEXT("rv")&&Away<2500)
  {
   // Its windows can be seen from far off; the camper itself only from the land.
   if(FProp* P=Prop(TEXT("rv"))){PoseProp(*P,At,S.Yaw);ShowProp(*P,bSameLand||Away>900);Want.Add(TEXT("rv"));}
   continue;
  }
  // A lit window in an empty house, seen from a long way off, out when you come up to it.
  if(S.Kind==TEXT("houselit")&&!S.bDone&&Away<1500)
  {
   if(FProp* P=Prop(TEXT("litwin"))){PoseProp(*P,At+FVector(0,1.7,0),S.Yaw);ShowProp(*P,true);Want.Add(TEXT("litwin"));}
   continue;
  }
  // The cinema's doors, flickering as a film runs inside for nobody.
  if(S.Kind==TEXT("cinema")&&Away<1500)
  {
   if(FProp* P=Prop(TEXT("cinemalight")))
   {
    PoseProp(*P,At,0);ShowProp(*P,true);Want.Add(TEXT("cinemalight"));
    const float K=FMath::Fmod(M->T*7.3,1.)<.15?.2f:FMath::FRandRange(.65f,1.f);
    for(FProp::FLamp& L:P->Lamps)if(UPointLightComponent* Lc=L.L.Get())Lc->SetIntensity(L.Lumens*K);
   }
   continue;
  }
  if(!bSameLand||Away>900)continue;
  const auto Show=[&](const TCHAR* Kind,const FVector& Foot,double Yaw){if(FProp* P=Prop(Kind)){PoseProp(*P,Foot,Yaw);ShowProp(*P,true);Want.Add(Kind);}};
  // Gone over by the military: no ring, only their raked circle where it was (drawn by S47Visitors).
  if(S.Kind==TEXT("landing")&&S47HapRakedSite(M,S.Place,S.Night)){M->Freeform->Visitors->RakeAt(S.Place,S.Night,S.X,S.Z);continue;}
  if(S.Kind==TEXT("landing"))
  {
   // Laid on the slope, not a flat plate half in the air (seen 8 November): the ground's fall across the ring, measured near.
   FQuat Tilt=FQuat::Identity;
   if(M->Player&&M->Player->Floor&&Away<300)
   {
    const double Ev=M->Player->Floor(At.X+3,At.Z),Wv=M->Player->Floor(At.X-3,At.Z),Sv=M->Player->Floor(At.X,At.Z+3),Nv=M->Player->Floor(At.X,At.Z-3);
    if(FMath::IsFinite(Ev)&&FMath::IsFinite(Wv)&&FMath::IsFinite(Sv)&&FMath::IsFinite(Nv))
     Tilt=FQuat::FindBetweenNormals(FVector(0,1,0),FVector(-(Ev-Wv)/6.,1.,-(Sv-Nv)/6.).GetSafeNormal());
   }
   if(FProp* Ring=Prop(TEXT("ring"))){PoseProp(*Ring,At,S.Yaw,Tilt);ShowProp(*Ring,true);Want.Add(TEXT("ring"));}
   // D45-20261110: its coals and their smoke while they last, from near enough to make them out (the ring itself from further).
   const double After=M->Freeform->Clock()-(S.Until-S47Hap::RingLastS);
   const double Hot=S47Hap::EmberHeat(After);
   if(Hot>.02&&Away<250)if(FProp* Em=Prop(TEXT("embers"))){PoseProp(*Em,At,S.Yaw,Tilt);ShowProp(*Em,true);Want.Add(TEXT("embers"));StepEmbers(*Em,Hot,S47Hap::SmokeOf(After));}
  }
  else if(S.Kind==TEXT("cattle"))
  {
   Show(TEXT("cattle"),At,S.Yaw);
   // HOOF-PRINTS-20261115: their hoof prints where the cast hook points, while it is live and not on hard ground
   FVector Hoof;bool bHard=false;CattleHoofAt(S,At,Hoof,bHard);
   if(S47HoofPrints::Drawn(S.Kind,S.bDone,S.Until,M->Freeform->Clock(),bHard)&&M->Web)
   {
    Hooves.Show(M->Web.Get(),FString::Printf(TEXT("cattle_%d_%d"),S.Night,S.Serial),Hoof,S.Yaw,S.Night*131+S.Serial,M->Player->Floor,Away<300);
    bHooves=true;
   }
  }
  // TRIPO-1115: Tom's Angus or Charolais by the site's seed when this build has them; the drawn cow on her side without them.
  else if(S.Kind==TEXT("carcass")){const TCHAR* Cow=S47Tripo1115::DeadCowKind(S47Tripo1115::CowForSite(S.Place,S.Serial,S.Night));Show(Prop(Cow)?Cow:TEXT("deadcow"),At,S.Yaw);}
  else if(S.Kind==TEXT("missing"))Show(TEXT("pickup"),At,S.Yaw);
  else if(S.Kind==TEXT("tracks"))Show(TEXT("tracks"),At,S.Yaw);
  // NIGHT31-PLACES-20261114: stones laid in a ring round the cairn, dead birds round the trough.
  else if(S.Kind==TEXT("cairnring"))
  {
   Show(TEXT("cairnring"),At,S.Yaw);
   // LAND-PLACES-FIXES-20261114: each stone on the ground under itself, not on the middle's height (on a slope they floated or sank)
   if(FProp* Ring=Prop(TEXT("cairnring")))for(FProp::FPart& Pt:Ring->Parts)if(UStaticMeshComponent* C=Pt.C.Get())
   {
    FVector Stone; // (S47LandPlaceFixes::StoneSeat: its self-test seats the same way on a sloped ground of its own)
    if(S47LandPlaceFixes::StoneSeat(FVector2D(S.X,S.Z),S.Yaw,Pt.At,[this](double Rx,double Rz,FVector& Into){return WorldOf(Rx,Rz,Into);},Stone))C->SetWorldLocation(S47Three::ToUE(Stone));
   }
  }
  else if(S.Kind==TEXT("deadbirds"))Show(TEXT("deadbirds"),At,S.Yaw);
  // GLIMPSE-ROAD-20261109: the prints going off the shoulder where something crossed (S.Yaw: along them, away from the road).
  else if(S.Kind==TEXT("roadtracks"))Show(S.Variant==TEXT("low")?TEXT("roadtracks_low"):TEXT("roadtracks_tall"),At,S.Yaw);
  // The big night's mark, in its own shape (S47BigNight.cpp).
  else if(S.Kind==TEXT("bigmark"))
  {
   // Laid on the slope it is on, as the ring is: not a flat plate half in the air.
   FQuat Tilt=FQuat::Identity;
   if(M->Player&&M->Player->Floor&&Away<300)
   {
    const double Ev=M->Player->Floor(At.X+3,At.Z),Wv=M->Player->Floor(At.X-3,At.Z),Sv=M->Player->Floor(At.X,At.Z+3),Nv=M->Player->Floor(At.X,At.Z-3);
    if(FMath::IsFinite(Ev)&&FMath::IsFinite(Wv)&&FMath::IsFinite(Sv)&&FMath::IsFinite(Nv))
     Tilt=FQuat::FindBetweenNormals(FVector(0,1,0),FVector(-(Ev-Wv)/6.,1.,-(Sv-Nv)/6.).GetSafeNormal());
   }
   const FString Mark=TEXT("bigmark_")+S.Variant;
   if(FProp* P=Prop(Mark)){PoseProp(*P,At,S.Yaw,Tilt);ShowProp(*P,true);Want.Add(Mark);}
   // IMPACT-SITE-20261117: the rim, the scorch, the glass, and while it is hot the coals, the smoke leaning with the wind and the
   // arcs from what is buried (their crackle here). The effects only from within 300 m; the scar as far as the mark is drawn.
   if(S47ImpactSite::ShapeOf(S.Variant).bHeat&&M->Web&&M->Freeform)
   {
    FS47ImpactSiteFx::FIn In;In.W=M->Web.Get();In.Key=FString::Printf(TEXT("bigmark_%s_%d_%d"),*S.Variant,S.Night,S.Serial);In.Variant=S.Variant;
    In.Center=At;In.Yaw=S.Yaw;In.Tilt=Tilt;In.Seed=S.Night*131+S.Serial;if(M->Player)In.Floor=M->Player->Floor;In.bMeasured=Away<300;
    In.AgeS=S47ImpactSite::AgeOf(M->Freeform->Clock(),S.Until);In.AwayM=Away;In.T=M->T;In.Tier=S47FxPass::Tier(M);In.bCalm=M->Flow&&M->Flow->bCalmFlash;
    const S47Weather::FLive& Air=S47Weather::Live();
    if(Air.bOn)In.WindUE=S47Three::DirToUE(FVector(Air.DirX,0,Air.DirZ)).GetSafeNormal2D()*(Air.Mph*44.7);
    if(M->Life)In.Flora=&M->Life->Flora;
    FS47ImpactSiteFx::FOut Burst;Impact.Show(In,Burst);bImpact=true;
    if(Burst.bSpark&&M->Audio)
    {
     // A snap out of the coals' own crackle: sharp and short for an arc, smaller for a coal that pops.
     FS47Sound O;O.At=Burst.At;O.Gain=Burst.bArc?.5f:.22f;O.Rate=FMath::FRandRange(1.5f,2.1f);O.From=FMath::FRandRange(0.f,3.4f);O.Dur=Burst.bArc?.24f:.12f;
     M->Audio->Sfx(Synth(TEXT("crackle")),O);
    }
   }
  }
  else if(S.Kind==TEXT("truck")&&!S.bDone)
  {
   if(S.Variant==TEXT("wrong"))Show(TEXT("handset"),At,S.Yaw);
   else
   {
    Show(TEXT("rig"),At,S.Yaw);
    if(S.Variant==TEXT("real"))
    {
     const FQuat Turn=S47Three::Euler(0,S.Yaw,0);FVector Man=At+Turn.RotateVector(FVector(2.6,0,-1.5));
     if(M->Player&&M->Player->Floor){const double Fl=M->Player->Floor(Man.X,Man.Z);if(FMath::IsFinite(Fl))Man.Y=Fl;}
     Show(TEXT("driver"),Man,S.Yaw+1.2);
    }
    // The hazard lamps.
    if(FProp* Rig=FindProp(TEXT("rig")))for(FProp::FLamp& L:Rig->Lamps)if(UPointLightComponent* Lc=L.L.Get())Lc->SetIntensity(FMath::Fmod(M->T,1.1)<.55?L.Lumens:0.f);
   }
  }
 }
 if(!bHooves)Hooves.Hide(); // HOOF-PRINTS-20261115
 if(!bImpact)Impact.Hide(); // IMPACT-SITE-20261117
 for(const TCHAR* K:{TEXT("ring"),TEXT("embers"),TEXT("cattle"),TEXT("rig"),TEXT("driver"),TEXT("handset"),TEXT("rv"),TEXT("litwin"),TEXT("cinemalight"),TEXT("deadcow"),TEXT("deadcow_angus"),TEXT("deadcow_charolais"),TEXT("pickup"),TEXT("tracks"),TEXT("roadtracks_low"),TEXT("roadtracks_tall"),TEXT("bigmark_column"),TEXT("bigmark_fall"),TEXT("bigmark_rise"),TEXT("cairnring"),TEXT("deadbirds")})if(!Want.Contains(K))if(FProp* P=FindProp(K))ShowProp(*P,false);
}
// D45-20261110: a ring's coals now (Hot, S47Hap::EmberHeat): each material's glow at that heat, flickering slowly and out of step with the
// others, duller red as they cool; the light over each nest with them; and the smoke over the nests while there is any (SmokeK).
void FS47Happenings::StepEmbers(FProp& P,double Hot,double SmokeK)
{
 const double T=M?M->T:0.;
 const float Cool=FMath::Clamp(float(Hot),0.f,1.f);
 for(FProp::FCoal& Coal:P.Coals)if(UMaterialInstanceDynamic* Mat=Coal.Mat.Get())
 {
  const double Flick=.72+.18*FMath::Sin(T*1.7+Coal.Phase)+.1*FMath::Sin(T*4.3+Coal.Phase*1.9);
  Mat->SetScalarParameterValue(TEXT("EmissivePower"),Coal.Glow*float(FMath::Clamp(Hot*Flick,0.,1.2)));
  Mat->SetVectorParameterValue(TEXT("Emissive"),FMath::Lerp(S47Three::Hex(S47Hap::EmberDull)*.6f,Coal.Col,Cool));
 }
 for(int32 I=0;I<P.Lamps.Num();++I)if(UPointLightComponent* Lc=P.Lamps[I].L.Get())Lc->SetIntensity(P.Lamps[I].Lumens*float(Hot*(.8+.2*FMath::Sin(T*2.1+I*1.7))));
 // Tom's smoke: one nest smoking as it thins, all three while it is thick.
 const int32 Lit=SmokeK>.6?3:SmokeK>.3?2:SmokeK>.04?1:0;
 for(int32 I=0;I<P.Smoke.Num();++I)if(UNiagaraComponent* Fx=P.Smoke[I].Get())
 {
  if(I<Lit&&!Fx->IsActive()){Fx->SetVisibility(true);Fx->Activate(true);}
  else if(I>=Lit&&Fx->IsActive())Fx->Deactivate();
 }
 // Or the engine's air: puff by puff up from each nest, none once the smoke is done.
 const FQuat Turn=P.Tilt*S47Three::Euler(0,P.Yaw,0);
 for(int32 I=0;I<P.Air.Num();++I)if(ULocalFogVolumeComponent* Fog=P.Air[I].Get())
 {
  const S47Hap::FWisp Wp=S47Hap::Wisp(I/S47Hap::WispPuffs,I%S47Hap::WispPuffs,T,SmokeK);
  Fog->SetVisibility(Wp.Ext>.01f);
  if(Wp.Ext<=.01f)continue;
  Fog->SetWorldLocation(S47Three::ToUE(P.Foot+Turn.RotateVector(Wp.At)));Fog->SetWorldScale3D(FVector(Wp.R/5.,Wp.R/5.,Wp.H/5.));
  Fog->SetRadialFogExtinction(Wp.Ext*S47Atmos::PocketMaskGain()); // (s47.fog.PocketMask.Gain: the wisps were designed for the product of coverages)
  // Lit a little from the coals under it, less as it rises.
  const float Warm=float(Hot*.012*FMath::Clamp(1.-(Wp.At.Y-.25)/2.4,0.,1.));
  Fog->SetFogEmissive(FLinearColor(Warm,Warm*.5f,Warm*.18f));
 }
}
// ---------------------------------------------------------------- car_dies: something goes over the truck
bool FS47Happenings::BeginCar(bool bForced,FString& Why)
{
 const FS47DriveController* D=Driving()?M->World->CabDrive():nullptr;
 if(!D){Why=TEXT("not driving");return false;}
 if(!bForced&&(FMath::Abs(D->Speed)<6||!D->bEngine)){Why=TEXT("not at speed");return false;}
 const double H=S47Hap::HourOf(M->Freeform->Clock());
 if(!bForced&&!(H>=20.5||H<5)){Why=TEXT("not in the dark");return false;}
 if(!bForced&&!MayStart(TEXT("car_dies"))){Why=TEXT("the rhythm says not now");return false;}
 if(!Prop(TEXT("passer"))){Why=TEXT("nothing to draw it with");return false;}
 Now=FActive();Now.Id=TEXT("car_dies");Now.Len=9;Now.bForced=bForced;Now.Serial=Serial+1;
 Now.At=D->Pos;Now.Dir=FVector(-FMath::Sin(D->Heading),0,-FMath::Cos(D->Heading));
 Now.Clock=M->Freeform->Clock();
 // UFO-CLOSE-20261203 (s47.ufo.CarDiesCraft): from night 8 and 22:00, about half: the craft itself hangs over the truck instead
 if(S47UfoClose::CarCraftBegin(M,Now.Serial))Now.Variant=TEXT("craft");
 return true;
}
void FS47Happenings::StepCar(double Dt)
{
 static_cast<void>(Dt);
 const FS47DriveController* D=Driving()?M->World->CabDrive():nullptr;
 const FVector Truck=D?D->Pos:Now.At;
 if(D)Now.Dir=FVector(-FMath::Sin(D->Heading),0,-FMath::Cos(D->Heading));
 // From behind and above, low over the cab, and on ahead: about six seconds.
 const double T=FMath::Clamp(Now.Age/6.,0.,1.);
 const FVector Side=FVector(-Now.Dir.Z,0,Now.Dir.X);
 const FVector At=Truck+Now.Dir*FMath::Lerp(-240.,320.,T)+Side*FMath::Lerp(-18.,24.,T)+FVector(0,FMath::Lerp(90.,55.,T)-30.*FMath::Sin(T*UE_DOUBLE_PI),0);
 // UFO-CLOSE-20261203: the craft over the truck owns the light (the passer stays hidden); it stalls the engine itself (no key)
 const bool bCraft=Now.Variant==TEXT("craft");
 if(bCraft)S47UfoClose::CarCraftStep(M,Now.Age,Truck,Now.Dir);
 if(FProp* P=Prop(TEXT("passer"))){PoseProp(*P,At,0);ShowProp(*P,!bCraft&&Now.Age<6.5);}
 auto& Tr=M->World->Trouble;
 if(Now.Stage==0&&Now.Age>1.9)
 {
  Now.Stage=1;if(D)Tr.Start(ES47Trouble::Flicker,[]{FS47TroubleOpts O;O.Len=.8;return O;}());
  if(M->Audio){FS47Sound S;S.Gain=.5f;S.Rate=.42f;S.Lp=380;S.At=At;M->Audio->Sfx(TEXT("thudSoft"),S);}
 }
 if(Now.Stage==1&&Now.Age>2.7)
 {
  Now.Stage=2;Tr.Dim=.02;bDimmed=true;
  if(D&&!bCraft)Tr.Start(ES47Trouble::Sputter,[]{FS47TroubleOpts O;O.Len=1.6;return O;}());
  if(M->Audio&&!bCraft)M->Audio->Boom(.35f); // (the craft is silent)
 }
 if(Now.Stage==2&&Now.Age>(bCraft?7.:6.4))
 {
  Now.Stage=3;Tr.Dim=1;bDimmed=false;
  if(D)Tr.Start(ES47Trouble::Flicker,[]{FS47TroubleOpts O;O.Len=.5;return O;}());
 }
 if(Now.Stage==3&&Now.Age>7.4)
 {
  Now.Stage=4;
  auto* F=M->Freeform.Get();
  if(Now.Variant==TEXT("craft"))F->RecordEvidence(FString::Printf(TEXT("car_dies_d%d"),F->Day()),FString::Printf(TEXT("On the road at %s something stopped over the truck, low, no sound. White light straight down through the windshield. The dash went dead, the compass card went round and round, the radio was nothing but carrier. The engine died under it. Then it was not there, and the engine caught again by itself."),*S47Hap::ClockText(Now.Clock)));
  else F->RecordEvidence(FString::Printf(TEXT("car_dies_d%d"),F->Day()),FString::Printf(TEXT("On the road at %s the headlights, the dash and the radio went dead for about four seconds while a light went over the truck, low. The engine coughed and kept running. Nothing on the road after, and nothing in the sky."),*S47Hap::ClockText(Now.Clock)));
  Deed(TEXT("You were on the road when your lights went out."));
 }
 if(Now.Age>=Now.Len)
 {
  if(bDimmed){Tr.Dim=1;bDimmed=false;}
  if(Now.Variant==TEXT("craft"))S47UfoClose::CarCraftEnd(M);
  // Half the time the dash clock is not right afterwards: part of the same passing, so before its rest begins.
  auto* F=M->Freeform.Get();
  if(Now.bForced||FS47NightRhythm::Roll(F->Seed(),F->Day(),0x41484541u)<.5f){FString Why;if(!StartEvent(TEXT("clock_ahead"),FString(),Now.bForced,Why)){UE_LOG(LogS47Happen,Display,TEXT("S47: happening clock_ahead after the passing refused: %s"),*Why);}}
  EndEvent(true);
 }
}
// ---------------------------------------------------------------- clock_ahead: forty minutes ahead after a passing
bool FS47Happenings::BeginAhead(bool bForced,FString& Why)
{
 if(!Driving()&&!bForced){Why=TEXT("not in the truck");return false;}
 if(!bForced&&!MayStart(TEXT("clock_ahead"))){Why=TEXT("the rhythm says not now");return false;}
 auto* F=M->Freeform.Get();
 AheadSeconds=40*60;AheadNight=FS47FreeformSession::NightOf(F->Clock());
 const double Clock=F->Clock();
 // Nothing is said: the dash itself reads ahead (FS47Happenings::DashClock), and the record has the two times.
 F->RecordEvidence(FString::Printf(TEXT("clock_ahead_d%d"),F->Day()),FString::Printf(TEXT("After the lights went over, the clock on the dash read %s when my watch said %s."),*S47Hap::ClockText(Clock+AheadSeconds),*S47Hap::ClockText(Clock)));
 Deed(TEXT("You drove on with the dash clock forty minutes fast."));
 return true;
}
// ---------------------------------------------------------------- cattle_ring
bool FS47Happenings::BeginCattle(bool bForced,FString& Why)
{
 auto* F=M->Freeform.Get();
 const FString Area=M->Web->Area();
 // Out on the land: the road's ground, or SARO's own past the fence (the farm lies in SARO's area).
 const bool bLand=Area==TEXT("road")||Area==TEXT("diner")||(Area==TEXT("saro")&&FS47FarmSite::OutOnFoot(Area,FVector2D(M->Player->Pos.X,M->Player->Pos.Z).Size(),Driving(),!Outdoors()));
 if(!bLand&&!bForced){Why=TEXT("not out on the land");return false;}
 if(!Outdoors()&&!bForced){Why=TEXT("indoors");return false;}
 if(SiteOf(TEXT("cattle"))){Why=TEXT("a ring is standing already");return false;}
 using S47Hap::Bit;
 // Nearer as the weeks go (the curve's "near"): a long way off at first, close by in the last week.
 const FSpot S=Where(TEXT("cattle_ring"),0,Bit(ES47PlaceTrait::Farm)|Bit(ES47PlaceTrait::Open),Bit(ES47PlaceTrait::Town)|Bit(ES47PlaceTrait::Saro)|Bit(ES47PlaceTrait::Indoors)|Bit(ES47PlaceTrait::Array),bForced?0:FMath::Max(35.,70.*NearK),bForced?0:FMath::Max(160.,420.*NearK),0.f,Serial,!bForced);
 double X=0,Z=0;
 if(S.bSet){X=S.X;Z=S.Z;}
 else if(bForced&&PlayerRoad(X,Z)){X+=40;}
 else{Why=TEXT("no open ground near");return false;}
 // Off the yard and the buildings, out in the open: thirty metres from the place, on its own side.
 const double A=FS47NightRhythm::Roll(F->Seed(),F->Day(),0x52494e47u)*2*UE_DOUBLE_PI;
 if(S.bSet){X+=FMath::Cos(A)*30;Z+=FMath::Sin(A)*30;}
 if(bForced)
 {
  // F10: fourteen metres ahead of the player, inside the lamp's reach, so that the line can be seen at once (45 m was too dark to see).
  if(M->Night&&M->Night->Flashlight){M->Night->Flashlight->bHave=true;M->Night->Flashlight->bOn=true;}
  double Px=0,Pz=0;
  if(PlayerRoad(Px,Pz)&&M->Player){X=Px-FMath::Sin(M->Player->Yaw)*14;Z=Pz-FMath::Cos(M->Player->Yaw)*14;}
 }
 if(!bForced&&!MayStart(TEXT("cattle_ring"))){Why=TEXT("the rhythm says not now");return false;}
 if(!Prop(TEXT("cattle"))){Why=TEXT("no cow models");return false;}
 FSite C;C.Kind=TEXT("cattle");C.Place=S.Place;C.Title=S.bSet?S.Title:TEXT("the open ground");C.Night=F->Day();C.Serial=Serial+1;C.X=X;C.Z=Z;
 C.Until=F->Clock()+50*60;
 // Toward the last lights that came down, when there are any; otherwise wherever tonight has them looking.
 const FSite* Ring=SiteOf(TEXT("landing"));
 if(Ring&&Ring->Night>=F->Day()-3){C.Az=S47Hap::Bearing(FS47Places::AzimuthOf(X,Z,Ring->X,Ring->Z));C.Variant=TEXT("landing");}
 else C.Az=S47Hap::Bearing(FS47NightRhythm::Roll(F->Seed(),F->Day(),0x53544152u)*360.);
 // The herd's yaw: 0 faces -z (north); a heading of Az degrees east of north.
 C.Yaw=-FMath::DegreesToRadians(C.Az);
 Sites.Add(C);UsedPlace(S.Place,TEXT("cattle_ring"));
 return true;
}
void FS47Happenings::UseCattle()
{
 const FSite* S=SiteOf(TEXT("cattle"));if(!S||!M->UI)return;
 auto* F=M->Freeform.Get();
 const FString Page=FString::Printf(TEXT("They do not move off when you walk in among them. Every head points the same way, about %.0f degrees, %s, at nothing you can see. One of them is shaking. No wind. No smell but cattle."),S->Az,*S47Hap::Compass(S->Az));
 F->RecordEvidence(FString::Printf(TEXT("cattle_ring_d%d"),S->Night),FString::Printf(TEXT("Seven head of cattle out by %s stood close in a ring, all facing about %.0f degrees, %s, and did not move off when I walked in among them."),*S->Title,S->Az,*S47Hap::Compass(S->Az)));
 Deed(FString::Printf(TEXT("You walked in among the cattle out by %s."),*S->Title));
 M->UI->Open(S47Kit::Shell(M->UI,TEXT("CATTLE IN A RING"),S47Kit::Col({S47Kit::Text(Page),S47Kit::Small(TEXT("Kept as a field record."))}),760));
}
// ---------------------------------------------------------------- cb_stranded
bool FS47Happenings::BeginStranded(const FString& Variant,bool bForced,FString& Why)
{
 auto* F=M->Freeform.Get();
 // NIGHT-20261110: what a slip has pointed at is out there whether or not anyone hears the call.
 const bool bPromised=LeadNow.bPointed&&LeadNow.Kind==TEXT("cb_stranded")&&LeadNow.Night==FS47FreeformSession::NightOf(F->Clock());
 // ANYWHERE-20261108: on the CB in the truck in his own words, or on foot through Dale on the walkie in hand (S47Hap::CallBy).
 const S47Hap::ECallBy By=S47Hap::ECallBy(CallNow());
 if(By==S47Hap::ECallBy::None&&!bForced&&!bPromised){Why=TEXT("nothing to hear it on: the CB in the truck or the walkie");return false;}
 if(const FSite* Old=SiteOf(TEXT("truck")))if(!Old->bDone){Why=TEXT("a driver is still waiting out there");return false;}
 using S47Hap::Bit;
 FSpot S=Where(TEXT("cb_stranded"),Bit(ES47PlaceTrait::Far),Bit(ES47PlaceTrait::Open)|Bit(ES47PlaceTrait::Road)|Bit(ES47PlaceTrait::Wash),Bit(ES47PlaceTrait::Town)|Bit(ES47PlaceTrait::Saro)|Bit(ES47PlaceTrait::Indoors),bForced?0:450,0,1.f,Serial);
 if(!S.bSet)S=Where(TEXT("cb_stranded"),0,Bit(ES47PlaceTrait::Open)|Bit(ES47PlaceTrait::Wash),Bit(ES47PlaceTrait::Town)|Bit(ES47PlaceTrait::Saro)|Bit(ES47PlaceTrait::Indoors),bForced?0:450,0,1.f,Serial+7);
 if(!S.bSet){Why=TEXT("nowhere far out to be stuck");return false;}
 if(!bForced&&!MayStart(TEXT("cb_stranded"))){Why=TEXT("the rhythm says not now");return false;}
 FString Kind=Variant;
 if(Kind.IsEmpty())
 {
  // The voice that is not right comes more often as the weeks go (the curve's danger): rare in the first.
  const float R=FS47NightRhythm::Roll(F->Seed(),F->Day(),0x56415249u);
  const float Wrong=.04f+.2f*(M->Rhythm?M->Rhythm->Data().Week(F->Day()).Danger:.4f);
  Kind=R<Wrong?TEXT("wrong"):R<Wrong+.33f?TEXT("empty"):TEXT("real");
 }
 Now=FActive();Now.Id=TEXT("cb_stranded");Now.Variant=Kind;Now.bForced=bForced;Now.Place=S.Place;Now.Title=S.Title;Now.Serial=Serial+1;
 const bool bWrong=Kind==TEXT("wrong");
 TArray<FString> Lines={
  FString::Printf(TEXT("Break one-nine, break one-nine. Anybody out toward %s?"),*Spoken(S.Title)),
  TEXT("Got my rig sunk to the axles in sand out here, and no shovel worth a darn."),
  bWrong?TEXT("I'll pay for the trouble. I'm not going anywhere. Come on back. Come on back."):TEXT("I'll pay for the trouble. I'm not going anywhere. Come on back.")};
 const FString Voice=bWrong?TEXT("roswell"):FS47NightRhythm::Roll(F->Seed(),F->Day(),0x564f4943u)<.5f?TEXT("man"):TEXT("old");
 // On foot with the walkie: the county rang it through to Dale's bench and he passes it on (the CB is the callers' own voices).
 const bool bByWalkie=By==S47Hap::ECallBy::Walkie;
 // His rig is a few metres off the place itself, beside it. On the list before anything is said: a call heard at once finds it.
 const double A=FS47NightRhythm::Roll(F->Seed(),F->Day(),0x52494753u)*2*UE_DOUBLE_PI;
 FSite T;T.Kind=TEXT("truck");T.Variant=Kind;T.Place=S.Place;T.Title=S.Title;T.Night=F->Day();T.Serial=Serial+1;T.X=S.X+FMath::Cos(A)*14;T.Z=S.Z+FMath::Sin(A)*14;T.Yaw=A+.4;T.bHeard=false;
 // Until noon tomorrow.
 T.Until=(FMath::FloorToDouble((F->Clock()-8*3600)/86400.)+1)*86400.+12*3600.;
 UsedPlace(S.Place,TEXT("cb_stranded"));
 // Nothing of him is on the map, and he is not noticed, until Dale has really said it (CallHeard); never said, he is let go (StepCalls).
 const FString Passed=FString::Printf(TEXT("A driver's rig is sunk to the axles in sand out toward %s, and he's asking for help. Says he'll pay for the trouble."),*Spoken(S.Title));
 // On the CB too: a call that waits (or is let go) marks nothing till it is heard.
 const FS47Predecessor::FDaleAsk RigAsk=FS47Predecessor::AskAt(M,TEXT("stranded"),S.Place,true,T.X,T.Z); // DALEHINT-20261117
 PostCall(MoveTemp(T),[this,bByWalkie,bWrong,&Lines,&Voice,&Passed,RigAsk](TFunction<void()> Heard){if(bByWalkie)Tip(Lines,Voice,Passed,MoveTemp(Heard),FS47Predecessor::WillAsk(M,RigAsk));else Cb(Lines,Voice,bWrong,MoveTemp(Heard));});
 double Secs=0;for(const FString& L:Lines)Secs+=S47CB::SecsOf(L)+.6;
 Now.Len=Secs+3;
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening cb_stranded at %s called in %s"),*S.Place,bByWalkie?TEXT("through Dale on the walkie"):TEXT("on the CB"));
 // The voice that is not right comes back only to one who heard it himself (cb_echo is the CB's own).
 if(bWrong&&!bByWalkie){bEchoArmed=true;EchoFrom=F->Day();}
 return true;
}
bool FS47Happenings::BeginEcho(bool bForced,FString& Why)
{
 auto* F=M->Freeform.Get();
 if(!CanHearCb()){Why=TEXT("no CB to hear it on: only sitting in the truck");return false;}
 if(!bForced&&!MayStart(TEXT("cb_echo"))){Why=TEXT("the rhythm says not now");return false;}
 const FString Did=Deeds.IsEmpty()?FString(TEXT("You were out on the road at night.")):Deeds[int32(FS47NightRhythm::Roll(F->Seed(),F->Day(),0x44454544u)*Deeds.Num())%Deeds.Num()];
 Now=FActive();Now.Id=TEXT("cb_echo");Now.bForced=bForced;Now.bDanger=true;Now.Serial=Serial+1;Now.Clock=F->Clock();
 const TArray<FString> Lines={Did,TEXT("You did. Come on back.")};
 if(M->Audio){FS47Sound S;S.Gain=.4f;S.Dest=TEXT("radio");M->Audio->Sfx(M->Audio->Or(TEXT("radio_crackle_short"),TEXT("alienRadio")),S);}
 Cb(Lines,TEXT("roswell"),true);
 double Secs=0;for(const FString& L:Lines)Secs+=S47CB::SecsOf(L)+.6;
 // Yaw holds how long the voice speaks; then the set goes dead (StepEvent).
 Now.Yaw=Secs+.5;Now.Len=Secs+30;
 F->RecordEvidence(FString::Printf(TEXT("cb_echo_d%d"),F->Day()),FString::Printf(TEXT("At %s the CB opened by itself on nineteen and a voice said, slowly: \"%s\" Then there was only hiss on the channel."),*S47Hap::ClockText(F->Clock()),*Did));
 return true;
}
 // LEAD-FELT-20261110: below
FS47Happenings::FSpot FS47Happenings::SpineLandingSpot() const
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->EventPlaces)return {};
 // A saved landing may already have a field record or a bearing at its original site.
 const FS47EventPlace* E=LeadNow.Night==6&&LeadNow.Kind==TEXT("landing")?F->EventPlaces->Find(LeadNow.Place):nullptr;
 if(!E)E=F->EventPlaces->Find(TEXT("windmill"));
 return E?FSpot{E->Id,E->Title,E->X,E->Z,true}:FSpot();
}
void FS47Happenings::LeaveLandingRing(const FSpot& Spot,int32 Night,int32 SiteSerial,double Clock)
{
 auto* F=M->Freeform.Get();
 const double A=FS47NightRhythm::Roll(F->Seed(),Night,0x4c4e4441u)*2*UE_DOUBLE_PI;
 const double X=Spot.X+FMath::Cos(A)*45,Z=Spot.Z+FMath::Sin(A)*45;
 double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
 const int32 B=Branches();
 const double Spread=B>0?FS47Places::SpreadFor(B):40.;
 const double Err=(FS47NightRhythm::Roll(F->Seed(),Night,0x4c42455au)-.5)*Spread;
 FSite Ring;Ring.Kind=TEXT("landing");Ring.Place=Spot.Place;Ring.Title=Spot.Title;Ring.Night=Night;Ring.Serial=SiteSerial;
 Ring.X=X;Ring.Z=Z;Ring.Yaw=A;Ring.Spread=Spread;Ring.Until=Clock+S47Hap::RingLastS;
 Ring.Az=S47Hap::Bearing(FS47Places::AzimuthOf(SaroX,SaroZ,X,Z)+Err);
 Sites.RemoveAll([](const FSite& Old){return Old.Kind==TEXT("landing");});
 Sites.Add(Ring);UsedPlace(Spot.Place,TEXT("landing"));
}
void FS47Happenings::LeaveRingAt(const FString& Place,const FString& Title,double RoadX,double RoadZ,int32 Night,double Clock,bool bKnown)
{
 // ROCK-LANDING-20261205: LeaveLandingRing's own site, at the spot itself (not 45 m off a place); its bearing from SARO exact
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F)return;
 double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
 FSite Ring;Ring.Kind=TEXT("landing");Ring.Place=Place;Ring.Title=Title;Ring.Night=Night;Ring.Serial=++Serial;
 Ring.X=RoadX;Ring.Z=RoadZ;Ring.Yaw=FS47NightRhythm::Roll(F->Seed(),Night,0x524b5952u)*2*UE_DOUBLE_PI;Ring.Spread=40.;Ring.Until=Clock+S47Hap::RingLastS;
 Ring.Az=S47Hap::Bearing(FS47Places::AzimuthOf(SaroX,SaroZ,RoadX,RoadZ));Ring.bKnown=bKnown;
 Sites.RemoveAll([](const FSite& Old){return Old.Kind==TEXT("landing");});
 Sites.Add(Ring);UsedPlace(Place,TEXT("landing"));
 UE_LOG(LogS47Happen,Display,TEXT("S47: a landing's ring left at %s (road %.0f, %.0f), night %d%s"),*Title,RoadX,RoadZ,Night,bKnown?TEXT(", its bearing known"):TEXT(""));
}
void FS47Happenings::LeaveRoadTracks(int32 Night,int32 SiteSerial,double Z,double Off,bool bLow)
{
 FSite Track;Track.Kind=TEXT("roadtracks");Track.Variant=bLow?TEXT("low"):TEXT("tall");Track.Title=TEXT("the highway");
 Track.Night=Night;Track.Serial=SiteSerial;Track.X=Off*6.5;Track.Z=Z;
 FVector A0,A1;
 Track.Yaw=WorldOf(Track.X,Z,A0)&&WorldOf(Track.X+Off,Z,A1)?FMath::Atan2(A1.X-A0.X,A1.Z-A0.Z):0.;
 Track.Until=Night*86400.+20*3600.;
 Sites.RemoveAll([](const FSite& Old){return Old.Kind==TEXT("roadtracks");});
 Sites.Add(Track);
}
void FS47Happenings::LeaveMissedSpineTrace(int32 Night)
{
 const TCHAR* Lead=SpineLeadOf(Night);
 auto* F=M?M->Freeform.Get():nullptr;
 if(!Lead||!F||!F->RulesLive()||F->InTutorial()||SpineLeadStarted(Night)||F->Clock()<Night*86400.+6.*3600.)return;
 // TOM-1127-22: the spine's own rows: pencilled missed at their place, the slip owed for the morning (StepSpineRows)
 if(const S47SpineWeek1::FRow* R=SpineRowOf(Night))
 {
  // Review (1 Dec): never open while it was up (held by a scenario, the big night, the mission, the week's case or another
  // happening the whole time): it lapses with no pencil and no slip, given up once.
  if(!SpineOpen.Contains(Night))
  {
   SpineMissed.Add(Night,FString());SpineSlipsRead.Add(Night);
   UE_LOG(LogS47Happen,Display,TEXT("S47: spine night %d: %s was held by others all its hours: lapses, not missed"),Night,R->Lead?R->Lead:TEXT(""));
   M->RequestAutosave();
   return;
  }
  MissSpineRow(*R,Night);return;
 }
 if(Night==6)
 {
  const FSpot Spot=SpineLandingSpot();
  if(!Spot.bSet)return;
  LeaveLandingRing(Spot,Night,++Serial,(Night-1)*86400.+SpineLeadFrom(Night)*3600.);
  SpineMissed.Add(6,Spot.Title);
 }
 else
 {
  const FS47EventPlace* Turnoff=F->EventPlaces?F->EventPlaces->Find(TEXT("road:turnoff")):nullptr;
  if(!Turnoff)return;
  LeaveRoadTracks(Night,++Serial,Turnoff->Z,-1.,true);
  SpineMissed.Add(7,Turnoff->Title);
 }
 // Only the site is left. StepSites records an observation when the player actually finds it.
 LastDays.Add(Lead,Night);
 UE_LOG(LogS47Happen,Display,TEXT("S47: spine night %d: %s missed; a trace remains"),Night,Lead);
 M->RequestAutosave();
}
bool FS47Happenings::BeginLanding(bool bForced,FString& Why)
{
 auto* F=M->Freeform.Get();
 const bool bAtSaro=M->Web->Area()==TEXT("saro");
 const bool bSpine=!bForced&&S47Hap::SpineLeadId(FS47FreeformSession::NightOf(F->Clock()))&&F->Day()==6;
 // ANYWHERE-20261108: indoors away from the array it can still come, when somebody out there can call it in (CallInLanding).
 const bool bCalled=S47Hap::ECallBy(CallNow())!=S47Hap::ECallBy::None;
 if(!bForced&&!Outdoors()&&!bAtSaro&&!bCalled){Why=TEXT("indoors, away from the array, and nothing to hear it called in on");return false;}
 // Nearer as the weeks go: past the low ground at first, then in plain sight from where the player stands.
 const FS47PlaceNeed Need=S47Hap::LandingNeed(NearK,bForced);
 FSpot S=bSpine?SpineLandingSpot():Where(TEXT("landing"),uint32(Need.All),uint32(Need.Any),uint32(Need.Not),Need.MinM,Need.MaxM,Need.FarShare,Serial);
 if(!S.bSet){Why=TEXT("no open ground for it");return false;}
 if(bSpine)
 {
  double SaroX=0,SaroZ=0,Px=0,Pz=0;
  S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
  const bool bPositionKnown=PlayerRoad(Px,Pz);
  const bool bAtYard=bPositionKnown&&FVector2D(Px-SaroX,Pz-SaroZ).SizeSquared()<=FMath::Square(150.);
  const bool bNearLanding=bPositionKnown&&Outdoors()&&FVector2D(Px-S.X,Pz-S.Z).SizeSquared()<=FMath::Square(650.);
  if(!bAtYard&&!bNearLanding){Why=TEXT("waiting at SARO or near the landing");return false;}
 }
 if(!bForced&&!MayStart(TEXT("landing"))){Why=TEXT("the rhythm says not now");return false;}
 if(!bForced&&!bSpine&&F->BigThingToday()){Why=TEXT("one big thing a night: another has played");return false;} // N1110 (pace, critic 3)
 if(!Prop(TEXT("lander"))){Why=TEXT("nothing to draw it with");return false;}
 // On open ground a little off the place's own point, never on top of a building.
 LeaveLandingRing(S,F->Day(),Serial+1,F->Clock());
 // HIVE-NEXT-20261203 (s47.hive.LandOnFresh): the Hive's fresh marks stand at this place (week 3, laid at the catch): it sets down on
 // them, the ring's middle theirs, so the marks and the landing agree (its bearing from SARO keeps the error it was given)
 {
  FString FrPlace,FrArea;FVector FrMid=FVector::ZeroVector;double FrX=0,FrZ=0;
  if(F->FarmSite&&F->FarmSite->FreshSpot(FrPlace,FrArea,FrMid)&&S47HiveMark::LandsOnFresh(S47HiveMark::LandOnFreshOn(),!S.Place.IsEmpty()&&FrPlace==S.Place,true,bForced,bSpine)
   &&S47OpenLand::RoadOf(FrArea,FrMid.X,FrMid.Z,FrX,FrZ)&&S47OpenLand::InRim(FrX,FrZ,50)&&F->FarmSite->FreshClear(S47Hap::FreshClearM)) // (open ground, nothing standing round it)
  {
   FSite& OnFresh=Sites.Last();
   double FrSaroX=0,FrSaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,FrSaroX,FrSaroZ);
   const double Turn=FS47Places::AzimuthOf(FrSaroX,FrSaroZ,FrX,FrZ)-FS47Places::AzimuthOf(FrSaroX,FrSaroZ,OnFresh.X,OnFresh.Z);
   OnFresh.X=FrX;OnFresh.Z=FrZ;OnFresh.Az=S47Hap::Bearing(OnFresh.Az+Turn);
   UE_LOG(LogS47Happen,Display,TEXT("S47: happening landing at %s sets down on the Hive's fresh marks (%.0f, %.0f)"),*S.Place,FrX,FrZ);
  }
 }
 const FSite& Ring=Sites.Last();
 // Ten seconds of warning (StepLanding), then twenty coming down, a pulse, and out.
 Now=FActive();Now.Id=TEXT("landing");Now.Place=S.Place;Now.Title=S.Title;Now.X=Ring.X;Now.Z=Ring.Z;Now.Yaw=Ring.Az;Now.Len=S47Hap::LandingLen;Now.bForced=bForced;Now.Serial=Serial+1;Now.Clock=F->Clock();
 if(bSpine)Now.Variant=TEXT("spine_n06");
 double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
 // LEAD-FELT-20261110: where a slip has pointed tonight it sits lit on the ground a while after (StepLanding), long enough to get there.
 if(bSpine||(!bForced&&LeadNow.bPointed&&LeadNow.Kind==TEXT("landing")&&LeadNow.Night==FS47FreeformSession::NightOf(F->Clock())&&!S.Place.IsEmpty()&&S.Place==LeadNow.Place))
 {
  Now.Len+=S47Hap::LeadSit(FVector2D::Distance(FVector2D(SaroX,SaroZ),FVector2D(Ring.X,Ring.Z)));
  UE_LOG(LogS47Happen,Display,TEXT("S47: happening landing at the place a slip pointed to: it sits on the ground %.0f s after it comes down"),Now.Len-S47Hap::LandingLen);
 }
 // UFO-CLOSE-20261203 (s47.ufo.LandingStays): from night 15 it waits on the ground for the player (S47UfoClose::LandingStayStep), then
 // lifts straight up; its length is only the most it may wait
 if(S47UfoClose::LandingStayBegin(M,Now.Serial,bForced,bSpine)){Now.Variant=TEXT("stays");Now.Len=S47Hap::LandingLen+S47UfoClose::StayMaxSeconds+S47UfoClose::HoldGiveUp+S47UfoClose::LiftSeconds+5.;}
 return true;
}
void FS47Happenings::StepLanding(double Dt)
{
 static_cast<void>(Dt);
 FVector Ground;
 const bool bHere=WorldOf(Now.X,Now.Z,Ground);
 US47Audio* A=M->Audio.Get();
 // The warning: the crickets stop and a dog far off, then whatever runs on power falters. Nothing in the sky yet.
 if(Now.Stage==0&&Now.Age>1.5)
 {
  Now.Stage=1;
  if(Now.Variant==TEXT("spine_n06")&&M->CarRadio&&M->CarRadio->Live()&&M->CarRadio->Station==TEXT("caliche"))
   M->CarRadio->Carrier(7.);
  S47HapOmen::Forewarn(M,TEXT("happen:landing_warning"),Eye(),bHere?&Ground:nullptr,160,.5,60);
  if(A&&bHere)A->Far(TEXT("dog1"),Ground+FVector(40,2,-30),.25f,.95f);
  {FS47EventCtx Quiet;S47EventScript::Play(M,TEXT("landing_warning"),Quiet);} // N1110-5: the hum, the thought, the gear and Dale are its script's
 }
 if(Now.Stage==1&&Now.Age>6)
 {
  Now.Stage=2;
  if(Driving())M->World->Trouble.Start(ES47Trouble::Flicker,[]{FS47TroubleOpts O;O.Len=.9;return O;}());
  else if(!Outdoors()){if(A){FS47Sound O;O.Gain=.12f;O.Rate=.8f;A->Sfx(TEXT("switch"),O);A->HoldRoomTone(.2f,.15f);}ToneBack=M->T+1.6;}
  else if(M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn){M->Night->Flashlight->Flicker(.7,TEXT("cue"));ToneBack=M->T+1.2;}
 }
 // Then down slowly over twenty seconds from two hundred and fifty metres, a pulse on the ground, and out.
 // LEAD-FELT-20261110: one a slip pointed at sits lit on the ground for Len's seconds past a landing's own (Sit) before the pulse.
 const double Sit=FMath::Max(0.,Now.Len-S47Hap::LandingLen);
 const double Down=Now.Age-10.;
 const double T=FMath::Clamp(Down/20.,0.,1.);
 const double Up=FMath::Lerp(260.,5.,1.-FMath::Square(1.-T));
 const FVector At=Ground+FVector(FMath::Sin(Now.Age*.4)*6,Up,0);
 // UFO-CLOSE-20261203 (s47.ufo.LandingStays): down, one that waits is the craft's own (lamps low, waiting, holding, the lift)
 const bool bStays=Now.Variant==TEXT("stays")&&S47UfoClose::LandingStayIs(Now.Serial);
 FVector StayAt=At;bool bStayShown=false,bStayGone=false;
 if(bStays&&Down>=20)bStayGone=S47UfoClose::LandingStayStep(M,Dt,Ground,bHere,Down-20.,StayAt,bStayShown); // (its wait runs out away from it too)
 if(FProp* P=Prop(TEXT("lander")))
 {
  if(bStays&&Down>=20){PoseProp(*P,StayAt,Now.Age*.3);ShowProp(*P,bHere&&bStayShown);}
  else
  {
   PoseProp(*P,At,Now.Age*.3);
   const bool bOn=bHere&&Down>=0&&(Down<20+Sit||(Down-Sit<23.5&&FMath::Fmod(Down-Sit,.6)<.35));
   ShowProp(*P,bOn);
  }
 }
 if(bStayGone)Now.Len=FMath::Min(Now.Len,Now.Age);
 // LEAD-FELT-20261110: or from SARO's control room, out through the window the player is looking out of toward it (WindowLine).
 bool bPane=false;
 if(bHere&&Down>=0&&!Now.bSeen&&M->Player&&Seen(At,4500,38))
 {
  const FS47Cam Cam=FS47Cam::Of(M->Player);const FVector Fwd=FVector(Cam.Forward.X,0,Cam.Forward.Z).GetSafeNormal();
  const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);const FVector Out=FVector(At.X-Feet.X,0,At.Z-Feet.Z).GetSafeNormal();
  FVector Through=Fwd;bPane=S47HapTiers::WindowLine(M,Feet,Fwd,Through)&&FVector::DotProduct(Through,Out)>.94;
 }
 if(bHere&&Down>=0&&!Now.bSeen&&(bPane||SeenLit(At,4500,38,LitOwn,TEXT("lander"))))
 {
  Now.bSeen=true;Noticed(TEXT("landing"),AwayFrom(At),bPane?TEXT("sight, through the window"):TEXT("sight"));
  UE_LOG(LogS47Happen,Display,TEXT("S47: happening landing seen at %.0f m%s"),FVector::Dist(Eye(),At),bPane?TEXT(" through a SARO window"):TEXT(""));
 }
 // LEAD-FELT-20261110: sitting, it goes as the player comes up to it (S47Hap::LeadSitGone, by the tier): the pulse now, and out.
 if(!bStays&&Sit>0&&bHere&&Down>=20&&Down<20+Sit&&AwayFrom(Ground)<S47Hap::LeadSitGone(S47NightTiers::AtClockPlace(M->Freeform->Clock(),FS47FreeformSession::NightOf(M->Freeform->Clock()),M->Freeform->AwayOutdoorsNow())))
 {
  Now.Len=FMath::Min(Now.Len,Now.Age+6.);
  UE_LOG(LogS47Happen,Display,TEXT("S47: happening landing: the player came up to it (%.0f m), it goes"),AwayFrom(Ground));
 }
 const bool bEnd=Now.Age>=Now.Len;
 // LEAD-FELT-20261110: one that sits is logged as it touches down (Stage 3), while it is still out there to be gone to; seen after
 // that, it is kept as seen at once. One that does not sit is logged at its end, as before.
 if(!bEnd&&!(Sit>0&&Down>=20&&(Now.Stage<3||Now.bSeen)))return;
 auto* F=M->Freeform.Get();
 FSite* R=nullptr;for(FSite& S:Sites)if(S.Kind==TEXT("landing")&&S.Serial==Now.Serial)R=&S;
 // At SARO the array logs it whether or not anyone is at the monitor; it is said only to one in the building.
 const bool bLogged=M->Web->Area()==TEXT("saro");
 const bool bAtMonitor=bLogged&&FS47FieldRadio::InSaroBuilding(M);
 // LOOP-3-20261109: the array's own log has it, whoever is at SARO and whether or not anyone saw it: a time from out there can be
 // set against it (FS47FreeformSession::SameMinute). LOOP-4: logged with nobody watching, its bearing is the night's one pointing-out
 // at the land, or nothing on the map when the night has had it.
 const bool bFirstLog=Now.Stage<3;
 if(bFirstLog){Now.Stage=3;if(F)F->NoteArrayMinute(Now.Clock,Now.Clock+FMath::Max(Now.Len,60.),TEXT("landing"));}
 const bool bSeenLater=!bFirstLog&&Now.bSeen&&R&&F&&!F->HasFinding(FString::Printf(TEXT("landing_seen_d%d"),R->Night));
 if(R&&(bSeenLater||(bFirstLog&&(Now.bSeen||Now.bForced||(bLogged&&!BigOwns(FS47FreeformSession::NightOf(Now.Clock))&&TakePointOut(F?F->Director.Get():nullptr,FS47FreeformSession::NightOf(Now.Clock)))))))
 {
  R->bKnown=true;
  // N1110-5: the beeps, the printer, the line on the screen and the finding are its script's (landing_seen_log when it was seen,
  // landing_logged when only the array has it); the old ones play only if the script cannot, and for a forced one nobody saw.
  bool bScripted=false;
  if(Now.bSeen||!Now.bForced)
  {
   FS47EventCtx Pulse;Pulse.Words.Add(TEXT("clock"),S47Hap::ClockText(Now.Clock));
   Pulse.Words.Add(TEXT("az"),FString::Printf(TEXT("%.0f"),R->Az));Pulse.Words.Add(TEXT("spread"),FString::Printf(TEXT("%.0f"),R->Spread));Pulse.Words.Add(TEXT("landing_night"),FString::FromInt(R->Night));
   bScripted=S47EventScript::Play(M,Now.bSeen?TEXT("landing_seen_log"):TEXT("landing_logged"),Pulse);
  }
  // Only what it means for the map: what came down was on the screen, or on the array's monitor with its beeps and the printer.
  if(!bScripted&&bAtMonitor&&!Now.bSeen&&M->Audio)
  {
   for(int32 K=0;K<4;++K)M->Audio->Beep(1320.f,.06f,.05f,.18f*K,TEXT("square"));
   FS47Sound P;P.At=FVector(-4,1,2);P.Gain=.3f;P.When=.9f;const FS47Play Line=M->Audio->Sfx(TEXT("printer"),P);
   if(Line&&M->Audio->Ctx.IsValid())Line.Src->Stop(M->Audio->Ctx->CurrentTime()+3.);
  }
  if(!bScripted&&M->UI&&(Now.bSeen||bAtMonitor))M->UI->Toast(Now.bSeen?FString::Printf(TEXT("Bearing on your map (%s)."),*S47Keys::MapSaid()):FString::Printf(TEXT("ARRAY / A bearing logged, on your map (%s)."),*S47Keys::MapSaid()),5);
  if(bScripted){}
  else if(Now.bSeen||Now.bForced)F->RecordEvidence(FString::Printf(TEXT("landing_seen_d%d"),R->Night),FString::Printf(TEXT("At %s lights came down out on the land, about %.0f degrees from SARO, give or take %.0f, and went out on the ground."),*S47Hap::ClockText(Now.Clock),R->Az,R->Spread));
  else F->RecordEvidence(FString::Printf(TEXT("landing_logged_d%d"),R->Night),FString::Printf(TEXT("At %s the array logged something low on the horizon coming down, about %.0f degrees from SARO, give or take %.0f."),*S47Hap::ClockText(Now.Clock),R->Az,R->Spread));
  if(Now.bSeen)Deed(TEXT("You watched the lights come down."));
 }
 // ANYWHERE-20261108: down where nobody saw it and the array did not point it out: somebody out on the land did, and calls it in now,
 // while it is fresh (or, sitting, while it is still out there). Not heard tonight: talked of the next evening as before (StepSites).
 if(bFirstLog&&R&&!R->bKnown&&!Now.bSeen&&!Now.bForced)CallInLanding(*R);
 // (Called in counts as kept only once it was heard, CallHeard.)
 if(bEnd)EndEvent(Now.bSeen||bLogged||(R&&R->bHeard));
}
bool FS47Happenings::CallInLanding(FSite& R)
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||R.Kind!=TEXT("landing"))return false;
 const S47Hap::ECallBy By=S47Hap::ECallBy(CallNow());
 if(By==S47Hap::ECallBy::None)return false;
 const FString Named=Spoken(R.Title);
 // A stranger's own words on the CB; on foot, Dale passes the gist on over the walkie (Tip, CB-WALKIE-20261108). Its bearing goes on
 // the map, and it is noticed, only once it is really heard (CallHeard); let go unheard, it is talked of the next evening (StepSites).
 Tip({FString::Printf(TEXT("Breaker one-nine. Anybody else just see that? Lights came down slow out toward %s and went out on the ground."),*Named),
  TEXT("I'm not driving out there to look. Somebody ought to.")},FS47NightRhythm::Roll(F->Seed(),R.Night,0x4c43414cu)<.5f?TEXT("man"):TEXT("old"),
  FString::Printf(TEXT("A driver on nineteen says he just saw lights come down out toward %s. Nobody has gone to look."),*Named),HeardHook(R.Serial),
  FS47Predecessor::WillAsk(M,FS47Predecessor::AskAt(M,TEXT("landing"),R.Place,true,R.X,R.Z)));
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening landing at %s called in %s"),*R.Place,By==S47Hap::ECallBy::Cb?TEXT("on the CB"):TEXT("through Dale on the walkie"));
 return true;
}
uint8 FS47Happenings::CallNow() const
{
 return uint8(S47Hap::CallBy(CanHearCb(),M&&M->FieldRadio.IsValid()&&M->FieldRadio->HearsDaleNow()));
}
bool FS47Happenings::CallMarks(FSite& S,bool bFresh,bool bPin,const FVector2D& Saro,float Roll,double Wide)
{
 if(S.bFound||S.bDone)return false;
 // Heard only after its night: a ring is heard of (no rumour of it again) but nothing goes on the map; a driver is long gone.
 if(!bFresh){if(S.Kind==TEXT("truck"))S.bDone=true;else S.bHeard=true;return false;}
 const bool bWas=S.bHeard;S.bHeard=true;
 // A stuck driver's truck is on the map by being heard of (SiteView).
 if(S.Kind!=TEXT("landing"))return !bWas;
 if(!bPin||S.bKnown)return false;
 // Where he saw it from is not where it is: wide, and not on the true line.
 S.Spread=FMath::Max(S.Spread,Wide);
 S.Az=S47Hap::Bearing(FS47Places::AzimuthOf(Saro.X,Saro.Y,S.X,S.Z)+CallOffset(Roll,S.Spread));
 S.bKnown=true;
 return true;
}
double FS47Happenings::CallOffset(float Roll,double Spread)
{
 // Within half the spread either way, never on the true line: at least CallMinOff degrees off it.
 const double Half=FMath::Max(Spread*.5,CallMinOff);
 const double R=FMath::Clamp(double(Roll),0.,1.)*2.-1.;
 return (R<0?-1.:1.)*FMath::Lerp(CallMinOff,Half,FMath::Abs(R));
}
TFunction<void()> FS47Happenings::HeardHook(int32 Ser)
{
 const uint32 Gen=CallGen;
 // The self-test has no game to outlive it; in a game, the session is looked up when the call is heard, and one from an earlier
 // session (a Continue, a new game: serials begin again) is let go by its generation.
 if(!M)return [this,Ser,Gen]{CallHeard(Ser,Gen);};
 const TWeakObjectPtr<US47Main> WeakMain=M;
 return [WeakMain,Ser,Gen]{if(WeakMain.IsValid()&&WeakMain->Freeform&&WeakMain->Freeform->Happenings)WeakMain->Freeform->Happenings->CallHeard(Ser,Gen);};
}
void FS47Happenings::PostCall(FSite&& Site,const TFunction<void(TFunction<void()>)>& Send)
{
 const int32 Ser=Site.Serial;
 Sites.Add(MoveTemp(Site));
 CallsDue.Add(Ser,Paced+CallWaitS);
 if(Send)Send(HeardHook(Ser));
}
bool FS47Happenings::CallLapsed(const FSite& S,const double* Due,double PacedNow)
{
 return S.Kind==TEXT("truck")&&!S.bHeard&&!S.bDone&&!S.bFound&&(!Due||*Due<PacedNow);
}
void FS47Happenings::StepCalls()
{
 // A stuck driver whose call was never heard (let go while Dale was busy, or lost to a Continue: held calls are not saved) is let go
 // too, so that he neither waits unseen nor keeps the next one from calling.
 // (And a call whose site is gone, a newer ring in its place: nothing left to wait for.)
 for(auto It=CallsDue.CreateIterator();It;++It){const int32 Ser=It.Key();if(!Sites.ContainsByPredicate([Ser](const FSite& X){return X.Serial==Ser;}))It.RemoveCurrent();}
 for(FSite& S:Sites)if(CallLapsed(S,CallsDue.Find(S.Serial),Paced))
 {
  S.bDone=true;CallsDue.Remove(S.Serial);
  UE_LOG(LogS47Happen,Display,TEXT("S47: happening cb_stranded at %s: the call was never heard, the driver is let go"),*S.Place);
 }
}
void FS47Happenings::CallHeard(int32 Ser,uint32 Gen)
{
 if(Gen!=CallGen){UE_LOG(LogS47Happen,Display,TEXT("S47: happening call %d heard from an earlier session: let go"),Ser);return;}
 CallsDue.Remove(Ser);
 FSite* S=nullptr;for(FSite& X:Sites)if(X.Serial==Ser&&(X.Kind==TEXT("landing")||X.Kind==TEXT("truck")))S=&X;
 if(!S){UE_LOG(LogS47Happen,Display,TEXT("S47: happening call %d heard, but no site has that serial"),Ser);return;}
 if(S->bHeard||S->bFound||S->bDone)return;
 auto* F=M?M->Freeform.Get():nullptr;
 const bool bLanding=S->Kind==TEXT("landing");
 double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
 // Without a game (the self-test): only the marks.
 if(!F){CallMarks(*S,true,true,FVector2D(SaroX,SaroZ),.75f,CallSpread);return;}
 // Heard after the night it was about (held past the morning): heard of, never on the new night's map or count.
 const bool bFresh=S->Night==F->Day();
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 const bool bAtSaro=M->Web&&M->Web->Area()==TEXT("saro");
 // LOOP-4: at SARO a landing's bearing on the map is the night's one pointing-out at the land; with none left it is only heard.
 const bool bPin=bFresh&&CallPins(bLanding,bAtSaro,bLanding&&bAtSaro&&!S->bKnown&&!BigOwns(Night)&&TakePointOut(F->Director.Get(),Night));
 // PHOTO-LOOP-20261122 (s47.photo.NarrowAfterMiss): after two trips out that brought nothing back, a landing called in is a step narrower,
 // never under S47PhotoLoop::CallFloor (DECISIONS, ANYWHERE: at least 15 either way); spent once it is on the map that narrow
 const bool bNarrow=bLanding&&F->Places&&F->Places->NarrowDue();
 const double Wide=bNarrow?S47PhotoLoop::Narrower(CallSpread,S47PhotoLoop::CallFloor):CallSpread;
 const bool bMapped=CallMarks(*S,bFresh,bPin,FVector2D(SaroX,SaroZ),FS47NightRhythm::Roll(F->Seed(),S->Night,0x43414c4cu^uint32(Ser)),Wide);
 const bool bTighter=bMapped&&bNarrow&&S->Spread<CallSpread-.5;
 if(bTighter)F->Places->NarrowSpent(TEXT("a landing called in"));
 if(bFresh)Noticed(bLanding?TEXT("landing"):TEXT("cb_stranded"),1e6,TEXT("the radio"),Ser);
 if(bMapped)Say((bLanding?FString::Printf(TEXT("On your map: the way he said it came down (%s)."),*S47Keys::MapSaid()):FString::Printf(TEXT("On your map: where the driver said he is (%s)."),*S47Keys::MapSaid()))+(bTighter?S47PhotoLoop::NarrowSaid():FString()),3,5);
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening %s at %s: the call was heard%s"),bLanding?TEXT("landing"):TEXT("cb_stranded"),*S->Place,!bFresh?TEXT(" after its night: nothing on the map"):bMapped?TEXT(", on the map"):TEXT(", nothing on the map (the night's pointing-out is spent)"));
 M->RequestAutosave();
}
void FS47Happenings::UseSite(const FString& Kind)
{
 FSite* S=SiteOf(Kind);if(!S||!M->UI||!M->Freeform)return;
 auto* F=M->Freeform.Get();
 TArray<S47Kit::FW> PanelRows;FString Title;
 // TOM-1127-22 (s47.spine.Weeks24): a spine row's site not looked at by its dawn: what is left of it, no record and no lead.
 if(S->MissedAt>=0&&S47SpineWeek1::WeeksOn())for(const TPair<int32,FString>& Miss:SpineMissed)
 {
  const S47SpineWeek1::FRow* R=S47SpineWeek1::RowOf(Miss.Key);
  if(!R||!R->Gone||Kind!=S47Hap::SiteKindOf(R->Happening)||S->Night<Miss.Key||S->Night>Miss.Key+1)continue;
  PanelRows.Add(S47Kit::Text(R->Gone));
  Deed(FString::Printf(TEXT("You went out to %s after the night had gone."),*S->Title));
  UE_LOG(LogS47Happen,Display,TEXT("S47: spine night %d: %s looked at after it was missed"),Miss.Key,*Kind);
  M->UI->Open(S47Kit::Shell(M->UI,Kind==TEXT("carcass")?TEXT("DEAD COW"):TEXT("TOO LATE"),S47Kit::Col(PanelRows),760));
  return;
 }
 const bool bFirst=!S->bFound;S->bFound=true;
 if(Kind==TEXT("landing"))
 {
  Title=TEXT("SCORCHED GROUND");
  PanelRows.Add(S47Kit::Text(TEXT("A ring of scorched ground about nine yards across, the caliche baked pale under the black. Four marks are pressed into it, square-sided, each deeper on the north side. Inside the ring the beetles lie dead on their backs and the creosote is brown on the side that faces the middle. Outside it nothing is touched.")));
  if(GeigerBuilt())PanelRows.Add(S47Kit::Text(TEXT("COUNTER / It climbs from the edge of the ring and pegs in the middle.")));
  const FString Key=FString::Printf(TEXT("lights_trace_landing_d%d"),S->Night);
  if(!F->HasFinding(Key))F->RecordEvidence(Key,FString::Printf(TEXT("A scorched ring with four marks pressed into it out by %s, dead insects and burnt brush inside it and nothing touched outside."),*S->Title));
  if(F->NightLog && F->Clock() >= FS47NightLog::DuskOf(3) && F->Clock() < FS47NightLog::SixOf(3))
  {
   const FString Check = F->NightLog->DayThreeReceiverCheck();
   if(!Check.IsEmpty()) PanelRows.Add(S47Kit::Text(Check));
  }
  // Found: its bearing from SARO is exact now, and on the map.
  {double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);S->Az=S47Hap::Bearing(FS47Places::AzimuthOf(SaroX,SaroZ,S->X,S->Z));S->Spread=4;S->bKnown=true;}
  Deed(FString::Printf(TEXT("You found the scorched ring out by %s."),*S->Title));
 }
 else if(Kind==TEXT("rv"))
 {
  Title=TEXT("THE CAMPER");
  // Somebody is in it, and will not come out (the empty-car motif belongs to the rig on the CB and the district wagon).
  FString Page=TEXT("An old camper a long way from any road, every light on and a generator running under it. You knock. The blind in the door moves an inch and drops back. A man's voice, polite and tired, says he is fine, thank you, and would you please go away. A sharp chemical smell comes out of the vent, like a school lab shut up for the summer. On the dash, a short-brimmed hat. Tire tracks come in across the flat; none go out.");
  if(bFirst&&F->Places)
  {
   const FString Next=F->Places->NextUnknown(F->Day()+S->Serial);
   if(const FS47Places::FDef* D=Next.IsEmpty()?nullptr:FS47Places::Def(Next))
   {
    F->Places->Hear(Next);
    Page+=FString::Printf(TEXT(" Under the wiper, a page torn from a notebook: penciled bearings in a small, careful hand, one place circled: %s. It is on your map."),D->Title);
   }
  }
  PanelRows.Add(S47Kit::Text(Page));
  const FString Key=FString::Printf(TEXT("rv_d%d"),S->Night);
  if(!F->HasFinding(Key))F->RecordEvidence(Key,FString::Printf(TEXT("A camper stood out by %s with every light on and a generator running. A man inside would not open the door and asked me to go. A chemical smell from the vent. Tracks in, none out."),*S->Title));
  Deed(TEXT("You knocked on the door of the camper with every light on."));
 }
 else if(Kind==TEXT("carcass"))
 {
  Title=TEXT("DEAD COW");
  PanelRows.Add(S47Kit::Text(TEXT("A cow on her side in a ring of flattened grass. One ear is gone, and an eye, and a strip of hide along the jaw. The edges are smooth, almost sealed. There is no blood on the ground. No tracks come in and none go out, not even hers. The flies have left her alone.")));
  if(GeigerBuilt())PanelRows.Add(S47Kit::Text(TEXT("COUNTER / A little over background beside her, and in the ring.")));
  const FString Key=FString::Printf(TEXT("carcass_d%d"),S->Night);
  if(!F->HasFinding(Key))F->RecordEvidence(Key,FString::Printf(TEXT("A dead cow out by %s in a ring of flattened grass: clean cuts, no blood, no tracks in or out."),*S->Title));
  Deed(FString::Printf(TEXT("You found the dead cow out by %s."),*S->Title));
 }
 else if(Kind==TEXT("missing"))
 {
  if(S->bDone)return;
  Title=TEXT("BLUE PICKUP");
  // Not another empty car with the keys in it: a flat, a jack, and a man who walked. The ordinary answer can be the true one.
  PanelRows.Add(S47Kit::Text(TEXT("His pickup, nosed into the bank of the wash, the left front tire flat and the jack still under the bumper. The cab is shut and cold. His hat on the dash. A cane is gone from the rack behind the seat. His boot prints, one dragging, go off down the bottom of the wash toward the county road.")));
  const FString Key=FString::Printf(TEXT("missing_d%d"),S->Night);
  if(!F->HasFinding(Key))F->RecordEvidence(Key,FString::Printf(TEXT("The missing man's pickup out by %s: nosed into the wash with a flat, the jack under it, his prints going off down the wash toward the county road."),*S->Title));
  Deed(TEXT("You found the missing man's pickup."));
  // Called in at the next CB or the station's phone (StepReport): the county is looking for him.
  if(S->Variant!=TEXT("reported")){S->Variant=TEXT("noted");PanelRows.Add(S47Kit::Small(TEXT("You take down the plate. The county wants to hear of it: a CB or the station's phone.")));}
 }
 else if(Kind==TEXT("truck"))
 {
  if(S->bDone)return;
  if(S->Variant==TEXT("real"))
  {
   Title=TEXT("STUCK RIG");
   F->SpendTime(30*60.);const int32 Paid=F->EarnSide(15,TEXT("stuck rig"));
   FString Lead=TEXT("says the CB has been strange out this way lately, and will not say how.");
   if(F->Places)
   {
    const FString Next=F->Places->NextUnknown(F->Day()+S->Serial*3);
    if(const FS47Places::FDef* D=Next.IsEmpty()?nullptr:FS47Places::Def(Next)){F->Places->Hear(Next);Lead=FString::Printf(TEXT("says he saw a light sitting out by %s a few nights back. He did not go and look. It is on your map."),D->Title);}
   }
   PanelRows.Add(S47Kit::Text(TEXT("He has been at it with a tire iron. Between the two of you, his jack and a board off the trailer, it comes out in half an hour. ")+S47HapPay::RigPaid(Paid)+Lead));
   F->RecordEvidence(FString::Printf(TEXT("cb_helped_d%d"),S->Night),S47HapPay::RigFound(Paid,S->Title));
   Deed(TEXT("You dug a man's rig out of the sand."));
   S->bDone=true;
  }
  else if(S->Variant==TEXT("empty"))
  {
   Title=TEXT("EMPTY RIG");
   PanelRows.Add(S47Kit::Text(TEXT("The rig is down to the axles with the engine idling, the cab light on and the CB set to nineteen, hissing. His jacket over the seat, a cigarette burned down to the filter in the ashtray. Nobody. His boot prints go out to the fence and along it a way, and then there is only the fence.")));
   F->RecordEvidence(FString::Printf(TEXT("cb_empty_d%d"),S->Night),FString::Printf(TEXT("The driver who called for help by %s was not with his rig. Engine idling, the CB on, his prints going out along the fence and no further."),*S->Title));
   Deed(TEXT("You looked in the cab of an empty rig."));
  }
  else
  {
   Title=TEXT("NO RIG");
   PanelRows.Add(S47Kit::Text(TEXT("There is no rig. No tire tracks, no boot prints. On a fence post at head height a CB handset hangs by its coiled cord, the end of it wound around the wire. The handset is warm.")));
   F->RecordEvidence(FString::Printf(TEXT("cb_wrong_d%d"),S->Night),FString::Printf(TEXT("Nobody by %s, where the call said. No rig, no tracks: a CB handset hanging on a fence post by its cord, still warm."),*S->Title));
   Deed(TEXT("You found a handset hanging on a fence post."));
   S->bDone=true;
  }
 }
 if(PanelRows.IsEmpty())return;
 PanelRows.Add(S47Kit::Small(bFirst?TEXT("Kept as a field record."):TEXT("Already in your field records.")));
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening site %s (%s) looked at%s"),*Kind,*S->Variant,bFirst?TEXT(", first time"):TEXT(""));
 M->UI->Open(S47Kit::Shell(M->UI,Title,S47Kit::Col(PanelRows),760));
 M->RequestAutosave();
}
// ---------------------------------------------------------------- hitchhiker
bool FS47Happenings::BeginHitcher(bool bForced,FString& Why)
{
 double X=0,Z=0,TruckSpeed=0;
 if(!OnHighway(X,Z,TruckSpeed)){Why=TEXT("not on the highway");return false;}
 if(!bForced&&FMath::Abs(TruckSpeed)<8){Why=TEXT("not at speed");return false;}
 if(!S47Hap::Exists(S47Hap::HitcherModel)){Why=TEXT("no figure for her in this build");return false;}
 if(!bForced&&!MayStart(TEXT("hitchhiker"))){Why=TEXT("the rhythm says not now");return false;}
 const FS47DriveController* D=M->World->CabDrive();
 const FVector Fwd(-FMath::Sin(D->Heading),0,-FMath::Cos(D->Heading));
 const double Dir=Fwd.Z<0?-1.:1.; // road-local z runs south: north-bound is -z
 Now=FActive();Now.Id=TEXT("hitchhiker");Now.bForced=bForced;Now.bDanger=true;Now.Serial=Serial+1;Now.Clock=M->Freeform->Clock();
 // On the right-hand shoulder, a long way ahead, facing the truck.
 Now.X=-Dir*5.2;Now.Z=Z+Dir*(bForced?110.:170.);Now.Yaw=Dir<0?0.:UE_DOUBLE_PI;
 Now.Len=240;
 if(!Prop(TEXT("hitcher"))){Now=FActive();Why=TEXT("no figure for her in this area");return false;}
 return true;
}
void FS47Happenings::StepHitcher(double Dt)
{
 auto* F=M->Freeform.Get();
 FVector Her;const bool bHere=WorldOf(Now.X,Now.Z,Her);
 FProp* P=Prop(TEXT("hitcher"));
 const FS47DriveController* D=Driving()?M->World->CabDrive():nullptr;
 const FVector Truck=D?D->Pos:M->Player->Pos;
 const double Away=bHere?FVector2D::Distance(FVector2D(Her.X,Her.Z),FVector2D(Truck.X,Truck.Z)):1e9;
 const FVector Fwd=D?FVector(-FMath::Sin(D->Heading),0,-FMath::Cos(D->Heading)):FVector(0,0,-1);
 const double Ahead=bHere?FVector::DotProduct(Her-Truck,Fwd):0;
 // Nothing is said on the screen: she is there in the lights, beside you through the window, or not.
 const auto Finish=[&](const FString& Page,const FString& Did)
 {
  F->RecordEvidence(FString::Printf(TEXT("hitcher_d%d"),F->Day()),Page);
  Deed(Did);
  if(M->Audio){FS47Sound S;S.Gain=.25f;S.Rate=.6f;S.Lp=900;M->Audio->Sfx(TEXT("doorCreak1"),S);}
  EndEvent(true);
 };
 // Met: seen standing there in the truck's lights (not only looked toward in the dark), or stopped for.
 if(!Now.bMet&&(Now.Stage>=1||(bHere&&Away<230&&SeenLit(Her+FVector(0,1.6,0),240,28,LitGround,TEXT("hitcher")))))MeetDanger();
 // Beside the player in the cab: low in the passenger seat, as much of her as shows through the glass, looking ahead.
 const auto InSeat=[&]
 {
  FS47Truck* T=M->World->CabTruck();if(!P||!T)return false;
  PoseProp(*P,T->LocalToWorld(FVector(.42,-.24,.2)),T->Rotation.Y+UE_DOUBLE_PI);ShowProp(*P,true);return true;
 };
 switch(Now.Stage)
 {
 case 0: // standing by the road, her hand out
  if(P){PoseProp(*P,Her,Now.Yaw);ShowProp(*P,bHere);}
  if(D&&Away<20&&FMath::Abs(D->Speed)<1.5)
  {
   Now.Stage=1;Now.Age=0;
   UE_LOG(LogS47Happen,Display,TEXT("S47: happening hitchhiker: the truck stopped for her"));
  }
  else if(D&&Ahead<-22&&Away<120)
  {
   // Passed without stopping: in the mirror a moment, and then not.
   Now.Stage=4;Now.Age=0;
   UE_LOG(LogS47Happen,Display,TEXT("S47: happening hitchhiker: passed"));
  }
  else if(Now.Age>Now.Len||(!Driving()&&Now.Age>30))EndEvent(false);
  break;
 case 1: // the truck stopped beside her: she turns to the cab and looks in
  if(P){const FVector To=Truck-Her;PoseProp(*P,Her,FMath::Atan2(To.X,To.Z));ShowProp(*P,bHere);}
  if(Now.Age>7||Now.bSeen)
  {
   Now.Stage=2;Now.Age=0;
   // The passenger door, the seat taking her weight, and there she is beside you.
   if(M->Audio){FS47Sound S;S.Gain=.4f;S.At=Truck+FVector(1,1,0);M->Audio->Sfx(TEXT("doorMetal"),S);FS47Sound Seat=S;Seat.Gain=.18f;Seat.Rate=.7f;Seat.When=.9f;Seat.Lp=700;M->Audio->Sfx(TEXT("thudSoft"),Seat);}
   if(!InSeat()&&P)ShowProp(*P,false);
   Now.At=Truck;
   // While she sits there, getting out is getting out under it.
   Now.Watch=Now.Age+45;Now.Title=TEXT("the highway");
  }
  else if(D&&FMath::Abs(D->Speed)>4&&Away>25){Now.Stage=4;Now.Age=0;}
  break;
 case 2: // beside you, until a moment you do not see: the engine dies, and the seat is empty
  if(!InSeat()&&P)ShowProp(*P,false);
  if(Now.Stage==2&&((D&&FVector2D::Distance(FVector2D(Truck.X,Truck.Z),FVector2D(Now.At.X,Now.At.Z))>320)||Now.Age>45))
  {
   // The price of stopping for her: the engine dies, and by the dash clock twenty minutes have gone that nobody drove.
   if(P)ShowProp(*P,false);
   F->SpendTime(20*60.);
   if(D){FS47TroubleOpts O;O.bKey=true;M->World->Trouble.Start(ES47Trouble::Stall,O);}
   Finish(FString::Printf(TEXT("At %s a woman by the highway thumbed a ride and never said a word. She got in. Farther on the engine quit, the seat beside me was empty with the lock still down, and the dash clock was twenty minutes on."),*S47Hap::ClockText(Now.Clock)),TEXT("You stopped for the woman by the road."));
  }
  break;
 case 4: // gone in the mirror
  // ANCHOR-ROAD-20261203 (S47RoadAnchors, road:rearview): from night 8, with the Jeep's mirrors live, she stays there turned to the truck
  // while she is in its mirrors, until the driver has looked at her in one (or at most 20 s), then is gone as before.
  if(S47RoadAnchors::StepRearview(M,Dt,Now.Serial,Now.bForced,bHere,Her))Now.Age=FMath::Min(Now.Age,S47RoadAnchors::MirrorHoldAge);
  if(P){PoseProp(*P,Her,Now.Yaw+(Now.Age>.4?UE_DOUBLE_PI:0.));ShowProp(*P,bHere&&Now.Age<1.3);}
  if(Now.Age>2.2)
  {
   // Once more, further on, on the same shoulder: then not again.
   double Rx=0,Rz=0;
   if(!Now.bDone&&D&&RoadOfWorld(D->Pos,Rx,Rz))
   {
    const double Dir=Fwd.Z<0?-1.:1.;
    Now.bDone=true;Now.Stage=0;Now.Age=0;Now.Len=50;Now.X=-Dir*5.;Now.Z=Rz+Dir*150.;
    UE_LOG(LogS47Happen,Display,TEXT("S47: happening hitchhiker: on the shoulder ahead again"));
    break;
   }
   Finish(FString::Printf(TEXT("At %s a woman stood by the highway with her hand out%s. I did not stop. In the mirror, a moment later, the shoulder was empty: flat ground both sides, no brush, no ditch."),*S47Hap::ClockText(Now.Clock),Now.bDone?TEXT(", and further on there she was again"):TEXT("")),TEXT("You drove past the woman by the road."));
  }
  break;
 case 7: case 8: // out of the truck while she sat in it (StepWatch): the light came down over the player, or she is simply not there
  if(P)ShowProp(*P,false);
  Finish(FString::Printf(TEXT("At %s a woman by the highway thumbed a ride and never said a word. She got in. When I got out of the truck the seat was empty%s."),*S47Hap::ClockText(Now.Clock),Now.Stage==8?TEXT(", and there was a light over me"):TEXT("")),TEXT("You got out of the truck while she sat beside you."));
  break;
 default:EndEvent(false);break;
 }
 static_cast<void>(Dt);
}
void FS47Happenings::UseHitcher()
{
 if(Now.Id!=TEXT("hitchhiker")||Now.Stage>1)return;
 if(M->UI)M->UI->Toast(TEXT("She does not answer."),3);
 Now.bSeen=true;
}
// ---------------------------------------------------------------- stranded_rv
bool FS47Happenings::BeginRv(bool bForced,FString& Why)
{
 auto* F=M->Freeform.Get();
 if(const FSite* Old=SiteOf(TEXT("rv"))){Why=FString::Printf(TEXT("the camper from night %d is still out there"),Old->Night);return false;}
 if(const int32* LastRv=LastDays.Find(TEXT("stranded_rv"));!bForced&&LastRv&&*LastRv>F->Day()-6){Why=TEXT("too soon after the last one");return false;}
 using S47Hap::Bit;
 const double MinM=bForced?0:FMath::Max(250.,600.*NearK);
 FSpot S=Where(TEXT("stranded_rv"),Bit(ES47PlaceTrait::Far),Bit(ES47PlaceTrait::Open)|Bit(ES47PlaceTrait::Wash),Bit(ES47PlaceTrait::Town)|Bit(ES47PlaceTrait::Saro)|Bit(ES47PlaceTrait::People)|Bit(ES47PlaceTrait::Indoors),MinM,0,1.f,Serial);
 if(!S.bSet)S=Where(TEXT("stranded_rv"),0,Bit(ES47PlaceTrait::Open)|Bit(ES47PlaceTrait::Wash),Bit(ES47PlaceTrait::Town)|Bit(ES47PlaceTrait::Saro)|Bit(ES47PlaceTrait::Indoors),MinM,0,1.f,Serial+5);
 if(!S.bSet){Why=TEXT("nowhere far out enough");return false;}
 if(!bForced&&!MayStart(TEXT("stranded_rv"))){Why=TEXT("the rhythm says not now");return false;}
 const double A=FS47NightRhythm::Roll(F->Seed(),F->Day(),0x52565941u)*2*UE_DOUBLE_PI;
 FSite R;R.Kind=TEXT("rv");R.Place=S.Place;R.Title=S.Title;R.Night=F->Day();R.Serial=Serial+1;R.X=S.X+FMath::Cos(A)*35;R.Z=S.Z+FMath::Sin(A)*35;R.Yaw=A;
 R.Until=F->Clock()+2*86400.;
 Sites.Add(R);UsedPlace(S.Place,TEXT("stranded_rv"));
 if(CanHearCb()&&Now.Id.IsEmpty())
 {
  Sites.Last().bHeard=true;
  Cb({FString::Printf(TEXT("Breaker one-nine. Who's camping way out past %s? Every light burning, plain as day from the blacktop. Party I wasn't asked to, I guess."),*Spoken(S.Title))},TEXT("old"),false);
 }
 return true;
}
