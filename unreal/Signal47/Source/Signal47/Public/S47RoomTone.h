#pragma once
#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"
#include "S47WebAudio.h"
class US47Main;
class US47Audio;

// ROOMTONE-20261120 (follow-up to INDOOR-QUIET-20261120, Tom 20 November: no outdoor sound inside buildings; so that the rooms are
// not dead): each building has its own quiet room tone that comes in with S47IndoorAudio's interior (0 out in the open, 1 shut in,
// an open door in between) and goes as the listener leaves. Made by synthesis (S47RoomToneSynth.h: plain C++, also rendered and
// checked outside the engine), no recordings, no voices. Per building a bed loop (with the room's own small echo baked in), at most
// one compressor that cycles on and off with its knock and shudder, and a few things now and then (a creak, the police radio's
// murmur, a pigeon). Some beds change with the hour (the diner closed at night: only its fridge; the cinema's projector fan while a
// show runs). Caliche's electric hums follow the town's power (S47CalicheAccess::TownLampLevel: a blackout stops them).
//
// Which building: S47IndoorAudio::FProbe::Room (Caliche's rooms by their ids, the Mesa Diner, the gas station's shop, the motel's
// office, the Alderete house, the barn and the two sheds). SARO's rooms and the east wing have sounds of their own and get none.
// Played on the ambience bus (Amb: the scripted silences that take the ambience take it too), unplaced. Nothing is posted to S47Noise
// nor to the tape's Tap. s47.audio.RoomTone 0: none (as before). With s47.audio.IndoorQuiet 0 the interior is 0 and so is the tone.
namespace S47RoomTone
{
 // ---- the rules (pure) ----
 enum class EBuilding : uint8 { None, Diner, GasShop, Sheriff, Cinema, MotelOffice, Radio, Church, Alderete, Barn, Shed, House, Laundry, FeedStore, Souvenir, Count };
 EBuilding ForRoom(const FString& Room);   // a probe's room -> its building (None: SARO, the east wing, Story's rooms, unknown)
 const TCHAR* IdOf(EBuilding B);           // "sheriff", "diner" ... ("" for None)
 double ToneOf(double Interior);           // the tone's level from the interior: 0 out .. 1 shut in, an open door in between
 bool OpenAt(EBuilding B,double Hour);     // its hours (lit, working): the bed for open or for closed
 bool Electric(EBuilding B);               // its tone is mains-driven (a blackout stops it)
 // the level the tone is asked to be: ToneOf(Interior), times the power for a mains-driven one; 0 when off, outdoors or without a building
 double LevelFor(bool bOn,EBuilding B,double Interior,double Power);
 bool Enabled();                           // s47.audio.RoomTone
 // The ray-traced places' rooms by where they are (three-space feet, the area): "gas_shop", "diner" or "".
 FString LandmarkAt(const FString& Area,const FVector& Feet,const FVector& DinerOrigin);

 // ---- the sounding ----
 // One listener's tones on one audio: Step each frame with the building, open or closed, and the level (ToneOf times the power).
 class SIGNAL47_API FPlayer
 {
 public:
  // B: the building (None: nothing wanted); bOpen: its open bed or its closed one; bNight: the things now and then at their night
  // pace; Level: LevelFor's; Now: seconds (the compressor's cycle and the things' times). The others fade out and are let go.
  void Step(US47Audio* A,EBuilding B,bool bOpen,bool bNight,double InLevel,double Dt,double Now);
  void Stop(US47Audio* A,float Fade=.3f);
  bool bSync=false;      // make the buffers here and now (tests, exports), not on a worker
  bool bShowcase=false;  // the first of each thing now and then within ten seconds (the WAVs)
  int32 Graphs() const { return Live.Num(); }
  double LevelOf(EBuilding B) const;   // what its out gain was last asked to be (-1: not sounding)
  int32 Events=0,Knocks=0;             // played (tests, the log)
 private:
  struct FGraph
  {
   EBuilding B=EBuilding::None; bool bOpen=true;
   TSharedPtr<FS47GainNode> Out,CycGain; TSharedPtr<FS47BufferSourceNode> Bed,Cyc;
   double Want=-1,QuietFor=0,CycPhase=0; bool bCycOn=false,bCycBegun=false; TArray<double> Next;
  };
  TArray<FGraph> Live;
  TWeakObjectPtr<US47Audio> For;
  void Build(US47Audio* A,FGraph& G);
  void OneShot(US47Audio* A,FGraph& G,int32 Part,float Gain,float Rate);
 };
 // A made piece for this audio's rate, by building and part (0 the closed bed, 1 the open bed, 2 the cycler, 10+ an event, 3 and 4
 // the cycler's start and stop): null while it is being made on a worker (bSync: made at once), or when the recipe has no such part.
 TSharedPtr<FS47AudioBuffer> Piece(US47Audio* A,EBuilding B,int32 Part,bool bSync);

 // Every frame, from S47IndoorAudio::Step (after the interior is followed).
 void Step(US47Main* M,double Dt);
 EBuilding Hearing();     // the building whose tone is up now (None outdoors)
 double HeardLevel();     // its level now (ToneOf(interior) times the power), 0 outdoors
 bool SelfTest(TArray<FString>& Lines);
 // -S47RoomToneWavs=<dir> (-S47RoomToneWavsQuit): 10 s per building and bed (open, closed) through the game's own graph on a shadow
 // of the live audio (S47SoundExport::FRun), and a walk into the sheriff's office and out, with order.txt. Called from Step once.
 void RenderWavs(US47Main* M);
}
