#pragma once

#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Obj.h"

class US47Main;

// Operations is an actual room reached from the annex corridor. Its own spare key and
// physical papers never borrow Nora's key, REEL047's drawer or the survey-station file.
class FS47Office
{
public:
 explicit FS47Office(US47Main* InM);
 ~FS47Office();
 // Inspect the dormant level placement before Flow opens saves. Report a late room failure only for this layout.
 static bool CheckDeskStartup(AS47Web* Web, bool bRoomFailed = false);
 void Init();
 void Begin(const S47J::FObj& Saved = nullptr, bool bNewNight = false);
 void Step(double Dt);
 S47J::FObj Save() const;
 bool Ready() const { return bReady; }
 bool HasKey() const { return bKey; }
 bool HasFieldSheet() const;
 bool WasUnlocked() const { return bKey && bUnlocked; }
 bool DoorOpen() const { return bReady && DoorK >= .995; }
 bool RouteRequired() const { return bRequired; }
 bool DepartureReleased() const;
 bool WantsDeparture() const;
 bool Contains(const FVector& P) const;
 bool InThreshold(const FVector& P, double Radius = 0) const;
 bool RestoreDoorwayAt(const FVector& P, double Radius);
 // Legacy layout migration, or bounded local recovery of a saved chair overlap.
 bool MigrateRestoredPose(FVector& P, double Radius);
 bool Use(const FString& Id);
 FS47Obj Object(const FString& Id) const;
 // HORROR-IDEAS-20261106-11 (S47SaroMoved): the hall's service drawer pulled open with nobody at it. Never shut or locked by this: the
 // spare is still the player's to take, and Use shuts it as always. False: not built, or open already. Saved as "drawerOpen", as ever.
 bool OpenDrawerUnseen();
 bool DrawerOpen() const { return bReady && bDrawerTarget; }
 // KEY-DRESSER-20261125: s47.saro.KeyInDresser (1; 0 as before): no service cabinet in the hall, the spare lies on the hall dresser beside
 // the walkie. KeyOnDresser: this build of the office has it so (the cvar at build, the licensed dresser there, not -S47SaroFixesBefore);
 // KeyPlacedOnDresser: and it is on the dresser now (the props are placed after the web).
 static bool KeyInDresserOn();
 bool KeyOnDresser() const;
 bool KeyPlacedOnDresser() const;
 // Read means the actual text was opened; browsing the private folder is not a read.
 bool ReadLibraryDocument(const FString& Id);
 bool DocumentRead(const FString& Id) const;
 static const TArray<FString>& LibraryDocumentIds();
 static bool SelfTest(TArray<FString>& Lines);
 // ART-01: actual slot/texture/scalar/UV rows, NoCollision plane and interactive-paper placement.
 bool AuditDocumentArt(TArray<FString>& Lines) const;
 // The chapter host owns Nora, P04/P05, calls and its original end callback.
 TFunction<bool()> CanDepart;
 TFunction<void()> OnDepart;
 // TV-CHANNEL-20261110: Dale's set on the shelf (F10 and the tests); null where its mesh has no screen.
 class FS47OfficeTv* Television() const;
private:
 struct FVisual;
 TUniquePtr<FVisual> Visual;
 US47Main* M = nullptr;
 bool bBuilt = false, bReady = false, bRequired = false;
 bool bKey = false, bUnlocked = false, bEverOpened = false, bEntered = false;
 bool bDoorInspected = false, bDoorTarget = false, bDrawerTarget = false;
 bool bDeskSeen = false, bIndexRead = false, bClippingsRead = false;
 bool bNoteRead = false, bContactRead = false, bFieldSheet = false, bDeparted = false;
 bool bTvOff = false; // TV-CHANNEL-20261110: Dale's set switched off by the operator (Freeform; FS47OfficeTv holds the switch)
 double DoorK = 0, DrawerK = 0, FieldSheetAt = 0, SyncWait = 0;
 TArray<FString> ReadDocuments;
 bool Here() const;
 bool InReach(const FString& Id) const;
 bool PlaceKeyOnDresser();
 bool AccessAvailable() const;
 bool RecoverRestoredChairPose(FVector& P, double Radius);
 void Apply();
 void SyncFacts();
 bool OpenDocument(const FString& Id);
 void OpenLibrary();
 void RefileReadDocuments();
 void Changed();
};
