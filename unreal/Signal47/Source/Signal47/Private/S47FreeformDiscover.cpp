#include "S47Freeform.h"
#include "S47Dossier.h"
#include "S47EventPlaces.h"
#include "S47FieldRadio.h"
#include "S47FieldSamples.h"
#include "S47FieldSources.h"
#include "S47FreeformWorld.h"
#include "S47Handling.h"
#include "S47Happenings.h"
#include "S47Holdings.h"
#include "S47Keys.h"
#include "S47Main.h"
#include "S47Omen.h"
#include "S47SaroSave.h"
#include "S47Taken.h"
#include "S47Thoughts.h"
#include "S47UI.h"
#include "S47World.h"

// DISCOVER-20261114 (S47Freeform.h): a reader followed a new player through an ordinary Freeform game and found that the sample kit,
// the pay for a cause put right, the cigarette, the plaster, the pause and the Geiger counter could not be found. Here is the
// session's part: each says itself once, in the player's own words or OPS's, never what anything is. The notebook's controls page
// (SS47Notebook.cpp), the ashtray (S47Handling.cpp) and the kit page (S47Holdings.cpp) have the rest.

bool FS47FreeformSession::JarsToFill() const
{
 if(Samples.Free()<=0)return false;
 if(!Field||!Field->StockLive())return true;
 return Field->InventoryCount(TEXT("jar"))>0||Field->InventoryCount(TEXT("bags"))>0;
}
FString FS47FreeformSession::JarsThought(const FString& KeyLabel)
{
 return KeyLabel.IsEmpty()?FString(TEXT("The kit has empty jars.")):FString::Printf(TEXT("The kit has empty jars. [%s]"),*KeyLabel);
}
void FS47FreeformSession::StepDiscover(double Dt)
{
 if(!M||!SourcesLive()||Discovered(TEXT("jars"))||!FMath::IsFinite(Dt)||Dt<=0)return;
 DiscoverIn-=Dt;
 if(DiscoverIn>0)return;
 DiscoverIn=1; // once a second is enough to notice where one stands
 if(Held()||(M->World&&M->World->bDriving)||S47SaroSave::InStation(M))return;
 // (the reader) not while anything dangerous is going on: the pause's own calm (FS47Stress::PauseEase): no happening on the ground
 // or danger met that lasts, not taken, nothing dangerous near, no presence. It waits until it is quiet.
 const bool bEvent=Happenings&&(!Happenings->Ground().IsEmpty()||!Happenings->RestBlock().IsEmpty());
 const bool bTaken=Taken&&Taken->Busy();
 const double Danger=M->Omen.IsValid()?M->Omen->Level():0.0;
 const double Presence=M->FieldRadio?M->FieldRadio->PresenceLevel():0.0;
 if(bEvent||bTaken||Danger>0.02||Presence>0)return;
 FVector2D At;
 if(!EventPlaces||!EventPlaces->PlayerRoad(At))return;
 const FString Near=FieldSources.Near(NightOf(WorldClock),At.X,At.Y,JarsReach);
 if(Near.IsEmpty()||!JarsToFill())return;
 // (the thought waits for its cooldown and an empty screen: until it is said, it is not counted as said)
 if(!S47Thoughts::ThinkLine(M,JarsThought(S47Keys::Label(TEXT("sample"))),TEXT("discover: jars")))return;
 DiscoveredSaid.Add(TEXT("jars"));
 UE_LOG(LogTemp,Display,TEXT("S47: discover: the kit's empty jars said once, %s within %.0f m"),*Near,JarsReach);
 Changed();
}

FString FS47FreeformSession::SettledLine(FS47FieldSources::ECause Cause,int32 Code)
{
 const FString What=Cause==FS47FieldSources::ECause::Equipment?FString(TEXT("OPS logged it: a loose lead at the rack, put right."))
  :FString(TEXT("OPS logged it: the clicking box out in the brush, unclipped."));
 if(Code>0)return What+FString::Printf(TEXT(" Field allowance: $%d."),Code);
 if(Code==-1)return What+TEXT(" ")+PaidBeforeLine(TEXT("cause put right"));
 return What+TEXT(" This week's field allowance is used up.");
}

