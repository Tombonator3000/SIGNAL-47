// REFACTOR-G1-20261119: the field camera and the photo lab's wet bench (S47PhotoLab.h). The Freeform
// paths are US47Chapter1's, moved here unchanged (the Story session's went with chapter one, STORY-OUT-20261123).
#include "S47PhotoLab.h"
#include "S47Body.h"
#include "S47Legs.h"
#include "S47Ordinary.h"
#include "S47Rumble.h"
#include "S47TextCritic.h"
#include "S47DevWaves.h"
#include "S47Happenings.h"

#include "S47Album.h"
#include "S47PhotoOwn.h"
#include "S47LoopDesk.h"
#include "S47PhotoLoop.h"
#include "S47PhotoGaze.h"
#include "S47Audio.h"
#include "S47Attention.h"
#include "S47Omen.h"
#include "S47ScenSounds.h"
#include "S47CameraKit.h"
#include "S47Darkroom.h"
#include "S47DarkroomWall.h"
#include "S47Enlarger.h"
#include "S47FieldCamera.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Image.h"
#include "S47Inter.h"
#include "S47Keys.h"
#include "S47Kit.h"
#include "S47LoopLedger.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Panels.h"
#include "S47Story.h"
#include "S47T02Photo.h"
#include "S47TakenGlimpse.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47PhotoLabDetail.h"
#include "S47Three.h"
#include "Components/SceneComponent.h"
#include "S47World.h"
#include "S47Yard.h"
#include "Components/PrimitiveComponent.h"
#include "InputCoreTypes.h"
#include "Widgets/Layout/SBox.h"

namespace
{
	FS47Sound LabSnd(float Gain, float Rate = 1.f)
	{
		FS47Sound O;
		O.Gain = Gain; O.Rate = Rate;
		return O;
	}
}

US47FieldCamera* FS47PhotoLab::Fcam() const { return M ? M->FieldCamera.Get() : nullptr; }
US47UI* FS47PhotoLab::Ui() const { return M ? M->UI.Get() : nullptr; }
US47Audio* FS47PhotoLab::Au() const { return M ? M->Audio.Get() : nullptr; }
void FS47PhotoLab::Toast(const FString& T, float Secs) const { if (US47UI* U = Ui()) U->Toast(T, Secs); }
bool FS47PhotoLab::InDark(const FString& Text) const
{
	if (!(Dark && Dark())) return false;
	Toast(Text, 2.8f);
	return true;
}
bool FS47PhotoLab::EarlyCamera() const
{
	// (STORY-OUT 26: the Story anomaly pilot's early camera went with the pilot)
	return M && M->IsFreeform() && M->FieldCamera && M->FieldCamera->bHave;
}

// ---------- construction (main.ts: the field camera, the yard, the keys) ----------

void FS47PhotoLab::Init()
{
	if (!M) return;
	M->FieldCamera = NewObject<US47FieldCamera>(M);
	M->FieldCamera->Init(M);
	M->Yard = NewObject<US47Yard>(M);
	M->Yard->Init(M);
	Interactables();

	const TWeakPtr<FS47PhotoLab> W = AsShared();
	// main.ts input.onKey: C raises and lowers the camera; Space, and Use while it is up, is the
	// shutter (E, a click); Esc or P while it is up lowers it
	M->OnAction(TEXT("camera"), [W]
	{
		const auto L = W.Pin();
		if (!L || !L->M->Story || L->M->Story->IsCinematic()) return false;
		L->Toggle();
		return true;
	});
	M->OnAction(TEXT("shutter"), [W]
	{
		const auto L = W.Pin();
		if (!L || !L->Fcam() || !L->Fcam()->bRaised) return false;
		L->Shutter();
		return true;
	});
	// (Use's keys as bound, S47Keys, and a click; the pause's keys)
	auto UseShutter = [W]
	{
		const auto L = W.Pin();
		if (!L || !L->M->Story || L->M->Story->IsCinematic() || !L->Fcam() || !L->Fcam()->bRaised) return false;
		L->Shutter(); // the camera is up: Use is the shutter
		return true;
	};
	M->OnAction(TEXT("use"), UseShutter);
	M->OnKey(EKeys::LeftMouseButton, UseShutter);
	M->OnAction(TEXT("pause"), [W]
	{
		const auto L = W.Pin();
		if (!L || !L->Fcam() || !L->Fcam()->bRaised) return false;
		L->Toggle();
		return true;
	});
	// main.ts step: nothing is picked or offered while the camera is up
	if (M->Inter) M->Inter->Holds.Add([W] { const auto L = W.Pin(); return L && L->Fcam() && L->Fcam()->bRaised; });
}

void FS47PhotoLab::Interactables()
{
	if (!M || !M->Inter || !M->Web || !M->Yard) return;
	US47Inter* Inter = M->Inter;
	{
		FS47Interactable It;
		It.Id = TEXT("fieldCamera"); It.Object = M->Web->Obj(TEXT("room.objs.fieldCamera")); It.Range = 2.6;
		It.Label = [this]
		{
			if (M && M->IsFreeform()) return Fcam() && !Fcam()->bHave && !(M->Freeform && M->Freeform->CameraLeftOut()) ? FString(TEXT("Collect field camera / PHOTO LAB")) : FString();
			return FString();
		};
		It.Use = [this]
		{
			if (!M || !M->IsFreeform()) return;
			if (!Fcam() || Fcam()->bHave || (M->Freeform && M->Freeform->CameraLeftOut())) return;
			const FS47Obj Cam = M->Web->Obj(TEXT("room.fieldCamera"));
			if (!Cam || !M->World || M->World->Area != TEXT("saro") || !M->Player || FVector::Distance(M->Player->Pos, Cam.WorldPosition()) > 2.6)
			{ Toast(TEXT("PHOTO LAB: Approach the field camera on the archive bench to collect it.")); return; }
			Fcam()->bHave = true; Restore();
			if (US47Audio* A = Au()) A->Sfx(TEXT("click"), LabSnd(.6f));
			if (M->Story) M->Story->Note(TEXT("Collected the SARO field camera from the photo lab. Exposed photographs must be developed at the wet bench before OPS registration."));
			Toast(FString::Printf(TEXT("Field camera collected. %s to raise, %s to expose. Develop photographs at the photo lab wet bench."), *S47Keys::Said(TEXT("camera")), *S47Keys::Said(TEXT("shutter"))), 5);
			M->RequestAutosave();
		};
		Inter->Add(It);
	}
	{
		FS47Interactable It;
		It.Id = TEXT("wetBench"); It.Object = M->Yard->Obj(TEXT("wetBench")); It.Range = 2.6;
		It.Label = [this] { return M && M->IsFreeform() ? BenchLabel() : FString(); };
		It.Use = [this]
		{
			if (!M || !M->IsFreeform()) return;
			if (!InDark(TEXT("Too dark to work at the bench. Wait for the light."))) UseWetBench();
		};
		Inter->Add(It);
	}
	{
		// D45-20261110 (D45-17): Freeform's darkroom says it on the lab door too, while a print is in the developer and the door is shut.
		const TFunction<FString(const FString&)> Prev = Inter->FallbackLabel;
		const TWeakPtr<FS47PhotoLab> Self = AsShared();
		Inter->FallbackLabel = [Prev, Self](const FString& Id)
		{
			FString L = Prev ? Prev(Id) : FString();
			const auto Lab = Self.Pin();
			US47Main* Mn = Lab ? Lab->M : nullptr;
			if (Id == TEXT("labDoor") && !L.IsEmpty() && Mn && Mn->IsFreeform() && Mn->Freeform && Mn->Freeform->Darkroom
				&& Mn->Web && !Mn->Web->IsDoorOpen(TEXT("labDoor")) && Mn->Freeform->Darkroom->SafelightOn() && Mn->Freeform->Darkroom->PrintAtRisk())
				return L + TEXT(" (a print is in the developer: opening the door ruins it)");
			return L;
		};
	}
}

