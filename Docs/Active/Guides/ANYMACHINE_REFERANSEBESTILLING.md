# Bestilling av referanseark til ChatGPT (AnyMachine-metoden)

**20. november 2026.** Tom: «DETTE må tas tak i», med referanser fra GPT. Metoden står i [ANYMACHINE_PIPELINE](ANYMACHINE_PIPELINE.md). Hvert objekt trenger ark før modelleringen kan starte. Lim inn fellesteksten og ett objekt om gangen i ChatGPT.

**Legg bildene i:** `~/scratch-bm/refs/anymachine-20261120/<objekt>/` med navnene `turn.png` (seks retninger), `close1.png`, `close2.png` osv. Ikke i Git.

## Rekkefølge

| # | Objekt | Ark | Hvorfor først |
| --- | --- | --- | --- |
| 1 | Jeep 2: dashbord, panser og skjermer | 1 + 3 | Kritikerne ga 5/10. Tom har allerede firebildearket og dashbordbildet i `~/scratch-bm/refs/jeep-20261117/`. |
| 2 | Parabolantenne med feste, drev og koblingsboks | 1 + 3 | Array-reparasjonen blir noe man kan se og følge. |
| 3 | Nødaggregat | 1 + 2 | Aggregatet skal få funksjon ved strømbrudd (FIX10-2). |
| 4 | Dør og luke: ståldør med karm, kabelluke i bakken | 1 + 2 | Hengsler på målte akser brukes om igjen overalt. |
| 5 | Mottaker (rack) | 1 + 3 | Viktigste objekt på SARO. |
| 6 | Telex/skriver | 1 + 2 | Array-utbruddet leses nå fra utskriften. |
| 7 | Feltkamera | 1 + 2 | Foto skal være høydepunktet. |

## Fellestekst (lim inn først i hver bestilling)

```text
You are making reference sheets for a 3D modeller. Setting: rural New Mexico, April 1986. Everything is
used, maintained equipment from the 1960s–1980s: worn paint, dust, chipped edges, no rust-bucket wrecks.
Rules for every sheet:
- Plain mid-grey background, flat even studio light, no dramatic shadows, no people, no scenery.
- Orthographic views (no perspective) unless I ask for a three-quarter view.
- The same object, same proportions, same colours and same details in every view and every sheet.
- No real brands, logos, badges or model names. Use invented names only where a label is needed.
- Label each view in small plain text (FRONT, LEFT, REAR, RIGHT, TOP, 3/4) and add a scale bar in
  centimetres.
- Show how it is built: fasteners, hinges, seams, brackets, cables and where they go. A modeller must be
  able to tell what is a separate part.
- Image size: as large as you can make it, landscape.
```

## 1. Jeep 2

```text
OVERALL SHEET: a generic open-top 4x4 utility vehicle from around 1980, short wheelbase, flat fenders,
upright windscreen that folds, roll bar with one spotlight, spare wheel on the tailgate, cream paint with
dust and stone chips, black steel wheels. Not a copy of any real make: no brand grille pattern, no badge.
Low, flat bonnet whose top is level with the fender tops; slim fender flares. Six views: FRONT, LEFT,
REAR, RIGHT, TOP, 3/4 front. Length about 3.8 m.

CLOSE-UP SHEET 1 (bonnet and cowl): six panels: bonnet hinge at the cowl, bonnet latch and rubber
catches, cowl vent, windscreen frame hinge and its clamps, wiper motor, fender-to-body seam.
CLOSE-UP SHEET 2 (fenders and front): fender flare edge with its fasteners, headlight bucket and rim,
indicator lamp, bumper and tow hook, grille seen straight on, front leaf spring shackle.
CLOSE-UP SHEET 3 (dashboard, seen from the driver's seat and straight on): painted steel dash with
rivets and a pressed seam, round speedometer and three small gauges, row of pull switches with labels
(LIGHTS, WIPER, FAN), ignition key, a CB radio on a bracket under the dash with its microphone on a
clip, an AM radio, glovebox door with a visible hinge, steering column and thin three-spoke wheel.
```

## 2. Parabolantenne

```text
OVERALL SHEET: one dish of a small 1970s radio telescope array. Solid white-painted aluminium dish about
4 m across with a feed horn on three struts, on a steel pedestal with a concrete foot. Elevation and
azimuth are driven by electric motors through visible gearboxes. A grey junction box on the pedestal with
conduit running down into the ground, a hand crank socket, a ladder with cage, a stencilled dish number
(S-03). Six views: FRONT, LEFT, REAR, RIGHT, TOP, 3/4 rear.

CLOSE-UP SHEET 1 (drives): elevation gearbox with motor and sector gear, azimuth ring and pinion,
limit switches with their cams, brake, hand crank socket, grease nipples.
CLOSE-UP SHEET 2 (signal path): feed horn and its low-noise amplifier box, coaxial cable clipped down a
strut, cable loop at the elevation axis, connector panel, cable entering the junction box, earth strap.
CLOSE-UP SHEET 3 (junction box, door open): fuse holders, two relays, terminal strip with numbered
wires, a splice in a cable, a handwritten service tag, door hinge and latch, conduit gland at the bottom.
```

