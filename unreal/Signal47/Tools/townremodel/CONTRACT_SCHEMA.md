# TOWN-REMODEL contract schema (runtime <-> modellers), v1, 18 Nov 2026

Owner: runtime architect (module `S47TownRemodel`, worktree wt-jeep). Every modelling agent emits ONE contract JSON per building, exactly as below. The runtime reads nothing else from you: no coordinates are typed into C++. If a number is wrong in the contract, the game is wrong. All decisions in section 1 are final for tonight; do not reopen them, report conflicts to the lead.

## 0. Short version

- File: `<id>.contract.json`, `<id>` in `cinema | radio | feed | sheriff`. Put it in your output dir next to the FBX files (`~/Assets/townremodel-20261118/<id>/`) AND copy it to your worktree at `unreal/Signal47/Config/TownRemodel/<id>.json` (tracked in Git, this is the copy the game reads).
- Units metres, building-local frame **B** (section 2). Rectangles are always `[x0, x1, y0, y1]` with x0<x1, y0<y1 in B. Heights `z` are metres over the building's ground-floor level (B z=0 = finished ground floor).
- Everything is axis-aligned in B. No rotated walls, no curved collision. A diagonal thing is described by its bounding rect.
- You model everything at and above floor level, plus a closed foundation skirt down to z=-2.0 all round. You do NOT model steps or ramps down to the terrain: the runtime builds them from the measured terrain at your `ground_links` (the street slopes about 0.035 m per metre along the street, so every door meets the ground at a different height).
- Stairs to an upper floor ARE supported (section 1c): straight flights and flat landings only.

## 1. Decisions per building

Checked for the lot decisions: `Tools/townbuildings/design.py`, `Content/CalicheAccess/assembly.json`, `S47TownSites.cpp:628` (built rects), `S47CalicheNewHomes.cpp:35-50,452-461` (town fence road x -42..48, z 2018..2300; power line x 13..17; street lamps at road x -7, z 2030/2092/2122/2150/2184/2222/2262; houses and yards), `Config/Props/*.json`. "Road x" = world X - 8000.

### 1a. Footprint, 1b. orientation, 1d. origin

World mapping for all four (no rotation of the mesh, identical to TB2/CalicheAccess, FBX recipe unchanged):
`worldX = rootX + bx`, `worldY(height) = rootY + bz`, `worldZ = rootZ - by`. So B +y points NORTH, B +x points EAST, B z up.

| | Cinema | Radio 1420 AM | Feed & Seed | Sheriff |
|---|---|---|---|---|
| id | `cinema` | `radio` | `feed` | `sheriff` |
| root world (X, Y, Z) | 7985, 8.987393, 2162 | 8020, 4.442167, 2036.4 | 7985, 11.325557, 2202 | 7984, 7.192696, 2106 |
| front | +1 (faces east) | -1 (faces west) | +1 | +1 |
| facade plane | bx = 0 | bx = 0 | bx = 0 | bx = 0 |
| footprint B `[x0,x1,y0,y1]` | `[-24, 0, -10, 10]` | `[0, 12, -7, 7]` | `[-20, 0, -12, 4]` | `[-16, 0, -8.6, 7.4]` |
| size (along street x deep) | 20 x 24 | 14 x 12 | 16 x 20 | 16 x 16 |
| world rect X / Z | 7961..7985 / 2152..2172 | 8020..8032 / 2029.4..2043.4 | 7965..7985 / 2198..2214 | 7968..7984 / 2098.6..2114.6 |
| spec -> B (spec cm Xs, Ys) | `bx = -Ys/100`, `by = Xs/100 - 10` | `bx = +Ys/100`, `by = 7 - Xs/100` | `bx = -Ys/100`, `by = Xs/100 - 12` | `bx = -Ys/100`, `by = 7.4 - Xs/100` (MIRRORED) |
| main door E1 lands at | E1b: by=+3 -> Z 2159.0 (today 2159.4); E1a: by=-3 -> Z 2165.0 | by=+5 -> Z 2031.4 (today's door, exact) | by=-7 -> Z 2209.0 | by=+4.4 -> Z 2101.6 (today's door, exact) |
| spec footprint kept? | width yes, depth 32 -> 24 | yes | yes | yes |

