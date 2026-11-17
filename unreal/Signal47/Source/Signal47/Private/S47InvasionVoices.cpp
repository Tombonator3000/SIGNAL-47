#include "S47InvasionVoices.h"
#include "S47Audio.h"
#include "S47WebAudio.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47InvasionVoices, Log, All);

// INVASION-VOICES-20261116: see S47InvasionVoices.h.
namespace S47InvasionVoice
{
 const TCHAR* KindFile(S47AlienAI::EKind K)
 {
  using S47AlienAI::EKind;
  switch (K)
  {
  case EKind::Small: return TEXT("small");
  case EKind::Pale: return TEXT("pale");
  case EKind::Tall: return TEXT("tall");
  case EKind::Crab: return TEXT("crab");
  case EKind::Nordic: return TEXT("nordic");
  case EKind::Cosmic: return TEXT("cosmic");
  default: return TEXT("pale");
  }
 }
 const TCHAR* EventFile(EEvent E)
 {
  switch (E)
  {
  case EEvent::Attack: return TEXT("attack");
  case EEvent::Hit: return TEXT("hit");
  case EEvent::Death: return TEXT("death");
  default: return TEXT("notice");
  }
 }
 FString Key(S47AlienAI::EKind K, EEvent E, int32 Take)
 {
  return FString::Printf(TEXT("iv:%s_%s_%d"), KindFile(K), EventFile(E), FMath::Clamp(Take, 0, Takes - 1));
 }
}

bool FS47InvasionVoices::Load(US47Audio* Audio)
{
 Drop();
 if (!Audio || !Audio->Ctx.IsValid()) return false;
 Au = Audio;
 const FString Folder = FPaths::ProjectContentDir() / TEXT("Audio/Raw/sound_design/invasion_voices");
 FString Text;
 if (!FFileHelper::LoadFileToString(Text, *(Folder / TEXT("manifest.json")), FFileHelper::EHashOptions::None, FILEREAD_Silent))
 {
  UE_LOG(LogS47InvasionVoices, Display, TEXT("S47: INVASION voices: none staged (Tools/music/invasion_voices.py); the shooter's own sounds play"));
  return false;
 }
 TSharedPtr<FJsonObject> J;
 const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
 if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J.IsValid() || !J->TryGetArrayField(TEXT("rows"), Rows)) return false;
 for (const TSharedPtr<FJsonValue>& V : *Rows)
 {
  const TSharedPtr<FJsonObject> R = V.IsValid() ? V->AsObject() : nullptr;
  FString File;
  if (!R.IsValid() || !R->TryGetStringField(TEXT("file"), File) || File.Contains(TEXT("/")) || File.Contains(TEXT("\\")) || !File.EndsWith(TEXT(".wav"))) continue;
  TArray<uint8> Bytes;
  if (!FFileHelper::LoadFileToArray(Bytes, *(Folder / File), FILEREAD_Silent)) continue;
  const TSharedPtr<FS47AudioBuffer> B = S47Wa::DecodeWav(Bytes);
  if (!B.IsValid()) continue;
  const FString K = TEXT("iv:") + FPaths::GetBaseFilename(File);
  Audio->Buf.Add(K, B);
  Keys.Add(K);
  Seconds.Add(K, B->Duration());
 }
 UE_LOG(LogS47InvasionVoices, Display, TEXT("S47: INVASION voices: %d takes"), Keys.Num());
 return Keys.Num() > 0;
}

void FS47InvasionVoices::Drop()
{
 if (US47Audio* A = Au.Get()) for (const FString& K : Keys) A->Buf.Remove(K);
 for (FVoice& V : Live) if (V.Src.IsValid()) V.Src->Stop();
 Keys.Reset(); Seconds.Reset(); Live.Reset(); LastBy.Reset();
}

int32 FS47InvasionVoices::Speaking(double Now) const
{
 int32 N = 0;
 for (const FVoice& V : Live) N += V.Until > Now;
 return N;
}

int32 FS47InvasionVoices::Slot(double Now, int32 R) const
{
 int32 Oldest = INDEX_NONE;
 for (int32 I = 0; I < Live.Num(); ++I)
 {
  if (Live[I].Until <= Now) return I;
  if (Live[I].Rank < R && (Oldest == INDEX_NONE || Live[I].Until < Live[Oldest].Until)) Oldest = I;
 }
 return Live.Num() < S47InvasionVoice::MostVoices ? Live.Num() : Oldest;
}

