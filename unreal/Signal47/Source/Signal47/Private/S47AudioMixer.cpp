// Unreal-only recording workshop, sharing the game's runtime graph and mixer.
#include "S47Audio.h"
#include "S47Score.h"
#include "S47Ambience.h"
#include "S47FieldRadio.h"
#include "S47SignalVoice.h"
#include "S47ReceiverSound.h"
#include "S47Rx.h"
#include "S47Observing.h"
#include "S47SignalBasis.h"
#include "S47SignalInstrument.h"
#include "S47SignalKept.h"
#include "S47Web.h"
#include "S47Three.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47SoundWorkshop, Log, All);

namespace
{
// T16-09: out of the control room this long with the modem going, and its sound is stopped (US47Audio::StepTransferWalls).
constexpr double TransferLeaveSeconds = 1.5;

bool SafeName(const FString& S)
{
	if (S.IsEmpty() || S.Len() > 80) return false;
	for (const TCHAR C : S) if (!(C >= 'a' && C <= 'z') && !(C >= '0' && C <= '9') && C != '_') return false;
	return true;
}

bool SaveWave(const FString& Path, const TArray<float>& Samples)
{
	if (Samples.IsEmpty()) return false;
	for (float X : Samples) if (!FMath::IsFinite(X) || FMath::Abs(X) > 1) return false;
	TArray<uint8> Bytes;
	auto U32 = [&Bytes](uint32 V) { for (int I = 0; I < 4; ++I) Bytes.Add(uint8(V >> (8 * I))); };
	auto U16 = [&Bytes](uint16 V) { Bytes.Add(uint8(V)); Bytes.Add(uint8(V >> 8)); };
	auto Tag = [&Bytes](const char* S) { for (int I = 0; I < 4; ++I) Bytes.Add(uint8(S[I])); };
	Tag("RIFF"); U32(36 + Samples.Num() * 2); Tag("WAVE");
	Tag("fmt "); U32(16); U16(1); U16(2); U32(48000); U32(192000); U16(4); U16(16);
	Tag("data"); U32(Samples.Num() * 2);
	for (float X : Samples) U16(uint16(int16(FMath::Clamp(X, -1.f, 1.f) * 32767.f)));
	return FFileHelper::SaveArrayToFile(Bytes, *Path);
}
}

// ---- NOYT-ALL-20261130 ----
static TAutoConsoleVariable<int32> CVarNoYtAll(TEXT("s47.audio.NoYtAll"), 1, TEXT("NOYT-ALL-20261130: 1 (default): the bank sources made from YouTube references (fluorescent hum/flicker, contact, old_vhs, vhs_noise, broken_radio, radio_noise, modem, electrical_hum) are never loaded or played. CC0/public-domain clips stand in (hum0, contactor0, NASA saturn_bizarre), the title tape is the synthetic one and the PC modem is made in code. 0 = the old bank."));
bool US47Audio::NoYtAll() { return CVarNoYtAll.GetValueOnAnyThread() != 0; }
const TArray<FString>& US47Audio::YtBankNames()
{
	static const TArray<FString> Names = { TEXT("fluorescent_hum"), TEXT("fluorescent_flicker"), TEXT("contact"), TEXT("old_vhs"),
		TEXT("vhs_noise"), TEXT("broken_radio"), TEXT("radio_noise"), TEXT("modem"), TEXT("electrical_hum") };
	return Names;
}
bool US47Audio::IsYtBankName(const FString& Name) { return YtBankNames().Contains(Name); }
void US47Audio::NoYtSubstitute(TMap<FString, FS47MixAsset>& Bank)
{
	// CC0 stand-ins under the old keys, so the recipes and call sites (fluorescent_hum, fluorescent_start, SoundSource("contact")) stay as they are.
	for (const FString& N : YtBankNames()) Bank.Remove(N); // whatever the file held under these names is gone first
	const auto Put = [&Bank](const TCHAR* Key, const TSharedPtr<FS47AudioBuffer>& Clip) { if (Clip.IsValid() && Clip->Length() > 0) Bank.Add(Key, { Clip, false }); };
	Put(TEXT("fluorescent_hum"), FS47Ambience::NightClipAt(TEXT("hum"), 0));          // Freesound 453445, CC0
	Put(TEXT("fluorescent_flicker"), FS47Ambience::NightClipAt(TEXT("contactor"), 0)); // Freesound 807384, CC0
	if (const FS47MixAsset* Nasa = Bank.Find(TEXT("nasa_saturn_bizarre"))) { const FS47MixAsset Copy = *Nasa; Bank.Add(TEXT("contact"), Copy); } // NASA/JPL, public domain
}
bool US47Audio::NoYtDropsRecipe(const FS47MixRecipe& Recipe, const TMap<FString, FS47MixAsset>& Bank)
{
	for (const FS47MixLayer& L : Recipe.Layers) if (IsYtBankName(L.Source) && !Bank.Contains(L.Source)) return true;
	return false;
}
void US47Audio::NoYtFixRecipe(FS47MixRecipe& Recipe)
{
	// the offsets were cut for the YouTube files; the stand-in clips play whole
	for (FS47MixLayer& L : Recipe.Layers) if (L.Source == TEXT("fluorescent_hum") || L.Source == TEXT("fluorescent_flicker") || L.Source == TEXT("contact")) { L.Start = 0; L.Length = 0; }
}

bool US47Audio::LoadSoundBank(const FString& Path, TArray<FString>& Errors)
{
	if (!Ctx.IsValid()) { Errors.Add(TEXT("Audio context is not ready")); return false; }
	FString Text;
	TSharedPtr<FJsonObject> J;
	if (!FFileHelper::LoadFileToString(Text, *Path) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J.IsValid())
	{ Errors.Add(TEXT("Cannot read sound bank JSON: ") + Path); return false; }
	double Version = 0;
	const TSharedPtr<FJsonObject>* Sources = nullptr;
	const TArray<TSharedPtr<FJsonValue>>* Recipes = nullptr;
	if (!J->TryGetNumberField(TEXT("version"), Version) || Version != 1 || !J->TryGetObjectField(TEXT("sources"), Sources)
		|| !J->TryGetArrayField(TEXT("recipes"), Recipes) || (*Sources)->Values.Num() > 32 || Recipes->Num() > 32)
	{ Errors.Add(TEXT("Expected version 1, sources and recipes (maximum 32 each)")); return false; }
	TMap<FString, FS47MixAsset> NextBank;
	// Existing approved game recordings can be used without making another copy.
	for (const auto& B : Buf) NextBank.Add(B.Key, { B.Value, B.Key.Contains(TEXT("modem")) });
	const FString Dir = FPaths::ConvertRelativePathToFull(FPaths::GetPath(Path));
	for (const auto& Entry : (*Sources)->Values)
	{
		const FString Key(Entry.Key.ToView());
		if (NoYtAll() && IsYtBankName(Key)) continue; // NOYT-ALL-20261130: never read
		const TSharedPtr<FJsonObject>* Source = nullptr;
		FString File;
		bool bModem = false;
		if (!SafeName(Key) || !Entry.Value->TryGetObject(Source) || !(*Source)->TryGetStringField(TEXT("file"), File)
			|| !(*Source)->TryGetBoolField(TEXT("modem_only"), bModem) || !FPaths::IsRelative(File)
			|| File.Contains(TEXT("..")) || !File.EndsWith(TEXT(".wav")))
		{ Errors.Add(TEXT("Invalid source entry: ") + Key); return false; }
		TArray<uint8> Bytes;
		if (IFileManager::Get().FileSize(*(Dir / File)) > 64 * 1024 * 1024 || !FFileHelper::LoadFileToArray(Bytes, *(Dir / File)))
		{ Errors.Add(TEXT("Cannot read source (maximum 64 MB): ") + Key); return false; }
		auto Buffer = S47Wa::DecodeWav(Bytes);
		if (!Buffer.IsValid() || Buffer->Length() <= 0)
		{ Errors.Add(TEXT("Invalid PCM WAVE source: ") + Key); return false; }
		NextBank.Add(Key, { Buffer, bModem || Key.Contains(TEXT("modem")) });
	}
	if (NoYtAll()) NoYtSubstitute(NextBank);
	TMap<FString, FS47MixRecipe> NextRecipes;
	for (const auto& R : *Recipes)
	{
		const TSharedPtr<FJsonObject>* Obj = nullptr;
		FS47MixRecipe Recipe;
		if (!R->TryGetObject(Obj) || !FS47SoundMixer::ParseRecipe(*Obj, Recipe, Errors)) return false;
		if (!SafeName(Recipe.Name) || NextRecipes.Contains(Recipe.Name))
		{ Errors.Add(TEXT("Invalid or duplicate recipe name: ") + Recipe.Name); return false; }
		if (NoYtAll()) { if (NoYtDropsRecipe(Recipe, NextBank)) { UE_LOG(LogTemp, Display, TEXT("S47: sound bank: recipe %s left out (YouTube-made layer, s47.audio.NoYtAll)"), *Recipe.Name); continue; } NoYtFixRecipe(Recipe); } // pc_transfer, title_vhs, array_*: no YouTube layers
		// Validate the entire bank before replacing any live settings. Destination is detached.
		auto Detached = Ctx->CreateGain();
		auto Test = FS47SoundMixer::Make(Ctx.ToSharedRef(), Detached, Recipe, NextBank, Errors);
		if (!Test.IsValid()) return false;
		Test->Stop(0);
		NextRecipes.Add(Recipe.Name, MoveTemp(Recipe));
	}
	// A successful live reload must not keep playing layers from the old title bank.
	const bool bRestartTitle = bTitleTexture;
	if (bRestartTitle) TitleTexture(false);
	SoundBank = MoveTemp(NextBank);
	SoundRecipes = MoveTemp(NextRecipes);
	if (bRestartTitle) TitleTexture(true);
	return true;
}

