#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
class US47Main;

// LOOP-R6B-20261116 (sekvenstest 9: «starten lærer ikke bort kamera, fotolab, prøveglass, bil, walkie og kart»). Without making the
// first shift any longer: once it is over (FIRST SHIFT COMPLETE, or closed at 19:00) and until the mission opens at 19:45 on the
// first day, NOW has a short BEFORE YOU GO OUT list of three, each ticked off when the player has done it (the camera collected, the
// walkie carried, the truck sat in). And three lines, each once a game: the first photograph (film is developed in the photo lab and
// registered at OPS), the first time in the truck (fuel and the map's key), the first empty sample jar out on the land (the kit's
// key). Owned and saved by FS47Missions ("missions" -> "firstOut": the lines said and the truck sat in); absent: nothing said yet.
class FS47FirstOut
{
public:
 explicit FS47FirstOut(US47Main* Main):M(Main){}
 void Begin(const S47J::FObj& Saved);
 // Null when there is nothing to keep (an older save stays as it was).
 S47J::FObj Save() const;
 void Step(double Dt);
 // NOW's rows (text, ticked), empty outside the window.
 TArray<TPair<FString,bool>> Rows() const;
 // Pure: the window, by the session's clock (seconds from day 1's midnight; day 1 begins at 08:00).
 static constexpr double UntilHour=19.75;
 static bool Shows(bool bLive,bool bTutorial,double Clock){return bLive&&!bTutorial&&Clock>=8*3600.&&Clock<UntilHour*3600.;}
 struct FHave { bool bCamera=false,bWalkie=false,bTruck=false,bHall=true; };
 static TArray<TPair<FString,bool>> RowsFor(const FHave& H);
 // The lines, by id ("photo", "truck", "jar"); MapKey, SampleKey: the keys' labels ("M", "O").
 static FString Line(const FString& Id,const FString& MapKey,const FString& SampleKey);
 // R9A-20261117: the first photograph's line, by whether the frame tagged a claim (pay at OPS) or not (for the file). Line("photo"): bClaim.
 static FString PhotoLine(bool bClaim);
 // Pure: whether a frame has something OPS pays for (as the photo desk: FS47FreeformSession::FieldRecordDue and the Director's claims):
 // a claim tagged on it (ClaimedPhotoIds: every claim's photo), a trip camera's frame, or a night's record at its clock (bNightRecord).
 static bool FrameClaims(const FString& ShotId,const FString& ShotText,const TArray<FString>& ClaimedPhotoIds,bool bNightRecord);
 bool Said(const FString& Id) const{return Told.Contains(Id);}
 // Marks Id said; true the first time.
 bool Tell(const FString& Id);
 bool Drove() const{return bDrove;}
 void TestDrove(){bDrove=true;}
 static bool SelfTest(TArray<FString>& Lines);
private:
 US47Main* M=nullptr;
 TSet<FString> Told;
 bool bDrove=false;
 int32 ShotsSeen=-1; // the album's frames at the last look (not saved: the first look after a load is the baseline)
 double Gap=0;       // seconds until another line may come
 bool Say(const FString& Id,const FString& Text);
};