// ---------- the camera on its bench ----------

namespace
{
	// Optional instance component on the original archive drawers. The camera remains
	// one Web object with its existing children, use target and pickup state.
	FVector LabCameraPosition(AS47Web& Web, const FS47Obj& Camera)
	{
		const FVector Stock(18.55, .89, -1.9);
		const auto* Mount = S47PhotoLabDetail::ArchiveMount(Web, S47PhotoLabDetail::EArchivePickup::Camera);
		return Mount ? Camera.Parent().WorldToLocal(S47Three::ToThree(Mount->GetComponentLocation())) : Stock;
	}
}

void FS47PhotoLab::PlaceCamera()
{
	if (!M || !M->Web) return;
	FS47Obj Cam = M->Web->Obj(TEXT("room.fieldCamera")); if (!Cam) return;
	if (!StoryCameraPosition.IsSet()) StoryCameraPosition = Cam.Position();
	// The existing photographic lab's dry archive bench, not the EastWing test lab.
	// Both room.fieldCamera and room.objs.fieldCamera resolve to this same node.
	Cam.SetPosition(M->IsFreeform() ? LabCameraPosition(*M->Web, Cam) : StoryCameraPosition.GetValue());
	// This invisible Story interaction box encloses the archive bench and the small
	// camera and reserve film. Its Story-only label must not consume Freeform
	// rays, including after camera pickup. The physical bench is untouched.
	const FS47Obj Archive = M->Web->Obj(TEXT("yard.objs.archive"));
	const FS47WebNode* Node = Archive ? M->Web->Node(Archive.I) : nullptr;
	if (UPrimitiveComponent* Proxy = Node ? Cast<UPrimitiveComponent>(Node->Comp.Get()) : nullptr)
	{
		if (ArchivePickupProxy.Get() != Proxy)
		{
			ArchivePickupProxy = Proxy;
			ArchivePickupCollision = uint8(Proxy->GetCollisionEnabled());
		}
		Proxy->SetCollisionEnabled(M->IsFreeform() ? ECollisionEnabled::NoCollision : ECollisionEnabled::Type(ArchivePickupCollision));
	}
}

