#pragma once
#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "S47Json.h"

class US47Main;
class UTexture2D;
class SS47AwayOverlay;

// HORROR-IDEAS-20261106-10 (Tom 22 November 20:50, DECISIONS: «Skrekkideer: nr. 11 først ... så nr. 10»): unclear glimpses from a
// taking, which can be developed or dreamed. Freeform only. After a taking (FS47Taken, through FS47IndoorDread::AfterTaken) most
// times one of two things is owed, never both:
//
//   film    the next film the player develops at SARO's wet bench (FS47PhotoLab, the tank step) comes out of the tank with one frame
//           more than was exposed: a smeared night frame (a light dragged across it, a pale shape against a glow, or light coming
//           down in a cone onto the ground with something dark in it), dated by the camera's back on the night of the gap. It is
//           fixed and collected like any print; its caption says the player does not remember taking it. Only with the camera had.
//   dream   the next sleep (FS47FreeformSession::WaitUntil, a rest of 20 minutes or more) shows a picture of the same kind for about
//           two seconds in the dark (the time away's frame overlay, SS47AwayOverlay, over black; no jolts with the calm flash
//           setting), and the player's thought after. A film owed and not developed within three nights comes as the dream instead.
//
// Never a fasit: nothing in the frame is ever clear, it is not tagged (no claim, no pay, no target, nothing for Dr. Ward to read), it
// costs nothing (FS47AlbumShot::bExtraFrame: no chemicals or film on the weekly sheet, no exposure off the roll), and nothing says
// what it was. It is dated inside the gap, never before the last clock the player is sure of (FrameBack). s47.horror.Glimpse: 1
// (default) as above (four takings in five owe one; the film when the camera is had, three times in five); 0 off; 2 always, and the
// film whenever the camera is had (for a look). Saved under the indoor dread's "glimpse" (optional: an older save has none).
class FS47TakenGlimpse
{
public:
 explicit FS47TakenGlimpse(US47Main* Main):M(Main){}
 ~FS47TakenGlimpse();
 void Begin(const S47J::FObj& Saved);
 void Stop();
 S47J::FObj Save() const;
 static bool On();
 static bool Always();
 // The game's (Freeform, with its indoor dread), or null.
 static FS47TakenGlimpse* Of(US47Main* M);

 // A taking just ended (the clock is the waking's).
 void Taken();
 // The wet bench's tank step for DevelopedId has been done: true when a frame was put on the strip after it (OutLine: the bench's word).
 bool Tank(const FString& DevelopedId,FString& OutLine);
 // The collected print's line at the bench for a frame put there (empty for any other).
 FString BenchLine(const FString& Id) const;
 // A rest of Seconds was had.
 void Slept(double Seconds);

 enum class EWay:uint8{None,Film,Dream};
 EWay Owed() const{return Way;}
 int32 OwedSince() const{return OwedNight;}
 int32 GivenCount() const{return Given;}
 bool Flashing() const{return Overlay.IsValid();}

 // ---- the pure rules (tested) ----
 static constexpr double Share=.8,FilmShare=.6,SleepAtLeast=1200.,FlashSecs=2.,FlashBlackSecs=2.3;
 static constexpr int32 FilmNights=3,PicW=640,PicH=400,PrintW=320,PrintH=200;
 static EWay WayFor(double RollAny,double RollFilm,bool bCamera,bool bAlways);
 static bool FilmExpired(int32 Since,int32 N){return Since>0&&N>=Since+FilmNights;}
 static bool DreamOnSleep(EWay W,int32 Since,int32 N,double SleptSecs){return SleptSecs>=SleepAtLeast&&(W==EWay::Dream||(W==EWay::Film&&FilmExpired(Since,N)));}
 // How long before the waking the frame is dated, in seconds, for a roll in [0,1): 18 to 40 minutes, and never more than GapInside of
 // the gap itself (GapSecs: the last clock sure of to the waking; 0 or less: not known, the 18 to 40 minutes alone).
 static constexpr double GapInside=.8;
 static double FrameBack(double Roll,double GapSecs){const double Back=60.*(18.+22.*FMath::Clamp(Roll,0.,1.));return GapSecs>0?FMath::Min(Back,GapInside*GapSecs):Back;}
 // The picture's strength over the dark at T seconds of the dream (0 before and after); bCalm: no jolts.
 static double FlashAlpha(double T,bool bCalm);
 // The smeared frame, W x H, with the film's look (no date): a light, a shape or a cone of light, never anything clear.
 static void Picture(int32 PicSeed,int32 W,int32 H,TArray<FColor>& Out);
 static const TCHAR* Caption(){return TEXT("I don't remember taking this.");}
 static bool SelfTest(TArray<FString>& Lines);