bool US47Audio::PlaySoundMix(const FString& Key, const FString& Recipe, ES47SoundUse Use,
	TArray<FString>& Errors, TSharedPtr<FS47AudioNode> Destination)
{
	const FS47MixRecipe* R = SoundRecipes.Find(Recipe);
	if (!Ctx.IsValid() || !R || R->Use != Use)
	{ Errors.Add(TEXT("Recipe is missing or is reserved for another device: ") + Recipe); return false; }
	auto Mix = FS47SoundMixer::Make(Ctx.ToSharedRef(), Destination.IsValid() ? Destination : SfxBus, *R, SoundBank, Errors);
	if (!Mix.IsValid()) return false;
	StopSoundMix(Key);
	SoundMixes.Add(Key, Mix);
	return true;
}

void US47Audio::SoundMixFrame(const FString& Key, double Clarity, double Interference, double Activity, double T)
{
	if (auto* Mix = SoundMixes.Find(Key)) (*Mix)->Frame(Clarity, Interference, Activity, T);
}

void US47Audio::StopSoundMix(const FString& Key, float Fade)
{
	if (auto* Mix = SoundMixes.Find(Key)) { (*Mix)->Stop(Fade); SoundMixes.Remove(Key); }
}

void US47Audio::PcTransfer(double Seconds, TOptional<FVector> At)
{
	if (!Ctx || !FMath::IsFinite(Seconds) || Seconds <= 0) return;
	TArray<FString> Errors;
	TSharedPtr<FS47AudioNode> Dest;
	TransferWalls.Reset(); TransferLp.Reset(); bTransferHere = false; TransferOutSince = -1;
	{
		// T16-09: the modem is the OPS PC's, in the room. Mix -> dull filter -> walls gain -> panner (distance) at the PC.
		// Without a place (no OPS PC loaded) the same walls, straight to the bus: it still stays in the room.
		FS47AudioContext::FBatch Batch(*Ctx);
		TransferLp = Ctx->CreateBiquadFilter(); TransferLp->SetType(TEXT("lowpass")); TransferLp->Frequency.SetValue(18000);
		TransferWalls = Ctx->CreateGain(); TransferWalls->Gain.SetValue(1);
		TransferLp->Connect(TransferWalls);
		if (At.IsSet()) TransferWalls->Connect(Panner(At.GetValue(), 2.5)); else TransferWalls->Connect(SfxBus);
		Dest = TransferLp;
		bTransferHere = true;
	}
	StopTransferSynth(0.f);
	if (PlaySoundMix(TEXT("pc_transfer"),TEXT("pc_transfer"),ES47SoundUse::PcTransfer,Errors,Dest)) SoundMixFrame(TEXT("pc_transfer"),1,0,1,Ctx->CurrentTime());
	else if (NoYtAll()) StartTransferSynth(Dest, Seconds); // NOYT-ALL-20261130: no recording of a modem; the handshake is made here
	else { TransferWalls.Reset(); TransferLp.Reset(); bTransferHere = false; return; }
	const uint64 Token = ++TransferSerial;
	TWeakObjectPtr<US47Audio> Self(this);
	Ctx->SetTimeout(FMath::Clamp(Seconds,0.2,27.0),[Self,Token]
	{
		if (Self.IsValid() && Self->TransferSerial == Token) { Self->StopSoundMix(TEXT("pc_transfer"),0.08f); Self->StopTransferSynth(0.08f); Self->bTransferHere = false; }
	});
}

void US47Audio::StopTransferSynth(float Fade)
{
	if (!TransferSynthOut.IsValid() || !Ctx.IsValid()) { TransferSynthOut.Reset(); TransferSynth.Reset(); return; }
	FS47AudioContext::FBatch Batch(*Ctx);
	const double T = Ctx->CurrentTime();
	TransferSynthOut->Gain.SetTargetAtTime(0, T, FMath::Max(0.005, double(Fade) / 3));
	for (const auto& S : TransferSynth) S->Stop(T + FMath::Max(0.02, double(Fade)) + 0.1);
	TransferSynthOut.Reset(); TransferSynth.Reset();
}