FString FS47FreeformSession::GeigerPartsLine()
{
 return TEXT("OPS: A Geiger-Muller tube is on the stores list now. A counter goes together at the CALIBRATION / REPAIR bench: the tube, a housing and a lead off a used recorder (Earl's back room), and a dry cell.");
}
FString FS47FreeformSession::GeigerPartsDale()
{
 return TEXT("Saw your field record come in. Stores has a Geiger tube for you now. Put it in the housing off one of Earl's old recorders, with a lead and a dry cell, and you've got a counter.");
}
void FS47FreeformSession::NoteGeigerOpen(const FString& Id)
{
 // the first field record that opens the tube on OPS's list (KitWaits), while there is no tube and no counter yet
 if(!SourcesLive()||Discovered(TEXT("geiger"))||!FieldRecordKey(Id)||HasKit(TEXT("geiger_tube"))||!KitWaits(TEXT("geiger_tube")).IsEmpty())return;
 if(Happenings&&Happenings->GeigerBuilt())return;
 if(!M)return; // (a fixture: nothing to say it on)
 DiscoveredSaid.Add(TEXT("geiger"));
 const bool bDale=M->FieldRadio&&M->FieldRadio->HearsDale()&&M->FieldRadio->Message(TEXT("DALE: ")+GeigerPartsDale());
 if(M->UI)M->UI->Toast(GeigerPartsLine(),bDale?6:9);
 UE_LOG(LogTemp,Display,TEXT("S47: discover: the Geiger tube opened by %s, its parts said once%s"),*Id,bDale?TEXT(" (and by Dale)"):TEXT(""));
 Changed();
}

FString FS47FreeformSession::PauseThought()
{
 return TEXT("Breathing slows. The yard is only the yard.");
}
bool FS47FreeformSession::PauseEased()
{
 if(!M||!RulesLive())return false;
 const int32 Night=NightOf(WorldClock);
 if(PauseEasedNight>=Night)return false;
 // (when the thought cannot come now, a later pause tonight may still say it)
 if(!S47Thoughts::ThinkLine(M,PauseThought(),TEXT("discover: pause")))return false;
 PauseEasedNight=Night;
 Changed();
 return true;
}

TArray<FString> FS47FreeformSession::DiscoverWords()
{
 using ECause=FS47FieldSources::ECause;
 TArray<FString> Out={JarsThought(TEXT("O")),JarsThought(FString()),GeigerPartsLine(),GeigerPartsDale(),PauseThought(),
  S47Samples::KeyHelp(),FString(FS47Handling::NoPackLabel()),S47Holdings::NoPlasterLine()};
 for(const ECause C:{ECause::Equipment,ECause::Transmitter})for(const int32 Code:{SettledPay,-1,-2})Out.Add(SettledLine(C,Code));
 return Out;
}

