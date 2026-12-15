#include "S47OrbPhoto.h"
#include "HAL/IConsoleManager.h"

// ORB-PHOTO-20261125: see the header.
namespace S47OrbPhotoLocal
{
 TAutoConsoleVariable<int32> CvPhotoClaim(TEXT("s47.orb.PhotoClaim"),1,TEXT("ORB-PHOTO-20261125: 1 a low light seen away over the land (the eyes away) photographed on screen, within 400 m and in the clear is a claim of its own, \"light over the land\", one a sighting, paid and counted for standing as the other strange lights; its distance, its place in the frame and whether it was coming at the player (fleeing is not) grade the frame. 0 as before (its point counts only as a light in the sky). Read each time."));
}

bool S47OrbPhoto::On(){return S47OrbPhotoLocal::CvPhotoClaim.GetValueOnAnyThread()!=0;}
bool S47OrbPhoto::InFrame(bool bFront,double U,double V,double DistM,bool bClear,bool bShown)
{
 if(!bFront||!bClear||!bShown||!FMath::IsFinite(U)||!FMath::IsFinite(V)||!FMath::IsFinite(DistM)||DistM<0)return false;
 return U>=EdgeU&&U<=1.-EdgeU&&V>=EdgeV&&V<=1.-EdgeV&&DistM<=ReachM;
}
double S47OrbPhoto::Quality(double DistM)
{
 if(!FMath::IsFinite(DistM)||DistM<0||DistM>ReachM)return 0;
 const double K=FMath::Clamp((ReachM-DistM)/(ReachM-NearestM),0.,1.);
 return .03+.27*K*K;
}
bool S47OrbPhoto::Coming(double ClosingMps,bool bFleeing,bool bLeaving){return !bFleeing&&!bLeaving&&FMath::IsFinite(ClosingMps)&&ClosingMps>=ComingMps;}
FString S47OrbPhoto::ClaimTail(double StartClock){return FString::Printf(TEXT(".t%d"),FMath::IsFinite(StartClock)?FMath::FloorToInt32(FMath::Max(0.,StartClock)/60.):0);}
bool S47OrbPhoto::SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 auto Check=[&](bool b,const TCHAR* What){Lines.Add(FString::Printf(TEXT("%s orb photo: %s"),b?TEXT("PASS"):TEXT("FAIL"),What));bOk&=b;};
 Check(InFrame(true,.5,.5,200,true,true)&&InFrame(true,.07,.95,ReachM,true,true)&&!InFrame(false,.5,.5,200,true,true)&&!InFrame(true,.03,.5,200,true,true)
  &&!InFrame(true,.5,.98,200,true,true)&&!InFrame(true,.5,.5,ReachM+1,true,true)&&!InFrame(true,.5,.5,200,false,true)&&!InFrame(true,.5,.5,200,true,false)
  &&!InFrame(true,.5,.5,std::numeric_limits<double>::quiet_NaN(),true,true),
  TEXT("in the frame: in front, inside the margins, within 400 m, nothing between and drawn; else no subject"));
 Check(FMath::IsNearlyEqual(Quality(ReachM),.03)&&FMath::IsNearlyEqual(Quality(NearestM),.3)&&FMath::IsNearlyEqual(Quality(5),.3)&&Quality(ReachM+1)==0&&Quality(-1)==0
  &&Quality(100)>Quality(200)&&Quality(200)>Quality(390)&&Quality(ReachM)>=.025,
  TEXT("its quality by distance: just legible at 400 m (over the claim's floor), more the nearer, nothing past it"));
 Check(Coming(1.,false,false)&&!Coming(.2,false,false)&&!Coming(3.,true,false)&&!Coming(3.,false,true)&&!Coming(-2.,false,false),
  TEXT("coming: closing on the player; fleeing or going up is not coming"));
 Check(ClaimTail(86400.*33+25*3600.)!=ClaimTail(86400.*34+25*3600.)&&ClaimTail(120.)==TEXT(".t2")&&ClaimTail(-5.)==TEXT(".t0"),
  TEXT("one claim a sighting: its tail is the minute it came"));
 Check(On(),TEXT("s47.orb.PhotoClaim is 1 as shipped"));
 return bOk;
}
