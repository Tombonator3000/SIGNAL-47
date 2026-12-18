#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"

class US47Main;

// TOM-LOCKS-20261117 (Tom 17 November: «Det må gå an å låse dørene på SARO (da må man interagere med selve nøkkelhullet).»).
// The station's outside doors lock, each on its own: the entrance (exitDoor), the control room's service door (doorEast), and the
// east wing's lab and service doors. On each leaf, at lock height by the latch, a small escutcheon on either face: outside the key
// cylinder (the ring of keys from Dr. Ward's envelope, FS47FreeformSession::StationKeyFound), inside a thumb-turn. E on that part,
// and only on that part, locks or unlocks the door: a click, the prompt says which ("Lock the door" / "Unlock the door"). The handle
// never locks or unlocks: on a locked door it rattles in the frame, from either side; closing is never refused.
//
// Never a trap: the thumb-turn inside turns without a key, always; from outside the key is needed (the keys never leave the player
// once out of the mailbox). Nothing locks by itself: a new game, an older save and every door start unlocked. The state is saved
// per door ("doorLocks" in the Freeform save: the ids locked, nothing when none).
//
// What comes to the doors at night keeps to it (VisitorMayOpen): the restroom visit that would come in by the entrance tries its
// handle and goes (S47SaroToilet); the night's "service door found open" tries the service door's handle instead (S47SmallHints).
// Nothing else is made safe: the garage roll door has no lock, the roof, the windows, the light and the door loop are as they were
// (the building rule: other ways in and out stay). The restroom keeps its own thumb-turn bolt (S47SaroToilet), now also by the turn
// only.
namespace S47SaroLocks
{
 // A lockable door: its use id, what the words call it, and its plane in SARO's frame (scene metres): x = Plane when bPlaneX,
 // else z = Plane; Out is the outside's sign along that axis.
 struct FDoorSpec { const TCHAR* Id; const TCHAR* Name; bool bPlaneX; double Plane; double Out; bool bWeb; };
 SIGNAL47_API int32 DoorCount();
 SIGNAL47_API const FDoorSpec& Door(int32 I);
 SIGNAL47_API int32 Find(const FString& Id);
 enum class EPart : uint8 { Cylinder, ThumbTurn }; // the key's side (outside), the turn's (inside)

 // ---- the rules, pure (tested) ----
 SIGNAL47_API bool OutsideOf(const FDoorSpec& D,double X,double Z);
 // The turn works on a shut door: the thumb-turn always, the cylinder with the keys.
 SIGNAL47_API bool MayTurn(EPart Part,bool bKeys,bool bShut);
 // The handle: a shut, locked door does not open; an unlocked one does, and closing is never refused. It never changes the lock.
 SIGNAL47_API bool HandleOpens(bool bLocked,bool bOpen);
 // Whatever would open a door at night by itself: not a locked one (it may try the handle).
 SIGNAL47_API bool VisitorMayOpen(bool bLocked);
 // A lock holds against the handle and whatever comes to the door: in a live session, locked, the door shut.
 SIGNAL47_API bool LockHolds(bool bLive,bool bLocked,bool bShut);
 // Never a lock nobody can turn: a locked door whose keyhole could not be put on it (given up, or not there after GraceSeconds of
 // trying) is unlocked again.
 inline constexpr double GraceSeconds=8.;
 SIGNAL47_API bool DropUnusable(bool bLocked,bool bGaveUp,double UnbuiltFor);
 SIGNAL47_API FString PartLabel(EPart Part,bool bLocked,bool bKeys,bool bShut);
 SIGNAL47_API FString LockedHandleLabel(bool bOutside);
 // ENTRANCE-USABLE-20261204 (critic d255, the first minutes of a new game: E on the lock under the entrance's handle said "Lock the
 // door" and locked it; the same E a hand's breadth higher opened it; locked out, the handle only rattled). s47.saro.LockSafe 1
 // (default): the door is one thing to E, wherever on it the crosshair is: open, close, and on a locked door "Unlock and open"
 // (the key from outside, the thumb-turn from inside, in one go). The keyhole and the thumb-turn no longer take E. Locking is its
 // own key, the second choice (Q) on the shut door, labelled beside the prompt ("Lock the door"), and only once the keys are out of
 // the box and the first shift's first step is done (or from day 2). 0 = as before. Pure: the rules the game and the test use.
 SIGNAL47_API bool LockSafeOn();
 SIGNAL47_API bool LockOffered(bool bOn,bool bKeys,int32 Day,int32 TutorialStep,bool bShut,bool bLocked,bool bKeyhole);
 SIGNAL47_API FString SafeHandleLabel(bool bOutside,bool bKeys,const TCHAR* DoorName);
 SIGNAL47_API FString LockAltLabel();
 // The second choice beside the use prompt for the thing in focus (HUD), and Q on it (registered by Update): lock the shut door.
 SIGNAL47_API FString AltLabel(const US47Main* M,const FString& FocusId);
 // The saved set: only known doors, sorted; Write leaves nothing when none is locked.
 SIGNAL47_API void Write(const TSet<FString>& Locked,const S47J::FObj& O);
 SIGNAL47_API TSet<FString> Read(const S47J::FObj& Saved);

 // ---- the game ----
 SIGNAL47_API void Update(US47Main* M,double Dt);
 SIGNAL47_API bool IsLocked(const FString& DoorId);
 // Locked and shut, in a live Freeform session: what a visitor at the door meets.
 SIGNAL47_API bool LockedNow(const US47Main* M,const FString& DoorId);
 // FS47FreeformSession::Use, for the handle: true when the door is locked and shut (it rattled, the player was told).
 SIGNAL47_API bool RefuseHandle(US47Main* M,const FString& DoorId);
 // The door loop's way out (FS47DoorLoop: the sixth door opens as a door does): the lock gives, quietly.
 SIGNAL47_API void LoopReleases(US47Main* M,const FString& DoorId);
 // EVENT-VOCAB-20261204 (S47WorldCmd: "door:<id> lock" / "unlock"): the lock's state alone, as LoadState sets it: no sound, no toast,
 // no key asked. False: no such door. Reached only by a world command (an event script's cmd beat, s47.cmd); no game system calls it.
 SIGNAL47_API bool SetLocked(const FString& DoorId,bool bLock);
 // FS47FreeformSession::Label, for the handle of a locked, shut door; empty otherwise.
 SIGNAL47_API FString HandleLabel(const US47Main* M,const FString& DoorId);
 // FS47FreeformSession::Begin / Save. Load(nullptr game) is ignored (a session made only to read a save).
 SIGNAL47_API void Load(const US47Main* M,const S47J::FObj& Saved);
 SIGNAL47_API void LoadState(const S47J::FObj& Saved); // the state itself, whatever the game (Load and the self test)
 SIGNAL47_API void Save(const S47J::FObj& O);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
