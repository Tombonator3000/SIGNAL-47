#pragma once

#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Obj.h"
#include "S47Seen.h"
#include "S47UI.h"
#include "S47HiveMark.h"

class AS47Web;
class US47FieldCamera;

// web/src/core/album.ts: the free camera and the album (todo.md, after They Are Here; SPILLDESIGN.md,
// point 6). Once the field camera is had, the shutter takes a picture of anything, anywhere, away
// from the case's own subjects (Chapter1.check, `near`): the case frames keep their numbers and their
// sheet film, the free frames come out of the camera's instant back, unnumbered, 36 in a night. An
// exposure that was not the player's (story/abduction.ts) is one of the 36 too.
//
// A free frame is the scene rendered once more from the camera, 640 x 400 (320 x 200 where the saves
// keep their pictures inline), with the case prints' film look. It is kept with the case and shown in
// the notebook's album (ui/album.ts, SS47Notebook) with a caption in the player's hand: the one or two
// most prominent of the things main.ts names (story/albumSubjects.ts, S47AlbumSubjects.h) that are in
// the frame with a clear line of sight to them. Things that should not be there get a line of their
// own. And now and then, outdoors at night and more often towards morning, the film keeps someone at
// the edge of the frame whom the eye did not see, with a faint pale smear round them: "Nobody was
// there when I took it." At most twice in a night, never in the first three frames. A glimpse the
// frame catches (core/glimpses.ts) gets the same smear and the same line.
//
// Once in the night, closer than that: the first free frame taken out of doors in chapter four keeps,
// at its edge and a foot from the lens, the side of a pale head and one black eye with the flash in
// it (core/filmFace.ts, S47FilmFace.h). It is never in the scene. The caption is written once the
// print has come up; when it has, the game says so once, and the first time the developed print is
// looked at closely the night goes quiet and the notebook gets a line (main.ts). Kept with the album.
//
// The figure on the film and its two smears are the web version's own (Silhouette('album:ghost') and
// the two 'album:halo' planes under the scene), in the export as they were built, hidden.

/** Something that can be named under a photograph. */
struct FS47Subject
{
	/** As it is written under the photograph: 'the antennas', 'N. Vega'. */
	FString Name;
	/** Where it is (world terms): one point, or several for a group of things (the array). */
	TArray<FVector> At;
	/** Its size in metres (default 1), or its angular size in degrees (the sky). */
	TOptional<double> R, Ang;
	/** The farthest it is named from (default 120 m), and how much it counts (default 1). */
	TOptional<double> Max, W;
	/** Things that count as one: only the most prominent of them is named. */
	FString Group;
	/** A line of its own, always written when it is in the photograph. */
	FString Odd;
	/** Its height in metres, for a figure that must show on the print to be written about. */
	TOptional<double> H;
	/** In the sky: the line of sight is checked only so far out. */
	bool bSky = false;
	/** Kept on the print as one of its targets when it is in the photograph ('starhole'). */
	FString Target;
};

