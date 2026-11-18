# Inventargrafikk for feltnotatboka

**Status** Under arbeid. **Gjelder** Inventarbildene til Kit i Unreal. **Sist kontrollert** 18. november 2026.

79 inventar-ID-er har bilde. 69 er nye tegninger, og 7 bruker tidligere laget grafikk. Tre rader deler bilde med samme gjenstand i en annen tilstand. Spillkoden leverer hvor utstyret er, antall, batteri, lagerstatus og hvilke handlinger som er tilgjengelige.

[Kontaktark](Inventar/oversikt.jpg) · [Maskinlesbart filkart](Inventar/inventar.json) · [Innbygging i Unreal](TIL_CLAUDE.md)

Kildelista ble kontrollert mot `S47Holdings.cpp`, `US47Flow::KitItems` og de 20 oppgraderingene i `FS47Openings::Defs`. Alle grafikkfilene under er 384 × 384 PNG med alfa. Utstyrsnavnene følger den engelske spillteksten.

## On me

| Utstyr | Stabil ID |
| --- | --- |
| [Notebook](Inventar/Ikoner/notebook.png) | `notebook` |
| [SARO jacket](Inventar/Ikoner/jacket.png) | `jacket` |
| [Papers](Inventar/Ikoner/papers.png) | `papers` |
| [Station keys](Inventar/Ikoner/station_keys.png) | `station_keys` |
| [Field camera](Inventar/Ikoner/camera.png) | `camera` |
| [Fast film and a better lens](Inventar/Ikoner/kit_film.png) | `kit:film` |
| [Image intensifier](Inventar/Ikoner/kit_night_camera.png) | `kit:night_camera` |
| [135 mm telephoto](Inventar/Ikoner/kit_zoom_lens.png) | `kit:zoom_lens` |
| [Flash unit](Inventar/Ikoner/kit_flash.png) | `kit:flash` |
| [Flashlight](Inventar/Ikoner/flashlight.png) | `flashlight` |
| [Field radio](Inventar/Ikoner/walkie.png) | `walkie` |
| [Geiger counter](Inventar/Ikoner/geiger.png) | `geiger` |
| [Survey magnetometer](Inventar/Ikoner/kit_magnetometer.png) | `kit:magnetometer` |
| [Field recorder](Inventar/Ikoner/recorder.png) | `recorder` |
| [Better field recorder](Inventar/Ikoner/kit_field_recorder.png) | `kit:field_recorder` |
| [Stones](Inventar/Ikoner/stones.png) | `stones` |
| [Cigarettes](Inventar/Ikoner/cigarettes.png) | `cigarettes` |
| [Lighter](Inventar/Ikoner/lighter.png) | `lighter` |
| [A nickel](Inventar/Ikoner/nickel.png) | `nickel` |
| [Reel 047](Inventar/Ikoner/reel.png) | `reel` |
| [Paid parcel](Inventar/Ikoner/parcel.png) | `parcel` |
| [Not on me](Inventar/Ikoner/left.png) | `left` |

## Field case

| Utstyr | Stabil ID |
| --- | --- |
| [Sample jars](Inventar/Ikoner/jars.png) | `jars` |
| [Sample bags](Inventar/Ikoner/bags.png) | `bags` |
| [Setting casts](Inventar/Ikoner/casts_setting.png) | `casts_setting` |
| [Plaster casts](Inventar/Ikoner/casts.png) | `casts` |
| [Casting plaster](Inventar/Ikoner/plaster.png) | `plaster` |
| [Flagging tape](Inventar/Ikoner/flagging.png) | `flagging` |
| [Work gloves](Inventar/Ikoner/gloves.png) | `gloves` |
| [Empty jars](Inventar/Ikoner/jars_spare.png) | `jar` |

## In the truck

