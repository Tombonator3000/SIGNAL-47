#include "S47PlaylogFixes.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47PlaylogFix, Log, All);

namespace
{
 TAutoConsoleVariable<int32> CVarStopHintOnce(TEXT("s47.ui.StopHintOnce"),1,
  TEXT("PLAYLOG-20261124: the truck's \"Stopped. E: get out. K: turn the key\" hint is said again only after the truck has moved 5 m and 30 s have passed (1), or each time its speed reads over 2 m/s for a frame (0, as before)."));
 TAutoConsoleVariable<int32> CVarResumeProbe(TEXT("s47.pause.ResumeProbe"),1,
  TEXT("PLAYLOG-20261124: after the pause menu closes, time its resume steps and the first frames after it and log them when one was slow (1), or nothing (0, as before). Logging only."));
 constexpr int32 ProbeFrames=4;
 constexpr double ProbeSlowMs=150.;
 struct FProbe
 {
  int32 Left=0;
  double PausedFor=0;
  FString Steps,Frames;
  bool bSlow=false;
 } Probe;
}

bool S47PlaylogFix::StopHintOnce(){return CVarStopHintOnce.GetValueOnGameThread()!=0;}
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
 Probe.Frames+=FString::Printf(TEXT(" [frame %.0f ms, step %.1f ms, audio %.1f ms]"),FrameMs,StepMs,AudioMs);
 Probe.bSlow|=StepMs>=ProbeSlowMs||AudioMs>=ProbeSlowMs||FrameMs>=ProbeSlowMs;
 if(--Probe.Left>0)return;
 if(Probe.bSlow){UE_LOG(LogS47PlaylogFix,Warning,TEXT("S47: resume probe: a pause of %.0f s ended slowly. Resume:%s frames after it:%s"),Probe.PausedFor,*Probe.Steps,*Probe.Frames);}
 else{UE_LOG(LogS47PlaylogFix,Display,TEXT("S47: resume probe: a pause of %.0f s ended without a slow frame"),Probe.PausedFor);}
 Probe=FProbe();
}

bool S47PlaylogFix::SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 auto Check=[&](bool C,const TCHAR* What){Lines.Add(FString(C?TEXT("PASS "):TEXT("FAIL "))+What);bOk&=C;};
 Check(StopHintRearm(false,0.,0.)&&!StopHintRearm(true,0.,600.)&&!StopHintRearm(true,StopHintMoved+1.,StopHintGap-1.)&&StopHintRearm(true,StopHintMoved,StopHintGap)
  &&!StopHintRearm(true,FMath::Sqrt(-1.),600.),
  TEXT("PLAYLOG-1124: the truck's stop hint comes again only once it has moved 5 m and 30 s have gone (off: at every spin of the wheels, as before)"));
 const FString Day=SlipLine(14*3600.+44*60.),Night=SlipLine(86400.+2*3600.),Eight=SlipLine(86400.+8*3600.);
 Check(Day==TEXT("On tomorrow's 08:00 slip.")&&Eight==Day&&Night==TEXT("On this morning's 08:00 slip.")&&!Day.ToLower().Contains(TEXT("taken")),
  TEXT("PLAYLOG-1124: a first-day chore done at 14:44 is on tomorrow's 08:00 slip, one done at 02:00 on this morning's"));
 return bOk;
}