// Optional real scene-capture pose; absent on legacy/unrendered originals.
struct FS47PhotoPose
{
 FString Scene;
 FVector Eye=FVector::ZeroVector,Forward=FVector::ZeroVector;
 double Fov=0;
 bool Valid() const { return !Scene.IsEmpty()&&Scene.Len()<64&&!Eye.ContainsNaN()&&!Forward.ContainsNaN()&&Eye.Size()<1e6&&FMath::IsNearlyEqual(Forward.SizeSquared(),1.,.001)&&FMath::IsFinite(Fov)&&Fov>1&&Fov<179; }
 bool Matches(const FS47PhotoPose& Other) const { return Valid()&&Other.Valid()&&Scene==Other.Scene&&FVector::Dist(Eye,Other.Eye)<=1.5&&FVector::DotProduct(Forward,Other.Forward)>=FMath::Cos(FMath::DegreesToRadians(5.))&&FMath::Abs(Fov-Other.Fov)<=1; }
};
struct FS47AlbumShot
{
 TOptional<FS47PhotoPose> Pose;
	FString Id, Url;
	double Clock = 0;
	FString Place, Text;
	bool bOdd = false;
	// LOOP-R2A-20261116: the flash fired for this frame (saved as "flash", only when it did): a figure in it pays $5 more at OPS
	bool bFlash = false;
	// DEVELOP-FINDS-20261117: the developing has looked for what is too small on it (FS47Enlarger::Developed); saved as "devChecked", only when set
	bool bDevChecked = false;
	// En lesbar erstatnings-JPEG er ikke det opprinnelige fotografiet.
	bool bUnavailable = false;
	/** ENLARGE-20261108: the negative, twice the print's size, as it was rendered (no grain): a data URL, or empty. Only the newest
	 *  MostNegatives keep theirs. Enlarged: this print is an enlargement of another (its id), made in the darkroom. */
	FString Neg, Enlarged;
	/** -1: legacy/Story instant print; 0: exposed, 1: tank processed, 2: fixed, 3: collected. */
	int32 LabStage = -1;
	/** TOWN-LAB-20261118: exposed film left at the Caliche Drug film counter (FS47Album::SendToTown): the prints are back at the counter
	 *  from this clock, collected there as developed. -1: not away. Saved as "townLab", only when away. */
	double TownUntil = -1;
	bool IsAway() const { return TownUntil >= 0; }
	/** LOOP-LEDGER-20261120: developed by the town lab ($3 a roll at the counter), not with SARO's chemicals: the weekly sheet's $2 a
	 *  print is not charged for it (FS47FreeformSession::WeekCosts). Saved as "townDev", only when set; an older save's are charged as before. */
	bool bTownDev = false;
	/** HORROR-IDEAS-20261106-10: a frame nobody exposed, put on the strip after a taking (FS47TakenGlimpse::Tank): never paid for, so
	 *  the weekly sheet charges no chemicals or film for it (FS47FreeformSession::WeekPrintsIn, BenchChemicals). Saved as "extraFrame",
	 *  only when set; an older save has none. */
	bool bExtraFrame = false;
	/** TRAIL-CAM-20261114: exposed on the trail camera's roll (FS47TrailCamera) and still in the camera out at its post: not at the wet
	 *  bench, not for the town lab, not in the notebook until the roll is collected (FS47Album::TakeFromTrail). Saved as "trailCam",
	 *  only while set; only exposed film can be in it. */
	bool bInTrail = false;
	/** PHOTO-GRADE-20261124 (S47PhotoLoop.h, s47.photo.Grade): the grade the shutter gave the frame (S47PhotoLoop::GradeFaint .. GradeClose),
	 *  written on the back of the print and shown once it is developed; -1 none. Saved as "grade", only when graded. */
	int32 Grade = -1;
	/** HIVE-MARK3-20261203 (s47.hive.MarkRest): the night whose fourth point of light is on this frame (S47HiveMark::PhotoFourth), 0 none.
	 *  Never paid for, never named. Saved as "hm", only when set. */
	int32 HiveMark = 0;
	/** PHOTO-GAZE-20261203 (S47PhotoGaze.h, s47.photo.GazeProof): the watched thing (its gaze id) this frame showed, in the frame with a
	 *  clear line from the lens, while it stood; empty none. Saved as "gz", only when set. */
	FString GazeSeen;
	/** N-90 FILM-FOG-20261205 (s47.body.FilmFog): taken while the body still reads over the background (N-64), so the whole frame is veiled and
	 *  its grade one step lower (S47Album VeilGrade). Said on the print's back and the darkroom wall. Saved as "veil", only when set. */
	bool bVeiled = false;
	bool IsDeveloped() const { return LabStage < 0 || LabStage == 3; }
	/** Where the things the story looks for are on the print (u, v from the top left), by target. */
	TArray<TPair<FString, FVector2D>> Targets;
	// What the game saw legibly in the frame. A "freeform-small:" mark (FS47FreeformDirector::SmallPrefix) is a thing too small to make out
	// on the print: it must not raise the print's worth or keep it from being thrown away, or the print gives the secret away.
	// TOM-PHOTOCLAIM-20261117: "freeform-night:", "freeform-place:" and "freeform-read" (FS47FreeformDirector::TagPhoto) only say what OPS reads the frame
	// as (its night record, its PLACE); they change nothing of a print's worth or whether it may be thrown away.
	// PHOTO-LOOP-20261122: nor does "freeform-landmark:" (S47PhotoLoop::LandmarkTarget): a known landmark in the frame, for the coherence pay only.
	bool HasSeenTarget() const { for (const TPair<FString, FVector2D>& SeenT : Targets) { if (!SeenT.Key.StartsWith(TEXT("freeform-small:")) && !SeenT.Key.StartsWith(TEXT("freeform-night:")) && !SeenT.Key.StartsWith(TEXT("freeform-place:")) && !SeenT.Key.StartsWith(TEXT("freeform-landmark:")) && SeenT.Key != TEXT("freeform-read")) { return true; } } return false; }
};
/** The print with the face: which one, whether the game has said it has come up, and whether it
 *  has been looked at closely since. */