 // DREAD-HOLE-20261202 (s47.dread.EmptyChair, 1 by default; 0: none of it, everything above as before). The empty chair: from week three,
 // after a minute of the player sitting at a console at SARO (a terminal on the glass), a frame is quietly taken of the control room from
 // outside the north window (a shutter's click out there, nothing else). It comes out of the tank with the next film developed, an
 // unbidden frame like the glimpse's (bExtraFrame: never paid, never tagged), dated that minute: the room lit, the console, the chair
 // empty. Its caption says what the player knows: they were sitting in it then. At most ChairMost a game, ChairApart nights apart.
 // Saved with the glimpse ("chair..."; optional, an older save owes none).
 static bool ChairOn();
 static constexpr double ChairSitSecs=60.;
 static constexpr int32 ChairFirstNight=15,ChairMost=2,ChairApart=5;
 static bool ChairDue(bool bOn,int32 Night,double SatSecs,int32 Taken,int32 LastNight);
 // The control room seen from the dark outside the north window: the lit window, its frame, the console, the chair with nobody in it.
 static void ChairPicture(int32 PicSeed,int32 W,int32 H,TArray<FColor>& Out);
 static FString ChairCaption(double Clock);
 void StepChair(double Dt);
 bool ChairOwed() const{return ChairClock>0;}
 // DREAD-QUIET-20261202 (s47.dread.Quiet; horror critique 2, 8): the frame is really taken at that minute, a scene capture through the
 // field camera's own film way (US47FieldCamera::Snap: the film look and the data back) from ChairEye, out in the dark yard past the
 // north glass, onto the chair the player sits in (the player has no body: it comes out empty). ChairDevelop gives it the long
 // exposure's look (a small smear, the light falling off). Kept as a picture with the chair owed ("chairUrl", optional); the drawn
 // ChairPicture only when it could not be rendered. Its caption is the glimpse's own; the bench says nothing for it.
 static constexpr double ChairBackM=4.2;
 static constexpr int32 ChairUrlMost=120000; // REVIEW-QUIET-20261202: the kept picture's most (a 320x200 JPEG, characters)
 static FVector ChairEye(const FVector& Seat);
 static void ChairDevelop(TArray<FColor>& Px,int32 W,int32 H,int32 PicSeed);

private:
 US47Main* M=nullptr;
 EWay Way=EWay::None;
 int32 OwedNight=0,Seed=0,Given=0;
 double FrameClock=0;
 FString Place;
 TArray<FString> Frames;
 double ChairClock=0,ChairSat=0; // DREAD-HOLE-20261202: the empty chair's minute (owed while > 0), the seconds sat at the console (not saved)
 int32 ChairNight=0,Chairs=0,ChairSeed=0;
 FString ChairUrl; // DREAD-QUIET-20261202: the real frame (a data url), while owed
 bool CaptureChair();
 bool PutFrame(int32 After,const FString& Text,const FString& Where,double Clock,const TArray<FColor>& Px);
 // the dream's flash
 TSharedPtr<SS47AwayOverlay> Overlay;
 TWeakObjectPtr<UTexture2D> Tex;
 FTSTicker::FDelegateHandle Ticker;
 double FlashFrom=0;
 bool bCalm=false;
 TSharedPtr<uint8> Life=MakeShared<uint8>(0);
 void Flash();
 void EndFlash(bool bRemoveTicker);
};