| Utstyr | Stabil ID |
| --- | --- |
| [Truck keys](Inventar/Ikoner/truck_keys.png) | `truck_keys` |
| [Vehicle fuel](Inventar/Ikoner/vehicle_fuel.png) | `vehicle_fuel` |
| [In the truck](Inventar/Ikoner/load.png) | `load` |
| [Spare wheel](Inventar/Ikoner/spare.png) | `spare` |
| [Cans of radiator water](Inventar/Ikoner/water.png) | `water` |
| [Tow rope and come-along](Inventar/Ikoner/rope.png) | `rope` |
| [Fence wire](Inventar/Ikoner/wire.png) | `wire` |
| [Thermos](Inventar/Ikoner/thermos.png) | `thermos` |
| [Paid parcel](Inventar/Ikoner/parcel.png) | `parcel_loaded` |
| [Mud-and-sand tires](Inventar/Ikoner/kit_truck_tires.png) | `kit:truck_tires` |
| [Bed rack and tie-downs](Inventar/Ikoner/kit_truck_rack.png) | `kit:truck_rack` |
| [Auxiliary tank](Inventar/Ikoner/kit_truck_tank.png) | `kit:truck_tank` |
| [Engine rebuild](Inventar/Ikoner/kit_truck_engine.png) | `kit:truck_engine` |
| [Driving lamps](Inventar/Ikoner/kit_truck_lamps.png) | `kit:truck_lamps` |
| [Roof light bar](Inventar/Ikoner/kit_truck_lightbar.png) | `kit:truck_lightbar` |
| [Roof spotlight](Inventar/Ikoner/kit_spotlight.png) | `kit:spotlight` |
| [Direction finder loop](Inventar/Ikoner/kit_rdf.png) | `kit:rdf` |
| [Field cot](Inventar/Ikoner/kit_cot.png) | `kit:cot` |

## At SARO

| Utstyr | Stabil ID |
| --- | --- |
| [Operating budget](Inventar/Ikoner/budget.png) | `budget` |
| [Jars for the bench](Inventar/Ikoner/jars_bench.png) | `jars_bench` |
| [Casts to shelve](Inventar/Ikoner/casts.png) | `casts_in` |
| [Casts on the shelf](Inventar/Ikoner/casts_shelf.png) | `casts_shelf` |
| [Empty jars in stores](Inventar/Ikoner/jars_spare.png) | `jars_spare` |
| [Control fuses](Inventar/Ikoner/fuse.png) | `fuse` |
| [Compatible relays](Inventar/Ikoner/relay.png) | `relay` |
| [Donor controllers](Inventar/Ikoner/donor.png) | `donor` |
| [Antenna drive motors](Inventar/Ikoner/drive_motor.png) | `drive_motor` |
| [Feed-cable splices](Inventar/Ikoner/splice_kit.png) | `splice_kit` |
| [Fluorescent tubes](Inventar/Ikoner/tubes.png) | `tubes` |
| [Fuel cans](Inventar/Ikoner/fuel.png) | `fuel` |
| [Film stock](Inventar/Ikoner/film.png) | `film` |
| [Trail camera](Inventar/Ikoner/trail_camera.png) | `trail_camera` |
| [Trail camera film](Inventar/Ikoner/trail_film.png) | `trail_film` |
| [Used field recorders](Inventar/Ikoner/recorder_donor.png) | `recorder_donor` |
| [Dry cells](Inventar/Ikoner/cell.png) | `cell` |
| [Shielding foil](Inventar/Ikoner/foil.png) | `foil` |
| [Batteries](Inventar/Ikoner/battery.png) | `battery` |
| [Salt lick blocks](Inventar/Ikoner/salt.png) | `salt` |
| [Sacks of range cubes](Inventar/Ikoner/feed.png) | `feed` |
| [Field samples](Inventar/Ikoner/fragment.png) | `fragment` |
| [Archived samples](Inventar/Ikoner/archived_fragment.png) | `archived_fragment` |
| [Geiger-Muller tube](Inventar/Ikoner/kit_geiger_tube.png) | `kit:geiger_tube` |
| [Field logger](Inventar/Ikoner/fieldlogger.png) | `fieldlogger` |
| [Second field logger](Inventar/Ikoner/kit_logger2.png) | `kit:logger2` |
| [Yard lights and alarm horn](Inventar/Ikoner/kit_alarm.png) | `kit:alarm` |
| [Trip wires along the antenna field](Inventar/Ikoner/kit_array_alarm.png) | `kit:array_alarm` |
| [Automatic transfer switch](Inventar/Ikoner/kit_transfer.png) | `kit:transfer` |
| [Backup generator](Inventar/Ikoner/generator.png) | `generator` |
| [Coffee mug](Inventar/Ikoner/cup.png) | `cup` |