// A dial-up handshake made from tones (no recording): DTMF digits, the 2100 Hz answer tone with its phase reversals, FSK, training
// sweeps, then the data warble. Seeded, so it is the same every time. At the modem recording's old level (-18 dB).
void US47Audio::StartTransferSynth(const TSharedPtr<FS47AudioNode>& Dest, double Seconds)
{
	if (!Ctx.IsValid() || !Dest.IsValid()) return;
	FS47AudioContext::FBatch Batch(*Ctx);
	const double T0 = Ctx->CurrentTime(), Len = FMath::Clamp(Seconds, 0.2, 27.0);
	FRandomStream Rnd(47);
	TransferSynthOut = Ctx->CreateGain(); TransferSynthOut->Gain.SetValue(0); TransferSynthOut->Connect(Dest);
	TransferSynthOut->Gain.SetTargetAtTime(0.14, T0, 0.02);
	auto Band = Ctx->CreateBiquadFilter(); Band->SetType(TEXT("bandpass")); Band->Frequency.SetValue(1800); Band->Q.SetValue(0.35); Band->Connect(TransferSynthOut);
	auto MakeTone = [&](TSharedPtr<FS47OscillatorNode>& Osc, TSharedPtr<FS47GainNode>& G)
	{
		Osc = Ctx->CreateOscillator(); Osc->SetType(TEXT("sine")); Osc->Frequency.SetValue(1000);
		G = Ctx->CreateGain(); G->Gain.SetValue(0); Osc->Connect(G); G->Connect(Band);
		Osc->Start(T0); Osc->Stop(T0 + Len + 0.3); TransferSynth.Add(Osc);
	};
	TSharedPtr<FS47OscillatorNode> Lo, Hi; TSharedPtr<FS47GainNode> LoG, HiG;
	MakeTone(Lo, LoG); MakeTone(Hi, HiG);
	const auto Set = [&](TSharedPtr<FS47OscillatorNode>& O, TSharedPtr<FS47GainNode>& G, double F, double Level, double T)
	{ if (T < Len) { O->Frequency.SetValueAtTime(F, T0 + T); G->Gain.SetValueAtTime(Level, T0 + T); } };
	// 1. DTMF digits
	static const double Rows[4] = { 697, 770, 852, 941 }, Cols[3] = { 1209, 1336, 1477 };
	double T = 0.25;
	for (int32 D = 0; D < 8; ++D, T += 0.17)
	{
		Set(Lo, LoG, Rows[Rnd.RandRange(0, 3)], 0.8, T); Set(Hi, HiG, Cols[Rnd.RandRange(0, 2)], 0.8, T);
		Set(Lo, LoG, 697, 0, T + 0.085); Set(Hi, HiG, 1209, 0, T + 0.085);
	}
	// 2. the answer tone, 2100 Hz, its phase reversals every 450 ms heard as short dips
	for (double A = 2.6; A < 5.0; A += 0.45) { Set(Lo, LoG, 2100, 0.9, A); Set(Lo, LoG, 2100, 0, A + 0.40); Set(Lo, LoG, 2100, 0.9, A + 0.415); }
	Set(Lo, LoG, 2100, 0, 5.0);
	// 3. FSK: originate 980/1180 Hz against the answer 1650/1850 Hz, a bit every 30 ms
	for (double F = 5.2; F < 8.0; F += 0.03)
	{
		Set(Lo, LoG, Rnd.RandRange(0, 1) ? 1180 : 980, 0.7, F); Set(Hi, HiG, Rnd.RandRange(0, 1) ? 1850 : 1650, 0.5, F);
	}
	// 4. training: carriers held a while, with a second tone beside them
	static const double Carriers[7] = { 1200, 1800, 2400, 2743, 3000, 1600, 3429 };
	for (double R = 8.0; R < 14.0; R += Rnd.FRandRange(0.12f, 0.35f))
	{
		const double F = Carriers[Rnd.RandRange(0, 6)];
		Set(Lo, LoG, F, 0.7, R); Set(Hi, HiG, F * Rnd.FRandRange(0.55f, 0.8f), 0.45, R);
	}
	// 5. data: the warble, a new symbol every 20 ms
	for (double W = 14.0; W < 26.6; W += 0.02)
	{
		Set(Lo, LoG, 1500 + 150 * Rnd.RandRange(0, 8), 0.6, W); Set(Hi, HiG, 1900 + 110 * Rnd.RandRange(0, 8), 0.4, W);
	}
	// the line under it: a hiss (generated noise, no recording)
	if (const TSharedPtr<FS47AudioBuffer> NoiseBuf = NoiseBuffer())
	{
		auto Src = Ctx->CreateBufferSource(); Src->Buffer = NoiseBuf; Src->bLoop = true;
		auto Hp = Ctx->CreateBiquadFilter(); Hp->SetType(TEXT("highpass")); Hp->Frequency.SetValue(800);
		auto Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(3400);
		auto Hiss = Ctx->CreateGain(); Hiss->Gain.SetValue(0.012);
		Src->Connect(Hp); Hp->Connect(Lp); Lp->Connect(Hiss); Hiss->Connect(TransferSynthOut);
		Src->Start(T0); Src->Stop(T0 + Len + 0.3); TransferSynth.Add(Src);
	}
	TransferSynthOut->Gain.SetTargetAtTime(0, T0 + FMath::Max(0.1, Len - 0.2), 0.05);
}

void US47Audio::PcTransferAtOps(AS47Web* Web, double Seconds)
{
	TOptional<FVector> At;
	if (Web && Web->IsLoaded())
		if (const FS47WebItem* Item = Web->Item(TEXT("opsTerminal")); (Item && (Item->bBox || Web->ObjAt(Item->Node))) || Web->Handle(TEXT("room.objs.opsTerminal")) >= 0)
		{
			// (PropLocation falls back to the room's node when the export has no interactable for it)
			const FVector P = S47Three::ToThree(Web->PropLocation(TEXT("opsTerminal")));
			if (!P.ContainsNaN()) At = P;
		}
	PcTransfer(Seconds, At);
}

bool US47Audio::InControlRoom(const FVector& Eye)
{
	// Under its ceiling (3 m; the floor is at 0): on the roof above it (the ladder, T16-11, the roof at 3.6) the player is out of it.
	return Eye.X > -6.f && Eye.X < 6.f && Eye.Z > -4.5f && Eye.Z < 4.5f && Eye.Y < 3.f;
}

// Control room bounds (ControlRoom.ts: x +-6, z +-4.5, walls .3 thick). Out of it the modem comes through a wall and a door:
// a quarter of the level and nothing above a few hundred hertz. Eased, so a step through the door is not a click.
// T16-09, second round (Tom: the modem sound follows you out after a job is sent): out of the room for TransferLeaveSeconds it
// fades away and stops, as a door shut on it would; the transfer itself (the job) is not touched, only its sound.
void US47Audio::StepTransferWalls(const FVector& Eye)
{
	if (!bTransferHere || !Ctx.IsValid() || !TransferWalls.IsValid() || !TransferLp.IsValid()) return;
	const bool bIn = InControlRoom(Eye);
	FS47AudioContext::FBatch Batch(*Ctx);
	const double T = Ctx->CurrentTime();
	TransferWalls->Gain.SetTargetAtTime(bIn ? 1.0 : 0.25, T, 0.12);
	TransferLp->Frequency.SetTargetAtTime(bIn ? 18000.0 : 450.0, T, 0.12);
	if (bIn) { TransferOutSince = -1; return; }
	if (TransferOutSince < 0) TransferOutSince = T;
	if (T - TransferOutSince < TransferLeaveSeconds) return;
	TransferWalls->Gain.SetTargetAtTime(0.0, T, 0.15);
	StopSoundMix(TEXT("pc_transfer"), 0.6f); StopTransferSynth(0.6f);
	++TransferSerial; // (its timeout has nothing left to stop)
	bTransferHere = false;
}

// T16-09: the modem's walls, offline. A tone stands in for the recording (the bank is not loaded in a self test).
bool US47Audio::NoYtSelfTest(TArray<FString>& Lines)
{
	bool Ok = true;
	const auto Check = [&](bool B, const TCHAR* Why) { Ok &= B; Lines.Add(FString::Printf(TEXT("%s no-youtube audio: %s"), B ? TEXT("PASS") : TEXT("FAIL"), Why)); };
	// A bank with every YouTube name and a NASA one; substituted, none of the YouTube buffers is left and no recipe asks for a gone name.
	auto Ctx0 = FS47AudioContext::Make(48000);
	TMap<FString, FS47MixAsset> Bank; TMap<FString, TSharedPtr<FS47AudioBuffer>> Original;
	for (const FString& N : YtBankNames()) { auto B = Ctx0->CreateBuffer(1, 4800, 48000); Original.Add(N, B); Bank.Add(N, { B, N == TEXT("modem") }); }
	auto Nasa = Ctx0->CreateBuffer(1, 4800, 48000); Bank.Add(TEXT("nasa_saturn_bizarre"), { Nasa, false });
	NoYtSubstitute(Bank);
	bool bNoOriginal = true;
	for (const FString& N : YtBankNames()) if (const FS47MixAsset* A = Bank.Find(N)) bNoOriginal &= A->Buffer != Original.FindRef(N);
	Check(bNoOriginal && Bank.Contains(TEXT("contact")) && Bank[TEXT("contact")].Buffer.Get() == &Nasa.Get() && !Bank.Contains(TEXT("modem")) && !Bank.Contains(TEXT("radio_noise")),
		TEXT("with NoYtAll no YouTube buffer survives, contact is the NASA saturn clip, modem and radio_noise are gone"));
	for (const TCHAR* Name : { TEXT("old_vhs"), TEXT("vhs_noise"), TEXT("broken_radio"), TEXT("radio_noise"), TEXT("modem"), TEXT("electrical_hum") })
	{
		// removed names are skipped at load; here (the fake bank holds them) a recipe over them is kept only if it is not dropped for them
		FS47MixRecipe R; R.Layers.Add(FS47MixLayer()); R.Layers[0].Source = Name; Bank.Remove(Name);
		Check(NoYtDropsRecipe(R, Bank), *FString::Printf(TEXT("a recipe over %s is dropped (title_vhs and pc_transfer fall back to their made sound)"), Name));
	}
	FS47MixRecipe HumR; HumR.Layers.Add(FS47MixLayer()); HumR.Layers[0].Source = TEXT("fluorescent_hum"); HumR.Layers[0].Start = 3; HumR.Layers[0].Length = 16;
	NoYtFixRecipe(HumR);
	Check(HumR.Layers[0].Start == 0 && HumR.Layers[0].Length == 0, TEXT("a stand-in clip plays whole, not at the YouTube file's offsets"));
	Check(YtBankNames().Num() == 9 && IsYtBankName(TEXT("modem")) && !IsYtBankName(TEXT("nasa_saturn_bizarre")), TEXT("the list of YouTube bank names (the one table)"));
	return Ok;
}