void FS47PhotoLab::ShowCamera(bool bOn)
{
	PlaceCamera();
	// Hidden objects still catch raycasts in three.js, so the collected camera leaves layer 0; here
	// its meshes stop answering the line of sight.
	if (!M || !M->Web) return;
	const FS47Obj Cam = M->Web->Obj(TEXT("room.fieldCamera"));
	Cam.Traverse([bOn](FS47Obj O)
	{
		const FS47WebNode* N = O.W->Node(O.I);
		if (UPrimitiveComponent* P = N ? Cast<UPrimitiveComponent>(N->Comp.Get()) : nullptr) P->SetCollisionEnabled(bOn ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	});
	FS47Obj(Cam).SetVisible(bOn);
}

void FS47PhotoLab::Restore()
{
	if (!M || !M->IsFreeform()) return;
	// ShowCamera resolves the current Web and places the pickup before changing collision.
	const bool Owned = Fcam() && Fcam()->bHave;
	ShowCamera(!Owned);
	if (US47UI* U = Ui()) U->CameraButton(false); // (Owned && Touch(): no touch input in this version)
	// Freeform ownership must never alter Story's case state.
}

void FS47PhotoLab::Reset()
{
	if (US47FieldCamera* F = Fcam()) { F->Raise(false); F->bHave = false; }
	if (US47UI* U = Ui()) { U->Viewfinder(false); U->CameraButton(false); }
	ShowCamera(true);
	if (US47Yard* Y = M ? M->Yard.Get() : nullptr)
	{
		Y->SetVane(0); Y->SetWorkLamp(1);
		Y->WetPrint.SetVisible(false);
		for (FS47Obj& P : Y->DryPrints) P.SetVisible(false);
	}
}

// ---------- the camera ----------

void FS47PhotoLab::Toggle()
{
	if (!M || !M->IsFreeform()) return;
	if (FS47DevWaves::On(M)) return; // INVASION-PAD-20261124: the field camera is not raised or asked for in INVASION (its key is the flash, the pad's X reloads)
	US47FieldCamera* F = Fcam();
	US47UI* U = Ui();
	if (F && !F->bHave) { Toast(M->Freeform && M->Freeform->CameraLeftOut() ? S47TextCritic::T(TEXT("Your camera is where you last had it."),TEXT("Your camera is where you were taken.")) : TEXT("PHOTO LAB: Collect the field camera from the archive bench.")); return; }
	if (!EarlyCamera() || !F || !F->bHave) return;
	if (U && U->Modal()) return;
	F->Raise(!F->bRaised);
	if (US47Audio* A = Au()) A->Sfx(TEXT("click"), LabSnd(0.35f, F->bRaised ? 1.2f : 0.9f));
	if (U)
	{
		U->CameraButton(false, F->bRaised); // (Touch(): no touch input in this version)
		if (!F->bRaised) U->Viewfinder(false);
	}
}

FS47ShotCheck FS47PhotoLab::Check() const
{
	if (FS47T02Photo::InContext(M))
	{
		FString Reason; const bool Ready = FS47T02Photo::Ready(M, Reason);
		return { Reason, Ready, true };
	}
	return { TEXT("ROUTINE REFERENCE // INSTANT BACK"), false, false };
}

void FS47PhotoLab::FreeLine(FS47Viewfinder& V) const
{
	if (FS47T02Photo::InContext(M)) return;
	// The free frames' line in the viewfinder: ready (here the shutter takes one), or how many are left.
	if (!Free.Left && !Free.Expose) return;
	const int32 Left = Free.Left ? Free.Left() : 0;
	const bool bHere = !Status.bOk && !Status.bNear;
	V.bHasFree = true;
	V.FreeText = bHere ? (Left ? FString::Printf(TEXT("FREE FRAME // %d LEFT"), Left) : FString(TEXT("NO FREE FRAMES LEFT"))) : FString::Printf(TEXT("%d FREE FRAMES LEFT"), Left);
	V.bFreeOk = bHere && Left > 0;
	// CAMERA-UPGRADES-20261116: the lens's length and whether the flash is armed (S47CameraKit.h)
	const FString Kit = S47CameraKit::ViewfinderLine(M);
	if (!Kit.IsEmpty()) V.FreeText += TEXT("  //  ") + Kit;
}

void FS47PhotoLab::Shutter()
{
	if (!M || !M->IsFreeform()) return;
	US47FieldCamera* F = Fcam();
	US47Audio* A = Au();
	if (!F || !F->bRaised) return;
	F->Sync();
	if (FS47T02Photo::TryShutter(M)) return;
	const FS47ShotCheck C = Check();
	if (C.bOk) return; // (a case frame: only Story's chapter one had them, and its shutter; STORY-OUT-20261123)
	// away from the case's subjects the shutter takes a free frame (the album) while the roll lasts
	const FS47FreeShots* FreeShots = !C.bNear && (Free.Left || Free.Expose) ? &Free : nullptr;
	// (STORY-OUT-20261123: SC01's reserved last frame for the marked-lamp reference went with FS47Horror)
	if (FreeShots && FreeShots->Left && FreeShots->Left() > 0) { if (FreeShots->Expose) FreeShots->Expose(); return; }
	if (A) A->Sfx(TEXT("click"), LabSnd(0.3f, 0.7f));
	Toast(FreeShots ? FString(TEXT("No free frames left on the roll.")) : C.Text + TEXT(". No film used."), 2.6f);
}

void FS47PhotoLab::Update(double Dt)
{
	if (!EarlyCamera()) return;
	US47FieldCamera* F = Fcam(); US47UI* U = Ui();
	// PHOTO-GRADE-20261124 (s47.photo.Grade): how fast the hand moves with the camera up, smoothed over a third of a second, for the grade
	if (F && F->bRaised && M && M->Player && Dt > 0)
	{
		const FVector Now = M->Player->Pos;
		const double Step = HandAt ? FVector::Dist2D(FVector(Now.X, Now.Z, 0), FVector(HandAt->X, HandAt->Z, 0)) / Dt : 0.;
		// N-62 (s47.body.Aftershake): the hands that remember a meeting shake in spells; STEADY waits for the calm between. The larger of
		// the step and the tremor (never their sum), so the tremor alone never reaches a walking hand's penalty (0: as before)
		const double Tremor = S47Body::HandTremor(S47Body::Shake(), M->GetWorld() ? M->GetWorld()->GetTimeSeconds() : 0.);
		HandSmooth += (FMath::Max(FMath::Min(Step, 20.), Tremor) - HandSmooth) * FMath::Min(1., Dt / .33);
		HandAt = Now; S47PhotoLoop::NoteHand(HandSmooth);
	}
	else { HandAt.Reset(); HandSmooth = 0; }
	if (F && F->bRaised && U && U->Modal()) { F->Raise(false); U->Viewfinder(false); }
	// FELT-0212 (s47.photo.LiveFocus, HoldSteady): the live finder, the steady hand and the attention's tell
	// (only while the live finder is what is shown: a case frame's own finder has no live cues, sounds or steady point)
	StepLive(Dt, F && F->bRaised && U && !U->Modal() && M && M->IsFreeform() && !FS47T02Photo::InContext(M));
	if (F && F->bRaised && U && !U->Modal())
	{
		F->Sync(); Status = Check();
		const auto R = F->FrameRect();
		FS47Viewfinder V; V.X = R.X; V.Y = R.Y; V.W = R.W; V.H = R.H; V.Frame = TEXT("REFERENCE"); V.Status = Status.Text;
		FreeLine(V);
		// FELT-0212 (s47.photo.LiveFocus): away from a case frame the finder reads the subject live; the fixed line goes (the STEADY needle
		// on its mark is the only word)
		if (Live.bOn && !FS47T02Photo::InContext(M)) { V.Live = Live; V.Status = Live.bSteady ? FString(TEXT("STEADY")) : FString(); V.bOk = Live.bSteady; }
		if (M && M->IsFreeform() && M->Freeform && M->Freeform->Director)
		{
			bool Ready = false; const FString Hint = M->Freeform->Director->PhotoControlFieldHint(Ready);
			if (!Hint.IsEmpty()) { V.Frame = TEXT("CONTROL"); V.Status = Hint; V.bOk = Ready; }
		}
		U->Viewfinder(true, V);
	}
}

// ---------- FELT-0212: the live finder (S47PhotoLoop.h (f)) ----------

void FS47PhotoLab::AttentionTell(double Rise)
{
	// the light meter's needle slams to the pin with a dry knock: what the player just did was noticed out there
	Live.Tell = 1.f;
	if (US47Audio* A = Au())
	{
		A->Beep(58.f, .34f, .06f, 0.f, TEXT("sine"));
		A->Sfx(TEXT("click"), FS47Sound{ .Gain = .3f, .Rate = 2.4f });
	}
	S47Rumble::Pulse(M, .6f, .25f, S47Rumble::Low); // FELT-0212
	UE_LOG(LogTemp, Display, TEXT("S47: photo: the meter slams (attention rose %.2f)"), Rise);
}

void FS47PhotoLab::StepLive(double Dt, bool bUp)
{
	const bool bLiveOn = S47PhotoLoop::LiveFocus(), bSteadyOn = S47PhotoLoop::HoldSteady();
	const float Fd = float(FMath::Max(0., Dt));
	SinceShot += Dt;
	Live.Tell = FMath::Max(0.f, Live.Tell - Fd / 1.2f);
	Live.StampT = FMath::Max(0.f, Live.StampT - Fd / 1.8f);
	Live.Roll = FMath::Min(1.f, Live.Roll + Fd / .45f);
	// the attention, read only: a jump in half a second while the camera is up or just after a frame is felt at the camera
	const double Score = M && M->IsFreeform() && M->Freeform && M->Freeform->Attention ? M->Freeform->Attention->Score() : -1.;
	if (Score >= 0)
	{
		if (AttnFrom < 0) AttnFrom = Score;
		AttnWin += Dt;
		if (AttnWin >= .5)
		{
			const double Rise = Score - AttnFrom;
			if (bLiveOn && (bUp || SinceShot < 4.) && S47PhotoLoop::AttentionTell(Rise)) AttentionTell(Rise);
			AttnFrom = Score; AttnWin = 0;
		}
	}
	else { AttnFrom = -1; AttnWin = 0; }
	US47FieldCamera* F = Fcam();
	Live.bOn = bLiveOn && bUp;
	Live.Frames = Free.Left ? Free.Left() : -1;
	if (!bUp || !F || !(bLiveOn || bSteadyOn))
	{
		SteadyFor = 0; S47PhotoLoop::NoteSteady(0); S47PhotoLoop::NoteTurn(0); TurnAt.Reset(); TurnSmooth = 0;
		bLiveSubject = false; bWasSteady = false; LastBand = 0; LiveAcc = S47PhotoLoop::LiveTickS;
		Live.bSubject = Live.bSteady = false; Live.Split = 1.f; Live.Steady = 0.f; Live.Band = 0;
		return;
	}
	// how fast the view turns (degrees a second, smoothed over a fifth of a second)
	const FRotator Rot = F->PhotoRot;
	const double Turn = TurnAt && Dt > 0 ? FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Rot.Vector(), TurnAt->Vector()), -1., 1.))) / Dt : 0.;
	TurnSmooth += (FMath::Min(Turn, 360.) - TurnSmooth) * FMath::Min(1., Dt / .2);
	TurnAt = Rot;
	S47PhotoLoop::NoteTurn(TurnSmooth);
	// the subject, four times a second (FS47FreeformDirector::LiveSubject: a few line traces)
	LiveAcc += Dt;
	if (LiveAcc >= S47PhotoLoop::LiveTickS)
	{
		LiveAcc = 0;
		S47PhotoLoop::FGradeIn In;
		bLiveSubject = M && M->Freeform && M->Freeform->Director && M->Freeform->Director->LiveSubject(In);
		const double Omen = M && M->Omen ? M->Omen->Level() : 0.;
		Preview = S47PhotoLoop::PreviewIn(In, bLiveSubject, S47PhotoLoop::PriceOf(Omen, FMath::Max(0., Score)));
		US47Audio* A = Au();
		if (bLiveOn && A)
		{
			// the focus ring's detent as the patch closes a step, and a faint tone rising with the frame while a subject is in it
			if (bLiveSubject && Preview.Band > LastBand) A->Sfx(TEXT("click"), FS47Sound{ .Gain = .16f, .Rate = 2.6f });
			if (bLiveSubject) A->Beep(float(520. + 70. * FMath::Clamp(Preview.Points, 0, 8)), .22f, float(.0045 + .0012 * Preview.Band), 0.f, TEXT("sine"));
		}
		LastBand = bLiveSubject ? Preview.Band : 0;
	}
	// held still on it: the hand under SteadyHand and the view hardly turning
	const bool bStill = bLiveSubject && HandSmooth <= S47PhotoLoop::SteadyHand && TurnSmooth <= S47PhotoLoop::SteadyTurnDeg;
	// capped (nothing banked), a hitch frame counts a tenth of a second at most, a re-aim wipes it (S47PhotoLoop::SteadyStep)
	SteadyFor = bLiveSubject ? S47PhotoLoop::SteadyStep(SteadyFor, Dt, bStill, TurnSmooth) : 0.;
	S47PhotoLoop::NoteSteady(bSteadyOn ? SteadyFor : 0.);
	const bool bSteady = bLiveSubject && bStill && S47PhotoLoop::SteadyEarned(SteadyFor);
	if (bSteady && !bWasSteady && bLiveOn)
	{
		// the match needle settles on its mark: two small pips, as a 1986 focus confirm
		if (US47Audio* A = Au()) { A->Beep(1850.f, .045f, .014f, 0.f, TEXT("sine")); A->Beep(1850.f, .045f, .014f, .09f, TEXT("sine")); }
		S47Rumble::Pulse(M, .15f, .08f, S47Rumble::Tick); // FELT-0212
	}
	bWasSteady = bSteady;
	// what is drawn, smoothed
	const float K = float(FMath::Min(1., Dt / .18));
	Live.bSubject = bLiveSubject; Live.bSteady = bSteady; Live.Band = bLiveSubject ? Preview.Band : 0;
	Live.Split += ((bLiveSubject ? float(Preview.Split) : 1.f) - Live.Split) * K;
	Live.Steady += ((bLiveSubject ? float(FMath::Clamp(SteadyFor / S47PhotoLoop::SteadyHoldS, 0., 1.)) : 0.f) - Live.Steady) * K;
	Live.Shake = float(FMath::Clamp(HandSmooth / 1.2 + TurnSmooth / 40., 0., 1.));
	// HORROR-SETS-20261202 (s47.photo.MeterLies): the needle is an instrument: it wanders round the smoothed price and now and then
	// twitches with nothing behind it (S47PhotoLoop::MeterReading, seeded by the night); 0: the smoothed price as it is
	PriceSmooth += (Preview.Price - PriceSmooth) * FMath::Min(1., Dt / .5);
	MeterT += FMath::Max(0., Dt);
	const int32 MeterSeed = M && M->Freeform ? int32(uint32(M->Freeform->Seed()) * 31u + uint32(M->Freeform->Day()) * 131u) : 0;
	Live.Price = float(S47PhotoLoop::MeterReading(PriceSmooth, MeterT, MeterSeed, S47PhotoLoop::MeterLies()));
	// HORROR batch 3: ordinary things nearby (wires, a radiosonde's blink, a flare) move the needle too (S47Ordinary::MeterNoiseAt, 0 with
	// s47.field.Ordinary 0); only with MeterLies on, so 0 keeps the needle as it was
	if (S47PhotoLoop::MeterLies() && M && M->Player && M->Freeform)
	{
		const FVector Road = S47Legs::ORIGINS(TEXT("road"));
		const FVector2D At(M->Player->Pos.X - Road.X, M->Player->Pos.Z - Road.Z);
		Live.Price = FMath::Clamp(Live.Price + S47Ordinary::MeterNoiseAt(M, At, M->Freeform->Seed()), 0.f, 1.f);
	}
}

