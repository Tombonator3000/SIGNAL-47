#pragma once
#include "CoreMinimal.h"

// PHOTO-OWN-20261120 (Tom, after the critics' reading of the photo loop: Docs/Research/Gameplay/FOTO_LOKKE_KRITIKK_2026-11-20.md):
// in a photo moment the finding is the player's. Three cuts, each with a console variable that brings the old behaviour back (0):
//   s47.photo.OwnFind     1: the camera_snap beat of the four photo moments (beam_figure, eyes_window, dish_lights, figure_near_close)
//                            keeps its sting and leaves the view alone, and what is to be seen stays long enough to be found
//   s47.photo.QuietBurst  1: the array's burst is the beeps, the printer, the finding and the map; no line on the screen, no thought
//                            naming the place, no row in NOW
//   s47.photo.LateTitle   1: at the shutter only "Photograph taken."; what the print shows is said when it is collected at the wet
//                            bench; the flash's $5 is not in the first arming's line nor in the catalog (it is still paid, and on the receipt)
// Nothing here is saved. The pure rules below take the setting as an argument, so the self-test holds them whatever the console says.
namespace S47PhotoOwn
{
 SIGNAL47_API bool OwnFind();
 SIGNAL47_API bool QuietBurst();
 SIGNAL47_API bool LateTitle();
 // PLAY-1126-11 (s47.econ.PhotoPayText, 1): a photograph pays where it is collected, the wet bench (or the film counter), and every
 // text says so; PayAtBench is that and the bench really paying. 0: the old words, OPS.
 SIGNAL47_API bool PayText();
 SIGNAL47_API bool PayAtBench();
 // PAY-AT-OPS-20261127 (Tom, playtest 0.9.228: «la ops pc gi ut betaling for bilder og ikke dark rom»; s47.econ.PayAtOps, 1): the wet
 // bench and the film counter make the print (and the album entry) and pay nothing; the print is filed for pay, and the OPS PC's
 // PHOTOGRAPHS tab lists what is filed (PHOTO PAY) and pays it out with one key (FS47FreeformSession::PayFiledPrints), under the same
 // weekly cap and the same numbers. "Filed" is no new saved state: a developed print with an unpaid claim or a field record due
 // (FieldRecordDue), as an older save has it. With this on PayAtBench is false (S47PhotoLoop::BenchPays) and every text says the OPS PC.
 // 0: the bench and the counter pay as before, exactly.
 SIGNAL47_API bool PayAtOps();

 // The four events whose camera_snap is a photo moment. Pure.
 SIGNAL47_API bool Moment(const FString& EventId);
 // A run of EventId leaves the view to the player (its sting still plays). Pure.
 inline bool KeepsView(const FString& EventId,bool bOwn){return bOwn&&Moment(EventId);}
 // Seconds the sight stands once it is drawn (after the quiet's lead): as it was with the view taken, longer when the player has to
 // find it. beam_figure's is its longest: FigureGone takes it away sooner. 0: not one of the three drawn ones. Pure.
 SIGNAL47_API double SightSecs(const FString& EventId,bool bOwn);
 // beam_figure: gone at Shown seconds since it was drawn, the player Dist metres off, a flash fired SinceFlash seconds ago (below 0:
 // none). With the view taken: at 1.7 s, whatever the player does. The player's own: at SightSecs, or once the player has closed in
 // (FigureNearM), or a moment after a flash (FlashGoneS: it is on the frame, and seen lit). Pure.
 inline constexpr double FigureNearM=15.,FlashGoneS=.35;
 SIGNAL47_API bool FigureGone(double Shown,double Dist,double SinceFlash,bool bOwn);
 // The figure is in the player's view: within ViewCos of where the eye points (three's space, any length), and in front. Pure.
 inline constexpr double ViewCos=.82; // about 35 degrees off the middle
 SIGNAL47_API bool InView(const FVector& Eye,const FVector& Forward,const FVector& At);

 // The words (pure; the old ones with the setting off).
 SIGNAL47_API FString ShutterLine(int32 Reward,bool bLate);
 SIGNAL47_API FString CollectLine(const FString& Title,int32 Reward);
 // SHUTTER-QUIET-20261120: a frame too dark to make out. At the shutter it is a photograph like any other (bLate); that nothing came
 // out is found on the print: one at the wet bench, Empty of Of at the film counter. No advice in either. Empty 0: nothing said.
 SIGNAL47_API FString DarkShutterLine(bool bLate);
 SIGNAL47_API FString EmptyLine(int32 Empty,int32 Of);
 // The album's own caption for a frame with nothing in it.
 SIGNAL47_API const TCHAR* EmptyCaption(bool bLate);
 SIGNAL47_API const TCHAR* FirstArmLine(bool bLate);
 SIGNAL47_API const TCHAR* FlashBlurb(bool bLate);
 SIGNAL47_API FString BurstRow(const FString& ClockText,double Az,const FString& Title,bool bQuiet);
 SIGNAL47_API FString BurstSame(const FString& ClockText,const FString& Title,bool bQuiet);
}