Why:
- **Cinema**: the spec's 32 m depth does not fit. The town fence stands at road x -42 (world X 7958) and the Breather's entrance (S47TownSites `breather`, -62/2146) lies just beyond it; the facade stays on today's plane X 7985. 24 m leaves a 3 m yard behind (outside detour needs 2.0). Width 20 m equals today's lot (Z 2152..2172; laundry ends 2140, Feed starts 2190). Depth schedule replaces the spec's Y values behind Y=1000: **front zone Ys 0..1000 exactly as the spec** (foyer, ticket office, kiosk, both stair rooms, WC alcoves, projection room over it), **auditorium Ys 1000..2100** (11 m instead of 18; two seat blocks, about 6 rows, screen on the wall at Ys 2100 facing the foyer), **service room behind the screen Ys 2100..2400** (3 m). Re-seated openings: D8/D10 at Ys 1200, D9/D11 at Ys 1900, E2 (0,1700) and E3 (2000,1700), D12 (125,2100), D13 (1875,2100), E4 (1000,2400); the two sound screens at Ys 1150 and 1400; cross aisles at Ys about 1200 and 1900. Everything else as the spec. Rotation, no mirror: E1b lands 0.4 m from today's door.
- **Radio**: 14 x 12 fits (north: fence at Z 2019, 10 m free; south: souvenir shop starts Z 2058; east: fence at X 8048). Shifted 0.6 m north of the old box so E1 sits exactly on today's door (Z 2031.4): the buzzer, the road entry and the NPC approach stay. Depth grows 2 m east to X 8032. Earl's seat `radio.air` (8022.8, 2037.55) lands inside the control room: keep the console chair there (B about (2.8, -1.15)). The old 36 m mast, guys and aviation light are separate old nodes and are kept: do NOT model a mast (open risk: its base position is unverified; the runtime logs any old collider inside the new footprint).
- **Feed**: spec 16 (street) x 20 (deep) on today's 24 x 16 lot. The building takes the SOUTH 16 m of the lot (Z 2198..2214), which leaves an 8 m yard on the north side (Z 2190..2198) for the loading landing E2 and its descent, exactly where the spec wants them (spec +X = north with this rotation). Depth 20 reaches X 7965, 7 m inside the fence; H07's yard starts at Z 2219. Root height = today's interior floor (old root 10.375557 + 0.95 dock): the street rises to about 10.85 at the south end, so the floor cannot be lower; `S47TownUse` keeps its floor value. Keep today's tall false front (parapet about 5.2 at the street), spec heights elsewhere.
- **Sheriff**: 16 x 16, grown to the back (west, X 7968) and 1.4/2.6 m to the sides; the parking, steps and patrol car in front are untouched. MIRRORED along the street so that E1 stays on today's door (by 4.4, Z 2101.6) and the NPC graph's door/steps/car nodes stay valid. Consequence for you: spec X=0 is the NORTH end (by 7.4), spec X=1600 the south end (by -8.6); E3 (records, "west passage") is on the north wall; a mirrored plan is otherwise the same building, text on signs must of course not be mirrored.

### 1c. Second storey / stairs

**Walkable, yes.** The walker takes stacked floors and ramps from `AS47Props::AddFloor/FloorAt(X,Z,RefY)` in every area (School V2 pattern: the first floor not more than 1.0 m over the feet) and walls carry a height band (`FS47Rect::MinY/MaxY`, `S47Walker.cpp:195`). So the cinema's projection room (floor z 3.00) and both U-stairs are real and walked. Conditions for the modeller:
- A stair is straight flights + flat landings, each an axis-aligned rect. U-stair = flight A (z 0 -> 1.50), landing (z 1.50, >= 1.50 m deep), flight B (z 1.50 -> 3.00), top landing at z 3.00. 18 risers x 16.67 cm, tread 0.28, flight width >= 1.20, headroom >= 2.20 everywhere on the flights and in the ground pass-through.
- Every open side of a flight or landing has a solid balustrade/stringer wall listed in `walls` with the height band it blocks (see `z` on walls). Without it the walker would step onto the flight from the side.
- No floor over another closer than 2.2 m (the pass-through under a flight is only walkable where the flight is >= 2.2 m over it; close the rest with a wall or a cupboard listed in `walls`).
- Radio, Feed and Sheriff are single storey: no stairs. The Feed's dock/veranda and the ramps are `platforms` and `ground_links`.
- No balcony in the cinema (the spec has none).

