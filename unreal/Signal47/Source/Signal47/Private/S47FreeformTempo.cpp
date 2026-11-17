// LOOP-R7B-20261116 (the tempo critic: night 1 is 60% waiting, the 18 real minutes after 01:30 dead, and the waits only at the OPS PC).
// The first night ends out loud (Dale or the OPS line from 02:00, FS47Happenings' night_over beat, S47FirstDay.cpp), and from 02:00 NOW
// has REST UNTIL MORNING as its next step. And the OPS PC's "Wait until <source> is up" from the notebook and from the parked truck,
// with the same wake (WaitUntil's WakeBefore) and the same refusals (a danger, a hunt, something under way). Nothing here is saved.
#include "S47Freeform.h"
#include "S47FieldRadio.h"
#include "S47Flow.h"
#include "S47FreeformCases.h"
#include "S47FreeformDirector.h"
#include "S47Kit.h"
#include "S47Main.h"
#include "S47Observing.h"
#include "S47UI.h"
#include "S47Web.h"
#include "S47World.h"

namespace
{
 // LOOP-R7B fix 17 Nov: the end of the shift day the clock is in (the next 08:00)
 double NextShiftMorning(double Clock){return FMath::FloorToDouble((Clock-8*3600.)/86400.)*86400.+86400.+8*3600.;}
}
bool FS47FreeformSession::FirstNightRestAt(double AtClock,bool bTutorial,bool bLive,bool bStoryNight)
{
 // night 1 is 08:00 on day 1 to 08:00 on day 2 (hours 8 to 32 of the clock); its small hours from 02:00. Not on a Story night (Reyes'
 // night is not over at two).
 const double H=AtClock/3600.;
 return bLive&&!bTutorial&&!bStoryNight&&FMath::IsFinite(H)&&H>=FirstNightRestHour&&H<32.;
}
bool FS47FreeformSession::FirstNightRest() const
{
 if(!FirstNightRestAt(Clock(),InTutorial(),RulesLive(),M&&M->Flow&&M->Flow->StoryNight()))return false;
 // LOOP-R7B fix 17 Nov: never beside a card that is up or one coming up before the morning (NOW does not say both)
 if(CardsUp()>0)return false;
 {double Up=0;if(NextEveningCard(Up)&&FMath::IsFinite(Up)&&Up<NextShiftMorning(WorldClock))return false;}
 // what stops a rest says so itself: not suggested while it would be refused
 if(Director&&!Director->RestBlock().IsEmpty())return false;
 if(M&&M->OneAtATime())return false;
 return true;
}

FString FS47FreeformSession::FieldWaitWhy(bool bLive,bool bTutorial,bool bDriving,bool bEvent,const FString& RestBlock,bool bHunted,bool bTarget)
{
 if(!bLive||bTutorial)return TEXT("Not during the first shift.");
 if(!bTarget)return TEXT("Nothing on tonight's cards to wait for.");
 if(bDriving)return TEXT("Stop the truck first.");
 if(!RestBlock.IsEmpty())return RestBlock;
 if(bHunted)return TEXT("Something is out there with you. Not now.");
 if(bEvent)return TEXT("Not now. Something is going on.");
 return FString();
}
bool FS47FreeformSession::FieldWaitTarget(double& At,FString& Source) const
{
 double Up=0;const FJob* Later=NextEveningCard(Up);
 if(!Later||!FMath::IsFinite(Up)||Up<=WorldClock+60)return false;
 // LOOP-R7B fix 17 Nov: not through their hours (WakeBefore skips tonight once its start has passed), and not past the next 08:00
 if(Up>NextShiftMorning(WorldClock)||TheirHoursNow(WorldClock,AwayOutdoorsNow()))return false; // (DARK-OUT-20261117: theirs where the player waits)
 At=Up;Source=FS47Observing::Runs()[FMath::Clamp(Later->Source,0,FS47Observing::Runs().Num()-1)].Source;
 return true;
}
FString FS47FreeformSession::FieldWaitLabel(bool bTruck) const
{
 double At=0;FString Source;
 if(!FieldWaitTarget(At,Source))return FString();
 return FString::Printf(TEXT("%s until %s is up at %s"),bTruck?TEXT("Wait in the truck"):TEXT("Wait"),*Source,*FS47FreeformCases::Clock(At));
}
FString FS47FreeformSession::FieldWaitBlock() const
{
 double At=0;FString Source;const bool bTarget=FieldWaitTarget(At,Source);
 return FieldWaitWhy(RulesLive(),InTutorial(),M&&M->World&&M->World->bDriving,M&&M->OneAtATime(),Director?Director->RestBlock():FString(),M&&M->FieldRadio&&M->FieldRadio->PresenceHunting(),bTarget);
}
bool FS47FreeformSession::WaitFromField(double At,bool bTruck)
{
 const FString Why=FieldWaitBlock();
 if(!Why.IsEmpty()){Feedback=Why;Changed(Feedback);return false;}
 // at SARO the station's own wait (its standby); anywhere else out on the land, as on a cot: whatever comes close wakes you
 const bool bSaro=M&&M->Web&&M->Web->Area()==TEXT("saro");
 const bool bGood=RestAt(At,bSaro&&!bTruck?ERest::Station:ERest::Field);
 UE_LOG(LogTemp,Display,TEXT("S47: wait from the %s until %.0f: %s"),bTruck?TEXT("truck"):TEXT("notebook"),At,bGood?TEXT("waited"):TEXT("refused"));
 return bGood;
}
void FS47FreeformSession::OpenFieldWait(bool bTruck)
{
 if(!M||!M->UI)return;
 const FString Why=FieldWaitBlock();
 if(!Why.IsEmpty()){M->UI->Toast(Why,4);return;}
 double At=0;FString Source;if(!FieldWaitTarget(At,Source))return;
 TArray<S47Kit::FW> Rows;
 Rows.Add(S47Kit::Paper(WaitConsequences(At)));
 Rows.Add(S47Kit::Button(TEXT("Wait until the stated time"),[this,At,bTruck]{if(M&&M->UI)M->UI->Close(true);WaitFromField(At,bTruck);},true));
 Rows.Add(S47Kit::Button(TEXT("Keep going / do not advance time"),[this]{if(M&&M->UI)M->UI->Close();}));
 M->UI->Open(S47Kit::Shell(M->UI,FieldWaitLabel(bTruck).ToUpper(),S47Kit::Col(Rows),760));
}