## 3. Nødaggregat

```text
OVERALL SHEET: a 1970s diesel standby generator set on a steel skid, about 1.6 m long, faded green
engine, grey alternator, radiator with guard, exhaust with silencer going up, a 20-litre day tank on a
bracket, battery in a tray, control panel on the alternator end. Six views.

CLOSE-UP SHEET 1 (controls): panel with voltmeter, frequency meter, hour counter, START/STOP buttons,
a big changeover switch marked MAINS / OFF / GENERATOR, warning lamps, a pull cable for manual stop.
CLOSE-UP SHEET 2 (service points): fuel filler and sight glass, fuel tap and hose to the pump, oil
dipstick, air filter, battery terminals, hand-crank dog, anti-vibration mounts bolted to the floor.
```

## 4. Dør og luke

```text
OVERALL SHEET A: an industrial steel door in a steel frame set in a concrete block wall, 0.9 x 2.05 m,
painted teal green, wire-glass vision panel, three butt hinges, lever handle, deadbolt, door closer at
the top, kick plate. Views: FRONT (closed), REAR (closed), EDGE (hinge side), EDGE (latch side),
TOP (door open 45 degrees), 3/4 with the door open 90 degrees.
OVERALL SHEET B: a steel cable-trench hatch in the ground, 0.8 x 0.8 m, checker plate, two hinges, a
recessed lifting ring, a hasp with padlock, a concrete collar. Views: TOP closed, TOP open, SIDE open
90 degrees showing the stay arm, 3/4, underside of the lid, section through the collar.

CLOSE-UP SHEET: door hinge with its pin and knuckles, strike plate and latch bolt, door closer arm
and bracket, threshold, hatch hinge, hatch stay arm locking notch.
```

## 5. Mottaker

```text
OVERALL SHEET: a 19-inch equipment rack, 1.9 m tall, grey, holding a 1970s radio astronomy receiver:
from the top a blank panel with a loudspeaker grille, a receiver unit with a large tuning knob and a
frequency counter with red seven-segment digits, a signal strength meter panel with two moving-coil
meters, a small round oscilloscope unit, a patch panel with BNC connectors and short cables, a
reel-to-reel tape recorder with 7-inch reels, a chart recorder with paper coming out, a power
unit with a key switch at the bottom. Invented maker's name "HALVERSEN" in small letters. Views: FRONT,
LEFT, REAR (cables and ventilation), RIGHT, TOP, 3/4.

CLOSE-UP SHEET 1 (receiver unit): tuning knob with its skirt and index, band switch, RF gain and AF
gain knobs, mode switch, counter window, headphone jack, rack screws and handles.
CLOSE-UP SHEET 2 (meters and scope): meter faces with scales, zero-adjust screws, oscilloscope bezel and
graticule, focus and intensity knobs, toggle switches with engraved labels.
CLOSE-UP SHEET 3 (recorders): tape path with heads, capstan and pinch roller, transport levers, VU
meter, chart recorder pen arm, paper drive sprockets, tear bar.
```

## 6. Telex/skriver

```text
OVERALL SHEET: a 1970s teleprinter on its own steel stand, beige and brown, keyboard with round keys,
platen with continuous paper from a roll at the back, paper tape punch on the left side, a clear cover
over the print mechanism, a mains switch and a LINE / LOCAL switch. Six views.

CLOSE-UP SHEET 1: keyboard corner and key shapes, print head and ribbon spools, paper path and tear
edge, paper roll holder, tape punch and chad box, cover hinge.
CLOSE-UP SHEET 2: a strip of printed output on the paper (a time, a dish number and a bearing in
degrees, in a dot-matrix style typeface), the bell, the rear connector plate, the stand's feet.
```

## 7. Feltkamera

```text
OVERALL SHEET: a 35 mm single-lens reflex camera from the late 1970s, black body with brass showing at
the edges, a 50 mm lens, a leather strap, invented name "ORTEGA 35" on the prism. Views: FRONT, BACK,
TOP, BOTTOM, LEFT, 3/4. Scale bar; body about 14 cm wide.

CLOSE-UP SHEET 1: top plate with shutter speed dial, film advance lever, frame counter window, shutter
button, rewind crank, hot shoe; lens barrel with aperture ring and focus scale.
CLOSE-UP SHEET 2: back open showing the film chamber, take-up spool and pressure plate; a 135 mm
telephoto lens beside the body; a bulb-type flash unit on a bracket with its coiled cable; the
viewfinder eyepiece.
```

## Når arkene er levert

Hvert objekt følger regelen for viktige objekter: deleliste, ett byggeskript, sammenligning mot arket, planlagt andre runde, baking, og en kritiker i spillet. Én modell om gangen, flere timer per objekt.
