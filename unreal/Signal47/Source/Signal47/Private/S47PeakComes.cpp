// PEAK-COMES-20261204: the night's Peak act brought to the player (see the header).
#include "S47PeakComes.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "S47Ambience.h"
#include "S47Audio.h"
#include "S47DoorLoop.h"
#include "S47EventPlaces.h"
#include "S47FarmSite.h"
#include "S47FieldChase.h"
#include "S47FieldRadio.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47ForcedGlance.h"
#include "S47Gaze.h"
#include "S47Hide.h"
#include "S47Happenings.h"
#include "S47Legs.h"
#include "S47LoudSlots.h"
#include "S47Main.h"
#include "S47NightBudget.h"
#include "S47NightTally.h"
#include "S47OpenLand.h"
#include "S47PhotoGaze.h"
#include "S47RoadTerrain.h"
#include "S47Seen.h"
#include "S47Stress.h"
#include "S47Taken.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"

namespace S47PeakComesLocal
{
	TAutoConsoleVariable<int32> PcCvOn(TEXT("s47.night.PeakComes"), 1, TEXT("PEAK-COMES-20261204 (blind critic d254: the Peak at 22:11 sent nothing, 20:08 to 04:24 empty): 1 when the night shape's Peak has begun (the clock or an arrival) and 20 game minutes have gone with no act granted and nothing loud in progress, the director brings the night's act to the player: out, the lights over the land held 200 to 450 m ahead within 8 degrees of the view (the director's town_lights, at the farm's size, named after the nearest place, their marks left under them); in SARO's building (or by the seed in its yard) SARO's response_lights. The Hive's per-night seed chooses which, how far and how high; the loud book is asked as for any light act (a distant light 1 point, over SARO 2; never near contact). The gaze watches it up to 20 s ('S47: gaze peak:N ...'); missed, one follow-up 10 to 15 minutes later (the coyotes from that way and the lights again). Logged 'S47: peak comes <act> at <place> <dist> m'. 0: the Peak only opens the gate, as before."));
	TAutoConsoleVariable<int32> PcCvSecondSign(TEXT("s47.night.SecondSign"), 1, TEXT("NIGHT1-VISIBLE-20261204 (blind critic d255: after the Peak's lights at 20:41 the night was empty till 04:00): 1 (default) when the Peak's brought act was seen or glimpsed, it comes once more as an echo between 23:00 and 02:00 (an hour after it at the soonest, the seed's time), with the coyotes from that way, ahead in the view, while the player is still out (the Peak or the way home; never in the Afterglow). The same act: the loud book has it, no second slot or points; lights 150 m and more off, never near contact. 0: the follow-up only after a missed one, as before."));
	TAutoConsoleVariable<int32> PcCvGlancePeak(TEXT("s47.gaze.GlancePeak"), 1, TEXT("GLANCE-PEAK-20261205 (N-24; blind critics: the Peak's lights on night 1 'glimpsed 0.0 s'): 1 (default) on nights 1 to 4, while the gaze watches the lights the Peak brought and the player looks more than 15 degrees off them (1.5 s into the watch at the soonest, 3 s of it left at least), the week's one forced glance (s47.gaze.ForcedGlance) is offered to them, once a watch and given at most once a night: a far relay's dull clack from that way, then the view eased 60-80% toward them for under a second. Never during a chase or while hidden; ForcedGlance's own rules hold (Camera moments, Head motion, driving, menus, a held camera, once a week: whichever comes first). Logged 'S47: peak comes: glance offered ...'. 0: nothing offered, as before."));
	int32 PcForce = -1;
	bool bPcGlanceTried = false; // GLANCE-PEAK-20261205: ForcedGlance asked during this watch (once a watch: its refusals are logged)
	S47PeakComes::FState PcLive;
	// The act under the gaze: its key, its points (three's metres) and the real seconds watched
	bool bPcWatching = false;
	double PcStandUntil = -1; // PHOTO-GAZE-PEAK-20261204: FPlatformTime::Seconds() the act stops standing for the camera (PcStandAfterS after its watch)
	inline constexpr double PcStandAfterS = 30.;
	FString PcKey, PcAct, PcPlace;
	TArray<FVector> PcPoints;
	double PcWatched = 0, PcDist = 0;
	bool bPcFollowWatch = false;
	S47PeakComes::EAct PcLastAct = S47PeakComes::EAct::None; // the act the last delivery started
	TSet<FString> PcSaid; int32 PcSaidNight = 0;