bool FS47FreeformSession::DiscoverSelfTest(TArray<FString>& Lines)
{
 using ECause=FS47FieldSources::ECause;
 bool bOk=true;
 const auto Check=[&bOk,&Lines](bool bGood,const TCHAR* Name){bOk&=bGood;Lines.Add(FString(bGood?TEXT("PASS "):TEXT("FAIL "))+TEXT("DISCOVER: ")+Name);};
 { // the words: Freeform's checks; the thoughts are one breath each
  const FString Why=S47Dossier::LintWords(DiscoverWords());
  Check(Why.IsEmpty(),TEXT("every new line passes Freeform's word checks (the jars, the pay, the counter's parts, the pause, the ashtray, the plaster)"));
  if(!Why.IsEmpty())Lines.Add(TEXT("     ")+Why);
  Check(JarsThought(TEXT("O"))==TEXT("The kit has empty jars. [O]")&&JarsThought(TEXT("O")).Len()<=S47Thoughts::MaxLen&&PauseThought().Len()<=S47Thoughts::MaxLen,
   TEXT("the jars' thought carries the kit's key; both thoughts fit one breath"));
  Check(SettledLine(ECause::Equipment,SettledPay).EndsWith(TEXT("Field allowance: $6."))&&SettledPay==6&&SettledLine(ECause::Transmitter,-2).EndsWith(TEXT("used up.")),
   TEXT("OPS's line for a cause put right says what it paid, or that the week's allowance is used up"));
 }
 { // a new game has said nothing and saves no keys; what was said survives a Continue; an unknown key is dropped
  FS47FreeformSession S(nullptr);S.Begin(nullptr);
  const S47J::FObj Was=S.Save();
  Check(S.DiscoveredSaid.IsEmpty()&&S.PauseEasedNight==0&&!Was->HasField(TEXT("discovered"))&&!Was->HasField(TEXT("pauseEased")),TEXT("a new game has said nothing, and its save has neither key"));
  S.DiscoveredSaid.Add(TEXT("jars"));S.DiscoveredSaid.Add(TEXT("geiger"));S.PauseEasedNight=3;
  const S47J::FObj Saved=S47J::Read(S47J::Write(S.Save()));
  S47J::Set(Saved,TEXT("discovered"),TArray<FString>{TEXT("jars"),TEXT("geiger"),TEXT("nonsense")});
  FS47FreeformSession Back(nullptr);Back.Begin(Saved);
  Check(Back.Discovered(TEXT("jars"))&&Back.Discovered(TEXT("geiger"))&&!Back.Discovered(TEXT("nonsense"))&&Back.PauseEasedNight==3,TEXT("what was said once survives a Continue (\"discovered\", \"pauseEased\")"));
  S.Stop();Back.Stop();
 }
 { // a cause put right pays once a source, $6, as the kind "settled"
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();
  S.WorldClock=2*86400.+23*3600.;S.DayNumber=3;
  const int32 Night=NightOf(S.WorldClock);
  const FString Lead=S.FieldSources.Ensure(Night,FS47FieldSources::PulseKind,TEXT("saro"),0,0,S.WorldClock);S.FieldSources.SetCause(Lead,ECause::Equipment);
  const FString Rig=S.FieldSources.Ensure(Night-1,FS47FieldSources::PulseKind,TEXT("windmill"),300,200,S.WorldClock);S.FieldSources.SetCause(Rig,ECause::Transmitter);
  const int32 Cash0=S.Budget();
  const bool bLead=S.SettlePulse(ECause::Equipment,TEXT("(self-test)"));
  const FString Said=S.TakeSettledLine();
  const bool bPaid=S.Budget()==Cash0+SettledPay&&S.FieldPaidFor(Lead,TEXT("settled"))&&Said==SettledLine(ECause::Equipment,SettledPay)&&S.TakeSettledLine().IsEmpty();
  const bool bAgain=!S.SettlePulse(ECause::Equipment,TEXT("(self-test)"))&&S.Budget()==Cash0+SettledPay;
  const bool bRig=S.SettlePulse(ECause::Transmitter,TEXT("(self-test)"),TEXT("windmill"))&&S.Budget()==Cash0+2*SettledPay&&S.FieldPaidFor(Rig,TEXT("settled"));
  Check(bLead&&bPaid&&bAgain&&bRig,TEXT("seating the lead and unclipping the rig each pay $6 once a source, and OPS's line goes to the finder's toast"));
  S.Stop();
 }
 { // the Geiger tube: said with the first field record that opens it, not before, not once the tube is had
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();
  const bool bBefore=!S.KitWaits(TEXT("geiger_tube")).IsEmpty();
  S.RecordEvidence(TEXT("place_windmill"),TEXT("(self-test)"));
  const bool bOpen=S.KitWaits(TEXT("geiger_tube")).IsEmpty()&&!S.Discovered(TEXT("geiger")); // (no game here to say it on: not counted as said)
  S.Kit.Add(TEXT("geiger_tube"));S.NoteGeigerOpen(TEXT("place_windmill"));
  Check(bBefore&&bOpen&&!S.Discovered(TEXT("geiger")),TEXT("the tube waits for a field record; a fixture with no game says nothing and counts nothing as said"));
  Check(S.JarsToFill(),TEXT("a new kit has empty jars to fill"));
  S.Stop();
 }
 return bOk;
}
