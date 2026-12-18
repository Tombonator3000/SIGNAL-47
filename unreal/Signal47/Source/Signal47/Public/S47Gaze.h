#pragma once

#include "CoreMinimal.h"

class UWorld;
class UPrimitiveComponent;
class AS47Web;

// GAZE-20261203 (Docs/Design/World/NattForNatt/PLAN.md, item 1; ANKERPUNKTER.md 2.3 and 5). One shared answer to "does the player see
// this now?": within a cone of the view, within range, and a clear line from the eye to any of up to three points of the thing (a
// figure's feet, waist and head; a light's middle and its two ends), not only its middle. A watcher counts, while one thing stands, the
// seconds it was within SeenDeg of the view with a clear line, and notes whether it was ever within GlanceDeg; at its end the verdict:
//   seen      at least SeenSecs (1.0 s) within 15 degrees, clear
//   glimpsed  some time within 15 degrees but under SeenSecs, or any moment within 35 degrees, clear
//   missed    otherwise
// One log line per watched thing ("S47: gaze <id> <verdict> <secs>s dist <m>m"), a list per night (Readout: F10 "Farm lights (T)" > "Gaze tonight", S47FarmLightsDev.cpp),
// and one line in the Hive's journal file ({"t":"gaze",...}, S47Hive::Journal). Nothing is saved: a Continue starts the list again.
//
// Wired first to: the lights over the Alderete place (farm_lights, S47FreeformDirector.cpp, through the farm anchor farm:mesa_light,
// S47FarmAnchors.h), the place happenings' lit ones (FS47Happenings::StepPlace, S47NightPlaces.cpp: their own 35/22 degree rule is
// unchanged, the watcher only measures beside it) and the Pale One at the lamp's edge (farm:lamp_edge, S47FarmSite.cpp).
//
// Later migration (not rewritten here; each still answers "was it seen?" its own way): S47FarmScares.cpp LookingAt, S47ScriptPlayer.cpp
// (shot sight), S47PhotoOwn.cpp, S47LampLift.cpp (its field-of-view check), S47DreadArray.h, S47TownHumour.cpp, S47SaroMoved.cpp,
// S47SpineBeats.cpp DroneSees and AttendantSees, S47Cryptid LensSees, S47UfoClose's "seen"/"not seen", S47FirstDay's "never in the
// picture", FS47SeenLog (S47Seen.h) and the director's own bSeen (InView at 35 degrees).
//
// s47.gaze.Log (1): the watchers above write their line, the night's list and the journal. 0: nothing is watched, logged or written,
// and every caller is exactly as before. The pure functions (Sees, VerdictOf) are always there for whoever asks (the farm anchors use
// them under their own switch, s47.anchor.Farm).
namespace S47Gaze
{
	SIGNAL47_API bool LogOn(); // s47.gaze.Log
	inline constexpr double SeenDeg = 15., GlanceDeg = 35., SeenSecs = 1., MaxStep = .25;

	enum class EVerdict : uint8 { Missed, Glimpsed, Seen };
	SIGNAL47_API const TCHAR* VerdictName(EVerdict V);
	SIGNAL47_API EVerdict VerdictOf(double SecsWithinSeen, bool bAnyGlance);

	// Degrees between the view (Forward, need not be unit) and the line from Eye to At; -1 when either has no length.
	SIGNAL47_API double OffDeg(const FVector& Eye, const FVector& Forward, const FVector& At);

	// The best of the points: the clear one nearest the middle of the view within ConeDeg and Range. Clear(From, To) is asked only of the
	// points within the cone and the range (a trace, or a test's answer). Without a clear one: the smallest angle, bClear false.
	struct FSight
	{
		double OffDeg = -1; // degrees off the view of the point reported
		double Dist = -1;   // from the eye, in the caller's units
		bool bInCone = false, bClear = false;
		int32 Point = INDEX_NONE;
		double SeenWithin = -1; // GAZE-FAR-20261204: the cone FWatcher counts "seen" time within (-1: SeenDeg; SeesLight sets it for a far light)
	};
	using FClear = TFunctionRef<bool(const FVector& From, const FVector& To)>;
	SIGNAL47_API FSight Sees(const FVector& Eye, const FVector& Forward, TArrayView<const FVector> Points, double ConeDeg, double Range, FClear Clear);