## 2. Frame B and export

- B is your Blender scene frame: metres, Z up, origin = `root` of section 1 (on the facade plane, at ground-floor level). West-side buildings extend to -x, the radio to +x. +y is north.
- All static parts share ONE pivot at the B origin (identity transform in game). A door leaf has its pivot on its hinge axis at floor level and is modelled CLOSED; the contract gives the hinge in B.
- FBX: the house recipe (legacy exporter, `axis_forward='-Y'`, `axis_up='Z'`, `apply_unit_scale=True`, `FBX_SCALE_UNITS`, triangulated, no zero-area triangles), Blender (x,y,z) m -> UE (100x, -100y, 100z) cm. One FBX per part per LOD.
- Names: mesh `SM_TR_<Id>_<Part>` (`<Id>` = `Cinema|Radio|Feed|Sheriff`), files `SM_TR_<Id>_<Part>.fbx`, `SM_TR_<Id>_<Part>_LOD1.fbx`, `SM_TR_<Id>_<Part>_LOD2.fbx` (LOD1/2 required for `Shell`, `Structure`, `Interior`; optional for the rest; all LODs in the same frame). Parts: `Shell` (outside incl. roof, parapet, painted signs, foundation skirt), `Structure` (floors, inner walls with real openings through the full thickness, ceilings as slabs with thickness), `Interior` (fixed furniture, counters, seats, trim), `Glass`, `Fixtures` (lamp bodies, emissive signs, bulbs), `Stairs` (cinema), `Door_<DoorId>` (one per leaf; double doors `Door_<DoorId>_L` / `_R`).
- Materials: slot names `M_TR_<Id>_<Name>`; rows in `<id>-materials.json` (a JSON list) in the row format of `Tools/fieldintegration/import_recipe.py:material` (the importer uses exactly that function): `name`, `base_color_linear` [r,g,b,1], `metallic`, `roughness`, `specular`, `emission` [r,g,b] + `emission_strength` (0 = not emissive), `textures` {`base_color`, `normal`, `roughness`, `metallic`} as paths relative to the output dir (separate maps, no packed ORM), optional `uv_scale`, `normal_strength`, `texture_tint_linear`, `two_sided`, `alpha` (<1 = translucent glass), `opacity_from_base_color` + `alpha_mode` `masked` + `alpha_cutoff`. Emissive slots that the game must switch are listed in `glow` (below); everything else is static. Engine destination `/Game/TownRemodel/<Id>/`.
- Unreal asset collision: `Shell`, `Structure`, `Interior`, `Stairs`, door leaves = complex-as-simple (sight, flashlight, camera); `Glass`, `Fixtures` = none. The player never walks on mesh collision, only on the contract's rects.

## 3. The JSON