bool US47Audio::TransferSelfTest(TArray<FString>& Lines)
{
	bool Ok = true;
	const auto Check = [&](bool B, const TCHAR* Why) { Ok &= B; Lines.Add(FString::Printf(TEXT("%s modem: %s"), B ? TEXT("PASS") : TEXT("FAIL"), Why)); };
	Check(InControlRoom(FVector(0, 1.6, -3.0)) && InControlRoom(FVector(-5.5, 1.6, 4.0)) && !InControlRoom(FVector(-2.4, 1.6, 5.6)) && !InControlRoom(FVector(8.9, 1.6, 8.0))
		&& !InControlRoom(FVector(-1.5, 3.6 + 1.6, -1.0)),
		TEXT("the control room is the room the OPS PC is in; the corridor, the yard and the roof above it are not"));
	US47Audio* A = NewObject<US47Audio>(GetTransientPackage()); A->AddToRoot();
	constexpr int32 Rate = 48000;
	A->Ctx = FS47AudioContext::Make(Rate); A->bReady = true;
	A->Master = A->Ctx->CreateGain(); A->Master->Gain.SetValue(1); A->Master->Connect(A->Ctx->Destination);
	A->SfxBus = A->Ctx->CreateGain(); A->SfxBus->Connect(A->Master);
	{
		FS47AudioContext::FBatch Batch(*A->Ctx);
		A->TransferLp = A->Ctx->CreateBiquadFilter(); A->TransferLp->SetType(TEXT("lowpass")); A->TransferLp->Frequency.SetValue(18000);
		A->TransferWalls = A->Ctx->CreateGain(); A->TransferWalls->Gain.SetValue(1);
		A->TransferLp->Connect(A->TransferWalls); A->TransferWalls->Connect(A->SfxBus);
		auto Tone = A->Ctx->CreateOscillator(); Tone->Frequency.SetValue(1200); Tone->Connect(A->TransferLp); Tone->Start(0);
		A->bTransferHere = true; A->TransferOutSince = -1;
	}
	TArray<float> Samples; Samples.SetNumZeroed(Rate / 10 * 2);
	auto Run = [&](const FVector& Eye, double Seconds)
	{
		double Top = 0;
		for (double T = 0; T < Seconds - 1e-6; T += .1)
		{
			A->StepTransferWalls(Eye);
			A->Ctx->Render(Samples.GetData(), Rate / 10, 2); A->Ctx->Tick(.1);
			Top = 0; for (float V : Samples) Top = FMath::Max(Top, FMath::Abs(double(V)));
		}
		return Top; // the last tenth of a second
	};
	const FVector Desk(0, 1.6, -3.0), Corridor(-2.4, 1.6, 5.6);
	const double In = Run(Desk, .6);
	const double OutSoon = Run(Corridor, .5);
	Check(In > .3 && OutSoon < In * .4 && A->bTransferHere, TEXT("stepping out, the modem drops behind the wall at once"));
	Run(Desk, .3);
	Check(A->bTransferHere && A->TransferOutSince < 0, TEXT("back in the room within a moment, it is there again"));
	const double Gone = Run(Corridor, TransferLeaveSeconds + 1.2);
	Check(!A->bTransferHere && Gone < .002, TEXT("out of the room, it fades and stops instead of following the player"));
	{
		// Up the ladder onto the roof right above the desk: out of the room as well, and it stops there too.
		FS47AudioContext::FBatch Batch(*A->Ctx);
		A->TransferLp->Frequency.SetValue(18000); A->TransferWalls->Gain.SetValue(1);
		A->bTransferHere = true; A->TransferOutSince = -1;
	}
	const double Again = Run(Desk, .6);
	const double Roof = Run(FVector(-1.5, 3.6 + 1.6, -1.0), TransferLeaveSeconds + 1.2);
	Check(Again > .3 && !A->bTransferHere && Roof < .002, TEXT("on the roof above the control room it stops as well"));
	A->Ctx->Close(); A->RemoveFromRoot();
	return Ok;
}