	// GAZE-FAR-20261204 (night 4-5 Dec RANKING N-02; d255 and d256: the Peak's lights 313 to 434 m off on the critics' pictures, yet the log said
	// "glimpsed 0.0s"). A light far off is a small thing in the sky, seen beside the middle of the view, not only in it: from FarLightM on, it
	// is judged by its size on the screen (its middle's angle off the view less its angular radius, RadiusM at the distance), with a clear
	// line to its middle or any of Points, and its seen time counts within FarSeenDeg (FSight::SeenWithin) instead of SeenDeg. The glance
	// cone (GlanceDeg) and the one second are as before. Nearer than FarLightM, or s47.gaze.FarLights 0: exactly Sees(Eye, Forward, Points,
	// GlanceDeg, Range, Clear) as before (a figure near by keeps its feet, waist and head). UnitsPerM: the caller's units in a metre (1 for
	// the scene's metres, 100 for Unreal's centimetres); Dist is reported in the caller's units, from the middle.
	inline constexpr double FarLightM = 150., FarSeenDeg = 25.;
	SIGNAL47_API bool FarLightsOn(); // s47.gaze.FarLights
	// Pure: the angle a light at Mid takes on the view, less its angular radius (never below 0); -1 when there is no line.
	SIGNAL47_API double LightOffDeg(const FVector& Eye, const FVector& Forward, const FVector& Mid, double Radius);
	SIGNAL47_API FSight SeesLight(const FVector& Eye, const FVector& Forward, const FVector& Mid, double RadiusM, TArrayView<const FVector> Points, double Range, double UnitsPerM, FClear Clear);
	// The same with the switch given (the self test's).
	SIGNAL47_API FSight SeesLightWith(bool bFarOn, const FVector& Eye, const FVector& Forward, const FVector& Mid, double RadiusM, TArrayView<const FVector> Points, double Range, double UnitsPerM, FClear Clear);

	// GAZE-MORE-20261204 (N-02): three more of the night's systems are watched with the shared check and write one line each (their own
	// rules for what they do are unchanged; the watcher measures beside them, as for the place happenings): SARO's moved thing
	// (S47SaroMoved: "saro:moved", from its laying to its putting back), the seated one in the control-room window (S47NightOperator:
	// "saro:operator_window", while it is up) and each cryptid body out (S47Cryptid: "cryptid:<its hold>", while it stands; the
	// photograph's patch also asks ClearTo by LensSees). s47.gaze.More (1) and s47.gaze.Log (1); 0: none of the three watched, LensSees its
	// old single trace.
	SIGNAL47_API bool MoreOn(); // s47.gaze.More (and s47.gaze.Log)
	SIGNAL47_API bool MoreSwitchOn(); // s47.gaze.More alone
	// Sees in the scene's metres (three-space: Eye, Forward and Points), each point's line asked of ClearTo in Unreal's terms; Dist in metres.
	SIGNAL47_API FSight SeesScene(const AS47Web* Web, const FVector& EyeThree, const FVector& FwdThree, TArrayView<const FVector> PtsThree, double ConeDeg, double RangeM, double SlackUE, TArrayView<UPrimitiveComponent* const> Ignore = TArrayView<UPrimitiveComponent* const>());
	// ClearTo for a caller with a world but no web at hand (the photograph's patch): the same three passes, no area rule.
	SIGNAL47_API bool ClearInWorld(UWorld* World, const FVector& EyeUE, const FVector& AtUE, TArrayView<UPrimitiveComponent* const> Ignore, double SlackUE = 60.);
	// Unreal terms: a clear line on Visibility from EyeUE to AtUE, Ignore left out, by the rules the night's own sight already has
	// (FS47RoswellWorld::ClearSight and FS47Happenings::SeenLit/SightStop): additive and thin translucent stuff (glass, haze) looked
	// through, a part of an area not shown (AS47Web::OutOfArea) looked past, a hidden helper box the point lies inside looked past. A hit
	// within SlackUE (cm) of the point counts as clear (the thing itself, or the ground under its feet). At most 16 hits.
	SIGNAL47_API bool ClearTo(const AS47Web* Web, const FVector& EyeUE, const FVector& AtUE, TArrayView<UPrimitiveComponent* const> Ignore, double SlackUE = 60.);
	// GAZE-FIX4-20261203: ClearTo traces the triangles, the simple shapes (the farmhouse's UCX walls have no triangles to a complex
	// trace) and the line back from the thing (a one-sided shell round the eye); a part is looked through only by the hit face's material,
	// or when every slot it has is glass or haze. This: all of the slots' answers true (and at least one). Pure.
	SIGNAL47_API bool SlotsSeeThrough(TArrayView<const bool> SlotClear);
	// GAZE-HIDDEN-20261203 (anchor shots run 8: the array from the control room stopped "by N63 (S47Web_0, StaticMeshComponent, hidden),
	// 141 m from the eye", the hidden look proxy of dish S-08, manifest node "look:S-08" with an invisible material: such proxies keep
	// their Visibility collision for the look and use traces). Only those are looked past: AS47Web tags its hidden look and pick proxies
	// (a node with an invisible material under a "look:" node, or an item's) with LookProxyTag at creation. Every other hidden part still
	// stops the line as before (the town's walls are a collision-less mesh with a hidden collider: S47TownWalls; the Roswell annex roof's
	// hidden query box: S47RoswellWorld). s47.gaze.SkipHidden (1): every pass of ClearTo looks past a tagged proxy that is not drawn;
	// at most 16 hits a pass, as before. 0: exactly as before. Pure:
	inline const FName LookProxyTag = FName(TEXT("S47LookProxy"));
	SIGNAL47_API bool ProxyToEye(bool bTagged, bool bVisible, bool bHiddenInGame);
	SIGNAL47_API bool SkipHiddenOn(); // s47.gaze.SkipHidden
	// The rule against real traces (a self-test with a world): a far-off test actor, a drawn box, a hidden untagged box and a hidden
	// tagged one in front of a point; lines "ok/FAIL gaze traces: ...". A world whose traces do not meet the boxes: ok, said skipped.
	SIGNAL47_API bool TraceSelfTest(UWorld* World, TArray<FString>& Lines);
	// ANCHOR-FIX5-20261203 (tests, logs): ClearTo with what stopped the line: the pass ("complex", "simple", "reverse"), the part (name,
	// owner, class, hidden) and how far from the eye it was hit.
	// bNoText (N-47, set by the caller): only bBlocked, Pass and FromEyeM are filled, the part's text (What) is not built
	struct FBlock { bool bBlocked = false; FString Pass, What; double FromEyeM = -1; bool bNoText = false; };
	SIGNAL47_API bool ClearToWhy(const AS47Web* Web, const FVector& EyeUE, const FVector& AtUE, TArrayView<UPrimitiveComponent* const> Ignore, double SlackUE, FBlock* Why);

