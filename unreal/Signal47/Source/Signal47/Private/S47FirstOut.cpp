// LOOP-R6B-20261116: BEFORE YOU GO OUT and the first-time lines (S47FirstOut.h).
#include "S47FirstOut.h"
#include "S47DevWaves.h"
#include "S47MessageQueue.h"
#include "S47PhotoOwn.h"
#include "S47Main.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47FieldCamera.h"
#include "S47FieldRadio.h"
#include "S47Album.h"
#include "S47Night.h"
#include "S47World.h"
#include "S47UI.h"
#include "S47Keys.h"
#include "S47SaroSave.h"
#include "S47Dossier.h"

namespace S47FirstOutSay
{
 const TCHAR* Head=TEXT("BEFORE YOU GO OUT / ");
 const TCHAR* Camera=TEXT("Camera: PHOTO LAB / ARCHIVE BENCH");
 const TCHAR* WalkieHall=TEXT("Walkie: the dresser in the hall");
 const TCHAR* WalkieDesk=TEXT("Walkie: OPS desk");
 const TCHAR* Truck=TEXT("Truck: east-wing garage, the keys are in it");
 constexpr double Between=20; // seconds between two of the lines
}

void FS47FirstOut::Begin(const S47J::FObj& Saved)
{
 Told.Reset();bDrove=false;ShotsSeen=-1;Gap=0;
 if(!Saved)return;
 for(const FString& Id:S47J::Strs(Saved,TEXT("told")))if(Id==TEXT("photo")||Id==TEXT("truck")||Id==TEXT("jar"))Told.Add(Id);
 bDrove=S47J::Bool(Saved,TEXT("drove"));
}
S47J::FObj FS47FirstOut::Save() const
{
 if(Told.IsEmpty()&&!bDrove)return nullptr;
 auto O=S47J::New();TArray<FString> T=Told.Array();T.Sort();S47J::Set(O,TEXT("told"),T);if(bDrove)S47J::Set(O,TEXT("drove"),true);
 return O;
}
bool FS47FirstOut::Tell(const FString& Id)
{
 if(Id.IsEmpty()||Told.Contains(Id))return false;
 Told.Add(Id);return true;
}
FString FS47FirstOut::Line(const FString& Id,const FString& MapKey,const FString& SampleKey)
{
 const auto Key=[](const FString& K){return K.IsEmpty()?FString():FString::Printf(TEXT(" [%s]"),*K);};
 if(Id==TEXT("photo"))return PhotoLine(true);
 if(Id==TEXT("truck"))return TEXT("Fuel gauge on the dash. The pumps are in Caliche. The map is in the notebook.")+Key(MapKey);
 if(Id==TEXT("jar"))return TEXT("Empty sample jars in the kit. Where something has left a mark, a jar of what is there.")+Key(SampleKey);
 return FString();
}
FString FS47FirstOut::PhotoLine(bool bClaim)
{
 // R9A-20261117 (paper-play critic 3): OPS pays for a frame that tagged a claim (or a night's record); a place is no photograph subject,
 // and its print says NOTHING TO CLAIM, so the line never promises pay for it
 if(S47PhotoOwn::PayAtOps())return FString(bClaim?TEXT("That's on the roll. Develop it in the photo lab, then file the print for pay at the OPS PC."):TEXT("That's on the roll, for the file. The photo lab develops it; the OPS PC pays only for what the night leaves out there on film.")); // PAY-AT-OPS-20261127
 if(bClaim&&S47PhotoOwn::PayAtBench())return FString(TEXT("That's on the roll. The film gets developed in the photo lab, and the print is paid there.")); // PLAY-1126-11
 return bClaim?FString(TEXT("That's on the roll. The film gets developed in the photo lab, and the print registered at OPS."))
  :FString(S47PhotoOwn::PayAtBench()?TEXT("That's on the roll, for the file. The photo lab develops it; the bench pays only for what the night leaves out there on film."):TEXT("That's on the roll, for the file. The photo lab develops it; OPS pays only for what the night leaves out there on film."));
}
bool FS47FirstOut::FrameClaims(const FString& ShotId,const FString& ShotText,const TArray<FString>& ClaimedPhotoIds,bool bNightRecord)
{
 return (!ShotId.IsEmpty()&&ClaimedPhotoIds.Contains(ShotId))||ShotText.StartsWith(TEXT("Trip camera"))||bNightRecord;
}
TArray<TPair<FString,bool>> FS47FirstOut::RowsFor(const FHave& H)
{
 using namespace S47FirstOutSay;
 return {{FString(Head)+Camera,H.bCamera},{FString(Head)+(H.bHall?WalkieHall:WalkieDesk),H.bWalkie},{FString(Head)+Truck,H.bTruck}};
}
TArray<TPair<FString,bool>> FS47FirstOut::Rows() const
{
 if(!M||!M->Freeform||!Shows(M->Freeform->RulesLive(),M->Freeform->InTutorial(),M->Freeform->Clock()))return {};
 FHave H;H.bCamera=M->FieldCamera&&M->FieldCamera->bHave;H.bWalkie=M->FieldRadio&&M->FieldRadio->Owned();H.bTruck=bDrove;H.bHall=!M->FieldRadio||M->FieldRadio->InHall();
 return RowsFor(H);
}
bool FS47FirstOut::Say(const FString& Id,const FString& Text)
{
 if(Gap>0||Said(Id)||!M||!M->UI)return false;
 Tell(Id);Gap=S47FirstOutSay::Between;
 M->UI->Thought(Text,7);
 UE_LOG(LogTemp,Display,TEXT("S47: first out: the %s line, once"),*Id);
 M->RequestAutosave();
 return true;
}
void FS47FirstOut::Step(double Dt)
{
 if(!M||!M->Freeform||!M->Freeform->RulesLive()||!FMath::IsFinite(Dt)||Dt<0)return;
 Gap=FMath::Max(0.,Gap-Dt);
 const bool bQuiet=S47UiQuiet::Enabled()&&!M->Midnight&&!FS47DevWaves::On(M);
 const bool bDriving=M->World&&M->World->bDriving;
 // the truck: ticked the first time the player is in it, and its line then
 if(bDriving&&!bDrove){bDrove=true;M->RequestAutosave();}
 if(!bQuiet&&bDriving&&Say(TEXT("truck"),Line(TEXT("truck"),S47Keys::Label(TEXT("map")),FString())))return;
 // the first photograph: a frame more on the album than at the last look
 if(const FS47Album* Album=M->Night?M->Night->Album.Get():nullptr)
 {
  const int32 N=Album->Shots().Num();
  if(ShotsSeen<0||N<ShotsSeen||Said(TEXT("photo")))ShotsSeen=N;
  else if(N>ShotsSeen)
  {
   // (a frame taken while another line is up waits for it; a lost one is no photograph)
   if(Album->Shots().Last().bUnavailable||bQuiet){ShotsSeen=N;if(bQuiet)Tell(TEXT("photo"));}
   else
   {
    // R9A-20261117: the frame tagged a claim (FS47FreeformDirector::Photo, at the exposure) or is a night's record (as the photo desk's FieldRecordDue)
    const FS47AlbumShot& Last=Album->Shots().Last();
    TArray<FString> Claimed;if(M->Freeform->Director)for(const auto& C:M->Freeform->Director->PhotoClaims())Claimed.Add(C.PhotoId);
    const bool bClaim=FrameClaims(Last.Id,Last.Text,Claimed,!M->Freeform->NightPhotoShows(Last.Clock,Last.Targets).IsEmpty());
    if(Say(TEXT("photo"),PhotoLine(bClaim))){ShotsSeen=N;return;}
   }
  }
 }
 // the first empty jar out on the land, on foot, after the first shift
 if(!bQuiet&&!Said(TEXT("jar"))&&!bDriving&&!M->Freeform->InTutorial()&&!M->Freeform->Held()&&!S47SaroSave::InStation(M)&&M->Freeform->JarsToFill())
  Say(TEXT("jar"),Line(TEXT("jar"),FString(),S47Keys::Label(TEXT("sample"))));
}

