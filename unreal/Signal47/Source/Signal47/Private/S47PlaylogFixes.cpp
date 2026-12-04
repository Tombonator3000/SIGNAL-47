#include "S47PlaylogFixes.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47PlaylogFix, Log, All);

namespace
{
 TAutoConsoleVariable<int32> CVarStopHintOnce(TEXT("s47.ui.StopHintOnce"),1,
  TEXT("PLAYLOG-20261124: the truck's \"Stopped. E: get out. K: turn the key\" hint is said again only after the truck has moved 5 m and 30 s have passed (1), or each time its speed reads over 2 m/s for a frame (0, as before)."));
 TAutoConsoleVariable<int32> CVarStopHintClears(TEXT("s47.ui.StopHintClears"),1,
  TEXT("CRIT-D254: the \"Stopped. E: get out\" line is taken off the screen as soon as the truck is driven on or left (it was left over the wheel until its time ran out), and the cab's key prompt is cleared when the cab frame stops setting it. 1 on, 0 as before."));
 TAutoConsoleVariable<int32> CVarSiteFenceOpen(TEXT("s47.drive.SiteFenceOpen"),0,
  TEXT("CRIT-D254: in Freeform's open land SARO's ranch fence (the south line at site z 34.5 and the east line at x 46.5) holds neither the walker nor the truck. Fences must hold, so this is off (0, as before); 1 is an experiment."));
 TAutoConsoleVariable<int32> CVarSiteFenceWalk(TEXT("s47.drive.SiteFenceWalk"),1,
  TEXT("CRIT-D254: in Freeform's open land SARO's ranch fence (south line z 34.5 from x -18.6 to 46.5, east line x 46.5) always holds the walker, by its own check in US47World::OnLand besides the land's out-of-bounds list. 1 on, 0 as before."));
 TAutoConsoleVariable<int32> CVarResumeProbe(TEXT("s47.pause.ResumeProbe"),1,
  TEXT("PLAYLOG-20261124: after the pause menu closes, time its resume steps and the first frames after it and log them when one was slow (1), or nothing (0, as before). Logging only."));
 TAutoConsoleVariable<float> CVarResumeCap(TEXT("s47.pause.ResumeCap"),1.f,
  TEXT("STALL-ROUTES-20261125: a frame watcher that sat out a pause (frames went by without it, more than this many seconds) starts a new ")
  TEXT("second when it ticks again, so the paused minutes are not counted as slow seconds (the \"slow frames ... seconds=3\" after Tom's ")
  TEXT("4-minute pause, 24 Nov); 0: they are, as before. Logging only."));
 constexpr int32 ProbeFrames=4;
 constexpr double ProbeSlowMs=150.;
 struct FProbe
 {
  int32 Left=0;
  double PausedFor=0;
  FString Steps,Frames;
  double WebMs=-1; // STALL-ROUTES-20261125: the world actor's tick since the last frame said (-1: it did not tick)
  bool bSlow=false;
 } Probe;
}

