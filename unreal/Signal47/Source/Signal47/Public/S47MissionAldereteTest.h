#pragma once
class AS47Web;
// MISSION-ALDERETE-20261115: opt-in -S47Freeform -S47MissionAldereteTest (with -S47FarmV2 for V2; without it the v1 house's ground floor).
// From the ordinary Freeform start (developer case 0, isolated /tmp UserDir, the first shift done, night 1 at 21:40) through «Signalet ved
// Alderete»: route A (the windmill's second fix, the yard, the kitchen note, the house's window light, steps and voice, the barn from the
// pasture fence, a photograph, the full report at SARO, the same photograph credited once), route B (the yard's blink straight to the barn,
// the scene waiting while another dramatic event has the place, leaving in the middle, a save and load, the side opening's photograph),
// the missed photograph (provisional report, the next night's measurement, a new series without the house, the full report), and dawn
// ending a series with the NOW row and the notes kept; E (FARM-HORROR-20261116): the place at night, each scene of S47FarmScares (starts,
// behaves, goes, once a visit, the way out), straight into the barn first. Plus the frame's and the mission's self-tests. A line per check, a screenshot at
// every step, and at the end "S47 Mission Alderete PASS/FAIL n/m". Teleports between stops (the routes themselves are FarmV2RouteTest's).
namespace S47MissionAldereteTest { void Update(AS47Web* Web); }
