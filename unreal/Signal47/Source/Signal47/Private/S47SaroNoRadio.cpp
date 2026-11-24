// NO-RADIO-20261125: the transistor radio out of SARO's control room, and the station's notice in its place (S47SaroNoRadio.h).
#include "S47SaroNoRadio.h"

#include "HAL/IConsoleManager.h"
#include "S47AlbumSubjects.h"
#include "S47DoorLoop.h"
#include "S47SaroRoomThings.h"

namespace S47SaroNoRadioLocal
{
 TAutoConsoleVariable<int32> CvNoRadio(TEXT("s47.saro.NoRadio"), 1,
  TEXT("NO-RADIO-20261125 (Tom 24 Nov: radios are banned at the station): 1 (the default) the transistor radio is gone from SARO's control room (no set, no use, no sound, no RECEIVE ONLY card), a printed RADIO QUIET ZONE notice hangs where it stood, the door loop's second step opens the walkie (or the rack's monitor) instead, and the album leaves it out; 0 the radio as in 0.9.208. At once."),
  ECVF_Default);
}

bool S47SaroNoRadio::On()
{
 return S47SaroNoRadioLocal::CvNoRadio.GetValueOnAnyThread() != 0;
}

const TArray<FString>& S47SaroNoRadio::NoticeLines()
{
 // [0] the red band; [1..4] the body; [5] the office (the letterhead Ward's letters use)
 static const TArray<FString> L = {
  TEXT("RADIO QUIET ZONE"),
  TEXT("NO PERSONAL RADIOS, TV SETS"),
  TEXT("OR OTHER ELECTRONIC DEVICES"),
  TEXT("IN THE CONTROL ROOM."),
  TEXT("STATION EQUIPMENT ONLY."),
  TEXT("SARO / OFFICE OF THE DUTY OFFICER"),
 };
 return L;
}

bool S47SaroNoRadio::SelfTest(TArray<FString>& Lines)
{
 bool Ok = true;
 auto Check = [&](bool B, const TCHAR* What) { Ok &= B; Lines.Add(FString::Printf(TEXT("%s / NO-RADIO: %s"), B ? TEXT("PASS") : TEXT("FAIL"), What)); };
 const FString All = FString::Join(NoticeLines(), TEXT(" "));
 const FString Low = All.ToLower();
 Check(NoticeLines().Num() == 6 && All.Contains(TEXT("RADIO QUIET ZONE")) && All.Contains(TEXT("STATION EQUIPMENT ONLY")) && All.Contains(TEXT("PERSONAL RADIOS"))
  && !Low.Contains(TEXT("taken")) && !Low.Contains(TEXT("transmitter")) && !Low.Contains(TEXT("walkie")) && !Low.Contains(TEXT("past this point")),
  TEXT("the notice says the rule (personal radios, TV sets and devices out of the control room, station equipment only) and nothing the walkie or the CB breaks"));
 bool bFits = true;
 for (const FString& L : NoticeLines()) bFits &= !L.IsEmpty() && L.Len() <= 34;
 Check(bFits,TEXT("each of the notice's lines fits its card (34 characters at most)"));
 // the room's "radio" with the switch on (gone) and off (today)
 FS47SaroRoomThings::FFacts F;
 F.bNoRadio = true;
 const bool bGone = FS47SaroRoomThings::PlainLabel(TEXT("radio"), F).IsEmpty() && FS47SaroRoomThings::Owns(TEXT("radio"));
 F.bRadioOn = true;
 const bool bGoneOn = FS47SaroRoomThings::PlainLabel(TEXT("radio"), F).IsEmpty();
 F = FS47SaroRoomThings::FFacts();
 const bool bToday = FS47SaroRoomThings::PlainLabel(TEXT("radio"), F) == TEXT("Turn the radio on");
 Check(bGone && bGoneOn && bToday, TEXT("with s47.saro.NoRadio 1 the room still owns the id \"radio\" (nothing falls through to the Story host) but gives it no prompt, even from an old save with it on; 0 gives today's"));
 Check(FS47SaroRoomThings::RadioWouldPlay(false, false, true) && !FS47SaroRoomThings::RadioWouldPlay(true, false, true) && !FS47SaroRoomThings::RadioWouldPlay(true, false, false)
  && !FS47SaroRoomThings::RadioWouldPlay(false, true, true),
  TEXT("the set's AM hiss plays only with the switch off, the power on and the set on: with the switch on, never"));
 // the album: the control room's list leaves the radio out, the rest of the room stays
 Check(!S47AlbumSubjects::RoomHas(TEXT("radio"), true) && S47AlbumSubjects::RoomHas(TEXT("radio"), false) && S47AlbumSubjects::RoomHas(TEXT("halley"), true)
  && S47AlbumSubjects::RoomHas(TEXT("telex"), true) && S47AlbumSubjects::RoomHas(TEXT("rack"), true),
  TEXT("the album's control room subjects: no radio with the switch on (the Halley poster, the telex and the receivers stay); the radio with it off"));
 // the door loop's second step: still a sound, from something that is there
 using ESrc = FS47DoorLoop::EStepTwo;
 Check(FS47DoorLoop::StepTwoSource(false, false) == ESrc::Radio && FS47DoorLoop::StepTwoSource(false, true) == ESrc::Radio
  && FS47DoorLoop::StepTwoSource(true, true) == ESrc::Walkie && FS47DoorLoop::StepTwoSource(true, false) == ESrc::Rack
  && FS47DoorLoop::ThoughtFor(2, true, 0) != nullptr && !FString(FS47DoorLoop::ThoughtFor(2, true, 0)).ToLower().Contains(TEXT("radio"))
  && !FString(FS47DoorLoop::ThoughtFor(2, true, 1)).ToLower().Contains(TEXT("radio")),
  TEXT("the door loop's second step: the radio with the switch off; with it on the carried walkie opens by itself, or without it the rack's monitor speaker; its thought names no radio"));
 return Ok;
}