	// What one watched thing came to.
	struct FRecord
	{
		FString Id, Kind, Place;
		int32 Night = 0;
		EVerdict Verdict = EVerdict::Missed;
		double Secs = 0, Dist = -1;
		double EndedAt = -1; // PHOTO-GAZE-20261203: FPlatformTime::Seconds() at its end (a photograph just after may still make it seen)
		double BeganAt = -1; // N-62: FPlatformTime::Seconds() at its Begin (a watch opened before a load is not that game's)
	};
	SIGNAL47_API FString LogLine(const FRecord& R); // "S47: gaze <id> <verdict> <secs>s dist <m>m"

	// One thing watched while it stands. Begin, Tick once a frame with the best sight of it (Sees, cone GlanceDeg), End once.
	// A step counts at most MaxStep seconds (a hitch or a pause never makes a glance into "seen").
	struct SIGNAL47_API FWatcher
	{
		FString Id, Kind, Place;
		int32 Night = 0;
		bool bActive = false;
		double Secs = 0;        // within SeenDeg, clear
		bool bGlance = false;   // any moment within GlanceDeg, clear
		bool bLookingNow = false; // this frame within GlanceDeg and clear
		double Dist = -1;       // the distance when last looked at (or last measured, never looked at)
		double BeganAt = -1, EndedAt = -1; // PHOTO-GAZE-20261203: FPlatformTime::Seconds() at Begin and End (-1 not yet)

		void Begin(const FString& InId, const FString& InKind, const FString& InPlace, int32 InNight);
		void Tick(double Dt, const FSight& S);
		// VerdictOf(Secs, bGlance), or seen when a photograph showed it that night while it was open or within PhotoAfterS of its end
		// (PhotoSeen; only with s47.photo.GazeProof 1)
		EVerdict Verdict() const;
		FRecord Record() const;
		// The end: with s47.gaze.Log 1 the log line, the night's list and the journal. Not active: nothing. Returns the verdict.
		EVerdict End();
	};