```jsonc
{
  "version": 1,
  "id": "cinema",                         // cinema | radio | feed | sheriff
  "title": "Plaza",                       // short name for logs
  "revision": "r1",                       // bump every export
  "frame": {
    "root_world_three_m": [7985, 8.987393, 2162],   // section 1, copy exactly
    "front": 1,                                      // +1 building at bx<0, -1 at bx>0
    "spec_to_local": "bx=-Ys/100; by=Xs/100-10"
  },
  "footprint": [-24, 0, -10, 10],         // outer faces of the outer walls
  "height": 7.0,                          // highest solid point (parapet)
  "hours": [17, 23.5],                    // business hours (24 h clock) that lights with "on": "open" follow; omit for round the clock.
                                          // Also allowed: {"open": [7, 18], "onair": [0, 4]} (onair is for the record: the game's own state of the show decides)
  "skirt_bottom": -2.0,

  "parts": [
    { "name": "SM_TR_Cinema_Shell", "role": "shell",      // shell|structure|interior|glass|fixtures|stairs|door
      "fbx": "SM_TR_Cinema_Shell.fbx", "lods": ["SM_TR_Cinema_Shell_LOD1.fbx", "SM_TR_Cinema_Shell_LOD2.fbx"],
      "materials": ["M_TR_Cinema_Stucco", "M_TR_Cinema_Marquee"],   // slot order as exported
      "triangles": 21840, "triangles_degenerate": 0,
      "bounds_local_m": [[-24.2, -10.2, -2.0], [0.9, 10.2, 7.0]],   // read back from the FBX, not from the plan
      "collision": "complex" }
  ],
  "materials_file": "cinema-materials.json",
  "glow": [                               // emissive slots the game drives (parameter EmissiveFactor)
    { "part": "SM_TR_Cinema_Fixtures", "slot": "M_TR_Cinema_Bulb", "group": "sign", "max": 4.0 }
  ],                                      // group: sign (dusk to closing) | night (all night) | room:<roomId> (with that room's lamps) | always | onair (1420 AM only: while Earl's show is on the air)

  "rooms": [                              // every walkable room, also corridors, stair rooms, WC
    { "id": "foyer", "name": "Foyer", "kind": "public",   // public|staff|service|corridor|stairs|wc
      "rect": [-10, 0, -5, 5],            // clear inside faces
      "floor": 0.0, "ceiling": 3.6,
      "dead_end": false }                 // true only for WC and calm rooms with one door
  ],
  "platforms": [                          // walkable slabs outside the rooms, at their own height
    { "id": "stoop_E1b", "kind": "stoop", "rect": [0, 1.2, 2.0, 4.0], "z": 0.0 }   // stoop|veranda|dock|landing|yard
  ],

  "walls": [                              // SOLID wall segments only; a door opening is simply a gap between two segments
    { "id": "front_a", "rect": [-0.30, 0, -10, -3.9], "z": [-0.5, 3.0] },   // z = [lowest, highest] FLOOR LEVEL from which this wall blocks
    { "id": "booth_front", "rect": [-4.15, -4.0, -5, 5], "z": [2.5, 3.5] }   // an upper-floor wall
  ],
  // z band rule: a ground-floor wall is [-0.5, 2.0]; a wall of the floor at 3.00 is [2.5, 5.0]; a wall through both storeys
  // (outer walls of the front zone, stair balustrades) is [-0.5, 5.0]. Windows are NOT gaps: the wall runs solid past them.

  "doors": [
    { "id": "E1b", "spec": "E1b", "kind": "exterior",     // exterior|interior
      "at": [0, 3.0], "axis": "y",        // centre of the opening on the wall's centre line; axis = the direction the WALL runs (x or y)
      "width": 1.8, "height": 2.2, "floor": 0.0,
      "rooms": ["foyer", "outside:street"],              // [inside, other side]; outside:street|outside:north|outside:south|outside:back
      "leaves": [                         // [] = open archway; 1 or 2 leaves
        { "part": "SM_TR_Cinema_Door_E1b_L", "hinge": [0, 2.1], "swing_deg": 95, "opens_to": "foyer" },
        { "part": "SM_TR_Cinema_Door_E1b_R", "hinge": [0, 3.9], "swing_deg": -95, "opens_to": "foyer" }
      ],                                  // swing_deg: rotation about +z (counter-clockwise seen from above) from closed to open
      "start": "open",                    // open|closed|locked. locked ONLY for doors no route needs (private WC never; a store cupboard may)
      "use": "cinema" }                   // main street door only: today's interact key cinema|feed|sheriffDoor|radioLobbyDoor; else omit
  ],

  "windows": [
    { "id": "W_kiosk", "at": [0, -7.5], "axis": "y", "width": 1.6, "sill": 0.9, "head": 2.1,
      "rooms": ["kiosk", "outside:street"], "barred": false,
      "peek": true,                       // can a person outside look in here?
      "peek_stand": [1.0, -7.5] }         // where they stand (outside), required when peek is true
  ],

  "stairs": [                             // cinema only
    { "id": "stair_n", "rooms": ["stair_n", "booth"], "width": 1.3,
      "flights": [ { "rect": [-7.5, -5.0, 6.2, 7.5], "axis": "x", "z": [1.5, 0.0] },     // z = [height at the rect's low end of that axis, height at its high end]
                   { "rect": [-7.5, -5.0, 7.7, 9.0], "axis": "x", "z": [1.5, 3.0] } ],
      "landings": [ { "rect": [-9.0, -7.5, 6.2, 9.0], "z": 1.5 }, { "rect": [-5.0, -4.2, 7.7, 9.0], "z": 3.0 } ] }
  ],

  "furniture": [                          // everything that blocks walking and is not a wall
    { "id": "seats_w", "rect": [-20, -12, -6.5, -0.8], "z": [0.0, 1.1], "floor": 0.0,
      "tall": false }                     // tall = opaque and >= 1.8 m: breaks sight, can be a hide
  ],

  "use_spots": [                          // what the player or an NPC uses; required ids in section 4
    { "id": "ticket_booth", "room": "ticket", "stand": [-1.2, 8.0], "look": [-0.4, 8.0, 1.2] }   // stand = feet of the user, look = the point they face
  ],
  "npc_spots": [                          // required ids in section 4
    { "id": "ticket_seat", "room": "ticket", "pose": "sit", "at": [-0.9, 8.6], "face": [-0.9, 7.0], "seat_z": 0.47 }   // pose stand|sit|lean
  ],

  "lights": [
    { "id": "foyer_1", "room": "foyer", "at": [-5, 0, 3.3], "type": "point",   // point|spot|rect|tube ; at = [x, y, z] of the glowing surface
      "color": [1.0, 0.78, 0.52], "lumens": 650, "reach": 8.0, "shadow": true,
      "on": "open",                       // open (business hours) | night (dusk to dawn) | always | sign (dusk to closing) | show (cinema hall, projector) | onair (1420 AM: lit only while Earl's show is on the air, 00 to 04 by the game's own radio state; write "on": "onair", no "schedule" field) | never (dead fixture)
                                          // lumens are the fixture's REAL output (troffer about 2600, can 700, desk lamp 350): the game scales all of them by one factor (s47.TownRemodelLight, 0.1)
      "aim": [-5, 0, 0] }                 // spot/rect only
  ],

  "hides": [                              // real hides only: opaque, >= 1.4 m high or enclosed; glass and low decor never
    { "id": "h_screen_w", "room": "hall", "at": [-11.9, -2.0], "kind": "behind", "cover": ["soundscreen_w"] }   // behind|under|inside
  ],

  "routes": [                             // at least two escapes ending in DIFFERENT exterior doors; plus the loops of the spec
    { "id": "escape_back", "kind": "escape", "path": ["foyer", "D7", "hall", "D9", "corr_s", "E2"] },   // rooms and doors alternating, last = exterior door
    { "id": "loop_big", "kind": "loop", "path": ["foyer", "D3", "stair_s", "D5", "corr_s", "D12", "service", "D13", "corr_n", "D6", "stair_n", "D4", "foyer"] }
  ],

  "ground_links": [                       // one per exterior door (and per dock/veranda edge the public may use): the runtime builds the descent
    { "id": "g_E1b", "door": "E1b", "kind": "steps",     // steps | ramp
      "top": [0, 1.2, 2.0, 4.0],          // the slab at door level (a platform rect or the threshold strip)
      "dir": "+x", "width": 2.0 }         // direction of descent (+x|-x|+y|-y); ramp: add "run": 9.0
  ],

  "anchors": [                            // signs, posters, boards and other things the runtime hangs or reads
    { "id": "poster_n", "kind": "poster", "at": [0.16, 7.0, 1.51], "normal": [1, 0], "size": [1.073, 1.61] }
    // kind: poster|sign|marquee|board|buzzer|phone|screen|onair|photo ; normal = outward direction in B (x, y); size = [width, height]
  ],

  "exterior": {
    "lot": [-27, 4, -10, 10],             // the ground you assume free around the building
    "parking": [ { "at": [3.2, -1.0], "along": "y" } ],   // existing parking you keep clear (do not invent new)
    "street_view": [12, 0],               // where a person stands in the street to see the whole front
    "yard_view": [-26.5, 0]               // where a person stands behind the building
  },

  "views": [                              // optional: cameras you want in the picture tour; the runtime adds one per room anyway
    { "name": "hall-from-screen", "at": [-20.5, 0, 1.6], "look": [-11, 0, 1.4] }
  ],
  "notes": [ "anything the runtime must know: deviations from the spec, what is decor only" ]
}
```