void FS47PhotoLab::ShutterFelt(const FS47AlbumShot& Shot, int32 Left)
{
	US47Audio* A = Au(); US47UI* U = Ui();
	const bool bFeel = S47PhotoLoop::ShutterFeel() && M && M->IsFreeform();
	SinceShot = 0;
	if (S47PhotoLoop::LiveFocus())
	{
		// the frame counter turns over (it shows each frame, not only at five, one and none)
		Live.FramesWas = Left + 1; Live.Frames = Left; Live.Roll = 0.f;
	}
	if (!bFeel)
	{
		if (A) A->Shutter();
		if (U) U->ShutterFlash();
		return;
	}
	bool bHot = false;
	const S47PhotoLoop::EShot R = M->Freeform && M->Freeform->Director ? M->Freeform->Director->ShutterResult(Shot.Id, bHot) : S47PhotoLoop::EShot::Empty;
	const double Hour = M->Freeform ? FMath::Fmod(FMath::Max(0., M->Freeform->Clock()), 86400.) / 3600. : 0.;
	const bool bNight = Hour >= 19.5 || Hour < 6.;
	const S47PhotoLoop::FShutterFeel Feel = S47PhotoLoop::FeelOf(R, bHot, Shot.Grade, bNight);
	const bool bCaught = R == S47PhotoLoop::EShot::Caught;
	if (A)
	{
		A->Shutter();
		if (Feel.Clicks >= 2)
		{
			// the film wound on, twice: the frame is worth keeping
			A->Sfx(TEXT("click"), FS47Sound{ .Gain = .42f, .Rate = 1.7f, .When = .18f });
			A->Sfx(TEXT("click"), FS47Sound{ .Gain = .36f, .Rate = 1.45f, .When = .34f });
		}
		else if (Feel.bDead) A->Sfx(TEXT("click"), FS47Sound{ .Gain = .22f, .Rate = .62f, .When = .1f }); // a dead click: nothing on it (its only tell, SHUTTER-QUIET)
		const FString Beat = Feel.Beats > 0 ? S47ScenSounds::Own(A, TEXT("scenHeartbeatPair")) : FString();
		for (int32 B = 0; B < Feel.Beats; ++B)
		{
			const float When = .12f + .85f * B;
			const float G = bHot ? .95f : Shot.Grade >= S47PhotoLoop::GradeClear ? .8f : .6f;
			if (!Beat.IsEmpty()) A->Sfx(Beat, FS47Sound{ .Gain = G, .Rate = 1.f, .When = When, .Lp = 420.f });
			else { A->Beep(46.f, .16f, .05f * G, When, TEXT("sine")); A->Beep(46.f, .12f, .03f * G, When + .26f, TEXT("sine")); }
		}
		if (bHot) A->Beep(52.f, .6f, .05f, .05f, TEXT("sine")); // under it, the low sting of a frame they saw taken
	}
	if (U) U->ShutterFlash(Feel.bWhite ? (bHot ? 2 : 1) : 0); // (the words are the Director's: a caught frame's own line, every other the old one)
	// (HORROR-SETS-20261202, s47.photo.ShutterQuietCaught: a caught frame nobody watched has no heartbeat, only the shutter's tick)
	if (bHot) S47Rumble::Pulse(M, .8f, .5f, S47Rumble::Heartbeat); else if (bCaught && Feel.Beats > 0) S47Rumble::Pulse(M, .45f, .3f, S47Rumble::Heartbeat); else S47Rumble::Pulse(M, .25f, .08f, S47Rumble::Tick); // FELT-0212
	Live.Stamp = Feel.Stamp; Live.StampT = Feel.Stamp.IsEmpty() ? 0.f : 1.f; Live.StampKind = bCaught && !Feel.Stamp.IsEmpty() ? (bHot ? 2 : 1) : 0;
	SteadyFor = 0; // the shutter's kick: hold it again for the next
	UE_LOG(LogTemp, Display, TEXT("S47: photo: shutter felt for %s: %s%s, grade %d, %d left"), *Shot.Id, *Feel.Stamp, bHot ? TEXT(" (hot)") : TEXT(""), Shot.Grade, Left);
}

