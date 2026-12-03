#pragma once
#include "CoreMinimal.h"

class US47Main;
class UWorld;

// EVENT-VOCAB-20261204 (NattForNatt PLAN item 11: "Ett hendelsesformat og ett kommandovokabular (paa, av, flimre, laas)"). One small
// shared way to say what an event does to a thing in the world: a target (kind:id), a verb, and how long, how hard and which seed.
// It is a consolidation, not a new system: every route calls the implementation that was already there, unchanged.
//
//   text   <kind>[:<id>] <verb> [duration] [intensity] [seed]       e.g. "room:control off", "flashlight flicker 2.5 0.7"
//   verbs  on, off, flicker, lock, unlock, pulse (aliases: show/lit/paa -> on, hide/dark/out/av -> off, flimre -> flicker,
//          laas -> lock, wave -> pulse)
//
// The routes (S47WorldCmd.cpp, Routes()):
//   flashlight            flicker: FS47Flashlight::Flicker(intensity, source), ended by itself after duration (1.5 s when 0) per
//                         source, the latest end winning; on: steady again (Flicker(0, source))
//   town[:lamps]          pulse: Caliche's street lamps go out one by one and come back (FS47Town::LampWave)
//   node:<web key>        on / off: AS47Web::SetVisible (the event scripts' show and hide)
//   room:<saro room>      on / off: FS47RoomLights::SetDark (out for a moment, nothing saved; control, corridor, records, office)
//   door:<saro door id>   lock / unlock: S47SaroLocks::SetLocked (the lock's state only); never in a shipping build, and only in a
//                         developer run where F10 locks its developer lines (s47.cmd itself is gated the same way)
//   gear                  pulse: a sign at the player the lamp, walkie, truck and screens answer (FS47Omen::Post, intensity, duration)
// A verb a target does not take, a target not here, or a kind nobody routes is one log line and nothing happens.
// Every Apply logs "S47: cmd <kind:id> <verb> ...: <what happened>". Duration is the caller's to keep where a route has no
// timer of its own. Seed is carried for routes that draw; none does yet.
enum class ES47Verb : uint8 { On, Off, Flicker, Lock, Unlock, Pulse, Count };

struct FS47WorldCmd
{
 FString Kind;            // the target's kind: flashlight, town, node, room, door, gear (a-z, 0-9 and _)
 FString Id;              // the target within its kind (may be empty: the kind's only one)
 ES47Verb Verb=ES47Verb::On;
 double Duration=0;       // seconds, 0 to 600 (0: the route's own, or until told otherwise)
 double Intensity=1;      // 0 to 1
 int32 Seed=0;
 FString Source=TEXT("cmd"); // who asked (the flashlight keeps its flicker by source); not written in the text
 FString Target() const { return Id.IsEmpty() ? Kind : Kind + TEXT(":") + Id; }
};

namespace S47WorldCmd
{
 SIGNAL47_API const TCHAR* VerbName(ES47Verb V);
 // The names and the aliases (lower case); false when not a verb.
 SIGNAL47_API bool VerbFrom(const FString& Name, ES47Verb& Out);
 // Text to a command. False with Why: no target, an unknown verb, a number that is not one or out of its range, too many words.
 SIGNAL47_API bool Parse(const FString& Text, FS47WorldCmd& Out, FString& Why);
 // A command to its text (the trailing defaults left out), so Parse(Format(C)) gives C back.
 SIGNAL47_API FString Format(const FS47WorldCmd& C);

 enum class EResult : uint8 { Done, NoTarget, NotHere, NoVerb };
 SIGNAL47_API const TCHAR* ResultName(EResult R);
 // A route for a kind: does the command on the game (M may be null: then nothing is here) and says what it did in What.
 using FRoute = TFunction<EResult(US47Main* M, const FS47WorldCmd& C, FString& What)>;
 // For the self test and later systems: a route of one's own (it goes before a built-in one of the same kind until removed).
 SIGNAL47_API void AddRoute(const FString& Kind, FRoute Route);
 SIGNAL47_API void RemoveRoute(const FString& Kind);
 SIGNAL47_API bool Routed(const FString& Kind);
 // The one dispatcher: routes the command, logs one line. True only when it was done.
 SIGNAL47_API bool Apply(US47Main* M, const FS47WorldCmd& C, FString* OutWhat = nullptr, EResult* OutResult = nullptr);
 SIGNAL47_API bool Apply(UWorld* World, const FS47WorldCmd& C, FString* OutWhat = nullptr);
 // Parse and Apply; a text that does not parse is logged and does nothing.
 SIGNAL47_API bool ApplyText(US47Main* M, const FString& Text, const FString& Source = TEXT("cmd"), FString* OutWhat = nullptr);
 constexpr double DefaultFlickerSecs=1.5;
 // Ends now every commanded flicker of this game whose source starts with Prefix (the event runner's Stop: "event:"); how many.
 SIGNAL47_API int32 EndFlickers(US47Main* M,const FString& Prefix);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