bool FS47FirstOut::SelfTest(TArray<FString>& Lines)
{
 bool bAll=true;
 const auto Check=[&](bool b,const FString& What){bAll&=b;Lines.Add(FString::Printf(TEXT("%s S47FirstOut: %s"),b?TEXT("PASS"):TEXT("FAIL"),*What));};
 // the window: after the first shift, on the first day, until 19:45
 Check(!Shows(true,true,15*3600.)&&Shows(true,false,15*3600.)&&Shows(true,false,19.7*3600.)&&!Shows(true,false,19.75*3600.)&&!Shows(true,false,(24+15)*3600.)&&!Shows(false,false,15*3600.),
  TEXT("LOOP-R6B 9: BEFORE YOU GO OUT shows after the first shift and before 19:45 on the first day only"));
 FHave H;
 TArray<TPair<FString,bool>> R=RowsFor(H);
 bool b=R.Num()==3&&!R[0].Value&&!R[1].Value&&!R[2].Value&&R[0].Key.StartsWith(TEXT("BEFORE YOU GO OUT / Camera: PHOTO LAB / ARCHIVE BENCH"))&&R[1].Key.Contains(TEXT("Walkie"))&&R[2].Key.Contains(TEXT("Truck"));
 H.bCamera=true;R=RowsFor(H);b&=R[0].Value&&!R[1].Value;
 H.bWalkie=true;H.bTruck=true;H.bHall=false;R=RowsFor(H);b&=R[1].Value&&R[2].Value&&R[1].Key.EndsWith(TEXT("OPS desk"));
 Check(b,TEXT("LOOP-R6B 9: three rows (camera, walkie, truck), each ticked when it is done"));
 // once each, and kept over a save
 FS47FirstOut A(nullptr);A.Begin(nullptr);
 b=A.Save()==nullptr&&A.Tell(TEXT("photo"))&&!A.Tell(TEXT("photo"))&&A.Tell(TEXT("truck"));A.TestDrove();
 FS47FirstOut B(nullptr);B.Begin(S47J::Read(S47J::Write(A.Save())));
 b&=B.Said(TEXT("photo"))&&B.Said(TEXT("truck"))&&!B.Said(TEXT("jar"))&&B.Drove()&&!B.Tell(TEXT("truck"))&&B.Tell(TEXT("jar"));
 FS47FirstOut Old(nullptr);Old.Begin(S47J::Read(TEXT("{\"told\":[\"ghost\"]}")));b&=!Old.Said(TEXT("ghost"))&&Old.Save()==nullptr;
 Check(b,TEXT("LOOP-R6B 9: each line comes once a game and the truck's tick and the lines survive a save; an unknown id is dropped"));
 const FString Photo=Line(TEXT("photo"),FString(),FString()),Truck=Line(TEXT("truck"),TEXT("M"),FString()),Jar=Line(TEXT("jar"),FString(),TEXT("O"));
 TArray<FString> Words={Photo,Truck,Jar};for(const TPair<FString,bool>& P:RowsFor(FHave()))Words.Add(P.Key);
 const FString Bad=S47Dossier::LintWords(Words);
 Check(Photo.Contains(TEXT("photo lab"))&&(Photo.Contains(TEXT("OPS"))||S47PhotoOwn::PayAtBench())&&Truck.Contains(TEXT("Fuel"))&&Truck.EndsWith(TEXT("[M]"))&&Jar.EndsWith(TEXT("[O]"))&&Bad.IsEmpty(),
  TEXT("LOOP-R6B 9: the lines say the photo lab and OPS, fuel and [M], the jars and [O]; they pass LintWords")+Bad);
 {
  const FString Paid=PhotoLine(true),Plain=PhotoLine(false);const FString Bad2=S47Dossier::LintWords({Paid,Plain});
  const bool bBenchSays=S47PhotoOwn::PayAtBench();
  const bool bOpsSays=S47PhotoOwn::PayAtOps(); // PAY-AT-OPS-20261127
  Check(Paid==Photo&&Paid.Contains(bOpsSays?TEXT("file the print for pay at the OPS PC"):bBenchSays?TEXT("paid there"):TEXT("registered at OPS"))&&!Plain.Contains(TEXT("registered"))&&Plain.Contains(TEXT("photo lab"))&&Plain.Contains(bOpsSays?TEXT("the OPS PC pays only for what the night leaves"):bBenchSays?TEXT("the bench pays only for what the night leaves"):TEXT("OPS pays only for what the night leaves"))&&Bad2.IsEmpty(),
   TEXT("R9A 3: the first photograph's line promises OPS pay only for a frame that tagged a claim; otherwise it is for the file")+Bad2);
  const TArray<FString> Claimed={TEXT("album3"),TEXT("album9")};
  Check(FrameClaims(TEXT("album9"),TEXT("The windmill."),Claimed,false)&&!FrameClaims(TEXT("album4"),TEXT("The windmill."),Claimed,false)&&FrameClaims(TEXT("album4"),TEXT("Trip camera, the tank."),Claimed,false)
   &&FrameClaims(TEXT("album4"),TEXT("The yard."),Claimed,true)&&!FrameClaims(FString(),FString(),{FString()},false)
   &&PhotoLine(FrameClaims(TEXT("album4"),TEXT("The windmill."),Claimed,false))==Plain&&PhotoLine(FrameClaims(TEXT("album3"),TEXT("Lights."),Claimed,false))==Paid,
   TEXT("R9A 3: a frame claims when the Director tagged a claim on it, or it is a trip camera's or a night's record; a place alone does not, and gets the file's line"));
 }
 return bAll;
}