// ---------- the wet bench (Freeform) ----------

FString FS47PhotoLab::BenchLabel() const
{
	if (!M || !M->Night || !M->Night->Album) return FString();
	const FS47AlbumShot* Shot = M->Night->Album->PendingLabPhoto();
	// D45-20261110 (D45-17): the bench says what the darkroom still needs before developing or fixing.
	if (Shot && Shot->LabStage < 2 && M->Freeform && M->Freeform->Darkroom && M->Web && M->Freeform->HasPowerForReactiveLight())
	{
		const bool bDoor = M->Web->IsDoorOpen(TEXT("labDoor")), bSafeOn = M->Freeform->Darkroom->SafelightOn();
		if (bDoor || !bSafeOn) return FString(bDoor && !bSafeOn ? TEXT("Wet bench / close the door and switch on the safelight") : bDoor ? TEXT("Wet bench / close the door first") : TEXT("Wet bench / switch on the safelight first"));
	}
	// DARKROOM-BENCH-20261122 (s47.photo.BenchOnePress): one press takes the print the rest of the way
	if (Shot && FS47Darkroom::OnePressOn()) return Shot->LabStage == 0 ? FString(TEXT("Develop and fix exposed photograph")) : Shot->LabStage == 1 ? FString(TEXT("Fix and collect photograph")) : FString(TEXT("Collect developed photograph"));
	return !Shot ? FString(TEXT("Photo lab wet bench")) : Shot->LabStage == 0 ? FString(TEXT("Develop exposed photograph")) : Shot->LabStage == 1 ? FString(TEXT("Transfer photograph to fixer")) : FString(TEXT("Collect developed photograph"));
}

TArray<TPair<FString, FString>> FS47PhotoLab::BenchSteps() const
{
	return {
		{ TEXT("1 / DEVELOP EXPOSED FILM"), TEXT("Door shut, safelight on. The original negative is kept.") },
		{ TEXT("2 / TRANSFER PRINT TO FIXER"), TEXT("Until it is fixed, white light ruins the print.") },
		// PT160-LOOPS-20261121 (playtest d160: the bench sent the print to OPS, and OPS said nothing to claim): with s47.loop.Desk the
		// bench registers the print's claim itself (RegisterAtBench), so it no longer says OPS
		{ TEXT("3 / COLLECT THE ORIGINAL"), S47PhotoOwn::PayAtOps() ? TEXT("The print is safe in any light now. Check the OPS PC for claims.") : S47PhotoLoop::BenchPays() ? TEXT("The print is safe in any light now. Any claim on it is stamped here as it is collected.") : TEXT("The print is safe in any light now. Take it to OPS.") } // PAY-AT-OPS-20261127
	};
}