struct FS47FaceSave { FString Id; bool bUp = false, bSeen = false; };
/** What is kept with the case (GameState.album). */
struct FS47AlbumSave
{
	TArray<FS47AlbumShot> Shots; int32 Ghosts = 0, FilmCapacity = 36, Discarded = 0; TOptional<FS47FaceSave> Face;
	/** STOOD-THERE-20261205 (s47.photo.StoodThere): the week the film last kept someone where the player once stood, and how many times that week.
	 *  Saved as "stoodWeek" and "stoodN", only when set; an older save has none. */
	int32 StoodWeek = 0, StoodN = 0;
	/** STOOD-FINALE-20261205 (N-80): the night the last print (the departure's first free frame) kept someone where the player stood; 0 none. Saved as "stoodFinale", only when set. */
	int32 StoodFinale = 0;
};

struct FS47AlbumDeps
{
	US47FieldCamera* Fcam = nullptr;
	AS47Web* Web = nullptr;
	/** What can be named in a photograph here and now. */
	TFunction<TArray<FS47Subject>()> Subjects;
	TFunction<FString()> Place;
	TFunction<double()> Clock;
	/** D48-20261110 (D46-27): the calendar date at a clock, for the camera's data back (US47FieldCamera::DataBack): month, day
	 *  and year burned into the lower right of the frame. Unset: no data back (the tests, an old camera). */
	TFunction<FDateTime(double)> Date;
	/** Freeform exposures use physical processing; existing Story prints keep instant development. */
	TFunction<bool()> RequiresLab;
	/** Exposures on the roll that were not the player's. */
	TFunction<int32()> Extra;
	/** TRAIL-CAM-20261114: a frame from the trail camera has been rendered, tagged and kept: the Director registers it as it would any
	 *  frame (its claim, once an incident), without the shutter, the flash in the player's eyes or a word on screen. */
	TFunction<void(const FS47AlbumShot&)> Remote;
	/** Before the render (the web version culls the antennas for the photo camera). */
	TFunction<void()> Before;
	/** Restore transient film-only subjects immediately after the scene capture. */
	TFunction<void()> After;
	/** The ground's height where the film may keep someone, or unset (not here, not now). */
	TFunction<TFunction<double(double, double)>()> GhostGround;
	/** The saves have no room for big pictures: smaller ones. */
	TFunction<bool()> Small;
	/** The shutter's sound and flash, a word on the roll, the save. */
	TFunction<void(const FS47AlbumShot&, bool, int32)> Done;
	/** Attach only features actually framed at exposure time, before persistent storage. */
	TFunction<void(FS47AlbumShot&)> Tag;
	/** CAMERA-UPGRADES-20261116: the flash is in hand here (Freeform); and it went off at a free frame (S47CameraKit::Fired). */
	TFunction<bool()> Flash;
	TFunction<void()> Fired;
	/** Keep each exposure's negative at twice the print's size, for the darkroom's enlarger (Freeform). */
	TFunction<bool()> Negative;
	/** A free frame taken here and now may keep the face (main.ts: chapter four, out of doors, on foot). */
	TFunction<bool()> Face;
	/** The print with the face has been looked at closely for the first time, come up. */
	TFunction<void(const FS47AlbumShot&)> FaceSeen;
	/** HIVE-MARK3-20261203 (s47.hive.MarkRest): the lights a free frame taken now may show (three's metres, in the clear), the mark asked
	 *  for the photograph and its night. False: no fourth point on this frame. */
	TFunction<bool(TArray<FVector>& OutLights, S47HiveMark::FMark& OutMk, int32& OutNight)> MarkLights;
	/** STOOD-FINALE-20261205 (N-80): the crew's leaving is under way now (the leaving show active, Show 1). */
	TFunction<bool()> Departure;
	/** N-90 (s47.body.FilmFog): the body's own reading now, over the background (S47Geiger::BodyReadAt since the last taking, held); 0 when not taken. */
	TFunction<float()> BodyRead;
};

