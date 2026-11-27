#include "S47PhotoOwn.h"
#include "HAL/IConsoleManager.h"
#include "S47PhotoLoop.h"

// PHOTO-OWN-20261120 (S47PhotoOwn.h): the three settings and the pure rules behind them.

namespace
{
 TAutoConsoleVariable<int32> CvOwnFind(TEXT("s47.photo.OwnFind"),1,TEXT("Photo moments (beam_figure, eyes_window, dish_lights, figure_near_close): 1 the view is the player's, the sting stays and the sight stands longer; 0 the view snaps to it as before."));
 TAutoConsoleVariable<int32> CvQuietBurst(TEXT("s47.photo.QuietBurst"),1,TEXT("The array's burst: 1 beeps, printer, finding and map only; 0 with the line on the screen, the thought naming the place and the row in NOW, as before."));
 TAutoConsoleVariable<int32> CvPayText(TEXT("s47.econ.PhotoPayText"),1,TEXT("PLAY-1126-11 (Tom-reported fix): 1 every text says a photograph is paid at the wet bench (not OPS), the pay slip says the week's cap and when it resets, and \"No money left for paper\" says how to earn some; 0 the old texts."));
 TAutoConsoleVariable<int32> CvPayAtOps(TEXT("s47.econ.PayAtOps"),1,TEXT("PAY-AT-OPS-20261127 (Tom): 1 the wet bench and the film counter make the print but pay nothing; the print is filed for pay and the OPS PC's PHOTOGRAPHS tab pays it out (PHOTO PAY), same numbers and weekly cap; 0 the bench and the counter pay, as before."));
 TAutoConsoleVariable<int32> CvLateTitle(TEXT("s47.photo.LateTitle"),1,TEXT("Photographs: 1 only \"Photograph taken.\" at the shutter, what it shows said at the wet bench, no flash pay in the guidance; 0 as before."));
}