// One bench action from Stage, with every rule the panel's button had (the bench in reach, power, the darkroom, a ruined print's
// chemicals). OutTook: the time's toast tail; OutMore: the tank's extra frame line after a taking. False: nothing advanced (said).
bool FS47PhotoLab::BenchStepOnce(const FString& Id, int32 Stage, bool bQuiet, FString& OutTook, FString& OutMore, FString* OutWhy)
{
	OutTook.Empty(); OutMore.Empty();
	const auto Say = [this, OutWhy](const FString& T, float Secs) { if (OutWhy) *OutWhy = T; else Toast(T, Secs); };
	US47Yard* Y = M ? M->Yard.Get() : nullptr;
	if (!M || !M->IsFreeform() || !M->Night || !M->Night->Album || !M->Freeform || !M->Player || !Y) return false;
	if (FVector::Distance(M->Player->Pos, Y->Obj(TEXT("wetBench")).WorldPosition()) > 2.6) { Say(TEXT("PHOTO LAB: Return to the wet bench to continue processing."), 3.2f); return false; }
	if (!M->Freeform->HasPowerForReactiveLight()) { Say(TEXT("PHOTO LAB: Restore power; your original is retained."), 3.2f); return false; }
	// D45-20261110: the same darkroom rule again, the door or the switch may have changed while the panel was up.
	FS47Darkroom* const Room = M->Freeform->Darkroom.Get();
	const FString Held = Stage >= 2 ? FString() : Room ? Room->Block() : M->Web->IsDoorOpen(TEXT("labDoor")) ? FString(TEXT("PHOTO LAB: Close the door first.")) : FString();
	if (!Held.IsEmpty()) { Say(Held, 4.f); return false; }
	if (Room && Stage == 0 && !Room->PayReprint(Id)) return false; // DARKROOM-LIFE-20261124: the chemicals again for a ruined print (said there)
	if (!M->Night->Album->AdvanceLabPhoto(Id, Stage)) return false;
	if (Room && Stage == 0) Room->Reprinted(Id);
	// DARKROOM-LIFE-20261124: the step takes the night's time, and the night's beat may come while the print is in the developer
	OutTook = Room ? Room->BenchStep(Id, Stage) : FString();
	if (!bQuiet) if (US47Audio* A = Au()) A->PourThree(Y->WetPrint.WorldPosition());
	// HORROR-IDEAS-20261106-10: after a taking, one frame more out of the tank than was exposed (FS47TakenGlimpse)
	if (FS47TakenGlimpse* G = Stage == 0 ? FS47TakenGlimpse::Of(M) : nullptr) if (!G->Tank(Id, OutMore)) OutMore.Empty();
	M->RequestAutosave();
	return true;
}

bool FS47PhotoLab::DevBenchPress()
{
	if (!M || !M->Night || !M->Night->Album) return false;
	const FS47AlbumShot* Shot = M->Night->Album->PendingLabPhoto();
	if (!Shot) return false;
	const FString Id = Shot->Id;
	UseWetBench();
	const FS47AlbumShot* After = M->Night->Album->Shots().FindByPredicate([&Id](const FS47AlbumShot& S) { return S.Id == Id; });
	return After && After->IsDeveloped();
}