class SIGNAL47_API FS47Album
{
public:
	static constexpr int32 ROLL = 36, MostNegatives = 12;
	/** The darkroom's enlarger: a new print made from part of an old one. It uses no film (it is printed on paper); it keeps the
	 *  first print's time, place and pose. Its id, or empty. */
	// Target: what the enlargement shows that the print could not (ENLARGE-20261108, FS47FreeformDirector::EnlargedClaim); empty: none.
	FString AddEnlargement(const FS47AlbumShot& From, const TArray<FColor>& Px, int32 W, int32 H, const FString& Text, const TPair<FString, FVector2D>& Target = TPair<FString, FVector2D>());
	static const TCHAR* NOBODY;
	/** The caption on the print with the face: the words under the figures far off, now under a face at the lens. */
	static const TCHAR* FACE_LINE;

	explicit FS47Album(FS47AlbumDeps InD);

	FS47AlbumSave Data;
	/** Tests: the next frame keeps the figure, where there is ground for it. */
	bool bForceGhost = false;
	/** STOOD-THERE-20261205 (s47.photo.StoodThere): on, a free frame taken in the dark of a later night, from a place 6 to 60 m off where a
	 *  frame was taken on an earlier night, keeps the small figure on that very spot, facing the lens (week 2 and 3 once a week, week 4 on twice). */
	static bool StoodOn();
	struct FStood { FVector Eye = FVector::ZeroVector; int32 Night = 0; double Dist = 0; };
	/** The pure choice: the earlier frame (same scene, an earlier night) whose lens stood 6 to 60 m off inside the lens's horizontal half-angle HalfFovDeg, the latest night first, or none. Night is tonight, Hour
	 *  the hour of the clock, Week/Used what the save says about this week. */
	static TOptional<FStood> StoodPick(const TArray<FS47AlbumShot>& Shots, const FString& Scene, const FVector& NowEye, const FVector& NowForward, double HalfFovDeg, int32 Night, double Hour, int32 UsedWeek, int32 UsedN, bool bFinale = false);
	/** STOOD-FINALE-20261205 (s47.photo.StoodFinale, N-80): on, the first free frame taken while the leaving is under way, from 22:00, at SARO,
	 *  keeps the figure on the nearest old place (the week's quota and the 22:00 night rule do not hold; StoodPick with bFinale, range 60 m). Once a night, saved. 0: as N-66. */
	static bool StoodFinaleOn();
	/** N-90 FILM-FOG-20261205 (s47.body.FilmFog): on, a frame taken while the body still reads FogAt or more over the background (about the first
	 *  forty hours after a taking) is developed veiled over the whole frame, and its grade (never below Faint) one step lower, so the claim pays
	 *  less and Dr. Ward reads less in it. 0: as before. */
	static bool FogOn();
	static constexpr float FogAt = 0.09f;
	/** The pure rule: the grade after the veil. Unchanged with the switch off, below FogAt, when already veiled, at Faint or ungraded. */
	static int32 VeilGrade(int32 Grade, float Dose, bool bAlready, bool bOn);
	/** The pure rule: is a frame veiled by this dose (switch on, a finite dose at FogAt or more). */
	static bool VeilsAt(float Dose, bool bOn);
	/** What the back of a veiled print and the wall say; empty when not veiled. */
	static FString VeilTail(bool bVeiled);
	static FString VeilLine(bool bVeiled);
	/** The pure rule: the hour (22:00 to 06:00) and the leaving under way (the show runs on night 30). */
	static bool StoodFinaleNow(double Hour, bool bDeparting);
	/** The flag is spent only by the real last print (not F10's) whose own stood figure is in the frame (a glimpse's NOBODY does not count). */
	static bool StoodFinaleSpent(bool bFinal, bool bDev, bool bFigureInFrame);
	/** The fallback place when none is inside the frustum: the 10 m cell most earlier frames were taken in (its latest eye), 6 to 60 m off; the caller checks it is in frame. */
	static TOptional<FStood> StoodCommon(const TArray<FS47AlbumShot>& Shots, const FString& Scene, const FVector& NowEye, int32 Night);
	/** F10: the next free frame is the last print, at once (the forced place is Dev ahead, as DevStoodAhead). */
	bool bDevFinale = false;
	bool bDevVeil = false; // N-90: F10, the next free frame is taken under the body's dose
	/** F10: the next free frame has one on the place Dev ahead of the lens, whatever the night, hour and week (tests, the developer menu). */
	TOptional<FVector> DevStoodEye;
	void DevStoodAhead(double Metres) { const FS47Cam C = PhotoCam(); DevStoodEye = C.Pos + FVector(C.Forward.X, 0, C.Forward.Z).GetSafeNormal() * Metres; }
	/** The developer menu: the next free frame keeps the face, anywhere, even if one has already. */
	bool bForceFace = false;
	/** Tests: what the last caption was made from, how bright the frame was, how long it took. */
	struct FLast { TArray<FString> Names, Odd; double Mean = 0, Ms = 0, LookMs = 0; bool bGhost = false, bFace = false; TOptional<FVector2D> Eye; };
	TOptional<FLast> Last;

