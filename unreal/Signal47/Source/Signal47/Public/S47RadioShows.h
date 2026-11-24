#pragma once
#include "CoreMinimal.h"

struct FS47RadioSeg;
struct FS47NightLineIn;
class FS47AudioContext;
class FS47AudioNode;
class FS47BufferSourceNode;

// RADIO-SHOWS-20261124 (Tom 24 Nov: «Det må være mer filler til alle radioene ... flere radioprogrammer med tekst og lyd som fake
// snakkingen, slik som CB-radioen gjør»). More programmes on the three AM stations, said the way the CB says its calls: the words as a
// caption, the sound an indistinct voice (the CB's recorded murmur, Tools/cbsounds, through the set; without the clips the station's
// static in the words' rhythm, S47CB::StaticLine, as every unrecorded radio line already is). Each programme is a few lines in order
// (a host and callers, a market report, a preacher a long way off), after a short tone of the station's carrier.
//
//   1420 Caliche  woven into each hour of Earl's Night Line (S47NightLine::Hour) after a few records: the record before is cut short
//                 by the programme's length, so the hour is as long as before and every item of it (Earl's recorded bits, the
//                 callers, the news, the weather) still comes, at nearly the same minute. Nothing of the Night Line is taken away.
//   1230          (the farm and weather station) a programme before every other record, between its own items.
//   1090          (far off at night) a programme before every third record, a line at a time with static between.
//
// No programme comes twice on one station within NoRepeat of game time (it waits; the station plays what it had). The ones that
// echo what happened (after the big night, after a night someone lost hours, after the town blackout, after the array turned by
// itself) come only on the two nights after it, once a night.
//
//   s47.radio.MoreShows       1 the programmes above; 0 the stations exactly as before.
//   s47.radio.FolderPlaylist  1 every .ogg or .wav in Content/Audio/Raw/media/radio/<1420|1230|1090>/ is one of that station's
//                             records, read from the folder when the game starts (Tom's own music: no list to keep); 0 as before.
namespace S47RadioShows
{
 SIGNAL47_API bool On();
 SIGNAL47_API bool FolderOn();
 inline constexpr double NoRepeat=45*60.;
 // What a programme waits for: nothing, or the nights just after something happened (FS47NightLineIn's nights).
 enum class EAfter : uint8 { None, Big, Lost, Dark, Array };
 struct FLine { const TCHAR* Who; const TCHAR* By; const TCHAR* Text; };
 struct FShow
 {
  const TCHAR* Id;
  const TCHAR* Station;   // "caliche", "roswell" (1230), "far" (1090)
  int32 FromHour,ToHour;  // the hours it may come (caliche: the Night Line's 20 to 28; the others the day's 0 to 24, wrapping)
  EAfter After;
  TArray<FLine> Lines;
 };
 SIGNAL47_API const TArray<FShow>& All();
 // The words with tonight's weather and the time put in ({sky}, {nightsky}, {tomorrow}, {feel}; {time} and {Time} at air time).
 SIGNAL47_API FString Fill(const FString& Text,const FS47NightLineIn* In,double Clock);
 // Whether the programme may come now: its hours, and its event's nights (In null: never an event's).
 SIGNAL47_API bool Allowed(const FShow& S,const FS47NightLineIn* In,double Hour);
 // A station's memory of what it played (game clock), and the turn count that spaces them.
 struct FRotation { TMap<FString,double> Last; int32 Turn=0; };
 // The next programme for Station at Clock (Hour: as Allowed reads it), or null when every one it may play came within NoRepeat.
 SIGNAL47_API const FShow* Pick(FRotation& R,const FString& Station,const FS47NightLineIn* In,double Clock,double Hour);
 // The segments of a programme: a short tone, then its lines (far: each line alone, static between). Its length in OutSecs.
 SIGNAL47_API TArray<TSharedPtr<FS47RadioSeg>> Segs(const FShow& S,const FS47NightLineIn* In,double* OutSecs=nullptr);
 // 1420: programmes woven into one Night Line hour (S47NightLine::Hour's segments), the record before each cut short by its length.
 // HourStart: the game clock the hour starts at. Returns how many went in.
 SIGNAL47_API int32 Weave(TArray<TSharedPtr<FS47RadioSeg>>& Hour,FRotation& R,const FS47NightLineIn* In,double HourStart,int32 NightHour);
 // The station's own records from its folder (Records in S47Radio.cpp): file (the web name under radio/, without ".mp3") and length.
 struct FTrack { FString File; double Dur=0; };
 SIGNAL47_API const TArray<FTrack>& FolderTracks(const FString& Station);
 SIGNAL47_API FString Folder(const FString& Station);
 // The length of an Ogg Vorbis or PCM WAVE file from its headers (0: not one).
 SIGNAL47_API double FileSeconds(const FString& Path);
 // REVIEW2-20261124, pure: a WAVE's length from its first bytes (Head) and the file's length; chunk sizes read unsigned and kept inside
 // the file (0: not a WAVE, or no data chunk in Head)
 SIGNAL47_API double WaveSeconds(const TArray<uint8>& Head,int64 FileLen);
 // One line said as the CB's murmur (the recorded clips one after another) into Dest from LineAt, Skip seconds already gone. False
 // when the build has no clips (the caller says it as static). Call under the context's lock, after S47CB::Clips has loaded them.
 SIGNAL47_API bool Murmur(const TSharedRef<FS47AudioContext>& Ctx,const TSharedPtr<FS47AudioNode>& Dest,double Secs,double LineAt,double Skip,double Level,TArray<TSharedPtr<FS47BufferSourceNode>>& Sources);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