	// GAZE-RATE-20261205 (night 4-5 Dec RANKING-4 N-38): the sight lines (ClearTo: three passes of up to 16 traces a point) of the acts
	// held over time (the mesa lights, the big night's outline, the array's and the service door's watch, the craft on the horizon) are
	// drawn at SampleHz, not every frame. FSampled keeps the last sight; between draws the caller gives that sight to FWatcher::Tick with
	// the frame's own Dt, so the seconds are still counted over real time and a change is late by at most one draw (0.1 s): a 1 s or 5 s
	// threshold is met within 0.1 s of where it was. Use: if (Smp.Due(Dt)) Smp.Keep(<the sight, traced>); then Smp.Last.
	// s47.perf.GazeRate (1); 0: Due is always true (every frame drawn, as before) and FParts never kept (the part lists built each frame).
	inline constexpr double SampleEvery = .1;
	SIGNAL47_API bool RateOn(); // s47.perf.GazeRate
	// N-47 (s47.perf.ActStart): 1 what an act did on its first frame is made cheaper with the same result: the big night's outline trace
	// without the blocker's text, the craft's horizon scan spread over three frames, the pass curve's lamp list kept per area. 0: as before.
	SIGNAL47_API bool ActStartOn();
	// The cost of one act's start, in ms, as one line "S47: perf: act start <act> <ms> ms" (only with ActStartOn and -S47TimeLog; the caller says it once per act)
	SIGNAL47_API void LogActStart(const TCHAR* Act, double Ms);
	struct SIGNAL47_API FSampled
	{
		FSight Last;        // the last sight drawn (FSight() before the first)
		double Since = 0;   // seconds (the Dt given) since it was drawn
		bool bHave = false; // drawn at least once since Reset
		bool Due(double Dt, double Every = SampleEvery); // with s47.perf.GazeRate (and the "S47: gaze: sampled" line)
		bool DueWith(bool bOn, double Dt, double Every = SampleEvery) const; // pure: draw now?
		void Step(bool bDue, double Dt, double Every = SampleEvery); // the clock after DueWith (on a draw: what is past the 0.1 s mark kept)
		const FSight& Keep(const FSight& S) { Last = S; bHave = true; return Last; }
		void Reset() { Last = FSight(); Since = 0; bHave = false; }
	};
	// A list of a thing's own parts (the sight line looks past them), built once and kept while every part still stands and its owner is
	// the same; Fresh false: build it again (Set). With s47.perf.GazeRate 0 never fresh (built each time, as before).
	struct SIGNAL47_API FParts
	{
		const void* Owner = nullptr;
		bool bSet = false;
		TArray<TWeakObjectPtr<UPrimitiveComponent>> Weak;
		TArray<UPrimitiveComponent*> Raw;
		bool Fresh(const void* InOwner) const;
		void Set(const void* InOwner, TArrayView<UPrimitiveComponent* const> Parts);
		TArrayView<UPrimitiveComponent* const> View() const { return TArrayView<UPrimitiveComponent* const>(Raw); }
		void Reset() { Owner = nullptr; bSet = false; Weak.Reset(); Raw.Reset(); }
	};

	// Watchers by key, for callers without a place of their own to keep one (begun once, ended by Close). Watch on an active key of
	// another night ends that one first (its line) and begins again. ClosePrefix: every active key beginning so (bQuiet: dropped with
	// no line, for a session torn down at exit).
	SIGNAL47_API FWatcher& Watch(const FString& Key, const TCHAR* Kind, const FString& Place, int32 Night);
	SIGNAL47_API FWatcher* Find(const FString& Key);
	SIGNAL47_API bool Close(const FString& Key);
	SIGNAL47_API void ClosePrefix(const TCHAR* Prefix, bool bQuiet = false);

	// PHOTO-GAZE-20261203 (S47PhotoGaze.h, s47.photo.GazeProof): a photograph showed Id on Night (in its frame, with a clear line from the
	// lens). The open watcher of that id and night says seen from now (Verdict). A watcher already closed is made seen only when the
	// photograph came within PhotoAfterS of its end (the lights going up after their wait): its line in the night's list is made seen,
	// and that is said with its own log line ("S47: gaze <id> photo seen (after)") and a Hive journal entry, so the two agree. Returns how
	// many closed lines were made seen. Kept for the session only (the last 32). PhotoLine: "S47: gaze <id> photo seen" (the caller's).
	// Nothing with s47.photo.GazeProof 0 (PhotoSeenDuring false: every verdict exactly as before).
	inline constexpr double PhotoAfterS = 10.;
	SIGNAL47_API int32 PhotoSeen(const FString& Id, int32 Night);
	// A photograph of Id on Night at a time in [From, To] (FPlatformTime seconds).
	SIGNAL47_API bool PhotoSeenDuring(const FString& Id, int32 Night, double From, double To);
	// Pure: a closed line (ended at EndedAt) is made seen by a photograph at PhotoAt.
	inline bool UpgradesAfter(double EndedAt, double PhotoAt) { return EndedAt >= 0 && PhotoAt >= EndedAt && PhotoAt - EndedAt <= PhotoAfterS; }
	SIGNAL47_API FString PhotoLine(const FString& Id);
	SIGNAL47_API FString PhotoAfterLine(const FString& Id); // "S47: gaze <id> photo seen (after)"
	// The self test only: the photographs kept so far forgotten (before and after its own, so it is the same every run).
	SIGNAL47_API void ForgetPhotoSeenForTest();

	// The night's list (the last 64), newest last; Readout: the latest night's, for F10 ("night N: ...").
	SIGNAL47_API void Note(const FRecord& R);
	SIGNAL47_API const TArray<FRecord>& Records();
	SIGNAL47_API FString Readout();
	// Session start and Continue: clears kept records, active keyed watches and photo-seen memory.
	SIGNAL47_API void ResetSession();

	// Lines "ok/FAIL gaze: ..." (angles, cone and range, blocked sight, the three points, verdict thresholds, the switch).
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