bool US47Audio::RenderSoundWorkshop(const FString& BankPath)
{
	US47Audio* A = NewObject<US47Audio>(GetTransientPackage());
	A->AddToRoot();
	A->Unlock(false, false);
	TArray<FString> Errors;
	bool bOk = A->LoadSoundBank(BankPath, Errors);
	bOk &= FS47SoundMixer::SelfTest(Errors);
	bOk &= TitleTextureSelfTest(Errors);
	bOk &= FS47ReceiverSound::SelfTest(Errors);
	bOk &= FS47Score::SelfTest(Errors);
	bOk &= FS47FieldRadio::SelfTest(Errors);
	const FString Output = FPaths::GetPath(FPaths::ConvertRelativePathToFull(BankPath)) / TEXT("previews");
	IFileManager::Get().MakeDirectory(*Output, true);
	TArray<TSharedPtr<FJsonValue>> Results;
	if (bOk) for (const auto& Entry : A->SoundRecipes)
	{
		// Fresh context for each recipe: no remaining tail from the previous sound.
		auto C = FS47AudioContext::Make(48000.f);
		auto Mix = FS47SoundMixer::Make(C, C->Destination, Entry.Value, A->SoundBank, Errors);
		if (!Mix.IsValid()) { bOk = false; C->Close(); break; }
		TArray<float> Samples;
		Samples.SetNumZeroed(48000 * 12 * 2);
		for (int32 Frame = 0; Frame < 48000 * 12; Frame += 800)
		{
			const double T = Frame / 48000.0;
			const double Q = Entry.Key == TEXT("array_search") ? FMath::Clamp(T / 8, 0.0, 1.0) : 0.9;
			Mix->Frame(Q, 1 - Q, T < 10.5 ? 1 : 0, T);
			if (Frame == 48000 * 11) Mix->Stop(0.1);
			C->Render(Samples.GetData() + Frame * 2, 800, 2);
			C->Tick(1.0 / 60);
		}
		double Sum = 0, Peak = 0;
		bool bFinite = true;
		for (float X : Samples) { bFinite &= FMath::IsFinite(X); Sum += X * X; Peak = FMath::Max(Peak, double(FMath::Abs(X))); }
		const double Rms = FMath::Sqrt(Sum / Samples.Num());
		const bool bValid = bFinite && Rms > 0.000001 && Peak < 1;
		const FString File = Entry.Key + TEXT(".wav");
		const bool bSaved = bValid && SaveWave(Output / File, Samples);
		bOk &= bSaved;
		auto Result = MakeShared<FJsonObject>();
		Result->SetStringField(TEXT("name"), Entry.Key); Result->SetStringField(TEXT("file"), File);
		Result->SetNumberField(TEXT("peak"), Peak); Result->SetNumberField(TEXT("rms"), Rms);
		Result->SetBoolField(TEXT("ok"), bSaved); Results.Add(MakeShared<FJsonValueObject>(Result));
		UE_LOG(LogS47SoundWorkshop, Display, TEXT("S47: sound workshop %s peak %.5f rms %.5f %s"), *Entry.Key, Peak, Rms, bSaved ? TEXT("PASS") : TEXT("FAIL"));
		Mix->Stop(0); C->Close();
	}
	if (bOk) bOk &= FS47Score::RenderTour(Output / TEXT("adaptive_music.wav"), Errors);
	if (bOk)
	{
		// Listen to the default title and anomaly, independently of the private bank.
		US47Audio* Plain = NewObject<US47Audio>(GetTransientPackage());
		Plain->AddToRoot(); Plain->Unlock(false, false); Plain->TitleTexture(true);
		TArray<float> Samples; Samples.SetNumZeroed(48000 * 12 * 2);
		for (int32 F=0; F<48000*12; F+=800)
		{
			Plain->TitleTextureFrame(Plain->Ctx->CurrentTime());
			if (F == 48000*10) Plain->TitleTexture(false);
			Plain->Ctx->Render(Samples.GetData()+F*2,800,2); Plain->Ctx->Tick(1.0/60);
		}
		bOk &= SaveWave(Output / TEXT("title_synthetic.wav"), Samples);
		Plain->Ctx->Close(); Plain->RemoveFromRoot();
		auto C = FS47AudioContext::Make(48000);
		FS47SignalVoice Voice(C,C->Destination,A->Noise);
		Samples.Init(0,48000*12*2);
		for (int32 F=0; F<48000*12; F+=800)
		{
			const double T = F/48000.0;
			Voice.Frame(FMath::Min(1.0,T/5),T < 10 ? 0.9 : 0,T);
			C->Render(Samples.GetData()+F*2,800,2); C->Tick(1.0/60);
		}
		bOk &= SaveWave(Output / TEXT("array_synthetic.wav"), Samples);
		Voice.Stop(); C->Close();
	}
	// Actual Freeform receiver graph, independent of the private recording bank.
	// Each source gets a fresh context: 0-2s search, 2-7s tuning/reception ramp,
	// 7-10s locked, then power off with two seconds to hear and check the release.
	for (int32 Source=0; Source<FS47Observing::Runs().Num(); ++Source)for(int32 Version:{1,2})
	{
		US47Audio* Receiver=NewObject<US47Audio>(GetTransientPackage());
		Receiver->AddToRoot();Receiver->Unlock(false,false);
		const FS47Profile& Profile=FS47Observing::Runs()[Source].P;
		const FString Id=FString::Printf(TEXT("freeform-source-%d"),Source);
		FS47Rx Rx;Rx.bPowered=true;Rx.Gain=(Profile.Gain[0]+Profile.Gain[1])*.5;
		Rx.Bandwidth=(Profile.Bw[0]+Profile.Bw[1])*.5;Rx.Azimuth=(Profile.Az[0]+Profile.Az[1])*.5;
		TArray<float> Samples;Samples.SetNumZeroed(48000*12*2);
		for (int32 F=0; F<48000*12; F+=800)
		{
			const double T=F/48000.;
			const double Tune=FMath::Clamp((T-2.)/5.,0.,1.);
			Rx.Frequency=Profile.F+Profile.FTol*4.*(1.-Tune);
			if(T<10)Receiver->MonitorReceiver(Rx,Profile,Id,.08+.92*Tune,Version);
			else if(F==48000*10)
			{
				Rx.bPowered=false;Receiver->MonitorReceiver(Rx,Profile,Id,1.,Version);
				Receiver->ReceiverMonitorOff(); // Repeated off must remain harmless.
			}
			Receiver->Ctx->Render(Samples.GetData()+F*2,800,2);Receiver->Ctx->Tick(1./60.);
		}
		bool Finite=true;double Peak=0,Energy=0,TailPeak=0;
		for(int32 I=0;I<Samples.Num();++I)
		{
			const double V=Samples[I];Finite&=FMath::IsFinite(V);Energy+=V*V;
			Peak=FMath::Max(Peak,FMath::Abs(V));
			if(I>=48000*23)TailPeak=FMath::Max(TailPeak,FMath::Abs(V)); // Last half second.
		}
		const double Rms=FMath::Sqrt(Energy/Samples.Num());
		const FString File=FString::Printf(TEXT("receiver_source_%d_v%d_search_tuned_off.wav"),Source,Version);
		const bool Valid=Finite&&Rms>1e-6&&Peak<.25&&TailPeak<1e-7;
		const bool Saved=Valid&&SaveWave(Output/File,Samples);bOk&=Saved;
		auto Result=MakeShared<FJsonObject>();Result->SetStringField(TEXT("name"),Id);
		Result->SetStringField(TEXT("source"),FS47Observing::Runs()[Source].Source);
  Result->SetNumberField(TEXT("texture_version"),Version);Result->SetBoolField(TEXT("human_listening_verified"),false);
		Result->SetStringField(TEXT("file"),File);Result->SetStringField(TEXT("graph"),TEXT("MonitorReceiver: search 0-2, tuning 2-7, locked 7-10, powered off 10-12 seconds"));
		Result->SetNumberField(TEXT("peak"),Peak);Result->SetNumberField(TEXT("rms"),Rms);
		Result->SetNumberField(TEXT("off_tail_peak"),TailPeak);Result->SetBoolField(TEXT("ok"),Saved);
		Results.Add(MakeShared<FJsonValueObject>(Result));
		UE_LOG(LogS47SoundWorkshop,Display,TEXT("S47: receiver workshop %s peak %.5f rms %.5f off %.9f %s"),*Id,Peak,Rms,TailPeak,Saved?TEXT("PASS"):TEXT("FAIL"));
		Receiver->Ctx->Close();Receiver->RemoveFromRoot();
	}
	// SIGNAL-EXT-02: each card source as the shared basis plays it on the receiver's monitor (S47SignalBasis), for listening by ear:
	// searched 0-2 s, tuned 2-6 s, clear 6-14 s with one extra tick in its colour at 10 s, the reception thin 14-18 s (.45: the pattern
	// under the noise), off 18-20 s. The same beats and swell as S47Freeform.cpp's open monitor; only with s47.signal.SharedBasis 1.
	if(S47SignalBasis::On())for (int32 Source=0; Source<S47SignalBasis::Count; ++Source)
	{
		US47Audio* Receiver=NewObject<US47Audio>(GetTransientPackage());
		Receiver->AddToRoot();Receiver->Unlock(false,false);
		const FS47Profile& Profile=FS47Observing::Runs()[Source].P;
		const FString Id=FString::Printf(TEXT("freeform-source-%d"),Source);
		FS47Rx Rx;Rx.bPowered=true;Rx.Gain=(Profile.Gain[0]+Profile.Gain[1])*.5;
		Rx.Bandwidth=(Profile.Bw[0]+Profile.Bw[1])*.5;Rx.Azimuth=(Profile.Az[0]+Profile.Az[1])*.5;
		TArray<float> Samples;Samples.SetNumZeroed(48000*20*2);
		double Was=-1;bool bTicked=false;
		for (int32 F=0; F<48000*20; F+=800)
		{
			const double T=F/48000.;
			const double Tune=FMath::Clamp((T-2.)/4.,0.,1.);
			Rx.Frequency=Profile.F+Profile.FTol*4.*(1.-Tune);
			if(T<18)
			{
				const double Reception=(.08+.92*Tune)*(T>=14?.45:1.),Now=Receiver->Ctx->CurrentTime();
				const float C=S47SignalBasis::Clarity(Rx.Quality(Profile)*Reception);
				if(Was>=0)S47SignalBasis::Sounds(Source,Was,Now,0,C,[Receiver](const S47SignalBasis::FSound& X){Receiver->Beep(X.Hz,X.Len,X.Gain,0,X.Wave);});
				if(!bTicked&&T>=10){bTicked=true;S47SignalBasis::Tick(Source,C,[Receiver](const S47SignalBasis::FSound& X){Receiver->Beep(X.Hz,X.Len,X.Gain,float(X.At),X.Wave);});}
				Was=Now;
				Receiver->MonitorReceiver(Rx,Profile,Id,Reception*S47SignalBasis::Swell(Source,Now,C),2);
			}
			else if(F==48000*18){Rx.bPowered=false;Receiver->MonitorReceiver(Rx,Profile,Id,1.,2);Receiver->ReceiverMonitorOff();}
			Receiver->Ctx->Render(Samples.GetData()+F*2,800,2);Receiver->Ctx->Tick(1./60.);
		}
		bool Finite=true;double Peak=0,Energy=0,TailPeak=0;
		for(int32 I=0;I<Samples.Num();++I)
		{
			const double V=Samples[I];Finite&=FMath::IsFinite(V);Energy+=V*V;
			Peak=FMath::Max(Peak,FMath::Abs(V));
			if(I>=48000*39)TailPeak=FMath::Max(TailPeak,FMath::Abs(V)); // Last half second.
		}
		const double Rms=FMath::Sqrt(Energy/Samples.Num());
		const FString File=FString::Printf(TEXT("receiver_source_%d_basis_tuned_clear_thin_off.wav"),Source);
		const bool Valid=Finite&&Rms>1e-6&&Peak<.6&&TailPeak<1e-7;
		const bool Saved=Valid&&SaveWave(Output/File,Samples);bOk&=Saved;
		auto Result=MakeShared<FJsonObject>();Result->SetStringField(TEXT("name"),Id+TEXT("-basis"));
		Result->SetStringField(TEXT("source"),FS47Observing::Runs()[Source].Source);Result->SetStringField(TEXT("pattern"),S47SignalBasis::Words(Source,1.f,true));
		Result->SetBoolField(TEXT("human_listening_verified"),false);Result->SetStringField(TEXT("file"),File);
		Result->SetStringField(TEXT("graph"),TEXT("MonitorReceiver + S47SignalBasis: search 0-2, tuning 2-6, clear 6-14 (extra tick at 10), thin reception 14-18, off 18-20 seconds"));
		Result->SetNumberField(TEXT("peak"),Peak);Result->SetNumberField(TEXT("rms"),Rms);
		Result->SetNumberField(TEXT("off_tail_peak"),TailPeak);Result->SetBoolField(TEXT("ok"),Saved);
		Results.Add(MakeShared<FJsonValueObject>(Result));
		UE_LOG(LogS47SoundWorkshop,Display,TEXT("S47: receiver workshop %s basis peak %.5f rms %.5f off %.9f %s"),*Id,Peak,Rms,TailPeak,Saved?TEXT("PASS"):TEXT("FAIL"));
		Receiver->Ctx->Close();Receiver->RemoveFromRoot();
	}
	// SIGNAL-EXT-03 (S47SignalInstrument.h): each card source with its dials swept by ear, through the receiver's monitor and the shaping
	// the session gives it, for listening: on its card 0-4 s; the frequency off and back 4-10 s (the beats slide up and come home); too
	// narrow a band 10-14 s (smeared); the gain past the top 14-18 s (clipping); too wide a band 18-22 s (drowned; the pulsar's widest is
	// its own card's, so it stays clean there); on its card again 22-26 s; off 26-28 s. Only with s47.signal.Instrument 1.
	if(S47SignalInstrument::On()&&S47SignalBasis::On())for (int32 Source=0; Source<S47SignalBasis::Count; ++Source)
	{
		US47Audio* Receiver=NewObject<US47Audio>(GetTransientPackage());
		Receiver->AddToRoot();Receiver->Unlock(false,false);
		const FS47Profile& Profile=FS47Observing::Runs()[Source].P;
		const FString Id=FString::Printf(TEXT("freeform-source-%d"),Source);
		FS47Rx Card;Card.bPowered=true;Card.Frequency=Profile.F;Card.Gain=(Profile.Gain[0]+Profile.Gain[1])*.5;
		Card.Bandwidth=(Profile.Bw[0]+Profile.Bw[1])*.5;Card.Azimuth=(Profile.Az[0]+Profile.Az[1])*.5;
		TArray<float> Samples;Samples.SetNumZeroed(48000*28*2);
		double Was=-1;
		for (int32 F=0; F<48000*28; F+=800)
		{
			const double T=F/48000.;
			FS47Rx Rx=Card;
			if(T>=4&&T<10)Rx.Frequency=Profile.F+Profile.FTol*(1.+3.*FMath::Sin(UE_DOUBLE_PI*(T-4.)/6.));
			else if(T>=10&&T<14)Rx.Bandwidth=FMath::Max(1.,Profile.Bw[0]-((Profile.Bw[1]-Profile.Bw[0])*.5+3.));
			else if(T>=14&&T<18)Rx.Gain=FMath::Min(100.,Profile.Gain[1]+.8*FMath::Max(4.,(Profile.Gain[1]-Profile.Gain[0])*.5));
			else if(T>=18&&T<22)Rx.Bandwidth=FMath::Min(100.,Profile.Bw[1]+1.5*(Profile.Bw[1]-Profile.Bw[0])*.5+6.);
			if(T<26)
			{
				const S47SignalInstrument::FHeard H=S47SignalInstrument::Dials(Rx,Profile);
				const double Now=Receiver->Ctx->CurrentTime();
				const float C=S47SignalInstrument::Clear(S47SignalBasis::Clarity(Rx.Quality(Profile)),H,S47SignalInstrument::FMotion());
				if(Was>=0)S47SignalBasis::Sounds(Source,Was,Now,0,C,[Receiver,Source,&H](const S47SignalBasis::FSound& X){S47SignalBasis::FSound Y=X;S47SignalInstrument::Shape(Y,Source,H);Receiver->Beep(Y.Hz,Y.Len,Y.Gain,0,Y.Wave);});
				Was=Now;
				S47SignalInstrument::FMonitor Shape;Shape.bSet=true;Shape.SignalMul=H.Signal;Shape.NoiseMul=H.Noise;Shape.Bandwidth=H.Bandwidth;Shape.bOwnNeighbour=true;
				S47SignalInstrument::SetMonitor(Shape);
				Receiver->MonitorReceiver(Rx,Profile,Id,S47SignalBasis::Swell(Source,Now,C),2);
			}
			else if(F==48000*26){Rx.bPowered=false;Receiver->MonitorReceiver(Rx,Profile,Id,1.,2);Receiver->ReceiverMonitorOff();}
			Receiver->Ctx->Render(Samples.GetData()+F*2,800,2);Receiver->Ctx->Tick(1./60.);
		}
		bool Finite=true;double Peak=0,Energy=0,TailPeak=0;
		for(int32 I=0;I<Samples.Num();++I)
		{
			const double V=Samples[I];Finite&=FMath::IsFinite(V);Energy+=V*V;
			Peak=FMath::Max(Peak,FMath::Abs(V));
			if(I>=48000*55)TailPeak=FMath::Max(TailPeak,FMath::Abs(V)); // Last half second.
		}
		const double Rms=FMath::Sqrt(Energy/Samples.Num());
		const FString File=FString::Printf(TEXT("receiver_source_%d_instrument_card_detune_narrow_hot_wide_card_off.wav"),Source);
		const bool Valid=Finite&&Rms>1e-6&&Peak<.95&&TailPeak<1e-7; // (the clipping is the front end's sound, never the file's)
		const bool Saved=Valid&&SaveWave(Output/File,Samples);bOk&=Saved;
		auto Result=MakeShared<FJsonObject>();Result->SetStringField(TEXT("name"),Id+TEXT("-instrument"));
		Result->SetStringField(TEXT("source"),FS47Observing::Runs()[Source].Source);Result->SetStringField(TEXT("pattern"),S47SignalBasis::Words(Source,1.f,true));
		Result->SetBoolField(TEXT("human_listening_verified"),false);Result->SetStringField(TEXT("file"),File);
		Result->SetStringField(TEXT("graph"),TEXT("MonitorReceiver + S47SignalInstrument: on the card 0-4, frequency off and back 4-10, band too narrow 10-14, gain past the top 14-18, band too wide 18-22, on the card 22-26, off 26-28 seconds"));
		Result->SetNumberField(TEXT("peak"),Peak);Result->SetNumberField(TEXT("rms"),Rms);
		Result->SetNumberField(TEXT("off_tail_peak"),TailPeak);Result->SetBoolField(TEXT("ok"),Saved);
		Results.Add(MakeShared<FJsonValueObject>(Result));
		UE_LOG(LogS47SoundWorkshop,Display,TEXT("S47: receiver workshop %s instrument peak %.5f rms %.5f off %.9f %s"),*Id,Peak,Rms,TailPeak,Saved?TEXT("PASS"):TEXT("FAIL"));
		Receiver->Ctx->Close();Receiver->RemoveFromRoot();
	}
	// SIGNAL-EXT-04 (S47SignalKept.h): each card source's take heard live and then from the reel, for listening: the take 0-18 s through
	// the receiver's monitor on its card with the take level let wander (HIGH 6-9 s: clipping; LOW 12-13.5 s: sinking) and the extra ticks
	// at their times, kept as it is heard; silence 18-20 s; the kept take from the reel 20-38 s, from its record alone (no dial is asked:
	// it must sound as it was heard, whatever the receiver says now); off 38-40 s. Only with s47.signal.KeptAsHeard 1.
	if(S47SignalKept::On()&&S47SignalInstrument::On()&&S47SignalBasis::On())for (int32 Source=0; Source<S47SignalBasis::Count; ++Source)
	{
		US47Audio* Receiver=NewObject<US47Audio>(GetTransientPackage());
		Receiver->AddToRoot();Receiver->Unlock(false,false);
		const FS47Profile& Profile=FS47Observing::Runs()[Source].P;
		const FString Id=FString::Printf(TEXT("freeform-source-%d"),Source);
		FS47Rx Card;Card.bPowered=true;Card.Frequency=Profile.F;Card.Gain=(Profile.Gain[0]+Profile.Gain[1])*.5;
		Card.Bandwidth=(Profile.Bw[0]+Profile.Bw[1])*.5;Card.Azimuth=(Profile.Az[0]+Profile.Az[1])*.5;
		const double TakeTicks[]={9.30,9.48,9.66,9.84,11.40,11.60,11.80,12.00,12.20,12.40,12.60};
		S47SignalKept::FTake Kept;Kept.Begin(Source,18.);
		TArray<float> Samples;Samples.SetNumZeroed(48000*40*2);
		double Was=-1;
		for (int32 F=0; F<48000*40; F+=800)
		{
			const double T=F/48000.,Next=(F+800)/48000.;
			if(T<18.)
			{
				const double Drift=T>=6.&&T<9.?1.:T>=12.&&T<13.5?-1.:0.;
				const S47SignalInstrument::FHeard H=S47SignalInstrument::Dials(Card,Profile,Drift);
				const float C=S47SignalInstrument::Clear(S47SignalBasis::Clarity(Card.Quality(Profile)),H,S47SignalInstrument::FMotion());
				Kept.Add(T,FMath::Min(18.,Next),C,Card.Quality(Profile),Card.Gain,H.Bandwidth,H);
				if(Was>=0)
				{
					S47SignalBasis::Sounds(Source,Was,T,18.,C,[Receiver,Source,&H](const S47SignalBasis::FSound& X){S47SignalBasis::FSound Y=X;S47SignalInstrument::Shape(Y,Source,H);Receiver->Beep(Y.Hz,Y.Len,Y.Gain,0,Y.Wave);});
					for(const double At:TakeTicks)if(Was<At&&T>=At)S47SignalBasis::Tick(Source,C,[Receiver](const S47SignalBasis::FSound& X){Receiver->Beep(X.Hz,X.Len,X.Gain,float(X.At),X.Wave);});
				}
				Was=T;
				S47SignalInstrument::FMonitor Shape;Shape.bSet=true;Shape.SignalMul=H.Signal;Shape.NoiseMul=H.Noise;Shape.Bandwidth=H.Bandwidth;Shape.bOwnNeighbour=true;
				S47SignalInstrument::SetMonitor(Shape);
				Receiver->MonitorReceiver(Card,Profile,Id,S47SignalBasis::Swell(Source,T,C),2);
			}
			else if(F==48000*18){FS47Rx Off=Card;Off.bPowered=false;Receiver->MonitorReceiver(Off,Profile,Id,1.,2);Receiver->ReceiverMonitorOff();Was=-1;}
			else if(T>=20.&&T<38.)
			{
				const double Cursor=T-20.;
				S47SignalKept::FTexture Tex;
				if(S47SignalKept::Texture(Kept,Cursor,Tex)){S47SignalKept::SetTape(Tex.SignalMul,Tex.NoiseMul);Receiver->MonitorReceiverRecording(Id,Tex.Gain,Tex.Bandwidth,Tex.Quality*S47SignalBasis::Swell(Source,Cursor,Kept.ClarityAt(Cursor,1.f)),Cursor,2);}
				if(Was>=0)
				{
					S47SignalKept::Sounds(Kept,Was,Cursor,18.,1.f,[Receiver](const S47SignalBasis::FSound& X){Receiver->Beep(X.Hz,X.Len,X.Gain,0,X.Wave);});
					for(const double At:TakeTicks)if(Was<At&&Cursor>=At)S47SignalKept::Tick(Kept,At,1.f,[Receiver](const S47SignalBasis::FSound& X){Receiver->Beep(X.Hz,X.Len,X.Gain,float(X.At),X.Wave);});
				}
				Was=Cursor;
			}
			else if(F==48000*38)Receiver->ReceiverRecordingOff();
			Receiver->Ctx->Render(Samples.GetData()+F*2,800,2);Receiver->Ctx->Tick(1./60.);
		}
		bool Finite=true;double Peak=0,Energy=0,TailPeak=0;
		for(int32 I=0;I<Samples.Num();++I)
		{
			const double V=Samples[I];Finite&=FMath::IsFinite(V);Energy+=V*V;
			Peak=FMath::Max(Peak,FMath::Abs(V));
			if(I>=48000*79)TailPeak=FMath::Max(TailPeak,FMath::Abs(V)); // Last half second.
		}
		const double Rms=FMath::Sqrt(Energy/Samples.Num());
		const FString File=FString::Printf(TEXT("receiver_source_%d_kept_live_high_low_then_reel.wav"),Source);
		const bool Valid=Finite&&Rms>1e-6&&Peak<.95&&TailPeak<1e-7&&Kept.KeptCount()==S47SignalKept::Bins;
		const bool Saved=Valid&&SaveWave(Output/File,Samples);bOk&=Saved;
		auto Result=MakeShared<FJsonObject>();Result->SetStringField(TEXT("name"),Id+TEXT("-kept"));
		Result->SetStringField(TEXT("source"),FS47Observing::Runs()[Source].Source);Result->SetStringField(TEXT("kept"),S47SignalKept::Stretch(Kept,0.,18.));
		Result->SetBoolField(TEXT("human_listening_verified"),false);Result->SetStringField(TEXT("file"),File);
		Result->SetStringField(TEXT("graph"),TEXT("MonitorReceiver + S47SignalInstrument live 0-18 (take level HIGH 6-9, LOW 12-13.5, extra ticks 9.3-12.6), silence 18-20, MonitorReceiverRecording + S47SignalKept from the kept record 20-38, off 38-40 seconds"));
		Result->SetNumberField(TEXT("peak"),Peak);Result->SetNumberField(TEXT("rms"),Rms);
		Result->SetNumberField(TEXT("off_tail_peak"),TailPeak);Result->SetBoolField(TEXT("ok"),Saved);
		Results.Add(MakeShared<FJsonValueObject>(Result));
		UE_LOG(LogS47SoundWorkshop,Display,TEXT("S47: receiver workshop %s kept peak %.5f rms %.5f off %.9f %s (%s)"),*Id,Peak,Rms,TailPeak,Saved?TEXT("PASS"):TEXT("FAIL"),*S47SignalKept::Stretch(Kept,0.,18.));
		Receiver->Ctx->Close();Receiver->RemoveFromRoot();
	}
	for (const FString& Error : Errors) UE_LOG(LogS47SoundWorkshop, Display, TEXT("S47: sound workshop: %s"), *Error);
	auto Report = MakeShared<FJsonObject>();
	Report->SetBoolField(TEXT("ok"), bOk); Report->SetArrayField(TEXT("recipes"), Results);
	FString Text;
	FJsonSerializer::Serialize(Report, TJsonWriterFactory<>::Create(&Text));
	bOk &= FFileHelper::SaveStringToFile(Text, *(Output / TEXT("results.json")));
	A->Ctx->Close(); A->RemoveFromRoot();
	UE_LOG(LogS47SoundWorkshop, Display, TEXT("S47: sound workshop complete %s: %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), *Output);
	return bOk;
}


void US47Audio::TitleTexture(bool bOn)
{
	if (!Ctx.IsValid() || bOn == bTitleTexture) return;
	if (!bOn)
	{
		bTitleTexture = false;
		StopSoundMix(TEXT("title_vhs"), 0.f);
		bTitlePrivateMix = false;
		if (TitleTape.Out.IsValid())
		{
			FS47AudioContext::FBatch Batch(*Ctx);
			const double Now = Ctx->CurrentTime();
			const auto Out = TitleTape.Out;
			const auto Sources = MoveTemp(TitleTape.Sources);
			Out->Gain.CancelAndHoldAtTime(Now);
			// A fresh title may open immediately: release the old tape now, not after
			// a fade which would overlap a newly-created graph on rapid re-entry.
			Out->Gain.SetValue(0);
			for (const auto& Source : Sources) { Source->Stop(Now); Source->Disconnect(); }
			Out->Disconnect();
			TitleTape = {};
		}
		return;
	}
	if (!Noise.IsValid() || !SfxBus.IsValid()) return;
	bTitleTexture = true;
	TArray<FString> Errors;
	if (SoundRecipes.Contains(TEXT("title_vhs")) &&
		PlaySoundMix(TEXT("title_vhs"), TEXT("title_vhs"), ES47SoundUse::Vhs, Errors))
	{
		bTitlePrivateMix = true;
		TitleTextureFrame(Ctx->CurrentTime());
		return;
	}
	// Original procedural fallback: continuous soft hiss, a faint hum and very slow wow.
	// No crackle recording or modem can be selected by this graph.
	FS47AudioContext::FBatch Batch(*Ctx);
	auto Out = Ctx->CreateGain(); Out->Gain.SetValue(0); Out->Connect(SfxBus);
	Out->Gain.SetTargetAtTime(1, Ctx->CurrentTime(), 0.7);
	auto Gate = Ctx->CreateGain(); Gate->Gain.SetValue(1); Gate->Connect(Out);
	auto Hiss = Ctx->CreateGain(); Hiss->Gain.SetValue(0.007);
	auto NoiseSrc = Ctx->CreateBufferSource(); NoiseSrc->Buffer = Noise; NoiseSrc->bLoop = true;
	auto Hp = Ctx->CreateBiquadFilter(); Hp->SetType(TEXT("highpass")); Hp->Frequency.SetValue(320); Hp->Q.SetValue(0.5);
	auto Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(4800); Lp->Q.SetValue(0.5);
	NoiseSrc->Connect(Hp); Hp->Connect(Lp); Lp->Connect(Hiss); Hiss->Connect(Gate);
	auto Hum = Ctx->CreateOscillator(); Hum->Frequency.SetValue(60);
	auto TitleHumGain = Ctx->CreateGain(); TitleHumGain->Gain.SetValue(0.0009); Hum->Connect(TitleHumGain); TitleHumGain->Connect(Gate);
	auto Wow = Ctx->CreateOscillator(); Wow->Frequency.SetValue(0.17);
	auto WowDepth = Ctx->CreateGain(); WowDepth->Gain.SetValue(0.18); Wow->Connect(WowDepth); WowDepth->Connect(Hum->Frequency);
	TitleTape.Out = Out; TitleTape.Gate = Gate; TitleTape.Hiss = Hiss;
	TitleTape.Sources = { NoiseSrc, Hum, Wow };
	for (const auto& Source : TitleTape.Sources) Source->Start();
}

void US47Audio::TitleTextureFrame(double T)
{
	if (!bTitleTexture || !Ctx.IsValid()) return;
	if (!FMath::IsFinite(T)) T = Ctx->CurrentTime();
	const double Cycle = FMath::Fmod(FMath::Max(0.0, T), 19.0);
	const double Tracking = Cycle > 15.8 && Cycle < 16.5 ? FMath::Square(FMath::Sin((Cycle - 15.8) / 0.7 * PI)) : 0;
	if (bTitlePrivateMix)
	{
		SoundMixFrame(TEXT("title_vhs"), 0.9, 0.05, Tracking, T);
		return;
	}
	if (!TitleTape.Gate.IsValid()) return;
	FS47AudioContext::FBatch Batch(*Ctx);
	const double Now = Ctx->CurrentTime();
	TitleTape.Gate->Gain.SetTargetAtTime(1 - 0.4 * Tracking, Now, 0.06);
	TitleTape.Hiss->Gain.SetTargetAtTime(0.007 + 0.004 * Tracking, Now, 0.06);
}

bool US47Audio::TitleTextureSelfTest(TArray<FString>& Lines)
{
	bool bAll = true;
	auto Check = [&](bool bOk, const TCHAR* Name) { bAll &= bOk; Lines.Add(FString::Printf(TEXT("%s title texture: %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), Name)); };
	US47Audio* A = NewObject<US47Audio>(GetTransientPackage()); A->AddToRoot(); A->Unlock(false, false);
	auto Run = [&](double Seconds, bool bFrame)
	{
		double Energy = 0, Peak = 0; bool bFinite = true;
		TArray<float> Samples; Samples.SetNumZeroed(1600);
		for (int32 I = 0; I < int32(Seconds * 60); ++I)
		{
			if (bFrame) A->TitleTextureFrame(A->Ctx->CurrentTime());
			A->Ctx->Render(Samples.GetData(), 800, 2); A->Ctx->Tick(1.0 / 60);
			for (float X : Samples) { bFinite &= FMath::IsFinite(X); Energy += X * X; Peak = FMath::Max(Peak, double(FMath::Abs(X))); }
		}
		return FVector(Energy, Peak, bFinite ? 1 : 0);
	};
	A->TitleTexture(true);
	const auto Out = A->TitleTape.Out;
	for (int32 I = 0; I < 30; ++I) A->TitleTexture(true);
	Check(A->bTitleTexture && A->TitleTape.Out == Out && A->TitleTape.Sources.Num() == 3, TEXT("repeated menu frames retain one tape graph"));
	const FVector Active = Run(2, true);
	Check(Active.Z == 1 && Active.X > 0.001 && Active.Y < 0.04, TEXT("default tape renders soft finite nonzero samples"));
	A->TitleTexture(false); A->TitleTexture(false); Run(2, false);
	const FVector After = Run(0.1, false);
	Check(!A->bTitleTexture && !A->TitleTape.Out.IsValid() && After.X == 0, TEXT("leaving menu releases loops and leaves silence"));
	for (int32 I = 0; I < 6; ++I)
	{
		A->TitleTexture(true); Run(0.2, true); const auto Previous = A->TitleTape.Out;
		A->TitleTexture(false);
		// Render() may already hold the remainder of one 128-sample quantum.
		float Pending[S47Quantum * 2]; A->Ctx->Render(Pending, S47Quantum, 2);
		Check(Previous.IsValid() && Run(1. / 60, false).X == 0,
			TEXT("rapid title exit has no fallback tail beyond the queued audio quantum"));
	}
	// The same lifecycle applies when an explicitly selected private bank provides the title tape.
	FS47MixRecipe Recipe; Recipe.Name = TEXT("title_vhs"); Recipe.Use = ES47SoundUse::Vhs;
	FS47MixLayer Layer; Layer.Source = TEXT("test_hiss"); Layer.GainDb = -42; Recipe.Layers.Add(Layer);
	A->SoundBank.Add(TEXT("test_hiss"), { A->Noise, false }); A->SoundRecipes.Add(Recipe.Name, Recipe);
	A->TitleTexture(true); Run(0.2, true);
	Check(A->bTitlePrivateMix && A->SoundMixes.Num() == 1, TEXT("selected private title recipe uses the common mixer"));
	A->TitleTexture(false);
	Check(Run(1. / 60, false).X == 0, TEXT("private title recipe has no audible tail on immediate exit"));
	Run(2, false);
	Check(A->SoundMixes.IsEmpty() && Run(0.1, false).X == 0, TEXT("private title recipe stops without residual playback"));
	A->Ctx->Close(); A->RemoveFromRoot(); return bAll;
}