void FS47PhotoLab::UseWetBench()
{
	US47Yard* Yard = M ? M->Yard.Get() : nullptr;
	if (!M || !M->IsFreeform() || !M->Night || !M->Night->Album || !M->Freeform || !Yard || !M->Player) return;
	if (!M->Freeform->HasPowerForReactiveLight()) { Toast(TEXT("PHOTO LAB: Restore power before processing the photograph.")); return; }
	const FS47AlbumShot* Shot = M->Night->Album->PendingLabPhoto();
	// ENLARGE-20261108: nothing to develop, the enlarger beside the bench. DARKROOM-BENCH-20261122 (s47.photo.Enlarger): the enlarger is
	// its own machine now, used where it stands; the bench says so.
	if (!Shot && M->Freeform->Enlarger && !FS47Enlarger::MachineOn()) { M->Freeform->Enlarger->Open(); return; }
	if (!Shot)
	{
		S47Panels::WetBench(Ui(), FString(), 0, FS47Enlarger::MachineOn() ? TEXT("No exposed photographs are waiting. Completed originals remain in the notebook album. The enlarger beside the bench makes a larger print of any of them.")
			: FString(S47PhotoOwn::PayAtOps() ? TEXT("No exposed film is waiting. Developed prints are in the notebook album; the OPS PC pays for them.") : S47PhotoOwn::PayAtBench() ? TEXT("No exposed photographs are waiting. Completed originals remain in the notebook album; other field evidence is filed at OPS.") : TEXT("No exposed photographs are waiting. Completed originals remain in the notebook album; submit field evidence at OPS.")), [] {});
		return;
	}
	const FString Id = Shot->Id;
	const int32 Stage = Shot->LabStage;
	// D45-20261110 (D45-17): one rule with the enlarger (FS47Darkroom): the door shut and the safelight on before the paper sees
	// the developer or the fixer. A fixed print is safe in any light.
	FS47Darkroom* const DarkLab = M->Freeform->Darkroom.Get();
	const FString Why = Stage >= 2 ? FString() : DarkLab ? DarkLab->Block() : M->Web->IsDoorOpen(TEXT("labDoor")) ? FString(TEXT("PHOTO LAB: Close the door first.")) : FString();
	if (!Why.IsEmpty()) { Toast(Why, 4.f); return; }
	const bool bReprint = Stage == 0 && DarkLab && DarkLab->WasFogged(Id);
	// DARKROOM-BENCH-20261122 (s47.photo.BenchOnePress): one press, the developer, the stop, the fixer and the rinse in one short sequence.
	// The time is the three steps' (FS47Darkroom::BenchStep each, so the shut-in beat may still come); the sounds are the steps' in one
	// run: the pour into the developer, the tray tipped into the fixer, the paper lifted out; the print and its lines are the collect's.
	if (FS47Darkroom::OnePressOn())
	{
		FString More, Stop;
		int32 Done = 0;
		double Minutes = 0; // what the steps charged (BenchStep spends StepMinutes each, with s47.darkroom.Life)
		for (int32 St = Stage; St < 3; ++St)
		{
			FString Took, Extra;
			if (!BenchStepOnce(Id, St, true, Took, Extra, &Stop)) break;
			if (!Extra.IsEmpty()) More = Extra;
			if (!Took.IsEmpty()) Minutes += FS47Darkroom::StepMinutes(St); // BenchStep's tail says it charged this step's time
			++Done;
		}
		if (Done && Au())
		{
			US47Audio* A = Au();
			A->PourThree(Yard->WetPrint.WorldPosition());
			if (Stage + Done >= 2) A->Sfx(TEXT("click"), FS47Sound{ .Gain = .35f, .Rate = .8f, .When = 1.9f });
			if (Stage + Done >= 3) A->Sfx(TEXT("paper1"), FS47Sound{ .Gain = .3f, .Rate = .9f, .When = 2.5f });
		}
		UE_LOG(LogTemp, Display, TEXT("S47: darkroom: one press, %s from stage %d to %s (%.0f minutes)"), *Id, Stage, Stage + Done >= 3 ? TEXT("collected") : TEXT("stopped"), Minutes);
		if (Stage + Done < 3)
		{
			// A rule stopped it on the way: what was spent, where the print waits, and the bench at that stage, so the next press goes on.
			if (!Done) { if (!Stop.IsEmpty()) Toast(Stop, 4.f); return; }
			const int32 Now = Stage + Done;
			Toast(Stop + (Stop.IsEmpty() ? TEXT("") : TEXT(" ")) + (Now == 1 ? TEXT("The print waits in the developer.") : TEXT("The print waits in the fixer.")) + FS47Darkroom::OnePressLine(Minutes), 5.f);
			TArray<S47Kit::FW> Wait;
			Wait.Add(S47Kit::Section(TEXT("SARO / PHOTO LAB"), TEXT("FILM: ") + Id));
			Wait.Add(S47Kit::Steps(BenchSteps(), Now));
			if (!Stop.IsEmpty()) Wait.Add(S47Kit::Text(Stop));
			if (!More.IsEmpty()) Wait.Add(S47Kit::Text(More));
			Wait.Add(S47Kit::Action(Now == 1 ? TEXT("FIX AND COLLECT THE PRINT") : TEXT("COLLECT THE PRINT"), [this] { UseWetBench(); }));
			if (Ui()) Ui()->Open(S47Kit::Shell(Ui(), TEXT("WET BENCH"), S47Kit::Col(Wait)));
			return;
		}
		Toast(FString(S47PhotoOwn::PayAtOps() ? TEXT("PHOTO LAB: Print hung. Check the OPS PC for claims.") : S47PhotoLoop::BenchPays() ? TEXT("PHOTO LAB: Developed, fixed and collected. The original is retained in your album.") : TEXT("PHOTO LAB: Developed, fixed and collected. Submit it at OPS; the original is retained in your album."))
			+ FS47Darkroom::OnePressLine(Minutes), 4.5f);
		BenchDone(Id, More);
		return;
	}
	// Refresh this same bench session after each action.
	const TArray<TPair<FString, FString>> LabSteps = BenchSteps();
	TArray<S47Kit::FW> Rows;
	Rows.Add(S47Kit::Section(TEXT("SARO / PHOTO LAB"), TEXT("FILM: ") + Id + TEXT("  /  ") + Shot->Place));
	Rows.Add(S47Kit::Steps(LabSteps, Stage));
	// DARKROOM-LIFE-20261124 (s47.darkroom.Life): a new print takes the chemicals again
	const bool bReprintPaid = bReprint && DarkLab->ReprintOwed(Id);
	if (bReprint) Rows.Add(S47Kit::Small(bReprintPaid ? FString::Printf(TEXT("Light ruined the last print. The negative is fine; a new print takes the chemicals again, $%d, and the time."), FS47Darkroom::ReprintChemicals)
		: FString(TEXT("Light ruined the last print. The negative is fine, and a new print costs nothing."))));
	if (Stage == 2) Rows.Add(SNew(SBox).HAlign(HAlign_Center)[S47Kit::Image(S47Image::FromDataUrl(Shot->Url), 480.f)]);
	const FString Label = bReprintPaid ? FString::Printf(TEXT("MAKE A NEW PRINT FROM THE NEGATIVE ($%d CHEMICALS)"), FS47Darkroom::ReprintChemicals) : bReprint ? TEXT("MAKE A NEW PRINT FROM THE NEGATIVE") : Stage == 0 ? TEXT("LOAD SEALED FILM INTO TANK") : Stage == 1 ? TEXT("TRANSFER CONTACT PRINT TO FIXER") : TEXT("COLLECT AND EXAMINE PRINT");
	Rows.Add(S47Kit::Action(Label, [this, Id, Stage]
	{
		FString Took, More;
		if (!BenchStepOnce(Id, Stage, false, Took, More)) return;
		Toast(FString(Stage == 0 ? TEXT("PHOTO LAB: Contact print ready. Transfer it to the fixer.") : Stage == 1 ? TEXT("PHOTO LAB: Print fixed. Collect the original.")
			: S47PhotoOwn::PayAtOps() ? TEXT("PHOTO LAB: Print hung. Check the OPS PC for claims.") : S47PhotoLoop::BenchPays() ? TEXT("PHOTO LAB: Print collected. The original is retained in your album.") : TEXT("OPS: Submit the developed field photograph. The original is retained in your album.")) + Took, 4.5f); // PT160-LOOPS-20261121
		if (!More.IsEmpty()) Toast(More, 5.f); // HORROR-IDEAS-20261106-10
		if (Stage < 2) { UseWetBench(); return; }
		BenchDone(Id, FString());
	}));
	if (Ui()) Ui()->Open(S47Kit::Shell(Ui(), TEXT("WET BENCH"), S47Kit::Col(Rows)));
}