	FString PcClock(double Clock)
	{
		if (!FMath::IsFinite(Clock) || Clock < 0) return TEXT("--:--");
		const int32 Mn = int32(FMath::Fmod(Clock, 86400.) / 60. + 1e-6);
		return FString::Printf(TEXT("%02d:%02d"), (Mn / 60) % 24, Mn % 60);
	}
	// Once a night per reason (a start that could not be made is tried again every RetryS)
	void PcSayOnce(int32 Night, const FString& Line)
	{
		if (PcSaidNight != Night) { PcSaid.Reset(); PcSaidNight = Night; }
		if (PcSaid.Contains(Line)) return;
		PcSaid.Add(Line);
		UE_LOG(LogTemp, Display, TEXT("S47: peak comes: night %d %s"), Night, *Line);
	}
	// The ground under a road-local point of this area, as the happenings seat what they draw there (FS47Happenings::WorldOf)
	bool PcGround(const US47Main* M, const FString& Leg, double Rx, double Rz, FVector& Out)
	{
		if (Leg.IsEmpty() || Leg == TEXT("roswell")) return false;
		Out = S47OpenLand::FromRoad(Leg, Rx, Rz);
		double Y = S47Legs::ORIGINS(TEXT("road")).Y + S47RoadTerrain::SurfaceY(Rx, Rz);
		if ((Leg == TEXT("saro") || Leg == TEXT("motel")) && S47OpenLand::InSaroCore(Rx, Rz)) Y = S47Legs::SaroFloorAt(Out.X, Out.Z);
		if (M && M->Player && M->Player->Floor && FVector2D::Distance(FVector2D(Out.X, Out.Z), FVector2D(M->Player->Pos.X, M->Player->Pos.Z)) < 350)
		{
			const double Fl = M->Player->Floor(Out.X, Out.Z);
			if (FMath::IsFinite(Fl)) Y = Fl;
		}
		// (review 4) beyond the walker's reach the road's terrain table knows no mesa: the world's own ground under the point, traced down
		// from high over it (the first blocking hit on Visibility), when this world has it there
		if (M && M->Web && FMath::IsFinite(Y))
			if (UWorld* W = M->Web->GetWorld())
			{
				FHitResult Hit;
				FCollisionQueryParams Q(SCENE_QUERY_STAT(S47PeakGround), false);
				if (W->LineTraceSingleByChannel(Hit, S47Three::ToUE(FVector(Out.X, Y + 600., Out.Z)), S47Three::ToUE(FVector(Out.X, Y - 300., Out.Z)), ECC_Visibility, Q) && Hit.bBlockingHit)
				{
					const double TY = S47Three::ToThree(Hit.ImpactPoint).Y;
					if (FMath::IsFinite(TY)) Y = TY;
				}
			}
		Out.Y = Y;
		return FMath::IsFinite(Y);
	}
	bool PcClear(const US47Main* M, const FVector& Eye, const FVector& At)
	{
		return M && M->Web && S47Gaze::ClearTo(M->Web, S47Three::ToUE(Eye), S47Three::ToUE(At), TArrayView<UPrimitiveComponent* const>(), 300.);
	}
	// The act's points under the gaze: the lights' middle and the two ends of their spread (FS47FreeformDirector's FarmAt: about 22 m)
	TArray<FVector> PcPointsOf(const FVector& Mid)
	{
		return { Mid, Mid + FVector(22, 0, 0), Mid - FVector(22, 0, 0) };
	}
	// PHOTO-GAZE-PEAK-20261204: the act's points in Unreal's terms (three's metres to centimetres)
	TArray<FVector, TInlineAllocator<3>> PcPointsUE(TArrayView<const FVector> PointsThree)
	{
		TArray<FVector, TInlineAllocator<3>> Out;
		for (const FVector& P : PointsThree) Out.Add(S47Three::ToUE(P));
		return Out;
	}
	// (review) response_lights is brought exactly when the player is in SARO's building: never indoors for it (the line from the lens is
	// still traced, walls stop it; S47Gaze::ClearTo looks through glass and thin translucent parts, so a window passes). The lights over
	// the land: indoors in SARO's building is not shown.
	void PcStands(US47Main* M, int32 Night)
	{
		if (PcKey.IsEmpty() || PcPoints.IsEmpty()) return;
		const bool bIndoors = PcAct != S47PeakComes::ActId(S47PeakComes::EAct::SaroLights) && FS47FieldRadio::InSaroBuilding(M);
		const TArray<FVector, TInlineAllocator<3>> Ue = PcPointsUE(PcPoints);
		S47PhotoGaze::Stands(PcKey, Night, Ue, (S47PeakComes::MaxM + 400.) * 100., 300., TArrayView<UPrimitiveComponent* const>(), bIndoors);
	}
	// (review) after its watch the act still stands PcStandAfterS real seconds (the lights are still up: a late camera counts)
	void PcStandAfter(US47Main* M, int32 Night)
	{
		if (bPcWatching || PcStandUntil < 0) return;
		if (!S47PhotoGaze::On() || FPlatformTime::Seconds() > PcStandUntil) { PcStandUntil = -1; return; }
		PcStands(M, Night);
	}
	// One delivery (bFollow: the follow-up, with the coyotes from that way). True: it started (and is watched).
	bool PcDeliver(US47Main* M, int32 Night, double Clock, bool bFollow, const FString& Why)
	{
		using namespace S47PeakComes;
		FS47FreeformSession* F = M->Freeform.Get();
		if (!F || !F->Director || !M->Player || !M->Web) { PcSayOnce(Night, TEXT("not now: no director or player")); return false; }
		const int32 Seed = S47NightTally::Seed(F->Seed());
		const FString Area = M->Web->Area();
		const FVector2D Scene(M->Player->Pos.X, M->Player->Pos.Z);
		const bool bAtSaro = Area == TEXT("saro") && Scene.Size() < S47NightShape::SaroM;
		const bool bIndoors = FS47FieldRadio::InSaroBuilding(M);
		// (review 5) the follow-up is the first act's, wherever the player is now
		const EAct Act = bFollow && PcLive.Act != EAct::None ? PcLive.Act : ActFor(bAtSaro, bIndoors, Seed, Night);
		const FString Id = ActId(Act);
		const double H = S47NightShape::HourOf(Clock);
		// The loud book as for any light act (the budget, the count, another act in progress, the shape; near contact never: these are lights
		// far off or over SARO). The follow-up is the same act's (the book has it already, it is not paid twice).
		if (!S47LoudSlots::May(S47LoudSlots::ESys::Light, Night, H, false, Id)) { PcSayOnce(Night, FString::Printf(TEXT("%s refused by the loud book (see its line)"), *Id)); return false; }
		const FS47Cam Cam = FS47Cam::Of(M->Player.Get(), 5000);
		FString Place, Title, Fail;
		FVector Ground = FVector::ZeroVector, Mid = FVector::ZeroVector;
		double Dist = 0, Off = 0;
		bool bGood = false;
		if (Act == EAct::Lights)
		{
			FVector2D Fwd(Cam.Forward.X, Cam.Forward.Z);
			if (Fwd.IsNearlyZero()) Fwd = FVector2D(-FMath::Sin(M->Player->Yaw), -FMath::Cos(M->Player->Yaw));
			Fwd.Normalize();
			const double Lift = LiftFor(Seed, Night);
			const FVector2D Eye2(Cam.Pos.X, Cam.Pos.Z);
			// The seed's point, or (a mesa or a wall in the way) up to three more of its draws; (review 4) none clear: not now, tried again
			bool bHave = false;
			for (uint32 Salt = bFollow ? 8u : 0u; Salt < (bFollow ? 12u : 4u); ++Salt)
			{
				double D = 0, O = 0;
				const FVector2D P = PlaceInView(Eye2, Fwd, Seed, Night, Salt, &D, &O);
				double Rx = 0, Rz = 0;
				FVector G;
				if (!S47OpenLand::RoadOf(Area, P.X, P.Y, Rx, Rz) || !PcGround(M, Area, Rx, Rz, G)) continue;
				const FS47EventPlace* Near = F->EventPlaces ? F->EventPlaces->NearestTo(FVector2D(Rx, Rz), 20000.) : nullptr;
				if (!Near) continue;
				if (!PcClear(M, Cam.Pos, G + FVector(0, Lift, 0))) continue;
				bHave = true; Ground = G; Dist = D; Off = O; Place = Near->Id; Title = Near->Title;
				Mid = G + FVector(0, Lift, 0);
				break;
			}
			if (!bHave) { PcSayOnce(Night, FString::Printf(TEXT("not now: no clear ground ahead in %s to hang the lights over (a mesa, a wall)"), *Area)); return false; }
			bGood = F->Director->PeakStart(Id, &Ground, Lift, Place, Fail);
		}
		else
		{
			bGood = F->Director->PeakStart(Id, nullptr, 0, FString(), Fail);
			if (bGood) { Mid = F->Director->EventAnchor(); Dist = FVector::Dist(Cam.Pos, Mid); Title = TEXT("SARO"); Place = TEXT("saro"); }
		}
		if (!bGood) { PcSayOnce(Night, FString::Printf(TEXT("%s not started: %s"), *Id, *Fail)); return false; }
		PcLastAct = Act;
		S47LoudSlots::Took(S47LoudSlots::ESys::Light, Night, false, Id); // (the director's S47LightAct::Note says it too: the same claim)
		if (bFollow && M->Audio && M->Audio->Night) M->Audio->Night->CoyotesFrom(Cam.Pos, Ground.IsZero() ? Mid : Ground + FVector(0, 1, 0));
		const FString Where = FString::Printf(TEXT("%s toward %s"), *Area, *Title);
		UE_LOG(LogTemp, Display, TEXT("S47: peak comes %s%s at %s %.0f m (night %d %s, %.1f degrees off the view, %s)"), *Id, bFollow ? TEXT(" (follow-up, with the coyotes)") : TEXT(""), *Where, Dist, Night, *PcClock(Clock), Off, *Why);
		// the gaze: up to GazeS real seconds
		S47Gaze::Close(PcKey);
		PcKey = FString::Printf(TEXT("peak:%d%s"), Night, bFollow ? TEXT(":follow") : TEXT(""));
		PcAct = Id; PcPlace = Where; PcPoints = PcPointsOf(Mid); PcWatched = 0; PcDist = Dist; bPcWatching = true; bPcFollowWatch = bFollow;
		S47Gaze::Watch(PcKey, TEXT("peak"), Where, Night);
		bPcGlanceTried = false;
		return true;
	}
	// GLANCE-PEAK-20261205 (s47.gaze.GlancePeak): the week's forced glance to the lights under the gaze (see the header)
	void PcGlance(US47Main* M, int32 Night, S47Gaze::EVerdict V)
	{
		using namespace S47PeakComes;
		if (!GlancePeakOn() || bPcGlanceTried || PcLive.bGlanced || PcPoints.IsEmpty() || !M || !M->Player || Night < 1 || Night > GlanceLastNight) return;
		const FS47FreeformSession* F = M->Freeform.Get();
		FGlanceIn In;
		In.bWatching = bPcWatching;
		In.bActUp = F && F->Director && F->Director->PeakActUp();
		In.bSeen = V == S47Gaze::EVerdict::Seen;
		In.bDone = PcLive.bGlanced; In.bTried = bPcGlanceTried;
		// a chase (the door loop's, the farm's field chase, a taking, the carried set's hunting) or hidden (SARO's places, the farm's hides
		// as the strain's hidden share): as N-04's fair-darkness rule reads them
		In.bChase = (F && ((F->DoorLoop.IsValid() && F->DoorLoop->Chasing()) || (F->Taken.IsValid() && F->Taken->Busy()) || (F->FarmSite.IsValid() && F->FarmSite->FieldChase().Alert())))
			|| (M->FieldRadio.IsValid() && M->FieldRadio->PresenceHunting());
		In.bHidden = (F && F->Hide.IsValid() && F->Hide->Hidden()) || (M->Stress.IsValid() && M->Stress->Hidden() >= .5);
		In.Night = Night;
		const FVector Mid = PcPoints[0];
		In.OffDeg = S47Gaze::OffDeg(M->Player->EyeUE(), M->Player->ForwardUE(), S47Three::ToUE(Mid));
		In.Watched = PcWatched;
		const TCHAR* Why = TEXT("");
		if (!GlanceMay(In, Why)) return;
		bPcGlanceTried = true;
		// ForcedGlance's Decide (the camera rules, the week, tonight's draw: nights 1-2 exempt from the draw) logs its own refusal. The cue
		// and the night's mark come only when the glance really starts (OnGiven: the camera moment began, the week's book used); a promise
		// Step drops (a menu, the view come round, late) plays nothing and leaves the night free for the follow-up's watch.
		const bool bNoDraw = Night <= GlanceNoDrawLastNight;
		const FString Act = PcAct, Place = PcPlace;
		const double OffNow = In.OffDeg, WatchedNow = PcWatched;
		const bool bOffered = S47ForcedGlance::Offer(M, TEXT("peak"), Mid, GlanceStandS(PcWatched), false, bNoDraw, [Mid, Night, Act, Place, OffNow, WatchedNow](US47Main* Mg)
		{
			if (!Mg || !Mg->Player || PcLive.Night != Night) return;
			PcLive.bGlanced = true;
			const FVector Feet = Mg->Player->Pos;
			FVector2D Dir(Mid.X - Feet.X, Mid.Z - Feet.Z);
			Dir = Dir.IsNearlyZero() ? FVector2D(0, -1) : Dir.GetSafeNormal();
			const FVector CueAt(Feet.X + Dir.X * GlanceCueM, Feet.Y + 1., Feet.Z + Dir.Y * GlanceCueM);
			// the cue (existing sounds): at SARO the rack's relay through a wall; out on the land a distant metal knock from that way (the
			// "metalTap" the director's lights leave their marks with: a windmill's or a fence's iron), dulled by distance
			const bool bAtSaro = Mg->Web && Mg->Web->Area() == TEXT("saro") && FVector2D(Feet.X, Feet.Z).Size() < S47NightShape::SaroM;
			if (Mg->Audio)
			{
				if (bAtSaro) Mg->Audio->RelayClack(CueAt, true);
				else Mg->Audio->Sfx(TEXT("metalTap"), FS47Sound{ .Gain = .5f, .Rate = .75f, .At = CueAt, .Lp = 1500.f });
			}
			UE_LOG(LogTemp, Display, TEXT("S47: peak comes: glance given toward %s %s on night %d, %.0f deg off, %.1f s into the watch (%s from that way; s47.gaze.GlancePeak)"), *Act, *Place, Night, OffNow, WatchedNow, bAtSaro ? TEXT("SARO's relay") : TEXT("a far metal knock"));
		});
		if (bOffered) UE_LOG(LogTemp, Display, TEXT("S47: peak comes: glance offered toward %s on night %d, %.0f deg off%s"), *PcAct, Night, In.OffDeg, bNoDraw ? TEXT(" (no draw: nights 1-2)") : TEXT(""));
	}
	void PcWatch(US47Main* M, int32 Night, double Clock)
	{
		using namespace S47PeakComes;
		if (!bPcWatching) return;
		const double Dt = FMath::Clamp(FApp::GetDeltaTime(), 0., .25);
		S47Gaze::FWatcher* W = S47Gaze::Find(PcKey);
		if (!W || !M->Player) { bPcWatching = false; return; }
		const FS47Cam Cam = FS47Cam::Of(M->Player.Get(), 5000);
		// GAZE-FAR-20261204 (s47.gaze.FarLights): the lights judged by their size on the screen (their middle, about 30 m either way with the
		// sway: FarmAt's 22 m and 8), seen within 25 degrees; 0: the three points within 15 as before
		const auto PcSees = [M](const FVector& From, const FVector& To) { return PcClear(M, From, To); };
		const S47Gaze::FSight Sg = PcPoints.IsEmpty() ? S47Gaze::Sees(Cam.Pos, Cam.Forward, PcPoints, S47Gaze::GlanceDeg, MaxM + 400., PcSees)
			: S47Gaze::SeesLight(Cam.Pos, Cam.Forward, PcPoints[0], 30., PcPoints, MaxM + 400., 1., PcSees);
		W->Tick(Dt, Sg);
		PcGlance(M, Night, W->Verdict()); // GLANCE-PEAK-20261205
		// PHOTO-GAZE-PEAK-20261204 (NattForNatt PLAN item 7, s47.photo.GazeProof): while watched, the Peak's act stands for the camera too
		// (its three points, the watcher's key as its id): a legible frame with it in the lens's frame and a clear line makes the verdict
		// seen (S47Gaze::PhotoSeen, "S47: gaze peak:N photo seen") and the print SEEN. Indoors at SARO an outdoor act is never shown.
		if (S47PhotoGaze::On()) PcStands(M, Night);
		PcWatched += Dt;
		if (PcWatched < GazeS && W->Verdict() != S47Gaze::EVerdict::Seen) return;
		const S47Gaze::EVerdict V = W->Verdict();
		const double Secs = W->Secs;
		S47Gaze::Close(PcKey);
		bPcWatching = false;
		PcStandUntil = FPlatformTime::Seconds() + PcStandAfterS;
		UE_LOG(LogTemp, Display, TEXT("S47: peak comes %s %s after %.1f s watched (%.1f s within %.0f degrees, %.0f m)"), *PcAct, S47Gaze::VerdictName(V), PcWatched, Secs, Sg.SeenWithin > 0 ? Sg.SeenWithin : S47Gaze::SeenDeg, PcDist); // (GAZE-FAR-20261204: the cone the seconds were counted in, 25 for a far light)
		if (V == S47Gaze::EVerdict::Missed && !bPcFollowWatch && !PcLive.bFollowed)
		{
			PcLive.bMissed = true;
			PcLive.FollowAt = Clock + FollowDelay(S47NightTally::Seed(M->Freeform ? M->Freeform->Seed() : 0), Night);
			UE_LOG(LogTemp, Display, TEXT("S47: peak comes: missed; one follow-up at %s (sound and light)"), *PcClock(PcLive.FollowAt));
		}
		// NIGHT1-VISIBLE-20261204 s47.night.SecondSign: seen or glimpsed, the same act once more as the night's echo (23:00 to 02:00)
		else if (V != S47Gaze::EVerdict::Missed && !bPcFollowWatch && !PcLive.bFollowed && SecondSignOn())
		{
			const double From = PcLive.DeliveredAt >= 0 ? PcLive.DeliveredAt : Clock;
			const double Hd = S47NightShape::HourOf(From), Base = From - Hd * 3600.;
			const double Eh = EchoHour(S47NightTally::Seed(M->Freeform ? M->Freeform->Seed() : 0), Night, Hd);
			if (Eh > 0)
			{
				PcLive.bEcho = true; PcLive.FollowAt = Base + Eh * 3600.; PcLive.EchoBy = Base + EchoUntil * 3600.;
				UE_LOG(LogTemp, Display, TEXT("S47: peak comes: %s; its echo at %s if the player is still out (s47.night.SecondSign)"), S47Gaze::VerdictName(V), *PcClock(PcLive.FollowAt));
			}
			else UE_LOG(LogTemp, Display, TEXT("S47: peak comes: %s; no echo tonight (it came too late for one before 02:00)"), S47Gaze::VerdictName(V));
		}
	}
}