namespace S47PhotoOwn
{
bool OwnFind(){return CvOwnFind.GetValueOnAnyThread()!=0;}
bool QuietBurst(){return CvQuietBurst.GetValueOnAnyThread()!=0;}
bool LateTitle(){return CvLateTitle.GetValueOnAnyThread()!=0;}
bool PayText(){return CvPayText.GetValueOnAnyThread()!=0;}
bool PayAtBench(){return PayText()&&S47PhotoLoop::BenchPays();}
bool PayAtOps(){return CvPayAtOps.GetValueOnAnyThread()!=0;}

bool Moment(const FString& EventId)
{
 return EventId==TEXT("beam_figure")||EventId==TEXT("eyes_window")||EventId==TEXT("dish_lights")||EventId==TEXT("figure_near_close");
}

double SightSecs(const FString& EventId,bool bOwn)
{
 // The eyes are at the pane the player already looks out of: a little longer, gone as the thought comes. The lights hang until just
 // before theirs. The figure has to be found at the end of the beam and the camera raised: its longest stand.
 if(EventId==TEXT("eyes_window"))return bOwn?2.6:1.9;
 if(EventId==TEXT("beam_figure"))return bOwn?6.5:1.7;
 if(EventId==TEXT("dish_lights"))return bOwn?6.9:5.45;
 return 0;
}

bool FigureGone(double Shown,double Dist,double SinceFlash,bool bOwn)
{
 if(!FMath::IsFinite(Shown)||Shown<0)return false;
 if(!bOwn)return Shown>=SightSecs(TEXT("beam_figure"),false);
 return Shown>=SightSecs(TEXT("beam_figure"),true)||(FMath::IsFinite(Dist)&&Dist<FigureNearM)||(SinceFlash>=FlashGoneS);
}

bool InView(const FVector& Eye,const FVector& Forward,const FVector& At)
{
 const FVector To=(At-Eye).GetSafeNormal(),Fwd=Forward.GetSafeNormal();
 return !To.IsNearlyZero()&&!Fwd.IsNearlyZero()&&FVector::DotProduct(To,Fwd)>=ViewCos;
}

FString ShutterLine(int32 Reward,bool bLate)
{
 if(!bLate&&PayAtOps())return FString::Printf(TEXT("Photo exposed. Develop it at the wet bench, then file it for pay at the OPS PC, up to $%d."),Reward); // PAY-AT-OPS-20261127
 if(!bLate&&PayAtBench())return FString::Printf(TEXT("Photo exposed. Develop it at the wet bench. It pays there, up to $%d."),Reward);
 if(bLate&&(PayText()||PayAtOps()))return FString(TEXT("Photo exposed.")); // PLAY-1126-11: no "taken" in game text
 return bLate?FString(TEXT("Photograph taken.")):FString::Printf(TEXT("Photograph taken. Develop it in the PHOTO LAB, then register it at OPS for $%d."),Reward);
}
FString CollectLine(const FString& Title,int32 Reward)
{
 if(Title.IsEmpty())return FString();
 if(PayAtOps())return FString::Printf(TEXT("On the print: %s. File it for pay at the OPS PC, up to $%d."),*Title,Reward); // PAY-AT-OPS-20261127
 if(PayAtBench())return FString::Printf(TEXT("On the print: %s. The bench pays it, up to $%d."),*Title,Reward);
 return FString::Printf(TEXT("On the print: %s. Register it at OPS for $%d."),*Title,Reward);
}
FString DarkShutterLine(bool bLate)
{
 return bLate?ShutterLine(0,true):FString(TEXT("Too dark or too small to make out. Try a closer, better-lit frame."));
}
FString EmptyLine(int32 Empty,int32 Of)
{
 if(Empty<=0)return FString();
 if(Of<=1)return FString(TEXT("Nothing came out."));
 if(Empty>=Of)return FString(TEXT("Nothing came out on any of them."));
 return Empty==1?FString(TEXT("Nothing came out on one of them.")):FString::Printf(TEXT("Nothing came out on %d of them."),Empty);
}
const TCHAR* EmptyCaption(bool bLate){return bLate?TEXT("Nothing came out."):TEXT("Too dark. Nothing came out.");}
const TCHAR* FirstArmLine(bool bLate)
{
 return bLate?TEXT("Flash armed. Out here that light is seen for miles, and anything with a line to you knows exactly where you are.")
  :PayAtOps()?TEXT("Flash armed. Out here that light is seen for miles, and anything with a line to you knows exactly where you are. A figure lit by it pays $5 more at the OPS PC.")
  :PayAtBench()?TEXT("Flash armed. Out here that light is seen for miles, and anything with a line to you knows exactly where you are. A figure lit by it pays $5 more at the wet bench.")
  :TEXT("Flash armed. Out here that light is seen for miles, and anything with a line to you knows exactly where you are. A figure lit by it pays $5 more at OPS.");
}
const TCHAR* FlashBlurb(bool bLate)
{
 return bLate?TEXT("F with the camera raised arms it. It lights the dark near you for the picture. The light carries a long way: anything out there with a line to you sees it go off, and knows exactly where you are.")
  :PayAtOps()?TEXT("F with the camera raised arms it. It lights the dark near you for the picture, and a figure lit by it pays $5 more at the OPS PC. The light carries a long way: anything out there with a line to you sees it go off, and knows exactly where you are.")
  :PayAtBench()?TEXT("F with the camera raised arms it. It lights the dark near you for the picture, and a figure lit by it pays $5 more at the wet bench. The light carries a long way: anything out there with a line to you sees it go off, and knows exactly where you are.")
  :TEXT("F with the camera raised arms it. It lights the dark near you for the picture, and a figure lit by it pays $5 more at OPS. The light carries a long way: anything out there with a line to you sees it go off, and knows exactly where you are.");
}
FString BurstRow(const FString& ClockText,double Az,const FString& Title,bool bQuiet)
{
 if(bQuiet)return FString();
 return FString::Printf(TEXT("ARRAY BURST / Off the main beam at %s, about %.0f degrees: %s, marked on your map. Drive out and look before noon."),*ClockText,Az,*Title);
}
FString BurstSame(const FString& ClockText,const FString& Title,bool bQuiet)
{
 if(bQuiet)return FString::Printf(TEXT("ARRAY / The same bearing as the burst at %s."),*ClockText);
 return FString::Printf(TEXT("ARRAY / The same bearing as the burst at %s. It points at %s, marked on your map. Drive out and look before noon."),*ClockText,*Title);
}
}