bool S47PlaylogFix::StopHintOnce(){return CVarStopHintOnce.GetValueOnGameThread()!=0;}
bool S47PlaylogFix::StopHintClears(){return CVarStopHintClears.GetValueOnGameThread()!=0;}
bool S47PlaylogFix::SiteFenceWalk(){return CVarSiteFenceWalk.GetValueOnGameThread()!=0;}
bool S47PlaylogFix::SiteFenceOpen(){return CVarSiteFenceOpen.GetValueOnGameThread()!=0;}
bool S47PlaylogFix::IsRanchFenceBox(double MinX,double MaxX,double MinZ,double MaxZ)
{
 const auto Is=[](double A,double B){return FMath::Abs(A-B)<.01;};
 return (Is(MinX,-18.6)&&Is(MaxX,46.5)&&Is(MinZ,34.5)&&Is(MaxZ,34.5))||(Is(MinX,46.5)&&Is(MaxX,46.5)&&Is(MinZ,-19.9)&&Is(MaxZ,34.5));
}
bool S47PlaylogFix::StopHintRearm(bool bOnce,double Moved,double SinceSaid)
{
 if(!bOnce)return true;
 return FMath::IsFinite(Moved)&&FMath::IsFinite(SinceSaid)&&Moved>=StopHintMoved&&SinceSaid>=StopHintGap;
}
FString S47PlaylogFix::SlipLine(double Clock)
{
 const double Hour=FMath::IsFinite(Clock)?FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.:8.;
 return Hour<8?FString(TEXT("On this morning's 08:00 slip.")):FString(TEXT("On tomorrow's 08:00 slip."));
}
bool S47PlaylogFix::ResumeProbe(){return CVarResumeProbe.GetValueOnGameThread()!=0;}
void S47PlaylogFix::ResumeBegin(double PausedSeconds)
{
 Probe=FProbe();
 if(!ResumeProbe())return;
 Probe.Left=ProbeFrames;Probe.PausedFor=PausedSeconds;
}
void S47PlaylogFix::ResumeStep(const TCHAR* What,double Ms)
{
 if(Probe.Left<=0)return;
 Probe.Steps+=FString::Printf(TEXT(" %s %.1f ms;"),What,Ms);
 Probe.bSlow|=Ms>=ProbeSlowMs;
}
void S47PlaylogFix::ResumeFrame(double StepMs,double AudioMs)
{
 if(Probe.Left<=0)return;
 // (FApp's delta is the whole frame before this one: a stall outside our step shows there, not in StepMs)
 const double FrameMs=FApp::GetDeltaTime()*1000.;
 Probe.Frames+=FString::Printf(TEXT(" [frame %.0f ms, step %.1f ms, audio %.1f ms, world actor %s]"),FrameMs,StepMs,AudioMs,
  Probe.WebMs<0?TEXT("no tick"):*FString::Printf(TEXT("%.1f ms"),Probe.WebMs));
 Probe.bSlow|=StepMs>=ProbeSlowMs||AudioMs>=ProbeSlowMs||FrameMs>=ProbeSlowMs||Probe.WebMs>=ProbeSlowMs;
 Probe.WebMs=-1;
 if(--Probe.Left>0)return;
 if(Probe.bSlow){UE_LOG(LogS47PlaylogFix,Warning,TEXT("S47: resume probe: a pause of %.0f s ended slowly. Resume:%s frames after it:%s"),Probe.PausedFor,*Probe.Steps,*Probe.Frames);}
 else{UE_LOG(LogS47PlaylogFix,Display,TEXT("S47: resume probe: a pause of %.0f s ended without a slow frame"),Probe.PausedFor);}
 Probe=FProbe();
}

void S47PlaylogFix::ResumeWeb(double Ms)
{
 if(Probe.Left<=0||!FMath::IsFinite(Ms))return;
 Probe.WebMs=FMath::Max(0.,Probe.WebMs)+Ms;
}
double S47PlaylogFix::ResumeCap(){const float V=CVarResumeCap.GetValueOnGameThread();return FMath::IsFinite(V)?FMath::Max(0.f,V):0.;}
bool S47PlaylogFix::PausedGap(uint64 FramesBetween,double GapSeconds,double Cap)
{
 return Cap>0&&FramesBetween>1&&FMath::IsFinite(GapSeconds)&&GapSeconds>Cap;
}

bool S47PlaylogFix::SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 auto Check=[&](bool C,const TCHAR* What){Lines.Add(FString(C?TEXT("PASS "):TEXT("FAIL "))+What);bOk&=C;};
 Check(PausedGap(7000,240.,1.)&&!PausedGap(1,2.,1.)&&!PausedGap(7000,240.,0.)&&!PausedGap(3,.5,1.)&&!PausedGap(7000,FMath::Sqrt(-1.),1.),
  TEXT("STALL-ROUTES-1125: a watcher that sat out 4 paused minutes starts a new second; one 2 s frame it ticked through is still slow; cap 0: as before"));
 Check(StopHintRearm(false,0.,0.)&&!StopHintRearm(true,0.,600.)&&!StopHintRearm(true,StopHintMoved+1.,StopHintGap-1.)&&StopHintRearm(true,StopHintMoved,StopHintGap)
  &&!StopHintRearm(true,FMath::Sqrt(-1.),600.),
  TEXT("PLAYLOG-1124: the truck's stop hint comes again only once it has moved 5 m and 30 s have gone (off: at every spin of the wheels, as before)"));
 const FString Day=SlipLine(14*3600.+44*60.),Night=SlipLine(86400.+2*3600.),Eight=SlipLine(86400.+8*3600.);
 Check(Day==TEXT("On tomorrow's 08:00 slip.")&&Eight==Day&&Night==TEXT("On this morning's 08:00 slip.")&&!Day.ToLower().Contains(TEXT("taken")),
  TEXT("PLAYLOG-1124: a first-day chore done at 14:44 is on tomorrow's 08:00 slip, one done at 02:00 on this morning's"));
 return bOk;
}
