#include "S47FreeformCases.h"
#include "S47Happenings.h"
#include "S47TextFix.h"
#include "S47CasesWard.h"

namespace
{
 using EC=FS47FreeformCases::ECondition;
 uint32 Mix(uint32 V){V^=V>>16;V*=0x7feb352du;V^=V>>15;V*=0x846ca68bu;return V^(V>>16);}
 bool DatedKey(const FString& Id,const TCHAR* Base)
 {
  if(Id==Base)return true;const FString Prefix=FString(Base)+TEXT(".day");if(!Id.StartsWith(Prefix))return false;
  const FString Suffix=Id.Mid(Prefix.Len());bool Digits=!Suffix.IsEmpty();for(TCHAR C:Suffix)Digits&=C>=TEXT('0')&&C<=TEXT('9');return Digits;
 }
 using ER=FS47FreeformCases::EReply;
 // The first mystery. A burst on the receiver, something at the remote feeder, and three ways to read them. Every reading
 // is deniable and every reading can turn up under any cause, so no text alone gives the cause away.
 const FS47FreeformCases::FMysteryDef SameMinute={
  2,TEXT("Reply: the same minute"),
  {{TEXT("carrier_saro"),TEXT("SARO receiver chart"),{
    TEXT("Receiver chart, the minute of the burst. Three even blocks of hash, eleven seconds on and four off, then nothing. It looks keyed, the way a hand keys a set. A loose connector can do the same."),
    TEXT("Receiver chart, the minute of the burst. The hash rides on mains hum and grows as the station load comes up, then fades. It looks like the line. A generator close by would look much the same."),
    TEXT("Receiver chart, the minute of the burst. The hash rises and falls as slowly as a source crossing the beam, and the reference channel stays flat. It looks as if it came in through the dishes. A drifting gain stage can do the same.")}},
   {TEXT("carrier_feeder"),TEXT("Remote feeder on the county road"),{
    TEXT("Remote feeder, after the burst. Fresh tire tracks on the shoulder and one cut strand in the fence by the panel. A rancher after a stray could have done as much."),
    TEXT("Remote feeder, after the burst. A scorched smell at the panel and a dark streak down the top insulator. They all darken with age."),
    TEXT("Remote feeder, after the burst. No marks at all in the soft dirt around the panel, and the fence wire ticks when you touch it. Dry air does that out here.")}}},
  {{{TEXT("SOCORRO COUNTY SHERIFF\nRE: SARO REMOTE FEEDER\n\nA deputy sat on the county road at the hour you gave. He turned back two men with a pickup and a portable generator, stripping ground wire from the feeder run.\n\nThe co-op sends a spare control fuse with its thanks. It is in your depot."),ER::Spare},
    {TEXT("SOCORRO COUNTY SHERIFF\nRE: SARO REMOTE FEEDER\n\nThe deputy found no one and no tracks worth the name. He did think the top insulator looked burnt and passed that to the co-op, who put it on their list.\n\nIt let go before they got there. Measure the feeder at the service bay."),ER::FeederFault},
    {TEXT("SOCORRO COUNTY SHERIFF\nRE: SARO REMOTE FEEDER\n\nA deputy sat on the county road from midnight. Nobody came, no vehicle, no tracks.\n\nHe says the fence was ticking, and he would rather not make that drive again for this."),ER::None}},
   {{TEXT("CALICHE VALLEY ELECTRIC CO-OP / LINE RECORDS\nRE: SARO FEEDER CALL-OUT\n\nOur crew climbed the pole. The insulators are sound. They did find a cut fence strand and fresh tire tracks at the panel and have told the sheriff.\n\nThe call-out is charged to your station."),ER::CallOut},
    {TEXT("CALICHE VALLEY ELECTRIC CO-OP / LINE RECORDS\nRE: SARO FEEDER CALL-OUT\n\nOur crew found the top insulator cracked and tracking, and replaced it before it failed. No charge.\n\nA spare control fuse for the panel is in your depot."),ER::Spare},
    {TEXT("CALICHE VALLEY ELECTRIC CO-OP / LINE RECORDS\nRE: SARO FEEDER CALL-OUT\n\nOur crew climbed the pole. Insulators sound, line balanced, nothing on the recorder at the hour you gave. We cannot find your fault.\n\nThe call-out is charged to your station."),ER::CallOut}},
   {{TEXT("SARO OPERATIONS / FILE NOTE\nRE: THE SAME MINUTE\n\nFiled as not accounted for, so nobody was sent. Overnight someone took the ground lead off the feeder panel.\n\nThe line is unstable. Measure it at the service bay."),ER::FeederFault},
    {TEXT("SARO OPERATIONS / FILE NOTE\nRE: THE SAME MINUTE\n\nFiled as not accounted for, so nobody was sent. The top insulator on the feeder let go this morning.\n\nThe line is unstable. Measure it at the service bay."),ER::FeederFault},
    {TEXT("SARO OPERATIONS / FILE NOTE\nRE: THE SAME MINUTE\n\nFiled as not accounted for, so nobody was sent. Nothing further has happened.\n\nA rancher on US-60 called the office to ask whether we had noticed anything at that minute. He did not say why."),ER::None}}}
,
  true
 };
 const FS47FreeformCases::FMysteryDef LostTime={
  4,TEXT("Personnel: the lost hours"),
  {{TEXT("lost_clock"),TEXT("The OPS clock"),
    {TEXT("The workstation clock stuck at the hour I lost and then corrected itself in one step, as a counter does when its relay catches up. My watch has never done that."),
     TEXT("The workstation clock put itself right as soon as I logged on. It was the only thing that disagreed with my watch, and my watch is the one I would not swear to."),
     TEXT("The workstation clock and my watch agree now. The log shows nobody on shift for the whole gap and the door contact never opened. Whatever else was going on, the clock kept running.")}},
   {TEXT("lost_ground"),TEXT("Where it happened"),
    {TEXT("At the place itself nothing shows but my own tracks. Going by the sun they are hours older than I remember them being, if the clock I went by was right."),
     TEXT("At the place itself my tracks go in a small circle and stop. It is the kind of track somebody leaves who is not paying attention to where they are walking."),
     TEXT("At the place itself my tracks stop in the open. They do not start again anywhere I could find.")}}},
  {{{TEXT("FIELD SERVICE / ALBUQUERQUE\nRE: SARO STATION CLOCK\n\nWe pulled the timing relay on your report. The contacts were pitted and it was slipping under load.\n\nA spare has gone into your depot. That accounts for the clock. It does not account for your whereabouts, which are not our department."),ER::Spare},
    {TEXT("FIELD SERVICE / ALBUQUERQUE\nRE: SARO STATION CLOCK\n\nWe bench-tested the timing path on your report and it holds to a tenth of a second over a week. We cannot find your fault.\n\nThe call-out is charged to your station."),ER::CallOut},
    {TEXT("FIELD SERVICE / ALBUQUERQUE\nRE: SARO STATION CLOCK\n\nThe timing path holds. The station log for that night is complete and shows no operator for the period you list.\n\nThe call-out is charged to your station."),ER::CallOut}},
   {{TEXT("SOCORRO GENERAL / OUTPATIENT\nRE: REFERRAL\n\nBlood pressure and reflexes unremarkable. Nothing here suggests a lapse. Your own form says the station clock was out.\n\nThe visit is charged to your station."),ER::CallOut},
    {TEXT("SOCORRO GENERAL / OUTPATIENT\nRE: REFERRAL\n\nNight shifts, irregular meals, long drives alone. It happens to people in your line of work. Sleep more and do not drive tired.\n\nNo charge to the station for the first visit."),ER::None},
    {TEXT("SOCORRO GENERAL / OUTPATIENT\nRE: REFERRAL\n\nUnremarkable. There are some small marks you did not mention and could not account for. Probably nothing. Come back if they change.\n\nThe visit is charged to your station."),ER::CallOut}},
   {{TEXT("SARO OPERATIONS / FILE NOTE\nRE: THE LOST HOURS\n\nFiled as not accounted for. Field service has since found the timing relay slipping and charged nothing for it.\n\nThe note stands as you wrote it."),ER::None},
    {TEXT("SARO OPERATIONS / FILE NOTE\nRE: THE LOST HOURS\n\nFiled as not accounted for. Nobody has asked about it. You might see somebody about your sleep."),ER::None},
    {TEXT("SARO OPERATIONS / FILE NOTE\nRE: THE LOST HOURS\n\nFiled as not accounted for. The survey office will let the portable magnetometer go for $25 if you want to look at that ground properly. Nobody here is going to ask why."),ER::None}}}
,
  // Critic round 5: what the player wakes to is not looked into. One trace (the clock at OPS, or the place gone back to in daylight)
  // is what opened the question; a filing counts with both, or with a control (Supported).
  true
 };
 // M7, weeks three and four. Somebody in Caliche gone from their post (FS47Townsfolk): their place in town, and what the station's
 // horizon channel logged toward town that night. No recording tests a person (UnavailableReason): the other place is the control.
 const FS47FreeformCases::FMysteryDef EmptyPost={
  3,TEXT("Reply: the empty post"),
  {{TEXT("post_empty"),TEXT("Their place in Caliche"),{
    TEXT("Their place in town: the till locked and the float gone with the key, the coat hook by the back door empty, the radio switched off at the wall. People who mean to go tidy up first. People who mean to come back do too."),
    TEXT("Their place in town: the door on the latch and two sets of tire tracks in the dust out front, one of them wide, like a county car or bigger. A cigarette end on the step, not a brand anybody here smokes. Plenty of people stop on that street."),
    TEXT("Their place in town: everything where it was left, the phone ringing to nobody, a cup half full on the counter with a skin on it. The clock on the wall has stopped at ten past three. Clocks do stop.")},
    TEXT("not looked at yet. Their place in town, while it still stands as it was left.")},
   {TEXT("post_chart"),TEXT("SARO receiver log, that night"),{
    TEXT("Receiver log, the night they went: nothing on the horizon channel toward town but the town's own lights, steady all night, as on any night. Whatever happened there made no noise the dishes could hear."),
    TEXT("Receiver log, the night they went: a burst of ignition hash on the horizon channel toward town a little after three, then a second one, fainter, going away north. Engines start every night out there."),
    TEXT("Receiver log, the night they went: the horizon channel toward town goes flat for a minute or so after three, as if every light in Caliche had gone out at once. Nobody in town says they did. A relay can drop out the same way.")},
    TEXT("not looked at yet. The receiver log for that night is at the rack in the control room.")}},
  {{{TEXT("SOCORRO COUNTY SHERIFF\nRE: YOUR REPORT, CALICHE\n\nFiled as gone of their own accord. They telephoned the substation from Belen this morning: a sister ill, they said, and they would be back at work in a day or two.\n\nThe county thanks the station for not making a search of it."),ER::None},
    {TEXT("SOCORRO COUNTY SHERIFF\nRE: YOUR REPORT, CALICHE\n\nFiled as gone of their own accord, so nobody was sent. A neighbor has since reported a car on the street that night that nobody in town knows. It has not been found.\n\nWe would have liked to hear of it sooner."),ER::None},
    {TEXT("SOCORRO COUNTY SHERIFF\nRE: YOUR REPORT, CALICHE\n\nFiled as gone of their own accord. No relative has heard from them, no bus or ride out of town had them on it, and their car is where it always is.\n\nThe file stays open. It is not ours to close on your word."),ER::None}},
   {{TEXT("SOCORRO COUNTY SHERIFF\nRE: YOUR REPORT, CALICHE\n\nA deputy drove the county roads for two nights on your report. They had gone to Belen to see a sister, and say so.\n\nThe search is charged to your station."),ER::CallOut},
    {TEXT("SOCORRO COUNTY SHERIFF\nRE: YOUR REPORT, CALICHE\n\nA deputy found the car you describe at the motor court, with a man asleep in it: a relative with a grievance about money. He has been told to leave the county, and they have been driven home.\n\nThank you for a report that gave us something to look for."),ER::None},
    {TEXT("SOCORRO COUNTY SHERIFF\nRE: YOUR REPORT, CALICHE\n\nA deputy sat on the street for two nights. No car came, nobody was seen, and nothing is missing from the place.\n\nThe search is charged to your station. He says he will not do it a third night."),ER::CallOut}},
   {{TEXT("SARO OPERATIONS / FILE NOTE\nRE: THE EMPTY POST\n\nFiled as not accounted for, so nobody was asked. Word in town is that they went to see family in Belen. Nobody here asked further."),ER::None},
    {TEXT("SARO OPERATIONS / FILE NOTE\nRE: THE EMPTY POST\n\nFiled as not accounted for. The county has since had word of a strange car on the street that night. The substation asks that the station call next time, not file it."),ER::None},
    {TEXT("SARO OPERATIONS / FILE NOTE\nRE: THE EMPTY POST\n\nFiled as not accounted for. Nobody in town will say where they were. One of them asked the attendant whether the station had heard anything that night, and did not say why."),ER::None}}},
  true
 };
 // The Socorro Sky Watch's bulletin (FS47Visitors' van) prints a night and a minute, and the receiver has a burst at it. The chart at
 // the rack, and the cairn on the rise where they said to watch from.
 const FS47FreeformCases::FMysteryDef PrintedMinute={
  2,TEXT("Reply: the printed minute"),
  {{TEXT("minute_chart"),TEXT("SARO receiver chart, the minute"),{
    TEXT("Receiver chart, ten to one. Hash in a block that starts on the minute and stops on the minute, the way a hand on a key would. A watch is all it takes to keep an appointment."),
    TEXT("Receiver chart, ten to one. The hash comes up with a step in the mains hum, as a pump or a heater does when something switches it on, and dies away as the load settles. Plenty on that line runs on a clock."),
    TEXT("Receiver chart, ten to one. The hash swells and fades as slowly as something crossing the beam, and the reference channel beside it stays flat. A drifting gain stage can draw the same shape.")},
    TEXT("not looked at yet. The chart at the rack keeps the night.")},
   {TEXT("minute_cairn"),TEXT("The cairn on the rise"),{
    TEXT("At the cairn: tire tracks up the rise and a dozen cigarette ends in a ring, and a length of thin wire tied off at the top stone, cut. Anybody watching the sky would bring a radio."),
    TEXT("At the cairn: nobody's tracks but your own. From the top, a light at the pump house on the county road goes on and off by itself every few minutes. Ranches leave lights on timers."),
    TEXT("At the cairn: the stones restacked, a hand higher than the survey tag says they stood, and no prints in the dust around it. The wind on the rise does not stack rocks. Somebody did, some time.")},
    TEXT("not looked at yet. The cairn on the rise, where the bulletin said to watch from; whatever is there will not last long.")}},
  {{{TEXT("SOUTHWEST RADIO MONITORING OFFICE / ALBUQUERQUE\nRE: SARO REPORT, UNLICENSED CARRIER\n\nOn your report we spoke to the Socorro Sky Watch. One of their members has a transmitter he is not licensed for, and keyed it at the minute in their bulletin to see whether your station would hear it.\n\nHe has been told. The bulletin will not print another minute."),ER::None},
    {TEXT("SOUTHWEST RADIO MONITORING OFFICE / ALBUQUERQUE\nRE: SARO REPORT, UNLICENSED CARRIER\n\nWe found no unlicensed set. The co-op tells us a stock-tank heater on the county line switches on at that hour every night.\n\nThe call-out is charged to your station."),ER::CallOut},
    {TEXT("SOUTHWEST RADIO MONITORING OFFICE / ALBUQUERQUE\nRE: SARO REPORT, UNLICENSED CARRIER\n\nNobody in the Sky Watch owns a transmitter, and nobody keyed anything. Their bulletin had the minute on good authority, they say, and they will not say whose.\n\nThe call-out is charged to your station."),ER::CallOut}},
   {{TEXT("CALICHE VALLEY ELECTRIC CO-OP / LINE RECORDS\nRE: SARO REPORT, A TIMER ON THE LINE\n\nOur crew checked every timer on the county line and found each on its own hours. A rancher on the line says some people with a van sat on the rise that night with a radio.\n\nThe call-out is charged to your station."),ER::CallOut},
    {TEXT("CALICHE VALLEY ELECTRIC CO-OP / LINE RECORDS\nRE: SARO REPORT, A TIMER ON THE LINE\n\nA stock-tank heater at the pump house on the county road, on a timer set for ten to one and arcing as it switched. Replaced. No charge.\n\nA spare control fuse for your panel is in your depot, with our thanks."),ER::Spare},
    {TEXT("CALICHE VALLEY ELECTRIC CO-OP / LINE RECORDS\nRE: SARO REPORT, A TIMER ON THE LINE\n\nNo timer on the line switches at that hour, and our recorder shows nothing at ten to one.\n\nThe call-out is charged to your station."),ER::CallOut}},
   {{TEXT("SARO OPERATIONS / FILE NOTE\nRE: THE PRINTED MINUTE\n\nFiled as not accounted for. The Sky Watch's next bulletin says a member made contact with SARO at the minute they printed, and asks for donations."),ER::None},
    {TEXT("SARO OPERATIONS / FILE NOTE\nRE: THE PRINTED MINUTE\n\nFiled as not accounted for, so nobody was sent. The heater at the pump house on the county road shorted out the next night and took the line with it.\n\nThe line is unstable. Measure it at the service bay."),ER::FeederFault},
    {TEXT("SARO OPERATIONS / FILE NOTE\nRE: THE PRINTED MINUTE\n\nFiled as not accounted for. The Sky Watch wrote to ask whether you heard it. They had the minute from a man who rode with them once, they say, and none of them knows where he got it."),ER::None}}},
  true
 };
 // After a big night the military went over the ground before the player came (FS47Visitors::Cleared): the raked circle, and what the
 // horizon channel logged that morning. No recording tests what they came for.
 const FS47FreeformCases::FMysteryDef RakedGround={
  3,TEXT("Reply: the raked ground"),
  {{TEXT("raked_ground"),TEXT("The raked ground"),{
    TEXT("The raked ground: a wide circle combed smooth, and at its edge a strip of foil and a nylon line cut short. Aircraft drop things. So do weather balloons."),
    TEXT("The raked ground: combed smooth in a wide circle, and outside it the tracks of the two cars and a third set, a truck with a trailer, going off toward the county road. Somebody brought something to carry away."),
    TEXT("The raked ground: combed smooth in a wide circle, and in the middle of it the rake marks go round and round one place and stop short of it, as if whoever held the rake did not want to step there.")},
    TEXT("not looked at yet. The ground they went over, while the rake marks are still in it.")},
   {TEXT("raked_chart"),TEXT("SARO receiver log, that morning"),{
    TEXT("Receiver log, first light: rotor hash on the horizon channel, and under it a beacon tone that steps off a few minutes after six. Aircraft carry beacons, and they are switched off when they are found."),
    TEXT("Receiver log, first light: rotor hash on the horizon channel, then engine noise for an hour, low and heavy, like a truck working in low gear. Trucks work out there every day."),
    TEXT("Receiver log, first light: rotor hash on the horizon channel, and before it, for most of an hour, nothing at all on that bearing: not the wind, not the ranch generators, not the highway. Then the rotors, and everything back.")},
    TEXT("not looked at yet. The receiver log for that morning is at the rack in the control room.")}},
  {{{TEXT("RANGE OFFICE / PUBLIC AFFAIRS\nRE: YOUR INQUIRY\n\nA target drone from the range came down short on the night you give, and a recovery team went out for it at first light. The ground was dressed afterward, as is usual.\n\nThe range thanks the station for its discretion."),ER::None},
    {TEXT("RANGE OFFICE / PUBLIC AFFAIRS\nRE: YOUR INQUIRY\n\nThe range had nothing in the air that night and sent nobody. We have passed your report to the county, and the sheriff writes that he will charge the station for the patrol he sent."),ER::CallOut},
    {TEXT("RANGE OFFICE / PUBLIC AFFAIRS\nRE: YOUR INQUIRY\n\nThe range had nothing in the air that night. We have no record of a recovery at the place you give.\n\nPlease do not inquire further on this matter."),ER::None}},
   {{TEXT("SOCORRO COUNTY SHERIFF\nRE: SARO REPORT, VEHICLES ON STATE LAND\n\nThe vehicles were federal and had a right to be there. The deputy who drove out was turned back at the cattle guard.\n\nThe patrol is charged to your station."),ER::CallOut},
    {TEXT("SOCORRO COUNTY SHERIFF\nRE: SARO REPORT, VEHICLES ON STATE LAND\n\nThe trailer tracks you describe led to a man hauling scrap up the mine track, who had been picking over what was left out there before anyone came. He has been cited. The cars were not his.\n\nThank you for the tracks."),ER::None},
    {TEXT("SOCORRO COUNTY SHERIFF\nRE: SARO REPORT, VEHICLES ON STATE LAND\n\nThe deputy found no trailer, no third vehicle and nothing hauled away. He found the raked circle and did not walk into it.\n\nThe patrol is charged to your station."),ER::CallOut}},
   {{TEXT("SARO OPERATIONS / FILE NOTE\nRE: THE RAKED GROUND\n\nFiled as not accounted for, so nobody was asked. The Ledger prints a rancher's story of a little jet with no pilot, found hung on his fence the same week."),ER::None},
    {TEXT("SARO OPERATIONS / FILE NOTE\nRE: THE RAKED GROUND\n\nFiled as not accounted for. Somebody has been back to the place since with a truck and a trailer, and the raked circle is gone under their tracks."),ER::None},
    {TEXT("SARO OPERATIONS / FILE NOTE\nRE: THE RAKED GROUND\n\nFiled as not accounted for. Nobody has asked about it. The two cars were seen again on the highway two nights later, going north, slowly, with no lights on."),ER::None}}},
  true
 };
 // LOOP-WHOLE-20261109, step 2: OUT ON THE LAND. What the night leaves out on the land, things moved at a place, the trip camera, a car
 // on the road. Its two traces are records of the land itself (the session counts them: one night, then another), never a place
 // with a reading of its own, so nothing here is drawn on screen from Read. Every reply is something an office would write; none
 // says what it was. Senders made up, the sheriff as geography only.
 const FS47FreeformCases::FMysteryDef OutOnTheLand={
  2,TEXT("Reply: out on the land"),
  {{TEXT("land_first_night"),TEXT("The night it opened"),{
    TEXT("The record that opened it. Something out there that a coyote, a dry wind or a loose gate could account for, if you let it."),
    TEXT("The record that opened it. Something out there that a man with a truck and a reason could account for, if you let him."),
    TEXT("The record that opened it. Something out there that nothing you can name accounts for yet.")},
    TEXT("the record the case opened on.")},
   {TEXT("land_other_night"),TEXT("Another night"),{
    TEXT("A record from another night: more of the same, and the same plain reasons would cover it."),
    TEXT("A record from another night: more of the same, at an hour when somebody could have been about."),
    TEXT("A record from another night: more of the same, and no more explained than the first.")},
    TEXT("not kept yet. A record from another night out on the land.")}},
  {{{TEXT("CALICHE VALLEY STOCKMEN'S ASSOCIATION\nRE: YOUR REPORT, THE COUNTY ROAD LEASES\n\nOur brand inspector rode the fence lines on your report. Coyotes have been working the calves since the dry spell set in, and the wind has had two gates off their chains.\n\nPoison bait is out. The association thanks the station."),ER::None},
    {TEXT("CALICHE VALLEY STOCKMEN'S ASSOCIATION\nRE: YOUR REPORT, THE COUNTY ROAD LEASES\n\nOur brand inspector rode out and found coyote sign and nothing to speak of. The same week the sheriff stopped a stock trailer on the county road with somebody else's cattle in it.\n\nNobody asked the station about that."),ER::None},
    {TEXT("CALICHE VALLEY STOCKMEN'S ASSOCIATION\nRE: YOUR REPORT, THE COUNTY ROAD LEASES\n\nOur brand inspector rode out. No coyote sign, no tracks worth the name, and the cattle would not be driven near the place. He did not stay.\n\nThe ride is charged to your station."),ER::CallOut}},
   {{TEXT("SOCORRO COUNTY SHERIFF\nRE: SARO REPORT, PERSONS ON THE LEASES\n\nA deputy sat out two nights on your report. He saw coyotes, a dust devil and nobody else.\n\nThe patrol is charged to your station."),ER::CallOut},
    {TEXT("SOCORRO COUNTY SHERIFF\nRE: SARO REPORT, PERSONS ON THE LEASES\n\nA deputy found fresh tire tracks off the county road and the man who made them, cutting fence for posts and taking what he liked from the places out there. He has been cited.\n\nThank you for a report that gave us somewhere to look."),ER::None},
    {TEXT("SOCORRO COUNTY SHERIFF\nRE: SARO REPORT, PERSONS ON THE LEASES\n\nA deputy sat out two nights. No vehicle came and there were no tracks but your own. The radio in his car went to static twice, at the same hour both nights.\n\nThe patrol is charged to your station. He will not do a third night."),ER::CallOut}},
   {{TEXT("SARO OPERATIONS / FILE NOTE\nRE: OUT ON THE LAND\n\nFiled as not accounted for, so nobody was sent. The Ledger prints a rancher's letter about coyotes on the leases, and a gate the wind took off its chain."),ER::None},
    {TEXT("SARO OPERATIONS / FILE NOTE\nRE: OUT ON THE LAND\n\nFiled as not accounted for, so nobody was sent. The sheriff has since cited a man for cutting fence and hauling things off the leases, the same week."),ER::None},
    {TEXT("SARO OPERATIONS / FILE NOTE\nRE: OUT ON THE LAND\n\nFiled as not accounted for. Nobody has asked about it. A rancher stopped at the gate to ask whether the station had noticed anything on those nights, and drove off before anybody could answer."),ER::None}}},
  true
 };
 // CASES-OPS-20261109: the senders above and below are made up. Real bodies (the observatory at Socorro, the federal radio regulator,
 // the county's electric cooperative) never sign for anything the story invents; the county sheriff stands as geography only.
 const FS47FreeformCases::FCaseDef Defs[FS47FreeformCases::HiveFollowupLine]={
 {
  TEXT("THE REPEATED INTERVAL"),
  TEXT("What produces the extra ticks between 9 and 13 seconds of the pulsar record? Three explanations fit the first original. Each test below predicts a different result for each of them."),
  FS47FreeformCases::EObservable::ExtraTicks,
  {TEXT("Feeder interference"),TEXT("Local intermittent transmitter"),TEXT("Follows the sky source")},
  {TEXT("Feeder"),TEXT("Transmitter"),TEXT("Sky")},
  {{TEXT("Generator power"),EC::Generator,TEXT("Fuel and start the standby generator outside, behind the control room, then record the whole pulsar observation on generator power. One can of fuel runs it for six hours.")},
   {TEXT("Off-source pointing"),EC::OffSource,TEXT("On TRACKING (right PC), point the array as usual; for this test it aims 0.6 degrees beside the pulsar by itself. Record the full observation there.")},
   // Withdrawn (Tom, 13 November; Offered): kept only so that an older save's result reads as it did. Never offered or named.
   {TEXT("Repeat in the same window"),EC::Repeat,TEXT("")}},
  // Generator, OffSource (the withdrawn third column is read only for an older save's result). The two left tell all three apart.
  {{false,true,true},   // feeder-borne ticks vanish on generator power
   {true,true,false},   // the local carrier is neither on the mains nor in the beam
   {true,false,true}},  // a sky-fixed source vanishes off the beam
  {TEXT("CALICHE VALLEY ELECTRIC CO-OP / LINE RECORDS\nRE: SARO RECEIVER INTERFERENCE\n\nMarch 1979: an arcing insulator on the SARO feeder, pole 31-B, produced periodic interference on station receivers until replaced. The pole was noted for recurrent tracking in wet weather.\n\nYour generator comparison has been forwarded to the line crew. A spare control fuse is in your depot."),
   TEXT("SOUTHWEST RADIO MONITORING OFFICE / ALBUQUERQUE\nRE: UNLICENSED INTERMITTENT CARRIER\n\nTwo ranchers near US-60 reported an intermittent carrier in 1984. The source was never located.\n\nYour generator and off-beam records exclude the station's own power and the sky. A portable field logger is approved on loan so the carrier can be recorded from a second site."),
   TEXT("SOUTHWEST RADIO OBSERVATORIES / TIMING DESK\nRE: SARO TIMING SHEET\n\nYour extra pulse group matches no catalogued companion and survives the generator control while vanishing off the beam.\n\nA source fixed on the sky keeps star time; anything on the ground keeps clock time, and your off-beam control is the first check of which this is. A field logger is approved on loan for an independent second site.")},
  TEXT("Records reply: the repeated interval"),TEXT("access.fieldlogger")
 },
 {
  TEXT("DISAGREEING RECORDS"),
  TEXT("Why does the receiver's own counter disagree with the independent counter by about 3.2 seconds? Three explanations fit the retained papers. Each test below predicts a different result for each of them."),
  FS47FreeformCases::EObservable::ClockDelta,
  {TEXT("Receiver timing relay fault"),TEXT("Mains-locked station clock"),TEXT("Someone uses the station at night")},
  {TEXT("Relay"),TEXT("Mains"),TEXT("Someone")},
  {{TEXT("Swap the timing relay"),EC::RelaySwap,TEXT("Have one spare relay when the recording starts; it goes into the receiver timing path and is used up. Spares are in PARTS STORAGE, or buy one at the Caliche gas station.")},
   {TEXT("Generator power"),EC::Generator,TEXT("Fuel and start the standby generator outside, behind the control room, then record the whole observation on generator power, off the mains.")},
   {TEXT("Sealed station"),EC::DoorsSealed,TEXT("Close the south and east outside doors and stay in the control room for the whole recording. Opening either spoils the test.")}},
  // RelaySwap, Generator, DoorsSealed
  {{false,true,true},   // a faulty timing relay is replaced
   {true,false,true},   // a mains-locked clock follows the feeder, not the generator
   {true,true,false}},  // nobody can reach the receiver through shut doors
  {TEXT("FIELD SERVICE / ALBUQUERQUE\nRE: SARO RECEIVER TIMING PATH\n\nTiming relays from the 1983 batch drift when warm. Your swap test isolates the fault exactly as the bulletin describes. Two replacements are in your depot.\n\nThe disagreement is an instrument fault. The original papers remain valid with the offset noted."),
   TEXT("CALICHE VALLEY ELECTRIC CO-OP / FREQUENCY LOG\nRE: SARO CLOCK COMPLAINT\n\nThe feeder frequency sagged on the nights you list. Any clock driven from the mains loses time while the line is loaded.\n\nYour generator records show the offset vanish off the mains. Expect it again whenever the line is loaded."),
   TEXT("SOCORRO COUNTY SHERIFF / NIGHT LOG\nRE: SARO ANNEX\n\nA deputy on the night patrol noted lights in the SARO annex at 02:40 on two nights when the operator was off shift. No forced entry was found and nothing was reported missing.\n\nYour sealed-station recording shows the receiver keeps time when nobody else can reach it. Keep the doors shut at night.")},
  TEXT("Records reply: disagreeing records"),TEXT("access.nightwatch")
 },
 {
  TEXT("VISITORS AROUND THE BASE"),
  TEXT("What is moving around SARO at night? Roof impacts, a figure near the array and marks on the ground are retained as separate observations; they are not yet one cause. Each test below predicts a different result for each explanation."),
  FS47FreeformCases::EObservable::FieldTrace,
  {TEXT("Wind and loose fittings"),TEXT("Local human activity"),TEXT("Unexplained visit")},
  {TEXT("Wind"),TEXT("People"),TEXT("Unexplained")},
  {{TEXT("Secure the roof fitting"),EC::FieldWork,TEXT("Mark and fasten the loose roof plate, then listen from the same reference point on a comparably windy night."),TEXT("impacts continue"),TEXT("impacts stop")},
   {TEXT("Controlled access"),EC::FieldWork,TEXT("Seal the service gate and lay tracking strips before the same observation window; inspect both afterwards."),TEXT("seal broken and a continuous track"),TEXT("seal intact, no continuous track")},
   {TEXT("Two simultaneous sites"),EC::FieldWork,TEXT("Set the second logger's contact pickups at the field post on the east array edge. It compares what shakes there with what shakes on the roof, over one night's window. Inspect it afterwards."),TEXT("simultaneous disturbance at both sites"),TEXT("no simultaneous disturbance"),TEXT("access.fieldlogger")}},
  // Roof, Access, TwoSites (present = Yes)
  {{false,false,false},  // wind: the fastened plate stops it, nobody crosses, only the roof reference moves
   {true,true,false},    // people: impacts continue, the seal is broken, the sequence follows one path
   {true,false,true}},   // unexplained: impacts continue, no crossing, both sites at once
  {TEXT("COUNTY BUILDING INSPECTOR / SOCORRO\nRE: SARO ANNEX ROOF\n\nThe roof plate you fastened was the last unsecured sheet on the 1962 annex. Wind loading on that roof is noted in the 1979 inspection.\n\nNo further action. Your sealed-gate record shows nothing crossing to the station."),
   TEXT("SOCORRO COUNTY SHERIFF\nRE: SARO SERVICE GATE\n\nYour broken seal and the track along the service road match reports of people taking copper and scrap from remote sites this spring.\n\nThe county has it on file. Keep the gate sealed and photograph any vehicle."),
   TEXT("SARO OPERATIONS / FILE NOTE\nRE: VISITORS AROUND THE BASE\n\nThe fastened plate did not stop the impacts and the sealed gate stayed intact.\n\nNo person, vehicle or animal accounts for it. Do not approach it alone.")},
  TEXT("Records reply: visitors around the base"),TEXT("access.visitors")
 },
 {
  TEXT("THE SAME MINUTE"),
  TEXT("A burst of hash crossed the receiver one night, and the remote feeder on the county road may have something to do with it. Whichever you have seen, the other is worth a look: the chart at the rack, or the feeder after midnight, and neither lasts past noon. If the two traces disagree, a test recording can show which one is right; nobody else will tell you. Test recordings show whether the extra ticks come back. File what you think it was: the reply comes the next morning, and acting on the wrong answer has a cost."),
  FS47FreeformCases::EObservable::ExtraTicks,
  {TEXT("Someone at the feeder"),TEXT("A failing line insulator"),TEXT("Not accounted for")},
  {TEXT("Someone"),TEXT("Insulator"),TEXT("Unaccounted")},
  {{TEXT("Generator power"),EC::Generator,TEXT("Fuel and start the standby generator outside, behind the control room, then record the whole pulsar observation on generator power, off the feeder. One can of fuel runs it for six hours.")},
   {TEXT("Off-source pointing"),EC::OffSource,TEXT("On TRACKING (right PC), point the array as usual; for this test it aims 0.6 degrees beside the pulsar by itself. Record the full observation there.")},
   {TEXT("Repeat in the same window"),EC::Repeat,TEXT("")}}, // withdrawn (Tom, 13 November), as on the first case
  // Generator, OffSource (the third column: an older save's result only)
  {{true,true,false},   // a set keyed at the feeder is on the air, not on the mains or in the beam
   {false,true,true},   // what is on the line stays on the line, and off the generator
   {true,false,true}},  // what arrives through the beam goes when the beam moves
  {TEXT(""),TEXT(""),TEXT("")},
  TEXT("Station log: the same minute"),TEXT("access.sameminute"),&SameMinute
 },
 {
  TEXT("THE LOST HOURS"),
  TEXT("There is a stretch of night you cannot account for. The station's clocks say one thing and your memory says nothing at all. It may be the clocks, or you, or neither. Log on at OPS and go back to where it happened; test recordings compare the receiver's counter with the independent one. File what you think it was. The reply comes the next morning, and whichever you file, someone is going to act on it."),
  FS47FreeformCases::EObservable::ClockDelta,
  {TEXT("The station clocks were wrong"),TEXT("A lapse of my own"),TEXT("Not accounted for")},
  {TEXT("Clocks"),TEXT("A lapse"),TEXT("Unaccounted")},
  {{TEXT("Swap the timing relay"),EC::RelaySwap,TEXT("Have one spare relay when the recording starts; it goes into the receiver timing path and is used up. Spares are in PARTS STORAGE, or buy one at the Caliche gas station.")},
   {TEXT("Generator power"),EC::Generator,TEXT("Fuel and start the standby generator outside, behind the control room, then record the whole observation on generator power, off the mains.")},
   {TEXT("Sealed station"),EC::DoorsSealed,TEXT("Close the south and east outside doors and stay in the control room for the whole recording. Opening either spoils the test.")}},
  // RelaySwap, Generator, DoorsSealed
  {{false,true,true},    // a slipping relay: gone with the relay, whatever else is done
   {false,false,false},  // the clocks were never wrong
   {true,true,false}},   // not the clocks and not the power: it keeps time only with nobody else able to reach it
  {TEXT(""),TEXT(""),TEXT("")},
  TEXT("Station log: the lost hours"),TEXT("access.lostHours"),&LostTime
 },
 {
  TEXT("THE EMPTY POST"),
  TEXT("Somebody in Caliche is not at their post, and their place stands as if they had only stepped out. Look at it while it is like that, and look at what the station logged toward town that night: the receiver log is at the rack. No recording here tests a person; both traces will say the same, and neither can be tested further. File what you think it was. The reply comes the next morning, and the county acts on what you file."),
  FS47FreeformCases::EObservable::ClockDelta,
  {TEXT("They left on their own"),TEXT("Somebody came for them"),TEXT("Not accounted for")},
  {TEXT("Left"),TEXT("Somebody"),TEXT("Unaccounted")},
  {{TEXT("Swap the timing relay"),EC::RelaySwap,TEXT("Have one spare relay when the recording starts; it goes into the receiver timing path and is used up. Spares are in PARTS STORAGE, or buy one at the Caliche gas station.")},
   {TEXT("Generator power"),EC::Generator,TEXT("Fuel and start the standby generator outside, behind the control room, then record the whole observation on generator power, off the mains.")},
   {TEXT("Sealed station"),EC::DoorsSealed,TEXT("Close the south and east outside doors and stay in the control room for the whole recording. Opening either spoils the test.")}},
  // Never offered (UnavailableReason): kept separating, as every line's are, for the shared rules.
  {{false,true,true},
   {true,false,true},
   {true,true,false}},
  {TEXT(""),TEXT(""),TEXT("")},
  TEXT("Station log: the empty post"),TEXT("access.emptyPost"),&EmptyPost
 },
 {
  TEXT("THE PRINTED MINUTE"),
  TEXT("The Sky Watch's bulletin gave a night and a minute, and at that minute the receiver chart has a burst on it. Look at the chart at the rack, and at the cairn on the rise where they said to watch from; neither will last long. If the two disagree, a test recording can show which one is right. Test recordings show whether the extra ticks come back. File what you think it was: the reply comes the next morning, and acting on the wrong answer has a cost."),
  FS47FreeformCases::EObservable::ExtraTicks,
  {TEXT("Somebody keying a set on time"),TEXT("A timer on the county line"),TEXT("Not accounted for")},
  {TEXT("Somebody"),TEXT("Timer"),TEXT("Unaccounted")},
  {{TEXT("Generator power"),EC::Generator,TEXT("Fuel and start the standby generator outside, behind the control room, then record the whole pulsar observation on generator power, off the feeder. One can of fuel runs it for six hours.")},
   {TEXT("Off-source pointing"),EC::OffSource,TEXT("On TRACKING (right PC), point the array as usual; for this test it aims 0.6 degrees beside the pulsar by itself. Record the full observation there.")},
   {TEXT("Repeat in the same window"),EC::Repeat,TEXT("")}}, // withdrawn (Tom, 13 November), as on the first case
  // Generator, OffSource (the third column: an older save's result only)
  {{true,true,false},   // a hand on a key is on the air, not on the mains or in the beam
   {false,true,true},   // what switches on the line stays on the line, and off the generator
   {true,false,true}},  // what arrives through the beam goes when the beam moves
  {TEXT(""),TEXT(""),TEXT("")},
  TEXT("Station log: the printed minute"),TEXT("access.printedMinute"),&PrintedMinute
 },
 {
  TEXT("THE RAKED GROUND"),
  TEXT("After a night out on the land somebody came at first light, a helicopter low and two cars at the way in, and went over the ground before you got there. Look at it while the rake marks are still in it, and at what the station heard that morning: the receiver log is at the rack. No recording here tests what they came for; both traces will say the same, and neither can be tested further. File what you think it was. The reply comes the next morning."),
  FS47FreeformCases::EObservable::ClockDelta,
  {TEXT("Something of theirs came down"),TEXT("Somebody cleaning up after themselves"),TEXT("Not accounted for")},
  {TEXT("Theirs"),TEXT("Cleaning up"),TEXT("Unaccounted")},
  {{TEXT("Swap the timing relay"),EC::RelaySwap,TEXT("Have one spare relay when the recording starts; it goes into the receiver timing path and is used up. Spares are in PARTS STORAGE, or buy one at the Caliche gas station.")},
   {TEXT("Generator power"),EC::Generator,TEXT("Fuel and start the standby generator outside, behind the control room, then record the whole observation on generator power, off the mains.")},
   {TEXT("Sealed station"),EC::DoorsSealed,TEXT("Close the south and east outside doors and stay in the control room for the whole recording. Opening either spoils the test.")}},
  // Never offered (UnavailableReason), as for the empty post.
  {{false,true,true},
   {true,false,true},
   {true,true,false}},
  {TEXT(""),TEXT(""),TEXT("")},
  TEXT("Station log: the raked ground"),TEXT("access.rakedGround"),&RakedGround
 },
 {
  // LOOP-WHOLE-20261109, step 2. An assessment: nothing out there can be held still for a control the way the roof plate or the gate
  // can, and nobody will say what it was. The trip camera and magnetometer are controls; a retained field logger comparison is a lead.
  TEXT("OUT ON THE LAND"),
  TEXT("Things happen out on the land at night, and some of them you have kept: on the ground, at a place, on the road. Nothing yet says they have one cause, and nobody is going to tell you whether they do. A control uses the kit you have; when the records disagree they rule nothing out. File what you think it is: the reply comes the next morning, and the county acts on what you file."),
  FS47FreeformCases::EObservable::FieldTrace,
  {TEXT("Animals and weather"),TEXT("People and vehicles"),TEXT("Not accounted for")},
  {TEXT("Animals"),TEXT("People"),TEXT("Unaccounted")},
  {{TEXT("Trip camera overnight"),EC::FieldWork,TEXT("Build the trip camera at the workshop on the east wing bench. Leave it out on the land where the last record was kept, and read it in the morning. What its frames show is the result."),TEXT("the ground lit, or a shape on the frames"),TEXT("nothing on the frames but what lives out here")},
   {TEXT("Magnetometer and the survey"),EC::PointedOut,TEXT("Order the magnetometer from the Western Surplus catalog at the mailbox, take it to a place out on the land and read it there. OPS sets the reading against the county survey sheet for that ground."),TEXT("a reading off the survey sheet"),TEXT("the reading the survey sheet gives")},
   // Older saves can retain this result. The present-day RF logger measures local noise and has no carrier test.
   {TEXT("Field logger that night"),EC::FieldWork,TEXT("Retained control from an older case file. New logger comparisons are kept as leads."),TEXT("a carrier on the tape that night"),TEXT("the tape quiet that night"),TEXT("access.fieldlogger")}},
  // Camera, Needle, Logger (present = Yes)
  {{false,false,false},  // animals and weather: nothing strange on the frames, no iron left on the ground, nothing on the air
   {false,true,true},    // people: no lit ground, but iron dropped or dragged (wire, tools, a vehicle), and a set or an engine on the air
   {true,false,true}},   // not accounted for: the ground lit or a shape, nothing left in the ground, something on the air
  {TEXT(""),TEXT(""),TEXT("")},
  TEXT("Station log: out on the land"),TEXT("access.land"),&OutOnTheLand
 }};
}