bool FS47InvasionVoices::Say(S47AlienAI::EKind K, S47InvasionVoice::EEvent E, const FVector& At, const FVector& Ear, double Now, int32 Body, double Scale)
{
 using namespace S47InvasionVoice;
 US47Audio* A = Au.Get();
 if (!A || Keys.IsEmpty()) return false;
 const double Dist = FVector::Dist(At, Ear);
 if (Dist > VoiceReach) return false;
 // one body does not talk over itself, but its death always comes
 if (const double* Was = LastBy.Find(Body); Was && Now - *Was < Gap && E != EEvent::Death) return false;
 const FString Name = Key(K, E, Turn++ % Takes);
 const FString Use = Seconds.Contains(Name) ? Name : Key(K, E, 0);
 if (!Seconds.Contains(Use)) return false;
 const int32 R = Rank(E), Idx = Slot(Now, R);
 if (Idx == INDEX_NONE) return false;
 if (Idx < Live.Num() && Live[Idx].Until > Now && Live[Idx].Src.IsValid()) Live[Idx].Src->Stop();
 FS47Sound O;
 O.Gain = float(.8 * FMath::Clamp(Scale, 0., 1.) * DistanceGain(Dist));
 O.Rate = float(FMath::FRandRange(.96f, 1.04f));
 O.Lp = float(AirLp(Dist));
 O.At = At;
 // (a panner with a reference of four metres: they are heard across the yard, not only at arm's length)
 O.DestNode = A->Spatial(At, 4.f);
 const FS47Play P = A->Sfx(Use, O);
 if (!P) return false;
 FVoice V; V.Until = Now + Seconds.FindRef(Use) / FMath::Max(.5, double(O.Rate)); V.Rank = R; V.Body = Body; V.Src = P.Src;
 if (Idx < Live.Num()) Live[Idx] = V; else Live.Add(V);
 LastBy.Add(Body, Now);
 return true;
}

bool FS47InvasionVoices::SelfTest(TArray<FString>& Lines)
{
 using namespace S47InvasionVoice;
 bool bOk = true;
 const auto Check = [&](bool bGood, const TCHAR* What) { Lines.Add(FString::Printf(TEXT("%s invasion voices: %s"), bGood ? TEXT("ok") : TEXT("FAIL"), What)); bOk &= bGood; };
 bool bNames = true;
 TSet<FString> Seen;
 for (int32 K = 0; K < int32(S47AlienAI::EKind::Num); ++K) Seen.Add(KindFile(S47AlienAI::EKind(K)));
 bNames &= Seen.Num() == 6 && Key(S47AlienAI::EKind::Tall, EEvent::Death, 1) == TEXT("iv:tall_death_1") && Key(S47AlienAI::EKind::Crab, EEvent::Notice, 7) == TEXT("iv:crab_notice_1");
 Check(bNames, TEXT("each of the six kinds has its own voice files, named <kind>_<event>_<take>"));
 Check(DistanceGain(3) == 1. && DistanceGain(30) < 1. && DistanceGain(30) > DistanceGain(40) && DistanceGain(VoiceReach) < 1e-9 && AirLp(2) > 8000. && AirLp(VoiceReach) < 2000.,
  TEXT("a voice further off is quieter and duller, and gone at the reach"));
 Check(Rank(EEvent::Death) > Rank(EEvent::Attack) && Rank(EEvent::Attack) > Rank(EEvent::Hit) && Rank(EEvent::Hit) > Rank(EEvent::Notice), TEXT("a death outranks an attack, an attack a hit, a hit a notice"));
 {
  FS47InvasionVoices V;
  for (int32 I = 0; I < MostVoices; ++I) { FVoice F; F.Until = 10; F.Rank = Rank(EEvent::Notice); V.Live.Add(F); }
  const bool bFullLow = V.Slot(1, Rank(EEvent::Notice)) == INDEX_NONE, bDeathIn = V.Slot(1, Rank(EEvent::Death)) != INDEX_NONE, bFreeLater = V.Slot(11, Rank(EEvent::Notice)) == 0;
  Check(bFullLow && bDeathIn && bFreeLater && V.Speaking(1) == MostVoices && V.Speaking(11) == 0,
   TEXT("never more than four voices: a notice waits while all speak, a death takes the oldest lesser one's place, a finished one frees its place"));
 }
 Check(FreeformMay(100, 0, 20, .2) && !FreeformMay(100, 90, 20, .2) && !FreeformMay(100, 0, 3, .2) && !FreeformMay(100, 0, VoiceReach + 1, .2) && !FreeformMay(100, 0, 20, .9)
  && FreeformScale < 1. && FreeformGap >= 20.,
  TEXT("Freeform's figures speak sparingly: one voice in 25 s at most, one time in two, quieter than in INVASION, never from right beside you nor past the reach"));
 Check(FreeformFirstMay(20, 0) && FreeformFirstMay(15, .1) && !FreeformFirstMay(12, 0) && !FreeformFirstMay(30, .9) && !FreeformFirstMay(30, .5) && FirstFromM > FreeformNearM,
  TEXT("LOOP-R4C: the first voice of a game comes from behind: fifteen metres off or more, never where the player looks"));
 return bOk;
}