## 4. Required content per building

Rules for all (the runtime's SelfTest fails the building otherwise, and the building stays OFF):
1. Every room has a `rooms` row; every room is reachable from the main street door through `doors` (walker radius 0.27 m: no gap under 0.90 m, spec minimum 1.20 clear, walking lines 1.40).
2. No `furniture` rect overlaps a `walls` rect or a door's swing/passage strip (door width x 1.0 m each side) or a flight.
3. At least two exterior doors and two `routes` of kind `escape` ending in different exterior doors; with the main door blocked every non-dead-end room still reaches an exterior door; with any single interior door blocked likewise.
4. Every `use_spots.stand` and `npc_spots.at` lies in its room, 0.35 m clear of walls and furniture (a `sit` spot may sit inside its own chair's furniture rect if the chair is listed with `"seat": true`).
5. Every exterior door has a `ground_links` row. Every room has at least one light. At least one `hides` row per building, two for cinema and sheriff.
6. Doors needed by a route start `open` or `closed`, never `locked`.

Required ids (add more freely):

| building | `use_spots` | `npc_spots` | `anchors` | other |
|---|---|---|---|---|
| cinema | `ticket_booth` (customer side of the window), `kiosk`, `projector` (in the booth), `hall_seat` (a seat the player can take a look from) | `ticket_seat` (sit), `kiosk_clerk`, `projectionist`, `usher` (foyer by D7), `patron_1..3` (sit, hall) | `poster_n` at B (0.16, +7.0, 1.51) and `poster_s` at B (0.16, -7.0, 1.51), normal (1,0), size 1.073 x 1.61: today's two poster prints STAY exactly there (world X 7985.162, Z 2155 and 2169, centre 1.51 m over the floor) and are not moved by the runtime, so model a flat poster-case back board whose front face is at bx = +0.16 behind each (frame clear opening at least 1.12 x 1.66, nothing in front of the print, no glass over it), `marquee`, `screen` (hall), `booth_port` (projection window, for the beam) | door `use: "cinema"` on E1b; windows of the booth toward the hall as `windows` with `peek: false` |
| radio | `radio_board` (public notice/request board in the reception, on a wall: stand + look), `console` (control room), `tape_shelf` (archive) | `air_seat` (sit at the console; keep world (8022.8, 2037.55) = B (2.8, -1.15) if the plan allows), `reception_desk`, `staff_coffee` | `buzzer` (outside by E1, z 1.35), `onair` (over D2 or the studio door), `sign_1420` (facade), `studio_window` (street window: kind `photo`, size of the glazed opening) | door `use: "radioLobbyDoor"` on E1; the street window is a `windows` row with `peek: true` |
| feed | `feed_counter` (customer side; the counter itself is furniture), `price_board` (anchor too), `office_desk`, `dock_edge` | `clerk` (behind the counter), `customer` (Eloy at the counter at noon), `office_seat` (sit), `dock_hand` | `sign_feed` (painted FEED & SEED on the false front), `price_board` (wall or post by the counter, size 0.9 x 0.6) | door `use: "feed"` on E1; platforms: `veranda` along the street front, `dock` at E2; ground_links: E1 steps + a ramp along the veranda from the north, E2 ramp on the north side, E3 steps |
| sheriff | `front_counter` (reception), `sheriff_desk`, `dispatch_radio`, `map_board`, `files` (records), `coffee` | `desk_seat` (sit, sheriff's office), `dispatch_seat` (sit), `board_stand`, `coffee_stand`, `files_stand`, `window_stand` (at a street window, looking out), `door_in` (just inside E1) | `sign_sheriff` (facade), `map` (wall map), `notice_board` (reception) | door `use: "sheriffDoor"` on E1; barred windows `barred: true`, `peek: true` on the street side |

## 4a. Added 18 Nov evening (integration round 1)

- **`hours`**: `[from, to]`, or `{"open": [from, to], "onair": [0, 4]}` (1420 AM: the house also counts as open while the show is on the air), or `{"open": "18:00", "close": "23:30", "open_days": ["fri", "sat", "sun"]}`.
- **`closed_entry`** (top level, or inside `hours`): the id of ONE exterior door with a leaf. Outside the hours the game shuts the exterior doors and locks every exterior door except this one FROM OUTSIDE (prompt "Locked"); from inside every door always opens (nobody is locked in), and at opening time the doors whose `start` is `open` are opened again. No `closed_entry`: nothing ever locks (1420 AM at night: E1 shut, not locked).
- **`sign_until`**: `"dawn"` (default: lights and glow with `sign` burn dusk to dawn) or `"closing"` (go out at closing time, a marquee).
- **Lights**: `"on": "onair"` and glow group `"onair"` (1420 AM). Lumens are real fixture values; the game gives `point`/`spot` 0.10 of them and `rect`/`tube` 0.06 (`s47.TownRemodelLight`, `s47.TownRemodelLightRect`). Keep white rooms' surfaces under about 0.55 linear.
- **`ground_props`**: things that stand on the terrain, whose height you cannot know (tank, drums, propane cage, lean-to, apron slab). Model each as its own part with **role `ground`**, pivot at the middle of its base at z 0 with 15 cm of foot below the pivot, +x of the part = B +x at yaw 0. List it: `{"id": "stock_tank", "part": "SM_TR_Feed_Ground_Tank", "at": [4.2, 1.0], "yaw_deg": 0, "rect": [3.4, 5.0, 0.2, 1.8]}`. The game seats it on the lowest ground under its `rect` corners and turns it by `yaw_deg` (counter-clockwise seen from above); `rect` (optional, B frame, outside the footprint) blocks the walker and the truck. Not for anything on a platform or attached to the building.
- **Open platform edges**: the walker cannot step off a platform (veranda, dock, stoop) except down a `ground_links` row; an edge without a rail is an invisible stop, not a drop. If people should get down somewhere, give that edge a `ground_links` row (steps or ramp).
- **Glass**: every slot named `...Glass` becomes the project's translucent window glass (opacity at most 0.22, two-sided, glossy) whatever the row says; `opacity`, `alpha` and `blend: "translucent"` all mean the same.
- **Material rows**: `emission` + `emission_strength` or `emissive` (colour) + `glow_max` both work. `uv_metres_per_repeat` is NOT read: author the UVs in metres per repeat yourself or give `uv_scale`.
- **Late test**: `-S47Freeform -S47Relaunched -S47TownRemodel=<ids> -S47TownRemodelTest` must print `S47: town remodel test PASS`.

## 4c. Look lift (18 Nov night, integration): what the game and the importer honour

All optional; contracts without them read as before. `check_contract.py` accepts every field below (it ignores keys it has no rule for).

| Where | Field | Honoured by | What |
|---|---|---|---|
| `parts[]` | `"role": "dirt"` or `"dirt": true` (on a `fixtures` part) | checker, importer, runtime | decal sheet: no collision, no shadow, never Nanite |
| `parts[]` | `nanite`, `nanite_fallback` | importer | Nanite on/off for the part (wins over the role rule: shell, structure, stairs, interior of 1,500+ triangles), fallback share (100 % walls, 50 % furniture). A part with a translucent slot stays non-Nanite and is listed in the import report `look.nanite_blocked` |
| `parts[]` | `vertex_dirt`, `vertex_alpha`, `displacement` | importer (look instances) | the `Dirt` colour layer is read; decal strength in vertex alpha; displaced slots (only on a Nanite part) |
| top | `uv0_units: "m"` | importer | UV0 in metres: the look textures tile by their size in metres; absent: the row's `uv_scale` |
| `rooms[]` | `lux`, `night_lux` | runtime (`s47.TownRemodelLightMode 1`, default) | target light level (game scale; defaults in `Config/TownRemodel/_look.json`: bright institutional 5, work 3.5, dim 2, low 1, cinema hall 0.35; night 0.4) |
| `lights[]` | `source` [w, h] m, `radius` m, `cone` [inner, outer] deg, `kelvin`, `shadow_rank`, `flicker` (`tube`, `dying`, `neon`, `hum`), `fixture` (`troffer`, `desk`, `globe`, `canopy`, `bulkhead`, ...), `glow_slot` | runtime | the fixture's shape; one shadowed troffer per room (rank 0, else nearest the middle), at most 3 shadowed bulbs and 6 shadows per room, 1 per outside face; a `desk` point becomes a downward spot; the light and its `glow_slot` flicker together |
| top | `fx` | NOT yet (read by nobody tonight) | Niagara anchors (NIAGARA.md) |
| top | `look` | NOT yet | post-process boxes |
| `anchors[]` | `part`, `slot` (e.g. the cinema `screen`), `peek_target`, `look_role`, `shadow` | accepted, not used yet | |

Exterior lights (`room` `outside:*`) give 0.25 of their lumens in mode 1 (`exterior_share`). `-S47TownRemodelLightMode=0` gives the old flat shares for a before picture.
Generated steps (`ground_links` steps): risers of at most 18 cm; a flight of three or more risers gets a 20 cm cheek wall on each side (in the walk too).
Cinema: the two poster prints hang on `poster_n` / `poster_s` (the runtime places them; FS47CinemaPosters binds only to the old shell).

## 4d. Look lift round 2 (19 Nov, integration): also honoured

- `ground_links[].material`: the slot (one of your `M_TR_<B>_*` rows) the generated steps or ramp wear; without it `Config/TownRemodel/_look.json` `steps.<building>` gives tread and cheek. The cube faces take the material's metre tiling scaled by the piece's size.
- `fx[]`: `projector_beam` with `from`/`to` anchors (only while the `show` glow is lit), `haze` and `steam` with `at` (and `room`), `motes` with `at` + `extent` (half box, metres) or `light`. Moths as before. `sparks`, `chaff`, `drip`, `flies`, `paper`, `litter` are read and not drawn yet.
- `windows[].peek_target`: the picture tour's `-fromstreet` view of that NPC spot stands at the window's `peek_stand`.
- The runtime puts a gravel strip at your footing and moves the street lot under your front: do not model a gravel apron.

## 4b. Check it yourself before you hand over

`python3 unreal/Signal47/Tools/townremodel/check_contract.py <your>.contract.json` (pure Python, no Blender; in branch `claude/town-runtime-20261118`, worktree `/home/tom/scratch-bm/wt-jeep`, run it from there: `python3 /home/tom/scratch-bm/wt-jeep/unreal/Signal47/Tools/townremodel/check_contract.py <file>`). It runs the same rules as the game's SelfTest (walker radius 0.27 flood fill over your walls, furniture, floors and stairs) and prints `PASS` or every violation. `--map out.txt` writes an ASCII plan of what the walker can reach. A worked example of a whole contract (sheriff, generated from the spec, grey-box furniture) is `Tools/townremodel/example/sheriff_example.json`, made by `example/make_sheriff_example.py`.

## 5. What the runtime does with it (so you know what matters)

- `parts` -> static meshes at the root; `doors.leaves` -> swinging leaves with use prompts and saved state; `walls`/`furniture` -> walk colliders with height bands; `rooms`/`platforms`/`stairs` -> stacked floors; `ground_links` -> steps or ramp to the terrain, walkable; `lights` -> real lights on the game's schedule (old lights of the lot removed); `glow` -> emissive on/off; `use_spots`/`npc_spots`/`anchors` -> the existing counters (radio board, feed counter), NPC day spots, event places (door visits, peeks at `windows.peek`), cinema posters, review cameras.
- The old building of the lot is retired only while the remodel of that building is ON (`-S47TownRemodel=<ids>|all`). Missing contract or mesh: old building stays.
- Not yours: old merged-mesh trims (lead/runtime), mast, existing parked cars, street lamps, the gas station (untouched, incl. FILM COUNTER / CALICHE DRUG PHOTO AGENCY), the star sky.