// The print collected (the last step, or the one press): what came out on it, its registration at the bench, and the panel.
void FS47PhotoLab::BenchDone(const FString& Id, const FString& TankLine)
{
	if (!M || !M->Freeform || !M->Night || !M->Night->Album) return;
	FS47Darkroom* const Room = M->Freeform->Darkroom.Get();
	const TArray<TPair<FString, FString>> LabSteps = BenchSteps();
	// DEVELOP-FINDS-20261117 (Tom: «DETTE bør jo komme frem i fremkalling»): what is too small on the negative comes out on the print.
	const FString OnPrint = M->Freeform->Enlarger ? M->Freeform->Enlarger->Developed(Id) : FString();
	// DARKROOM-LIFE-20261124: and now and then something that was not in the viewfinder (never tagged, never paid)
	FString ExtraId;
	const FString Unbidden = Room ? Room->Surprise(Id, ExtraId) : FString();
	if (M->Freeform->Happenings) M->Freeform->Happenings->FirstHourPrintCollected(Id); // FIRSTHOUR-20261122: «Something small in the hay door.»
	// LOOP-DESK-20261120 (s47.loop.Desk): the print lifted from the fixer is registered and paid here, through the same registration as
	// OPS (its receipt, records, photographs and case board as before), its finds on the print included (Developed, above)
	const int32 AtBench = M->Freeform->RegisterAtBench(Id);
	const FS47AlbumShot* Finished = M->Night->Album->Shots().FindByPredicate([&Id](const FS47AlbumShot& S) { return S.Id == Id; });
	TArray<S47Kit::FW> Done;
	Done.Add(S47Kit::Section(TEXT("SARO / PHOTO LAB"), TEXT("FILM: ") + Id + TEXT("  /  DEVELOPED")));
	Done.Add(S47Kit::Steps(LabSteps, LabSteps.Num())); // every step marked DONE
	if (Finished) Done.Add(SNew(SBox).HAlign(HAlign_Center)[S47Kit::Image(S47Image::FromDataUrl(Finished->Url), 480.f)]);
	// PHOTO-GRADE-20261124 (s47.photo.Grade): the grade on the back, seen now that it is developed
	if (Finished && Finished->Grade >= 0 && S47PhotoLoop::Grade()) Done.Add(S47Kit::Text(S47PhotoLoop::GradeBackLine(Finished->Grade)));
	if (Finished) if (const FString Gz = S47PhotoGaze::SeenBackLine(Finished->GazeSeen); !Gz.IsEmpty()) Done.Add(S47Kit::Text(Gz)); // PHOTO-GAZE-20261203
	if (Finished) if (const FString Vl = FS47Album::VeilLine(Finished->bVeiled); !Vl.IsEmpty()) Done.Add(S47Kit::Text(Vl)); // N-90 FILM-FOG-20261205
	if (AtBench > 0) Done.Add(S47Kit::Text(S47LoopDesk::BenchLine(AtBench)));
	// PHOTO-LOOP-20261122 (s47.photo.Coherence): what was paid with a known landmark in the frame says so on the print, in the hand
	if (AtBench > 0 && Finished && S47PhotoLoop::Coherence()) if (const FString Mark = S47PhotoLoop::LandmarkIn(Finished->Targets, false); !Mark.IsEmpty()) Done.Add(S47Kit::Text(S47PhotoLoop::PrintLine(Mark)));
	// PHOTO-OWN-20261120: what the print shows is said here, once it is in the hand (not at the shutter)
	// SHUTTER-QUIET-20261120: or that nothing came out, plainly
	if (const FString Shows = !M->Freeform->Director ? FString() : M->Freeform->Director->PrintEmpty(Id) ? S47PhotoOwn::EmptyLine(1, 1) : M->Freeform->Director->PrintLine(Id); !Shows.IsEmpty()) Done.Add(S47Kit::Text(Shows));
	if (const FS47TakenGlimpse* G = FS47TakenGlimpse::Of(M)) if (const FString Unknown = G->BenchLine(Id); !Unknown.IsEmpty()) Done.Add(S47Kit::Text(Unknown)); // HORROR-IDEAS-20261106-10
	if (!TankLine.IsEmpty()) Done.Add(S47Kit::Text(TankLine)); // the one press: the tank's extra frame, said on the panel rather than in a toast
	if (!OnPrint.IsEmpty()) Done.Add(S47Kit::Text(OnPrint));
	if (!Unbidden.IsEmpty()) Done.Add(S47Kit::Text(Unbidden)); // DARKROOM-LIFE-20261124
	if (const FS47AlbumShot* Extra = ExtraId.IsEmpty() ? nullptr : M->Night->Album->Shots().FindByPredicate([&ExtraId](const FS47AlbumShot& S) { return S.Id == ExtraId; }))
		Done.Add(SNew(SBox).HAlign(HAlign_Center)[S47Kit::Image(S47Image::FromDataUrl(Extra->Url), 300.f)]);
	// PHOTO-WALL-20261124 (s47.photo.Wall): stick it up on the darkroom's walls, anywhere
	if (FS47DarkroomWall* Wall = Room ? Room->Wall() : nullptr; Wall && Wall->CanPin(Id))
		Done.Add(S47Kit::Button(FS47DarkroomWall::Anywhere() ? TEXT("PIN TO A WALL AT SARO") : TEXT("PIN TO THE DARKROOM WALL"), [this, Id] // SARO-WALLS-20261127
		{
			FS47Darkroom* R = M && M->Freeform ? M->Freeform->Darkroom.Get() : nullptr;
			if (FS47DarkroomWall* W = R ? R->Wall() : nullptr) { if (Ui()) Ui()->Close(); W->Hold(Id); }
		}));
	// DARKROOM-BENCH-20261122 (s47.photo.Enlarger): the enlarger beside the bench, on this print
	if (FS47Enlarger::MachineOn() && M->Freeform->Enlarger && Finished && !Finished->Url.IsEmpty())
		Done.Add(S47Kit::Button(TEXT("TAKE IT TO THE ENLARGER"), [this, Id]
		{
			if (M && M->Freeform && M->Freeform->Enlarger) M->Freeform->Enlarger->Open(Id);
		}));
	// LOOP-DESK-20261120: with the bench registering, OPS is not where this print's claim goes
	Done.Add(S47Kit::Text(S47PhotoOwn::PayAtOps() ? TEXT("Print filed in your album. Check PHOTOGRAPHS at the OPS PC for claims.") // PAY-AT-OPS-20261127
		: !S47PhotoLoop::BenchPays() ? TEXT("Original collected. Register eligible evidence at OPS; the original stays in your album.")
		: AtBench > 0 ? TEXT("Original collected; the original stays in your album.") : TEXT("Original collected; the original stays in your album. A print's claim is registered here at the bench, not at OPS.")));
	// LOOP-LEDGER-20261120: the chemicals were used: what the weekly sheet charges for it (WeekCosts counts it by the frame's day)
	// PT160-LOOPS-20261121: the line from FS47FreeformSession::BenchChemicals (the self-test's), and in the log for playtests
	if (const FString Chem = FS47FreeformSession::BenchChemicals(M->Night->Album->Shots(), Id, M->Freeform->NextReviewDay(), M->Freeform->RulesLive()); !Chem.IsEmpty())
	{
		Done.Add(S47Kit::Text(Chem));
		UE_LOG(LogTemp, Display, TEXT("S47: darkroom chemicals: %s (%s)"), *Chem, *Id);
		if (US47Audio* A = Au()) { A->Sfx(TEXT("click"), FS47Sound{ .Gain = .4f, .Rate = .7f, .When = .35f }); A->Sfx(TEXT("paper1"), FS47Sound{ .Gain = .3f, .When = .45f }); } // the sheet's tick
	}
	if (M->Night->Album->PendingLabPhoto()) Done.Add(S47Kit::Button(TEXT("DEVELOP NEXT EXPOSED PHOTOGRAPH"), [this] { UseWetBench(); }, true));
	if (Ui()) Ui()->Open(S47Kit::Shell(Ui(), TEXT("WET BENCH"), S47Kit::Col(Done)));
}