bool S47PeakComes::On()
{
	using namespace S47PeakComesLocal;
	return (PcForce >= 0 ? PcForce != 0 : PcCvOn.GetValueOnGameThread() != 0) && S47NightShape::On();
}
bool S47PeakComes::GlancePeakOn() { return S47PeakComesLocal::PcCvGlancePeak.GetValueOnAnyThread() != 0 && S47ForcedGlance::On(); }
double S47PeakComes::GlanceStandS(double Watched) { return GazeS - (FMath::IsFinite(Watched) ? FMath::Max(0., Watched) : GazeS); }
bool S47PeakComes::GlanceMay(const FGlanceIn& In, const TCHAR*& Why)
{
	Why = TEXT("");
	if (!In.bOn) { Why = TEXT("s47.gaze.GlancePeak is 0"); return false; }
	if (In.Night < 1 || In.Night > GlanceLastNight) { Why = TEXT("only nights 1 to 4"); return false; }
	if (In.bDone) { Why = TEXT("given tonight already"); return false; }
	if (In.bTried) { Why = TEXT("asked in this watch already"); return false; }
	if (!In.bWatching || !In.bActUp) { Why = TEXT("no lights up under the gaze"); return false; }
	if (In.bSeen) { Why = TEXT("seen already"); return false; }
	if (In.bChase) { Why = TEXT("a chase"); return false; }
	if (In.bHidden) { Why = TEXT("hidden"); return false; }
	if (!FMath::IsFinite(In.Watched) || In.Watched < GlanceLeadS) { Why = TEXT("the lights only just up"); return false; }
	if (!(GlanceStandS(In.Watched) >= S47ForcedGlance::MinStandS)) { Why = TEXT("the watch nearly over"); return false; }
	if (!FMath::IsFinite(In.OffDeg) || In.OffDeg < 0 || In.OffDeg <= S47ForcedGlance::InViewDeg) { Why = TEXT("in view (or no line)"); return false; }
	return true;
}
void S47PeakComes::SetForTest(int32 InOn) { S47PeakComesLocal::PcForce = InOn < 0 ? -1 : (InOn != 0 ? 1 : 0); }
bool S47PeakComes::SecondSignOn() { return S47PeakComesLocal::PcCvSecondSign.GetValueOnAnyThread() != 0; }
double S47PeakComes::EchoHour(int32 Seed, int32 Night, double DeliveredHour)
{
	if (!FMath::IsFinite(DeliveredHour)) return -1;
	const double H = FMath::Max(EchoFrom, DeliveredHour + EchoGapS / 3600.) + EchoSpreadH * double(S47NightTally::DrawWith(Seed, Night, 0x50434543u));
	return H <= EchoUntil - .25 ? H : -1;
}
const TCHAR* S47PeakComes::ActId(EAct A)
{
	switch (A)
	{
	case EAct::Lights: return TEXT("town_lights");
	case EAct::SaroLights: return TEXT("response_lights");
	default: return TEXT("none");
	}
}

