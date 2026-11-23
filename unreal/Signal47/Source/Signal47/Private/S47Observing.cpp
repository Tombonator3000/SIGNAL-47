#include "S47Observing.h"

// STORY-OUT-20261123 (slice 2): the table of the four sources and its checks; the Story evening's schedule that ran them is gone (S47Observing.h).

namespace
{
 FS47Profile Card(const TCHAR* Stage, const TCHAR* Text, double F, double FTol, double G0, double G1, double B0, double B1, double A0, double A1, const TCHAR* Note)
 {
  FS47Profile P; P.Stage = Stage; P.Action = TEXT("START RUN"); P.Card = Text; P.bCardIsTaped = false;
  P.F = F; P.FTol = FTol; P.Gain[0] = G0; P.Gain[1] = G1; P.Bw[0] = B0; P.Bw[1] = B1; P.Az[0] = A0; P.Az[1] = A1; P.Note = Note;
  return P;
 }
}

// Positions are for the site on 13 April 1986 (MST): 3C 286 az 69 el 25 at 19:00,
// B1133+16 az 112 el 54 at 19:50, Virgo A az 146 el 65 at 22:05. The console turns 0..180.
const TArray<FS47Observing::FRun>& FS47Observing::Runs()
{
 static const TArray<FRun> List = {
  { TEXT("cal3c286"), TEXT("3C 286"), TEXT("19:00 pointing check on 3C 286"), TEXT("printer"), -5 * 3600., 35, 12, 25,
   Card(TEXT("OBS 1/4"), TEXT("SCHEDULE 1/4  19:00  POINTING CHECK 3C 286  /  CONTINUUM 1419.900 MHz  /  AZ 070  /  GAIN 50-60  /  BW 50-70"),
    1419.9, .02, 50, 60, 50, 70, 66, 74, TEXT("19:00. Pointing check on 3C 286. A clean cross, flux within two percent of the catalogue."))},
  { TEXT("psr1133"), TEXT("PSR B1133+16"), TEXT("19:50 timing check on pulsar B1133+16"), TEXT("printer"), -4 * 3600. - 10 * 60, 40, 18, 54,
   Card(TEXT("OBS 2/4"), TEXT("SCHEDULE 2/4  19:50  PULSAR TIMING PSR B1133+16  /  1419.600 MHz, OFF THE LINE  /  AZ 112  /  GAIN 65-80  /  BW 90-100"),
    1419.6, .03, 65, 80, 90, 100, 108, 116, TEXT("19:50. PSR B1133+16 on time, 1.18791 s. Some ticks on the speaker that were not the pulsar. Counted four, then seven."))},
  { TEXT("hidrift"), TEXT("HI strip 12"), TEXT("20:45 hydrogen-line drift scan, strip 12"), TEXT("opsTerminal"), -3 * 3600. - 15 * 60, 45, 20, 48,
   Card(TEXT("OBS 3/4"), TEXT("SCHEDULE 3/4  20:45  HI DRIFT SCAN, STRIP 12  /  HYDROGEN LINE 1420.380 MHz  /  AZ 090  /  GAIN 50-65  /  BW 10-24"),
    1420.38, .015, 50, 65, 10, 24, 86, 94, TEXT("20:45. Hydrogen drift scan, strip 12. Local arm at -3 km/s. 38 seconds of broadband noise at 21:12, flagged. Nothing in the aircraft log."))},
  { TEXT("vira"), TEXT("Virgo A"), TEXT("22:05 flux check on Virgo A"), TEXT("crtLeft"), -1 * 3600. - 55 * 60, 45, 14, 64,
   Card(TEXT("OBS 4/4"), TEXT("SCHEDULE 4/4  22:05  FLUX CHECK VIRGO A  /  CONTINUUM 1419.900 MHz  /  AZ 146  /  GAIN 45-60  /  BW 40-60"),
    1419.9, .02, 45, 60, 40, 60, 142, 150, TEXT("22:05. Virgo A, 198 Jy, phase stable. Drive 14 ran for three seconds with no command. The crickets stopped while it ran."))},
 };
 return List;
}

bool FS47Observing::SelfTest(TArray<FString>& Lines)
{
 bool bOk = true;
 const auto Check = [&](bool Good, const TCHAR* What) { Lines.Add(FString::Printf(TEXT("%s observing: %s"), Good ? TEXT("PASS") : TEXT("FAIL"), What)); bOk &= Good; };
 const auto& R = Runs();
 bool Ordered = R.Num() == 4, Reachable = true, Windows = true, ClearOfRelay = true;
 const FS47Profile& Relay = S47Signal::Profiles()[1];
 for (int32 I = 0; I < R.Num(); ++I)
 {
  if (I && R[I].Slot < R[I - 1].Slot + R[I - 1].Minutes * 60) Ordered = false;
  if (R[I].P.Az[0] < 0 || R[I].P.Az[1] > 180 || R[I].P.F < S47Signal::FMin || R[I].P.F > S47Signal::FMax) Reachable = false;
  FS47Rx Rx; Rx.Frequency = R[I].P.F; Rx.Gain = (R[I].P.Gain[0] + R[I].P.Gain[1]) / 2; Rx.Bandwidth = (R[I].P.Bw[0] + R[I].P.Bw[1]) / 2; Rx.Azimuth = (R[I].P.Az[0] + R[I].P.Az[1]) / 2;
  if (!Rx.Pass(R[I].P)) Windows = false;
  if (Rx.Pass(Relay)) ClearOfRelay = false;
  Rx.Azimuth = R[I].P.Az[1] + 6; if (Rx.Pass(R[I].P)) Windows = false;
 }
 Check(Ordered, TEXT("four runs in clock order without overlap"));
 Check(Reachable, TEXT("every run is inside the console's azimuth and frequency range"));
 Check(Windows, TEXT("each card's centre passes and an off-source azimuth fails"));
 Check(ClearOfRelay, TEXT("no run's setting is mistaken for the 1420.1 relay notch"));
 return bOk;
}