const FS47FreeformCases::FCaseDef& FS47FreeformCases::Def(int32 Line)
{
 if(Line!=HiveFollowupLine)return Defs[FMath::Clamp(Line,0,LandLine)];
 // The follow-up uses the same interpretations. Its evidence is a retained new finding, and its receipt
 // never instructs the county to repeat an action on the archived case.
 static const FMysteryDef FollowupReplies=[]
 {
  FMysteryDef Reply={};
  Reply.ReplyTitle=TEXT("Reply: out on the land follow-up");
  for(auto& Row:Reply.Replies)for(FReplyDef& Answer:Row)Answer.Text=S47CaseHonest::FiledTelex();
  return Reply;
 }();
 static const FCaseDef Followup=[]
 {
  FCaseDef Result=Defs[LandLine];
  Result.Title=TEXT("OUT ON THE LAND / FOLLOW-UP");
  Result.Question=TEXT("What accounts for the new finding? Review what you brought in and file your own report.");
  Result.TelexTitle=TEXT("Station log: out on the land follow-up");
  Result.Access=nullptr;
  Result.Mystery=&FollowupReplies;
  return Result;
 }();
 return Followup;
}
int32 FS47FreeformCases::LineForFinding(const FString& Id)
{
 for(int32 Line=0;Line<HiveFollowupLine;++Line)if(const auto* Y=Defs[Line].Mystery)for(const auto& Clue:Y->Clues)if(DatedKey(Id,Clue.Finding))return Line;
 if(Id==TEXT("pulse-review")||DatedKey(Id,TEXT("extra_pulse")))return 0;
 if(DatedKey(Id,TEXT("time_disagreement"))||DatedKey(Id,TEXT("duplicate_print"))||DatedKey(Id,TEXT("unsigned_telex")))return 1;
 if(DatedKey(Id,TEXT("roof_steps"))||DatedKey(Id,TEXT("observer"))||DatedKey(Id,TEXT("landing_trace")))return 2;
 // PT-FEEDER-20261109: what lights leave at a place out there (FS47FarmSite: the arrival record, the marks, their daylight look and a
 // visit at them) is a lead on the land. The farm's own marks (farm_trace) share the station's ground and stay with the visitors.
 if(Id.StartsWith(TEXT("lights_trace_")))return LandLine;
 // Around the base: the station, its doors and rooms, the farm that shares its ground, a taking.
 // T16-17 (→ M1): the old house's two things (FS47Places: the back room by daylight, and a needle there that will not settle) are
 // the farm's, so the visitors', not the land's.
 if((Id.StartsWith(TEXT("place_kitchen_"))||Id.StartsWith(TEXT("place_backroom_")))&&Id.Contains(TEXT("_unsettled_d")))return 2;
 if(Id.Contains(TEXT("_daylight_d"))||Id.StartsWith(TEXT("taken-"))||Id.EndsWith(TEXT("_visit"))||Id.StartsWith(TEXT("peek-"))||Id.StartsWith(TEXT("flood-room-"))||Id.StartsWith(TEXT("door-visit-"))||Id.StartsWith(TEXT("door-marks-")))return 2;
 // LOOP-WHOLE-20261109, step 2: out on the land. What the night's events leave there (FS47Happenings), a thing moved at a place, the
 // trip camera, a car on the road, Saucer Rock by the hour after midnight (FS47Places). Leads, not yet one cause.
 if(FS47Happenings::IsNightFinding(Id)||Id.Contains(TEXT("_moved_d"))||Id.StartsWith(TEXT("tripcam_d"))||Id.StartsWith(TEXT("roadcar_b"))||(Id.StartsWith(TEXT("place_"))&&Id.Contains(TEXT("_night"))&&(Id.EndsWith(TEXT("_t2"))||Id.EndsWith(TEXT("_t3")))))return LandLine;
 // LOOP-3-20261109: what comes home from out there as a question (the same minute on the array, FS47FreeformSession::AskSameMinute)
 // and a needle that will not settle where something happened in the last two nights (FS47Places::Use, LOOP-4).
 if(Id.StartsWith(TEXT("minute_yes_"))||Id.StartsWith(TEXT("minute_no_"))||(Id.StartsWith(TEXT("place_"))&&Id.Contains(TEXT("_unsettled_d"))))return LandLine;
 // T16-17 (→ M1, "the places are reading stations"): the trace a place shows by day (FS47Places::DayTrace, kept as place_trace_dN) was
 // read and filed under nothing; it is what the night left out there, a lead like the rest.
 if(Id.StartsWith(TEXT("place_trace_d")))return LandLine;
 // WEEKLY-CASE-20261109: what the week's case leaves (S47WeekCase), a lead out on the land; never a night record (FS47Happenings).
 if(Id.StartsWith(TEXT("weekcase_")))return LandLine;
 // D48-20261110: the balloon's instrument box taken while lights were seen over that ground (FS47Balloon): the plain thing that would
 // account for them, a lead on the land like the others; never a result, never proof.
 if(Id.StartsWith(TEXT("balloon_lights_d")))return LandLine;
 // Critics, 10 Nov: the line recorder's strip from a night the generator carried (S47FreeformDirector) was filed under no question at
 // all, so starting the generator paid nothing. A light over the valley that takes the mains is a lead on the land.
 if(DatedKey(Id,TEXT("mains-ride")))return LandLine;
 // T16-17 (→ M3/M7): Reyes's page in the windmill's pump housing (FS47Predecessor, S47PredecessorBook.cpp): the vane turned again in
 // April and wired new, by somebody who leaves no ladder marks. A lead on the land like a thing moved at a place; never a result.
 if(Id==TEXT("reyes_book_windmill"))return LandLine;
 // ROOM6-FREEFORM-20261122 (A9): Reyes's cards on the wall of room 6 (FS47Predecessor, S47PredecessorRoom6.cpp): three bearings to the
 // rise and the array's own after two. A lead on the land as the windmill's page is; the room's other traces are Reyes's April.
 if(Id==TEXT("reyes_r6_wall"))return LandLine;
 if(IsLoggerComparison(Id))return LandLine;
 return -1;
}
bool FS47FreeformCases::IsLoggerComparison(const FString& Id)
{
 constexpr TCHAR Prefix[]=TEXT("fieldlogger01.tape");
 constexpr int32 PrefixLength=UE_ARRAY_COUNT(Prefix)-1;
 if(!Id.StartsWith(Prefix,ESearchCase::CaseSensitive)||Id.Len()<=PrefixLength)return false;
 for(int32 I=PrefixLength;I<Id.Len();++I)if(Id[I]<'0'||Id[I]>'9')return false;
 return true;
}
bool FS47FreeformCases::IsCaseRecord(const FString& Key)
{
 return Key.Len()>5&&Key.StartsWith(TEXT("case"),ESearchCase::CaseSensitive)&&FChar::IsDigit(Key[4]);
}
int32 FS47FreeformCases::LineForObservation(const FString& Event)
{
 if(Event==TEXT("alderete_signal"))return LandLine; // MISSION-ALDERETE-20261115: the light at the Alderete place is out on the land
 return Event==TEXT("roof_steps")||Event==TEXT("observer")||Event==TEXT("landing_trace")||Event==TEXT("feeder_presence")||Event==TEXT("array_presence")?2:-1;
}
bool FS47FreeformCases::AddLead(int32 Line,const FString& ObservationId,int32 Day,double DayClock)
{
 if(!Cases.IsValidIndex(Line)||ObservationId.IsEmpty()||ObservationId.Len()>160)return false;
 FCase& C=Cases[Line];if(C.Leads.Contains(ObservationId)){if(C.bOpen)C.LastLeadDay=FMath::Max(C.LastLeadDay,FMath::Clamp(Day,0,36500));return false;}
 const bool Opened=Open(Line,Day,DayClock);
 if(!C.bOpen)return false;
 // LOOP-WHOLE-20261109: at the cap the oldest folds into a count the case board shows; the newest is always kept. Nothing is thrown
 // away without a word, and every lead is a record in the notebook whatever the list holds.
 if(C.Leads.Num()>=LeadCap(Line)){C.Leads.RemoveAt(0);++C.FoldedLeads;}
 C.Leads.Add(ObservationId);C.LastLeadDay=FMath::Max(C.LastLeadDay,FMath::Clamp(Day,0,36500));
 (void)Opened;return true;
}
int32 FS47FreeformCases::Seeded(int32 Seed,int32 Line){return int32(Mix(uint32(Seed)^Mix(0x43415345u+uint32(Line)))%uint32(CauseCount));}
bool FS47FreeformCases::PresentFor(int32 Line,int32 Cause,int32 Test)
{
 if(Line<0||Line>=CaseCount||Cause<0||Cause>=CauseCount||Test<0||Test>=TestCount)return true;return Def(Line).Present[Cause][Test];
}
bool FS47FreeformCases::Offered(int32 Line,int32 Test)
{
 return Line!=HiveFollowupLine&&Test>=0&&Test<TestCount&&Def(Line).Tests[Test].Condition!=ECondition::Repeat&&(Line!=LandLine||Test!=LandLogger);
}
FString FS47FreeformCases::UnavailableReason(int32 Line,int32 Test,bool bSecondLogger)
{
 if(Line==LandLine&&Test==LandLogger)return TEXT("The logger measures local electrical noise. Its SARO comparison goes into OUT ON THE LAND as a lead. Choose a camera or magnetometer control on CASE BOARD.");
 // Tom, 13 November: a withdrawn test is refused everywhere; the board never shows it (nor this), so the words are only a guard.
 if(!Offered(Line,Test))return TEXT("Choose another control on CASE BOARD.");
 // M7: what has gone from a post in town, or what was raked over out on the land, is not on any recording the station can make.
 if(Line==PostLine||Line==RakedLine)return TEXT("No station recording tests this. The control is the other place: look at both, then file.");
 return Line==2&&Test==2&&!bSecondLogger?TEXT("Two-site contact recording is unavailable: the loan field logger measures local RF interference, not roof sounds. A paired contact recorder is not available. Choose the roof or gate control on CASE BOARD."):FString();
}
void FS47FreeformCases::Reset(int32 Seed)
{
 Cases.SetNum(CaseCount);Access.Reset();CaseSeed=Seed;bBeforeLand=false;bBeforePieces=false;
 for(int32 I=0;I<CaseCount;++I){Cases[I]=FCase();Cases[I].Truth=Seeded(Seed,I);}
}
void FS47FreeformCases::Load(const S47J::FObj& Saved,int32 Seed)
{
 Reset(Seed);if(!Saved||S47J::Int(Saved,TEXT("v"))!=1)return;
 // review 24 Nov: a save from before the pieces has no "pieceRules"; the traces its open questions kept are then pieces brought (below)
 bBeforePieces=!Saved->HasField(TEXT("pieceRules"));
 for(const FString& A:S47J::Strs(Saved,TEXT("access")))if(!A.IsEmpty()&&A.Len()<64)Access.Add(A);
 const auto List=S47J::Arr(Saved,TEXT("cases"));
 for(int32 I=0;I<FMath::Min(CaseCount,List.Num());++I)
 {
  if(!List[I]||List[I]->Type!=EJson::Object)continue;const auto O=List[I]->AsObject();FCase& C=Cases[I];
  C.bOpen=S47J::Bool(O,TEXT("open"));C.bConcluded=C.bOpen&&S47J::Bool(O,TEXT("concluded"));
  C.Hunch=FMath::Clamp(S47J::Int(O,TEXT("hunch"),-1),-1,CauseCount-1);
  C.OpenDay=FMath::Clamp(S47J::Int(O,TEXT("openDay")),0,36500);
  const double Clock=S47J::Num(O,TEXT("openClock"));C.OpenClock=FMath::IsFinite(Clock)?FMath::Clamp(Clock,0.,86399.):0;
  // Older saves have no reference: the window goes from the opening, as it always did.
  const int32 Ref=S47J::Int(O,TEXT("refDay"));const double RefAt=S47J::Num(O,TEXT("refClock"));
  if(Ref>0&&FMath::IsFinite(RefAt)){C.RefDay=FMath::Clamp(Ref,1,36500);C.RefClock=FMath::Clamp(RefAt,0.,86399.);}else{C.RefDay=C.OpenDay;C.RefClock=C.OpenClock;}
  C.Planned=FMath::Clamp(S47J::Int(O,TEXT("planned"),-1),-1,TestCount-1);C.PlannedJob=C.Planned>=0?S47J::Str(O,TEXT("plannedJob")):FString();
  if(C.PlannedJob.IsEmpty())C.Planned=-1;
  // Tom, 13 November: a plan for the withdrawn repeat goes, without a word; its job goes with it (FS47FreeformSession::Begin).
  if(C.Planned>=0&&!Offered(I,C.Planned)){C.Planned=-1;C.PlannedJob.Empty();}
  C.Conclusion=C.bConcluded?FMath::Clamp(S47J::Int(O,TEXT("conclusion"),-1),-1,CauseCount-1):-1;
  C.ValidTests=FMath::Clamp(S47J::Int(O,TEXT("validTests")),0,1000);
  // PLAN-CHECK-5 / P3: the day's pointed-out place (an older save has none)
  C.Pointed=C.bOpen&&!C.bConcluded?S47J::Str(O,TEXT("pointed")).Left(64):FString();C.PointedDay=C.Pointed.IsEmpty()?0:FMath::Clamp(S47J::Int(O,TEXT("pointedDay")),0,36500);
  // Older saves have neither: no assessment could have been filed in them.
  C.ConcludeDay=C.bConcluded?FMath::Clamp(S47J::Int(O,TEXT("concludeDay")),0,36500):0;C.bReplied=C.bConcluded&&S47J::Bool(O,TEXT("replied"));
  // The cause is never trusted from disk: it is a pure function of the session seed,
  // but retained observations are evidence, not recomputed answers from the hidden cause.
  const auto R=S47J::Arr(O,TEXT("results"));
  for(int32 T=0;T<FMath::Min(TestCount,R.Num());++T)if(R[T]&&R[T]->Type==EJson::Object)
  {
   const auto X=R[T]->AsObject();auto& Out=C.Results[T];Out.bDone=S47J::Bool(X,TEXT("done"));
   Out.Day=FMath::Clamp(S47J::Int(X,TEXT("day")),0,36500);Out.bPresent=Out.bDone&&S47J::Bool(X,TEXT("present"),PresentFor(I,C.Truth,T));
  }
  // D48-20261110: older saves have neither. The hidden cause is never ruled out by a match, whatever the file says.
  C.RefTries=C.bOpen?FMath::Clamp(S47J::Int(O,TEXT("refTries")),0,RefTriesMax):0;C.RefRuled=C.bOpen&&I==0?(S47J::Int(O,TEXT("refRuled"))&((1<<CauseCount)-1)&~(1<<C.Truth)):0;
  C.FoldedLeads=FMath::Clamp(S47J::Int(O,TEXT("folded")),0,100000);C.LastLeadDay=C.bOpen?FMath::Clamp(S47J::Int(O,TEXT("lastLeadDay")),0,36500):0;
  for(const FString& L:S47J::Strs(O,TEXT("leads")))if(!L.IsEmpty()&&L.Len()<=160&&!C.Leads.Contains(L)){if(C.Leads.Num()>=LeadCap(I)){C.Leads.RemoveAt(0);++C.FoldedLeads;}C.Leads.Add(L);}
  // CASES-WARD-20261124: the pieces brought to the question (s47.loop.SimpleCases); none in an older save
  {
   const TArray<FString> Ids=S47J::Strs(O,TEXT("pieces")),Said=S47J::Strs(O,TEXT("pieceSaid"));
   for(int32 P=0;P<Ids.Num()&&C.Pieces.Num()<64;++P)if(!Ids[P].IsEmpty()&&Ids[P].Len()<=160&&!C.Pieces.Contains(Ids[P])){C.Pieces.Add(Ids[P]);C.PieceSaid.Add(Said.IsValidIndex(P)?Said[P].Left(200):FString());}
   C.LandPieces=FMath::Clamp(S47J::Int(O,TEXT("landPieces")),0,C.Pieces.Num());C.bByPieces=C.bConcluded&&S47J::Bool(O,TEXT("byPieces"));
   // CASE-HONEST-20261203: none of these in a save made before it, or with s47.case.Honest at 0
   C.GoodPieces=FMath::Clamp(S47J::Int(O,TEXT("goodPieces")),0,C.Pieces.Num());
   C.bHive=(I==LandLine||I==HiveFollowupLine)&&C.bOpen&&S47J::Bool(O,TEXT("hive"));C.bWardSaid=C.bHive&&S47J::Bool(O,TEXT("wardSaid"));
   if(I==HiveFollowupLine&&C.bHive)C.Truth=LandUnaccounted;
  }
  if(C.bConcluded&&C.Conclusion<0)C.bConcluded=false;
  // CASES-OPS-20261109: a save from before the visitors' lock was fixed can hold results that contradict all three explanations
  // (the hidden cause moved after a result was kept). The latest result goes, one at a time, until one explanation survives them:
  // that test can be run again. The count of valid tests stands; the work was done.
  // (The land's records may disagree: that rules nothing out, Excluded, and nothing goes.)
  for(int32 Guard=0;Guard<TestCount&&!C.bConcluded&&I!=LandLine;++Guard)
  {
   bool bAny=false;
   for(int32 Cause=0;Cause<CauseCount&&!bAny;++Cause){bool bFits=true;for(int32 T=0;T<TestCount;++T)bFits&=!C.Results[T].bDone||PresentFor(I,Cause,T)==C.Results[T].bPresent;bAny|=bFits;}
   if(bAny)break;
   int32 Latest=-1;for(int32 T=0;T<TestCount;++T)if(C.Results[T].bDone&&(Latest<0||C.Results[T].Day>=C.Results[Latest].Day))Latest=T;
   if(Latest<0)break;
   C.Results[Latest]=FResult();if(C.Planned==Latest){C.Planned=-1;C.PlannedJob.Empty();}
  }
 }
 // LOOP-WHOLE-20261109: a save from before the land had its own line (fewer lines than now) kept the land's leads under the visitors.
 // They move, once, here; a save that has the land's line has nothing to move. The land's hidden cause follows its kept records.
 bBeforeLand=List.Num()<=LandLine;
 if(bBeforeLand)MoveLandLeads();
 FollowLand();
 // A saved conclusion must still be supported by its retained tests.
 // An assessment needs only not to contradict them.
 for(int32 I=0;I<Cases.Num();++I)if(Cases[I].bConcluded&&!Cases[I].bByPieces&&(Excluded(I,Cases[I].Conclusion)||(!Def(I).Mystery&&Remaining(I)!=1))){Cases[I].bConcluded=false;Cases[I].Conclusion=-1;Cases[I].ConcludeDay=0;Cases[I].bReplied=false;}
}
S47J::FObj FS47FreeformCases::Save() const
{
 auto O=S47J::New();S47J::Set(O,TEXT("v"),1);S47J::Set(O,TEXT("pieceRules"),1); // review 24 Nov: pieces kept by this save itself (Load)
 TArray<FString> A=Access.Array();A.Sort();S47J::Set(O,TEXT("access"),A);
 TArray<TSharedPtr<FJsonValue>> List;
 for(const FCase& C:Cases)
 {
  auto X=S47J::New();S47J::Set(X,TEXT("open"),C.bOpen);S47J::Set(X,TEXT("concluded"),C.bConcluded);S47J::Set(X,TEXT("openDay"),C.OpenDay);S47J::Set(X,TEXT("openClock"),C.OpenClock);
  S47J::Set(X,TEXT("hunch"),C.Hunch);S47J::Set(X,TEXT("planned"),C.Planned);S47J::Set(X,TEXT("plannedJob"),C.PlannedJob);S47J::Set(X,TEXT("conclusion"),C.Conclusion);S47J::Set(X,TEXT("validTests"),C.ValidTests);
  TArray<TSharedPtr<FJsonValue>> R;
  for(const FResult& Res:C.Results){auto Y=S47J::New();S47J::Set(Y,TEXT("done"),Res.bDone);S47J::Set(Y,TEXT("present"),Res.bPresent);S47J::Set(Y,TEXT("day"),Res.Day);R.Add(MakeShared<FJsonValueObject>(Y));}
  S47J::Set(X,TEXT("leads"),C.Leads);
  if(C.ConcludeDay>0)S47J::Set(X,TEXT("concludeDay"),C.ConcludeDay);
  if(C.bOpen&&(C.RefDay!=C.OpenDay||C.RefClock!=C.OpenClock)){S47J::Set(X,TEXT("refDay"),C.RefDay);S47J::Set(X,TEXT("refClock"),C.RefClock);}
  if(C.bReplied)S47J::Set(X,TEXT("replied"),true);
  if(!C.Pointed.IsEmpty()){S47J::Set(X,TEXT("pointed"),C.Pointed);S47J::Set(X,TEXT("pointedDay"),C.PointedDay);} // PLAN-CHECK-5 / P3
  if(C.FoldedLeads>0)S47J::Set(X,TEXT("folded"),C.FoldedLeads);
  if(C.RefTries>0)S47J::Set(X,TEXT("refTries"),C.RefTries);if(C.RefRuled!=0)S47J::Set(X,TEXT("refRuled"),C.RefRuled);
  if(C.bOpen&&C.LastLeadDay>0)S47J::Set(X,TEXT("lastLeadDay"),C.LastLeadDay);
  if(!C.Pieces.IsEmpty()){S47J::Set(X,TEXT("pieces"),C.Pieces);S47J::Set(X,TEXT("pieceSaid"),C.PieceSaid);if(C.LandPieces>0)S47J::Set(X,TEXT("landPieces"),C.LandPieces);}
  if(C.bByPieces)S47J::Set(X,TEXT("byPieces"),true);
  if(C.GoodPieces>0)S47J::Set(X,TEXT("goodPieces"),C.GoodPieces); // CASE-HONEST-20261203
  if(C.bHive){S47J::Set(X,TEXT("hive"),true);if(C.bWardSaid)S47J::Set(X,TEXT("wardSaid"),true);}
  X->SetArrayField(TEXT("results"),R);List.Add(MakeShared<FJsonValueObject>(X));
 }
 O->SetArrayField(TEXT("cases"),List);return O;
}
void FS47FreeformCases::MoveLandLeads()
{
 if(!Cases.IsValidIndex(LandLine))return;FCase& V=Cases[2];FCase& L=Cases[LandLine];
 // Only leads move: they are what was seen, never what a result, a conclusion, a payment or Dr. Ward's review rests on.
 TArray<FString> Moving;for(const FString& Id:V.Leads)if(LineForFinding(Id)==LandLine)Moving.Add(Id);
 if(Moving.IsEmpty())return;
 if(!L.bOpen){L.bOpen=true;L.OpenDay=FMath::Max(1,V.OpenDay);L.OpenClock=V.OpenClock;L.RefDay=L.OpenDay;L.RefClock=L.OpenClock;}
 for(const FString& Id:Moving){V.Leads.Remove(Id);if(!L.Leads.Contains(Id)){if(L.Leads.Num()>=LeadCap(LandLine)){L.Leads.RemoveAt(0);++L.FoldedLeads;}L.Leads.Add(Id);}}
 L.LastLeadDay=FMath::Max(L.LastLeadDay,L.OpenDay);
 // Opened by nothing but the land, and nothing done in it since: the visitors' case closes again, untouched. The session opens it
 // once more for any record that is the base's own (FS47FreeformSession::Begin), as an older save's cases always were.
 bool bWork=V.bConcluded||V.Planned>=0||V.ValidTests>0||V.Hunch>=0||!V.Leads.IsEmpty()||V.FoldedLeads>0;
 for(const FResult& R:V.Results)bWork|=R.bDone;
 if(!bWork){V=FCase();V.Truth=Seeded(CaseSeed,2);}
}
void FS47FreeformCases::FollowLand()
{
 if(!Cases.IsValidIndex(LandLine))return;FCase& C=Cases[LandLine];
 // The trip camera's frames are the world's, not drawn from the cause: the cause goes to the first one, from the seed's own, that
 // every kept record agrees with, so that the other controls and the reply follow what was seen. A pure function of the seed and
 // the results, so a Continue finds the same. When no cause fits them all the records disagree, and it stays the seed's.
 const int32 Own=Seeded(CaseSeed,LandLine);
 // CASE-HONEST-20261203 (MarkHive): a piece from the Hive's act holds it at "not accounted for" while every kept record agrees
 if(HiveRules(C))
 {
  bool bFits=true;for(int32 T=0;T<TestCount;++T)bFits&=!C.Results[T].bDone||PresentFor(LandLine,LandUnaccounted,T)==C.Results[T].bPresent;
  if(bFits){C.Truth=LandUnaccounted;return;}
 }
 // (LOOP-3-20261109: with animals and weather struck by the same minute on the array, the cause is first looked for among the others)
 for(int32 Pass=C.bBeyondWind?0:1;Pass<2;++Pass)for(int32 K=0;K<CauseCount;++K)
 {
  const int32 Cause=(Own+K)%CauseCount;bool bFits=Pass==1||Cause!=0;
  for(int32 T=0;T<TestCount;++T)bFits&=!C.Results[T].bDone||PresentFor(LandLine,Cause,T)==C.Results[T].bPresent;
  if(bFits){C.Truth=Cause;return;}
 }
 C.Truth=Own;
}
bool FS47FreeformCases::Open(int32 Line,int32 Day,double DayClock)
{
 if(!Cases.IsValidIndex(Line)||Cases[Line].bOpen||Day<1||!FMath::IsFinite(DayClock))return false;
 FCase& C=Cases[Line];C.bOpen=true;C.OpenDay=Day;C.OpenClock=FMath::Clamp(FMath::Fmod(FMath::Max(0.,DayClock),86400.),0.,86399.);
 C.RefDay=C.OpenDay;C.RefClock=C.OpenClock;return true;
}
void FS47FreeformCases::SetReference(int32 Line,int32 Day,double DayClock)
{
 if(!Cases.IsValidIndex(Line)||!Cases[Line].bOpen||Cases[Line].bConcluded||Day<1||!FMath::IsFinite(DayClock))return;
 FCase& C=Cases[Line];for(const FResult& R:C.Results)if(R.bDone)return;
 C.RefDay=FMath::Min(Day,C.OpenDay);C.RefClock=FMath::Clamp(FMath::Fmod(FMath::Max(0.,DayClock),86400.),0.,86399.);
}
bool FS47FreeformCases::SetHunch(int32 Line,int32 Cause)
{
 if(!Cases.IsValidIndex(Line)||!Cases[Line].bOpen||Cases[Line].bConcluded||Cause < -1||Cause>=CauseCount)return false;
 Cases[Line].Hunch=Cause;return true;
}
bool FS47FreeformCases::Plan(int32 Line,int32 Test,const FString& JobId)
{
 if(!Cases.IsValidIndex(Line)||JobId.IsEmpty()||!Offered(Line,Test))return false;FCase& C=Cases[Line];
 if(!C.bOpen||C.bConcluded||C.Planned>=0||C.Results[Test].bDone||Remaining(Line)<=1)return false;
 C.Planned=Test;C.PlannedJob=JobId;return true;
}
bool FS47FreeformCases::SetPointed(int32 Line,const FString& Place,int32 Day)
{
 if(!Cases.IsValidIndex(Line)||!Cases[Line].bOpen||Cases[Line].bConcluded)return false;
 FCase& C=Cases[Line];C.Pointed=Place.Left(64);C.PointedDay=FMath::Clamp(Day,0,36500);return true; // (an empty place keeps its day: none today)
}
void FS47FreeformCases::CancelPlan(int32 Line){if(Cases.IsValidIndex(Line)){Cases[Line].Planned=-1;Cases[Line].PlannedJob.Empty();}}
bool FS47FreeformCases::Record(int32 Line,int32 Test,int32 Day,bool bValid,bool bPresent,bool& bFirstValid)
{
 bFirstValid=false;if(!Cases.IsValidIndex(Line))return false;FCase& C=Cases[Line];
 if(!C.bOpen||C.bConcluded||C.Planned!=Test||Test<0)return false;
 C.Planned=-1;C.PlannedJob.Empty();
 if(!bValid)return true; // the plan is released so the test can be repeated properly
 C.Results[Test].bDone=true;C.Results[Test].bPresent=bPresent;C.Results[Test].Day=Day;
 if(Line==LandLine)FollowLand();
 bFirstValid=ValidTestsTotal()==0;++C.ValidTests;return true;
}
int32 FS47FreeformCases::ValidTestsTotal() const{int32 N=0;for(const FCase& C:Cases)N+=C.ValidTests;return N;}
bool FS47FreeformCases::Excluded(int32 Line,int32 Cause) const
{
 const FCase* C=Get(Line);if(!C)return false;
 if(Cause>=0&&Cause<CauseCount&&(C->RefRuled&(1<<Cause))!=0)return true; // D48-20261110: a matched reference sound
 const auto ByTests=[&](int32 Which){for(int32 T=0;T<TestCount;++T)if(C->Results[T].bDone&&PresentFor(Line,Which,T)!=C->Results[T].bPresent)return true;return false;};
 // LOOP-WHOLE-20261109: the land's records can disagree (the trip camera's frames are the world's own); when every explanation is
 // contradicted by one of them, they rule none out.
 if(ByTests(Cause))
 {
  if(Line!=LandLine)return true;
  for(int32 Other=0;Other<CauseCount;++Other)if(!ByTests(Other))return true;
  return false;
 }
 // Unless the retained tests have already closed everything else: no case ends with nothing left to conclude.
 if(C->bBeyondWind&&Cause==0)for(int32 Other=1;Other<CauseCount;++Other)if(!ByTests(Other))return true;
 return false;
}
FS47FreeformCases::EMatch FS47FreeformCases::MarkReference(int32 Line,int32 FeederCause)
{
 // D48-20261110: line 0 only, while it is open and not concluded.
 if(Line!=0||!Cases.IsValidIndex(Line))return EMatch::Closed;
 FCase& C=Cases[Line];if(!C.bOpen||C.bConcluded||C.RefTries>=RefTriesMax)return EMatch::Closed;
 ++C.RefTries;
 if(FeederCause<0||FeederCause>=SkyCause||FeederCause!=C.Truth)return EMatch::NoMatch;
 C.RefRuled|=1<<SkyCause;return EMatch::Matched; // the hidden cause (0 or 1) is never the one struck
}
int32 FS47FreeformCases::RefTriesLeft(int32 Line) const{const FCase* C=Get(Line);return C&&C->bOpen&&!C->bConcluded&&Line==0?FMath::Max(0,RefTriesMax-C->RefTries):0;}
bool FS47FreeformCases::FollowCause(int32 Line,int32 Cause)
{
 if(!Cases.IsValidIndex(Line)||Cause<0||Cause>=CauseCount||Cases[Line].bConcluded)return false;
 FCase& C=Cases[Line];
 if(C.Truth==Cause)return true;
 for(const FResult& R:C.Results)if(R.bDone)return false;
 C.Truth=Cause;C.RefRuled&=~(1<<Cause);return true;
}
void FS47FreeformCases::RuleOutWind(int32 Line)
{
 // LOOP-3-20261109: OUT ON THE LAND strikes its first explanation (animals and weather) the same way, when the array had something in
 // the same minute as a record out there (FS47FreeformSession::AskSameMinute); its hidden cause follows its records (FollowLand).
 if((Line!=2&&Line!=LandLine)||!Cases.IsValidIndex(Line)||Cases[Line].bConcluded)return;
 FCase& C=Cases[Line];C.bBeyondWind=true;
 if(Line==LandLine){FollowLand();return;}
 // The hidden cause follows: what the tests go on to show has to be able to end somewhere else. But a retained result is never
 // contradicted after the fact (CASES-OPS-20261109, the lock): the cause moves only to one that every result already kept agrees
 // with, the unexplained first. With none such it stays the wind, and the tests kept have already closed the other two, so the
 // wind is left as the one explanation to conclude (Excluded) and no further test is planned (Plan).
 if(C.Truth!=0)return;
 for(const int32 Cause:{2,1})
 {
  bool bFits=true;for(int32 T=0;T<TestCount;++T)bFits&=!C.Results[T].bDone||PresentFor(Line,Cause,T)==C.Results[T].bPresent;
  if(bFits){C.Truth=Cause;return;}
 }
}
FString FS47FreeformCases::QuestionText(int32 Line) const
{
 const FCase* C=Get(Line);
 if(C&&C->bBeyondWind&&Line==2)return TEXT("What is moving around SARO at night? Wind does not account for lost time or a room full of light. Roof impacts, a figure near the array and marks on the ground are retained as separate observations; they are not yet one cause. Each test below predicts a different result for each explanation that is left.");
 return Def(Line).Question;
}
int32 FS47FreeformCases::Remaining(int32 Line) const{int32 N=0;for(int32 I=0;I<CauseCount;++I)N+=Excluded(Line,I)?0:1;return N;}
bool FS47FreeformCases::Conclude(int32 Line,int32 Cause,FString& Why,int32 Day)
{
 if(!Cases.IsValidIndex(Line)||!Cases[Line].bOpen||Cause<0||Cause>=CauseCount){Why=TEXT("No open case.");return false;}
 FCase& C=Cases[Line];const FCaseDef& D=Def(Line);
 if(C.bConcluded){Why=TEXT("This case is already concluded; its record is retained.");return false;}
 if(Line==HiveFollowupLine&&(!C.bHive||C.Pieces.IsEmpty())){Why=TEXT("Retain a new field finding first.");return false;}
 if(Excluded(Line,Cause)){Why=FString(D.Causes[Cause])+TEXT(" is contradicted by your own retained test. Read the result again.");return false;}
 if(D.Mystery)
 {
  // On any evidence, right or wrong. An unfinished plan no longer tests anything, and no filing can be taken back.
  C.bConcluded=true;C.Conclusion=Cause;C.ConcludeDay=FMath::Clamp(Day,0,36500);C.Planned=-1;C.PlannedJob.Empty();
  if(D.Access)Access.Add(D.Access);
  Why=TEXT("Assessment filed.");return true;
 }
 TArray<FString> Open;for(int32 I=0;I<CauseCount;++I)if(I!=Cause&&!Excluded(Line,I))Open.Add(D.Causes[I]);
 if(!Open.IsEmpty()){Why=TEXT("Not yet supported. Your tests have not excluded: ")+FString::Join(Open,TEXT(", "))+TEXT(". Choose a test whose prediction separates them.");return false;}
 // As a filing does (CASES-OPS-20261109): a plan still open tests nothing once the case is concluded.
 C.bConcluded=true;C.Conclusion=Cause;C.Planned=-1;C.PlannedJob.Empty();Access.Add(D.Access);
 Why=TEXT("Conclusion supported by your retained tests.");return true;
}
int32 FS47FreeformCases::PieceCount(int32 Line) const
{
 const FCase* C=Get(Line);if(!C)return 0;
 int32 N=C->Pieces.Num()+(HiveRules(*C)?C->GoodPieces:0);for(const FResult& R:C->Results)N+=R.bDone?1:0; // a test an older save kept is a piece brought
 return N; // (CASE-HONEST-20261203: a good piece weighs one more, on a question from the Hive's act only, and only with s47.case.Honest)
}
bool FS47FreeformCases::AddPiece(int32 Line,const FString& Id,const FString& Said,bool bLand,bool bGood)
{
 if(!Cases.IsValidIndex(Line)||Id.IsEmpty()||Id.Len()>160)return false;
 FCase& C=Cases[Line];if(!C.bOpen||C.bConcluded||C.Pieces.Contains(Id)||C.Pieces.Num()>=64)return false;
 C.Pieces.Add(Id);C.PieceSaid.Add(Said.Left(200));C.LandPieces+=bLand?1:0;C.GoodPieces+=bGood?1:0;return true;
}
bool FS47FreeformCases::HiveRules(const FCase& C){return C.bHive&&S47CaseHonest::On();}
bool FS47FreeformCases::MarkHive(int32 Line)
{
 if((Line!=LandLine&&Line!=HiveFollowupLine)||!Cases.IsValidIndex(Line)||!Cases[Line].bOpen||Cases[Line].bConcluded)return false;
 Cases[Line].bHive=true;
 if(Line==HiveFollowupLine){Cases[Line].Truth=LandUnaccounted;return true;}
 // FollowCause holds while no control is kept; with one, FollowLand moves it there only if every kept record agrees (a kept result is
 // never contradicted after the fact)
 if(!FollowCause(Line,LandUnaccounted))FollowLand();
 return true;
}
bool FS47FreeformCases::ConcludeByPieces(int32 Line,int32 Day)
{
 if(!Cases.IsValidIndex(Line)||Line==HiveFollowupLine)return false;FCase& C=Cases[Line];
 if(!C.bOpen||C.bConcluded)return false;
 // What the pieces showed is what it was: the hidden cause, or (an older save's results ruled it out) the next still possible.
 int32 Cause=-1;for(int32 K=0;K<CauseCount&&Cause<0;++K){const int32 I=(C.Truth+K)%CauseCount;if(!Excluded(Line,I))Cause=I;}
 if(Cause<0)Cause=C.Truth;
 C.bConcluded=true;C.bByPieces=true;C.Conclusion=Cause;C.ConcludeDay=FMath::Clamp(Day,0,36500);C.Planned=-1;C.PlannedJob.Empty();
 if(Defs[Line].Access)Access.Add(Defs[Line].Access);
 return true;
}
bool FS47FreeformCases::Supported(int32 Line,const bool Kept[ClueCount]) const
{
 const FCase* C=Get(Line);if(!C||!C->bOpen)return false;
 if(Line==HiveFollowupLine)return C->bConcluded&&C->bHive&&!C->Pieces.IsEmpty();
 if(C->bByPieces)return true; // CASES-WARD-20261124: closed on enough pieces
 if(HiveRules(*C)&&C->bConcluded&&PieceCount(Line)>=PiecesNeeded(Line))return true; // CASE-HONEST-20261203: filed by the player on as much
 const FMysteryDef* Y=Def(Line).Mystery;
 if(!Y||C->ValidTests>0)return true;
 int32 Traces=0;for(int32 I=0;I<ClueCount;++I)Traces+=Kept&&Kept[I]?1:0;
 return Traces>(Y->bOpensOnTrace?1:0);
}
int32 FS47FreeformCases::ClueReading(int32 Line,int32 Clue) const
{
 const FCase* C=Get(Line);if(Line==HiveFollowupLine||!C||!Def(Line).Mystery||Clue<0||Clue>=ClueCount)return -1;
 const uint32 Draw=Mix(uint32(CaseSeed)^Mix(0x434c5545u+uint32(Line)));
 const int32 Straight=int32(Draw%uint32(ClueCount));
 const int32 Stray=(C->Truth+1+int32((Draw>>8)%uint32(CauseCount-1)))%CauseCount;
 // CHAIN-3-20261109: the other place agrees on half the seeds, and always where the station has no control (the other place is the
 // control). Where the two disagree, a control the station can run separates them: any two causes differ in at least one offered test.
 bool bControl=false;for(int32 Ctl=0;Ctl<TestCount;++Ctl)bControl|=UnavailableReason(Line,Ctl,true).IsEmpty();
 return Clue==Straight||!bControl||((Draw>>16)&1u)?C->Truth:Stray;
}
namespace
{
 // MANUS-20261129 (s47.text.Manus1, third slice): three readings that drew the conclusion where the others end on a plain
 // objection. Chosen here, where the text is read, since the definitions are built before the switch is.
 struct FClueFix{const TCHAR* Old;const TCHAR* New;};
 const FClueFix ClueFixes[]={
  {TEXT("Receiver log, the night they went: nothing on the horizon channel toward town but the town's own lights, steady all night, as on any night. Whatever happened there made no noise the dishes could hear."),
   TEXT("Receiver log, the night they went: nothing on the horizon channel toward town but the town's own lights, steady all night, as on any night. A car leaving town makes no noise the dishes can hear.")},
  {TEXT("The raked ground: combed smooth in a wide circle, and outside it the tracks of the two cars and a third set, a truck with a trailer, going off toward the county road. Somebody brought something to carry away."),
   TEXT("The raked ground: combed smooth in a wide circle, and outside it the tracks of the two cars and a third set, a truck with a trailer, going off toward the county road. Scrap haulers work every track out there.")},
  {TEXT("The raked ground: combed smooth in a wide circle, and in the middle of it the rake marks go round and round one place and stop short of it, as if whoever held the rake did not want to step there."),
   TEXT("The raked ground: combed smooth in a wide circle, and in the middle of it the rake marks go round and round one place and stop short of it, a patch a yard across that nobody combed. Men raking in the dark miss places.")},
 };
 const TCHAR* ClueFixed(const TCHAR* Text)
 {
  if(!Text||!S47Manus1On())return Text;
  for(const FClueFix& Fx:ClueFixes)if(FCString::Strcmp(Fx.Old,Text)==0)return Fx.New;
  return Text;
 }
}
FString FS47FreeformCases::ClueText(int32 Line,int32 Clue) const
{
 const int32 Reading=ClueReading(Line,Clue);
 return Reading<0?FString():FString(ClueFixed(Def(Line).Mystery->Clues[Clue].Read[Reading]));
}
bool FS47FreeformCases::TrailCold(int32 Line,int32 Day) const
{
 // The land gathers records all month: its trail goes cold from the newest of them, not from the night it opened.
 const FCase* C=Get(Line);if(!C||!C->bOpen||!Def(Line).Mystery)return false;
 return Line!=HiveFollowupLine&&Day>(Line==LandLine?FMath::Max(C->OpenDay,C->LastLeadDay):C->OpenDay)+Def(Line).Mystery->FreshDays;
}
bool FS47FreeformCases::ReplyDue(int32 Line,int32 Day) const
{
 const FCase* C=Get(Line);return C&&C->bConcluded&&!C->bReplied&&Def(Line).Mystery&&Day>C->ConcludeDay;
}
const FS47FreeformCases::FReplyDef* FS47FreeformCases::Reply(int32 Line) const
{
 const FCase* C=Get(Line);if(!C||!C->bConcluded||C->Conclusion<0||C->Conclusion>=CauseCount||!Def(Line).Mystery)return nullptr;
 return &Def(Line).Mystery->Replies[C->Conclusion][C->Truth];
}
void FS47FreeformCases::MarkReplied(int32 Line){if(Cases.IsValidIndex(Line))Cases[Line].bReplied=true;}
FString FS47FreeformCases::ConclusionText(int32 Line) const
{
 const FCase* C=Get(Line);
 if(!C||!C->bConcluded||C->Conclusion<0||C->Conclusion>=CauseCount)return TEXT("No supported conclusion is retained.");
 const FCaseDef& D=Def(Line);
 if(C->bByPieces)
 {
  // CASES-WARD-20261124: what was brought in, line by line, and what it points to. Nothing about what it is.
  FString Text=FString::Printf(TEXT("SARO OPERATIONS / RECORDS REVIEW\nRE: %s\n\nWHAT WAS BROUGHT IN\n"),D.Title);
  for(int32 P=0;P<C->PieceSaid.Num();++P)if(!C->PieceSaid[P].IsEmpty())Text+=TEXT("- ")+C->PieceSaid[P]+TEXT("\n");
  for(int32 T=0;T<TestCount;++T)if(C->Results[T].bDone)Text+=FString::Printf(TEXT("- DAY %d / %s: %s\n"),C->Results[T].Day,D.Tests[T].Name,*TestResultText(Line,T,C->Results[T].bPresent));
  Text+=FString::Printf(TEXT("\nTHE RECORDS POINT TO\n%s.\n\nThat is what was found, not why. Keep the originals."),D.Causes[C->Conclusion]);
  return Text;
 }
 if(Line==HiveFollowupLine)
 {
  FString Text=TEXT("SARO OPERATIONS / FOLLOW-UP REPORT\n\nWHAT WAS BROUGHT IN\n");
  for(const FString& Said:C->PieceSaid)if(!Said.IsEmpty())Text+=TEXT("- ")+Said+TEXT("\n");
  return Text+FString::Printf(TEXT("\nYOUR ASSESSMENT\n%s.\n\nFiled for the station's records."),D.Causes[C->Conclusion]);
 }
 FString Text=FString::Printf(TEXT("SARO OPERATIONS / RECORDS REVIEW\nRE: %s\n\nRETAINED VALID TESTS\n"),D.Title);
 for(int32 T=0;T<TestCount;++T)
 {
  const FResult& R=C->Results[T];
  if(R.bDone)Text+=FString::Printf(TEXT("DAY %d / %s: %s\n"),R.Day,D.Tests[T].Name,*TestResultText(Line,T,R.bPresent));
  else if(Offered(Line,T))Text+=FString::Printf(TEXT("%s: NOT ESTABLISHED BY A RETAINED VALID TEST\n"),D.Tests[T].Name);
 }
 Text+=TEXT("\nINTERPRETATION\n");
 if(D.Mystery)
  Text+=FString::Printf(TEXT("Filed as the station's assessment: %s. It rests on the traces and the tests listed above, and it has not been checked."),D.Causes[C->Conclusion]);
 else if(Line==2&&C->Conclusion==2)
  Text+=TEXT("The retained controls do not support the tested loose-fitting or service-gate explanations. The cause remains unexplained. An intact gate rules out only a crossing through that gate during the valid control.");
 else
  Text+=FString::Printf(TEXT("%s is supported among the explanations tested, and only by the controls listed above."),D.Causes[C->Conclusion]);
 Text+=TEXT("\n\nKeep the original observations and test records. Tests without a retained valid result establish neither presence nor absence.");
 if(Line==0)Text+=TEXT(" A field logger is approved on loan for an independent comparison; take it at CALIBRATION / REPAIR in the east wing and set it at a field post marked on your map.");
 return Text;
}
FString FS47FreeformCases::PredictionFor(int32 Line,int32 Test,int32 Cause)
{
 const FCaseDef& D=Def(Line);const bool Ticks=D.Observable==EObservable::ExtraTicks;
 const FTestDef& T=D.Tests[FMath::Clamp(Test,0,TestCount-1)];const bool P=PresentFor(Line,FMath::Clamp(Cause,0,CauseCount-1),Test);
 return T.Yes&&T.No?FString(P?T.Yes:T.No):FString(P?(Ticks?TEXT("ticks remain"):TEXT("records still disagree")):(Ticks?TEXT("ticks vanish"):TEXT("records agree")));
}
FString FS47FreeformCases::Prediction(int32 Line,int32 Test)
{
 const FCaseDef& D=Def(Line);TArray<FString> Out;
 for(int32 C=0;C<CauseCount;++C)Out.Add(FString(D.Short[C])+TEXT(": ")+PredictionFor(Line,Test,C));
 return FString::Join(Out,TEXT(". "))+TEXT(".");
}
FString FS47FreeformCases::TestResultText(int32 Line,int32 Test,bool bPresent)
{
 const FTestDef& T=Def(Line).Tests[FMath::Clamp(Test,0,TestCount-1)];
 return T.Yes&&T.No?FString(bPresent?T.Yes:T.No).ToUpper():ResultText(Line,bPresent);
}
FString FS47FreeformCases::ResultText(int32 Line,bool bPresent)
{
 if(Def(Line).Observable==EObservable::ExtraTicks)return bPresent?TEXT("EXTRA TICKS PRESENT"):TEXT("NO EXTRA TICKS");
 return bPresent?FString::Printf(TEXT("CLOCK DELTA %+.3f s / RECORDS STILL DISAGREE"),ClockOffset):FString(TEXT("CLOCK DELTA +0.000 s / RECORDS AGREE"));
}
FString FS47FreeformCases::Clock(double DayClock)
{
 const int32 S=int32(FMath::Fmod(FMath::Fmod(DayClock,86400.)+86400.,86400.));return FString::Printf(TEXT("%02d:%02d"),S/3600,(S/60)%60);
}
bool FS47FreeformCases::SelfTest(TArray<FString>& Lines)
{
 bool Good=true;
 {
  int32 WindSeed=0;while(Seeded(WindSeed,2)!=0)++WindSeed;
  FS47FreeformCases K;K.Reset(WindSeed);K.Open(2,1,0);K.RuleOutWind(2);
  Good&=K.Excluded(2,0)&&K.Get(2)->Truth==2&&K.Remaining(2)==2&&K.QuestionText(2)!=Def(2).Question;
  // The fastened plate already stopped the impacts, which closes the other two: wind stays, so that the case can end.
  FS47FreeformCases L;L.Reset(WindSeed);L.Open(2,1,0);bool bFirstValid=false;L.Plan(2,0,TEXT("J"));L.Record(2,0,1,true,false,bFirstValid);L.RuleOutWind(2);
  Good&=L.Remaining(2)==1&&!L.Excluded(2,0);
 }
 // CASES-OPS-20261109, the visitors' lock: every order of the three tests, with the taking (RuleOutWind) before any of them or
 // after any one or two, under every cause, never leaves the case with nothing to conclude, never contradicts a retained result,
 // and never offers a test once one explanation is left.
 {
  bool bNoLock=true;
  static const int32 Orders[6][3]={{0,1,2},{0,2,1},{1,0,2},{1,2,0},{2,0,1},{2,1,0}};
  for(int32 Truth=0;Truth<CauseCount;++Truth)for(const auto& Order:Orders)for(int32 SwapAt=0;SwapAt<=TestCount;++SwapAt)
  {
   int32 Seed=0;while(Seeded(Seed,2)!=Truth)++Seed;
   FS47FreeformCases V;V.Reset(Seed);V.Open(2,1,0);bool bFirstValid=false;
   for(int32 Step=0;Step<=TestCount;++Step)
   {
    if(Step==SwapAt)V.RuleOutWind(2);
    if(Step==TestCount)break;
    const int32 Test=Order[Step];
    const bool bCan=V.Remaining(2)>1;
    if(!V.Plan(2,Test,TEXT("V"))){bNoLock&=!bCan||V.Get(2)->Results[Test].bDone;continue;}
    bNoLock&=bCan;
    // What the recording shows follows the hidden cause as it stands now, as StartAcquisition and the field tests have it.
    V.Record(2,Test,2+Step,true,PresentFor(2,V.Get(2)->Truth,Test),bFirstValid);
    for(int32 T=0;T<TestCount;++T)bNoLock&=!V.Get(2)->Results[T].bDone||PresentFor(2,V.Get(2)->Truth,T)==V.Get(2)->Results[T].bPresent;
   }
   bNoLock&=V.Remaining(2)>=1;
   // The case can always end: with one left it is concluded; with more, a test is still to be had.
   if(V.Remaining(2)==1){int32 Left=-1;for(int32 C=0;C<CauseCount;++C)if(!V.Excluded(2,C))Left=C;FString Why;bNoLock&=V.Conclude(2,Left,Why);}
   else{bool bOpenTest=false;for(int32 T=0;T<TestCount;++T)bOpenTest|=!V.Get(2)->Results[T].bDone;bNoLock&=bOpenTest;}
  }
  Good&=bNoLock;
  if(!bNoLock)Lines.Add(TEXT("FAIL Freeform cases: the visitors' case can lock: three tests with the wind ruled out in between"));
  // A conclusion with a plan still open clears the plan, and the planned test cannot be recorded after it.
  int32 Seed=0;while(Seeded(Seed,0)!=0)++Seed;
  FS47FreeformCases P;P.Reset(Seed);P.Open(0,1,0);bool bFirst=false;FString Why;
  // (the feeder: on generator power the ticks vanish, which closes the other two at once)
  Good&=P.Plan(0,0,TEXT("P1"))&&P.Record(0,0,2,true,PresentFor(0,0,0),bFirst)&&P.Remaining(0)==1&&!P.Plan(0,1,TEXT("P2"));
  // (off the beam they remain: only the sky is out, and the next test can still be planned)
  FS47FreeformCases Q;Q.Reset(Seed);Q.Open(0,1,0);
  // (the repeat is withdrawn, Tom 13 November: generator power is the one test left, and it is never the repeat)
  Good&=Q.Plan(0,1,TEXT("Q1"))&&Q.Record(0,1,2,true,PresentFor(0,0,1),bFirst)&&Q.Remaining(0)==2&&!Q.Plan(0,2,TEXT("Q2"))&&Q.Plan(0,0,TEXT("Q3"));
  // A plan made before the deciding result (an older save, or a field plan) is cleared by the conclusion.
  FS47FreeformCases Y;Y.Reset(Seed);Y.Open(0,1,0);Y.Plan(0,1,TEXT("Y1"));Y.Record(0,1,2,true,true,bFirst);Y.Plan(0,0,TEXT("Y2"));
  Y.Cases[0].Results[0].bDone=true;Y.Cases[0].Results[0].bPresent=false;Y.Cases[0].Results[0].Day=3; // the deciding result kept meanwhile
  Good&=Y.Get(0)->Planned==0&&Y.Remaining(0)==1&&Y.Conclude(0,0,Why)&&Y.Get(0)->Planned<0&&Y.Get(0)->PlannedJob.IsEmpty();
  Good&=!Y.Record(0,0,4,true,true,bFirst)&&!Y.Get(0)->Results[0].bPresent&&Y.Get(0)->Results[0].Day==3;
  // The first original's clock (the SOURCE line), not the reel deck's: kept 23:50 on day 3, reviewed 03:00 day 4.
  FS47FreeformCases W;W.Reset(1);W.Open(0,4,3*3600.);W.SetReference(0,3,23*3600.+50*60);
  Good&=W.Get(0)->RefDay==3&&FMath::IsNearlyEqual(W.Get(0)->RefClock,23*3600.+50*60);
  FS47FreeformCases WR;WR.Load(S47J::Read(S47J::Write(W.Save())),1);Good&=WR.Get(0)->RefDay==3&&FMath::IsNearlyEqual(WR.Get(0)->RefClock,23*3600.+50*60);
  // No later reference once a result is kept.
  FS47FreeformCases WT;WT.Reset(1);WT.Open(0,4,3*3600.);WT.Plan(0,1,TEXT("W"));WT.Record(0,1,4,true,true,bFirst);WT.SetReference(0,3,12*3600.);Good&=WT.Get(0)->RefDay==4;
  // A save locked by the old rule (wind's roof result, then a two-site result under the unexplained) loses its latest result.
  FS47FreeformCases Locked;Locked.Load(S47J::Read(TEXT("{\"v\":1,\"cases\":[{},{},{\"open\":true,\"openDay\":1,\"results\":[{\"done\":true,\"present\":false,\"day\":2},{},{\"done\":true,\"present\":true,\"day\":4}]}]}")),Seed);
  Good&=Locked.Remaining(2)>=1&&Locked.Get(2)->Results[0].bDone&&!Locked.Get(2)->Results[2].bDone;
  // Tom, 13 November: the repeat is withdrawn. Never offered on the three lines that had it, refused by Plan and in every gate; an older
  // save's plan for it goes on Continue, its job with it (the session), and a result it kept is still evidence and still listed.
  {
   bool bGone=true;
   for(int32 Line=0;Line<HiveFollowupLine;++Line)for(int32 T=0;T<TestCount;++T)
    bGone&=Offered(Line,T)==(Def(Line).Tests[T].Condition!=EC::Repeat&&(Line!=LandLine||T!=LandLogger))&&(Offered(Line,T)||!UnavailableReason(Line,T,true).IsEmpty());
   for(int32 T=0;T<TestCount;++T)bGone&=!Offered(HiveFollowupLine,T);
   bGone&=!Offered(0,2)&&!Offered(MysteryLine,2)&&!Offered(MinuteLine,2)&&Offered(0,0)&&Offered(0,1)&&Offered(2,2)&&!Offered(LandLine,LandLogger)&&Offered(LandLine,LandCamera)&&Offered(LandLine,LandNeedle);
   FS47FreeformCases G;G.Reset(Seed);G.Open(0,1,0);bGone&=!G.Plan(0,2,TEXT("G"))&&G.Get(0)->Planned<0;
   FS47FreeformCases Old;Old.Load(S47J::Read(TEXT("{\"v\":1,\"cases\":[{\"open\":true,\"openDay\":1,\"planned\":2,\"plannedJob\":\"FF-D0002-CT3-4\"},{},{},{\"open\":true,\"openDay\":2,\"planned\":2,\"plannedJob\":\"FF-D0003-CT3-5\"}]}")),Seed);
   bGone&=Old.Get(0)->Planned<0&&Old.Get(0)->PlannedJob.IsEmpty()&&Old.Get(MysteryLine)->Planned<0&&Old.Get(0)->bOpen&&Old.Remaining(0)==3;
   // (the feeder's seed: a kept repeat result, ticks present, still strikes the transmitter, and the record lists it)
   FS47FreeformCases Kept;Kept.Load(S47J::Read(TEXT("{\"v\":1,\"cases\":[{\"open\":true,\"openDay\":1,\"validTests\":1,\"results\":[{},{},{\"done\":true,\"present\":true,\"day\":3}]}]}")),Seed);
   bGone&=Kept.Get(0)->Results[2].bDone&&Kept.Excluded(0,1)&&!Kept.Excluded(0,0)&&Kept.Remaining(0)==2&&Kept.Plan(0,0,TEXT("K"));
   bGone&=Kept.Record(0,0,4,true,false,bFirst)&&Kept.Remaining(0)==1&&Kept.Conclude(0,0,Why)&&Kept.ConclusionText(0).Contains(FString(TEXT("DAY 3 / "))+Def(0).Tests[2].Name);
   Good&=bGone;
   if(!bGone)Lines.Add(TEXT("FAIL Freeform cases: the withdrawn repeat test is offered, planned, or an older save's plan or result for it is mishandled"));
  }
  // Case records are the case file's own.
  Good&=IsCaseRecord(TEXT("case1-test2"))&&IsCaseRecord(TEXT("case4-reply"))&&!IsCaseRecord(TEXT("casefield"))&&!IsCaseRecord(TEXT("carrier_saro"));
 }
 // CASES-OPS-20261109: no real body signs for what the story invents.
 for(const FCaseDef& D:Defs)
 {
  TArray<const TCHAR*> Texts;for(const TCHAR* T:D.Telex)Texts.Add(T);
  if(D.Mystery)for(const auto& Row:D.Mystery->Replies)for(const FReplyDef& R:Row)Texts.Add(R.Text);
  for(const TCHAR* T:Texts)if(T){const FString Up=FString(T).ToUpper();Good&=!Up.Contains(TEXT("NRAO"))&&!Up.Contains(TEXT("FCC "))&&!Up.Contains(TEXT("SOCORRO ELECTRIC"));}
 }
 for(int32 Line=0;Line<HiveFollowupLine;++Line)
 {
  // Every pair of different tests on offer separates all three causes (the repeat withdrawn, Tom 13 November: two left there).
  for(int32 A=0;A<TestCount;++A)for(int32 B=A+1;B<TestCount;++B)if(Offered(Line,A)&&Offered(Line,B))
  {TSet<int32> Sig;for(int32 C=0;C<CauseCount;++C)Sig.Add((PresentFor(Line,C,A)?1:0)|(PresentFor(Line,C,B)?2:0));Good&=Sig.Num()==CauseCount;}
  TSet<int32> Seen;for(int32 Seed=0;Seed<64;++Seed)Seen.Add(Seeded(Seed,Line));Good&=Seen.Num()==CauseCount;
  for(int32 Truth=0;Truth<CauseCount;++Truth)
  {
   int32 Seed=0;while(Seeded(Seed,Line)!=Truth)++Seed;
   FS47FreeformCases K;K.Reset(Seed);FString Why;bool First=false;
   Good&=!K.Plan(Line,0,TEXT("J"));
   Good&=K.Open(Line,1,20*3600.)&&!K.Open(Line,2,0);
   Good&=K.SetHunch(Line,Truth)&&K.Get(Line)->Hunch==Truth;
   if(!Def(Line).Mystery)Good&=!K.Conclude(Line,Truth,Why); // a correct guess alone is not supported
   Good&=K.Plan(Line,0,TEXT("J1"))&&!K.Plan(Line,1,TEXT("J2"));
   Good&=K.Record(Line,0,2,false,false,First)&&!First&&!K.Get(Line)->Results[0].bDone&&K.Get(Line)->Planned<0;
   Good&=K.Plan(Line,0,TEXT("J1"))&&K.Record(Line,0,2,true,PresentFor(Line,Truth,0),First)&&First;
   Good&=!K.Plan(Line,0,TEXT("J3"));
   // One deciding result already leaves one explanation: then no further test is planned (CASES-OPS-20261109).
   const bool bOneLeft=K.Remaining(Line)==1;
   if(bOneLeft)Good&=!K.Plan(Line,1,TEXT("J4"))&&K.Get(Line)->Planned<0;
   else Good&=K.Plan(Line,1,TEXT("J4"))&&K.Record(Line,1,3,true,PresentFor(Line,Truth,1),First)&&!First;
   Good&=K.Remaining(Line)==1&&!K.Excluded(Line,Truth)&&!K.Plan(Line,2,TEXT("J5"));
   for(int32 Wrong=0;Wrong<CauseCount;++Wrong)if(Wrong!=Truth)Good&=!K.Conclude(Line,Wrong,Why);
   FS47FreeformCases R;R.Load(S47J::Read(S47J::Write(K.Save())),Seed);
   Good&=R.Get(Line)->Hunch==Truth;
   Good&=R.Get(Line)->bOpen&&R.Get(Line)->ValidTests==(bOneLeft?1:2)&&R.Remaining(Line)==1&&R.Get(Line)->Truth==Truth;
   Good&=R.Conclude(Line,Truth,Why)&&R.HasAccess(Def(Line).Access)&&!R.Conclude(Line,Truth,Why);
   FS47FreeformCases Again;Again.Load(S47J::Read(S47J::Write(R.Save())),Seed);Good&=Again.Get(Line)->bConcluded&&Again.Get(Line)->Conclusion==Truth&&Again.HasAccess(Def(Line).Access);
   const FString Report=Again.ConclusionText(Line);
   Good&=Report.Contains(TEXT("DAY 2 / "))&&Report.Contains(TEXT("DAY 3 / "))!=bOneLeft&&Report.Contains(FString(Def(Line).Tests[2].Name)+TEXT(": NOT ESTABLISHED"))==Offered(Line,2);
   Good&=Offered(Line,2)||!Report.Contains(Def(Line).Tests[2].Name); // a withdrawn test not run is named nowhere
   Good&=Report==R.ConclusionText(Line)&&!Report.Contains(TEXT("two separate sites recorded"));
   if(Line==2&&Truth==2)Good&=Report.Contains(TEXT("cause remains unexplained"));
  }
 }
 // Observation leads open the visitors case once, deduplicate and survive Continue.
 {
  FS47FreeformCases L;L.Reset(9);
  Good&=LineForObservation(TEXT("observer"))==2&&LineForObservation(TEXT("close_pass"))==-1;
  Good&=L.AddLead(2,TEXT("obs-1"),2,22*3600.)&&L.Get(2)->bOpen&&L.Get(2)->OpenDay==2&&!L.AddLead(2,TEXT("obs-1"),3,0)&&L.AddLead(2,TEXT("obs-2"),3,1*3600.);
  FS47FreeformCases LR;LR.Load(S47J::Read(S47J::Write(L.Save())),9);Good&=LR.Get(2)->Leads.Num()==2&&LR.Get(2)->OpenDay==2&&Def(2).Tests[2].Access!=nullptr;
  Good&=TestResultText(2,1,true).Contains(TEXT("SEAL BROKEN"))&&Prediction(2,0).Contains(TEXT("impacts stop"));
 }
 // A retained measurement is not silently rewritten to agree with the hidden cause.
 {
  FS47FreeformCases Evidence;Evidence.Reset(7);Evidence.Open(2,1,0);bool FirstResult=false;
  const bool Observed=!PresentFor(2,Evidence.Get(2)->Truth,0);
  Evidence.Plan(2,0,TEXT("retained-original"));Evidence.Record(2,0,2,true,Observed,FirstResult);
  FS47FreeformCases Restored;Restored.Load(S47J::Read(S47J::Write(Evidence.Save())),7);
  Good&=Restored.Get(2)->Results[0].bDone&&Restored.Get(2)->Results[0].bPresent==Observed;
 }
 // The first-test reward is granted once across all cases.
 FS47FreeformCases Both;Both.Reset(3);bool First=false;Both.Open(0,1,0);Both.Open(1,1,0);
 Both.Plan(0,1,TEXT("A"));Both.Record(0,1,1,true,true,First);Good&=First;Both.Plan(1,1,TEXT("B"));Both.Record(1,1,1,true,true,First);Good&=!First;
 Good&=LineForFinding(TEXT("pulse-review"))==0&&LineForFinding(TEXT("extra_pulse.day4"))==0&&LineForFinding(TEXT("extra_pulse.daylight"))==-1&&LineForFinding(TEXT("duplicate_print"))==1&&LineForFinding(TEXT("unsigned_telex.day3"))==1&&LineForFinding(TEXT("observer"))==2&&LineForFinding(TEXT("close_pass"))==-1&&LineForFinding(TEXT("peek-4"))==2&&LineForFinding(TEXT("flood-room-5-2"))==2&&LineForFinding(TEXT("door-visit-5"))==2&&LineForFinding(TEXT("door-marks-5"))==2;
 {
  FS47FreeformCases Land;Land.Reset(47);Land.Open(LandLine,1,22*3600.);
  Good&=LineForFinding(TEXT("fieldlogger01.tape2"))==LandLine&&LineForFinding(TEXT("fieldlogger01.tape2-other"))==-1;
  Good&=!Land.Plan(LandLine,LandLogger,TEXT("TAPE-PLAN"))&&Land.AddLead(LandLine,TEXT("fieldlogger01.tape2"),1,22*3600.)&&!Land.Get(LandLine)->Results[LandLogger].bDone;
  auto Old=Land.Save();const auto OldLand=S47J::Arr(Old,TEXT("cases"))[LandLine]->AsObject();
  S47J::Set(OldLand,TEXT("planned"),LandLogger);S47J::Set(OldLand,TEXT("plannedJob"),TEXT("FIELD-D0001-CASE9-T3-TAPE0"));
  FS47FreeformCases Back;Back.Load(S47J::Read(S47J::Write(Old)),47);
  Good&=Back.Get(LandLine)->Planned<0&&Back.Get(LandLine)->Leads.Contains(TEXT("fieldlogger01.tape2"));
  const auto OldResult=S47J::Arr(OldLand,TEXT("results"))[LandLogger]->AsObject();
  S47J::Set(OldResult,TEXT("done"),true);S47J::Set(OldResult,TEXT("present"),true);S47J::Set(OldResult,TEXT("day"),1);
  Back.Load(S47J::Read(S47J::Write(Old)),47);
  Good&=Back.Get(LandLine)->Results[LandLogger].bDone&&Back.Get(LandLine)->Results[LandLogger].bPresent&&Back.Get(LandLine)->Planned<0;
 }
 Good&=Clock(-1800)==TEXT("23:30")&&Clock(86400.+60)==TEXT("00:01");
 FS47FreeformCases Bad;Bad.Load(S47J::Read(TEXT("{\"v\":1,\"cases\":[{\"open\":true,\"planned\":99,\"openClock\":1e99,\"concluded\":true,\"conclusion\":7}]}")),5);
 Good&=Bad.Get(0)->Planned==-1&&Bad.Get(0)->OpenClock<=86399&&!Bad.Get(0)->bConcluded&&Bad.Get(0)->Conclusion==-1;
 // M7: a filing on the same minute with only the trace that opened it has nothing behind it; the other place looked at, or a
 // control recorded, has. Critic round 5: the lost hours too, since waking up is no looking into anything: one trace is not enough,
 // the clock at OPS and the place both are. A tested line has its tests.
 {
  FS47FreeformCases Filed;Filed.Reset(4);FString Said;const bool NoTrace[ClueCount]={false,false},OneTrace[ClueCount]={true,false},TwoTraces[ClueCount]={true,true};
  Filed.Open(MysteryLine,3,0);Filed.Conclude(MysteryLine,0,Said,3);
  Good&=Filed.Get(MysteryLine)->bConcluded&&!Filed.Supported(MysteryLine,NoTrace)&&!Filed.Supported(MysteryLine,OneTrace)&&Filed.Supported(MysteryLine,TwoTraces);
  Filed.Open(LostLine,5,0);Filed.Conclude(LostLine,1,Said,5);
  Good&=Filed.Get(LostLine)->bConcluded&&!Filed.Supported(LostLine,NoTrace)&&!Filed.Supported(LostLine,OneTrace)&&Filed.Supported(LostLine,TwoTraces);
  FS47FreeformCases Tested;Tested.Reset(4);bool bFirstTest=false;Tested.Open(MysteryLine,3,0);Tested.Plan(MysteryLine,0,TEXT("J"));Tested.Record(MysteryLine,0,4,true,true,bFirstTest);Tested.Conclude(MysteryLine,2,Said,4);
  Good&=Tested.Supported(MysteryLine,OneTrace)&&!Tested.Supported(1,TwoTraces);
 }
 // A mystery: an assessment on any evidence, possibly wrong; what is found leans different ways; the reply waits a day.
 {
  const FMysteryDef* Y=Def(MysteryLine).Mystery;Good&=Y!=nullptr&&Defs[0].Mystery==nullptr;
  Good&=LineForFinding(TEXT("carrier_saro"))==MysteryLine&&LineForFinding(TEXT("carrier_feeder"))==MysteryLine&&LineForFinding(TEXT("carrier_elsewhere"))==-1;
  TSet<int32> HonestAt,Strays;int32 Agreed=0; // CHAIN-3-20261109
  for(int32 Seed=0;Y&&Seed<256;++Seed)
  {
   FS47FreeformCases K;K.Reset(Seed);const int32 Truth=K.Get(MysteryLine)->Truth;
   const int32 A=K.ClueReading(MysteryLine,0),B=K.ClueReading(MysteryLine,1);
   // CHAIN-3-20261109: one place always tells it straight; the other agrees, or leans elsewhere, whichever way round, and then a
   // control the station can run tells the two readings apart.
   Good&=(A==Truth||B==Truth)&&A>=0&&B>=0&&A<CauseCount&&B<CauseCount;
   if(A==B)++Agreed;
   else
   {
    HonestAt.Add(A==Truth?0:1);Strays.Add((A==Truth?B:A)-Truth);
    bool bSplit=false;for(int32 Ctl=0;Ctl<TestCount;++Ctl)bSplit|=UnavailableReason(MysteryLine,Ctl,true).IsEmpty()&&PresentFor(MysteryLine,A,Ctl)!=PresentFor(MysteryLine,B,Ctl);
    Good&=bSplit;
   }
   // Where the station has no control, the two places agree.
   for(const int32 Quiet:{PostLine,RakedLine})Good&=K.ClueReading(Quiet,0)==K.Get(Quiet)->Truth&&K.ClueReading(Quiet,1)==K.Get(Quiet)->Truth;
   // Text is drawn from the one shared pool: it never names a cause or says what it was.
   for(int32 Clue=0;Clue<ClueCount;++Clue)
   {
    const FString Trace=K.ClueText(MysteryLine,Clue);Good&=!Trace.IsEmpty();
    for(int32 Cause=0;Cause<CauseCount;++Cause)Good&=!Trace.Contains(Def(MysteryLine).Causes[Cause]);
   }
   FS47FreeformCases Again;Again.Load(S47J::Read(S47J::Write(K.Save())),Seed);Good&=Again.Get(MysteryLine)->Truth==Truth&&Again.ClueReading(MysteryLine,0)==A&&Again.ClueReading(MysteryLine,1)==B;
  }
  Good&=HonestAt.Num()==2&&Strays.Num()>=2&&Agreed>32&&Agreed<224;
  for(int32 Sent=0;Y&&Sent<CauseCount;++Sent)for(int32 Was=0;Was<CauseCount;++Was)
  {
   const FReplyDef& Answer=Y->Replies[Sent][Was];Good&=Answer.Text&&Answer.Text[0];
   // A wrong filing never pays. The unexplained, filed and right, pays nothing either: no reward for guessing its origin.
   if(Sent!=Was)Good&=Answer.Effect!=EReply::Spare;
   else Good&=Answer.Effect!=EReply::FeederFault&&Answer.Effect!=EReply::CallOut;
  }
  Good&=Y&&Y->Replies[2][2].Effect==EReply::None;
  // Filed with nothing but a hunch, against the truth: accepted, remembered, answered once, a day later.
  int32 ProbeSeed=0;for(FS47FreeformCases Probe;ProbeSeed<256;++ProbeSeed){Probe.Reset(ProbeSeed);if(Probe.Get(MysteryLine)->Truth==1)break;}
  FS47FreeformCases M1;M1.Reset(ProbeSeed);FString Reason;bool bFirstTest=false;
  Good&=!M1.Conclude(MysteryLine,0,Reason,3)&&M1.Open(MysteryLine,3,21*3600.);
  Good&=!M1.TrailCold(MysteryLine,5)&&M1.TrailCold(MysteryLine,6)&&!M1.ReplyDue(MysteryLine,9)&&M1.Reply(MysteryLine)==nullptr;
  // Off the beam the insulator's ticks stay, which rules out the third; the third cannot be filed after that.
  Good&=M1.Plan(MysteryLine,1,TEXT("J"))&&M1.Record(MysteryLine,1,3,true,PresentFor(MysteryLine,1,1),bFirstTest)&&M1.Excluded(MysteryLine,2)&&!M1.Conclude(MysteryLine,2,Reason,3)&&Reason.Contains(TEXT("contradicted"));
  // A plan still open when the filing goes in is released.
  Good&=M1.Plan(MysteryLine,0,TEXT("J2"))&&M1.Conclude(MysteryLine,0,Reason,3)&&M1.Get(MysteryLine)->bConcluded&&M1.Get(MysteryLine)->Conclusion==0&&M1.Get(MysteryLine)->Planned<0&&M1.Get(MysteryLine)->PlannedJob.IsEmpty();
  Good&=!M1.ReplyDue(MysteryLine,3)&&M1.ReplyDue(MysteryLine,4)&&!M1.Plan(MysteryLine,0,TEXT("J3"))&&!M1.Conclude(MysteryLine,1,Reason,3);
  const FString FiledText=M1.ConclusionText(MysteryLine);
  Good&=FiledText.Contains(Def(MysteryLine).Causes[0])&&FiledText.Contains(TEXT("not been checked"))&&!FiledText.Contains(Def(MysteryLine).Causes[1])&&!FiledText.Contains(TEXT("supported among"));
  Good&=Y&&M1.Reply(MysteryLine)==&Y->Replies[0][1]&&M1.Reply(MysteryLine)->Effect==EReply::FeederFault;
  FS47FreeformCases M2;M2.Load(S47J::Read(S47J::Write(M1.Save())),ProbeSeed);
  Good&=M2.Get(MysteryLine)->bConcluded&&M2.Get(MysteryLine)->Conclusion==0&&M2.Get(MysteryLine)->ConcludeDay==3&&M2.ReplyDue(MysteryLine,4)&&M2.Get(MysteryLine)->Results[1].bDone;
  M2.MarkReplied(MysteryLine);FS47FreeformCases M3;M3.Load(S47J::Read(S47J::Write(M2.Save())),ProbeSeed);Good&=M3.Get(MysteryLine)->bReplied&&!M3.ReplyDue(MysteryLine,9);
  // An old save has three cases and none of this: the new line waits, closed, and nothing else moves.
  FS47FreeformCases Old;Old.Load(S47J::Read(TEXT("{\"v\":1,\"access\":[\"access.fieldlogger\"],\"cases\":[{\"open\":true},{},{}]}")),ProbeSeed);
  Good&=Old.Get(MysteryLine)&&!Old.Get(MysteryLine)->bOpen&&Old.Get(MysteryLine)->Truth==1&&Old.Get(0)->bOpen&&!Old.ReplyDue(MysteryLine,9)&&Old.HasAccess(TEXT("access.fieldlogger"));
 }
 // M7: the three late lines. Each is a mystery that opens on one of its own traces, so a filing needs the other place too (or, for
 // the printed minute, a control); each has its own places and replies; what they say never names a cause; a wrong filing never pays
 // and a right one never charges; the two with nothing to record offer no test; and none of it says what Freeform must not.
 {
  static const TCHAR* const Far[]={TEXT("forty-seven"),TEXT("forty seven"),TEXT("47"),TEXT("tomas"),TEXT("tomás"),TEXT("silhouette"),TEXT("cable"),TEXT("alien"),TEXT("ufo"),TEXT("saucer"),TEXT("abduct"),TEXT("taken"),TEXT("1947"),TEXT("8.15"),TEXT("the event"),TEXT("old road"),TEXT("chevy"),TEXT("winnebago"),TEXT("grey"),TEXT("tyre")};
  TSet<FString> Ids;bool bLate=true,bClean=true;FString Offender;
  const auto Clean=[&](const TCHAR* Text){const FString Low=FString(Text).ToLower();for(const TCHAR* W:Far)if(Low.Contains(W)){bClean=false;Offender=FString(W)+TEXT(": ")+FString(Text).Left(50);}};
  for(int32 Line=0;Line<HiveFollowupLine;++Line)if(const FMysteryDef* Y=Defs[Line].Mystery)for(const FClueDef& Clue:Y->Clues)Ids.Add(Clue.Finding);
  for(int32 Line=LateFirst;Line<=RakedLine;++Line)
  {
   const FCaseDef& D=Defs[Line];const FMysteryDef* Y=D.Mystery;
   bLate&=Y&&Y->bOpensOnTrace&&D.Access&&D.Access[0];
   if(!Y)continue;
   Clean(D.Title);Clean(D.Question);for(int32 C=0;C<CauseCount;++C){Clean(D.Causes[C]);Clean(D.Short[C]);}
   for(int32 I=0;I<ClueCount;++I)
   {
    const FClueDef& Clue=Y->Clues[I];bLate&=LineForFinding(Clue.Finding)==Line&&Clue.Hint&&Clue.Hint[0];
    for(const TCHAR* Read:Clue.Read){Clean(Read);for(int32 C=0;C<CauseCount;++C)bLate&=!FString(Read).Contains(D.Causes[C]);}
   }
   for(int32 Sent=0;Sent<CauseCount;++Sent)for(int32 Was=0;Was<CauseCount;++Was)
   {
    const FReplyDef& Answer=Y->Replies[Sent][Was];Clean(Answer.Text);bLate&=Answer.Text&&Answer.Text[0];
    if(Sent!=Was)bLate&=Answer.Effect!=EReply::Spare;else bLate&=Answer.Effect!=EReply::FeederFault&&Answer.Effect!=EReply::CallOut;
   }
   const bool bRecorded=Line==MinuteLine;
   for(int32 T=0;T<TestCount;++T)bLate&=UnavailableReason(Line,T).IsEmpty()==(bRecorded&&Offered(Line,T)); // (the printed minute's repeat: withdrawn)
   // Filed on the one trace that opened it: nothing behind it. The other place looked at too: something.
   FS47FreeformCases K;K.Reset(11);FString Said;const bool One[ClueCount]={true,false},Two[ClueCount]={true,true};
   K.Open(Line,13,.83*3600);K.Conclude(Line,2,Said,14);
   bLate&=K.Get(Line)->bConcluded&&!K.Supported(Line,One)&&K.Supported(Line,Two)&&!K.ReplyDue(Line,14)&&K.ReplyDue(Line,15)&&K.HasAccess(D.Access);
  }
  // LOOP-WHOLE-20261109, step 2: the land's own line. Its words say nothing Freeform must not; its replies keep the rules (a wrong
  // filing never pays, a right one never charges, the unaccounted filed right pays nothing); every control is on offer and is field
  // work; a record out there goes to it and not to the visitors, and what is the base's stays the base's.
  bool bLand=true;
  {
   const FCaseDef& D=Defs[LandLine];const FMysteryDef* Y=D.Mystery;bLand&=Y&&Y->bOpensOnTrace&&D.Access&&D.Access[0]&&D.Observable==EObservable::FieldTrace;
   if(Y)
   {
    Clean(D.Title);Clean(D.Question);for(int32 C=0;C<CauseCount;++C){Clean(D.Causes[C]);Clean(D.Short[C]);}
    for(const FTestDef& T:D.Tests){Clean(T.Name);Clean(T.Instruction);if(T.Yes)Clean(T.Yes);if(T.No)Clean(T.No);bLand&=T.Yes&&T.No&&FieldCondition(T.Condition);}
    for(const FClueDef& Clue:Y->Clues)for(const TCHAR* Read:Clue.Read)Clean(Read);
    for(int32 Sent=0;Sent<CauseCount;++Sent)for(int32 Was=0;Was<CauseCount;++Was)
    {
     const FReplyDef& Answer=Y->Replies[Sent][Was];Clean(Answer.Text);bLand&=Answer.Text&&Answer.Text[0];
     if(Sent!=Was)bLand&=Answer.Effect!=EReply::Spare;else bLand&=Answer.Effect!=EReply::FeederFault&&Answer.Effect!=EReply::CallOut;
    }
    bLand&=Y->Replies[2][2].Effect==EReply::None;
   }
   for(int32 T=0;T<TestCount;++T)bLand&=T==LandLogger?!UnavailableReason(LandLine,T).IsEmpty():UnavailableReason(LandLine,T).IsEmpty(); // the logger is a lead now, not a control (GAMEPLAY-LOOP-01)
   static const TCHAR* const Out[]={TEXT("cattle_ring_d4"),TEXT("road_tracks_d6"),TEXT("geiger_sample_3"),TEXT("place_windmill_moved_d5"),TEXT("tripcam_d3"),TEXT("roadcar_b2"),TEXT("place_saucer_rock_night4_t3"),TEXT("balloon_lights_d5")};
   static const TCHAR* const Home[]={TEXT("roof_steps"),TEXT("observer.day3"),TEXT("door-visit-5"),TEXT("door-marks-5"),TEXT("peek-4"),TEXT("flood-room-5-2"),TEXT("taken-3"),TEXT("farm_gate_visit"),TEXT("farm_trace_daylight_d3")};
   for(const TCHAR* Id:Out)bLand&=LineForFinding(Id)==LandLine;
   for(const TCHAR* Id:Home)bLand&=LineForFinding(Id)==2;
   bLand&=LineForFinding(TEXT("place_windmill_needle"))==-1&&LineForFinding(TEXT("place_windmill"))==-1&&LineForFinding(TEXT("place_saucer_rock_night4_t1"))==-1;
   bLand&=LineForFinding(TEXT("place_balloon_box"))==-1&&LineForFinding(TEXT("place_balloon_school"))==-1; // (D48: the box itself and its errands are no lead)
   // T16-17 (→ M1): a place's daylight trace is a lead out there; the old house's back room by daylight and its needle are the visitors'
   bLand&=LineForFinding(TEXT("place_trace_d6"))==LandLine&&LineForFinding(TEXT("place_backroom_daylight_d5"))==2&&LineForFinding(TEXT("place_backroom_unsettled_d5"))==2
    &&LineForFinding(TEXT("place_kitchen"))==-1&&LineForFinding(TEXT("place_kitchen_needle"))==-1&&LineForFinding(TEXT("place_tank_unsettled_d5"))==LandLine;
   // A record out there opens the land's case, not the visitors'.
   FS47FreeformCases K;K.Reset(5);K.AddLead(LineForFinding(TEXT("cattle_ring_d4")),TEXT("cattle_ring_d4"),4,23*3600.);
   bLand&=K.Get(LandLine)->bOpen&&!K.Get(2)->bOpen&&K.Get(LandLine)->Leads.Num()==1&&K.Get(LandLine)->LastLeadDay==4;
   // No lead goes without a word at the cap: the oldest fold into a count, the newest is kept, and a Continue keeps both.
   for(int32 I=0;I<LandLeads+7;++I)K.AddLead(LandLine,FString::Printf(TEXT("cattle_ring_d%d"),I+10),5+I/3,0);
   const FCase* L=K.Get(LandLine);
   bLand&=L->Leads.Num()==LandLeads&&L->FoldedLeads==8&&L->Leads.Last()==FString::Printf(TEXT("cattle_ring_d%d"),LandLeads+16)&&!L->Leads.Contains(TEXT("cattle_ring_d4"));
   FS47FreeformCases KR;KR.Load(S47J::Read(S47J::Write(K.Save())),5);
   bLand&=KR.Get(LandLine)->Leads==L->Leads&&KR.Get(LandLine)->FoldedLeads==8&&KR.Get(LandLine)->LastLeadDay==L->LastLeadDay&&!KR.FromBeforeLand();
   FS47FreeformCases V;V.Reset(5);for(int32 I=0;I<MaxLeads+3;++I)V.AddLead(2,FString::Printf(TEXT("observer.day%d"),I+1),2,0);
   bLand&=V.Get(2)->Leads.Num()==MaxLeads&&V.Get(2)->FoldedLeads==3;
   // The land's trail goes cold from its newest record.
   FS47FreeformCases T;T.Reset(5);T.AddLead(LandLine,TEXT("cattle_ring_d1"),1,0);T.AddLead(LandLine,TEXT("road_tracks_d9"),9,0);
   bLand&=!T.TrailCold(LandLine,11)&&T.TrailCold(LandLine,12);
   // A quiet night on the trip camera: its frames are the world's, and the hidden cause follows them, the same after a Continue.
   int32 USeed=0;while(Seeded(USeed,LandLine)!=2)++USeed;
   FS47FreeformCases F;F.Reset(USeed);F.Open(LandLine,3,0);bool bFirst=false;
   bLand&=F.Plan(LandLine,LandCamera,TEXT("C"))&&F.Record(LandLine,LandCamera,4,true,false,bFirst);
   bLand&=F.Get(LandLine)->Truth!=2&&F.Excluded(LandLine,2)&&!F.Excluded(LandLine,F.Get(LandLine)->Truth);
   FS47FreeformCases FR;FR.Load(S47J::Read(S47J::Write(F.Save())),USeed);bLand&=FR.Get(LandLine)->Truth==F.Get(LandLine)->Truth;
   // Records that no explanation has all of (the ground lit, the needle off the sheet, the tape quiet) rule none out: nothing is
   // dropped, nothing locks, and any of the three can be filed.
   FS47FreeformCases G;G.Load(S47J::Read(TEXT("{\"v\":1,\"cases\":[{},{},{},{},{},{},{},{},{\"open\":true,\"openDay\":3,\"validTests\":3,\"results\":[{\"done\":true,\"present\":true,\"day\":4},{\"done\":true,\"present\":true,\"day\":5},{\"done\":true,\"present\":false,\"day\":6}]}]}")),USeed);
   FString Why;bLand&=G.Remaining(LandLine)==3&&G.Get(LandLine)->Results[2].bDone&&G.Get(LandLine)->Truth==2&&G.Conclude(LandLine,0,Why,7);
   // An older save, eight lines: the visitors' land leads move to the land, the base's stay; the land opens on the visitors' day.
   FS47FreeformCases O1;O1.Load(S47J::Read(TEXT("{\"v\":1,\"cases\":[{},{},{\"open\":true,\"openDay\":2,\"openClock\":80000,\"leads\":[\"observer.day2\",\"cattle_ring_d3\",\"tripcam_d4\"]},{},{},{},{},{}]}")),5);
   bLand&=O1.FromBeforeLand()&&O1.Get(2)->bOpen&&O1.Get(2)->Leads.Num()==1&&O1.Get(LandLine)->bOpen&&O1.Get(LandLine)->OpenDay==2&&O1.Get(LandLine)->Leads.Num()==2;
   // Opened by the land alone and untouched since: the visitors' case closes again. With a result in it, it stays as it was.
   FS47FreeformCases O2;O2.Load(S47J::Read(TEXT("{\"v\":1,\"cases\":[{},{},{\"open\":true,\"openDay\":2,\"leads\":[\"cattle_ring_d3\"]},{},{},{},{},{}]}")),5);
   bLand&=!O2.Get(2)->bOpen&&O2.Get(LandLine)->bOpen&&O2.Get(LandLine)->Leads.Num()==1;
   FS47FreeformCases O3;O3.Load(S47J::Read(TEXT("{\"v\":1,\"cases\":[{},{},{\"open\":true,\"openDay\":2,\"validTests\":1,\"results\":[{\"done\":true,\"present\":true,\"day\":3},{},{}],\"leads\":[\"cattle_ring_d3\"]},{},{},{},{},{}]}")),5);
   bLand&=O3.Get(2)->bOpen&&O3.Get(2)->Results[0].bDone&&O3.Get(2)->ValidTests==1&&O3.Get(2)->Leads.IsEmpty()&&O3.Get(LandLine)->Leads.Num()==1;
   // A save that has the land's line has nothing to move, and goes round unchanged.
   FS47FreeformCases N;N.Load(S47J::Read(S47J::Write(O1.Save())),5);
   bLand&=!N.FromBeforeLand()&&N.Get(2)->Leads==O1.Get(2)->Leads&&N.Get(LandLine)->Leads==O1.Get(LandLine)->Leads&&N.Get(LandLine)->OpenDay==2;
  }
  if(!bLand)Lines.Add(TEXT("FAIL Freeform cases: out on the land (routing, cap, cold trail, the camera's own frames, older saves)"));
  Good&=bLate&&bClean&&bLand&&Ids.Num()==ClueCount*(HiveFollowupLine-3);
  if(!bClean)Lines.Add(TEXT("FAIL Freeform cases: a late case says what it must not: ")+Offender);
  // A save from before them has five lines: the three new ones wait, closed.
  FS47FreeformCases Old;Old.Load(S47J::Read(TEXT("{\"v\":1,\"cases\":[{\"open\":true},{},{},{},{}]}")),3);
  Good&=Old.Get(0)->bOpen&&Old.Get(PostLine)&&!Old.Get(PostLine)->bOpen&&!Old.Get(RakedLine)->bOpen;
 }
 // CASETEST-20261109: twenty minutes of a field window may go unwatched in all; more, or a window not watched through, counts for nothing.
 Good&=WindowKept(10800,10800,0)&&WindowKept(10800,10800-UnwatchedAllowance,UnwatchedAllowance)&&!WindowKept(10800,10800-UnwatchedAllowance-60,UnwatchedAllowance+60)
  &&!WindowKept(10800,0,10800)&&!WindowKept(10800,5400,0)&&!WindowKept(0,0,0);
 {
  // D48-20261110 (D46-16): a correct reference match strikes the sky explanation, a wrong one or an unusual take strikes nothing, tries are limited, saved.
  bool Ref=true;
  for(int32 Truth=0;Truth<CauseCount;++Truth)
  {
   int32 Seed=0;while(Seeded(Seed,0)!=Truth&&Seed<4000)++Seed;
   FS47FreeformCases K;K.Reset(Seed);K.Open(0,1,0);Ref&=K.Cases[0].Truth==Truth;
   Ref&=K.MarkReference(0,-1)==EMatch::NoMatch&&!K.Excluded(0,SkyCause);
   const EMatch Got=K.MarkReference(0,Truth);
   if(Truth<SkyCause)Ref&=Got==EMatch::Matched&&K.Excluded(0,SkyCause)&&!K.Excluded(0,Truth)&&K.Remaining(0)==2;
   else Ref&=Got==EMatch::NoMatch&&K.Remaining(0)==3;
   FS47FreeformCases L;L.Load(K.Save(),Seed);Ref&=L.Excluded(0,SkyCause)==K.Excluded(0,SkyCause)&&L.RefTriesLeft(0)==K.RefTriesLeft(0);
   K.MarkReference(0,-1);K.MarkReference(0,-1);Ref&=K.MarkReference(0,Truth)==EMatch::Closed&&K.RefTriesLeft(0)==0;
  }
  FS47FreeformCases N;N.Reset(0);Ref&=N.MarkReference(0,0)==EMatch::Closed&&N.MarkReference(2,0)==EMatch::Closed;
  Good&=Ref;Lines.Add(FString::Printf(TEXT("%s / Freeform cases: a matched reference sound strikes the sky explanation only when the take has that known source, never an unusual take, two matches at most, saved"),Ref?TEXT("PASS"):TEXT("FAIL")));
 }
 Lines.Add(FString::Printf(TEXT("%s / Freeform cases: nine data-driven cases (three of them M7's late ones: the empty post, the printed minute, the raked ground; and OUT ON THE LAND, split from the visitors: the night's records out there go to it, an older save's move over, records that disagree rule nothing out, no lead dropped at the cap), observation leads, seeded hidden cause, any two tests separate three explanations, guesses refused until supported, invalid tests release the plan, one first-test reward, the repeat test withdrawn (never offered or planned, an older save's plan cancelled and its result kept), Save/Continue keeps progress; a mystery takes an assessment that can be wrong, traces that lean different ways, its reply one day later and once, older saves unchanged; the visitors' case never locks (three tests with the wind ruled out in between), no test once one explanation is left, a conclusion clears its plan and its test is refused after, the first original's own clock kept, made-up senders"),Good?TEXT("PASS"):TEXT("FAIL")));
 return Good;
}