// ---------------------------------------------------------------- pure

S47PeakComes::EStep S47PeakComes::Next(bool bOn, const FState& S, S47NightShape::EPhase Phase, double PeakSince, double Clock, bool bPeakSpent, bool bLoudOn)
{
	using S47NightShape::EPhase;
	if (!bOn || !FMath::IsFinite(Clock) || bLoudOn) return EStep::Wait;
	if (!S.bDelivered)
	{
		if (Phase != EPhase::Peak || bPeakSpent || PeakSince < 0 || Clock - PeakSince < WaitS) return EStep::Wait;
		if (S.NextTry >= 0 && Clock < S.NextTry) return EStep::Wait;
		return EStep::Deliver;
	}
	// one follow-up after a missed one, while the night is still the Peak's or on the way home; NIGHT1-VISIBLE-20261204: or the echo of a
	// seen one, until its last start (EchoBy)
	if ((S.bMissed || (S.bEcho && (S.EchoBy < 0 || Clock <= S.EchoBy))) && !S.bFollowed && S.FollowAt >= 0 && Clock >= S.FollowAt && (Phase == EPhase::Peak || Phase == EPhase::Home))
	{
		if (S.NextTry >= 0 && Clock < S.NextTry) return EStep::Wait;
		return EStep::FollowUp;
	}
	return EStep::Wait;
}
double S47PeakComes::FollowDelay(int32 Seed, int32 Night)
{
	return FollowMinS + (FollowMaxS - FollowMinS) * double(S47NightTally::DrawWith(Seed, Night, 0x50434631u));
}
FVector2D S47PeakComes::PlaceInView(const FVector2D& Eye, const FVector2D& Fwd, int32 Seed, int32 Night, uint32 Salt, double* OutDist, double* OutOffDeg)
{
	const double D = FMath::Clamp(NearM + (FarM - NearM) * double(S47NightTally::DrawWith(Seed, Night, 0x50434430u + Salt * 2u)), MinM, MaxM);
	const double O = (2. * double(S47NightTally::DrawWith(Seed, Night, 0x50434431u + Salt * 2u)) - 1.) * ConeDeg;
	FVector2D Dir = Fwd.IsNearlyZero() ? FVector2D(0, -1) : Fwd.GetSafeNormal();
	const double R = FMath::DegreesToRadians(O), C = FMath::Cos(R), Sn = FMath::Sin(R);
	Dir = FVector2D(Dir.X * C - Dir.Y * Sn, Dir.X * Sn + Dir.Y * C);
	if (OutDist) *OutDist = D;
	if (OutOffDeg) *OutOffDeg = O;
	return Eye + Dir * D;
}
double S47PeakComes::LiftFor(int32 Seed, int32 Night) { return 18. + 14. * double(S47NightTally::DrawWith(Seed, Night, 0x5043484cu)); }
S47PeakComes::EAct S47PeakComes::ActFor(bool bAtSaro, bool bIndoors, int32 Seed, int32 Night)
{
	// in SARO's building the lights over the land would be behind a wall: SARO's own over the station; in its yard the seed's
	if (bAtSaro && bIndoors) return EAct::SaroLights;
	if (bAtSaro && S47NightTally::DrawWith(Seed, Night, 0x50435341u) < .5f) return EAct::SaroLights;
	return EAct::Lights;
}

