#pragma once
class AS47Web;
// MOTEL-ROUTE-FREEFORM (skive H, 19 November 2026): the Sierra Motor Court's routes walked in Freeform by the walker itself, opt-in
// -S47Freeform -S47MotelV2RouteTest with a UserDir under /tmp (developer case 0). The old route test entered through chapter four and
// went out with it. The walker's own gait (TestMove through its collision and floor lookup; placed only at a route's start) walks the
// lot, the office, the south walk with the telephone and the ice machine, the eight room doors, room 6's door, the rear way to the
// pool, and every route back the other way; at each stop the floor under the feet is the motel's own (FS47MotelV2::FloorAt and the
// rendered surface), the things there answer the eye ray, and the office's night bell is the one E reaches. Room 6 itself has no way
// in from Freeform (US47World::GoRoom6 has had no caller since chapter four): the test calls it and LeaveRoom6 directly, says so, and
// walks on from where the player is put back. One line per route, "S47 MotelV2 route <name> PASS/FAIL" with where the walker stopped
// (SARO's x and z, metres) and what held it, and at the end "S47 MotelV2 routes PASS/FAIL n/m". API-driven input, not a human playtest.
namespace S47MotelV2RouteTest { void Update(AS47Web* Web); }
