#include "S47HappeningsInternal.h"

// ---------------------------------------------------------------- humor
bool FS47Happenings::BeginHumor(const FString& Variant,bool bForced,FString& Why)
{
 auto* F=M->Freeform.Get();
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 if(!bForced&&!S47HumorLate::Allowed(Night)){Why=TEXT("not in weeks two to four");return false;} // HUMOR-LATE-20261203
 if(!bForced&&Night-HumorNight<7){Why=TEXT("once a week at most");return false;}
 if(!bForced&&F->Director&&F->Director->DangerTonight()>0){Why=TEXT("not on a night with a danger");return false;}
 if(!bForced&&MetTotal<=0&&F->TimesTaken()<=0){Why=TEXT("nothing real has come yet");return false;}
 // The small man at the pump comes last, once two of the others have been seen.
 int32 Others=0;for(const FString& H:HumorSeen)Others+=H!=TEXT("pump")?1:0;
 const bool bPumpYet=bForced||Others>=2;
 // Where: the diner's lot, the motel's pool, the pump in Caliche, or ahead on the highway.
 FString Kind=Variant;
 double Px=0,Pz=0;const bool bPlayer=PlayerRoad(Px,Pz);
 // The place of that name in the catalogue and how far the player is from it (a very long way: none).
 const auto Near=[&](const TCHAR* Region,const TCHAR* IdPart,double Within,FSpot& Out)
 {
  if(!F->EventPlaces||!bPlayer)return false;
  for(const FS47EventPlace& E:F->EventPlaces->All())
  {
   if(!(E.Region==Region||(IdPart&&E.Id.Contains(IdPart))))continue;
   if(FVector2D::Distance(FVector2D(E.X,E.Z),FVector2D(Px,Pz))>Within&&Within>0)continue;
   Out.Place=E.Id;Out.Title=E.Title;Out.X=E.X;Out.Z=E.Z;Out.bSet=true;return true;
  }
  return false;
 };
 FSpot S;double Hx=0,Hz=0,TruckSpeed=0;const bool bRoad=OnHighway(Hx,Hz,TruckSpeed);
 const double Reach=bForced?0:120;
 if(Kind.IsEmpty())
 {
  if(bRoad&&FMath::Abs(TruckSpeed)>8)Kind=TEXT("crossing");
  else
  {
   // On foot outside, at whichever of the three is nearest: the diner and the pump are sixty metres apart.
   if(!Outdoors()||Driving()){Why=TEXT("not outside on foot");return false;}
   const TCHAR* const Kinds[]={TEXT("car"),TEXT("singer"),TEXT("pump")};
   const TCHAR* const Regions[]={TEXT("diner"),TEXT("motel"),TEXT("__none")};
   const TCHAR* const IdParts[]={TEXT("diner"),TEXT("motel"),TEXT("gas")};
   double Best=1e9;
   for(int32 I=0;I<3;++I)
   {
    if(I==2&&!bPumpYet)continue;
    if(!bForced&&S47M1::Reach()&&!HumorHourFits(Kinds[I],HourOfNight(F->Clock())))continue; // M1-REACH: the evening is the singer's and the car's
    FSpot Try;if(!Near(Regions[I],IdParts[I],Reach,Try))continue;
    const double Gap=FVector2D::Distance(FVector2D(Try.X,Try.Z),FVector2D(Px,Pz));
    if(Gap<Best){Best=Gap;S=Try;Kind=Kinds[I];}
   }
   if(Kind.IsEmpty()){Why=TEXT("not at the diner, the motel, the pump or on the highway");return false;}
  }
 }
 else if(Kind==TEXT("crossing")){if(!bRoad){Why=TEXT("not on the highway");return false;}}
 else
 {
  // F10 names the kind and stands the player where it is wanted: the place, when the catalogue has it, is only for its name.
  const bool bThere=Kind==TEXT("car")?Near(TEXT("diner"),TEXT("diner"),Reach,S):Kind==TEXT("singer")?Near(TEXT("motel"),TEXT("motel"),Reach,S):Kind==TEXT("pump")?Near(TEXT("__none"),TEXT("gas"),Reach,S):false;
  if(Kind!=TEXT("car")&&Kind!=TEXT("singer")&&Kind!=TEXT("pump")){Why=TEXT("car, singer, crossing or pump");return false;}
  if(!bThere&&!bForced){Why=FString::Printf(TEXT("not near the place for %s"),*Kind);return false;}
 }
 // M1-REACH-20261121 (audit gap 6): its hour by kind, and never in the evening of a night that has its danger coming (humour holds a danger back).
 if(!bForced&&S47M1::Reach())
 {
  const double Hn=HourOfNight(F->Clock());
  if(!HumorHourFits(Kind,Hn)){Why=TEXT("not at this hour for it");return false;}
  if(Hn<29.&&(DangerAt>0||(F->Director&&F->Director->DangerTonight()>0))){Why=TEXT("the night has its danger coming");return false;}
 }
 const TCHAR* PropKind=Kind==TEXT("car")?TEXT("car"):Kind==TEXT("singer")?TEXT("singer"):Kind==TEXT("crossing")?TEXT("hairy"):TEXT("zet");
 if(!Prop(PropKind)){Why=FString::Printf(TEXT("the model for %s is missing, so it skips itself"),*Kind);UE_LOG(LogS47Happen,Display,TEXT("S47: happening humor %s skipped: no model"),*Kind);return false;}
 if(!bForced&&!MayStart(TEXT("humor"))){Why=TEXT("the rhythm says not now");return false;}
 Now=FActive();Now.Id=TEXT("humor");Now.Variant=Kind;Now.bForced=bForced;Now.Place=S.Place;Now.Title=S.Title;Now.Serial=Serial+1;Now.Clock=F->Clock();
 if(Kind==TEXT("crossing"))
 {
  const FS47DriveController* D=M->World->CabDrive();
  const FVector Fwd(-FMath::Sin(D->Heading),0,-FMath::Cos(D->Heading));
  const double Dir=Fwd.Z<0?-1.:1.;
  Now.X=Hx;Now.Z=Hz+Dir*75;Now.Len=9;Now.Yaw=Dir;
 }
 else
 {
  // Out in front of the place, where it can be seen from the lot.
  const double A=FS47NightRhythm::Roll(F->Seed(),Night,0x48554d41u)*2*UE_DOUBLE_PI;
  Now.X=S.X+FMath::Cos(A)*(Kind==TEXT("pump")?3.:8.);Now.Z=S.Z+FMath::Sin(A)*(Kind==TEXT("pump")?3.:8.);Now.Yaw=A;
  Now.Len=20*60; // of the night's clock (StepHumor), not of the player's seconds
  if(bForced&&bPlayer&&M->Player){Now.X=Px-FMath::Sin(M->Player->Yaw)*(Kind==TEXT("car")?9.:5.);Now.Z=Pz-FMath::Cos(M->Player->Yaw)*(Kind==TEXT("car")?9.:5.);}
 }
 HumorNight=Night;
 if(!bForced&&!HumorSeen.Contains(Kind))HumorSeen.Add(Kind);
 UsedPlace(S.Place,TEXT("humor"));
 // Nothing is said: the car idles where it stands, the singer is heard from the lot (SiteSounds), the small man stands in the
 // station's lights.
 if(Kind==TEXT("car")){FVector At;if(M->Audio&&WorldOf(Now.X,Now.Z,At)){FS47Sound O;O.Gain=.18f;O.At=At;O.bLoop=true;M->Audio->LoopSfx(TEXT("hapEngine"),TEXT("engineIdle"),O);}}
 return true;
}
void FS47Happenings::StepHumor(double Dt)
{
 static_cast<void>(Dt);
 auto* F=M->Freeform.Get();
 FVector At;const bool bHere=WorldOf(Now.X,Now.Z,At);
 const TCHAR* Kind=Now.Variant==TEXT("car")?TEXT("car"):Now.Variant==TEXT("singer")?TEXT("singer"):Now.Variant==TEXT("crossing")?TEXT("hairy"):TEXT("zet");
 FProp* P=Prop(Kind);
 if(Now.Variant==TEXT("crossing"))
 {
  // From the right-hand side to the left in the lights, a stop in the middle to look, and on into the dark.
  const double Side=-Now.Yaw; // the right-hand shoulder, as for the woman
  const double T=Now.Age<2.2?Now.Age/2.2*.5:Now.Age<3.6?.5:FMath::Min(1.,.5+(Now.Age-3.6)/2.2*.5);
  FVector Stride;WorldOf(FMath::Lerp(Side*9.,-Side*9.,T),Now.Z,Stride);
  const double Facing=Now.Age>=2.2&&Now.Age<3.6?(Now.Yaw<0?0.:UE_DOUBLE_PI):(Side>0?-UE_DOUBLE_PI/2:UE_DOUBLE_PI/2);
  if(P){PoseProp(*P,Stride,Facing);ShowProp(*P,bHere&&Now.Age<6.2);}
  if(Now.Stage==0&&Now.Age>6.4)
  {
   Now.Stage=1;
   F->RecordEvidence(FString::Printf(TEXT("humor_crossing_d%d"),F->Day()),FString::Printf(TEXT("At %s something tall and hairy crossed the highway in the headlights, stopped in the middle to look at the truck, and went on, a little faster."),*S47Hap::ClockText(Now.Clock)));
   Deed(TEXT("You slowed for something crossing the road."),false);
  }
  if(Now.Age>=Now.Len)EndEvent(true);
  return;
 }
 if(P)
 {
  double Facing=Now.Yaw;
  if(Now.Variant!=TEXT("car")&&bHere){const FVector To=M->Player->Pos-At;Facing=FMath::Atan2(To.X,To.Z);}
  PoseProp(*P,At,Facing);ShowProp(*P,bHere);
 }
 const double Away=bHere?FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z)):1e9;
 if(Now.Stage==0&&Away<12&&bHere)Now.Stage=1;
 // Gone once the player has had their look and gone off, or twenty minutes of the night on; never in front of them.
 const bool bOver=F->Clock()-Now.Clock>Now.Len;
 if((Now.Stage>=1&&Away>130)||(bOver&&(Away>130||!Seen(At,160,40))))EndEvent(Now.Stage>=2);
}
void FS47Happenings::UseHumor()
{
 if(Now.Id!=TEXT("humor")||!M->UI)return;
 auto* F=M->Freeform.Get();
 const bool bFirst=Now.Stage<2;Now.Stage=2;
 TArray<S47Kit::FW> PanelRows;FString Title;
 if(Now.Variant==TEXT("car"))
 {
  Title=TEXT("PINK CONVERTIBLE");
  PanelRows.Add(S47Kit::Text(TEXT("Top down, engine running, the radio on low to something with a lot of horns. On the seat, a diner napkin with BACK IN FIVE, DON'T TOUCH THE RADIO on it in lipstick. The keys hang from a ring shaped like a guitar. Fuzzy dice.")));
  if(bFirst)F->RecordEvidence(FString::Printf(TEXT("humor_car_d%d"),F->Day()),FString::Printf(TEXT("At %s a pink convertible sat outside the diner, top down, engine running, a note on the seat in lipstick: back in five."),*S47Hap::ClockText(F->Clock())));
  Deed(TEXT("You looked into the pink car at the diner."),false);
 }
 else if(Now.Variant==TEXT("singer"))
 {
  Title=TEXT("BY THE POOL");
  PanelRows.Add(S47Kit::Text(TEXT("A big man in a white suit with a high collar and dark glasses, at night, by a pool with no water in it. He sings to the deep end, slowly, and waves when he sees you. He says the pool sounds better empty. He thanks you for listening and presses five dollars on you before you can say no.")));
  if(bFirst){F->Earn(5);F->RecordEvidence(FString::Printf(TEXT("humor_singer_d%d"),F->Day()),FString::Printf(TEXT("At %s a man in a white suit and dark glasses sang to the empty motel pool, waved, and gave me five dollars for listening."),*S47Hap::ClockText(F->Clock())));}
  Deed(TEXT("You listened to the man singing at the empty pool."),false);
 }
 else if(Now.Variant==TEXT("pump"))
 {
  Title=TEXT("AT THE PUMP");
  PanelRows.Add(S47Kit::Text(TEXT("He is very polite. He would like to buy some water, please, if you have any. He holds out a ten-dollar bill so new it squeaks.")));
  const TWeakPtr<uint8> Guard=Life;
  const auto Done=[this,Guard](bool bSold)
  {
   if(!Guard.IsValid()||!M||!M->Freeform||!M->UI)return;
   auto* S=M->Freeform.Get();
   if(bSold&&S->Consume(TEXT("water")))S->Earn(10);else bSold=false;
   M->UI->Close(true);
   M->UI->Toast(bSold?TEXT("He thanks you, tips his hat, and walks off behind the station with the can."):TEXT("He tips his hat anyway and walks off behind the station."),6);
   S->RecordEvidence(FString::Printf(TEXT("humor_pump_d%d"),S->Day()),FString::Printf(TEXT("At %s a small gray man in a short-sleeved shirt and a hat wanted to buy water at the pump%s. He walked off behind the station."),*S47Hap::ClockText(S->Clock()),bSold?TEXT(", and paid ten dollars for a can"):TEXT("")));
   Deed(bSold?TEXT("You sold the small man at the pump a can of water."):TEXT("You told the small man at the pump you had no water."),false);
   if(Now.Id==TEXT("humor"))EndEvent(true);
  };
  PanelRows.Add(S47Kit::Button(TEXT("Sell him a can of water ($10)"),[Done]{Done(true);},true,TAttribute<bool>::CreateLambda([this,Guard]{return Guard.IsValid()&&M&&M->Freeform&&M->Freeform->InventoryCount(TEXT("water"))>0;})));
  PanelRows.Add(S47Kit::Button(TEXT("Tell him you have none"),[Done]{Done(false);}));
 }
 if(PanelRows.IsEmpty())return;
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening humor %s looked at"),*Now.Variant);
 M->UI->Open(S47Kit::Shell(M->UI,Title,S47Kit::Col(PanelRows),720));
 M->RequestAutosave();
}
// ---------------------------------------------------------------- figure_near: on foot, something that comes nearer
// Tom's critics, 8 November: M1 had no danger for a player on foot. Out in the dark in their hours, from the second week: a figure
// on the open ground, dead still. Seen (in the lamp, the day or against the sky), it is not there; the next time it stands nearer,
// off to one side, then close behind. Then a light comes down over where it stood, and whoever is still out there under it is taken
// (S47Taken, as under the light over the truck). The truck, a roof, or a hard run away is the way out, and it is kept as such.
// Stages: 0 far, 1 gone, 2 nearer, 3 gone, 4 close, 5 the light coming, 6 the light down, 7 it went up, 8 taken, 9 got away.
bool FS47Happenings::BeginFigure(const FString& Variant,bool bForced,FString& Why)
{
 auto* F=M->Freeform.Get();
 if(!bForced&&(Driving()||!Outdoors())){Why=TEXT("not out on foot");return false;}
 if(!S47Hap::Exists(S47RoadGlimpse::ShadePath())){Why=TEXT("no figure for it in this build");return false;}
 if(!bForced&&!MayStart(TEXT("figure_near"))){Why=TEXT("the rhythm says not now");return false;}
 // Tom's Nordic or Cosmic some nights, when this build has them; the shade otherwise (S47RoadGlimpse::FigureFor, the seed's).
 // F10's Variant: one of them, or shade (F10-NORDIC-COSMIC-20261109).
 // CRYPTID-QUIET-20261203 (s47.cryptid.Quiet, TOTAL-PAKKE 8 item 5): out in the county it is the Shadow Man's body (the shade, black;
 // never the humor's brown one), unless F10 asks for one by name.
 const FString Body=S47Cryptid::NearIsShade(Variant)?FString():S47RoadGlimpse::FigureFor(F->Seed(),FS47FreeformSession::NightOf(F->Clock()),0x46494731u,[](const TCHAR* Path){return S47Hap::Exists(Path);},Variant);
 if(!Prop(S47Hap::ShadeKind(Body))||!Prop(TEXT("lander"))){Why=TEXT("nothing to draw it with");return false;}
 const FS47Cam Cam=FS47Cam::Of(M->Player);
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 const FVector Fwd=FVector(Cam.Forward.X,0,Cam.Forward.Z).GetSafeNormal(),Side(-Fwd.Z,0,Fwd.X);
 // Off to one side of where the player looks, a long way out; nearer in the last weeks.
 const double Far=bForced?60:FMath::Clamp(170.*NearK,95.,170.);
 const double Off=(FS47NightRhythm::Roll(F->Seed(),F->Day(),0x46494731u)<.5f?-1.:1.)*.6;
 FVector At=Feet+(Fwd*FMath::Cos(Off)+Side*FMath::Sin(Off))*Far;double X=0,Z=0;
 if(!RoadOfWorld(At,X,Z)||!WorldOf(X,Z,At)){Why=TEXT("no ground there");return false;}
 Now=FActive();Now.Id=TEXT("figure_near");Now.Variant=Body;Now.bDanger=true;Now.bForced=bForced;Now.Serial=Serial+1;Now.Clock=F->Clock();
 Now.At=At;Now.X=X;Now.Z=Z;Now.Dir=Feet;Now.Len=300;Now.Yaw=0;
 Now.Title=TEXT("the open ground");
 if(F->EventPlaces)if(const FS47EventPlace* P=F->EventPlaces->Nearest(500)){Now.Place=P->Id;Now.Title=FString::Printf(TEXT("the open ground near %s"),*P->Title);}
 FigureSeen.Reset();FigureSeenFor=0;FigureStageSeen=-1;
 // Before anything shows: the crickets stop.
 S47HapOmen::Forewarn(M,TEXT("happen:figure_near"),Eye(),&Now.At,0,.6,45);
 UsedPlace(Now.Place,TEXT("figure_near"));
 {FS47EventCtx Follow;S47EventScript::Play(M,TEXT("figure_near"),Follow);} // N1110-5: the hum and the thought are its script's
 return true;
}
void FS47Happenings::StepFigure(double Dt)
{
 auto* F=M->Freeform.Get();
 US47Audio* A=M->Audio.Get();
 const FString Shade=S47Hap::ShadeKind(Now.Variant);
 FProp* P=Prop(Shade);FProp* Light=Prop(TEXT("lander"));
 const FS47Cam Cam=FS47Cam::Of(M->Player);
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 const FVector Fwd=FVector(Cam.Forward.X,0,Cam.Forward.Z).GetSafeNormal(),Side(-Fwd.Z,0,Fwd.X);
 const bool bOut=!Driving()&&Outdoors();
 const double Away=AwayFrom(Now.At);
 // Kept only when the player met it: what was seen, in order, or the steps when nothing was; then how it ended.
 const auto Record=[&](const FString& End)
 {
  if(!Now.bMet&&FigureSeen.IsEmpty())return;
  // N1110-5: kept by its script (figure_near_end), with the sentences built here; the old line only if the script cannot play
  const FString Said=FigureSeen.IsEmpty()?FString(TEXT("I saw nothing. There were steps in the gravel, and then one close behind me.")):FString::Join(FigureSeen,TEXT(" "));
  const FString Ending=End.IsEmpty()?FString():TEXT(" ")+End;
  FS47EventCtx Kept;Kept.Words.Add(TEXT("clock"),S47Hap::ClockText(Now.Clock));Kept.Words.Add(TEXT("place"),Now.Title);Kept.Words.Add(TEXT("seen"),Said);Kept.Words.Add(TEXT("end"),Ending);
  if(!S47EventScript::Play(M,TEXT("figure_near_end"),Kept))
   F->RecordEvidence(FString::Printf(TEXT("figure_near_d%d"),F->Day()),FString::Printf(TEXT("At %s, out on %s: %s%s"),*S47Hap::ClockText(Now.Clock),*Now.Title,*Said,*Ending));
 };
 const auto Over=[&](bool bGot,const FString& End)
 {
  // PHOTO-SNEAK-20261130 (4, s47.photo.SecondLook): seen, and gone without taking anyone, it stands once more a little later, off to
  // another side (StepFigureBack), once a night, while the player is still out on foot.
  if(FS47Glimpses::SecondLook()&&Now.Stage!=8&&Now.Stage!=10&&!FigureSeen.IsEmpty()&&bOut)
  {
   const int32 BackNight=FS47FreeformSession::NightOf(F->Clock());
   if(FS47Glimpses::SecondLookFree(BackNight))
   {
    FS47Glimpses::SpendSecondLook(BackNight); // (one second look a night, shared with the glimpse and the small ones)
    FigureBackNight=BackNight;FigureBackClock=F->Clock();
    FigureBackAt=Paced+FS47Glimpses::SecondLookFrom+double(FS47NightRhythm::Roll(F->Seed(),F->Day(),0x46494734u))*(FS47Glimpses::SecondLookTo-FS47Glimpses::SecondLookFrom);
    FigureBackFrom=FVector(Now.At.X-Feet.X,0,Now.At.Z-Feet.Z).GetSafeNormal();
    FigureBackBody=Now.Variant;FigureBackTitle=Now.Title;FigureBackPlace=Now.Place;
    UE_LOG(LogS47Happen,Display,TEXT("S47: happening figure_near: a second look due in %.0f s of the night's pace"),FigureBackAt-Paced);
   }
  }
  if(P)ShowProp(*P,false);if(Light)ShowProp(*Light,false);
  if(M->Night&&M->Night->Flashlight)M->Night->Flashlight->Flicker(0,TEXT("figure"));
  Record(End);
  if(bGot)Deed(TEXT("You got away from something out in the dark."));
  UE_LOG(LogS47Happen,Display,TEXT("S47: happening figure_near: %s, %.0f m from where it stood"),bGot?TEXT("got away"):TEXT("over"),Away);
  EndEvent(true);
 };
 // PHOTO-SNEAK-20261130 (4): the second look (BeginFigureBack). It stands once, off to another side; seen for its while, lit, come
 // at, or left there long enough, it is gone for good: no steps, no light, no taking, and no record of its own.
 if(Now.Stage==10)
 {
  constexpr double BackStandS=40;
  const bool bBackLampOn=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn;
  if(P){const FVector To=Feet-Now.At;PoseProp(*P,Now.At,FMath::Atan2(To.X,To.Z));ShowProp(*P,bOut);}
  const bool bBackLamp=bOut&&bBackLampOn&&Seen(Now.At+FVector(0,1,0),400,7);
  const bool bBackSeen=bOut&&SeenLit(Now.At+FVector(0,1.6,0),340,30,LitGround|LitSky,*Shade);
  FigureSeenFor=bBackSeen||bBackLamp?FigureSeenFor+Dt:FMath::Max(0.,FigureSeenFor-Dt*.5);
  if(bBackSeen&&FigureStageSeen!=10)
  {
   FigureStageSeen=10;
   Noticed(TEXT("figure_near"),Away,TEXT("sight"));
   UE_LOG(LogS47Happen,Display,TEXT("S47: happening figure_near: the second look seen, %.0f m off to the %s"),Away,*DirectionFrom(Feet,Now.At));
  }
  const double BackLook=S47Sneak::FigureLookFor(M->Player?M->Player->Sneak():0.,bBackLampOn,S47Sneak::StareOn());
  if(!bOut||FigureSeenFor>BackLook||(bBackLamp&&FigureSeenFor>.2)||Now.Age-Now.Yaw>BackStandS||Away<14)
  {
   if(P)ShowProp(*P,false);
   if(M->Night&&M->Night->Flashlight)M->Night->Flashlight->Flicker(0,TEXT("figure"));
   UE_LOG(LogS47Happen,Display,TEXT("S47: happening figure_near: the second look over (%s), %.0f m from the player"),
    !bOut?TEXT("the player off foot"):FigureSeenFor>BackLook||bBackLamp?TEXT("looked at"):Away<14?TEXT("come at"):TEXT("its while up"),Away);
   EndEvent(FigureStageSeen==10);
  }
  return;
 }
 // Out of it: into the truck, under a roof, or a long way from where it began. What the player did is the end of it.
 if(Now.Stage<6&&(!bOut||FVector2D::Distance(FVector2D(Feet.X,Feet.Z),FVector2D(Now.Dir.X,Now.Dir.Z))>320))
 {
  Now.Stage=9;
  Over(Now.bMet,Driving()?TEXT("I got into the truck and did not look back."):!Outdoors()?TEXT("I got under a roof and shut the door."):TEXT("I walked away fast and kept walking."));
  return;
 }
 if(Now.Age>Now.Len){Over(false,FString());return;}
 // SNEAK-20261108 (13 November): keep low with the lamp off and it loses the player for longer, so each wait before it stands
 // nearer runs at a visit's pace (S47Sneak::FigureWait): about twice as long, never forever (all its waits still end well inside
 // Now.Len). Moving the stage's start on keeps Age-Yaw the hunt's own clock, so a save keeps it. Looking at it still brings it nearer.
 if(Now.Stage<=4)Now.Yaw+=S47Sneak::FigureShift(Dt,M->Player?M->Player->Sneak():0.,M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn);
 const auto Stand=[&](double Dist,double FromForward)
 {
  // Out of the view, at an angle from where the player looks now: they have to turn to find it.
  const FVector Dir=Fwd*FMath::Cos(FromForward)+Side*FMath::Sin(FromForward);
  FVector At=Feet+Dir*Dist;double X=0,Z=0;
  if(!RoadOfWorld(At,X,Z)||!WorldOf(X,Z,At))return false;
  Now.At=At;Now.X=X;Now.Z=Z;return true;
 };
 const bool bStanding=Now.Stage==0||Now.Stage==2||Now.Stage==4;
 if(P){const FVector To=Feet-Now.At;PoseProp(*P,Now.At,FMath::Atan2(To.X,To.Z));ShowProp(*P,bStanding);}
 if(bStanding)
 {
  // The lamp turned on it, or seen in fact: a moment, and it is not there. Nearer each time, so it comes the sooner.
  const bool bLamp=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn&&Seen(Now.At+FVector(0,1,0),400,7);
  const bool bSeen=SeenLit(Now.At+FVector(0,1.6,0),340,30,LitGround|LitSky,*Shade);
  FigureSeenFor=S47Glance::HoldLook(FigureSeenFor,bSeen||bLamp?FigureSeenFor+Dt:FMath::Max(0.,FigureSeenFor-Dt*.5),FS47Glance::Taking()); // GLANCE-20261130: the game's look is not the player's
  // PHOTO-SNEAK-20261130 (2, s47.sneak.Stare): crouched with the lamp off it stands 2 s of being seen (0.6 s otherwise)
  const double LookFor=S47Sneak::FigureLookFor(M->Player?M->Player->Sneak():0.,M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn,S47Sneak::StareOn());
  // EVIDENCE-DOSSIER slice 2: the shining one seen with no lamp on it: by its own light, its file's LAMP
  // (REVIEW 14 Nov: seen for a moment, as the silver one's is, not on a single frame at up to 340 m)
  if(bSeen&&!bLamp&&FigureSeenFor>.6&&Now.Variant==TEXT("cosmic"))F->TagEvidence(FString::Printf(TEXT("figure_ownlight_d%d"),F->Day()),S47Dossier::EKind::Shining,S47Dossier::EType::Lamp);
  if(bSeen&&FigureStageSeen!=Now.Stage)
  {
   // What was there, where and how far: raw, in the order it came.
   FigureStageSeen=Now.Stage;
   // GLANCE-20261130 (TOM-1127-21, s47.cam.Glance): first caught at the edge of the view: the view is taken to it (taught the first
   // times; later a small pulse only). Held there, it is gone the sooner, as being looked at always made it.
   if(FigureSeen.IsEmpty())FS47Glance::Of(M).Request(Now.At+FVector(0,1.4,0),ES47GlanceKind::Figure,TEXT("figure_near first seen"));
   const FString Way=DirectionFrom(Feet,Now.At);
   FigureSeen.Add(FigureSeen.IsEmpty()?FString::Printf(TEXT("a figure stood to the %s, about %.0f metres off, dead still."),*Way,Away):FString::Printf(TEXT("Then it stood to the %s, about %.0f metres off."),*Way,Away));
   Noticed(TEXT("figure_near"),Away,TEXT("sight"));
   MeetDanger();
  }
  if(Now.Stage==4&&M->Night&&M->Night->Flashlight)M->Night->Flashlight->Flicker(.75,TEXT("figure"));
  const double Wait=Now.Stage==0?45:Now.Stage==2?35:7;
  if(FigureSeenFor>LookFor||(bLamp&&FigureSeenFor>.2)||Now.Age-Now.Yaw>Wait||Away<(Now.Stage==4?6:14))
  {
   // EVIDENCE-DOSSIER slice 2: the silver one gone because it was looked at, or the lamp put on it: its file's LAMP
   if(Now.Variant==TEXT("nordic")&&(FigureSeenFor>LookFor||(bLamp&&FigureSeenFor>.2)))F->TagEvidence(FString::Printf(TEXT("figure_gone_d%d"),F->Day()),S47Dossier::EKind::Silver,S47Dossier::EType::Lamp);
   FigureSeenFor=0;
   if(Now.Stage==4)
   {
    // The light: high over where it stood, coming down. A few seconds to be somewhere else.
    Now.Stage=5;Now.Yaw=Now.Age;
    if(A){if(A->Night)A->Night->Hush(30,.02,.2,3.);A->Boom(.25f);}
    if(M->Night&&M->Night->Flashlight)M->Night->Flashlight->FlickerOut(1.2);
    {FS47EventCtx Down;Down.Points.Add(TEXT("figure"),Now.At+FVector(0,1.4,0));S47EventScript::Play(M,TEXT("figure_near_light"),Down);} // N1110-5: the hum, the gear and the thought
    UE_LOG(LogS47Happen,Display,TEXT("S47: happening figure_near: the light comes down, %.0f m from the player"),Away);
   }
   else{++Now.Stage;Now.Yaw=Now.Age;}
  }
  return;
 }
 if(Now.Stage==1||Now.Stage==3)
 {
  // Gone a while, then nearer: steps in the gravel off to one side first, then one step close behind.
  if(Now.Age-Now.Yaw<(Now.Stage==1?9:6))return;
  const double Dist=Now.Stage==1?FMath::Clamp(70.*NearK+30.,45.,70.):22.;
  const double Angle=Now.Stage==1?(FS47NightRhythm::Roll(F->Seed(),F->Day(),0x46494732u)<.5f?-1.:1.)*1.9:UE_DOUBLE_PI*(.9+.2*FS47NightRhythm::Roll(F->Seed(),F->Day(),0x46494733u));
  if(!Stand(Dist,Angle))
  {
   if(Now.Stage==1)Over(false,FString());else{Now.Stage=9;Over(Now.bMet,TEXT("There was nothing behind me when I turned."));}
   return;
  }
  ++Now.Stage;Now.Yaw=Now.Age;
  // ALIEN-VOICES-20261118 (CE-3): close behind, it says something that is almost a voice, before the player has turned
  if(Now.Stage==4)S47AlienVoice::Moment(M->Audio,ES47Appearance::Contact,Now.At+FVector(0,1.6,0),.8);
  // N1110-5: the steps (and, close behind and after 02:00, the view turning to it) are its script's; the old steps only if it cannot play
  bool bScripted=false;
  {
   FS47EventCtx Step;Step.Points.Add(TEXT("figure"),Now.At+FVector(0,1.4,0));
   // DARK-OUT-20261117: the view is taken from the full tier where the player is (out in the county from 00, 23, 22 or dark by week)
   Step.bNoSnap=!Now.bForced&&!S47NightTiers::AllowsAt(ES47Allowed::Full,S47Hap::HourOf(F->Clock()),FS47FreeformSession::NightOf(F->Clock()),F->AwayOutdoorsNow());
   bScripted=S47EventScript::Play(M,Now.Stage==2?TEXT("figure_near_steps"):TEXT("figure_near_close"),Step);
  }
  if(A&&!bScripted)
  {
   const int32 Steps=Now.Stage==2?3:1;
   for(int32 K=0;K<Steps;++K){FS47Sound O;O.At=Now.At+FVector(0,.1,0);O.Gain=Now.Stage==2?.35f:.5f;O.When=.55f*K;O.Lp=2400;A->Sfx(FString::Printf(TEXT("stepGravel%d"),(K+Now.Stage)%5),O);}
  }
  // Close behind, and heard: it has come for the player, the night's danger met (counted now, the rest after it, stress).
  if(Now.Stage==4)MeetDanger();
  return;
 }
 if(Now.Stage==5||Now.Stage==6)
 {
  // The light over where it stood, coming down from a hundred metres in six seconds, and standing there a few more.
  const double T=FMath::Clamp((Now.Age-Now.Yaw)/6.,0.,1.);
  if(Light){PoseProp(*Light,Now.At+FVector(0,FMath::Lerp(110.,14.,T),0),Now.Age*.2);ShowProp(*Light,true);}
  if(P)ShowProp(*P,false);
  if(Now.Stage==5&&T>=1)
  {
   // Still out on foot under it: it watches, and the player is taken (StepWatch). Far enough off already: got away.
   if(bOut&&Away<75){Now.Stage=6;Now.Watch=Now.Age+4;}
   else{Now.Stage=9;Over(true,TEXT("A light came down where it had stood. I was a long way off by then."));return;}
  }
  if(Now.Stage==6&&Now.Age>Now.Watch){Now.Stage=9;Over(true,TEXT("A light came down where it had stood. I was out from under it."));}
  return;
 }
 // Taken (8) or the rules would not have it and it went up (7): over.
 if(Now.Stage==7||Now.Stage==8)Over(false,Now.Stage==8?TEXT("A light came down over me."):TEXT("A light came down where it stood, and went up again."));
}
// PHOTO-SNEAK-20261130 (4, s47.photo.SecondLook): the figure's second look, when it is due and the night's rules still have the ground
// for it as they had for the first (on foot out of doors, nothing else on the ground, no scenario or week's case holding the night, the
// hour's tier at least a glimpse). It waits for its minute; past that it is let go.
void FS47Happenings::StepFigureBack()
{
 if(FigureBackAt<0)return;
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!M->Player||!FS47Glimpses::SecondLook()){FigureBackAt=-1;return;}
 bool bLapsed=false;
 const bool bDue=FS47Glimpses::BackDue(Paced,FigureBackAt,F->Clock(),FigureBackClock,FS47FreeformSession::NightOf(F->Clock()),FigureBackNight,bLapsed);
 if(bLapsed){UE_LOG(LogS47Happen,Display,TEXT("S47: happening figure_near: the second look let go (its time went by)"));FigureBackAt=-1;return;}
 if(!bDue||!F->RulesLive()||F->InTutorial())return;
 // PHOTO-SNEAK-20261130 (review): the rhythm's say (its rest, tiers, CROSSTALK's promise and ScenarioHolds, MayStart), the ground,
 // the player on foot, the week's case and the big night (tonight's, on or due) as well as the hour's tier
 const bool bBig=BigLive()||BigNight==FigureBackNight||BigWakes(FigureBackNight);
 // INTEG-FIX-20261201: nor while tonight's spine row is open or still to come (its lead, its written row, night 16's sabotage), nor in
 // night 30's finale window (S47Tension::FinaleSilent: from 23:00 to dawn while the leaving is to come or under way)
 const int32 Tonight=FS47FreeformSession::NightOf(F->Clock());
 const bool bSpine=(SpineLeadOf(Tonight)&&!SpineLeadStarted(Tonight))||!SpineRowText(F->Clock()).IsEmpty()||(F->Attention.IsValid()&&F->Attention->SpineSabPending(Tonight));
 const bool bFinaleOver=M->SkyVisitors&&M->SkyVisitors->AgendaLeftNight()==Tonight&&!M->SkyVisitors->FormationData().bActive;
 const bool bFinale=S47Tension::FinaleSilent(S47Tension::FinaleOn(),S47AlienAgenda::LeaveShowOn(),Tonight,bFinaleOver,NightHour(F->Clock()));
 const bool bHeld=ScenarioHolds()||FS47WeekCase::HoldsFarm(M)||FS47WeekCasePost::HoldsPlace(M)||bSpine||bFinale;
 const bool bTier=S47NightTiers::AllowsAt(ES47Allowed::Glimpse,S47Hap::HourOf(F->Clock()),FigureBackNight,F->AwayOutdoorsNow());
 const bool bGroundFree=Now.Id.IsEmpty(),bOnFoot=!Driving()&&Outdoors();
 // (the rhythm asked last, only when all else would have it: it is asked every frame while the look waits)
 if(!FS47Glimpses::BackMay(true,bGroundFree,bOnFoot,bHeld,bBig,bTier)||!FS47Glimpses::BackMay(MayStart(TEXT("figure_near")),bGroundFree,bOnFoot,bHeld,bBig,bTier))return;
 BeginFigureBack();
}
bool FS47Happenings::BeginFigureBack()
{
 auto* F=M->Freeform.Get();
 if(!Prop(S47Hap::ShadeKind(FigureBackBody)))return false;
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 FVector From=FigureBackFrom;
 if(From.IsNearlyZero()){const FS47Cam Cam=FS47Cam::Of(M->Player);From=FVector(Cam.Forward.X,0,Cam.Forward.Z).GetSafeNormal();}
 // Another side: 110 to 150 degrees round from where it went, 45 to 60 m off (nearer than it first stood, never at arm's length).
 const double TurnDeg=110.+40.*double(FS47NightRhythm::Roll(F->Seed(),F->Day(),0x46494735u));
 const double Hand=FS47NightRhythm::Roll(F->Seed(),F->Day(),0x46494736u)<.5f?-1.:1.;
 const double Dist=45.+15.*double(FS47NightRhythm::Roll(F->Seed(),F->Day(),0x46494737u));
 for(const double Way:{Hand,-Hand})
 {
  FVector Stand=Feet+From.RotateAngleAxis(TurnDeg*Way,FVector(0,1,0))*Dist;double X=0,Z=0;
  if(!RoadOfWorld(Stand,X,Z)||!WorldOf(X,Z,Stand))continue;
  ++Serial;
  // (not the night's danger: no light and no taking come of it, MeetDanger and HoldsTaking pass it by, EndEvent counts no unmet one)
  Now=FActive();Now.Id=TEXT("figure_near");Now.Variant=FigureBackBody;Now.bDanger=false;Now.Serial=Serial;Now.Clock=F->Clock();
  Now.At=Stand;Now.X=X;Now.Z=Z;Now.Dir=Feet;Now.Len=120;Now.Yaw=0;Now.Stage=10;
  Now.Title=FigureBackTitle.IsEmpty()?FString(TEXT("the open ground")):FigureBackTitle;Now.Place=FigureBackPlace;
  FigureSeen.Reset();FigureSeenFor=0;FigureStageSeen=-1;FigureBackAt=-1;
  S47HapOmen::Forewarn(M,TEXT("happen:figure_near"),Eye(),&Now.At,0,.6,45);
  UE_LOG(LogS47Happen,Display,TEXT("S47: happening figure_near: the second look, %.0f m off to the %s, %.0f degrees round from where it went"),Dist,*DirectionFrom(Feet,Stand),TurnDeg);
  return true;
 }
 return false;
}
// SHADE-SHOTS-20261203 (-S47ShadeShots=<dir>, S47ShadeShotsTest.cpp): the body stood and turned as StepFigure stands it, for its pictures.
bool FS47Happenings::DevShadeAt(const FVector& Foot,const FVector& Face,bool bOld,FString& OutMesh,double& OutHeightM)
{
 OutMesh.Reset();OutHeightM=0;
 FString ShotsDir;
 if(!FParse::Value(FCommandLine::Get(),TEXT("S47ShadeShots="),ShotsDir)||!M||!IsValid(M->Web.Get()))return false;
 const FString Want=bOld?FString(TEXT("glimpse_shadow")):FString(TEXT("shade")),Other=bOld?FString(TEXT("shade")):FString(TEXT("glimpse_shadow"));
 FProp* P=Prop(Want);if(!P)return false;
 if(FProp* O=FindProp(Other))ShowProp(*O,false);
 const FVector To=Face-Foot;
 PoseProp(*P,Foot,FMath::Atan2(To.X,To.Z)); // (as StepFigure turns it to the player: its front to them)
 ShowProp(*P,true);
 FBox Box(ForceInit);
 for(const FProp::FPart& Pt:P->Parts)if(UStaticMeshComponent* C=Pt.C.Get())
 {
  C->UpdateBounds();Box+=C->Bounds.GetBox();
  if(OutMesh.IsEmpty()&&C->GetStaticMesh())OutMesh=C->GetStaticMesh()->GetPathName();
 }
 OutHeightM=Box.IsValid?Box.GetSize().Z/100.:0.;
 return P->bShown;
}
void FS47Happenings::DevShadeHide()
{
 for(const TCHAR* K:{TEXT("shade"),TEXT("glimpse_shadow")})if(FProp* P=FindProp(FString(K)))ShowProp(*P,false);
}
bool FS47Happenings::BeginMore(const FString& Id,const FString& Variant,bool bForced,FString& Why)
{
 using namespace S47HapTiers;
 static_cast<void>(Variant);
 auto* F=M->Freeform.Get();
 const double Clock=F->Clock();
 const FS47Cam Cam=FS47Cam::Of(M->Player);
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 const FVector Fwd=FVector(Cam.Forward.X,0,Cam.Forward.Z).GetSafeNormal(),Side(-Fwd.Z,0,Fwd.X);
 const bool bDrive=Driving(),bOut=Outdoors()&&!bDrive,bIn=!Outdoors()&&!bDrive;
 const FString Area=M->Web->Area();
 const auto No=[&Why](const TCHAR* Text){Why=Text;return false;};
 const auto Arm=[&](const TCHAR* Kind,double Len)
 {
  Now=FActive();Now.Id=Kind;Now.Len=Len;Now.bForced=bForced;Now.Serial=Serial+1;Now.Clock=Clock;
 };
 // The catalogue's place nearest the player with these traits, in this area: false when none is within reach.
 const auto Near=[&](ES47PlaceTrait Need,double Within,FString& Place,FString& Title,FVector& At)
 {
  if(!F->EventPlaces)return false;
  const FS47EventPlace* P=F->EventPlaces->Nearest(Within,Need);
  if(!P||!F->EventPlaces->EntryNow(P->Id,At))return false;
  Place=P->Id;Title=P->Title;return true;
 };
 const auto Ask=[&](const TCHAR* Kind){return bForced||MayStart(Kind);};
 using S47Hap::Bit;
 if(Id==TEXT("dogs_hush"))
 {
  if(!bOut&&!bForced)return No(TEXT("not outside"));
  FString Place,Title;FVector At;
  if(!Near(ES47PlaceTrait::Farm,450,Place,Title,At)&&!Near(ES47PlaceTrait::Town,450,Place,Title,At))
  {
   if(!bForced)return No(TEXT("no farm or town within earshot"));
   At=Feet+Fwd*200;Title=TEXT("the dark");
  }
  if(!Ask(TEXT("dogs_hush")))return No(TEXT("the rhythm says not now"));
  Arm(TEXT("dogs_hush"),10);Now.At=At;Now.Place=Place;Now.Title=Title;
  return true;
 }
 if(Id==TEXT("phone_empty"))
 {
  if(bDrive&&!bForced)return No(TEXT("in the truck"));
  FString Place,Title;FVector At;
  if(!Near(ES47PlaceTrait::Phone|ES47PlaceTrait::Town,bForced?2000:140,Place,Title,At))
  {
   if(!bForced)return No(TEXT("no phone in an empty building near"));
   At=Feet+Fwd*6;Title=TEXT("the building");
  }
  if(!Ask(TEXT("phone_empty")))return No(TEXT("the rhythm says not now"));
  if(!Prop(TEXT("phone")))return No(TEXT("nothing to draw it with"));
  Arm(TEXT("phone_empty"),60);Now.At=At+FVector(0,1.2,0);Now.Place=Place;Now.Title=Title;
  return true;
 }
 if(Id==TEXT("carcass"))
 {
  if(HasSite(TEXT("carcass"))){Why=TEXT("one lies out there already");return false;}
  FSpot S=Where(TEXT("carcass"),0,Bit(ES47PlaceTrait::Farm)|Bit(ES47PlaceTrait::Open),Bit(ES47PlaceTrait::Town)|Bit(ES47PlaceTrait::Saro)|Bit(ES47PlaceTrait::Indoors),bForced?0:FMath::Max(100.,250.*NearK),0,.5f*float(NearK),Serial);
  if(!S.bSet)return No(TEXT("no open range for it"));
  if(!Ask(TEXT("carcass")))return No(TEXT("the rhythm says not now"));
  const double A=FS47NightRhythm::Roll(F->Seed(),F->Day(),0x43524353u)*2*UE_DOUBLE_PI;
  FSite C;C.Kind=TEXT("carcass");C.Place=S.Place;C.Title=S.Title;C.Night=F->Day();C.Serial=Serial+1;C.X=S.X+FMath::Cos(A)*25;C.Z=S.Z+FMath::Sin(A)*25;C.Yaw=A;C.Until=Clock+2*86400.;
  // TOM-1127-22 (s47.spine.Weeks24): the night's lead: its written row has told of her, so she is on the map as soon as she is down
  {const TCHAR* SpineId=bForced?nullptr:SpineLeadOf(FS47FreeformSession::NightOf(Clock));if(SpineId&&Id==SpineId)C.bHeard=true;}
  Sites.Add(C);UsedPlace(S.Place,TEXT("carcass"));
  // Heard of on the CB, or from Dale over the walkie when the player is on foot; otherwise talked of the next evening (StepSites).
  if(Now.Id.IsEmpty()&&(CanHearCb()||(M->FieldRadio.IsValid()&&M->FieldRadio->Owned())))
  {
   Sites.Last().bHeard=true;
   Tip({FString::Printf(TEXT("Anybody on this channel know a vet who'll come out at night? Got a cow down out by %s and I don't like the look of her."),*Spoken(S.Title))},TEXT("old"),
    FString::Printf(TEXT("A rancher has a cow down out by %s and wants a vet. He does not like the look of her."),*Spoken(S.Title)),nullptr,FS47Predecessor::WillAsk(M,FS47Predecessor::AskAt(M,TEXT("carcass"),S.Place,true,C.X,C.Z)));
  }
  return true;
 }
 if(Id==TEXT("house_lit"))
 {
  if(HasSite(TEXT("houselit"))){Why=TEXT("one is lit already");return false;}
  // CHAIN-5B-20261109: or from SARO's control room, an empty house out through the window the player is looking out of (WindowLine).
  FVector Through=Fwd;const bool bPane=!bOut&&!bDrive&&WindowLine(M,Feet,Fwd,Through);
  if(!bOut&&!bDrive&&!bPane&&!bForced)return No(TEXT("indoors, not at a SARO window"));
  if(!F->EventPlaces)return No(TEXT("no place catalogue"));
  // An empty house: windows, nobody living there, on this ground and in sight.
  const FS47EventPlace* Best=nullptr;double BestScore=-1;
  for(const FS47EventPlace& P:F->EventPlaces->All())
  {
   if(!P.Has(ES47PlaceTrait::Window)||!P.Has(ES47PlaceTrait::Indoors)||P.Has(ES47PlaceTrait::People))continue;
   // Critics, round 8: not the old house on the Alderete place while its own timer has its lamp on anyway (S47FarmLights: dusk to
   // 22:30); a light there then is nobody's mystery.
   if(P.Id==TEXT("oldhouse")&&S47FarmLights::HouseTimerOn(S47Hap::HourOf(Clock)))continue;
   FVector At;if(!F->EventPlaces->EntryNow(P.Id,At))continue;
   const FVector To(At.X-Feet.X,0,At.Z-Feet.Z);const double Far=To.Size();
   if(Far<(bForced?20:120)||Far>900)continue;
   if(bPane&&!bForced&&FVector::DotProduct(To/Far,Through)<.8)continue; // CHAIN-5B-20261109: only what lies out through the glass
   const double Score=FVector::DotProduct(To/Far,Fwd)+FS47NightRhythm::Roll(F->Seed(),F->Day(),S47Hap::SaltOf(P.Id))*.5;
   if(Score>BestScore){BestScore=Score;Best=&P;}
  }
  if(!Best)return No(TEXT("no empty house in sight"));
  if(!Ask(TEXT("house_lit")))return No(TEXT("the rhythm says not now"));
  FSite H;H.Kind=TEXT("houselit");H.Place=Best->Id;H.Title=Best->Title;H.Night=F->Day();H.Serial=Serial+1;H.X=Best->EntryX;H.Z=Best->EntryZ;
  H.Yaw=FMath::Atan2(Best->X-Best->EntryX,Best->Z-Best->EntryZ)+UE_DOUBLE_PI;
  // Until half past five in the morning of this night.
  H.Until=FS47FreeformSession::NightOf(Clock)*86400.+5.5*3600.;
  Sites.Add(H);UsedPlace(Best->Id,TEXT("house_lit"));
  return true;
 }
 if(Id==TEXT("horizon_figure"))
 {
  // CHAIN-5B-20261109: or in SARO's control room looking out of a window (WindowLine): on the rise out through the glass, as far off.
  FVector Through=Fwd;const bool bPane=!bOut&&!bDrive&&WindowLine(M,Feet,Fwd,Through);
  if(!bOut&&!bPane&&!bForced)return No(TEXT("not out on foot or at a SARO window"));
  if(!S47Hap::Exists(S47RoadGlimpse::ShadePath()))return No(TEXT("no figure for it in this build"));
  if(!Ask(TEXT("horizon_figure")))return No(TEXT("the rhythm says not now"));
  // Tom's Nordic or Cosmic on the rise some nights, when this build has them; the shade otherwise. F10's Variant: one of them, or shade.
  const FString Body=S47RoadGlimpse::FigureFor(F->Seed(),FS47FreeformSession::NightOf(Clock),0x484f525au,[](const TCHAR* Path){return S47Hap::Exists(Path);},Variant);
  if(!Prop(S47Hap::ShadeKind(Body)))return No(TEXT("nothing to draw it with"));
  // On the rise at the edge of the view, a long way off; nearer as the weeks go. Before the full tier (TIERS-20261109: a glimpse, from
  // midnight) it keeps farther off, never nearer than 170 m, and is gone sooner when the player comes (GlimpseGoneAt).
  const bool bGlimpse=GlimpseOnly(Clock,F->AwayOutdoorsNow()); // DARK-OUT-20261117: out on foot, the county's tiers
  double Far=bForced?110:FMath::Max(FMath::Clamp(190.*NearK,100.,190.),bGlimpse||bPane?170.:0.);const double Off=bForced?.15:.5;
  // ALIEN-AGENDA-20261124: in Retrieve the observer stands nearer each night (S47AlienAgenda::ObserverDistanceK), in the full tier only
  // and never nearer than ObserverNearestM: the glimpse's and the window's 170 m stand (1 with s47.alien.Agenda 0)
  if(!bForced&&!bGlimpse&&!bPane&&Body==TEXT("nordic"))Far=FMath::Max(S47AlienAgenda::ObserverNearestM,Far*double(S47AlienAgenda::ObserverDistanceK(FS47FreeformSession::NightOf(Clock))));
  // From the window: along the line out through its glass, never nearer than a glimpse's 170 m, whatever the hour.
  FVector At=bPane&&!bForced?Feet+Through*Far:Feet+(Fwd*FMath::Cos(Off)+Side*FMath::Sin(Off))*Far;
  double X=0,Z=0;
  if(!RoadOfWorld(At,X,Z)||!WorldOf(X,Z,At))return No(TEXT("no ground there"));
  Arm(TEXT("horizon_figure"),120);Now.Variant=Body;Now.At=At;Now.X=X;Now.Z=Z;
  {FS47EventCtx Rise;S47EventScript::Play(M,TEXT("horizon_figure"),Rise);} // N1110-5: the quiet and the low hum come from its script
  return true;
 }
 // N1110 (N1110-3): three camera moments. The code says where and draws what is there; the event's script (Content/Director/Events/
 // <id>.json, built in the same) does the snap of the view toward its point, the sting, the gear and the finding. Each seldom and at
 // most once a night (the rhythm's draw and cooldown); S47EventScript::Allows holds each to its tier and hours as well.
 if(Id==TEXT("eyes_window"))
 {
  // Inside the control room, at a window the player looks out of: the eyes just outside its glass, a face's height over the floor.
  FVector Through=Fwd;FVector2D Pane;
  const bool bWindow=bIn&&S47HapTiers::WindowSpot(M,Feet,Fwd,Through,Pane);
  if(!bWindow&&!bForced)return No(TEXT("not looking out of a SARO window"));
  if(!Ask(TEXT("eyes_window")))return No(TEXT("the rhythm says not now"));
  if(!Prop(TEXT("eyes")))return No(TEXT("nothing to draw them with"));
  const FVector EyesAt=bWindow?FVector(Pane.X,Feet.Y+1.5,Pane.Y)+Through*.45:Feet+Fwd*2.+FVector(0,1.5,0);
  Arm(TEXT("eyes_window"),2.8+S47Hap::SilenceLead);Now.At=EyesAt;
  FS47EventCtx Beats;Beats.Words.Add(TEXT("clock"),S47Hap::ClockText(Clock));Beats.Points.Add(TEXT("eyes"),EyesAt);
  S47EventScript::Play(M,TEXT("eyes_window"),Beats);
  // ALIEN-VOICES-20261118 (CE-3): through the glass, low, the almost-voice
  S47AlienVoice::Moment(M->Audio,ES47Appearance::Contact,EyesAt,.5);
  return true;
 }
 if(Id==TEXT("beam_figure"))
 {
  // Out on foot with the lamp on: somebody at the far end of the beam, on ground there is; the night's body, as on the rise.
  const bool bLamp=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn;
  if(!bForced&&!(bOut&&bLamp))return No(TEXT("not out on foot with the flashlight on"));
  if(!S47Hap::Exists(S47RoadGlimpse::ShadePath()))return No(TEXT("no figure for it in this build"));
  if(!Ask(TEXT("beam_figure")))return No(TEXT("the rhythm says not now"));
  const FString Body=S47RoadGlimpse::FigureFor(F->Seed(),FS47FreeformSession::NightOf(Clock),0x4245414du,[](const TCHAR* Path){return S47Hap::Exists(Path);},Variant);
  if(!Prop(S47Hap::ShadeKind(Body)))return No(TEXT("nothing to draw it with"));
  FVector Stand=Feet+Fwd*(bForced?22.:24.); // N1110 (critic): 24 m, near enough to read as a person in the beam
  double X=0,Z=0;
  if(!RoadOfWorld(Stand,X,Z)||!WorldOf(X,Z,Stand))return No(TEXT("no ground there"));
  // PHOTO-OWN-20261120: it stands until the player has had the time to find it (S47PhotoOwn::FigureGone), and the event a little past
  // that for the thought. Dir is this event's own: x the album's frames as it starts, y the age a flash went off at, z seen (1).
  const bool bOwnFind=S47PhotoOwn::OwnFind();
  Arm(TEXT("beam_figure"),(bOwnFind?S47PhotoOwn::SightSecs(TEXT("beam_figure"),true)+2.2:3.)+S47Hap::SilenceLead);Now.Variant=Body;Now.At=Stand;Now.X=X;Now.Z=Z;
  Now.Dir=FVector(M->Night&&M->Night->Album?M->Night->Album->Shots().Num():0,-1,0);
  FS47EventCtx Beats;Beats.Words.Add(TEXT("clock"),S47Hap::ClockText(Clock));Beats.Points.Add(TEXT("figure"),Stand+FVector(0,1.4,0));
  // N1110 (critic): before 02:00 the quiet and the figure alone, the view is not taken (DARK-OUT-20261117: before the full tier where the player is)
  Beats.bNoSnap=!bForced&&!S47NightTiers::AllowsAt(ES47Allowed::Full,S47Hap::HourOf(Clock),FS47FreeformSession::NightOf(Clock),F->AwayOutdoorsNow());
  S47EventScript::Play(M,TEXT("beam_figure"),Beats);
  return true;
 }
 if(Id==TEXT("dish_lights"))
 {
  // At SARO, out of doors or at a control room window toward the array: a cluster of lights over the dishes (FS47ArrayShot::TARGET).
  FVector Over=FS47ArrayShot::TARGET+FVector(0,26,0);
  // ARRAY-WORK-20261120: over a working dish, one the player mended when there is one (else a core dish); a deaf array draws nothing
  if(F->Field&&S47ArrayWork::Sectors())
  {
   const FString ArwDish=F->Field->LightsDish(uint32(F->Seed())^uint32(F->Day())*131u);
   if(ArwDish.IsEmpty()&&!bForced)return No(TEXT("no working antenna for them to hang over"));
   for(int32 I=0;!ArwDish.IsEmpty()&&I<M->Web->DishCount();++I)if(M->Web->DishId(I)==ArwDish)Over=FVector(M->Web->DishX(I),9*M->Web->DishScale(I)+18,M->Web->DishZ(I));
  }
  FVector Through=Fwd;
  const bool bToward=bIn&&S47HapTiers::WindowLine(M,Feet,Fwd,Through)&&FVector::DotProduct(Through,FVector(Over.X-Feet.X,0,Over.Z-Feet.Z).GetSafeNormal())>.8;
  // M1-WHEREIAM-20261122: the control room has a window toward the array: anyone sitting in it has the view (the script takes the view to the lights).
  const bool bRoom=S47M1::WhereIAm()&&bIn&&M->Web->Rect(TEXT("room.bounds")).Contains(M->Player->Pos)&&FS47FieldRadio::InSaroBuilding(M);
  if(!bForced&&!(Area==TEXT("saro")&&(bOut||bToward||bRoom)))return No(TEXT("not at SARO with a view of the dishes"));
  if(!Ask(TEXT("dish_lights")))return No(TEXT("the rhythm says not now"));
  if(!Prop(TEXT("lander")))return No(TEXT("nothing to draw them with"));
  Arm(TEXT("dish_lights"),7.6);Now.At=Area==TEXT("saro")?Over:Feet+Fwd*60.+FVector(0,26,0);
  FS47EventCtx Beats;Beats.Words.Add(TEXT("clock"),S47Hap::ClockText(Clock));Beats.Points.Add(TEXT("lights"),Now.At);
  S47EventScript::Play(M,TEXT("dish_lights"),Beats);
  return true;
 }
 if(Id==TEXT("road_glimpse"))
 {
  // GLIMPSE-ROAD-20261109 (S47RoadGlimpse): at the wheel on the highway, something crosses far ahead in the lights and is gone before
  // the truck comes up. The rhythm holds it to the glimpse tier and to once a week; which body, which side and how far are the seed's.
  double Hx=0,Hz=0,Speed=0;
  if(!OnHighway(Hx,Hz,Speed))return No(TEXT("not on the highway"));
  if(!bForced&&FMath::Abs(Speed)<8)return No(TEXT("the truck is hardly moving"));
  const int32 Night=FS47FreeformSession::NightOf(Clock);
  const bool bSpine=!bForced&&Night==7&&S47Hap::SpineLeadId(Night);
  const FS47Truck* Truck=M->World->CabTruck();
  if(!bForced&&(M->World->Trouble.Dim<=.5||(bSpine&&(!Truck||Truck->Beam()<=.01))))return No(TEXT("the truck's lights are out"));
  if(!Ask(TEXT("road_glimpse")))return No(TEXT("the rhythm says not now"));
  // SCEN-CATTLEGUARD-20261121: the cattle guard's own (bGuardStart, StepCattleGuard): the low one, at the place, slower, stopping on
  // the crown, always leaving its prints, from its side of the road.
  S47RoadGlimpse::FPlan Way=S47RoadGlimpse::PlanFor(F->Seed(),Night,Speed,[](const TCHAR* Path){return S47Hap::Exists(Path);},bGuardStart||bSpine?FString(TEXT("crawler")):Variant);
  if(Way.Id.IsEmpty()||!Prop(TEXT("glimpse_")+Way.Id))return No(TEXT("no figure for it in this build"));
  // Which way the road runs ahead of the truck, road-local (z along the highway): its own heading, measured ten metres on.
  const FS47DriveController* D=M->World->CabDrive();
  const FVector Ahead(-FMath::Sin(D->Heading),0,-FMath::Cos(D->Heading));
  double Dir=Ahead.Z<0?-1.:1.;
  {double Ax=0,Az=0;if(RoadOfWorld(D->Pos+Ahead*10.,Ax,Az)&&!FMath::IsNearlyEqual(Az,Hz,.5))Dir=Az<Hz?-1.:1.;}
  if(bGuardStart)
  {
   Way.Slow=FS47CattleGuard::Slow;Way.bLooks=true;Way.bTracks=true;Way.Side=-GuardSide*Dir;Way.AheadM=FMath::Clamp(GuardAhead,S47RoadGlimpse::GoneWithinM+5.,S47RoadGlimpse::ToM);
   // SCEN-READABLE-20261121: out in the near throw keeping pace, the stop on the crown turned to the truck, then off at a bolt.
   Way.PaceM=FS47CattleGuard::PaceM;Way.Look=FS47CattleGuard::LookFor(Speed);Way.Bolt=FS47CattleGuard::Bolt;
  }
  if(bSpine){Way.bLooks=true;Way.bTracks=true;}
  Arm(TEXT("road_glimpse"),S47RoadGlimpse::CrossSeconds(Way)+.5);
  Glimpse=Way;Now.Variant=Way.Id;Now.X=0;Now.Z=Hz+Dir*(Way.PaceM>0?Way.PaceM:Way.AheadM);Now.Yaw=Dir;Now.Title=TEXT("the highway");
  if(bGuardStart){Now.Place=CattleGuardPlace();UsedPlace(Now.Place,TEXT("road_glimpse"));} // (its place in the log, and weighted down for the draws)
  // ANCHOR-ROAD-20261203 (S47RoadAnchors, road:county_bend): started with the truck on the approach to the county road turnoff, it
  // crosses there (out of sight until the truck is its own distance off: StepMore). Not forced, not the cattle guard's, not pacing.
  {double BendZ=0;if(S47RoadAnchors::BeginGlimpse(M,Now.Serial,Hx,Hz,Dir,Speed,Way.AheadM,bForced,bGuardStart||Way.PaceM>0,BendZ))Now.Z=BendZ;}
  WorldOf(Now.X,Now.Z,Now.At);
  return true;
 }
 if(Id==TEXT("cinema_film"))
 {
  if(HasSite(TEXT("cinema"))){Why=TEXT("it is running already");return false;}
  const FS47EventPlace* C=F->EventPlaces?F->EventPlaces->Find(TEXT("cinema")):nullptr;if(!C)return No(TEXT("no cinema in the catalogue"));
  if(!Ask(TEXT("cinema_film")))return No(TEXT("the rhythm says not now"));
  FSite S;S.Kind=TEXT("cinema");S.Place=C->Id;S.Title=C->Title;S.Night=F->Day();S.Serial=Serial+1;S.X=C->EntryX;S.Z=C->EntryZ;S.Until=Clock+45*60;
  Sites.Add(S);UsedPlace(C->Id,TEXT("cinema_film"));
  return true;
 }
 if(Id==TEXT("room6_tv"))
 {
  FString Place,Title;FVector At;
  // M1-REACH-20261121 (audit gap 8): from the road, or on foot along it, within sight of the motel's lot: room 6's window seen lit from off.
  const double MotelReach=!bForced&&S47M1::Reach()&&(bDrive||bOut)?650.:160.;
  if(!Near(ES47PlaceTrait::Lot|ES47PlaceTrait::Road,bForced?3000:MotelReach,Place,Title,At)||!Place.Contains(TEXT("motel")))
  {
   const FS47EventPlace* Mo=F->EventPlaces?F->EventPlaces->Find(TEXT("motel")):nullptr;
   if(!Mo||!F->EventPlaces->EntryNow(Mo->Id,At)||(!bForced&&FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(Feet.X,Feet.Z))>MotelReach))return No(TEXT("not at the motel"));
   Place=Mo->Id;Title=Mo->Title;
  }
  if(!Ask(TEXT("room6_tv")))return No(TEXT("the rhythm says not now"));
  if(!Prop(TEXT("tvlight")))return No(TEXT("nothing to draw it with"));
  Arm(TEXT("room6_tv"),180);Now.At=At+FVector(0,1,0);Now.Place=Place;Now.Title=Title;
  if(!bForced&&FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(Feet.X,Feet.Z))>160)Now.Variant=TEXT("window");
  if(M->Audio)M->Audio->TvHiss(Now.At);
  return true;
 }
 if(Id==TEXT("town_blackout"))
 {
  double X=0,Z=0;
  const bool bTown=PlayerRoad(X,Z)&&Z>1800&&Z<2450&&FMath::Abs(X)<320&&(Area==TEXT("road")||Area==TEXT("diner"));
  // M1-REACH-20261121 (audit gap 8): at SARO, in the yard or at a window, the town's glow going out on the horizon (S47M1Reach.cpp).
  if(!bTown&&!bForced&&S47M1::Reach()&&Area==TEXT("saro"))return BeginGlowOut(bForced,Why);
  if(!bTown&&!bForced)return No(TEXT("not in Caliche"));
  FS47Town* T=M->TownLayer?M->TownLayer->Town.Get():nullptr;if(!T)return No(TEXT("no town here"));
  if(!Ask(TEXT("town_blackout")))return No(TEXT("the rhythm says not now"));
  // D46-20261110 (D46-11): the lamps going out down the street, the transformer's hum and the finding are the event's script
  // (Content/Director/Events/town_blackout.json, built in the same: S47EventScript.h).
  FS47EventCtx Beats;Beats.Words.Add(TEXT("clock"),S47Hap::ClockText(Clock));
  S47EventScript::Play(M,TEXT("town_blackout"),Beats);
  Deed(TEXT("You stood in Caliche when the lights went out."));
  Arm(TEXT("town_blackout"),30);
  return true;
 }
 if(Id==TEXT("array_burst"))
 {
  // Only at the monitor: in the SARO building, not out on the farm that shares its area. FIRSTHOUR-20261122 (risk 1 of the judge: it was
  // refused at 22:22 "not in the SARO building"): on the first night with s47.loop.FirstHour, also at the wheel, through the truck's radio.
  const bool bFirstHour=FirstHourOn()&&FS47FreeformSession::NightOf(Clock)==1;
  const int32 Via=FirstHourBurstVia(bForced,FS47FieldRadio::InSaroBuilding(M),bDrive,bFirstHour);
  if(Via==0)return No(TEXT("not in the SARO building"));
  // LOOP-4-20261109: the night's one pointing-out at the land, shared with the bearing slip and a logged landing.
  const int32 PointNight=FS47FreeformSession::NightOf(Clock);
  if(!bForced&&F->Director&&!F->Director->MayPointOut(PointNight))return No(TEXT("the night has pointed out at the land already"));
  if(!bForced&&BigOwns(PointNight))return No(TEXT("the big night's night is its own")); // FIELD-SOURCES-20261114 trinn 2: with a cap of two
  // FIRSTHOUR-20261122 (d176, both routes: refused at 22:08 "slot_taken:dusk_orb", then "rest 44 s" after it; at 22:30 the mission
  // opened the old way, and the burst came at 22:56 off the noon line, missed on a dead branch): the first night's one slot is the
  // burst's (PlanTonight). Until the mission has opened, what the Director has on the ground, the rest after it and the spacing after a
  // start do not hold it back; the scenarios' holds and every other rule of the rhythm (hours, tier, a script, a taking) still do.
  const auto FirstHourOver=[&]()->bool
  {
   const FS47Missions* FhMs=bFirstHour&&!bForced&&M->Rhythm&&F->Director?F->Director->Mission():nullptr;
   if(!FhMs||!FhMs->State().Phase.IsEmpty()||GradeHolds()||SMan.Up()||SiegeS.Holds()||RHill.Up()||HaulHolds())return false;
   FS47RhythmNow FhNow=M->Rhythm->ReadNow();
   const FString& FhOwn=F->Director->ActiveEvent();
   const FName FhHolder=FhNow.Busy;
   if(!FhNow.Busy.IsNone()&&!FhOwn.IsEmpty()&&FhNow.Busy==FName(*FhOwn))FhNow.Busy=NAME_None;
   FhNow.RestLeft=0;FhNow.SinceStart=FMath::Max(FhNow.SinceStart,FhNow.StartGap);
   if(!M->Rhythm->May(FName(TEXT("array_burst")),FhNow).bMay)return false;
   UE_LOG(LogS47Happen,Display,TEXT("S47: first hour: the burst does not wait for %s"),FhHolder.IsNone()?TEXT("the rest or the spacing after the last"):*FhHolder.ToString());
   return true;
  };
  if(!Ask(TEXT("array_burst"))&&!FirstHourOver())return No(TEXT("the rhythm says not now"));
  // Off the main beam, toward somewhere nobody has looked at yet: which way, never what.
  FString Target;double ToX=0,ToZ=0;bool bHave=false,bLine=false;
  // MISSION-PLACES-20261116 (Tom, d76: at 23:02 the burst pointed at the windmill the Alderete mission had just followed up): never at a
  // place the planned mission holds tonight (FS47MissionPlace); with nowhere else to point it waits (the first night's until 01:30).
  TArray<FString> Held=F->Director?F->Director->MissionPlaces(PointNight):TArray<FString>();
  Held.Append(S47CaseTokens::HeldTonight(*F)); // CASE-TOKENS-20261202: nor where a recovery team held a day is due
  // D45-20261110 (D45-26): on the first night toward the noon slip's place, on the same bearing (FS47Places::ArcPlace, ArcBearing):
  // the number the player has seen on paper comes back off the main beam.
  if(PointNight==1&&F->Places){Target=BurstFree({FS47Places::ArcPlace(F->Seed())},Held);bHave=bLine=!Target.IsEmpty()&&F->Places->Spot(Target,ToX,ToZ)&&S47OpenLand::InRim(ToX,ToZ);}
  if(!bHave&&F->Places)
  {
   TArray<FString> Ways;for(int32 Try=0;Try<6;++Try)Ways.Add(F->Places->NextUnknown(F->Day()+Serial+Try*7919));
   Target=BurstFree(Ways,Held);bHave=!Target.IsEmpty()&&F->Places->Spot(Target,ToX,ToZ);
  }
  if(!bHave){const FSpot S=Where(TEXT("array_burst"),Bit(ES47PlaceTrait::Far),0,0,0,0,1.f,Serial);if(!S.bSet||(!S.Place.IsEmpty()&&Held.Contains(S.Place)))return No(Held.IsEmpty()?TEXT("nowhere for it to point"):TEXT("nowhere for it to point but the mission's places"));Target=S.Place;ToX=S.X;ToZ=S.Z;}
  double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
  // FIRSTHOUR-20261122: on the first night every branch back narrows it (FirstHourSpread: the west branch takes 20 degrees to 12)
  const int32 B=Branches();double Spread=bFirstHour?FirstHourSpread(B):B>0?FS47Places::SpreadFor(B):18.;
  // PHOTO-LOOP-20261122 (s47.photo.NarrowAfterMiss): after two trips out that brought nothing back, a step narrower (never the first
  // night's line or the first hour's, which keep their own); spent once it is heard and kept, below
  const bool bMiss=!bLine&&!bFirstHour&&F->Places&&F->Places->NarrowDue()&&S47PhotoLoop::Narrower(Spread,4.)<Spread;
  if(bMiss)Spread=S47PhotoLoop::Narrower(Spread,4.);
  const double Az=bLine?FS47Places::ArcBearing(F->Seed(),SaroX,SaroZ,ToX,ToZ,Spread)
   :S47Hap::Bearing(FS47Places::AzimuthOf(SaroX,SaroZ,ToX,ToZ)+(FS47NightRhythm::Roll(F->Seed(),F->Day(),0x42525354u)-.5)*Spread);
  // ARRAY-WORK-20261120 (s47.array.Sectors): only heard where a working antenna listens; the core's cone always (the first night's line
  // is the noon slip's own and is always heard). Missed, it is a beep on the console and a line, and nothing is kept or pointed out.
  // FIRSTHOUR-20261122 (d176: at 22:56, the mission open the old way and holding the windmill, it pointed at the tank and was missed on
  // the FAR BRANCH, no beat): with the first hour the first night's one burst is always heard, whichever way it points.
  if(F->Field&&!bLine&&!bFirstHour&&!F->Field->SkyHeard(Az))
  {
   const int32 ArwSector=S47ArrayWork::SectorBranch(Az);const TCHAR* ArwOut=FS47ArrayWear::Branches().IsValidIndex(ArwSector)?FS47ArrayWear::Branches()[ArwSector].Title:TEXT("BRANCH");
   if(M->Audio){M->Audio->Beep(1400.f,.05f,.04f);M->Audio->Beep(1400.f,.05f,.03f,.12f);}
   if(M->UI)M->UI->Toast(FString::Printf(TEXT("ARRAY / Something came in from %s and was gone. Nothing there is working to fix it: the %s is out."),*S47ArrayWork::SkyWord(Az),ArwOut),6);
   UE_LOG(LogS47Happen,Display,TEXT("S47: array burst toward %s at %.0f missed: the %s sector has no working antenna"),*Target,Az,ArwOut);
   Arm(TEXT("array_burst"),5);
   return true;
  }
  const FString ArwHeard=F->Field?F->Field->HeardBy(Az,uint32(F->Seed())^uint32(F->Day())*977u^uint32(Serial)):FString();
  FSite S;S.Kind=TEXT("burst");S.Place=Target;S.Title=Target;S.Night=F->Day();S.Serial=Serial+1;S.X=ToX;S.Z=ToZ;S.Az=Az;S.Spread=Spread;S.Until=Clock+4*86400.;
  // FIRSTHOUR-20261122: on the noon line, the place it points at is the Alderete barn (the mission's anchor, about 460 m out on the same
  // bearing; the target stays the line's own), and the mission opens there from it (FS47Missions::OpenFromBurst), not at 19:45
  FS47Missions* FhMission=bFirstHour&&bLine&&F->Director?F->Director->Mission():nullptr;
  FVector2D FhBarn;const bool bFhBarn=FhMission&&FhMission->State().Phase.IsEmpty()&&FhMission->BarnRoad(FhBarn);
  if(bFhBarn){S.X=FhBarn.X;S.Z=FhBarn.Y;S.Variant=TEXT("firsthour");}
  Sites.RemoveAll([](const FSite& Old){return Old.Kind==TEXT("burst");});Sites.Add(S);
  if(!bForced)TakePointOut(F->Director.Get(),PointNight);
  if(bMiss)F->Places->NarrowSpent(TEXT("the array's burst")); // PHOTO-LOOP-20261122
  // D46-20261110 (D46-11): the place heard of on the map, the beeps, the printer, the finding and the line on the screen are the
  // event's script (Content/Director/Events/array_burst.json, built in the same: S47EventScript.h); here only its words.
  FS47EventCtx Beats;
  Beats.Words.Add(TEXT("az"),FString::Printf(TEXT("%.0f"),Az));Beats.Words.Add(TEXT("spread"),FString::Printf(TEXT("%.0f"),Spread));
  Beats.Words.Add(TEXT("target"),Target);Beats.Words.Add(TEXT("clock"),S47Hap::ClockText(Clock));
  // BURST-FOLLOW-20261115: the place's own name for the thought after it («It's on my map. The windmill on the Baca lease.»)
  {const FS47Places::FDef* D=FS47Places::Def(Target);FString Title=D?FString(D->Title):Target;if(!Title.IsEmpty())Title[0]=FChar::ToUpper(Title[0]);Beats.Words.Add(TEXT("target_title"),Title);}
  // D45-20261110: the first night's under its night even after midnight, so that 1420's caller tells it back the next evening (S47NightLine)
  Beats.Words.Add(TEXT("burst_night"),FString::FromInt(PointNight==1?1:F->Day()));
  S47EventScript::Play(M,TEXT("array_burst"),Beats);
  if(!S47PhotoOwn::QuietBurst())S47EventScript::Play(M,TEXT("array_burst_told"),Beats); // PHOTO-OWN-20261120: the old line and thought
  // ARRAY-WORK-20261120: the printout names the dish that heard it
  if(!ArwHeard.IsEmpty())F->AppendFinding(FString::Printf(TEXT("array_burst_d%d"),PointNight==1?1:F->Day()),FString::Printf(TEXT(" Heard on %s."),*ArwHeard));
  if(bMiss)F->AppendFinding(FString::Printf(TEXT("array_burst_d%d"),PointNight==1?1:F->Day()),S47PhotoLoop::NarrowRecordWords(Spread)); // PHOTO-LOOP-20261122: the printout says why
  // D46-20261110 (D46-3): on the first night Dale's set in OPS goes to snow with it for a moment (1420's caller says so the next evening).
  if(PointNight==1)FS47TvProgramme::JamFor(.95,2.);
  // FIRSTHOUR-20261122: the mission's three pulses twice after the script's pips (the same signal the truck and the barn give later);
  // at the wheel the set wakes (its dial lit) and they come through its speaker, the finding says so; then the mission at the barn
  if(Via==2)
  {
   S47M1::WakeCarRadio(M,7.);
   F->AppendFinding(FString::Printf(TEXT("array_burst_d%d"),PointNight==1?1:F->Day()),TEXT(" Heard on the truck's radio."));
  }
  if(bFhBarn||Via==2)FirstHourPulses(M,.85f,Via==2);
  if(bFhBarn)FhMission->OpenFromBurst(Clock,Via==2);
  if(bFirstHour)
  {
   FirstHourBeat(TEXT("burst"),EFirstHow::Heard); // (review: one id whichever way it came; the log line says which)
   UE_LOG(LogS47Happen,Display,TEXT("S47: first hour: the burst %s (%.0f %.0f), %.0f degrees within %.0f, %s"),bFhBarn?TEXT("points at the Alderete barn"):TEXT("has no barn to point at"),S.X,S.Z,Az,Spread,Via==2?TEXT("on the truck's radio"):TEXT("at the receiver"));
  }
  Arm(TEXT("array_burst"),5);
  return true;
 }
 if(Id==TEXT("am_caller"))
 {
  if(!bDrive)return No(TEXT("not in the truck"));
  if(!bForced&&!(M->CarRadio&&M->CarRadio->Live()&&M->CarRadio->Station==TEXT("caliche")))return No(TEXT("the radio is not on 1420"));
  if(!M->Radio||!M->Story)return No(TEXT("no radio"));
  const auto* St=M->Radio->Stations.Find(TEXT("caliche"));if(!St||!St->IsValid())return No(TEXT("no 1420 here"));
  // What you saw, or did, last night, told back wrong: another place, another colour, another hour (AmCallerWrong, S47M1Reach.cpp).
  const FString Wrong=AmCallerWrong();
  TArray<FS47RadioLine> Lines;
  Lines.Add(FS47RadioLine(FString::Printf(TEXT("Earl, I don't want to make trouble, but last night %s. I saw it myself."),*Wrong),TEXT("woman"),TEXT("a caller")));
  Lines.Add(FS47RadioLine(TEXT("Well. Lot of people seeing things this spring.")));
  if(!(*St)->Slot(Lines,M->Story->Clock()))return No(TEXT("not the caller's turn on the program"));
  // M1-REACH-20261121 (audit gap 7): tuned in to 1420 when she calls, it is a night record: what she said, and when.
  if(S47M1::Reach())F->RecordEvidence(FString::Printf(TEXT("am_caller_d%d"),F->Day()),AmCallerRecord(S47Hap::ClockText(Clock),Wrong,false));
  if(F->Places){const FString Next=F->Places->NextUnknown(F->Day()*3+Serial);if(!Next.IsEmpty())F->Places->Hear(Next);}
  return true;
 }
 if(Id==TEXT("hood_warm")||Id==TEXT("truck_tracks"))
 {
  FS47Truck* T=M->World->TruckHere();if(!T||bDrive)return No(TEXT("not by the parked truck"));
  const double Gap=FVector2D::Distance(FVector2D(T->Position.X,T->Position.Z),FVector2D(Feet.X,Feet.Z));
  // Its own stamp, set as the player comes back within reach (StepUnease): a minute to come up to it, after twenty away.
  if(!bForced&&(Gap>9||Paced-ReturnedAt>60||ReturnedAway<20*60))return No(TEXT("not back at the truck after a while away"));
  double X=0,Z=0;RoadOfWorld(T->Position,X,Z);
  if(Id==TEXT("truck_tracks"))
  {
   if(!bForced&&(Area!=TEXT("road")||FMath::Abs(X)<20))return No(TEXT("the truck is not out on the sand"));
   if(!Ask(TEXT("truck_tracks")))return No(TEXT("the rhythm says not now"));
   FSite S;S.Kind=TEXT("tracks");S.Title=TEXT("the truck");S.Night=F->Day();S.Serial=Serial+1;S.X=X;S.Z=Z;S.Yaw=T->Rotation.Y;S.Until=Clock+8*3600.;S.bFound=true;
   Sites.RemoveAll([](const FSite& Old){return Old.Kind==TEXT("tracks");});Sites.Add(S);
   F->RecordEvidence(FString::Printf(TEXT("truck_tracks_d%d"),F->Day()),FString::Printf(TEXT("At %s, back at the truck: small bare prints all the way around it, close to the doors. They do not come from anywhere or go anywhere."),*S47Hap::ClockText(Clock)));
   Deed(TEXT("You found small prints all around the truck."));
   return true;
  }
  if(!Ask(TEXT("hood_warm")))return No(TEXT("the rhythm says not now"));
  HoodNight=F->Day();
  // The engine ticking as it cools, as it does just after a drive: the truck has been sitting a good while. D46-20261110 (D46-11):
  // the ticks and the finding are the event's script (Content/Director/Events/hood_warm.json, built in the same), at the point
  // "truck"; its recording "hap:tick" is made here first.
  Synth(TEXT("tick"));
  FS47EventCtx Beats;Beats.Words.Add(TEXT("clock"),S47Hap::ClockText(Clock));Beats.Points.Add(TEXT("truck"),T->Position+FVector(0,1,0));
  S47EventScript::Play(M,TEXT("hood_warm"),Beats);
  Deed(TEXT("You came back to the truck."));
  return true;
 }
 if(Id==TEXT("animals_flee"))
 {
  if(!bOut&&!bForced)return No(TEXT("not out on foot"));
  if(!Ask(TEXT("animals_flee")))return No(TEXT("the rhythm says not now"));
  if(!Prop(TEXT("rabbits")))return No(TEXT("nothing to draw it with"));
  // From behind on one side, past, and away on the other: all one way.
  Arm(TEXT("animals_flee"),7);
  // PLAYTEST-D74-20261115: they come from 22 m back, a few strides off to the side, past six metres in front (about 2.4 s in), and on.
  Now.Dir=(Fwd*.6+Side*.8).GetSafeNormal();Now.At=Feet-Now.Dir*22+Fwd*7;
  return true;
 }
 if(Id==TEXT("car_light"))
 {
  FS47Truck* T=bDrive?M->World->CabTruck():nullptr;const FS47DriveController* D=bDrive?M->World->CabDrive():nullptr;
  if(!T||!D)return No(TEXT("not in the truck"));
  if(!Ask(TEXT("car_light")))return No(TEXT("the rhythm says not now"));
  if(!Prop(TEXT("lander")))return No(TEXT("nothing to draw it with"));
  Arm(TEXT("car_light"),24);Now.bDanger=true;Now.At=D->Pos;Now.Title=TEXT("the road");
  // Met as it comes down over the cab; for as long as it stands there, getting out is getting out under it (StepWatch).
  Now.Watch=Now.Len-1;MeetDanger();
  FS47TroubleOpts O;O.bKey=true;M->World->Trouble.Start(ES47Trouble::Stall,O);
  if(M->Audio)M->Audio->Boom(.5f);
  {FS47EventCtx Stalled;S47EventScript::Play(M,TEXT("car_light"),Stalled);} // N1110-5: the quiet, the hum, the gear and the thoughts are its script's
  return true;
 }
 if(Id==TEXT("dust_devil"))
 {
  if(!bOut&&!bForced)return No(TEXT("not out on foot"));
  if(!Ask(TEXT("dust_devil")))return No(TEXT("the rhythm says not now"));
  if(!Prop(TEXT("devil")))return No(TEXT("nothing to draw it with"));
  const double Off=(FS47NightRhythm::Roll(F->Seed(),int32(Clock/60.),0x44445645u)-.5)*.8,Far=bForced?40:FMath::Clamp(90.*NearK,45.,90.);
  FVector At=Feet+(Fwd*FMath::Cos(Off)+Side*FMath::Sin(Off))*Far;double X=0,Z=0;
  if(!RoadOfWorld(At,X,Z)||!WorldOf(X,Z,At))return No(TEXT("no ground there"));
  Arm(TEXT("dust_devil"),120);Now.At=At;Now.X=X;Now.Z=Z;
  return true;
 }
 if(Id==TEXT("missing_person"))
 {
  if(HasSite(TEXT("missing"))){Why=TEXT("his pickup is still out there");return false;}
  FSpot S=Where(TEXT("missing_person"),Bit(ES47PlaceTrait::Far),Bit(ES47PlaceTrait::Open)|Bit(ES47PlaceTrait::Road)|Bit(ES47PlaceTrait::Wash),Bit(ES47PlaceTrait::Town)|Bit(ES47PlaceTrait::Saro),bForced?0:FMath::Max(250.,500.*NearK),0,1.f,Serial);
  if(!S.bSet)return No(TEXT("nowhere far out"));
  if(!bForced&&!CanHearCb()&&!(M->FieldRadio.IsValid()&&M->FieldRadio->Owned())&&!(LeadNow.bPointed&&LeadNow.Kind==TEXT("missing_person")&&LeadNow.Night==FS47FreeformSession::NightOf(F->Clock())))return No(TEXT("nothing to hear the county on")); // NIGHT-20261110
  if(!Ask(TEXT("missing_person")))return No(TEXT("the rhythm says not now"));
  const double A=FS47NightRhythm::Roll(F->Seed(),F->Day(),0x4d495353u)*2*UE_DOUBLE_PI;
  FSite P;P.Kind=TEXT("missing");P.Place=S.Place;P.Title=S.Title;P.Night=F->Day();P.Serial=Serial+1;P.X=S.X+FMath::Cos(A)*18;P.Z=S.Z+FMath::Sin(A)*18;P.Yaw=A;P.Until=Clock+2*86400.;P.bHeard=true;
  Sites.Add(P);UsedPlace(S.Place,TEXT("missing_person"));
  Tip({TEXT("Breaker one-nine, y'all keep an eye out. My cousin's neighbor never made it home from Magdalena last night. Sixty years old, bad knee."),FString::Printf(TEXT("Blue half-ton. They figure he cut out toward %s. You see it, holler on nine for the county."),*Spoken(S.Title))},TEXT("woman"),
   FString::Printf(TEXT("The county is looking for a man from Magdalena who did not come home: a blue half-ton pickup, last seen headed toward %s."),*Spoken(S.Title)),nullptr,FS47Predecessor::WillAsk(M,FS47Predecessor::AskAt(M,TEXT("missing"),S.Place,true,P.X,P.Z)));
  return true;
 }
 // NIGHT31-PLACES-20261114: the nine at their places (S47NightPlaces.cpp).
 if(PlaceDef(Id))return BeginPlace(Id,bForced,Why);
 if(Id==S47ArcadeWakes::Id)return BeginArcade(bForced,Why); // ARCADE-WAKES-20261122
 Why=TEXT("no such happening");
 return false;
}
bool FS47Happenings::StepMore(double Dt)
{
 auto* F=M->Freeform.Get();
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 const FString& Id=Now.Id;
 US47Audio* A=M->Audio.Get();
 if(Id==TEXT("dogs_hush"))
 {
  // Every dog at once, a few seconds, then all of them stop together.
  if(Now.Age<4.5&&Now.Age>=Now.Yaw&&A)
  {
   Now.Yaw=Now.Age+FMath::FRandRange(.25f,.6f);
   const FVector At=Now.At+FVector(FMath::FRandRange(-40.f,40.f),2,FMath::FRandRange(-40.f,40.f));
   A->Far(FMath::RandBool()?TEXT("dog0"):TEXT("dog1"),At,.3f,FMath::FRandRange(.9f,1.1f));
  }
  if(Now.Stage==0&&Now.Age>=4.5)
  {
   Now.Stage=1;if(A&&A->Night)A->Night->Hush(25,.03,.15,4.);
   F->RecordEvidence(FString::Printf(TEXT("dogs_hush_d%d"),F->Day()),FString::Printf(TEXT("At %s every dog at %s barked at once, and then all of them stopped together, in the middle of it. The crickets stopped after."),*S47Hap::ClockText(Now.Clock),*Now.Title));
   Deed(FString::Printf(TEXT("You listened to the dogs at %s stop."),*Now.Title));
  }
  if(Now.Age>=Now.Len)EndEvent(true);
  return true;
 }
 if(Id==TEXT("phone_empty"))
 {
  if(FProp* P=Prop(TEXT("phone"))){PoseProp(*P,Now.At,0);ShowProp(*P,Now.Stage==0);}
  if(Now.Stage==0&&Now.Age>=Now.Yaw&&A)
  {
   Now.Yaw=Now.Age+4;
   FS47Sound O;O.At=Now.At;O.Gain=.8f;const FS47Play R=A->Sfx(TEXT("phoneRing"),O);
   if(R&&A->Ctx.IsValid()){const double T0=A->Ctx->CurrentTime();R.Gain->Gain.SetValueAtTime(.8f,T0+1.7);R.Gain->Gain.LinearRampToValueAtTime(0,T0+1.85);R.Src->Stop(T0+1.9);}
  }
  if(Now.Age>=Now.Len)EndEvent(Now.Stage>0);
  return true;
 }
 if(Id==TEXT("horizon_figure"))
 {
  const FString Shade=S47Hap::ShadeKind(Now.Variant);
  FProp* P=Prop(Shade);FVector At;
  if(WorldOf(Now.X,Now.Z,At))Now.At=At;
  // M1-WHEREIAM-20261122: from the control room it is seen through glass, so it must stand where a window shows it: while it is unseen
  // and the player looks out of a window with the figure outside that view, it moves (every two seconds at most) onto that line, as far as before.
  if(S47M1::WhereIAm()&&!Now.bSeen&&Now.Stage==0&&Paced>=FigureNudgeAt)
  {
   FigureNudgeAt=Paced+2.;
   const FS47Cam LookCam=FS47Cam::Of(M->Player);
   const FVector Look=FVector(LookCam.Forward.X,0,LookCam.Forward.Z).GetSafeNormal();
   FVector Through=Look;
   if(S47HapTiers::WindowLine(M,Feet,Look,Through))
   {
    const FVector Out=FVector(Now.At.X-Feet.X,0,Now.At.Z-Feet.Z);const double Far=FMath::Max(170.,Out.Size());
    if(Out.Size()<1.||FVector::DotProduct(Out.GetSafeNormal(),Through)<.9)
    {
     FVector NewAt=Feet+Through*Far;double Nx=0,Nz=0;
     if(RoadOfWorld(NewAt,Nx,Nz)&&WorldOf(Nx,Nz,NewAt)){Now.X=Nx;Now.Z=Nz;Now.At=NewAt;UE_LOG(LogS47Happen,Display,TEXT("S47: happening horizon_figure placed in view of the window the player looks out of, %.0f m"),Far);}
    }
   }
  }
  const FVector To=Feet-Now.At;
  if(P){PoseProp(*P,Now.At,FMath::Atan2(To.X,To.Z));ShowProp(*P,Now.Stage==0);}
  // The lamp turned on it is the player's own doing, seen or not; seeing it is seeing it: against the sky on its rise, or lit.
  const bool bLamp=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn&&Seen(Now.At+FVector(0,1,0),400,6);
  const double Away=FVector2D(To.X,To.Z).Size();
  if(!Now.bSeen&&SeenLit(Now.At+FVector(0,1.6,0),260,30,LitGround|LitSky,*Shade))
  {
   Now.bSeen=true;Noticed(TEXT("horizon_figure"),Away,TEXT("sight"));
   // FIX10-9 (→ M3): from inside the building (a control room window) nobody can walk up to it: it stays its while more and is gone,
   // and what was seen is kept with its bearing from SARO.
   Now.bInside=FS47FieldRadio::InSaroBuilding(M);
   if(Now.bInside)Now.Len=FMath::Min(Now.Len,Now.Age+S47Hap::PaneWatchS);
  }
  const bool bPaneGone=Now.bInside&&Now.bSeen&&Now.Age>=Now.Len-1.;
  if(Now.Stage==0&&(bLamp||bPaneGone||Away<(S47HapTiers::GlimpseOnly(Now.Clock,M->Freeform&&M->Freeform->AwayOutdoorsNow())?S47HapTiers::GlimpseGoneAt:90.)))
  {
   Now.Stage=1;Now.Len=Now.Age+1;
   if(Now.bSeen)
   {
    // FIX10-9 (→ M3): seen from inside SARO, its way carries the bearing from the station; the same line goes on the map from SARO
    // (FS47Places, "Day N window", where a truck's line can cross it), and the ground it stood on joins the needle's history (Past:
    // the magnetometer at a place near it will not settle for two nights, a record of OUT ON THE LAND).
    FString Way=DirectionFrom(Feet,Now.At);
    if(Now.bInside)
    {
     double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
     const double Az=S47Hap::Bearing(FS47Places::AzimuthOf(SaroX,SaroZ,Now.X,Now.Z));
     Way=S47Hap::PaneWay(Way,Az);
     const bool bLine=F->Places&&F->Places->AddCarFix(SaroX,SaroZ,Az,FS47Places::WindowTarget,Now.Clock,F->Day());
     Past.Add({Now.X,Now.Z,F->Day()});while(Past.Num()>MostPast)Past.RemoveAt(0);
     if(bLine&&M->UI)M->UI->Toast(FString::Printf(TEXT("Bearing on your map (%s)."),*S47Keys::MapSaid()),5);
     UE_LOG(LogS47Happen,Display,TEXT("S47: happening horizon_figure seen from inside SARO: %.0f degrees, line on the map %d"),Az,bLine);
    }
    // N1110-5: the finding, the gear and the thought are its script's (horizon_figure_gone); the old line only if the script cannot play
    FS47EventCtx Gone;Gone.Words.Add(TEXT("clock"),S47Hap::ClockText(Now.Clock));Gone.Words.Add(TEXT("dir"),Way);
    if(!S47EventScript::Play(M,TEXT("horizon_figure_gone"),Gone))
     F->RecordEvidence(FString::Printf(TEXT("horizon_figure_d%d"),F->Day()),FString::Printf(TEXT("At %s a figure stood on the rise to the %s, a long way off, dead still. Then there was nobody on the rise."),*S47Hap::ClockText(Now.Clock),*Way));
   }
  }
  if(Now.Age>=Now.Len)EndEvent(Now.Stage>0);
  return true;
 }
 // N1110 (N1110-3): the camera moments: what is drawn, for how long, and that it was seen. The script has the rest (S47EventScript).
 if(Id==TEXT("eyes_window")||Id==TEXT("beam_figure")||Id==TEXT("dish_lights"))
 {
  const bool bEyes=Id==TEXT("eyes_window"),bFigure=Id==TEXT("beam_figure");
  // Gone (with the view taken): the eyes while the view is still closed in on them, the figure as the lamp steadies, the lights the moment the view lands.
  const double Lead=bEyes||bFigure?S47Hap::SilenceLead:0.; // N1110: their scripts open with the night going quiet, and the sight comes after
  // PHOTO-OWN-20261120 (S47PhotoOwn.h): with the view left to the player each stands a little longer, the figure the longest.
  const bool bOwnFind=S47PhotoOwn::OwnFind();
  double GoneAt=Lead+S47PhotoOwn::SightSecs(Id,bOwnFind);
  FProp* P=Prop(bEyes?FString(TEXT("eyes")):bFigure?S47Hap::ShadeKind(Now.Variant):FString(TEXT("lander")));
  if(bFigure){FVector Ground;if(WorldOf(Now.X,Now.Z,Ground))Now.At=Ground;}
  const FVector To=Feet-Now.At;
  const double Off=FVector2D(To.X,To.Z).Size();
  const FS47Cam Cam=FS47Cam::Of(M->Player);
  const bool bInView=S47PhotoOwn::InView(Cam.Pos,Cam.Forward,Now.At+FVector(0,bFigure?1.4:0.,0));
  if(bFigure)
  {
   // Stage: 0 before it is drawn, 1 standing, 2 gone, 3 its thought and finding said (beam_figure_gone).
   if(Now.Stage==0&&Now.Age>=Lead)
   {
    Now.Stage=1;
    // The player's own: one step in the gravel where it stands, so that the ear has the way to it (no line, no pointer).
    if(bOwnFind&&A){FS47Sound O;O.At=Now.At+FVector(0,.1,0);O.Gain=.5f;O.Lp=2400;A->Sfx(TEXT("stepGravel2"),O);}
   }
   if(Now.Stage==1)
   {
    // A flash since it began: the album has a new frame, and that frame was lit.
    const FS47Album* Album=M->Night?M->Night->Album.Get():nullptr;
    if(Album&&Now.Dir.Y<0&&Album->Shots().Num()>int32(Now.Dir.X)&&Album->Shots().Last().bFlash)Now.Dir.Y=Now.Age;
    if(bOwnFind&&bInView&&Now.Dir.Z<1){Now.Dir.Z=1;Noticed(Id,Off,TEXT("sight"));}
    if(!bOwnFind&&Now.Dir.Z<1&&Now.Age>=Lead+.5){Now.Dir.Z=1;Noticed(Id,Off,TEXT("sight"));} // (the snap turned the view onto it)
    if(S47PhotoOwn::FigureGone(Now.Age-Lead,Off,Now.Dir.Y>=0?Now.Age-Now.Dir.Y:-1.,bOwnFind))
    {
     Now.Stage=2;Now.Yaw=Now.Age;
     UE_LOG(LogS47Happen,Display,TEXT("S47: happening beam_figure: gone after %.1f s standing, the player %.0f m off, %s%s"),Now.Age-Lead,Off,Now.Dir.Z>=1?TEXT("seen"):TEXT("never in view"),Now.Dir.Y>=0?TEXT(", a flash fired"):TEXT(""));
    }
   }
   // Its thought and finding (beam_figure_gone): the player's own a moment after it went and only if it was in view; with the view
   // taken at 5.4 s as the script had them.
   if(Now.Stage==2&&(bOwnFind?Now.Age>=Now.Yaw+.7:Now.Age>=5.4))
   {
    Now.Stage=3;
    if(!bOwnFind||Now.Dir.Z>=1){FS47EventCtx Gone;Gone.Words.Add(TEXT("clock"),S47Hap::ClockText(Now.Clock>0?Now.Clock:F->Clock()));S47EventScript::Play(M,TEXT("beam_figure_gone"),Gone);}
    if(bOwnFind)Now.Len=FMath::Min(Now.Len,Now.Age+1.5);
   }
   if(P){PoseProp(*P,Now.At,FMath::Atan2(To.X,To.Z));ShowProp(*P,Now.Stage==1);}
   if(Now.Age>=Now.Len)EndEvent(true);
   return true;
  }
  if(P){PoseProp(*P,Now.At,bEyes?FMath::Atan2(To.X,To.Z):0.);ShowProp(*P,Now.Age>=Lead&&Now.Age<GoneAt);}
  // Seen: the eyes are at the pane the player looks out of; the lights with the view taken as the snap lands, and the player's own
  // once they are in view (PHOTO-OWN-20261120). Noticed once.
  if(Now.Stage==0&&Now.Age>=Lead+(bEyes?.4:4.5)&&(bEyes||!bOwnFind||(bInView&&Now.Age<GoneAt))){Now.Stage=1;Noticed(Id,Off,TEXT("sight"));}
  if(Now.Age>=Now.Len)EndEvent(true);
  return true;
 }
 if(Id==TEXT("road_glimpse"))
 {
  // Across from its shoulder to the other in the lights, far ahead (S47RoadGlimpse::CrossX: + toward the driver's right, which is
  // road-local -z's way round: -Now.Yaw), and gone at the far side or once the truck is near, whichever comes first.
  const FString Kind=TEXT("glimpse_")+Now.Variant;
  FProp* P=Prop(Kind);
  // ANCHOR-ROAD-20261203 (S47RoadAnchors, road:county_bend): on its approach to the bend out of sight with its clock still; in its
  // stop on the crown held for the driver's gaze (at most BendStandMaxS; the truck comes on, and GoneWithin ends it as ever). Given
  // up (the truck turned or past, or the wait over): put back AheadM ahead of the truck, or the player on foot, by the heading now.
  S47RoadAnchors::FGlimpseDo BendDo;
  const bool bBendWatch=S47RoadAnchors::GlimpseWatching(Now.Serial);
  if(bBendWatch)
  {
   double Bx=0,Bz=0,Bv=0;const bool bHwy=OnHighway(Bx,Bz,Bv);
   // The way along the highway the truck (or the player) faces now: +1 south, -1 north (as BeginMore measures it, ten metres on).
   double DirNow=Now.Yaw;
   {
    const FS47DriveController* D=Driving()?M->World->CabDrive():nullptr;
    FVector From=PlayerAt(),Ahead=FVector::ZeroVector;
    if(D)Ahead=FVector(-FMath::Sin(D->Heading),0,-FMath::Cos(D->Heading));
    else if(M->Player){const FVector E=M->Player->EyeUE();Ahead=S47Three::ToThree(E+M->Player->ForwardUE()*100.)-S47Three::ToThree(E);Ahead.Y=0;}
    if(!Ahead.IsNearlyZero())
    {
     Ahead=Ahead.GetSafeNormal();DirNow=Ahead.Z<0?-1.:1.;
     double Ax=0,Az=0,Px=0,Pz=0;if(RoadOfWorld(From,Px,Pz)&&RoadOfWorld(From+Ahead*10.,Ax,Az)&&!FMath::IsNearlyEqual(Az,Pz,.5))DirNow=Az<Pz?-1.:1.;
    }
   }
   bool bOn0=false,bStand0=false;S47RoadGlimpse::CrossX(Glimpse,Now.Age,&bOn0,&bStand0);
   BendDo=S47RoadAnchors::StepGlimpse(M,Dt,Now.Serial,bHwy,Bz,DirNow,bStand0);
   if(BendDo.bHold)Now.Age=FMath::Max(0.,Now.Age-Dt);
   if(BendDo.bBack){double Px=0,Pz=0;if(PlayerRoad(Px,Pz)){Now.Yaw=DirNow;Now.Z=Pz+DirNow*Glimpse.AheadM;}}
   // Shown from now: its thought (held back at its start, StartEvent) and the clock its record keeps are this moment's.
   if(BendDo.bShows){Now.Clock=F->Clock();S47Thoughts::Think(M,TEXT("road_glimpse"));}
  }
  const double Right=-Now.Yaw;
  bool bOn=false,bStand=false;
  const double X=S47RoadGlimpse::CrossX(Glimpse,Now.Age,&bOn,&bStand)*Right;
  // SCEN-READABLE-20261121: on its run out it keeps pace with the truck, PaceM ahead (the stop and the bolt stand where it stopped).
  double PaceV=0;
  if(S47RoadGlimpse::Pacing(Glimpse,Now.Age)){double Hx=0,Hz=0;if(OnHighway(Hx,Hz,PaceV))Now.Z=Hz+Now.Yaw*Glimpse.PaceM;}
  FVector At;const bool bHere=WorldOf(X,Now.Z,At);
  if(bHere)Now.At=At;
  const double Away=bHere?AwayFrom(At):1e9;
  const double GoneWithin=Glimpse.PaceM>0?FS47CattleGuard::NearM:S47RoadGlimpse::GoneWithinM;
  const bool bShow=bHere&&bOn&&Now.Stage==0&&Away>GoneWithin&&!BendDo.bHide;
  if(P&&bHere)
  {
   // Facing its way across; the tall one, in its stop on the crown, turned to the lights.
   double Yaw=0;FVector Next;
   if(bStand){const FVector To=PlayerAt()-At;Yaw=FMath::Atan2(To.X,To.Z);}
   else if(WorldOf(X-Glimpse.Side*Right,Now.Z+Now.Yaw*FMath::Abs(PaceV)*S47RoadGlimpse::RunOutSeconds(Glimpse)/S47RoadGlimpse::EdgeM,Next))Yaw=FMath::Atan2(Next.X-At.X,Next.Z-At.Z);
   // (RIG-NORDIC-COSMIC-20261122: on its own rig its steps are its run's, not the drawn bob's)
   PoseProp(*P,At+FVector(0,P->Rig&&P->Rig->Drawn()?0.:S47RoadGlimpse::Bob(Glimpse,Now.Age),0),Yaw);
  }
  if(P)ShowProp(*P,bShow);
  // In the truck's lights (their near throw, or the far reach straight ahead): its far beam, from the lamps, the pair's 2 x 4200 cd
  // (S47Truck PlaceHeadlights) as their cone has it at that bearing, in over 40 to 50 m where the spots themselves end.
  bool bBeam=false;
  const double Head=Glimpse.Body==S47RoadGlimpse::EBody::Low?.5:1.5;
  {
   FS47Truck* T=bShow&&Driving()?M->World->CabTruck():nullptr;
   const FS47DriveController* D=T?M->World->CabDrive():nullptr;
   double Cd=0;FVector Lamp=FVector::ZeroVector,Flat=FVector::ZeroVector;
   if(D)
   {
    const FVector Ahead(-FMath::Sin(D->Heading),0,-FMath::Cos(D->Heading));Flat=FVector(At.X-D->Pos.X,0,At.Z-D->Pos.Z);
    const double Deg=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Ahead,Flat.GetSafeNormal()),-1.,1.)));
    bBeam=M->World->Trouble.Dim>.5&&T->Beam()>.01&&S47RoadGlimpse::InBeam(Flat.Size(),Deg);
    Lamp=T->LocalToWorld(FVector(0,.8435,-2.65));
    if(bBeam)Cd=2.*4200.*T->Beam()*(1.-FMath::SmoothStep(10.,21.,Deg))*(Glimpse.PaceM>0?FMath::SmoothStep(20.,30.,Flat.Size())*FS47CattleGuard::Sheen:FMath::SmoothStep(40.,50.,Flat.Size()));
   }
   if(USpotLightComponent* Sp=P?P->FarBeam.Get():nullptr)
   {
    const bool bLit=Cd>1.;
    if(bLit)
    {
     const FVector Aim=At+FVector(0,Head*.6,0);const double Dist=FMath::Max(1.,(Aim-Lamp).Size());
     // Narrow, onto the body alone (nothing else is on its channel); its reach twice the distance, so the falloff is the lamps'.
     const float Cone=float(FMath::RadiansToDegrees(FMath::Atan(4./Dist)))+1.f;
     Sp->SetWorldLocationAndRotation(S47Three::ToUE(Lamp),(S47Three::ToUE(Aim)-S47Three::ToUE(Lamp)).Rotation());
     Sp->SetOuterConeAngle(Cone);Sp->SetInnerConeAngle(Cone*.75f);Sp->SetAttenuationRadius(float(Dist*200.));Sp->SetIntensity(float(Cd));
    }
    else Sp->SetIntensity(0);
    if(Sp->IsVisible()!=bLit)Sp->SetVisibility(bLit);
   }
   // SCEN-READABLE-20261121: the cattle guard's crossing, its hide catching the lights (an unlit sheen on the body alone).
   if(P)PropSheen(*P,0xffe2b8,Glimpse.PaceM>0&&bShow?float(FS47CattleGuard::SheenGlow*FMath::Clamp(Cd/(2.*4200.*FS47CattleGuard::Sheen),0.,1.)):0.f);
  }
  // Seen: lit by that beam (the shade's near-black stays dark in it), glowing of itself (the Cosmic one), or against the sky, with
  // nothing between.
  // ANCHOR-ROAD-20261203: with the bend's gaze line open the light rule is asked every frame it is shown (the gaze counts only then).
  bool bLitNow=false;
  if(bShow&&(!Now.bSeen||bBendWatch))
  {
   const bool bOwn=(bBeam&&Now.Variant!=TEXT("shadow"))||Now.Variant==TEXT("cosmic");
   bLitNow=SeenLit(At+FVector(0,Head,0),S47RoadGlimpse::BeamFarM+5,32,bOwn?LitOwn:(LitGround|LitSky),*Kind);
   if(bLitNow&&!Now.bSeen){Now.bSeen=true;Noticed(TEXT("road_glimpse"),Away,TEXT("sight"));}
  }
  if(bBendWatch)S47RoadAnchors::WatchGlimpse(M,Dt,Now.Serial,bShow,At,Head,bLitNow);
  if(Now.Stage==0&&!BendDo.bHide&&(!bOn||Away<=GoneWithin))
  {
   Now.Stage=1;Now.Len=FMath::Min(Now.Len,Now.Age+.1);
   S47RoadAnchors::EndGlimpse(Now.Serial); // ANCHOR-ROAD-20261203: its gaze line, if the bend held it
   if(Now.bSeen)
   {
    F->RecordEvidence(FString::Printf(TEXT("road_glimpse_d%d"),F->Day()),S47RoadGlimpse::Record(Glimpse,S47Hap::ClockText(Now.Clock)));
    Deed(S47RoadGlimpse::Deed(Glimpse));
   }
   // Some nights it leaves prints going off the far shoulder, there the next day (StepSites finds them, PlaceSites draws them).
   if(Glimpse.bTracks)
   {
    LeaveRoadTracks(FS47FreeformSession::NightOf(Now.Clock),Now.Serial,Now.Z,-Glimpse.Side*Right,Glimpse.Body==S47RoadGlimpse::EBody::Low);
   }
   UE_LOG(LogS47Happen,Display,TEXT("S47: happening road_glimpse (%s) %s, the truck %.0f m off at the end%s"),*Now.Variant,Now.bSeen?TEXT("seen"):TEXT("not seen"),Away,Glimpse.bTracks?TEXT(", prints left on the shoulder"):TEXT(""));
  }
  if(Now.Age>=Now.Len)EndEvent(Now.bSeen);
  return true;
 }
 if(Id==TEXT("room6_tv"))
 {
  const bool bWindow=Now.Variant==TEXT("window");
  if(FProp* P=Prop(TEXT("tvlight")))
  {
   PoseProp(*P,Now.At,0);ShowProp(*P,true);
   if(!P->Parts.IsEmpty())Room6Card(*P,bWindow);
   // From off the window is bigger and flickers as a screen of snow does, slowly (two swells a second at most): lit enough to read from the road.
   const float Swell=bWindow?float(1.5+.7*FMath::Sin(Now.Age*2.3)+.3*FMath::Sin(Now.Age*1.1+1.)):0.f;
   for(FProp::FLamp& L:P->Lamps)if(UPointLightComponent* Lc=L.L.Get())Lc->SetIntensity(bWindow?L.Lumens*Swell*3.f:L.Lumens*FMath::FRandRange(.4f,1.f));
  }
  if(bWindow&&Now.Stage==0&&SeenLit(Now.At+FVector(0,.5,0),S47M1::Room6Seen()?700:1000,45,LitOwn,TEXT("tvlight")))
  {
   // Room 6's window, lit blue-white and flickering, seen from the road: nothing said, nobody at it.
   Now.Stage=1;Now.bSeen=true;Noticed(TEXT("room6_tv"),AwayFrom(Now.At),TEXT("sight"));
   // ROOM6-FREEFORM-20261122 (A9, s47.motel.Room6): once the player has been in room 6, the record says whose window it is
   F->RecordEvidence(FString::Printf(TEXT("room6_tv_d%d"),F->Day()),FS47Predecessor::Room6WindowRecord(S47Hap::ClockText(F->Clock()),FS47Predecessor::Room6On()&&F->Predecessor.IsValid()&&F->Predecessor->Room6Opened()));
   Deed(TEXT("You saw the window of room 6 flicker from the road."));
  }
  if(Now.Stage==0&&FVector2D::Distance(FVector2D(Now.At.X,Now.At.Z),FVector2D(Feet.X,Feet.Z))<12)
  {
   // The door open a crack, the snow's light on it and its hiss (the room's television): nothing said.
   Now.Stage=1;Noticed(TEXT("room6_tv"),AwayFrom(Now.At),TEXT("sight"));
   F->RecordEvidence(FString::Printf(TEXT("room6_tv_d%d"),F->Day()),FString::Printf(TEXT("At %s the door of room 6 at the motel stood open a crack, the TV inside showing nothing but snow."),*S47Hap::ClockText(F->Clock())));
  }
  if(Now.Age>=Now.Len)EndEvent(Now.Stage>0);
  return true;
 }
 if(Id==TEXT("town_blackout")||Id==TEXT("array_burst"))
 {
  if(Id==TEXT("town_blackout")&&Now.Variant==TEXT("horizon"))return StepGlowOut();
  if(Now.Age>=Now.Len)EndEvent(true);
  return true;
 }
 if(Id==TEXT("animals_flee"))
 {
  // PLAYTEST-D74-20261115: a covey goes up out of the brush ahead first (FS47Animals' quail, their wings heard), then three jackrabbits
  // bound past, all one way, flat out; the thought and the note once they have gone by, not before.
  if(FProp* P=Prop(TEXT("rabbits")))
  {
   const FVector At=Now.At+Now.Dir*(Now.Age*S47Hap::HareSpeed);double X=0,Z=0;FVector Ground=At;
   if(RoadOfWorld(At,X,Z))WorldOf(X,Z,Ground);
   const TArray<S47Hap::FPiece> Spec=S47Hap::RabbitParts();
   for(int32 I=0;I<P->Parts.Num()&&I<Spec.Num();++I)
   {
    const int32 H=I/S47Hap::HarePieces;
    P->Parts[I].At=Spec[I].At+FVector(0,S47Hap::HareHop(Now.Age,H),0);P->Parts[I].Pitch=Spec[I].Pitch+(I%S47Hap::HarePieces<3?S47Hap::HareTilt(Now.Age,H):0.);
   }
   P->bPosed=false;PoseProp(*P,Ground,FMath::Atan2(Now.Dir.X,Now.Dir.Z));ShowProp(*P,Now.Age<6.);
   // each lands with a soft thump, heard near (the falloff takes the far ones)
   if(A)for(int32 H=0;H<S47Hap::Hares;++H)if(S47Hap::HareLanded(Now.Age-Dt,Now.Age,H)&&FVector::Dist(Ground,Feet)<28)
   {FS47Sound O;O.At=Ground;O.Gain=.16f;O.Lp=750;O.Rate=FMath::FRandRange(.9f,1.2f);A->Sfx(TEXT("thudSoft"),O);}
  }
  if(Now.Stage==0&&Now.Age>.3)
  {
   Now.Stage=1;
   FString Why;
   if(M->Animals&&M->Animals->Warn(true,Now.At,0,Why))Now.Variant=TEXT("quail");
   if(A){FS47Sound O;O.At=Now.At+Now.Dir*8;O.Gain=.2f;O.Rate=1.4f;O.Dest=TEXT("outdoor");A->Sfx(TEXT("gust"),O);} // (INDOOR-QUIET-20261120)
  }
  if(Now.Stage==1&&Now.Age>3.6)
  {
   Now.Stage=2;
   F->RecordEvidence(FString::Printf(TEXT("animals_flee_d%d"),F->Day()),FString::Printf(TEXT("At %s%s three jackrabbits went past me all one way, toward the %s, flat out, and not one looked at me."),*S47Hap::ClockText(Now.Clock),Now.Variant==TEXT("quail")?TEXT(" a covey of quail went up out of the brush ahead, and then"):TEXT(""),*DirectionFrom(Feet,Feet+Now.Dir*10)));
   S47Thoughts::Think(M,TEXT("animals_flee"));
  }
  if(Now.Age>=Now.Len)EndEvent(true);
  return true;
 }
 if(Id==TEXT("car_light"))
 {
  // The light stands over where the truck died. Stay in the cab and it goes; get out under it and it comes down (StepWatch: stage 8),
  // or, when the night's rules will not have it, goes up (stage 7).
  FProp* P=Prop(TEXT("lander"));
  if(P){PoseProp(*P,Now.At+FVector(0,38,0),Now.Age*.2);ShowProp(*P,Now.Age<Now.Len-1&&Now.Stage<7);}
  if(Now.Stage<7){M->World->Trouble.Dim=.25;bDimmed=true;}
  if(Now.Age>=Now.Len||Now.Stage>=7)
  {
   M->World->Trouble.Dim=1;bDimmed=false;
   // N1110-5: kept by its script (car_light_end); the old line only if the script cannot play
   const FString Outcome=Now.Stage==0?TEXT(" I stayed in the cab, and after about twenty seconds it went up."):Now.Stage==7?TEXT(" I got out under it, and it went up."):TEXT(" I got out under it.");
   FS47EventCtx Left;Left.Words.Add(TEXT("clock"),S47Hap::ClockText(Now.Clock));Left.Words.Add(TEXT("outcome"),Outcome);
   if(!S47EventScript::Play(M,TEXT("car_light_end"),Left))
    F->RecordEvidence(FString::Printf(TEXT("car_light_d%d"),F->Day()),FString::Printf(TEXT("At %s a white light stood over the truck on the road and the engine died under it.%s"),*S47Hap::ClockText(Now.Clock),*Outcome));
   Deed(Now.Stage==0?TEXT("You sat in the truck under the light and did not get out."):TEXT("You got out of the truck under the light."));
   EndEvent(true);
  }
  return true;
 }
 if(Id==TEXT("dust_devil"))
 {
  FProp* P=Prop(TEXT("devil"));
  if(P){PoseProp(*P,Now.At,Now.Age*2.4);ShowProp(*P,Now.Stage<2);}
  // NIAGARA-PASS-20261116: its dust column, leaning a little as it wanders on the spot
  if(P)if(UNiagaraComponent* Fx=P->Devil.Get();Fx&&Now.Stage<2)S47FxPass::Apply(Fx,S47FxPass::DevilFrame(1,3.2,FVector(FMath::Sin(Now.Age*.3)*150,FMath::Cos(Now.Age*.23)*120,0),S47FxPass::Tier(M)));
  const double Away=FVector2D::Distance(FVector2D(Now.At.X,Now.At.Z),FVector2D(Feet.X,Feet.Z));
  if(Now.Stage==0&&SeenLit(Now.At+FVector(0,3,0),200,20,LitGround|LitSky,TEXT("devil")))
  {
   Now.Stage=1;Noticed(TEXT("dust_devil"),Away,TEXT("sight"));
   F->RecordEvidence(FString::Printf(TEXT("dust_devil_d%d"),F->Day()),FString::Printf(TEXT("At %s a dust devil stood out on the flat to the %s, turning, and did not move. There was no wind at all."),*S47Hap::ClockText(Now.Clock),*DirectionFrom(Feet,Now.At)));
  }
  if(Now.Stage<2&&Away<22){Now.Stage=2;Now.Len=Now.Age+.5;if(A){FS47Sound O;O.At=Now.At;O.Gain=.4f;O.Dest=TEXT("outdoor");A->Sfx(TEXT("gust"),O);}Noticed(TEXT("dust_devil"),Away,TEXT("sound"));}
  if(Now.Age>=Now.Len)EndEvent(Now.Stage>0);
  return true;
 }
 // NIGHT31-PLACES-20261114
 if(PlaceDef(Id))return StepPlace(Dt);
 if(Id==S47ArcadeWakes::Id)return StepArcade(Dt); // ARCADE-WAKES-20261122
 return false;
}
void FS47Happenings::UsePhone()
{
 if(Now.Id!=TEXT("phone_empty")||Now.Stage>0||!M->Freeform)return;
 auto* F=M->Freeform.Get();
 Now.Stage=1;Now.Len=Now.Age+2;
 if(M->Audio){FS47Sound O;O.At=Now.At;O.Gain=.35f;M->Audio->Sfx(M->Audio->Or(TEXT("radio_static"),TEXT("lic:line_hush")),O);}
 Noticed(TEXT("phone_empty"),AwayFrom(Now.At),TEXT("the hand"));
 F->RecordEvidence(FString::Printf(TEXT("phone_empty_d%d"),F->Day()),FString::Printf(TEXT("At %s the phone at %s rang with nobody there to answer it. When I picked it up there was a hiss on the line, a long way off, and nothing else."),*S47Hap::ClockText(F->Clock()),*Now.Title));
 Deed(FString::Printf(TEXT("You picked up the phone at %s."),*Now.Title));
}
// ---------------------------------------------------------------- unease (URO.md, TODO UNEASE-20261108)
int32 FS47Happenings::UneaseCount(){return UE_ARRAY_COUNT(S47Hap::UneaseDefs);}
const TCHAR* FS47Happenings::UneaseId(int32 I){return I>=0&&I<UneaseCount()?S47Hap::UneaseDefs[I].Id:TEXT("");}
const TCHAR* FS47Happenings::UneaseTitle(int32 I){return I>=0&&I<UneaseCount()?S47Hap::UneaseDefs[I].Title:TEXT("");}
void FS47Happenings::PlanUnease(int32 Night)
{
 auto* F=M->Freeform.Get();
 if(UneaseNight!=Night){UneaseNight=Night;UneaseDone.Reset();}
 const int32 Seed=F->Seed();
 // Tonight's order, from the seed: the first two or three are wanted, the rest stand by for where the player is.
 UneasePool.Reset();for(int32 I=0;I<UneaseCount();++I)UneasePool.Add(I);
 // From the seed, and what came in the last three nights at the back: a repeat is a little different each time, and rarer.
 const auto Recent=[this,Night](int32 I){const int32* Last=UneaseLast.Find(I);return Last&&*Last<Night&&*Last>=Night-3;};
 UneasePool.Sort([Seed,Night,&Recent](int32 A,int32 B)
 {
  const bool RA=Recent(A),RB=Recent(B);if(RA!=RB)return !RA;
  return FS47NightRhythm::Roll(Seed,Night,0x55520000u+uint32(A))<FS47NightRhythm::Roll(Seed,Night,0x55520000u+uint32(B));
 });
 const float Many=FS47NightRhythm::Roll(Seed,Night,0x554e5754u);
 // M7, the rhythm review: as many in the first week as in the fourth was flat. One a night in the first week, two in the second,
 // then up to three and four toward the end.
 // UNEASE-20261114 (URO.md): never more than three, two on a calm night (UneaseWantFor).
 UneaseWant=UneaseWantFor(Night,Many,F->QuietNight(Night));
 UneaseAt.Reset();
 // Spread from half past eight to half past five, so they do not all fall in one hour.
 // D45-20261110 (D45-26): the first night's one before midnight, between 22:00 and 23:15 and not on top of the burst
 // (FirstUneaseHour), so that an operator who keeps indoors meets it; the later nights as before.
 if(Night==1&&UneaseWant==1)UneaseAt.Add(FirstUneaseHour(Seed));
 // WEEK-CURVE-20261122: in the first week the evening's and one in SARO's quiet hole (00:00 to 02:00), a calm night's in 23:00 to 01:30
 else if(S47WeekCurve::UneaseHours(Seed,Night,UneaseWant,F->QuietNight(Night),Night==1?FirstUneaseHour(Seed):-1.,UneaseAt)){}
 else for(int32 K=0;K<UneaseWant;++K)UneaseAt.Add(20.5+(K+.2+.6*FS47NightRhythm::Roll(Seed,Night,0x55415400u+uint32(K)))*9./UneaseWant);
 UE_LOG(LogS47Happen,Display,TEXT("S47: unease night %d: %d wanted, first %.2f h, done already %d"),Night,UneaseWant,UneaseAt.Num()?FMath::Fmod(UneaseAt[0],24.):-1.,UneaseDone.Num());
 // UNEASE-WARN-20261117: now and then one of them goes ahead of a real event drawn tonight (DrawUneaseWarn).
 {
  TMap<FString,int32> FromDays;TSet<FString> DoneToday;
  for(const auto& KV:Plan)
  {
   if(M->Rhythm)if(const FS47RhythmEvent* E=M->Rhythm->Data().Find(FName(*KV.Key)))FromDays.Add(KV.Key,E->FromDay);
   if(const int32* Last=LastDays.Find(KV.Key);Last&&*Last==F->Day())DoneToday.Add(KV.Key);
  }
  // Not drawn again on a Continue after tonight's has come (saved "uneaseWarned").
  const float WeekDanger=FS47FreeformSession::DirectionOn()&&M->Rhythm?M->Rhythm->Data().Week(Night).Danger:1.f; // LOOP-DIRECTION-20261120
  UneaseWarn=UneaseWarnedNight==Night?FUneaseWarn():DrawUneaseWarn(Seed,Night,Plan,FromDays,DoneToday,UneaseLast,UneaseOnce,UneaseDone,WeekDanger);UneaseWarnTry=0;bWarnTry=false;
  if(UneaseWarn.IsSet())UE_LOG(LogS47Happen,Display,TEXT("S47: unease night %d: a forewarning of %s (%s) from %s"),Night,*UneaseWarn.Event,
   *S47Hap::ClockText(FMath::Fmod(UneaseWarn.EventAt,24.)*3600.),*S47Hap::ClockText(FMath::Fmod(UneaseWarn.At,24.)*3600.));
 }
}
void FS47Happenings::StepUnease(double Dt)
{
 auto* F=M->Freeform.Get();
 const double Clock=F->Clock();
 // When the last danger began (not right after one), and where the player has been (for the chair, the door, the frost).
 const int32 DangerNow=F->Director?F->Director->DangerTonight():0;
 if(DangerNow>DangerSeen)DangerClock=Clock;
 DangerSeen=DangerNow;
 const bool bDrive=Driving(),bIn=!Outdoors()&&!bDrive;
 const bool bSaroIn=bIn&&M->Web->Area()==TEXT("saro");
 if(!bIn&&!bDrive){if(OutsideSince<0)OutsideSince=Clock;}
 if(FS47Truck* T=M->World->TruckHere();T&&!bDrive)
 {
  const double Far=FVector2D::Distance(FVector2D(T->Position.X,T->Position.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z));
  if(Far>40&&TruckAwaySince<0)TruckAwaySince=Clock;
 }
 if(Uneasy.I>=0)StepUneasy(Dt,NightPace());
 // The chair stays where it was put until the player leaves the control room.
 if(bChairUp&&M->Space!=TEXT("room")){if(FProp* P=FindProp(TEXT("chair")))ShowProp(*P,false);bChairUp=false;}
 const bool bEnteredTruck=bDrive&&!bWasDriving,bEnteredSaro=bSaroIn&&!bWasIndoors;
 const bool bNearTruck=[&]{FS47Truck* T=M->World->TruckHere();return T&&!bDrive&&FVector2D::Distance(FVector2D(T->Position.X,T->Position.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z))<9;}();
 bWasDriving=bDrive;bWasIndoors=bSaroIn;
 // Back within reach of the truck after a while away: its own stamp for the hood and the tracks (BeginMore), not the unease's,
 // and kept whatever the rules (a test of the hood walks away and back).
 if(bNearTruck&&TruckAwaySince>=0){ReturnedAt=Paced;ReturnedAway=Clock-TruckAwaySince;}
 if(bNearTruck)TruckAwaySince=-1;
 if(!F->RulesLive()||F->InTutorial()||UneasePool.IsEmpty())
 {
  if(!bIn)OutsideSince=OutsideSince<0?Clock:OutsideSince;else if(bSaroIn)OutsideSince=-1;
  return;
 }
 const double H=HourOfNight(Clock);
 const bool bSlot=UneaseDone.Num()<FMath::Min(UneaseWant,UneaseMost)&&UneaseAt.IsValidIndex(UneaseDone.Num())&&H>=UneaseAt[UneaseDone.Num()]&&H<29.8;
 FString Why;
 // What waits for a moment: getting into the truck, coming back into SARO after a while out, walking back up to the truck.
 if(bSlot&&Uneasy.I<0)
 {
  if(bEnteredTruck&&!UneaseDone.Contains(14)&&FireUnease(14,false,Why)){}
  else if(bEnteredSaro&&OutsideSince>=0&&Clock-OutsideSince>=600&&!UneaseDone.Contains(11)&&FireUnease(11,false,Why)){}
  else if(!UneaseDone.Contains(12)&&TruckAwaySince>=0&&Clock-TruckAwaySince>=900&&[&]
  {
   // Coming back to it with it in sight: its cab is lit.
   FS47Truck* T=M->World->TruckHere();if(!T||bDrive)return false;
   const double Far=FVector2D::Distance(FVector2D(T->Position.X,T->Position.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z));
   return Far>10&&Far<60&&Seen(T->Position+FVector(0,1.2,0),70,30);
  }()&&FireUnease(12,false,Why)){}
 }
 if(bSaroIn)OutsideSince=-1;
 StepWarnFollow(Clock); // LOOP-DIRECTION-20261120: a forewarning given is followed by something tonight
 // UNEASE-WARN-20261117: tonight's forewarning (UneaseWarnStep): from its hour until five minutes before the event; let go at once
 // when the event has come or gone from the plan, tonight's want is spent, or the gap after the last piece outlasts its window. The
 // night's own (and the floor's unease) wait in the three quarters of an hour before it, so as not to spend it or its gap first.
 {
  const EUneaseWarnStep Ws=UneaseWarnNow(Clock);
  if(Ws==EUneaseWarnStep::LetGo)
  {
   UneaseWarn.bDone=true;
   UE_LOG(LogS47Happen,Display,TEXT("S47: unease forewarning of %s let go (no room left before it, or it has come or gone)"),*UneaseWarn.Event);
  }
  else if(Ws==EUneaseWarnStep::Try&&Uneasy.I<0&&Paced>=UneaseWarnTry)
  {
   UneaseWarnTry=Paced+4;
   const int32 Nt=FS47FreeformSession::NightOf(Clock);
   const double* EvAt=Plan.Find(UneaseWarn.Event);
   if(EvAt&&UneaseWarnRoom(Nt,UneaseWant,UneaseNight==Nt?UneaseDone.Num():0,F->QuietNight(Nt),0,UneaseClock,Clock))
   {
    const double EvHour=*EvAt;
    bWarnTry=true;
    for(const int32 I:UneaseWarn.Pieces)if(!UneaseDone.Contains(I)&&FireUnease(I,false,Why))
    {
     UneaseWarn.bDone=true;UneaseWarnedNight=Nt;
     if(FS47FreeformSession::DirectionOn()){WarnFollowEvent=UneaseWarn.Event;WarnFollowAt=EvHour;WarnFollowNight=Nt;WarnFollowTry=0;} // LOOP-DIRECTION-20261120
     UE_LOG(LogS47Happen,Display,TEXT("S47: unease %d forewarns %s at %s"),I+1,*UneaseWarn.Event,*S47Hap::ClockText(FMath::Fmod(EvHour,24.)*3600.));
     break;
    }
    bWarnTry=false;
   }
  }
  if(UneaseWarnHeld(Ws))return;
 }
 // Otherwise, once its hour has come, the first in tonight's order that fits where the player is, every few seconds until one does.
 if(!bSlot||Uneasy.I>=0||Paced<UneaseTry)return;
 UneaseTry=Paced+4;
 for(const int32 I:UneasePool)
 {
  if(UneaseDone.Contains(I)||I==11||I==12||I==14)continue;
  if(FireUnease(I,false,Why))return;
 }
}
bool FS47Happenings::FireUnease(int32 I,bool bForced,FString& Why)
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->Active()||!M->IsFreeform()||!M->Player||!M->World||!M->Web){Why=TEXT("Freeform only");return false;}
 if(I<0||I>=UneaseCount()){Why=TEXT("no such thing");return false;}
 const FString Id=UneaseId(I);
 const double Clock=F->Clock();
 if(Uneasy.I>=0)EndUneasy();
 if(!bForced)
 {
  if(UneaseDone.Contains(I)){Why=TEXT("already tonight");return false;}
  if(UneaseOnce.Contains(Id)){Why=TEXT("once in a game, and it has been");return false;}
  // UNEASE-20261114 (URO.md): the night's cap, never the same piece two nights running, and a gap after the last one.
  {
   const int32 Nt=FS47FreeformSession::NightOf(Clock);
   if(!UneaseMayCome(Nt,UneaseNight==Nt?UneaseDone.Num():0,F->QuietNight(Nt),UneaseLast.FindRef(I),UneaseClock,Clock,&Why))return false;
  }
  // Never on top of something else, nor a moment after anything began, of this or any other system.
  if(!Now.Id.IsEmpty()){Why=TEXT("something else is on");return false;}
  const double Since=M->Rhythm?Clock-M->Rhythm->LastStart():1e9;
  if(Since<300+300*FS47NightRhythm::Roll(F->Seed(),int32(Clock/600.),0x55475031u)){Why=TEXT("something else began a moment ago");return false;}
  // The strong ones (your name, the note) not before the third week (M7: they were the same from the sixth night as on the last)
  // unless the player has been taken, and only in a quiet stretch.
  if((I==2||I==19)&&FS47FreeformSession::NightOf(Clock)<S47WeekCurve::StrongUneaseFrom(I==2)&&F->TimesTaken()<=0){Why=TEXT("too early in the game for that one");return false;} // (WEEK-CURVE-20261122: your name from week 2)
  if((I==2||I==19)&&Since<20*60){Why=TEXT("not quiet enough for that one");return false;}
  // Not just after a danger, nor on top of one, nor just before their hours begin.
  if(DangerSeen>0&&Clock-DangerClock<20*60){Why=TEXT("too soon after a danger");return false;}
  if(M->Rhythm)
  {
   const FS47RhythmNow N=M->Rhythm->ReadNow();
   if(!N.Busy.IsNone())if(const FS47RhythmEvent* E=M->Rhythm->Data().Find(N.Busy))if(E->Level==ES47RhythmLevel::Danger){Why=TEXT("a danger is on");return false;}
  }
  const int32 Night=FS47FreeformSession::NightOf(Clock);
  const double Start=F->BodyStartHour(Night)+24,H=HourOfNight(Clock);
  if(!F->QuietNight(Night)&&H>Start-.25&&H<Start+.05){Why=TEXT("just before their hours");return false;}
  // Nor in the half hour before a danger drawn tonight.
  // UNEASE-WARN-20261117: save the one a forewarning goes ahead of (and the shapes drawn to the same slot): that is its point.
  const double* WarnAt=bWarnTry?Plan.Find(UneaseWarn.Event):nullptr;
  for(const auto& KV:Plan)if(IsDanger(KV.Key)&&!(WarnAt&&FMath::IsNearlyEqual(KV.Value,*WarnAt,1e-6))&&LastDays.FindRef(KV.Key)!=F->Day()&&H>=KV.Value-.5&&H<KV.Value+.25){Why=TEXT("a danger may be close");return false;}
  if(!MayStart(TEXT("unease"))){Why=TEXT("the rhythm says not now");return false;}
 }
 US47Audio* A=M->Audio.Get();
 const FS47Cam Cam=FS47Cam::Of(M->Player);
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 const FVector Fwd=FVector(Cam.Forward.X,0,Cam.Forward.Z).GetSafeNormal(),Side(-Fwd.Z,0,Fwd.X);
 const bool bDrive=Driving(),bOut=Outdoors()&&!bDrive,bIn=!Outdoors()&&!bDrive,bSaro=M->Web->Area()==TEXT("saro");
 const bool bDark=[&]{const double Hd=S47Hap::HourOf(Clock);return Hd>=19.5||Hd<5.5;}();
 if(!bForced&&!bDark){Why=TEXT("not in the dark");return false;}
 FUneasy U;U.I=I;U.Clock=Clock;U.bForced=bForced;
 const auto Door=[&](double Within,FVector& Out)
 {
  if(F->EventPlaces)if(const FS47EventPlace* P=F->EventPlaces->Nearest(Within,ES47PlaceTrait::Door))if(F->EventPlaces->EntryNow(P->Id,Out))return true;
  if(!bForced)return false;
  Out=Feet-Fwd*3.5;return true;
 };
 const auto No=[&Why](const TCHAR* Text){Why=Text;return false;};
 bool bLasting=false;
 switch(I)
 {
 case 0: // the truck's alarm, out where it is parked: from the truck itself
 {
  FS47Truck* T=M->World->TruckHere();if(!T||bDrive)return No(TEXT("no truck parked here, or you are in it"));
  const double Far=FVector2D::Distance(FVector2D(T->Position.X,T->Position.Z),FVector2D(Feet.X,Feet.Z));
  if(!bForced&&(Far<20||Far>220))return No(TEXT("the truck is too near or too far"));
  if(A){FS47Sound O;O.At=T->Position+FVector(0,1,0);O.Gain=.6f;O.bLoop=true;A->LoopSfx(TEXT("uneaseAlarm"),Synth(TEXT("alarm")),O);}
  U.At=T->Position;U.Len=9;bLasting=true;break;
 }
 case 1: // three knocks
 {
  FVector At;if(!bIn&&!bForced)return No(TEXT("not indoors"));
  if(!Door(25,At))return No(TEXT("no door near"));
  if(A)for(int32 K=0;K<3;++K){FS47Sound O;O.At=At+FVector(0,1.3,0);O.Gain=.7f;O.Rate=1.25f;O.When=.38f*K;O.Lp=2400;A->Sfx(TEXT("thudSoft"),O);}
  break;
 }
 case 2: // your name, once in a game
 {
  if(bDrive&&!bForced)return No(TEXT("in the truck"));
  // A whisper close behind: two breaths of a word. Whether it was your name is yours to say.
  if(A){FS47Sound O;O.At=Cam.Pos-Cam.Forward*1.1+FVector(0,.1,0);O.Gain=.55f;O.When=.3f;A->Sfx(Synth(TEXT("whisper")),O);}
  break;
 }
 case 3: // steps in the gravel that stop when you stop
  if(!bOut&&!bForced)return No(TEXT("not out on foot"));
  U.At=Feet;U.Len=16;U.Next=.6;bLasting=true;break;
 case 4: // a dog a long way off, cut off in the middle of a bark
 {
  if(!bOut&&!bForced)return No(TEXT("not outside"));
  const double Ang=FS47NightRhythm::Roll(F->Seed(),int32(Clock/60.),0x444f4755u)*2*UE_DOUBLE_PI;
  if(A)
  {
   FS47Sound O;O.At=Feet+FVector(FMath::Cos(Ang)*380,2,FMath::Sin(Ang)*380);O.Gain=.5f;
   const FS47Play P=A->Sfx(A->Or(TEXT("dog0"),TEXT("dog1")),O);
   if(P&&A->Ctx.IsValid())P.Src->Stop(A->Ctx->CurrentTime()+.32);
   if(A->Night)A->Night->Hush(8,.05,.2,2.5);
  }
  break;
 }
 case 5: // a tap running
 {
  if(!bIn&&!bForced)return No(TEXT("not indoors"));
  if(!A||!A->Lic(TEXT("pour")).IsValid())return No(TEXT("no sound of running water in this build"));
  FS47Sound O;O.At=Feet+Side*3+FVector(0,1,0);O.Gain=.28f;O.bLoop=true;const FS47Play TapPlay=A->LoopSfx(TEXT("uneaseTap"),TEXT("lic:pour"),O);
  U.Len=22;
  // TOMTEST-20261125: burned in to 10.f seconds stopped on the audio clock as well.
  {
   constexpr float Secs=10.f;
   U.Len=Secs;
   if(TapPlay&&A->Ctx.IsValid()){const double T0=A->Ctx->CurrentTime();TapPlay.Gain->Gain.SetTargetAtTime(0,T0+FMath::Max(.5,double(Secs)-1.2),.35);TapPlay.Src->Stop(T0+Secs+.4);}
  }
  bLasting=true;break;
 }
 case 6: // the radio finds an old song by itself, and goes back
 {
  if(!bDrive)return No(TEXT("not in the truck"));
  // FIRSTHOUR-20261122: on the first night the truck's radio is the first hour's (the burst on it, the farm's answer): no song on it
  if(!bForced&&FirstHourOn()&&FS47FreeformSession::NightOf(Clock)==1)return No(TEXT("the first hour has the radio"));
  // M1 proof 22 Nov (s47.m1.RadioWakes): parked on the highway with the radio off, nothing small could be had in the seat (the road
  // stand's nights 1 and 5 had nothing at all): the set comes on by itself for the song, its dial lit, and goes off after the last crackle.
  const bool bWas=M->CarRadio.IsValid()&&M->CarRadio->bOn,bWake=!bWas&&M->CarRadio.IsValid()&&S47M1::RadioWakes();
  if(!bForced&&!bWas&&!bWake)return No(TEXT("the radio is off"));
  if(bWake&&S47M1::WakeCarRadio(M,7.2))UE_LOG(LogS47Happen,Display,TEXT("S47: unease radio_song: the truck's radio came on by itself")); // (FIRSTHOUR-20261122: factored, S47M1Reach.cpp)
  if(A)
  {
   FS47Sound C;C.Dest=TEXT("radio");C.Gain=.3f;A->Sfx(A->Or(TEXT("radio_crackle_short"),TEXT("alienRadio")),C);
   FS47Sound O;O.Dest=TEXT("radio");O.Gain=.38f;O.When=.4f;O.Dur=6.f;A->Sfx(A->Or(TEXT("bamaCountry"),A->Or(TEXT("bama_country"),TEXT("titleMusic"))),O);
   FS47Sound B=C;B.When=6.5f;A->Sfx(A->Or(TEXT("radio_crackle_short"),TEXT("alienRadio")),B);
  }
  break;
 }
 case 7: // the phone, and breathing on the line
 {
  if(!(bIn&&bSaro)&&!bForced)return No(TEXT("not in SARO"));
  const FS47Obj Ph=M->Web->Obj(TEXT("room.objs.phone"));
  const FVector At=Ph?Ph.WorldPosition():Feet+Side*2+FVector(0,1,0);
  if(A)
  {
   for(const float When:{0.f,3.4f})
   {
    FS47Sound O;O.At=At;O.When=When;const FS47Play R=A->Sfx(TEXT("phoneRing"),O);
    if(R&&A->Ctx.IsValid()){const double T0=A->Ctx->CurrentTime()+When;R.Gain->Gain.SetValueAtTime(1,T0+1.7);R.Gain->Gain.LinearRampToValueAtTime(0,T0+1.85);R.Src->Stop(T0+1.9);}
   }
   FS47Sound L;L.At=At;L.Gain=.35f;L.When=7.f;A->Sfx(A->Or(TEXT("lic:line_hush"),TEXT("thudSoft")),L);
   A->Gasp(8.6f);
  }
  break;
 }
 case 8: // a child laughs, far out in the desert
  if(!bOut&&!bForced)return No(TEXT("not outside"));
  // Far out, thin: something like a laugh, or a bird, or nothing.
  if(A)A->Far(Synth(TEXT("laugh")),Feet+Fwd*420+Side*160,.3f,1.f);
  break;
 case 9: // the hum of the place stops, and the quiet is louder
  if(!bIn&&!bForced)return No(TEXT("not indoors"));
  if(A){FS47Sound O;O.At=Feet+Side*1.5+FVector(0,1,0);O.Gain=.25f;A->Sfx(TEXT("switch"),O);A->HoldRoomTone(.04f,.25f);}
  U.Len=26;bLasting=true;break;
 case 10: // a lit window far off goes out just as you look at it
 {
  if(!bOut&&!bForced)return No(TEXT("not outside"));
  FVector Best=FVector::ZeroVector;double BestDot=.3;
  if(F->EventPlaces)for(const FS47EventPlace& P:F->EventPlaces->All())
  {
   if(!P.Has(ES47PlaceTrait::Window))continue;
   FVector At;if(!F->EventPlaces->AtNow(P.Id,At))continue;
   const FVector To=FVector(At.X-Feet.X,0,At.Z-Feet.Z);const double Far=To.Size();
   if(Far<120||Far>750)continue;
   const double Dot=FVector::DotProduct(To/Far,Fwd);
   if(Dot>BestDot){BestDot=Dot;Best=At;}
  }
  if(Best.IsZero()){if(!bForced)return No(TEXT("no window in sight far off"));Best=Feet+Fwd*180;}
  U.At=Best+FVector(0,1.8,0);U.Yaw=FMath::Atan2(Feet.X-Best.X,Feet.Z-Best.Z);U.Len=240;bLasting=true;
  if(!Prop(TEXT("window")))return No(TEXT("nothing to draw it with"));
  break;
 }
 case 11: // a chair stands somewhere else when you come back in
 {
  if(!(bIn&&bSaro)&&!bForced)return No(TEXT("not back in SARO"));
  FVector At(-.8,0,1.4);
  if(M->Player->Floor){const double Fl=M->Player->Floor(At.X,At.Z);At.Y=FMath::IsFinite(Fl)?Fl:Feet.Y;}else At.Y=Feet.Y;
  FProp* P=Prop(TEXT("chair"));if(!P)return No(TEXT("nothing to draw it with"));
  PoseProp(*P,At,2.3);ShowProp(*P,true);bChairUp=true;
  break;
 }
 case 12: // coming back, the truck's cab is lit, as with a door left open; close to, it goes out with a door's sound
 {
  FS47Truck* T=M->World->TruckHere();if(!T||bDrive)return No(TEXT("no truck parked here"));
  if(!Prop(TEXT("dome")))return No(TEXT("nothing to draw it with"));
  U.At=T->Position;U.Len=150;bLasting=true;break;
 }
 case 13: // the strip of light under the door goes dark a moment, with two steps beyond it
 {
  FVector At;FVector In=FVector::ZeroVector;if(!bIn&&!bForced)return No(TEXT("not indoors"));
  // In the control room, the corridor's door (seen 8 November: the east door leads out into the dark, with no light behind it):
  // the room's edge nearest the door's zone, and inward from it.
  const FS47Area RoomBox=bSaro?M->Web->Rect(TEXT("room.bounds")):FS47Area(),DoorZone=bSaro?M->Web->Rect(TEXT("annex.zone.southDoor")):FS47Area();
  if(RoomBox.bValid&&DoorZone.bValid)
  {
   const double Mx=FMath::Clamp((DoorZone.MinX+DoorZone.MaxX)*.5,RoomBox.MinX,RoomBox.MaxX),Mz=FMath::Clamp((DoorZone.MinZ+DoorZone.MaxZ)*.5,RoomBox.MinZ,RoomBox.MaxZ);
   const double ToW=Mx-RoomBox.MinX,ToE=RoomBox.MaxX-Mx,ToN=Mz-RoomBox.MinZ,ToS=RoomBox.MaxZ-Mz,Least=FMath::Min(FMath::Min(ToW,ToE),FMath::Min(ToN,ToS));
   In=Least==ToW?FVector(1,0,0):Least==ToE?FVector(-1,0,0):Least==ToN?FVector(0,0,1):FVector(0,0,-1);
   At=FVector(Least==ToW?RoomBox.MinX:Least==ToE?RoomBox.MaxX:Mx,0,Least==ToN?RoomBox.MinZ:Least==ToS?RoomBox.MaxZ:Mz);
  }
  else if(!Door(15,At))return No(TEXT("no door near"));
  if(In.IsZero())In=FVector(Feet.X-At.X,0,Feet.Z-At.Z).GetSafeNormal();
  if(M->Player->Floor){const double Fl=M->Player->Floor(At.X,At.Z);At.Y=FMath::IsFinite(Fl)?Fl:Feet.Y;}else At.Y=Feet.Y;
  if(!Prop(TEXT("strip")))return No(TEXT("nothing to draw it with"));
  // Across the foot of the door, on the room's side of it.
  U.At=At+In*.04;U.Yaw=FMath::Atan2(In.X,In.Z);U.Len=7;bLasting=true;
  if(A)for(int32 K=0;K<2;++K){FS47Sound O;O.At=At-In*.6+FVector(0,.2,0);O.Gain=.14f;O.When=1.f+.55f*K;O.Lp=1400;A->Sfx(K?TEXT("stepConcrete2"):TEXT("stepConcrete1"),O);}
  break;
 }
 case 14: // a handprint in the frost on the inside of the windshield, drawn in the frost itself
 {
  FS47Truck* T=bDrive?M->World->CabTruck():nullptr;if(!T)return No(TEXT("not in the truck"));
  T->SetFrostHand(true);T->SetFrost(.75);
  U.Len=40;bLasting=true;break;
 }
 case 15: // the lamp flickers only when it points at one spot
 {
  if(!bOut&&!bForced)return No(TEXT("not outside"));
  auto* L=M->Night?M->Night->Flashlight.Get():nullptr;if(!L)return No(TEXT("no lamp"));
  if(!L->bOn&&!bForced)return No(TEXT("the lamp is off"));
  if(bForced){L->bHave=true;L->bOn=true;}
  U.At=Feet+(Fwd*FMath::Cos(.6)+Side*FMath::Sin(.6))*14+FVector(0,.3,0);U.Len=150;bLasting=true;break;
 }
 case 16: // the wall clock in the control room stands still for a while
 {
  if(!(bIn&&bSaro)&&!bForced)return No(TEXT("not in SARO"));
  FS47Look* L=M->Inter?M->Inter->Looks.Find(TEXT("clock")):nullptr;if(!L)return No(TEXT("no wall clock here"));
  ClockSay=L->Say;ClockRange=L->Range;bClockHeld=true;
  L->Say=[]{return FString(TEXT("An electric wall clock with a sweep hand. The hand is not moving. No hum."));};
  if(A)A->HoldRoomTone(.5f,.3f);
  U.Len=60;bLasting=true;break;
 }
 case 17: // a figure on the next photograph, where there was none
 {
  FS47Album* Al=M->Night?M->Night->Album.Get():nullptr;if(!Al||Al->Left()<=0)return No(TEXT("no film left to keep it"));
  if(Al->Data.Ghosts>=2)return No(TEXT("the film has had its two already"));
  // Tonight's next photograph only (PlanTonight lets it go at the next night).
  Al->bForceGhost=true;GhostNight=FS47FreeformSession::NightOf(Clock);
  break;
 }
 case 18: // the mirror shows the back a moment too early
 {
  FS47Truck* T=bDrive?M->World->CabTruck():nullptr;if(!T)return No(TEXT("not in the truck"));
  if(Now.Id==TEXT("hitchhiker"))return No(TEXT("she is on the road"));
  if(!Prop(TEXT("hitcher")))return No(TEXT("no figure for it"));
  U.Len=.7;bLasting=true;break;
 }
 case 19: // a note on the desk in your own hand, once in a game
 {
  if(!(bIn&&bSaro)&&!bForced)return No(TEXT("not in SARO"));
  if(!bForced&&FVector2D::Distance(FVector2D(Feet.X,Feet.Z),FVector2D(2.05,2.19))>6)return No(TEXT("not at the desk"));
  if(!M->UI)return No(TEXT("no screen"));
  static const TCHAR* const Notes[]={TEXT("Ten past two. Don't go to the window."),TEXT("Don't count them again. There are as many as there were."),TEXT("Leave the hall light on tonight.")};
  const FString Note=Notes[int32(FS47NightRhythm::Roll(F->Seed(),1,0x4e4f5445u)*3)%3];
  // In the same pencil as the player's own marks on the survey sheet (SS47FieldMap), on a torn sheet of paper. Nothing under it.
  const TSharedRef<SWidget> Hand=SNew(SBorder).BorderImage(S47Theme::Box(S47Theme::Css(0xebe3cf))).Padding(FMargin(28,22))
   [SNew(STextBlock).Text(FText::FromString(Note)).Font(S47Theme::Hand(34)).ColorAndOpacity(S47Theme::Css(0x3a3a40,.92f)).AutoWrapText(true)];
  M->UI->Open(S47Kit::Shell(M->UI,TEXT("ON THE DESK"),S47Kit::Col({Hand}),560));
  break;
 }
 case 20: // cattle stand quite still and look at SARO
 {
  if(!bOut&&!bForced)return No(TEXT("not outside"));
  // The ring of cattle owns heads turned one way: this is its one echo, never in a week that had a ring (the text critic).
  const int32* Ring=LastDays.Find(TEXT("cattle_ring"));
  if(!bForced&&(HasSite(TEXT("cattle"))||(Ring&&FS47FreeformSession::NightOf(Clock)-*Ring<7)))return No(TEXT("a ring of cattle this week already"));
  using S47Hap::Bit;
  const FSpot S=Where(TEXT("unease_stare"),0,Bit(ES47PlaceTrait::Farm)|Bit(ES47PlaceTrait::Open),Bit(ES47PlaceTrait::Town)|Bit(ES47PlaceTrait::Saro)|Bit(ES47PlaceTrait::Indoors)|Bit(ES47PlaceTrait::Array),50,280,0.f,uint32(Clock/60.),true);
  double X=0,Z=0;
  if(S.bSet){X=S.X+25;Z=S.Z+10;}
  else{double Px=0,Pz=0;if(!bForced||!PlayerRoad(Px,Pz))return No(TEXT("no open ground near"));X=Px+Fwd.X*22;Z=Pz+Fwd.Z*22;}
  double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
  U.X=X;U.Z=Z;U.Yaw=-FMath::DegreesToRadians(FS47Places::AzimuthOf(X,Z,SaroX,SaroZ));U.Len=240;bLasting=true;
  if(!Prop(TEXT("stare")))return No(TEXT("no cow models"));
  break;
 }
 case 21: // a dead animal in the lane, and the next time you pass it is not there
 {
  double X=0,Z=0,RoadSpeed=0;if(!OnHighway(X,Z,RoadSpeed))return No(TEXT("not on the highway"));
  if(!bForced&&FMath::Abs(RoadSpeed)<8)return No(TEXT("not at speed"));
  const FS47DriveController* D=M->World->CabDrive();const double Dir=-FMath::Cos(D->Heading)<0?-1.:1.;
  U.X=X;U.Z=Z+Dir*160;U.Yaw=FS47NightRhythm::Roll(F->Seed(),int32(Clock),0x5244u)*6.28;U.Dir=FVector(0,0,Dir);U.Len=90;bLasting=true;
  if(!Prop(TEXT("carcass")))return No(TEXT("nothing to draw it with"));
  break;
 }
 case 22: // Caliche's street lamps go out one after another down the street
 {
  double X=0,Z=0;
  const bool bTown=PlayerRoad(X,Z)&&Z>1650&&Z<2550&&FMath::Abs(X)<260&&(M->Web->Area()==TEXT("road")||M->Web->Area()==TEXT("diner"));
  if(!bTown&&!bForced)return No(TEXT("not where the lamps can be seen"));
  FS47Town* T=M->TownLayer?M->TownLayer->Town.Get():nullptr;if(!T)return No(TEXT("no town here"));
  T->LampWave(M->T);
  break;
 }
 case 23: // a car with its lights off behind you, that turns off
 {
  double X=0,Z=0,RoadSpeed=0;if(!OnHighway(X,Z,RoadSpeed))return No(TEXT("not on the highway"));
  if(!bForced&&FMath::Abs(RoadSpeed)<8)return No(TEXT("not at speed"));
  if(!Prop(TEXT("darkcar")))return No(TEXT("no car model"));
  U.Len=26;bLasting=true;break;
 }
 case 24: // every bird near goes up at once
  if(!bOut&&!bForced)return No(TEXT("not outside"));
  if(A)
  {
   // From the brush on both sides and ahead, a moment apart, and up.
   const FString Wings=Synth(TEXT("wings"));
   for(int32 K=0;K<3;++K){FS47Sound O;O.At=Feet+Side*(K==0?-7.:K==1?6.:1.)+Fwd*(K==2?9.:3.)+FVector(0,1.5+K,0);O.Gain=.6f;O.Rate=.92f+.08f*K;O.When=.12f*K;A->Sfx(Wings,O);}
   if(A->Night)A->Night->Hush(14,.05,.3,3.);
  }
  break;
 default:return No(TEXT("no such thing"));
 }
 if(bLasting)Uneasy=U;
 if(!bForced){UneaseDone.AddUnique(I);UneaseLast.Add(I,FS47FreeformSession::NightOf(Clock));UneaseClock=Clock;if(I==2||I==19)UneaseOnce.AddUnique(Id);}
 if(!bForced&&S47M1::UneaseNoticed()){UneaseSerial=++Serial;Noticed(Id,-1,TEXT("unease"),UneaseSerial);} // M1-UNEASENOTICED-20261122
 else Noticed();
 // Counted as a start, and followed by the short rest like anything else (one that lasts, when it is over: EndUneasy).
 if(M->Rhythm){M->Rhythm->Began(TEXT("unease"));if(!bLasting&&!bForced)M->Rhythm->Ended(TEXT("unease"));}
 UE_LOG(LogS47Happen,Display,TEXT("S47: unease %d %s day %d %s in %s%s, %d tonight"),I+1,*Id,F->Day(),*S47Hap::ClockText(Clock),*M->Web->Area(),bForced?TEXT(", F10"):TEXT(""),UneaseDone.Num());
 M->RequestAutosave();
 return true;
}
void FS47Happenings::StepUneasy(double Dt,double Pc)
{
 FUneasy& U=Uneasy;
 U.Age+=Dt*Pc;
 US47Audio* A=M->Audio.Get();
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 switch(U.I)
 {
 case 0: // the alarm sounds from the truck itself (FireUnease) until it stops
  break;
 case 12: // the lit cab: out as the player comes up to it, with a door's sound
 {
  FS47Truck* T=M->World->TruckHere();FProp* P=Prop(TEXT("dome"));
  if(!T||Driving()){U.Len=FMath::Min(U.Len,U.Age);break;}
  const double Far=FVector2D::Distance(FVector2D(T->Position.X,T->Position.Z),FVector2D(Feet.X,Feet.Z));
  if(P){PoseProp(*P,T->LocalToWorld(FVector(0,1.45,-.1)),0);ShowProp(*P,U.Stage==0);}
  if(U.Stage==0&&Far<4.5)
  {
   U.Stage=1;if(P)ShowProp(*P,false);U.Len=FMath::Min(U.Len,U.Age+.5);
   if(A){FS47Sound O;O.At=T->Position+FVector(0,1,0);O.Gain=.35f;A->Sfx(TEXT("doorMetal"),O);}
  }
  break;
 }
 case 13: // the strip under the door: lit, dark between the two steps, lit, then the light beyond goes off
 {
  FProp* P=Prop(TEXT("strip"));if(!P)break;
  PoseProp(*P,U.At,U.Yaw);
  const bool bLit=U.Age<1.05||(U.Age>1.6&&U.Age<5.2);
  ShowProp(*P,bLit);
  if(bLit&&U.Age>4.2)for(FProp::FLamp& L:P->Lamps)if(UPointLightComponent* Lc=L.L.Get())Lc->SetIntensity(L.Lumens*float(FMath::Clamp((5.2-U.Age),0.,1.)));
  break;
 }
 case 3: // a step behind for each of yours, none when you stand
 {
  const double Moved=FVector2D::Distance(FVector2D(Feet.X,Feet.Z),FVector2D(U.At.X,U.At.Z));
  const double Pace=Dt>0?Moved/Dt:0;U.At=Feet;
  if(Pace>.7)
  {
   U.Next-=Dt;
   if(U.Next<=0&&A)
   {
    U.Next=.52;++U.Stage;
    const FVector Fwd=FVector(FMath::Sin(-M->Player->Yaw),0,-FMath::Cos(M->Player->Yaw));
    FS47Sound O;O.At=Feet-Fwd*7+FVector(0,.1,0);O.Gain=.2f;A->Sfx(FString::Printf(TEXT("stepGravel%d"),U.Stage%5),O);
   }
  }
  else U.Next=FMath::Max(U.Next,.2);
  break;
 }
 case 10: // the far window, lit until it is looked at
 {
  FProp* P=Prop(TEXT("window"));if(!P)break;
  if(U.Stage==0){PoseProp(*P,U.At,U.Yaw);ShowProp(*P,true);if(SeenLit(U.At,900,4,LitOwn,TEXT("window"))){U.Next+=Dt;if(U.Next>.4){U.Stage=1;ShowProp(*P,false);U.Len=FMath::Min(U.Len,U.Age+1.);}}else U.Next=0;}
  break;
 }
 case 14: // the frost goes off the glass; out of the truck, it is over at once
  if(!Driving()){U.Len=FMath::Min(U.Len,U.Age);break;}
  if(FS47Truck* T=M->World->CabTruck())T->SetFrost(.75*FMath::Clamp((U.Len-U.Age)/20.,0.,1.));
  break;
 case 15: // the lamp, at one spot
  if(M->Night&&M->Night->Flashlight)M->Night->Flashlight->Flicker(Seen(U.At,40,9)?.85:0.,TEXT("unease"));
  break;
 case 18: // in the truck's bed behind the cab, for a moment, where the mirror sees
  if(FS47Truck* T=M->World->CabTruck())if(FProp* P=Prop(TEXT("hitcher"))){PoseProp(*P,T->LocalToWorld(FVector(.1,.55,1.9)),T->Rotation.Y+UE_DOUBLE_PI);ShowProp(*P,U.Age<.6);}
  break;
 case 20: // they stand and look at SARO
 {
  FVector At;FProp* P=Prop(TEXT("stare"));
  if(P&&WorldOf(U.X,U.Z,At)){PoseProp(*P,At,U.Yaw);ShowProp(*P,FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(Feet.X,Feet.Z))<600);}
  break;
 }
 case 21: // the carcass in the lane until the truck is past it
 {
  FVector At;FProp* P=Prop(TEXT("carcass"));
  if(P&&WorldOf(U.X,U.Z,At)){PoseProp(*P,At,U.Yaw);ShowProp(*P,U.Stage==0);}
  if(const FS47DriveController* D=Driving()?M->World->CabDrive():nullptr)
  {
   double X=0,Z=0;
   if(RoadOfWorld(D->Pos,X,Z)&&(Z-U.Z)*U.Dir.Z>30&&U.Stage==0){U.Stage=1;U.Len=FMath::Min(U.Len,U.Age+1.);}
  }
  break;
 }
 case 23: // the dark car behind, matching speed, until it turns off and is gone
 {
  const FS47DriveController* D=Driving()?M->World->CabDrive():nullptr;FProp* P=Prop(TEXT("darkcar"));
  if(D&&P)
  {
   const FVector Fwd(-FMath::Sin(D->Heading),0,-FMath::Cos(D->Heading)),Side(-Fwd.Z,0,Fwd.X);
   const double Off=U.Age<20?0.:FMath::Square(FMath::Min(1.,(U.Age-20)/3.))*16.;
   FVector At=D->Pos-Fwd*(32+FMath::Max(0.,U.Age-20)*4)+Side*Off;
   if(M->Player->Floor){const double Fl=M->Player->Floor(At.X,At.Z);if(FMath::IsFinite(Fl))At.Y=Fl;}
   PoseProp(*P,At,D->Heading+(U.Age>20?.5:0.));ShowProp(*P,U.Age<24);
  }
  else if(P)ShowProp(*P,false);
  break;
 }
 default:break;
 }
 if(U.Age>=U.Len)EndUneasy();
}
void FS47Happenings::EndUneasy()
{
 const int32 I=Uneasy.I;const bool bForced=Uneasy.bForced;
 Uneasy=FUneasy();
 US47Audio* A=M&&IsValid(M->Audio)?M->Audio.Get():nullptr;
 switch(I)
 {
 case 0:if(A)A->Stop(TEXT("uneaseAlarm"),.05f);break;
 case 5:if(A)A->Stop(TEXT("uneaseTap"),.4f);break;
 case 9:if(A)A->HoldRoomTone(1.f,1.5f);break;
 // Off whichever truck it is on now, in the cab or parked (as S47Away has it), and the hand with it.
 case 14:if(M&&IsValid(M->World))if(FS47Truck* T=M->World->CabTruck()?M->World->CabTruck():M->World->TruckHere()){T->SetFrost(0);T->SetFrostHand(false);}break;
 case 15:if(M&&M->Night&&M->Night->Flashlight)M->Night->Flashlight->Flicker(0,TEXT("unease"));break;
 case 16:
  if(bClockHeld&&M&&M->Inter)if(FS47Look* L=M->Inter->Looks.Find(TEXT("clock"))){L->Say=ClockSay;L->Range=ClockRange;}
  bClockHeld=false;if(A)A->HoldRoomTone(1.f,.6f);break;
 default:break;
 }
 for(const TCHAR* K:{TEXT("window"),TEXT("stare"),TEXT("carcass"),TEXT("darkcar"),TEXT("dome"),TEXT("strip")})if(FProp* P=FindProp(K))ShowProp(*P,false);
 if(I==18&&Now.Id!=TEXT("hitchhiker"))if(FProp* P=FindProp(TEXT("hitcher")))ShowProp(*P,false);
 // The short rest after it, as after anything else (not while the game is stopping).
 if(I>=0&&!bForced&&Life.IsValid()&&M&&M->Rhythm)M->Rhythm->Ended(TEXT("unease"));
}
bool FS47Happenings::DevUnease(int32 I,FString& Why){return FireUnease(I,true,Why);}
bool FS47Happenings::EchoUnease(FString& Why)
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->Active()){Why=TEXT("Freeform only");return false;}
 if(!Now.Id.IsEmpty()){Why=TEXT("something else is on");return false;}
 if(Uneasy.I>=0){Why=TEXT("unease is on already");return false;}
 TArray<int32> Order=UneasePool;for(int32 I=0;I<UneaseCount();++I)Order.AddUnique(I);
 for(const int32 I:Order)
 {
  if(!EchoMayUse(I))continue;
  FString W;
  if(FireUnease(I,true,W)){UE_LOG(LogS47Happen,Display,TEXT("S47: happenings: the take comes back: unease %d (%s)"),I+1,UneaseId(I));return true;}
  Why=W;
 }
 return false;
}
// UNEASE-20261114: URO.md's rules by themselves (FireUnease asks them of every piece but F10's).
int32 FS47Happenings::UneaseWantFor(int32 Night,float Many,bool bCalm)
{
 // WEEK-CURVE-20261122 (S47WeekCurve.h): two a night from the first, rising by the week; the caps as below
 if(S47WeekCurve::On())return FMath::Clamp(S47WeekCurve::UneaseWant(Night,Many,bCalm),1,bCalm?UneaseMostCalm:UneaseMost);
 // M7, the rhythm review: one a night in the first week, two in the second, then more toward the end, never past the cap.
 const int32 Want=1+(Night>=8?1:0)+(Night>=15&&Many>.4f?1:0)+(Night>=22&&Many>.7f?1:0);
 return FMath::Clamp(Want,1,bCalm?UneaseMostCalm:UneaseMost);
}
bool FS47Happenings::UneaseMayCome(int32 Night,int32 DoneTonight,bool bCalm,int32 LastNightOfIt,double LastClock,double Clock,FString* Why)
{
 const auto No=[Why](const TCHAR* Text){if(Why)*Why=Text;return false;};
 if(DoneTonight>=(bCalm?UneaseMostCalm:UneaseMost))return No(TEXT("as many tonight as a night has"));
 if(Night>1&&LastNightOfIt==Night-1)return No(TEXT("it came last night"));
 if(Clock-LastClock<UneaseGapS)return No(TEXT("too soon after the last one"));
 return true;
}
// UNEASE-WARN-20261117: the forewarnings by themselves (PlanUnease draws one, StepUnease tries it).
TArray<int32> FS47Happenings::UneaseWarnRow(const FString& Event)
{
 TArray<int32> Out;
 for(const S47Hap::FUneaseWarnRow& R:S47Hap::UneaseWarnRows)if(Event==R.Event)for(const int32 P:R.Pieces)if(P>=0&&P<UneaseCount())Out.Add(P);
 return Out;
}
FS47Happenings::FUneaseWarn FS47Happenings::DrawUneaseWarn(int32 Seed,int32 Night,const TMap<FString,double>& InPlan,const TMap<FString,int32>& FromDays,
 const TSet<FString>& DoneToday,const TMap<int32,int32>& LastNights,const TArray<FString>& Once,const TArray<int32>& DoneTonight,float WeekDanger)
{
 FUneaseWarn Out;
 if(Night<=1||!(FS47NightRhythm::Roll(Seed,Night,0x55574e31u)<UneaseWarnChance(Night)))return Out;
 // What may be forewarned tonight, in the table's order: drawn, able to come tonight, in the dark with room for the lead before it,
 // and with a piece of its row that may still come (not last night's, not a once-a-game one spent, not tonight's already).
 const double Lead=(UneaseWarnLeadMin+(UneaseWarnLeadMax-UneaseWarnLeadMin)*FS47NightRhythm::Roll(Seed,Night,0x55574e32u))/60.;
 TArray<FUneaseWarn> Can;
 for(const S47Hap::FUneaseWarnRow& R:S47Hap::UneaseWarnRows)
 {
  const double* At=InPlan.Find(R.Event);
  if(!At||*At-Lead<20.||*At>FloorUntil-.25||DoneToday.Contains(R.Event)||FromDays.FindRef(R.Event)>Night)continue;
  if(!(WeekDanger>0.f)&&IsDanger(R.Event))continue; // LOOP-DIRECTION-20261120: no promise of a danger the week cannot have
  FUneaseWarn W;W.Event=R.Event;W.EventAt=*At;W.At=*At-Lead;
  for(const int32 P:UneaseWarnRow(R.Event))
  {
   const int32* Last=LastNights.Find(P);
   if((Last&&*Last==Night-1)||Once.Contains(UneaseId(P))||DoneTonight.Contains(P))continue;
   W.Pieces.Add(P);
  }
  if(W.IsSet())Can.Add(MoveTemp(W));
 }
 if(Can.IsEmpty())return Out;
 return Can[FMath::Min(Can.Num()-1,int32(FS47NightRhythm::Roll(Seed,Night,0x55574e33u)*Can.Num()))];
}
bool FS47Happenings::UneaseWarnRoom(int32 Night,int32 Want,int32 DoneTonight,bool bCalm,int32 LastNightOfIt,double LastClock,double Clock)
{
 return DoneTonight<FMath::Min(Want,UneaseMost)&&UneaseMayCome(Night,DoneTonight,bCalm,LastNightOfIt,LastClock,Clock);
}
FS47Happenings::EUneaseWarnStep FS47Happenings::UneaseWarnStep(bool bPending,double H,double WarnAt,bool bInPlan,double EvAt,bool bCame,bool bSpent,double GapEndsH)
{
 if(!bPending)return EUneaseWarnStep::None;
 const double Last=EvAt-UneaseWarnCloseH;
 if(!bInPlan||bCame||bSpent||H>=Last||GapEndsH>=Last)return EUneaseWarnStep::LetGo;
 if(H<WarnAt-UneaseGapS/3600.)return EUneaseWarnStep::None;
 return H<WarnAt?EUneaseWarnStep::Wait:EUneaseWarnStep::Try;
}
FS47Happenings::EUneaseWarnStep FS47Happenings::UneaseWarnNow(double Clock) const
{
 if(!UneaseWarn.IsSet()||UneaseWarn.bDone||!M||!M->Freeform)return EUneaseWarnStep::None;
 const double H=HourOfNight(Clock);
 const double* EvAt=Plan.Find(UneaseWarn.Event);const int32* EvLast=LastDays.Find(UneaseWarn.Event);
 const bool bCame=(EvLast&&*EvLast==M->Freeform->Day())||Now.Id==UneaseWarn.Event;
 const bool bSpent=UneaseDone.Num()>=FMath::Min(UneaseWant,UneaseMost);
 const double GapEndsH=H+FMath::Max(0.,UneaseClock+UneaseGapS-Clock)/3600.;
 return UneaseWarnStep(true,H,UneaseWarn.At,EvAt!=nullptr,EvAt?*EvAt:0.,bCame,bSpent,GapEndsH);
}
// ---------------------------------------------------------------- the counter (GEIGER-20261108)
bool FS47Happenings::ToggleCounter()
{
 if(!GeigerBuilt()||!M||M->ModalOpen()||Driving())return false;
 // Held up: it stays up. Put away: it stays down, even where it climbs, until it is held up again.
 bGeigerHeld=!bGeigerHeld;bGeigerAway=!bGeigerHeld;
 if(M->Audio){FS47Sound O;O.Gain=.2f;O.Rate=1.3f;M->Audio->Sfx(TEXT("switch"),O);}
 return true;
}
// D45-20261110: for F10 and its sweep, what the ring's coals are doing now, and the ring made older to see them cool.
bool FS47Happenings::DevEmbers(FString& Out) const
{
 const FSite* Ring=nullptr;for(const FSite& S:Sites)if(S.Kind==TEXT("landing"))Ring=&S;
 if(!Ring||!M||!M->Freeform){Out=TEXT("no scorched ring out there");return false;}
 const double After=M->Freeform->Clock()-(Ring->Until-S47Hap::RingLastS);
 const double Hot=S47Hap::EmberHeat(After),SmokeK=S47Hap::SmokeOf(After);
 const FProp* Em=FindProp(TEXT("embers"));
 int32 Fx=0,Puffs=0;
 if(Em){for(const TWeakObjectPtr<UNiagaraComponent>& C:Em->Smoke)if(C.IsValid()&&C->IsActive())++Fx;for(const TWeakObjectPtr<ULocalFogVolumeComponent>& C:Em->Air)if(C.IsValid()&&C->IsVisible())++Puffs;}
 const bool bCrackle=LoopsOn.Contains(FString::Printf(TEXT("hapEmbers%d"),Ring->Serial));
 Out=FString::Printf(TEXT("ring %.1f h old: coals %s at heat %.2f, smoke %.2f (%s), crackle %s"),After/3600.,Em&&Em->bShown?TEXT("shown"):TEXT("not shown"),Hot,SmokeK,
  Em&&!Em->Smoke.IsEmpty()?*FString::Printf(TEXT("Cosmos, %d of %d nests"),Fx,Em->Smoke.Num()):*FString::Printf(TEXT("volumetric wisps, %d puffs up"),Puffs),bCrackle?TEXT("on"):TEXT("off"));
 return Em&&Em->bShown;
}
bool FS47Happenings::DevAgeRing(double Hours)
{
 for(FSite& S:Sites)if(S.Kind==TEXT("landing")){S.Until-=Hours*3600.;return true;}
 return false;
}
// IMPACT-SITE-20261117: the mark as it is this many hours after it came down, whatever the clock has been set to since.
bool FS47Happenings::DevMarkAge(double Hours)
{
 if(!M||!M->Freeform)return false;
 for(FSite& S:Sites)if(S.Kind==TEXT("bigmark")){S.Until=M->Freeform->Clock()+S47ImpactSite::MarkLastS-FMath::Clamp(Hours,0.,160.)*3600.;return true;}
 return false;
}
bool FS47Happenings::GeigerBuilt() const
{
 return bDevGeiger||(M&&M->Freeform&&M->Freeform->Field&&M->Freeform->Field->Workshop().IsBuilt(TEXT("geiger")));
}
FString FS47Happenings::GeigerBench(const US47Main* Main)
{
 return Main&&Main->Freeform&&Main->Freeform->HasKit(TEXT("geiger_tube"))?FString():FString(TEXT("the Geiger-Muller tube from the stores (OPS)"));
}
float FS47Happenings::BodyRead(double Since) const
{
 return S47Geiger::BodyReadAt(Since,bBodyHeld,S47Geiger::BodyKeeps());
}
float FS47Happenings::BodyExcess(double Since) const
{
 FString Which;
 return S47Geiger::Excess(Since,bBodyHeld,S47Geiger::BodyKeeps(),M&&M->Player?BodyPlaces(M->Player->Pos,Which):0.f);
}
float FS47Happenings::StoneTickAt(const FVector& Foot) const
{
 if(!M||!M->Freeform||!M->Freeform->Places||!M->Web)return 0.f;
 const FString Area=M->Web->Area();
 if(Area.IsEmpty()||Area==TEXT("roswell"))return 0.f; // as DoseAt
 double RX=0,RZ=0;
 if(!S47OpenLand::RoadOf(Area,Foot.X,Foot.Z,RX,RZ))return 0.f;
 return M->Freeform->Places->SurveyTick(RX,RZ);
}
float FS47Happenings::StoneTick() const{return M&&M->Player?StoneTickAt(M->Player->Pos):0.f;}
float FS47Happenings::CleanDose() const
{
 return FMath::Max(0.f,Dose-(Survey.SleeveFrom>=0&&M&&M->Freeform?BodyExcess(M->Freeform->Clock()-Survey.SleeveFrom):0.f)-StoneTick());
}
bool FS47Happenings::DevSurveyCopy(FString& OutPlace,FVector2D& OutWorld)
{
 if(!M||!M->Freeform||!M->Freeform->EventPlaces)return false;
 const FS47EventPlace* P=nullptr;
 for(const FS47EventPlace& O:M->Freeform->EventPlaces->All())if(O.Region==TEXT("land")){P=&O;break;}
 if(!P)return false;
 bDevGeiger=true;
 FS47GeigerSurvey::FWalk W;W.Place=P->Id;W.Title=P->Title;W.Night=9;
 for(int32 I=0;I<14;++I)W.Pts.Add(FVector2D(FMath::RoundToDouble((P->X-18.+I*3.1)*10.)/10.,FMath::RoundToDouble((P->Z+4.*FMath::Sin(I*.7))*10.)/10.));
 Survey.KeepWalk(W);
 if(!Survey.EvictedPlace.IsEmpty())S47Hive::DropSurveyWalk(Survey.EvictedPlace);
 if(!S47Hive::PlaceLedger(P->Id))S47Hive::NotePlaceHere(P->Id,9);
 S47Hive::NoteSurveyWalk(P->Id,9);
 OutPlace=P->Id;
 const FVector At=S47OpenLand::FromRoad(TEXT("road"),W.Pts[0].X-4.,W.Pts[0].Y);
 OutWorld=FVector2D(At.X,At.Z);
 return true;
}
float FS47Happenings::BodyPlaces(const FVector& Foot,FString& Which) const
{
 Which.Empty();
 if(!S47Geiger::BodyKeeps()||Survey.SleeveFrom<0||!M||!M->Freeform||!M->Web||M->Web->Area()!=TEXT("saro"))return 0.f;
 const double Clk=M->Freeform->Clock();
 if(Clk<FS47SaroCot::MorningAfter(Survey.SleeveFrom))return 0.f; // the morning after the night it happened
 const float Body=S47Geiger::BodyDose(Clk-Survey.SleeveFrom,true);
 if(Body<.004f)return 0.f;
 float Sum=0;
 const auto Spot=[&](const FVector& At,const TCHAR* Name)
 {
  const double D=FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(Foot.X,Foot.Z));
  const float A=.9f*Body/float(1.+FMath::Square(D/.9));
  Sum+=A;if(D<1.2&&Which.IsEmpty())Which=Name;
 };
 if(const FS47SaroCot* Cot=M->Freeform->Cot.Get();Cot&&Cot->Built())Spot(Cot->Center(),TEXT("cot"));
 if(IsValid(M->Web)){const FVector P=S47Three::ToThree(M->Web->PropLocation(TEXT("opsTerminal")));if(!P.IsZero())Spot(FVector(P.X,P.Y,P.Z+1.1),TEXT("chair"));}
 return Sum;
}
bool FS47Happenings::DevBodyKeeps(double HoursAgo)
{
 if(!M||!M->Freeform)return false;
 bDevGeiger=true;Survey.SleeveFrom=M->Freeform->Clock()-FMath::Max(0.,HoursAgo)*3600.;Survey.SleeveKey.Empty();Survey.SleeveAt=-1;bSleeveSaid=false;BodyLogged.Empty();
 return true;
}
float FS47Happenings::DoseAt(const FVector& Foot,FString& Near,double& NearM) const
{
 float Sum=.015f;Near.Empty();NearM=1e9;
 const FString Area=M&&M->Web?M->Web->Area():FString();
 if(Area.IsEmpty()||Area==TEXT("roswell")||!M->Freeform)return Sum;
 // GEIGER-USE-20261114 (S47GeigerSurvey.h): the land's own background, seeded and low, in place of one number everywhere; the
 // clothes the first hour after coming to; and what a source with the unknown cause left, halving every two days. A transmitter's
 // place reads as the land does, and the station's equipment has nothing outside. Neither of these is ever the nearest thing.
 {
  const FS47FreeformSession* G=M->Freeform.Get();
  double RX=0,RZ=0;
  if(S47OpenLand::RoadOf(Area,Foot.X,Foot.Z,RX,RZ))
  {
   Sum=S47Geiger::Background(G->Seed(),RX,RZ);
   // STRIKE-FIELD-20261116: Tafoya Flat ticks a little over the land round it, more with a storm over it (never what a source leaves)
   if(S47StrikeField::On())Sum+=float(.012*S47StrikeField::FieldK(RX,RZ,250)*(1.+2.*FS47StrikeField::StormK()));
   if(G->Places)Sum+=G->Places->SurveyTick(RX,RZ); // N-70: over a stone laid on a point they measured (the sound only: StoneTick comes off every reading kept)
  }
  if(G->RulesLive())
  {
   if(Survey.SleeveFrom>=0)Sum+=BodyRead(G->Clock()-Survey.SleeveFrom);
   {FString Chair;Sum+=BodyPlaces(Foot,Chair);} // N-64: the OPS chair and the cot, the morning after
   for(const FS47FieldSources::FSource& S:G->FieldSources.All())
   {
    if(S.Cause!=TEXT("unknown")||S.From<0||G->Clock()<S.From)continue;
    const float A=S47Geiger::CauseDose(S.Cause,(G->Clock()-S.From)/3600.);
    if(A<.002f)continue;
    const FVector At=S47OpenLand::FromRoad(Area,S.X,S.Z);
    const double D=FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(Foot.X,Foot.Z));
    Sum+=A/float(1.+FMath::Square(D/6.))+.15f*A/float(1.+FMath::Square(D/50.));
   }
  }
 }
 const auto Add=[&](const FVector& At,float Strength,double R0,const FString& What)
 {
  const double D=FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(Foot.X,Foot.Z));
  Sum+=Strength/float(1.+FMath::Square(D/R0));
  if(D<NearM){NearM=D;Near=What;}
 };
 const auto Road=[&](double X,double Z){return S47OpenLand::FromRoad(Area,X,Z);};
 // Where something came down: hot in the middle of the ring.
 // Hot in the middle, and faint a long way out, so that walking the right way the ticks come faster: it leads to what nobody saw.
 for(const FSite& S:Sites)if(S.Kind==TEXT("landing")&&!S47HapRakedSite(M,S.Place,S.Night)){const FVector At=Road(S.X,S.Z);Add(At,1.1f,5.,FString::Printf(TEXT("landing:%d"),S.Serial));Add(At,.16f,110.,FString::Printf(TEXT("landing:%d"),S.Serial));}
 // The dead cow's ring, a little and a little further out; the truck's warm hood, a little, the night it was warm.
 // GEIGER-USE-20261114 (Tom, point 6): a carcass is a little over background, not a climb: beside it still enough (over .07) to lift
 // the counter by itself as before, never "It's climbing" (.12).
 for(const FSite& S:Sites)if(S.Kind==TEXT("carcass")){const FVector At=Road(S.X,S.Z);Add(At,.065f,5.,TEXT("carcass"));Add(At,.02f,60.,TEXT("carcass"));}
 // SCEN-GRADE-20261122: the four holes on the old grade while they lie: a clear climb over them, back to nothing a few steps off.
 {double Gx=0,Gz=0;if(GradeHoles(Gx,Gz))Add(Road(Gx,Gz),.55f,2.2,TEXT("grade"));}
 {static const FString RhWhat(TEXT("redhill"));FVector RhAt;float RhK=0;if(RedHillSource(RhAt,RhK))Add(RhAt,RhK,FS47RedHill::GeigerR0,RhWhat);} // SCEN-REDHILL-20261122: climbing slowly at the top while it is there, then what it left
 auto* F=M->Freeform.Get();
 if(HoodNight==F->Day()&&M->World)if(FS47Truck* T=M->World->TruckHere())Add(T->Position,.3f,3.,TEXT("hood"));
 // Marks left at a site by a visit, as the magnetometer has them (FS47Places::StepNeedle): in the frame the player stands in.
 // EVIDENCE-DOSSIER slice 2: by who came to them, when a body was out at them (S47Dossier::GeigerFactor; nobody known: as before)
 if(F->FarmSite&&F->FarmSite->Armed()&&!F->FarmSite->Raked())Add(F->FarmSite->Centre(),.35f*S47Dossier::GeigerFactor(S47Dossier::KindOfVisit(F->FarmSite->MarksBy())),8.,FString::Printf(TEXT("marks:%d"),F->Day()));
 // EVIDENCE-DOSSIER slice 2: and a visit's body itself, close by: a little for the small ones, nothing for the crab, a climb for the tall one
 if(F->FarmSite&&F->FarmSite->VisitWantsGround())
 {
  const int32 Who=F->FarmSite->VisitKind();
  const float Of=.3f*S47Dossier::GeigerFactor(S47Dossier::KindOfVisit(Who));
  const FString Visit=FString::Printf(TEXT("visit:%d"),Who);
  if(const TOptional<FVector> BodyEye=F->FarmSite->VisitBodyEye();BodyEye.IsSet())Add(*BodyEye,Of,4.,Visit);
  else if(Who==0&&M->Night&&M->Night->Glimpses)for(const FS47RoswellGroup::FView& One:M->Night->Glimpses->Individuals())Add(One.Pos,Of,4.,Visit);
 }
 // The marks a landing_trace left, where the Director put them (its anchor, in its own scene), while they lie there.
 // Gone over by the military first (S47Visitors::Cleared): nothing there for the counter either.
 if(F->Director&&F->Director->ActiveEvent()==TEXT("landing_trace")&&F->Director->AnchorHere()&&!F->Director->TraceRaked())
 {
  const FVector At=F->Director->EventAnchor();
  Add(At,.45f,5.,FString::Printf(TEXT("trace:%d"),F->Day()));Add(At,.08f,60.,FString::Printf(TEXT("trace:%d"),F->Day()));
 }
 // Places a bearing has pointed at: a little, and steady.
 if(F->Places)for(const FS47Places::FBearing& B:F->Places->Bearings())
 {
  double X=0,Z=0;
  // LOOP-4-20261109: only while the bearing is live: a cold one (cold by noon) gives nothing (FS47Places::Dosed).
  if(FS47Places::Dosed(B,F->Clock())&&F->Places->Spot(B.Target,X,Z))Add(Road(X,Z),.22f,10.,TEXT("place:")+B.Target);
 }
 return FMath::Min(Sum,1.5f);
}
void FS47Happenings::StepGeiger(double Dt)
{
 if(!M||!M->Freeform||!M->Player)return;
 // GEIGER-USE-20261114: coming to from being taken (its record is written at the waking: TimesTaken counts them), whatever is open:
 // the clothes read over background for the hour after (S47Geiger::SleeveDose, in DoseAt). A loaded game only takes the count as it is.
 if(M->Freeform->RulesLive()&&!(M->Freeform->Taken&&M->Freeform->Taken->Busy()))
 {
  if(TakenSeen>=0&&M->Freeform->TimesTaken()>TakenSeen){Survey.SleeveFrom=M->Freeform->Clock();Survey.SleeveHeld=0;Survey.SleeveKey.Empty();Survey.SleeveAt=-1;bSleeveSaid=false;BodyLogged.Empty();}
  TakenSeen=M->Freeform->TimesTaken();
 }
 const bool bCan=GeigerBuilt()&&Dt>0&&!Driving()&&!M->ModalOpen()&&M->Mode==US47Main::EMode::Play&&!M->bPausedByMenu&&!(M->FieldCamera&&M->FieldCamera->bRaised);
 US47Audio* A=M->Audio.Get();
 if(!bCan)
 {
  Dose=0;GeigerUpFor=0;GmMeter=0;GeigerReadFor=0;PoseGeiger(false);
  EndSurvey(); // GEIGER-USE-20261114: in the cab, a menu open: what was walked is noted
  if(bGmRoar&&A)A->Stop(S47Hap::GmRoarKey,.1f);
  bGmRoar=false;return;
 }
 // N-64: held up and still for a moment is held to the body (walking a survey is not)
 {
  const FVector P=M->Player->Pos;
  BodyStill=FVector2D::Distance(FVector2D(P.X,P.Z),FVector2D(BodyLast.X,BodyLast.Z))<Dt*.25?BodyStill+Dt:0.;
  BodyLast=P;bBodyHeld=bGeigerHeld&&BodyStill>=1.5&&!Survey.Active(); // never while a survey is open
 }
 FString What;double NearM=0;
 Dose=DoseAt(M->Player->Pos,What,NearM);
 // A tube on a dry cell: the odd tick at background, a rattle over burnt ground, a roar where it pegs.
 // D45-20261110 (Tom, d45): a real counter's sound in place of a square beep on a steady debt of ticks. The counts in this step are drawn
 // as a Poisson process does them (so many, each at a uniform moment in it: no beat, bunches and gaps), each one a short sharp tick of
 // its own (gmclick0 to 3, a little pitch and level apart). Past GmSingleTop a second only that many are played one by one, picked at
 // random, and the rest is the loop of a dense train of counts (gmroar), louder as the rate climbs: the hiss of a pegged counter.
 const double Cps=S47Hap::GeigerCps(Dose);
 const auto Uniform=[]{return double(FMath::FRand());};
 const int32 Counts=S47Hap::PoissonCount(Cps*Dt,Uniform);
 if(A&&A->Ctx.IsValid())
 {
  const double Keep=FMath::Min(1.,S47Hap::GmSingleTop/FMath::Max(1e-6,Cps));
  int32 Played=0;
  for(int32 I=0;I<Counts&&Played<24;++I)if(Keep>=1.||FMath::FRand()<Keep)
  {
   ++Played;
   static const TCHAR* const Ticks[]={TEXT("gmclick0"),TEXT("gmclick1"),TEXT("gmclick2"),TEXT("gmclick3")};
   S47Hap::GmPlay(A,Synth(Ticks[FMath::RandRange(0,3)]),.16f*FMath::FRandRange(.8f,1.15f),FMath::FRandRange(.95f,1.05f),FMath::FRand()*Dt);
  }
  const float Roar=float(FMath::Clamp((Cps-S47Hap::GmSingleTop)/S47Hap::GmRoarCps,0.,1.));
  if(Roar>.01f)
  {
   if(!bGmRoar){FS47Sound O;O.Gain=0;O.bLoop=true;bGmRoar=A->LoopSfx(S47Hap::GmRoarKey,Synth(TEXT("gmroar")),O).IsValid();}
   if(bGmRoar)A->LoopLevel(S47Hap::GmRoarKey,.22f*Roar,1.f);
  }
  else if(bGmRoar){A->Stop(S47Hap::GmRoarKey,.15f);bGmRoar=false;}
 }
 // The dial: a rate meter, every count kicking it and the kicks draining away through its time constant (GmMeterTau), so that it
 // twitches with the counts themselves at background and stands, trembling, over hot ground. Pegged where the counter pegs.
 GmMeter=GmMeter*FMath::Exp(-Dt/S47Hap::GmMeterTau)+Counts/S47Hap::GmMeterTau;
 const double PegCps=S47Hap::GeigerCps(.85f);
 const float Want=FMath::Clamp(float(FMath::LogX(10.,1.+GmMeter/1.5)/FMath::LogX(10.,1.+PegCps/1.5)),0.f,1.f);
 Needle+=(Want-Needle)*FMath::Min(1.f,float(Dt)*6.f);
 Needle=FMath::Clamp(Needle,0.f,Dose>.85f?1.f:.97f);
 // GEIGER-USE-20261114: the sleeve lifts the counter and says it climbs by itself once a taking; after that only the ground does.
 const float Sleeve=Survey.SleeveFrom>=0?BodyRead(M->Freeform->Clock()-Survey.SleeveFrom):0.f;
 // N-64: the clicks and the needle read the whole Dose; what is kept, paid or said as a level reads it without the body's excess.
 const float Clean=CleanDose(); // (N-70: and without the stones' ticks)
 const float Lifts=bSleeveSaid?Clean-(Survey.SleeveFrom>=0?S47Geiger::SleeveDose(M->Freeform->Clock()-Survey.SleeveFrom):0.f):Clean;
 if((Lifts>.07f&&!bGeigerAway)||bGeigerHeld)GeigerUpFor=4;else GeigerUpFor-=Dt;
 PoseGeiger(GeigerUpFor>0);
 GeigerNoteIn-=Dt;
 // TEXT-CALM-20261115 (Tom, d74: «bare når geigeren er oppe og brukes?»): the clicks and the dial as ever; the words only while the
 // player holds it up, and only when its level climbs (S47TickText). The sleeve's climb lifts it once a taking, said or not.
 // GEAR-EDGE-20261124 (s47.gear.Edge): the built counter says it climbs a fifth sooner (its climb read against a lower mark), and which
 // way the count is stronger: four readings a few steps off, the strongest's way in words. 0: as before.
 const double Sooner=S47GearEdge::Frac(TEXT("geiger_tube"));
 GeigerLevel=S47TickText::CounterLevel(Sooner>0?Lifts/float(1.-Sooner):Lifts,Clean,GeigerLevel);
 if(GeigerLevel>0&&Sleeve>0&&Clean-S47Geiger::SleeveDose(M->Freeform->Clock()-Survey.SleeveFrom)<=.12f)bSleeveSaid=true;
 if(S47TickText::CounterSays(bGeigerHeld,GeigerLevel,GeigerSaid)&&M->UI)
 {
  FString Way;
  if(Sooner>0&&GeigerLevel==1)
  {
   const FVector Foot=M->Player->Pos;float Top=Dose-StoneTick();FVector Best=Foot;FString Near2;double NearM2=0;
   for(const FVector& Step:{FVector(6,0,0),FVector(-6,0,0),FVector(0,0,6),FVector(0,0,-6)})
    if(const float D=DoseAt(Foot+Step,Near2,NearM2)-StoneTickAt(Foot+Step);D>Top*1.05f){Top=D;Best=Foot+Step;}
   if(Best!=Foot)Way=FString::Printf(TEXT(" Stronger to the %s."),*S47GearEdge::WayWord(Foot,Best));
  }
  M->UI->Toast(GeigerLevel>=2?FString(TEXT("COUNTER / Pegged.")):FString(TEXT("COUNTER / It's climbing."))+Way,3);
 }
 auto* F=M->Freeform.Get();
 StepSurvey(Dt); // GEIGER-USE-20261114
 // EVIDENCE-DOSSIER slice 2: out and ticking (held up, or up on its own as it climbs), close to what came (its marks, or itself) for a
 // few seconds: what the counter made of it is that one's GEIGER, nothing as much as a climb. The marks' night is the visit's.
 {
  S47Dossier::EKind Read=S47Dossier::EKind::None;int32 ReadNight=0;FString ReadKey;
  if(What.StartsWith(TEXT("marks:"))&&F->FarmSite&&F->FarmSite->MarksBy()>=0){Read=S47Dossier::KindOfVisit(F->FarmSite->MarksBy());ReadNight=F->FarmSite->MarksByNight();ReadKey=FString::Printf(TEXT("geiger_read_marks_d%d"),ReadNight);}
  else if(What.StartsWith(TEXT("visit:"))){Read=S47Dossier::KindOfVisit(FCString::Atoi(*What.RightChop(6)));ReadNight=FS47FreeformSession::NightOf(F->Clock());ReadKey=FString::Printf(TEXT("geiger_read_visit_d%d"),ReadNight);}
  const bool bOut=GeigerUpFor>0||bGeigerHeld;
  GeigerReadFor=Read!=S47Dossier::EKind::None&&bOut&&NearM<=S47Dossier::GeigerNearM?GeigerReadFor+Dt:0.;
  if(Read!=S47Dossier::EKind::None&&S47Dossier::GeigerReads(bOut,NearM,GeigerReadFor)&&!F->Unknowns.HasTag(ReadKey))F->TagEvidence(ReadKey,Read,S47Dossier::EType::Geiger,ReadNight);
 }
 // What it has read is kept, once each.
 if(Clean<.5f||What.IsEmpty())return;
 FString Key,Page;
 if(What.StartsWith(TEXT("landing:")))
 {
  const int32 N=FCString::Atoi(*What.RightChop(8));const FSite* Ring=nullptr;for(const FSite& X:Sites)if(X.Serial==N)Ring=&X;
  Key=FString::Printf(TEXT("geiger_landing_%d"),N);
  Page=FString::Printf(TEXT("The counter at the scorched ring out by %s: it climbs from the edge and pegs in the middle, and a long way out it is still above the odd tick."),Ring?*Ring->Title:TEXT("the land"));
  // Pegged in the ring: a jar of the soil, which Dr. Ward pays for.
  const FString Jar=FString::Printf(TEXT("geiger_sample_%d"),N);
  if(Clean>.85f&&!F->HasFinding(Jar))
  {
   const int32 Paid=F->EarnSide(10,TEXT("geiger jar"));
   F->RecordEvidence(Jar,S47HapPay::JarFound(Paid,Ring?Ring->Title:FString(TEXT("the land"))));
   if(M->UI)M->UI->Toast(S47HapPay::JarToast(Paid),5);
  }
 }
 else if(What.StartsWith(TEXT("marks:"))){Key=TEXT("geiger_")+What.Replace(TEXT(":"),TEXT("_d"));Page=TEXT("The counter over the marks: well above background, highest in the middle of them.");}
 else if(What.StartsWith(TEXT("trace:")))
 {
  const FString Place=F->Director?F->Director->EventPlace():FString();
  const FString Title=Place.IsEmpty()||!F->Director?FString(TEXT("the marked ground")):F->Director->LightPlaceTitle(Place);
  Key=TEXT("geiger_trace_d")+What.RightChop(6);
  Page=FString::Printf(TEXT("The counter over the marks at %s: above background, highest in the middle of them, falling off within a few paces."),*Title);
 }
 else if(What.StartsWith(TEXT("place:")))
 {
  const FString Id=What.RightChop(6);const FS47Places::FDef* D=FS47Places::Def(Id);
  Key=TEXT("geiger_place_")+Id;
  Page=FString::Printf(TEXT("The counter at %s, where a bearing pointed: a little above background, and steady."),D?D->Title:TEXT("a place"));
 }
 if(Key.IsEmpty()||F->HasFinding(Key))return;
 F->RecordEvidence(Key,Page);
 UE_LOG(LogS47Happen,Display,TEXT("S47: counter reads %.2f at %s, %.0f m: kept as %s"),Dose,*What,NearM,*Key);
 M->RequestAutosave();
}
void FS47Happenings::StepSurvey(double Dt)
{
 FS47FreeformSession* F=M&&M->Freeform?M->Freeform.Get():nullptr;
 if(!F||!F->RulesLive()||!M->Web){EndSurvey();return;}
 const double Clk=F->Clock();
 FVector2D Road;
 if(!F->EventPlaces||!F->EventPlaces->PlayerRoad(Road)){EndSurvey();return;}
 FRandomStream Rng=S47HapGeiger::Draw(F->Seed(),Clk,1114);
 // Held to the sleeve in that hour, for a few seconds: one record, and a jar of it can be taken (FS47FreeformSession::TakeSleeveSample).
 if(Survey.SleeveFrom>=0&&Clk-Survey.SleeveFrom>=0&&Clk-Survey.SleeveFrom<S47Geiger::BodyWindow(S47Geiger::BodyKeeps())&&Survey.SleeveKey.IsEmpty()&&bGeigerHeld&&(bBodyHeld||Clk-Survey.SleeveFrom<S47Geiger::SleeveFor))
 {
  Survey.SleeveHeld+=Dt;
  if(Survey.SleeveHeld>=S47Geiger::SleeveHoldS)
  {
   const float Ground=FMath::Max(.005f,Dose-S47Geiger::SleeveDose(Clk-Survey.SleeveFrom)-BodyExcess(Clk-Survey.SleeveFrom)-StoneTick());
   const bool bStation=Survey.StationCpm>0;
   const int32 Read=S47Geiger::Cpm(FMath::Max(0.f,Dose-StoneTick()),Rng,20),Against=bStation?Survey.StationCpm:S47Geiger::Cpm(Ground,Rng,20);
   Survey.SleeveKey=FString::Printf(TEXT("geiger-sleeve-%d-%d"),F->Day(),int32(Clk));Survey.SleeveAt=Clk;
   F->RecordEvidence(Survey.SleeveKey,S47Geiger::SleeveLine(Read,Against,bStation));
   if(M->UI)M->UI->Toast(TEXT("The counter against my sleeve: noted. The sample kit can swab it."),4.f);
   UE_LOG(LogS47Happen,Display,TEXT("S47: counter on the sleeve %.0f s after coming to: %d cpm against %d"),Clk-Survey.SleeveFrom,Read,Against);
   UE_LOG(LogS47Happen,Display,TEXT("S47: geiger: the sleeve over background (%d cpm, %.0f h after)"),Read,(Clk-Survey.SleeveFrom)/3600.);
   M->RequestAutosave();
  }
 }
 else Survey.SleeveHeld=0;
 // At SARO: held up out in the yard for a few seconds, the station's background, once a day.
 if(M->Web->Area()==TEXT("saro"))
 {
  EndSurvey();
  // N-64: held to the OPS chair or the cot the morning after a taking: it reads over the station (said once a taking, per place)
  if(bGeigerHeld&&Survey.SleeveFrom>=0)
  {
   FString Which;const float Over=BodyPlaces(M->Player->Pos,Which);
   if(!Which.IsEmpty()&&!BodyLogged.Contains(Which))
   {
    BodyLogged+=Which+TEXT(";");
    const int32 Read=S47Geiger::Cpm(FMath::Max(0.f,Dose-StoneTick()),Rng,20),Against=Survey.StationCpm>0?Survey.StationCpm:S47Geiger::Cpm(.015f,Rng,20);
    UE_LOG(LogS47Happen,Display,TEXT("S47: geiger: the %s at %s reads over the station (%d cpm against %d, +%.3f, %.0f h after)"),*Which,Which==TEXT("chair")?TEXT("OPS"):TEXT("the station"),Read,Against,Over,(Clk-Survey.SleeveFrom)/3600.);
   }
  }
  if(bGeigerHeld&&!S47SaroSave::InStation(M))
  {
   Survey.StationHeld+=Dt;
   const FString Key=FString::Printf(TEXT("geiger-station-bg.d%d"),F->Day());
   if(Survey.StationHeld>=S47Geiger::StationHoldS&&!F->HasFinding(Key))
   {
    // the yard's own, not the clothes the first hour after coming to
    const float Yard=FMath::Max(.005f,Dose-(Survey.SleeveFrom>=0?S47Geiger::SleeveDose(Clk-Survey.SleeveFrom)+BodyExcess(Clk-Survey.SleeveFrom):0.f)-StoneTick());
    const int32 Read=FMath::Max(1,S47Geiger::Cpm(Yard,Rng,60));
    Survey.StationCpm=Read;Survey.StationAt=Clk;
    F->RecordEvidence(Key,S47Geiger::StationLine(F->Day(),Clk,Read));
    if(M->UI)M->UI->Toast(TEXT("Background at the station: noted. Out there the counter reads against it."),4.f);
    UE_LOG(LogS47Happen,Display,TEXT("S47: station background %d cpm (dose %.3f)"),Read,Dose);
    M->RequestAutosave();
   }
  }
  else Survey.StationHeld=0;
  return;
 }
 Survey.StationHeld=0;
 // Out on the land: held up and walked, a reading every few metres at the place it is nearest.
 if(!bGeigerHeld){EndSurvey();return;}
 const FS47EventPlace* P=F->EventPlaces->NearestTo(Road,S47Geiger::PlaceM);
 if(!P){EndSurvey();return;}
 const int32 Night=FS47FreeformSession::NightOf(Clk);
 if(Survey.Active()&&(Survey.Place()!=P->Id||Survey.Night()!=Night))EndSurvey();
 if(!Survey.Active())Survey.Start(P->Id,P->Title,P->X,P->Z,Night);
 if(Survey.Log(Road.X,Road.Y,S47Geiger::Cpm(CleanDose(),Rng,15),Clk)&&Survey.Full())EndSurvey();
}
void FS47Happenings::EndSurvey()
{
 if(!Survey.Active())return;
 FS47FreeformSession* F=M&&M->Freeform?M->Freeform.Get():nullptr;
 if(!F||!M->Web){Survey.Drop();return;}
 // What the line may name: the truck, the place's way in, the other places about it.
 TArray<FS47GeigerSurvey::FMark> Marks;
 const FString Area=M->Web->Area();
 if(M->World)if(FS47Truck* T=M->World->TruckHere()){double RX=0,RZ=0;if(S47OpenLand::RoadOf(Area,T->Position.X,T->Position.Z,RX,RZ))Marks.Add({TEXT("the truck"),RX,RZ});}
 if(F->EventPlaces)if(const FS47EventPlace* P=F->EventPlaces->Find(Survey.Place()))
 {
  if(FVector2D::Distance(FVector2D(P->EntryX,P->EntryZ),FVector2D(P->X,P->Z))>3)Marks.Add({TEXT("the way in"),P->EntryX,P->EntryZ});
  for(const FS47EventPlace& O:F->EventPlaces->All())if(O.Id!=P->Id&&FVector2D::Distance(FVector2D(O.X,O.Z),FVector2D(P->X,P->Z))<700)Marks.Add({O.Title,O.X,O.Z});
 }
 const FString Place=Survey.Place();const int32 Night=Survey.Night();const int32 N=Survey.Count();
 FS47GeigerSurvey::FHot Hot;
 const FString Line=Survey.Close(Survey.StationCpm,Marks,&Hot,S47Hive::SurveyCopyOn());
 // N-70: the walk is kept (the hive notes that this place has one) and what it pushed out of the six is let go
 if(!Survey.LastWalkPlace.IsEmpty())S47Hive::NoteSurveyWalk(Survey.LastWalkPlace,Survey.LastWalkNight);
 if(!Survey.EvictedPlace.IsEmpty())S47Hive::DropSurveyWalk(Survey.EvictedPlace);
 if(Line.IsEmpty())return;
 FString Key=FString::Printf(TEXT("geiger-survey.%s.n%d"),*Place,Night);
 for(int32 K=2;K<=5&&F->HasFinding(Key);++K)Key=FString::Printf(TEXT("geiger-survey.%s.n%d.%d"),*Place,Night,K);
 if(F->HasFinding(Key))return;
 F->RecordEvidence(Key,Line);
 if(!Hot.Place.IsEmpty()){Hot.Key=Key;Survey.Keep(Hot);}
 // FELT-0212 (s47.field.Questions): a hotspot is the counter's WHERE for the source there, paid once as the needle's fix is
 bool bSaid=false;
 if(!Hot.Place.IsEmpty()&&S47FieldQuestions::On()&&F->SourcesLive())
  if(const FString Src=F->FieldSources.Near(Night,Hot.X,Hot.Z);!Src.IsEmpty()&&!F->FieldPay.Has(Src,TEXT("survey"))) // surveyed and paid before: the plain line, no "paid before"
  {
   FS47FreeformSession::EFieldPay Why=FS47FreeformSession::EFieldPay::Paid;
   const int32 Paid=F->EarnFieldFor(S47FieldQuestions::SurveyPay,TEXT("counter survey"),Src,TEXT("survey"),&Why,F->Clock());
   if(M->UI)M->UI->Toast(TEXT("The counter climbed here: the place is on the survey. ")+FS47FreeformSession::FieldPayLine(Paid,Why),4.f);
   UE_LOG(LogS47Happen,Display,TEXT("S47: counter survey hot spot for %s: paid %d"),*Src,Paid);
   bSaid=true;
  }
 if(!bSaid&&M->UI)M->UI->Toast(TEXT("The counter's readings here: noted."),3.f);
 UE_LOG(LogS47Happen,Display,TEXT("S47: counter survey at %s, night %d, %d readings%s: %s"),*Place,Night,N,Hot.Place.IsEmpty()?TEXT(""):*FString::Printf(TEXT(", hot spot %.0f %.0f at %d cpm"),Hot.X,Hot.Z,Hot.Cpm),*Line);
 M->RequestAutosave();
}
bool FS47Happenings::GeigerToJar(int32 Jar,FString& Words)
{
 Words.Reset();
 FS47FreeformSession* F=M&&M->Freeform?M->Freeform.Get():nullptr;
 if(!F||!GeigerBuilt())return false;
 const FS47FieldSamples::FSample* S=F->Samples.Find(Jar);
 if(!S||!S->bIn)return false;
 const double Clk=F->Clock();
 // From what it came from: the source's start where there is one, the jar's own clock otherwise.
 double From=S->At;
 if(const FS47FieldSources::FSource* Src=F->FieldSources.Find(S->SourceId);Src&&Src->From>=0)From=FMath::Min(From,Src->From);
 const bool bHot=Survey.HotNear(S->X,S->Z,S->Night)!=nullptr;
 const float Bench=S47Geiger::Background(F->Seed(),0,0);
 FRandomStream Rng=S47HapGeiger::Draw(F->Seed(),Clk,Jar);
 const int32 Read=S47Geiger::Cpm(Bench+S47Geiger::JarDose(S->Kind,S->Trace,(Clk-From)/3600.,bHot),Rng,60),Own=S47Geiger::Cpm(Bench,Rng,60);
 Words=S47Geiger::BenchLine(FString::Printf(TEXT("jar %d, %s"),Jar,*S47Samples::Label(S->Kind,S->Trace)),F->Day(),Clk,Read,Own);
 F->RecordEvidence(FString::Printf(TEXT("geiger-bench.jar%d.d%d"),Jar,F->Day()),Words);
 UE_LOG(LogS47Happen,Display,TEXT("S47: counter to jar %d at the bench, %.1f h after: %d cpm, bench %d"),Jar,(Clk-From)/3600.,Read,Own);
 return true;
}
bool FS47Happenings::GeigerToFragment(FString& Words)
{
 Words.Reset();
 FS47FreeformSession* F=M&&M->Freeform?M->Freeform.Get():nullptr;
 if(!F||!GeigerBuilt()||!F->Field||F->Field->InventoryCount(TEXT("fragment"))+F->Field->InventoryCount(TEXT("archived_fragment"))<=0)return false;
 const double Clk=F->Clock();
 // When it came out of the ground is not known: what it reads the first time is its own, and it falls from there as the unknown does.
 if(Survey.FragFrom<0){FRandomStream First=S47HapGeiger::Draw(F->Seed(),0,4711);Survey.FragA=.10f+.06f*First.FRand();Survey.FragFrom=Clk;}
 const float Bench=S47Geiger::Background(F->Seed(),0,0);
 FRandomStream Rng=S47HapGeiger::Draw(F->Seed(),Clk,99);
 const int32 Read=S47Geiger::Cpm(Bench+Survey.FragA*S47Geiger::Decay((Clk-Survey.FragFrom)/3600.),Rng,60),Own=S47Geiger::Cpm(Bench,Rng,60);
 Words=S47Geiger::BenchLine(TEXT("the field fragment"),F->Day(),Clk,Read,Own);
 F->RecordEvidence(FString::Printf(TEXT("geiger-bench.fragment.d%d"),F->Day()),Words);
 M->RequestAutosave();
 return true;
}
FString FS47Happenings::GeigerJarNote(int32 Jar)
{
 FS47FreeformSession* F=M&&M->Freeform?M->Freeform.Get():nullptr;
 if(!F)return FString();
 const FS47FieldSamples::FSample* S=F->Samples.Find(Jar);
 const FS47GeigerSurvey::FHot* H=S?Survey.HotNear(S->X,S->Z,S->Night):nullptr;
 if(!H)return FString();
 const FString Line=S47Geiger::HotJarLine(Jar,H->Title,S47Geiger::JarDose(S->Kind,S->Trace,0,false)>0);
 F->RecordEvidence(FString::Printf(TEXT("sample-hot.jar%d"),Jar),Line);
 return Line;
}
FString FS47Happenings::SleeveRecord(double Clock) const
{
 return !Survey.SleeveKey.IsEmpty()&&Clock>=Survey.SleeveAt&&(S47Geiger::BodyKeeps()?Survey.SleeveFrom>=0&&Clock-Survey.SleeveFrom<S47Geiger::BodyFor:Clock-Survey.SleeveAt<=S47Geiger::SleeveKeep)?Survey.SleeveKey:FString();
}
// Held up low in the view while it climbs: a case, a cream dial with a red end and a needle. Nothing on the HUD. VISIBLE-GEAR-20261114
// (Tom: no hands, the things themselves show): where S47HeldView's table says, on the right; on the left while the right hand holds
// something and the left is free; out of the picture while both are taken or the field camera is raised (it still ticks).
void FS47Happenings::PoseGeiger(bool bShow)
{
 if(!M||!M->Player||!IsValid(M->Web.Get()))return;
 FProp* P=bShow?Prop(TEXT("geiger")):FindProp(TEXT("geiger"));
 bGeigerUp=bShow&&P;
 if(!P)return;
 if(!bShow){ShowProp(*P,false);return;}
 const S47HeldView::ESlot Side=S47HeldView::Resolve(S47HeldView::Gather(M,true)).Geiger;
 if(Side==S47HeldView::ESlot::None){ShowProp(*P,false);return;}
 const FS47Cam Cam=FS47Cam::Of(M->Player);
 FVector Base=S47HeldView::At(Cam,S47HeldView::EGear::Geiger,Side);
 if(!S47HeldView::Fit(M,Cam,Base)){ShowProp(*P,false);return;} // against a wall: back toward the eye, or out of the picture
 const FQuat Q=S47HeldView::Turn(Cam,S47HeldView::EGear::Geiger,Side);
 const int32 Last=P->Parts.Num()-1;
 for(int32 I=0;I<P->Parts.Num();++I)
 {
  FProp::FPart& Pt=P->Parts[I];UStaticMeshComponent* C=Pt.C.Get();if(!IsValid(C))continue;
  FVector Local=Pt.At;FQuat Turn=S47Three::Euler(Pt.Pitch,Pt.Yaw,Pt.Roll,TEXT("YXZ"));
  if(I==Last)
  {
   // The needle, about its pivot low on the dial (its At): full left at nothing, full right where it pegs.
   const double A=FMath::Lerp(1.05,-1.05,double(Needle));
   const FQuat R=S47Three::Euler(0,0,A,TEXT("XYZ"));
   Local=Pt.At+R.RotateVector(FVector(0,Pt.Size.Y*.5,0));Turn=R;
  }
  double E[16];S47Three::Compose(Base+Q.RotateVector(Local),Q*Turn,Pt.Size,E);
  C->SetWorldTransform(S47Three::MatToUE(E));
 }
 ShowProp(*P,true);
}
// ---------------------------------------------------------------- F10
bool FS47Happenings::DevStart(const FString& Id,const FString& Variant,FString& Why)
{
 if(!Ids().Contains(Id)){Why=TEXT("no such happening");return false;}
 const bool bGround=!S47Hap::Background(Id);
 if(bGround&&!Now.Id.IsEmpty())EndEvent(false);
 if(Id==TEXT("cattle_ring"))Sites.RemoveAll([](const FSite& S){return S.Kind==TEXT("cattle");});
 if(Id==TEXT("stranded_rv"))Sites.RemoveAll([](const FSite& S){return S.Kind==TEXT("rv");});
 if(Id==TEXT("cb_stranded"))Sites.RemoveAll([](const FSite& S){return S.Kind==TEXT("truck");});
 if(Id==TEXT("cb_echo")&&Deeds.IsEmpty())Deed(TEXT("You stood out in the yard and looked at the antennas."));
 if(Id==TEXT("landing"))Sites.RemoveAll([](const FSite& S){return S.Kind==TEXT("landing");});
 if(!StartEvent(Id,Variant,true,Why))return false;
 // "ring": what a landing leaves, without waiting for it to come down; its bearing on the map as if it had been seen.
 if(Id==TEXT("landing")&&Variant==TEXT("ring")){Now.bSeen=true;Now.Stage=2;Now.Age=Now.Len;StepLanding(0);}
 return true;
}
bool FS47Happenings::LiveAt(FVector& Out) const
{
 if(Now.Id==TEXT("hitchhiker")||Now.Id==TEXT("humor")||Now.Id==TEXT("landing")||Now.Id==TEXT("big_night"))return WorldOf(Now.X,Now.Z,Out);
 if(Now.Id==TEXT("car_dies")||Now.Id==TEXT("dogs_hush")||Now.Id==TEXT("phone_empty")||Now.Id==TEXT("horizon_figure")||Now.Id==TEXT("room6_tv")||Now.Id==TEXT("dust_devil")||Now.Id==TEXT("car_light")||Now.Id==TEXT("figure_near")||Now.Id==TEXT("road_glimpse")
  ||Now.Id==TEXT("eyes_window")||Now.Id==TEXT("beam_figure")||Now.Id==TEXT("dish_lights")){Out=Now.At;return true;}
 return false;
}
void FS47Happenings::DevClear(bool bSites)
{
 if(!Now.Id.IsEmpty())EndEvent(false);
 S47RoadAnchors::CloseAct(FString()); // ANCHOR-ROAD-20261203: nothing of the road's anchors left holding
 if(bDimmed&&M&&M->World){M->World->Trouble.Dim=1;bDimmed=false;}
 Says.Reset();
 if(bSites)Sites.Reset();
 StopSpineFencePale();N3AwayPrevClock=-1.;
 RedHillStop();if(bRedHillForced&&!bRedHillTest){bRedHillForced=false;RedHillDevPlace.Empty();} // SCEN-REDHILL-20261122: what it drew is put away (drawn again if it is still its night); an F10 line's red light is over with it
 bDriveOutDev=false;
 HideAll();
}
// CLOSE-ENCOUNTERS-20261118 (CE-5, S47CloseEncounter.h): the flashlight (or, SPOTLIGHT-CE5-20261118, the truck spotlight aimed from the cab)
// flashed at lights hanging over a place (the lights over the dishes,
// a landing coming down, seen): two to six flashes, then a pause (SignalGap), are the player's pattern. Asked of the session once (its
// once a night, its hours); when they answer, the lights blink the same count back, dark and bright, then burn on as before.
bool FS47Happenings::LightsSignal(FString* Place) const
{
 const FProp* Lander=FindProp(TEXT("lander"));
 if(!((Now.Id==TEXT("dish_lights")||Now.Id==TEXT("landing"))&&Now.bSeen&&Lander&&Lander->bShown))return false;
 if(Place)*Place=Now.Title.IsEmpty()?FString(TEXT("the lights")):Now.Title;
 return true;
}
void FS47Happenings::StepSignal()
{
 if(!M||!M->Freeform)return;
 FProp* Lander=FindProp(TEXT("lander"));
 if(SignalBack>0)
 {
  if(!Lander||!Lander->bShown){SignalBack=0;return;}
  if(M->T>=SignalNext)
  {
   const bool bDark=SignalBack%2==0;
   PropLamps(*Lander,bDark?.06f:1.45f);
   --SignalBack;SignalNext=M->T+(bDark?.45:.35);
   if(SignalBack==0)PropLamps(*Lander,1.f);
  }
  return;
 }
 // SPOTLIGHT-CE5-20261118: or the truck's hand spotlight, shining from the cab and pointed roughly at the lights (S47CloseEncounter::SpotAims)
 // HEADLIGHT-BLINK-20261122: or the headlights blinked from the cab, the truck pointed at them (FS47Truck::Blink, s47.truck.Blink)
 const FS47Truck* Driven=M->World&&M->World->bDriving?M->World->CabTruck():nullptr;
 if(const int32 Flashes=S47CloseEncounter::SignalStep(Signal,M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn,M->Freeform->TruckLamp.Get(),Now.At,LightsSignal(),M->T,S47CloseEncounter::HeadBlinkOf(Driven,Now.At)))
  if(M->Freeform->AnswerLights(Flashes,Now.Title.IsEmpty()?FString(TEXT("the lights")):Now.Title)){SignalBack=Flashes*2;SignalNext=M->T+1.2;}
}
// ---------------------------------------------------------------- LOOP-DIRECTION-20261120
FS47Happenings::EWarnFollow FS47Happenings::WarnFollowStep(bool bPending,bool bCame,double H,double EvAt)
{
 if(!bPending)return EWarnFollow::None;
 if(bCame||H>=FloorUntil||!FMath::IsFinite(H))return EWarnFollow::Done;
 return H>=EvAt+WarnFollowGraceH?EWarnFollow::Force:EWarnFollow::Wait;
}
const TArray<FString>& FS47Happenings::WarnFollowFallbacks()
{
 // calm, and each seen or heard where the player is (S47HapFloor::Fits): the figure on the rise (on foot, or from SARO's windows),
 // the lights over the dishes (at SARO), the dogs, the rabbits, the cattle in a ring (on foot), the array's burst (in the building)
 static const TArray<FString> Ids={TEXT("horizon_figure"),TEXT("dish_lights"),TEXT("dogs_hush"),TEXT("animals_flee"),TEXT("cattle_ring"),TEXT("array_burst")};
 return Ids;
}
void FS47Happenings::StepWarnFollow(double Clock)
{
 if(WarnFollowEvent.IsEmpty()||!M||!M->Freeform)return;
 auto* F=M->Freeform.Get();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 if(Night!=WarnFollowNight){WarnFollowEvent.Reset();return;}
 const int32* Last=LastDays.Find(WarnFollowEvent);
 const bool bCame=(Last&&*Last==F->Day())||Now.Id==WarnFollowEvent;
 const EWarnFollow Step=WarnFollowStep(true,bCame,HourOfNight(Clock),WarnFollowAt);
 if(Step==EWarnFollow::Done)
 {
  UE_LOG(LogS47Happen,Display,TEXT("S47: forewarning of %s %s"),*WarnFollowEvent,bCame?TEXT("kept: it came"):TEXT("not kept: the night is over"));
  WarnFollowEvent.Reset();return;
 }
 if(Step!=EWarnFollow::Force||Paced<WarnFollowTry||!Now.Id.IsEmpty())return;
 WarnFollowTry=Paced+20;
 // the event itself, loosened as the floor's are; else the first calm thing that will start where the player is
 TArray<FString> Try={WarnFollowEvent};
 for(const FString& Id:WarnFollowFallbacks())if(Id!=WarnFollowEvent)Try.Add(Id);
 TArray<FString> Why;
 for(const FString& Id:Try)
 {
  if(Id!=WarnFollowEvent&&LastDays.FindRef(Id)==F->Day())continue;
  FString No;
  bFloorTry=true;const bool bWent=StartEvent(Id,FString(),false,No);bFloorTry=false;
  if(bWent)
  {
   UE_LOG(LogS47Happen,Display,TEXT("S47: forewarning of %s kept by %s at %s"),*WarnFollowEvent,*Id,*S47Hap::ClockText(Clock));
   WarnFollowEvent.Reset();return;
  }
  Why.Add(Id+TEXT(": ")+No);
 }
 UE_LOG(LogS47Happen,Verbose,TEXT("S47: forewarning of %s waits for something to follow (%s)"),*WarnFollowEvent,*FString::Join(Why,TEXT("; ")));
}
TArray<FString> FS47Happenings::FloorIds()
{
 TArray<FString> Out;
 for(const S47HapFloor::FFit& Fit:S47HapFloor::Fits)Out.AddUnique(Fit.Id);
 for(const S47HapFloor::FFit& Fit:S47HapFloor::DangerFits)Out.AddUnique(Fit.Id);
 for(int32 I=0;I<UneaseCount();++I)Out.AddUnique(UneaseId(I));
 return Out;
}
void FS47Happenings::FloorTraceWords(const FString& Id,const FString& Title,const FString& Where,const FString& Clock,FString& Line,FString& Wake,FString& Label)
{
 // What it was, as the player met it: the wake's sentence, the record's clause and the map's word. Where: "at the Alderete farm,
 // 1.2 miles north-east of SARO" or "at SARO".
 struct FWords{const TCHAR* Id;const TCHAR* Wake;const TCHAR* Seen;const TCHAR* Label;};
 static const FWords Table[]={
  {TEXT("dogs_hush"),TEXT("The dogs at %s barked all at once, then stopped."),TEXT("every dog barked at once, then all of them stopped together"),TEXT("dogs")},
  {TEXT("animals_flee"),TEXT("Jackrabbits went past, all one way, flat out."),TEXT("jackrabbits went past all one way, flat out"),TEXT("rabbits")},
  {TEXT("phone_empty"),TEXT("A phone rang at %s, with nobody there to answer it."),TEXT("a phone rang with nobody there"),TEXT("phone")},
  {TEXT("car_dies"),TEXT("The truck's lights and radio went dead for a moment."),TEXT("the truck's lights and radio went dead for a few seconds"),TEXT("truck dead")},
  {TEXT("cb_stranded"),TEXT("A driver was calling for help on the radio, out by %s."),TEXT("a driver called for help on the radio"),TEXT("CB call")},
  {TEXT("missing_person"),TEXT("The county was on the radio, asking about a missing man."),TEXT("the county asked on the radio about a missing man"),TEXT("missing")},
  {TEXT("array_burst"),TEXT("The array's speaker burst into noise."),TEXT("the array's speaker burst into noise"),TEXT("array")},
  {TEXT("town_blackout"),TEXT("Every light in Caliche went out."),TEXT("every light in town went out"),TEXT("lights out")},
  {TEXT("horizon_figure"),TEXT("Somebody stood on the rise, a long way off."),TEXT("somebody stood on the rise, a long way off, dead still"),TEXT("figure")},
  {TEXT("cattle_ring"),TEXT("Cattle out by %s stood close in a ring."),TEXT("cattle stood close in a ring, heads all one way"),TEXT("cattle")},
  {TEXT("dish_lights"),TEXT("Lights hung over the dishes."),TEXT("lights hung low over the dishes"),TEXT("lights")},
  {TEXT("cinema_film"),TEXT("The Plaza's doors were flickering, after the last show."),TEXT("the Plaza's doors flickered after the last show"),TEXT("cinema")},
  {TEXT("room6_tv"),TEXT("The TV in room 6 at the motel was on, all snow."),TEXT("the TV in room 6 was on, all snow"),TEXT("room 6")},
  {TEXT("bay_door"),TEXT("The gas station's bay door went up, with nobody at it."),TEXT("the gas station's bay door went up"),TEXT("bay door")},
  {TEXT("mine_knock"),TEXT("Knocking came up out of the old mine."),TEXT("knocking came up out of the old mine"),TEXT("knocking")},
  {TEXT("car_light"),TEXT("A white light stood over the truck."),TEXT("a white light stood over the truck"),TEXT("light")},
  {TEXT("hitchhiker"),TEXT("A woman stood on the shoulder of the road."),TEXT("a woman stood on the shoulder"),TEXT("shoulder")},
  {TEXT("cb_echo"),TEXT("The CB opened by itself."),TEXT("the CB opened by itself"),TEXT("CB")},
  {TEXT("figure_near"),TEXT("Something was out on the open ground with you."),TEXT("something was out on the open ground"),TEXT("on foot")},
  {TEXT("school_swing"),TEXT("A swing creaked at the school, with no wind to move it."),TEXT("a swing creaked on the school playground, slow and even, with no wind"),TEXT("swing")},
  // M1-REACH-20261121 (audit gap 2): the eleven small sounds at SARO (S47FreeformDirector, S47SmallHints) leave a mark of their own: not the floor's one a night.
  {TEXT("roof_steps"),TEXT("Somebody walked across the roof, slow, and stopped."),TEXT("somebody walked across the roof, slow, and stopped"),TEXT("roof")},
  {TEXT("fence_tap"),TEXT("Metal tapped along the yard fence, a few, moving off."),TEXT("metal tapped along the yard fence, a few, moving off"),TEXT("fence")},
  {TEXT("antenna_creak"),TEXT("An antenna creaked among the dishes."),TEXT("an antenna creaked among the dishes with hardly any wind"),TEXT("dish")},
  {TEXT("rack_click"),TEXT("The relays in the rack clicked three times."),TEXT("the relays in the rack clicked three times with nobody at it"),TEXT("rack")},
  {TEXT("printer_line"),TEXT("The printer ran two seconds by itself."),TEXT("the printer ran two seconds, a line nobody asked for"),TEXT("printer")},
  {TEXT("phone_one_ring"),TEXT("The control room phone rang once and stopped."),TEXT("the control room phone rang once and stopped"),TEXT("phone")},
  {TEXT("radio_crackle"),TEXT("The radio opened for a moment on nothing."),TEXT("the radio opened for a moment on nothing"),TEXT("radio")},
  {TEXT("service_door_open"),TEXT("The service door was standing open."),TEXT("the service door was standing open, and had been shut"),TEXT("door")},
  {TEXT("night_hush"),TEXT("The crickets stopped, all at once."),TEXT("the crickets stopped, half a minute of nothing, then came back"),TEXT("hush")},
  {TEXT("roof_tick"),TEXT("The roof ticked overhead."),TEXT("the roof ticked overhead, tin or timber, with nothing up there"),TEXT("roof tick")},
  {TEXT("empty_car"),TEXT("A car stood empty in the yard."),TEXT("a car stood empty and nobody was near it"),TEXT("empty car")},
 };
 const FString Who=Title.IsEmpty()?FString(TEXT("the place")):Title;
 for(const FWords& W:Table)if(Id==W.Id)
 {
  const FString WakeFmt=W.Wake;
  Wake=WakeFmt.Contains(TEXT("%s"))?WakeFmt.Replace(TEXT("%s"),*Who):WakeFmt;
  Line=FString::Printf(TEXT("At %s, %s: %s. Pencilled on the field map."),*Clock,*Where,W.Seen);
  Label=FString::Printf(TEXT("%s %s"),W.Label,*Clock);
  return;
 }
 // a piece of unease: its own title ("Three knocks on the door")
 for(int32 I=0;I<UneaseCount();++I)if(Id==UneaseId(I))
 {
  FString T=UneaseTitle(I);
  Wake=T+TEXT(".");
  Line=FString::Printf(TEXT("At %s, %s: %s. Nothing else. Pencilled on the field map."),*Clock,*Where,*(T.Left(1).ToLower()+T.Mid(1)));
  FString Short=T.Left(1).ToLower()+T.Mid(1);if(Short.Len()>18){const int32 Sp=Short.Left(18).Find(TEXT(" "),ESearchCase::CaseSensitive,ESearchDir::FromEnd);Short=Short.Left(Sp>4?Sp:18);}
  Label=Short+TEXT(" ")+Clock;
  return;
 }
 Wake=TEXT("Something outside.");
 Line=FString::Printf(TEXT("At %s, %s: something I could not make out. Pencilled on the field map."),*Clock,*Where);
 Label=TEXT("? ")+Clock;
}
void FS47Happenings::LeaveFloorTrace(const FString& Id)
{
 if(!M||!M->Freeform||!FS47FreeformSession::DirectionOn())return;
 auto* F=M->Freeform.Get();
 FString Title;double X=0,Z=0;bool bPlace=false;
 // where it is: its event place, else where it was set, else where the player is (the unease is at the player)
 if(Now.Id==Id&&!Now.Place.IsEmpty()&&F->EventPlaces)if(const FS47EventPlace* P=F->EventPlaces->Find(Now.Place)){Title=P->Title;X=P->X;Z=P->Z;bPlace=true;}
 if(!bPlace&&Now.Id==Id&&!Now.At.IsNearlyZero()&&RoadOfWorld(Now.At,X,Z)){bPlace=true;Title=Now.Title;}
 if(!bPlace&&PlayerRoad(X,Z))
 {
  bPlace=true;
  if(M->Web&&M->Web->Area()==TEXT("saro")&&S47OpenLand::InSaroCore(X,Z))Title=TEXT("SARO");
  else if(F->EventPlaces)if(const FS47EventPlace* P=F->EventPlaces->NearestTo(FVector2D(X,Z),350))Title=P->Title;
 }
 if(Title.IsEmpty())Title=M->Web&&M->Web->Area()==TEXT("saro")?FString(TEXT("SARO")):FString(TEXT("out on the land"));
 F->FloorTrace(Id,Title,bPlace,X,Z);
}
