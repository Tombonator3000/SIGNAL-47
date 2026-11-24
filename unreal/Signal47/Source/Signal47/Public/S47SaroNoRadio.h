#pragma once

#include "CoreMinimal.h"

// NO-RADIO-20261125 (Tom, 24 Nov: "The radio must of course be removed... the ban on radios"). A radio observatory keeps radios,
// television sets and other unshielded electronics out of the rooms by its receivers: they leak noise into the band. The KELVORA
// transistor radio on the control room's filing cabinets (S47RetroProps: Kelvora_SaroRadio under room.objs.radio) is gone from SARO:
//  - its set and the export's old set under the same node are hidden (the node room.objs.radio, S47PropFix), with no collision, so
//    the use ray finds nothing; the room answers "radio" with no prompt and does nothing on E (FS47SaroRoomThings, and the old
//    prologue's AS47Story); an old save's radioOn comes back off, so no AM hiss plays from the cabinets;
//  - its typed card "RECEIVE ONLY. OFF DURING CALIBRATION. D." is down (S47PropFix's Note);
//  - in its place on the wall a printed notice of the station (NoticeLines), see S47PropFix's Notice;
//  - what used the set: the door loop's second step (FS47DoorLoop: the radio came on by itself for a few seconds) now opens the
//    carried walkie by itself (its hiss and a crackle on the radio bus), or, without the walkie, the receiver rack's monitor speaker
//    (room.objs.rack, the station's own); the album leaves the radio out of the control room's subjects (S47AlbumSubjects).
//    The diner counter's radio in town, the truck's AM set and the farmhouse radio are not SARO's and stay.
// The notice's words: the station's own rule (the NRAO and NRQZ pattern of the time: personal radios, TV sets and other devices out
// of the receiver rooms), worded so it does not argue with the player's walkie: that is the station's set, and the CB is in the truck.
// It hangs where the radio stood, over the cabinets, so the bare top reads as the rule kept.
//
// s47.saro.NoRadio 1 (the default); 0 puts the radio, its card, its sound and its use back as in 0.9.208 (PROP-FIX-R2), at once.
namespace S47SaroNoRadio
{
 SIGNAL47_API bool On();
 // The notice, top to bottom: the red band's words, then the body's lines, then the office line.
 SIGNAL47_API const TArray<FString>& NoticeLines();
 // Pure: the notice's words (no word the game bans, no rule the walkie breaks), the room's label and use for "radio" with the
 // switch on and off, the album's control room list, the door loop's second step's source.
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
