#include "S47Audio.h"
#include "S47Rx.h"
#include "S47ReceiverTexture.h"
#include "S47RxSearch.h"
#include "S47NumbersStation.h"
#include "S47SignalBasis.h"
#include "S47SignalInstrument.h"
#include "S47SignalKept.h"
#include "S47Observing.h"

void US47Audio::ReceiverTextureStop(FReceiverTextureGraph& G)
{
 if(!Ctx||!G.Source)return;
 FS47AudioContext::FBatch Batch(*Ctx);
 const double T=Ctx->CurrentTime();
 for(auto Gain:{G.SignalGain,G.NoiseGain}){Gain->Gain.CancelAndHoldAtTime(T);Gain->Gain.LinearRampToValueAtTime(0,T+.06);}
 G.Source->Stop(T+.07);G.Noise->Stop(T+.07);G=FReceiverTextureGraph();
}
void US47Audio::ReceiverTextureFrame(FReceiverTextureGraph& G,const FString& Id,double Gain,double Bandwidth,double Quality,double Offset,int32 TextureVersion,double SignalMul,double NoiseMul)
{
 if((TextureVersion!=1&&TextureVersion!=2)||!Ctx||!FMath::IsFinite(Gain)||!FMath::IsFinite(Bandwidth)||!FMath::IsFinite(Quality)||!FMath::IsFinite(Offset)){ReceiverTextureStop(G);return;}
 const double T=Ctx->CurrentTime();
 if(G.Source&&(G.Id!=Id||G.Version!=TextureVersion||(Offset>=0&&FMath::Abs(Offset-(G.Offset+T-G.Started))>.25)))ReceiverTextureStop(G);
 if(!G.Source)
 {
  // Fixed small catalogue, cached once. No per-frame PCM generation or global RNG.
  const FString StableId=Id.Left(80);
  const FString CacheId=StableId+FString::Printf(TEXT("|v%d|"),TextureVersion);
  for(int32 I=0;I<2;++I)
  {
   const FString Key=CacheId+FString::FromInt(I);
   if(!ReceiverBuffers.Contains(Key))ReceiverBuffers.Add(Key,S47ReceiverTexture::MakeLoop(Ctx.ToSharedRef(),S47ReceiverTexture::Seed(StableId),I==0?S47ReceiverTexture::ELayer::Source:S47ReceiverTexture::ELayer::Static,1.f,TextureVersion));
  }
  FS47AudioContext::FBatch Batch(*Ctx);
  G.Id=Id;G.Version=TextureVersion;G.Started=T;G.Offset=FMath::Max(0.,Offset);
  G.Source=Ctx->CreateBufferSource();G.Noise=Ctx->CreateBufferSource();
  G.Source->Buffer=ReceiverBuffers[CacheId+TEXT("0")];G.Noise->Buffer=ReceiverBuffers[CacheId+TEXT("1")];
  G.Source->bLoop=G.Noise->bLoop=true;
  G.SignalGain=Ctx->CreateGain();G.NoiseGain=Ctx->CreateGain();G.SignalGain->Gain.SetValue(0);G.NoiseGain->Gain.SetValue(0);
  G.Filter=Ctx->CreateBiquadFilter();G.Filter->SetType(TEXT("lowpass"));G.Filter->Q.SetValue(.65);
  G.Source->Connect(G.SignalGain);G.Noise->Connect(G.NoiseGain);G.SignalGain->Connect(G.Filter);G.NoiseGain->Connect(G.Filter);G.Filter->Connect(SfxBus);
  const double From=FMath::Fmod(G.Offset,S47ReceiverTexture::LoopSeconds);
  G.Source->Start(T,From);G.Noise->Start(T,From);
 }
 FS47AudioContext::FBatch Batch(*Ctx);
 const float Q=FMath::Clamp(Quality,0.,1.),Level=.42*FMath::Clamp(Gain/100.,0.,1.);
 G.SignalGain->Gain.SetTargetAtTime(S47ReceiverTexture::SourceLevel(Q,Level)*SignalMul,T,.10);
 G.NoiseGain->Gain.SetTargetAtTime(S47ReceiverTexture::StaticLevel(Q,Level)*NoiseMul,T,.04);
 G.Filter->Frequency.SetTargetAtTime(650.+3300.*FMath::Sqrt(FMath::Clamp(Bandwidth/100.,0.,1.)),T,.08);
}