// ---------------------------------------------------------------- the game

void S47PeakComes::Frame(US47Main* M)
{
	using namespace S47PeakComesLocal;
	if (!On() || !M || !M->IsFreeform() || !M->Freeform.IsValid() || !M->Player) return;
	FS47FreeformSession* F = M->Freeform.Get();
	// (review 3) only with the night's rules live: a developer night has no Hive, no book and no budget to answer to
	if (!F->Active() || F->InTutorial() || !F->RulesLive()) return;
	const double Clock = F->Clock();
	if (!FMath::IsFinite(Clock)) return;
	const S47NightShape::FShape& Sh = S47NightShape::Live();
	const int32 Night = Sh.Night;
	if (Night <= 0) return;
	if (PcLive.Night != Night) { if (bPcWatching) S47Gaze::Close(PcKey); if (GlancePeakOn()) S47ForcedGlance::Cancel(TEXT("peak")); bPcGlanceTried = false; bPcWatching = false; PcStandUntil = -1; PcLive = FState(); PcLive.Night = Night; }
	PcWatch(M, Night, Clock);
	PcStandAfter(M, Night);
	const bool bLoud = S47NightTally::Active() > 0 || (F->Happenings && !F->Happenings->Ground().IsEmpty()) || (F->Director && F->Director->PeakActUp());
	const double Since = Sh.Phase == S47NightShape::EPhase::Peak ? Sh.Since : -1.;
	const EStep St = Next(true, PcLive, Sh.Phase, Since, Clock, Sh.bPeakSpent, bLoud || bPcWatching);
	if (St == EStep::Wait) return;
	const bool bFollow = St == EStep::FollowUp;
	const FString Why = bFollow ? FString(PcLive.bEcho && !PcLive.bMissed ? TEXT("the night's echo of the first (s47.night.SecondSign)") : TEXT("the first was missed")) : FString::Printf(TEXT("the Peak since %s (%s), nothing granted for %.0f min"), *PcClock(Sh.Since), *Sh.Why, (Clock - Sh.Since) / 60.);
	if (PcDeliver(M, Night, Clock, bFollow, Why))
	{
		if (bFollow) PcLive.bFollowed = true;
		else { PcLive.bDelivered = true; PcLive.DeliveredAt = Clock; PcLive.Act = PcLastAct; }
		PcLive.NextTry = -1;
	}
	else PcLive.NextTry = Clock + RetryS;
}
FString S47PeakComes::Line()
{
	using namespace S47PeakComesLocal;
	if (!On()) return TEXT("peak comes off (s47.night.PeakComes 0)");
	if (PcLive.Night <= 0) return TEXT("peak comes: no night yet");
	if (!PcLive.bDelivered) return FString::Printf(TEXT("peak comes: night %d, nothing brought yet"), PcLive.Night);
	// GLANCE-PEAK-20261205: the week's glance to the lights, nights 1 to 4
	const FString Glance = !GlancePeakOn() || PcLive.Night > GlanceLastNight ? FString() : FString(PcLive.bGlanced ? TEXT(", the glance offered to it") : TEXT(", no glance to it yet"));
	return FString::Printf(TEXT("peak comes: night %d, brought at %s%s%s%s"), PcLive.Night, *PcClock(PcLive.DeliveredAt), PcLive.bMissed ? TEXT(", missed") : TEXT(""), PcLive.bFollowed ? TEXT(", followed up") : TEXT(""), *Glance);
}
void S47PeakComes::Reset()
{
	using namespace S47PeakComesLocal;
	if (bPcWatching) S47Gaze::ClosePrefix(TEXT("peak:"), true);
	S47ForcedGlance::Cancel(TEXT("peak")); // GLANCE-PEAK-20261205 (a promise to lights no longer there)
	bPcGlanceTried = false;
	PcLive = FState(); bPcWatching = false; PcStandUntil = -1; PcKey.Empty(); PcPoints.Reset(); PcWatched = 0; bPcFollowWatch = false; PcSaid.Reset(); PcSaidNight = 0;
}

// ---------------------------------------------------------------- the self-test (pure; the live state untouched)