	const TArray<FS47AlbumShot>& Shots() const { return Data.Shots; }
	// A thrown-away print: gone from the album and the save, its frame stays used on the roll.
	bool Discard(const FString& Id);
	/** Free frames left on the roll tonight. */
	int32 Left() const;
	/** Freeform may load another pack. Existing photographs and identifiers remain intact. */
	bool AddFilm(int32 Frames = ROLL);
	int32 FilmCapacity() const { return Data.FilmCapacity; }
	/** Take a free frame now (Chapter1.shutter, when the case has no frame to take here). */
	FS47AlbumShot Expose();
	/** A frame on the roll that the player did not take: dark sky, or ground seen from straight above. Nothing is rendered
	 *  and nothing is said about it. False when the roll is full. */
	bool AddUnbidden(bool bGround);
	/** A frame from a camera that is not the player's (the trip camera, FS47TripCamera): rendered now from Eye toward Look, through the
	 *  same film, and kept as a print to develop like any other. It comes on its own film, so the player's roll keeps its frames.
	 *  False when nothing could be rendered. */
	bool ExposeFrom(const FVector& Eye, const FVector& Look, const FString& Text, const FString& Place, FString& OutId);
	/** TRAIL-CAM-20261114: a frame from the trail camera strapped out at a place (FS47TrailCamera): rendered now from Eye toward Look on
	 *  35 mm film, its flash firing, the data back's date in the corner, tagged by what is really in it (FS47AlbumDeps::Tag) and kept as
	 *  exposed film still in that camera (bInTrail) until the roll is collected. Its own film: the player's roll keeps its frames.
	 *  bOdd: a body was in front of it. False when nothing could be rendered. */
	/** DARKROOM-LIFE-20261124 (S47Darkroom.h, s47.darkroom.Life): a print nobody exposed that comes out of the fixer with another: the room
	 *  the player stands in, rendered now from Eye toward Look through the same film (its grain and the data back's date), developed
	 *  already (it came out of the fixer), never paid for (bExtraFrame), odd, untagged. Its own film: the roll keeps its frames. */
	bool ExposeRoom(const FVector& Eye, const FVector& Look, const FString& Text, const FString& Place, FString& OutId);
	bool ExposeTrail(const FVector& Eye, const FVector& Look, const FString& Text, const FString& Place, bool bOdd, FString& OutId);
	/** The trail camera's roll collected: these frames come out of it as ordinary exposed film (stage 0). Empty Ids: every frame still
	 *  in it (a camera that is not out any more holds none). The number released. */
	int32 TakeFromTrail(const TArray<FString>& Ids);
	int32 InTrail() const;
	const FS47AlbumShot* PendingLabPhoto() const;
	/** TOWN-LAB-20261118 (TOWN-SHOPS: developing in town). The film counter at Caliche Drug sends exposed film to the lab in Socorro on
	 *  the bus, $3 a roll (TownLabPrice), and the prints are back at the counter at noon the next day (TownLabReady). Every exposed frame
	 *  not yet in the darkroom's tank (stage 0) goes; away, it is no longer waiting at the wet bench. Collected at the counter, each is
	 *  developed as if collected at the wet bench (stage 3), so OPS reads and pays it the same. */
	static constexpr int32 TownLabRollPrice = 3;
	static double TownLabReady(double DropClock);
	static int32 TownLabPrice(int32 Frames) { return Frames <= 0 ? 0 : TownLabRollPrice * ((Frames + ROLL - 1) / ROLL); }
	int32 TownLabReadyToSend() const;
	int32 SendToTown(double ReadyAt);
	int32 AwayInTown() const;
	/** The earliest clock prints away come back (-1: none away). */
	double TownBackAt() const;
	/** The prints back by Clock, developed; their ids. */
	TArray<FString> CollectFromTown(double Clock);
	/** Advance exactly one physical bench action; stale UI actions cannot advance twice. */
	bool AdvanceLabPhoto(const FString& Id, int32 ExpectedStage);
	/** D45-20261110 (D45-17): light reached a print in the developer (stage 1). Back to exposed film from the same negative, so a new
	 *  print can be made; its id, image, time, pose and targets are kept. Only from stage 1. */
	bool FogLabPhoto(const FString& Id);
	/** What a frame taken now would name, without taking it (the tests). */
	TPair<TArray<FString>, TArray<FString>> Peek();
	/** A save opened, or a new night. */
	void Restore(const S47J::FObj& V);
	S47J::FObj SaveData() const;
	/** The print with the face, if the roll has one. */
	const FS47AlbumShot* FaceShot() const;
	/** Every frame of play: the print with the face, the moment it has come up (once in the night). */
	const FS47AlbumShot* FaceUp(double Clock);
	/** A print opened big in the notebook: the first close look at the face, come up. */
	void Looked(const FString& Id);
	/** For the notebook: each print, how far it has come up by now. */
	FS47AlbumView View(double Clock);
	/** Nothing solid and shown between From and To, looked for only Cap metres out (the sky). */
	bool InSight(const FVector& From, const FVector& To, double Cap = 1e30) const { return !Blocked(From, To, 1, Cap); }

	static FString RollText(int32 Left);
	/** LOOP-R3C-20261116: the flash goes off (and is seen: FS47AlbumDeps::Fired) only with a frame that was really taken. */
	static bool FlashGoesOff(bool bFlash, bool bRendered) { return bFlash && bRendered; }
	static bool SelfTest(TArray<FString>& Lines);

private:
	FS47AlbumDeps D;
	FS47Obj Ghost;
	TArray<FS47Obj> Halos;
	struct FSeen { const FS47Subject* S = nullptr; FVector P = FVector::ZeroVector; double Score = 0; };

	FS47Cam PhotoCam() const;
	void PlaceHalos(const TArray<FVector>& Figs);
	void ShowFilmOnly(bool bOn);
	double Dev(const FS47AlbumShot& S, double Clock) const;
	TArray<FSeen> InFrame(const TArray<FS47Subject>& List) const;
	bool Blocked(const FVector& From, const FVector& To, double R, double Cap = 1e30) const;
	TOptional<FVector> PlaceGhost(const TFunction<double(double, double)>& Ground);
	TOptional<FVector> PlaceGhostAt(const FVector& At, const TFunction<double(double, double)>& Ground);
};