// Freeform monitor: source texture emerges through receiver noise as actual
// tuning AND physical reception improve. Story's carrier/signature stay separate.
void US47Audio::MonitorReceiver(const FS47Rx& Rx,const FS47Profile& Profile,const FString& SourceId,double Reception,int32 TextureVersion)
{
 // SIGNAL-EXT-03 (S47SignalInstrument.h): the session's frame for this monitor, taken every call so that it never outlives its frame
 const S47SignalInstrument::FMonitor Shape=S47SignalInstrument::TakeMonitor();
 const double Quality=Rx.Quality(Profile)*FMath::Clamp(Reception,0.,1.);
 if((TextureVersion!=1&&TextureVersion!=2)||!Ctx||!Rx.bPowered||!FMath::IsFinite(Reception)||!FMath::IsFinite(Quality)||!FMath::IsFinite(Rx.Frequency)||!FMath::IsFinite(Rx.Gain)||!FMath::IsFinite(Rx.Bandwidth)){ReceiverMonitorOff();return;}
 bReceiverMonitor=true;
 // Atmosphere of a live search, on the monitor only, never in a recording or its measured pulses:
 // the static scrapes, the wanted signal swells harder as the search closes on 100 %, and now
 // and then another station's telegraph key is faintly in the band.
 const double T=Ctx->CurrentTime();
 auto Hash=[](double N){const double V=FMath::Sin(N*12.9898)*43758.5453;return V-FMath::FloorToDouble(V);};
 const double Scrape=.5+.9*Hash(FMath::FloorToDouble(T*11.))*(.5+.5*FMath::Sin(T*.73));
 const double Near=FMath::SmoothStep(.55,1.,Quality);
 // SIGNAL-EXT-02: a card source's own rhythm (S47SignalBasis) is what swells now, from the session (its beats and Swell on the
 // reception it passes in): the old .84 s swell, the same for every source, gives way to a steady lift as the search closes on it.
 const double Swell=S47SignalBasis::On()&&S47SignalBasis::SourceOfId(SourceId)>=0?1.+.35*Near:1.+1.1*Near*FMath::Pow(.5+.5*FMath::Sin(T*2.*PI/.84),3.);
 // SIGNAL-EXT-03: a card source's monitor as the dials shape it (the band's own hiss, the clipping's grit, the cut source, the filter
 // opening as it clips) and as far off as it is heard (the TRACKING desk); without the session's frame, or with the switch off, as before
 const bool bShaped=Shape.bSet&&S47SignalInstrument::On()&&S47SignalBasis::SourceOfId(SourceId)>=0;
 const double Far=bShaped?FMath::Clamp(Shape.Far,0.,1.):1.;
 ReceiverTextureFrame(ReceiverTexture,SourceId,Rx.Gain*Far,bShaped&&Shape.Bandwidth>=0?Shape.Bandwidth:Rx.Bandwidth,Quality,-1,TextureVersion,bShaped?Swell*Shape.SignalMul:Swell,bShaped?Scrape*Shape.NoiseMul:Scrape);
 const int64 Slot=int64(FMath::FloorToDouble(T/6.));
 if(Slot!=ReceiverStationSlot)
 {
  ReceiverStationSlot=Slot;
  // SIGNAL-EXT-05 (S47SignalInstrument.h): with the session's neighbour (its own frequency, heard as far as the band reaches it and drawn
  // where it keys) this random key, which no display showed, gives way to it
  if(!(bShaped&&Shape.bOwnNeighbour)&&Hash(double(Slot))<.5&&Quality<.97)
  {
   // Well away from the 820/1240 Hz measured pulses.
   const float Freq=float(470.+290.*Hash(Slot*1.7));const float Level=float(.016*(1.-.7*Near)*Far);float At=0;
   const int32 Marks=3+int32(5.*Hash(Slot*2.3));
   for(int32 I=0;I<Marks;++I){const float Len=Hash(Slot+I*3.1)<.4?.27f:.09f;Beep(Freq,Len,Level,At,TEXT("sine"));At+=Len+.09f;}
  }
 }
}
void US47Audio::ReceiverMonitorOff()
{
 S47SignalInstrument::TakeMonitor();
 ReceiverStationSlot=-1;
 if(!bReceiverMonitor)return;
 bReceiverMonitor=false;ReceiverTextureStop(ReceiverTexture);
}
void US47Audio::MonitorReceiverRecording(const FString& SourceId,double Gain,double Bandwidth,double Quality,double Cursor,int32 TextureVersion)
{
 // SIGNAL-EXT-04 (S47SignalKept.h): the session's frame for the tape, a take kept as heard (the source's and the static's share at that
 // stretch), taken every call so that it never outlives its frame; without it, or with the switch off, as before
 double SignalMul=1.,NoiseMul=1.;
 const bool bKept=S47SignalKept::TakeTape(SignalMul,NoiseMul)&&S47SignalKept::On()&&S47SignalBasis::SourceOfId(SourceId)>=0;
 if(Cursor<0){ReceiverRecordingOff();return;}
 ReceiverTextureFrame(ReceiverTape,SourceId,Gain,Bandwidth,Quality,Cursor,TextureVersion,bKept?SignalMul:1.,bKept?NoiseMul:1.);
}
void US47Audio::ReceiverRecordingOff()
{
 double SignalMul=1.,NoiseMul=1.;
 S47SignalKept::TakeTape(SignalMul,NoiseMul);
 ReceiverTextureStop(ReceiverTape);
}