bool S47PeakComes::SelfTest(TArray<FString>& Lines)
{
	using S47NightShape::EPhase;
	using S47NightShape::FShape;
	using S47NightShape::FIn;
	bool bOk = true;
	const auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s peak comes: %s"), b ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= b; };
	const auto Clk = [](int32 N, double Hour) { return double(N - 1) * 86400. + Hour * 3600.; };
	// 1. a clock Peak with the player out and nothing granted: one act within the window (20 min on, one minute's step), a missed one
	// followed up once 10 to 15 minutes later; nothing more that night. The switch 0: nothing.
	for (int32 Pass = 0; Pass < 2; ++Pass)
	{
		const bool bOnNow = Pass == 0;
		FShape S; FState St; St.Night = 1;
		int32 Delivered = 0, Follows = 0; double At = -1, FollowedAt = -1; bool bPeakAt22 = false, bWas2159 = true;
		const int32 Seed = 4711;
		for (int32 Mn = 18 * 60; Mn <= 28 * 60; ++Mn)
		{
			const double Hour = Mn / 60.;
			// (review 10) the player stands out on the road all evening, never drawn, never arriving: Journey from dusk, the clock's Peak at 22:00
			FIn In; In.Clock = Clk(1, Hour); In.bPlayer = true; In.bAtSaro = false; In.Area = TEXT("road"); In.Pos = FVector2D(0, 900);
			In.Cap = 1; In.Used = Delivered > 0 ? 1 : 0;
			S.Step(In);
			if (Mn == 22 * 60) bPeakAt22 = S.Phase == EPhase::Peak && FMath::IsNearlyEqual(S.Since, Clk(1, 22.), 1e-6) && S.Why.Contains(TEXT("22:00")) && !S.bArrived && !S.bDrawn;
			if (Mn == 22 * 60 - 1) bWas2159 = S.Phase == EPhase::Journey;
			const EStep Step = Next(bOnNow, St, S.Phase, S.Phase == EPhase::Peak ? S.Since : -1., In.Clock, S.bPeakSpent, false);
			if (Step == EStep::Deliver)
			{
				++Delivered; At = In.Clock; St.bDelivered = true; St.DeliveredAt = In.Clock;
				S.NoteTook(S47LoudSlots::ESys::Light, TEXT("town_lights"), false, In); // (the book's Took: the Peak's act came)
				St.bMissed = true; St.FollowAt = In.Clock + FollowDelay(Seed, 1); // (the gaze: missed)
			}
			else if (Step == EStep::FollowUp) { ++Follows; FollowedAt = In.Clock; St.bFollowed = true; }
		}
		const double PeakAt = Clk(1, 22.);
		if (bOnNow)
		{
			Check(bPeakAt22 && bWas2159, TEXT("the test's night: still the Journey at 21:59, the clock's Peak exactly at 22:00 out (no arrival, not drawn)"));
			Check(Delivered == 1 && At >= PeakAt + WaitS - 1. && At <= PeakAt + WaitS + 61., FString::Printf(TEXT("a clock Peak at 22:00 with the player out and nothing granted brings one act at 22:20 (%d at %s)"), Delivered, *S47PeakComesLocal::PcClock(At)));
			Check(Follows == 1 && FollowedAt - At >= FollowMinS - 1. && FollowedAt - At <= FollowMaxS + 61., FString::Printf(TEXT("missed, one follow-up 10 to 15 minutes later and never a second (%d, %.1f min after)"), Follows, (FollowedAt - At) / 60.));
		}
		else Check(Delivered == 0 && Follows == 0, TEXT("s47.night.PeakComes 0: nothing is brought, the Peak only opens the gate"));
	}
	// 2. no act when one came, while one is in progress, before 20 minutes, outside the Peak
	{
		FState St; St.Night = 3;
		const double P = Clk(3, 22.);
		const bool bSpent = Next(true, St, EPhase::Peak, P, P + WaitS + 5, true, false) == EStep::Wait;
		const bool bBusy = Next(true, St, EPhase::Peak, P, P + WaitS + 5, false, true) == EStep::Wait;
		const bool bEarly = Next(true, St, EPhase::Peak, P, P + WaitS - 60, false, false) == EStep::Wait;
		const bool bSigns = Next(true, St, EPhase::Journey, -1, P + WaitS + 5, false, false) == EStep::Wait && Next(true, St, EPhase::Home, P, P + WaitS + 5, false, false) == EStep::Wait;
		FState Retry = St; Retry.NextTry = P + WaitS + 60;
		const bool bRetry = Next(true, Retry, EPhase::Peak, P, P + WaitS + 5, false, false) == EStep::Wait && Next(true, Retry, EPhase::Peak, P, P + WaitS + 60, false, false) == EStep::Deliver;
		Check(bSpent && bBusy && bEarly && bSigns && bRetry, TEXT("nothing when the Peak's act came, while a loud act is on, before 20 minutes, outside the Peak; a start that could not be made is tried again a minute on"));
	}
	// 3. visible: placed within the band and the cone, ahead, for any seed and night
	{
		bool bBand = true, bCone = true, bAhead = true;
		for (int32 Sd = 1; Sd <= 40; ++Sd) for (int32 N = 1; N <= 30; N += 3) for (uint32 Salt = 0; Salt < 4; ++Salt)
		{
			const FVector2D Eye(100. * Sd, -50. * N), Fwd = FVector2D(FMath::Cos(Sd * .7), FMath::Sin(Sd * .7));
			double D = 0, O = 0;
			const FVector2D P = PlaceInView(Eye, Fwd, Sd * 7919, N, Salt, &D, &O);
			const FVector2D To = P - Eye;
			const double Real = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector2D::DotProduct(To.GetSafeNormal(), Fwd.GetSafeNormal()), -1., 1.)));
			bBand &= To.Size() >= MinM && To.Size() <= MaxM && FMath::IsNearlyEqual(To.Size(), D, 1e-3);
			bCone &= Real <= ConeDeg + 1e-3 && Real <= S47Gaze::SeenDeg && FMath::IsNearlyEqual(Real, FMath::Abs(O), 1e-3);
			bAhead &= FVector2D::DotProduct(To, Fwd) > 0;
		}
		bool bLift = true;
		for (int32 N = 1; N <= 30; ++N) { const double L = LiftFor(N * 31, N); bLift &= L >= 18. && L <= 32.; }
		Check(bBand && bCone && bAhead && bLift, TEXT("the act is placed 150 to 600 m ahead (200 to 450 drawn), within 8 degrees of the view's middle (the gaze's 15), 18 to 32 m up"));
	}
	// 4. the budget and the near-contact rule: these are light acts far off (1) or over SARO (2), from night 1, never near; the book refuses
	// them when the night's count is spent; SARO's building has SARO's own; follow-up 10 to 15 minutes
	{
		const S47NightBudget::FCost Far = S47NightBudget::CostOf(S47LoudSlots::ESys::Light, ActId(EAct::Lights));
		const S47NightBudget::FCost Over = S47NightBudget::CostOf(S47LoudSlots::ESys::Light, ActId(EAct::SaroLights));
		const bool bCost = Far.Points == 1 && Over.Points == 2 && !S47NightBudget::Near(Far) && !S47NightBudget::Near(Over) && Far.Earliest <= 1 && Over.Earliest <= 1
			&& !S47NightBudget::TooEarly(Far, 1, 20.5) && !S47NightBudget::TooEarly(Over, 1, 20.5) && MinM >= 150.;
		// (review 10) both books set explicitly: the slots (bPoints off) and the points (night 1's budget, bPoints on)
		bool bBook = true;
		for (int32 Points = 0; Points < 2; ++Points)
		{
			S47LoudSlots::FNight Fresh; Fresh.Begin(1, S47LoudSlots::Slots(1), nullptr, false);
			S47LoudSlots::FNight Spent; Spent.Begin(1, S47LoudSlots::Slots(1), nullptr, false);
			if (Points) { Fresh.UseBudget(S47NightBudget::BudgetFor(1, false)); Spent.UseBudget(S47NightBudget::BudgetFor(1, false)); }
			else { Fresh.bPoints = false; Spent.bPoints = false; }
			for (int32 I = 0; I < 4; ++I) Spent.Took(S47LoudSlots::ESys::Trope, FString::Printf(TEXT("x%d"), I), false);
			bBook &= Fresh.bPoints == (Points != 0) && Fresh.May(S47LoudSlots::ESys::Light, ActId(EAct::Lights), 22.4, false) && !Spent.May(S47LoudSlots::ESys::Light, ActId(EAct::Lights), 22.4, false);
		}
		const bool bWhich = ActFor(true, true, 5, 1) == EAct::SaroLights && ActFor(false, false, 5, 1) == EAct::Lights && ActFor(false, true, 5, 1) == EAct::Lights;
		bool bDelay = true;
		for (int32 N = 1; N <= 30; ++N) { const double D = FollowDelay(N * 13, N); bDelay &= D >= FollowMinS && D <= FollowMaxS; }
		Check(bCost && bBook && bWhich && bDelay, TEXT("a distant light 1 point (over SARO 2) from night 1, never near contact and never nearer than 150 m; a night whose count or points are spent refuses it (slots and points books); in SARO's building SARO's own; the follow-up 10 to 15 minutes on"));
	}
	// 5. NIGHT1-VISIBLE-20261204 s47.night.SecondSign: a seen act's echo between 23:00 and 02:00, an hour after it at the soonest, once, only
	// on the Peak or the way home (not in the Afterglow), never after its last start; a late act has none
	{
		bool bWindow = true;
		for (int32 N = 1; N <= 30; ++N) for (const double Hd : { 20.5, 21.7, 23.4, 24.6 })
		{
			const double Eh = EchoHour(N * 977, N, Hd);
			bWindow &= Eh < 0 ? Hd + EchoGapS / 3600. > EchoUntil - .25 - EchoSpreadH - 1e-9 : (Eh >= EchoFrom && Eh >= Hd + EchoGapS / 3600. && Eh <= EchoUntil - .25);
		}
		const bool bLate = EchoHour(5, 1, 25.6) < 0 && EchoHour(5, 1, 20.7) >= EchoFrom;
		FState St; St.Night = 1; St.bDelivered = true; St.DeliveredAt = Clk(1, 20.7);
		const double Eh = EchoHour(5, 1, 20.7);
		St.bEcho = true; St.FollowAt = Clk(1, Eh); St.EchoBy = Clk(1, EchoUntil);
		const bool bBefore = Next(true, St, EPhase::Home, -1, Clk(1, Eh) - 60, true, false) == EStep::Wait;
		const bool bHome = Next(true, St, EPhase::Home, -1, Clk(1, Eh) + 1, true, false) == EStep::FollowUp;
		const bool bAfter = Next(true, St, EPhase::Afterglow, -1, Clk(1, Eh) + 1, true, false) == EStep::Wait;
		const bool bBusy = Next(true, St, EPhase::Home, -1, Clk(1, Eh) + 1, true, true) == EStep::Wait;
		const bool bPast = Next(true, St, EPhase::Home, -1, Clk(1, EchoUntil) + 60, true, false) == EStep::Wait;
		FState Done = St; Done.bFollowed = true;
		const bool bOnce = Next(true, Done, EPhase::Home, -1, Clk(1, Eh) + 1, true, false) == EStep::Wait;
		FState Old = St; Old.bEcho = false;
		const bool bOff = Next(true, Old, EPhase::Home, -1, Clk(1, Eh) + 1, true, false) == EStep::Wait;
		Check(bWindow && bLate && bBefore && bHome && bAfter && bBusy && bPast && bOnce && bOff,
			FString::Printf(TEXT("a seen act's echo (s47.night.SecondSign): 23:00 to 02:00, an hour after it at the soonest (night 1, the act at 20:42: %.2f h), once, on the way home and not in the Afterglow, not over a loud act, not past 02:00; without it nothing"), Eh));
	}
	// PHOTO-GAZE-PEAK-20261204: the act's points as the camera gets them: 300 m ahead and 25 m up, a lens straight at them shows them
	// (in the frame, clear); turned 90 degrees away, not; blocked, not
	{
		const TArray<FVector> Three = S47PeakComesLocal::PcPointsOf(FVector(0, 25, -300));
		const TArray<FVector, TInlineAllocator<3>> Ue = S47PeakComesLocal::PcPointsUE(Three);
		const FVector Eye = S47Three::ToUE(FVector(0, 1.7, 0));
		const FRotator At = (Ue[0] - Eye).Rotation(), Away = At + FRotator(0, 90, 0);
		const double Asp = 1.5, VFov = 40, Range = (MaxM + 400.) * 100.;
		const auto Clear = [](const FVector&, const FVector&) { return true; };
		const auto Block = [](const FVector&, const FVector&) { return false; };
		const bool bShown = S47PhotoGaze::Proves(Eye, At, VFov, Asp, Ue, Range, Clear).bClear;
		const bool bAway = !S47PhotoGaze::Proves(Eye, Away, VFov, Asp, Ue, Range, Clear).bClear;
		const bool bBlocked = !S47PhotoGaze::Proves(Eye, At, VFov, Asp, Ue, Range, Block).bClear;
		Check(Ue.Num() == 3 && FMath::IsNearlyEqual(Ue[0].Y, -30000., 1.) && FMath::IsNearlyEqual(Ue[0].Z, 2500., 1.) && bShown && bAway && bBlocked,
			TEXT("a photo of the Peak's act (s47.photo.GazeProof): its points 300 m ahead in the frame and clear are shown; turned away or blocked, not"));
	}
	// GLANCE-PEAK-20261205 (s47.gaze.GlancePeak): the week's forced glance to the Peak's lights, in named parts
	{
		const TCHAR* Why = TEXT("");
		FGlanceIn G; G.Night = 1; G.OffDeg = 40; G.Watched = 5;
		// a: nights 1 to 4 only
		{
			bool bOk1 = GlanceMay(G, Why);
			FGlanceIn X = G;
			for (int32 N = 1; N <= GlanceLastNight; ++N) { X.Night = N; bOk1 &= GlanceMay(X, Why); }
			for (const int32 N : { 0, 5, 6, 12, 30 }) { X.Night = N; bOk1 &= !GlanceMay(X, Why); }
			Check(bOk1, TEXT("glance peak: offered on nights 1 to 4 (40 degrees off, 5 s into the watch), never on night 5 or later"));
		}
		// b: never in a chase, hidden, with the switch 0, nothing up, seen, or a second time tonight or this watch
		{
			bool bNone = true; FGlanceIn X;
			X = G; X.bChase = true; bNone &= !GlanceMay(X, Why);
			X = G; X.bHidden = true; bNone &= !GlanceMay(X, Why);
			X = G; X.bOn = false; bNone &= !GlanceMay(X, Why);
			X = G; X.bActUp = false; bNone &= !GlanceMay(X, Why);
			X = G; X.bWatching = false; bNone &= !GlanceMay(X, Why);
			X = G; X.bSeen = true; bNone &= !GlanceMay(X, Why);
			X = G; X.bDone = true; bNone &= !GlanceMay(X, Why);
			X = G; X.bTried = true; bNone &= !GlanceMay(X, Why);
			Check(bNone, TEXT("glance peak: never in a chase or hidden, with s47.gaze.GlancePeak 0, without lights up under the gaze, once seen, nor twice a night or a watch"));
		}
		// c: only out of view (over ForcedGlance's 15 degrees), with the lights up a moment and standing long enough for ForcedGlance
		{
			FGlanceIn X = G;
			X.OffDeg = S47ForcedGlance::InViewDeg; const bool bEdge = !GlanceMay(X, Why);
			X.OffDeg = -1; const bool bNoLine = !GlanceMay(X, Why);
			X.OffDeg = S47ForcedGlance::InViewDeg + 1; const bool bOut = GlanceMay(X, Why);
			X = G; X.Watched = GlanceLeadS - .1; const bool bSoon = !GlanceMay(X, Why);
			X.Watched = GazeS - S47ForcedGlance::MinStandS + .1; const bool bLate = !GlanceMay(X, Why);
			X.Watched = GazeS - S47ForcedGlance::MinStandS; const bool bLast = GlanceMay(X, Why);
			bool bStand = true;
			for (double W = GlanceLeadS; W <= GazeS; W += .25) { X.Watched = W; if (GlanceMay(X, Why)) bStand &= GlanceStandS(W) >= S47ForcedGlance::MinStandS; }
			Check(bEdge && bNoLine && bOut && bSoon && bLate && bLast && bStand, TEXT("glance peak: only more than 15 degrees off, 1.5 s into the watch at the soonest, with 3 s of the lights' watch left for ForcedGlance"));
		}
		// d: ForcedGlance still rules: never driving or with reduced motion, distant lights are not close contact (night 1 at 20:40 given),
		// and one a week: given on night 2, refused on nights 3 and 4, again in week 2
		{
			S47ForcedGlance::FIn F; F.Night = 1; F.HourOfDay = 20.7; F.OffDeg = 40; F.StandS = GlanceStandS(5); F.Tonight = .1; F.Seed = 77; F.bClose = false;
			S47ForcedGlance::FBook B;
			bool bOk1 = S47ForcedGlance::Decide(F, B, Why);
			S47ForcedGlance::FIn X = F; X.bDriving = true; bOk1 &= !S47ForcedGlance::Decide(X, B, Why);
			X = F; X.bHeadMotion = false; bOk1 &= !S47ForcedGlance::Decide(X, B, Why);
			X = F; X.bHeld = true; bOk1 &= !S47ForcedGlance::Decide(X, B, Why);
			X = F; X.bMenu = true; bOk1 &= !S47ForcedGlance::Decide(X, B, Why);
			X = F; X.Night = 2; bOk1 &= S47ForcedGlance::Decide(X, B, Why);
			S47ForcedGlance::Use(B, X.Seed, 2);
			for (const int32 N : { 2, 3, 4 }) { X.Night = N; bOk1 &= !S47ForcedGlance::Decide(X, B, Why); }
			X.Night = 8; bOk1 &= S47ForcedGlance::Decide(X, B, Why);
			Check(bOk1, TEXT("glance peak: ForcedGlance's rules hold (driving, reduced motion, a held camera, a menu: none; far lights at 20:40 on night 1 allowed) and one a week: given night 2, none on 3 and 4"));
		}
		// f: nights 1-2 are exempt from ForcedGlance's tonight draw for "peak" (bNoDraw): night 1 with a draw of 0.9 is given with it and
		// refused without it; the book still holds (used this week: refused even with bNoDraw)
		{
			S47ForcedGlance::FIn F; F.Night = 1; F.HourOfDay = 20.7; F.OffDeg = 40; F.StandS = GlanceStandS(5); F.Tonight = .9; F.Seed = 77;
			S47ForcedGlance::FBook B;
			const bool bWithout = !S47ForcedGlance::Decide(F, B, Why);
			F.bNoDraw = 1 <= GlanceNoDrawLastNight;
			const bool bWith = S47ForcedGlance::Decide(F, B, Why);
			S47ForcedGlance::Use(B, F.Seed, 1);
			const bool bBook = !S47ForcedGlance::Decide(F, B, Why);
			S47ForcedGlance::FIn X = F; X.bDriving = true; const bool bRules = !S47ForcedGlance::Decide(X, S47ForcedGlance::FBook(), Why);
			Check(bWithout && bWith && bBook && bRules && GlanceNoDrawLastNight == 2, TEXT("glance peak: night 1 with tonight's draw 0.9 is given with bNoDraw (nights 1-2) and refused without it; the week's book and driving still refuse it"));
		}
		// e: one a night: a whole watch of frames, the player looking 40 degrees off throughout, gives one ask; the follow-up's watch none
		{
			int32 Asks = 0; bool bDone = false;
			for (int32 Watch = 0; Watch < 2; ++Watch)
			{
				bool bTried = false;
				for (double W = 0; W <= GazeS; W += 1. / 60.)
				{
					FGlanceIn X = G; X.Watched = W; X.bTried = bTried; X.bDone = bDone;
					if (GlanceMay(X, Why)) { ++Asks; bTried = true; bDone = true; }
				}
			}
			Check(Asks == 1, FString::Printf(TEXT("glance peak: a night's two watches looking away all along ask once (%d)"), Asks));
		}
	}
	return bOk;
}