bool FS47FreeformSession::TempoSelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s tempo: %s"),B?TEXT("PASS"):TEXT("FAIL"),Why));};
 // 1: from 02:00 of night 1 to the morning, and never on another night, in the first shift or outside the rules
 Check(!FirstNightRestAt(25.99*3600.,false,true)&&FirstNightRestAt(26.*3600.,false,true)&&FirstNightRestAt(31.9*3600.,false,true)&&!FirstNightRestAt(32.*3600.,false,true)
  &&!FirstNightRestAt(50.*3600.,false,true)&&!FirstNightRestAt(27.*3600.,true,true)&&!FirstNightRestAt(27.*3600.,false,false)&&!FirstNightRestAt(27.*3600.,false,true,true),
  TEXT("LOOP-R7B REST UNTIL MORNING on NOW from 02:00 of night 1 only (not 01:59, not night 2, not in the first shift, not on a Story night)"));
 Check(FString(FirstNightRestRow()).StartsWith(TEXT("REST UNTIL MORNING"))&&FString(FirstNightRestRow()).Len()<100,TEXT("LOOP-R7B the night-1 rest row leads with REST UNTIL MORNING"));
 // 3: the notebook's and the truck's wait: refused as OPS's is, and only with something to wait for
 Check(FieldWaitWhy(true,false,false,false,FString(),false,true).IsEmpty()
  &&!FieldWaitWhy(true,false,false,false,TEXT("Something is moving along the service yard fence."),false,true).IsEmpty()
  &&!FieldWaitWhy(true,false,false,false,FString(),true,true).IsEmpty()&&!FieldWaitWhy(true,false,false,true,FString(),false,true).IsEmpty()
  &&!FieldWaitWhy(true,false,true,false,FString(),false,true).IsEmpty()&&!FieldWaitWhy(true,false,false,false,FString(),false,false).IsEmpty()
  &&!FieldWaitWhy(true,true,false,false,FString(),false,true).IsEmpty(),
  TEXT("LOOP-R7B wait from the notebook or the truck: not in a danger, a hunt or an event, not driving, not without a card ahead, not in the first shift"));
 Check(FieldWaitWhy(true,false,false,false,TEXT("Not with that light still over the road."),false,true)==TEXT("Not with that light still over the road."),TEXT("LOOP-R7B the refusal says the rest block's own words"));
 {
  // a session with an evening card ahead (day 2, 08:00, the evening gate as a real game has it): the wait's target is the card's own
  // hour, the same as OPS's button; at 02:30 the next evening's card is past the morning and is not waited for (LOOP-R7B fix 17 Nov)
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();S.TestEveningGate();S.Tutorial=0;S.TestAdvance(86400.);
  double Up=0;const FJob* Later=S.NextEveningCard(Up);double At=0;FString Source;const bool bT=S.FieldWaitTarget(At,Source);
  Check(Later&&Up>S.Clock()+60&&!S.TheirHoursNow(S.Clock())&&bT&&At==Up&&!Source.IsEmpty()&&S.FieldWaitLabel(true).StartsWith(TEXT("Wait in the truck until ")),TEXT("LOOP-R7B the field wait waits for the same card hour as OPS's \"Wait until <source> is up\""));
  S.WorldClock=86400.+26.5*3600.; // 02:30 of day 2's shift
  double Late=0;const bool bLate=S.FieldWaitTarget(Late,Source);
  Check(bLate?Late<=NextShiftMorning(S.WorldClock)&&!S.TheirHoursNow(S.WorldClock):S.FieldWaitLabel(false).IsEmpty(),TEXT("LOOP-R7B fix: no field wait past the next 08:00 or through their hours"));
  S.Stop();
 }
 return OK;
}