bool US47Audio::ReceiverMonitorSelfTest(TArray<FString>& Lines)
{
 bool Good=S47ReceiverTexture::SelfTest(Lines);
 auto Check=[&](bool Ok,const TCHAR* Name){Good&=Ok;Lines.Add(FString::Printf(TEXT("%s receiver monitor: %s"),Ok?TEXT("PASS"):TEXT("FAIL"),Name));};
 auto* A=NewObject<US47Audio>();A->Unlock(false,false);
 auto Render=[&]()
 {
  const int32 N=48000;TArray<float> PCM;PCM.SetNumZeroed(N*2);A->Ctx->Render(PCM.GetData(),N,2);
  double Energy=0;bool Finite=true;for(int32 I=N;I<PCM.Num();++I){Finite&=FMath::IsFinite(PCM[I])&&FMath::Abs(PCM[I])<1.;Energy+=double(PCM[I])*PCM[I];}
  Check(Finite,TEXT("rendered PCM is finite and below clipping"));return FMath::Sqrt(Energy/N);
 };
 const FS47Profile& P=S47Signal::Profiles()[0];FS47Rx Rx;Rx.bPowered=true;
 Rx.Frequency=P.F;Rx.Gain=P.Gain[0];Rx.Bandwidth=P.Bw[0];Rx.Azimuth=(P.Az[0]+P.Az[1])*.5;
 A->MonitorReceiver(Rx,P);const double Locked=Render();
 Check(A->ReceiverMonitorOn()&&Locked>.005,TEXT("locked receiver renders audible source texture"));
 Rx.Gain=P.Gain[1];A->MonitorReceiver(Rx,P);const double Higher=Render();
 Check(Higher>Locked*1.1,TEXT("gain changes audible level inside the accepted window"));
 const double Narrow=A->ReceiverTexture.Filter->Frequency.Value();Rx.Bandwidth=P.Bw[1];A->MonitorReceiver(Rx,P);Render();
 Check(A->ReceiverTexture.Filter->Frequency.Value()>Narrow+100,TEXT("bandwidth changes the rendered noise filter within the accepted window"));
 Rx.Frequency=P.F+.4;A->MonitorReceiver(Rx,P);const double Searching=Render();
 Check(Searching>.0001&&FMath::Abs(Searching-Locked)>.0001,TEXT("off-frequency search renders a different noise-dominated signal"));
 Check(A->ReceiverTexture.SignalGain->Gain.Value()<1e-4,TEXT("off-frequency search hides source structure"));
 Rx.Frequency=P.F;A->MonitorReceiver(Rx,P,TEXT("receiver"),0);Render();
 Check(A->ReceiverTexture.SignalGain->Gain.Value()<1e-4,TEXT("unpointed array cannot expose a perfectly tuned source"));
 Rx.bPowered=false;A->MonitorReceiver(Rx,P);const double Silent=Render();
 Check(!A->ReceiverMonitorOn()&&Silent<1e-5,TEXT("power loss releases the monitor and fades PCM to silence"));
 Rx.bPowered=true;Rx.Frequency=P.F;A->MonitorReceiver(Rx,P);Render();A->ReceiverMonitorOff();
 Check(Render()<1e-5&&!A->ReceiverMonitorOn(),TEXT("leaving the receiver fades it to silence"));
 A->MonitorReceiverRecording(TEXT("freeform-source-1"),60,50,1,0);const double Tape=Render();
 A->ReceiverMonitorOff();Check(Render()>.001&&Tape>.001,TEXT("live monitor release leaves separately owned tape playing"));
 const auto V1Buffer=A->ReceiverTape.Source->Buffer;
 A->MonitorReceiverRecording(TEXT("freeform-source-1"),60,50,1,0,2);Render();
 Check(A->ReceiverTape.Version==2&&A->ReceiverTape.Source->Buffer!=V1Buffer,TEXT("v2 playback uses a version-specific cached graph"));
 A->MonitorReceiverRecording(TEXT("freeform-source-1"),60,50,1,0,1);Render();
 Check(A->ReceiverTape.Version==1&&A->ReceiverTape.Source->Buffer==V1Buffer,TEXT("switching back restores the original v1 buffer without rewriting it"));
 A->ReceiverRecordingOff();Check(Render()<1e-5,TEXT("tape stop releases its graph"));
 A->StartCarrier();A->SetCarrier(.04,0,0);A->ReceiverMonitorOff();
 Check(Render()>.005,TEXT("inactive monitor does not mute the Story-owned carrier"));
 { // RX-SEARCH-SOUND-20261113: Tom's search layer, on a context of its own (the carrier above keeps playing on this one)
  auto* B=NewObject<US47Audio>();B->Unlock(false,false);Good&=FS47RxSearch::SelfTest(B,Lines);
 }
 { // NUMBERS-STATION-20261203: the numbers station's graph, on a context of its own
  auto* B=NewObject<US47Audio>();B->Unlock(false,false);Good&=FS47NumbersStation::GraphSelfTest(B,Lines);
 }
 { // SIGNAL-EXT-08: all four card sources, control reference vs original, tuning audibility, and clean release/restore
  auto* ExtA=NewObject<US47Audio>();ExtA->Unlock(false,false);
  auto ExtRender=[&]()
  {
   const int32 N=24000;TArray<float> PCM;PCM.SetNumZeroed(N*2);ExtA->Ctx->Render(PCM.GetData(),N,2);
   double Energy=0;bool bFin=true;for(int32 I=N/2;I<PCM.Num();++I){bFin&=FMath::IsFinite(PCM[I])&&FMath::Abs(PCM[I])<1.;Energy+=double(PCM[I])*PCM[I];}
   return bFin?FMath::Sqrt(Energy/N):-1.;
  };
  bool bAllSources=true,bTuning=true,bRelease=true;
  const auto& Runs=FS47Observing::Runs();
  for(int32 S=0;S<S47SignalBasis::Count&&S<Runs.Num();++S)
  {
   const FS47Profile& Prof=Runs[S].P;
   FS47Rx Dial;Dial.bPowered=true;Dial.Azimuth=.5*(Prof.Az[0]+Prof.Az[1]);Dial.Frequency=Prof.F;Dial.Gain=.5*(Prof.Gain[0]+Prof.Gain[1]);Dial.Bandwidth=.5*(Prof.Bw[0]+Prof.Bw[1]);
   const S47SignalInstrument::FHeard HeardDial=S47SignalInstrument::Dials(Dial,Prof);
   S47SignalInstrument::FMonitor Shape;Shape.bSet=true;Shape.Far=1.;Shape.SignalMul=HeardDial.Signal;Shape.NoiseMul=HeardDial.Noise;Shape.Bandwidth=HeardDial.Bandwidth;
   S47SignalInstrument::SetMonitor(Shape);
   const FString Id=FString::Printf(TEXT("freeform-source-%d"),S);
   ExtA->MonitorReceiver(Dial,Prof,Id,1.,2);
   const double CleanRms=ExtRender();
   bAllSources&=ExtA->ReceiverMonitorOn()&&CleanRms>.005&&!S47SignalInstrument::TakeMonitor().bSet;
   Dial.Bandwidth=FMath::Max(1.,Prof.Bw[0]-5.);
   const S47SignalInstrument::FHeard NarrowDial=S47SignalInstrument::Dials(Dial,Prof);
   Shape.SignalMul=NarrowDial.Signal;Shape.NoiseMul=NarrowDial.Noise;Shape.Bandwidth=NarrowDial.Bandwidth;
   S47SignalInstrument::SetMonitor(Shape);
   ExtA->MonitorReceiver(Dial,Prof,Id,1.,2);ExtRender();
   const double NarrowHz=ExtA->ReceiverTexture.Filter?ExtA->ReceiverTexture.Filter->Frequency.Value():0.;
   Dial.Bandwidth=FMath::Min(100.,Prof.Bw[1]+20.);
   const S47SignalInstrument::FHeard WideDial=S47SignalInstrument::Dials(Dial,Prof);
   Shape.SignalMul=WideDial.Signal;Shape.NoiseMul=WideDial.Noise;Shape.Bandwidth=WideDial.Bandwidth;
   S47SignalInstrument::SetMonitor(Shape);
   ExtA->MonitorReceiver(Dial,Prof,Id,1.,2);
   const double WideRms=ExtRender();
   const double WideHz=ExtA->ReceiverTexture.Filter?ExtA->ReceiverTexture.Filter->Frequency.Value():0.;
   bTuning&=WideHz>NarrowHz+150.&&WideRms>.001&&!S47SignalInstrument::TakeMonitor().bSet;
   ExtA->ReceiverMonitorOff();
   bRelease&=!ExtA->ReceiverMonitorOn()&&ExtRender()<1e-5&&!S47SignalInstrument::TakeMonitor().bSet;
  }
  S47SignalKept::SetTape(1.2,0.5);
  ExtA->MonitorReceiverRecording(TEXT("freeform-source-2"),55.,45.,.9,1.0,2);
  const double OrigRms=ExtRender();
  double LeakSig=-1.,LeakNoise=-1.;
  bRelease&=OrigRms>.005&&!S47SignalKept::TakeTape(LeakSig,LeakNoise);
  ExtA->ReceiverRecordingOff();
  const double OffTapeRms=ExtRender();
  S47SignalKept::SetTape(1.4,0.4);
  ExtA->ReceiverRecordingOff();
  bRelease&=OffTapeRms<1e-5&&!S47SignalKept::TakeTape(LeakSig,LeakNoise);
  ExtA->MonitorReceiverRecording(TEXT("freeform-reference"),55.,45.,1.,0.,2);
  const double CtrlRms=ExtRender();
  ExtA->ReceiverRecordingOff();
  bRelease&=CtrlRms>.005&&ExtRender()<1e-5;
  Check(bAllSources&&bTuning,TEXT("SIGNAL-EXT-08: all four card sources render shaped monitor audio with audible tuning response and zero leftover shape"));
  Check(bRelease,TEXT("SIGNAL-EXT-08: monitor and tape stops consume leftover shapes, render silence cleanly, and restore on next frame"));
  if(ExtA->Ctx.IsValid())ExtA->Ctx->Close();
 }
 return Good;
}
