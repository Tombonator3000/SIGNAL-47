#!/usr/bin/env python3
"""Play a Caliche Night Shift route with an isolated timecard and keep the log and screenshots."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import tempfile

from production_lease import HeavyReservation
from unreal_guard import require_idle, run_owned

PROJECT = Path(__file__).resolve().parents[1]
ROUTES = {
    "station-watch": (1, ["WatchMonitorTest"], "S47 Midnight watch PASS:"),
    "yard-bin": (3, ["YardBinTest"], "S47 Midnight yard bin PASS:"),
    "aisle-return": (6, ["AisleVisitorTest"], "S47 Midnight verified exit shopper: returned cola, six normal tickets, stock 0 and payroll 0 cents"),
    "aisle-loss": (6, ["AisleVisitorTest", "AisleLetPass"], "S47 Midnight verified exit shopper: left unpaid, six normal tickets, stock 65 and payroll 100 cents"),
    "footsteps": (1, ["FootstepTest"], "S47 Midnight PASS: brief noise faded, tracker followed last heard footsteps, crouched clerk escaped and reported the shift"),
    "voice": (1, ["SpeechTest", "VoiceTest"], "voiced syllables at the customer, greeting and reply sounded once, silence after returning"),
    "tall-quiet": (3, ["TallClerkTest"], "S47 Midnight tall-clerk PASS: restored circuit, saw stationary clerk, left without contact, one receipt"),
    "tall-provoked": (3, ["TallClerkTest", "TallProvoke"], "S47 Midnight tall-clerk PASS: restored circuit, waited for door, hit stationary clerk, verified pursuit and injury, one receipt"),
    "order-insufficient": (5, ["OrderFundsTest"], "S47 Midnight order funds PASS:"),
    "order-carry": (5, ["OrderCarryTest"], "S47 Midnight order carry PASS:"),
    "order-legacy": (6, ["OrderLegacyTest"], "S47 Midnight wholesale v1 PASS:"),
    "order-wholesale": (5, ["OrderWholesaleTest"], "S47 Midnight wholesale PASS:"),
    "order-delivery": (5, ["OrderDeliveryTest"], "S47 Midnight order delivery PASS:"),
    "stock-count": (5, ["StockCountTest"], "S47 Midnight verified backroom: four counted, discrepancy corrected, wrong SKU rejected, 0 hand-placed packs sold, receiving $1.50."),
    "rooms": (1, ["RoomsTest"], "S47 Midnight PASS: walked from till through workshop, parts room"),
    "backroom-hunt": (1, ["BackroomHuntTest"], "S47 Midnight PASS: backroom tracker saw clerk, entered stockroom and lost sight during north exit"),
    "fullwalk-goods": (1, ["FullWalkTest", "CardPixelTest", "PackageTest"], "S47 Midnight full walk PASS:"),
    "packaged-goods": (1, ["PackageTest"], "S47 Midnight PASS: printed shelf, individually selected products and same bag carried away on a $3.69 receipt"),
    "stock-payroll": (5, ["StockCountTest", "CopyTest", "CopyPay"], "S47 Midnight verified night-five ledgers:"),
    "employee-copy": (6, ["CopyTest"], "S47 Midnight verified: signed payroll held $0.00 after title"),
    "employee-pay": (6, ["CopyTest", "CopyPay"], "S47 Midnight verified: signed payroll paid $1.00 after title"),
    "fullwalk": (1, ["FullWalkTest", "CardPixelTest"], "S47 Midnight full walk PASS:"),
    "paper": (4, ["WalkTest", "PaperTest", "CardPixelTest"], "S47 Midnight walk PASS:"),
    "pc": (1, ["CountyPCTest"], "S47 Midnight verified: physical county CRT"),
    "speech": (1, ["SpeechTest"], "S47 Midnight PASS: guarded greeting"),
    "ratings": (2, ["ShopReviewTest"], "S47 Midnight verified: two-item basket expanded"),
    "brace": (1, ["BraceTest"], "S47 Midnight PASS: breach, interrupted fitting preserved material, one repair, two tracker impacts, reopened entry"),
    "brace-bay": (1, ["BraceTest", "BraceBay", "BraceEscape"], "outside clerk lifted temporary brace and reopened exit"),
    "first-sale": (1, ["WalkTest"], "S47 Midnight walk PASS:"),
    "interview": (1, ["InterviewTest"], "verified: wrong county file corrected"),
    "diner": (2, ["DinerTest"], "verified: shift two clipping read in person"),
    "injury": (1, ["InjuryTest"], "PASS: tracker strikes, interrupted dressing"),
    "poster": (1, ["PosterTest"], "PASS: letterpress to crew rail"),
    "outage": (3, ["PowerTest"], "S47 Midnight PASS: followed battery lights on foot from counter to breaker; power, records and customer queue restored"),
    "focus": (1, ["FocusTest"], "verified: real driver and single loose item"),
    "defense": (1, ["DefenseTest"], "verified: physical alien intervention"),
    "packrats": (4, ["PestTest"], "verified: county pest sweep cleared"),
    "packrats-timeout": (4, ["PestTest", "PestTimeout"], "verified: county pest sweep timed out"),
    # Loop audit 7 Dec: one route per change, each ending on its own PASS line.
    "copy-depart": (1, ["CopyDepartTest"], "S47 Midnight copy depart PASS:"),
    "turned-away-return": (6, ["CopyTest", "ReturnTest"], "S47 Midnight return PASS:"),
    "relief-copy": (6, ["CopyTest", "ReliefCopyTest"], "S47 Midnight relief copy PASS:"),
    "copy-ramp": (9, ["CopyRampTest"], "S47 Midnight copy ramp PASS:"),
    "patience": (1, ["PatienceTest"], "S47 Midnight patience PASS:"),
    "echo-knock": (7, ["EchoTest"], "S47 Midnight echo PASS:"),
    "mirror": (13, ["MirrorTest"], "S47 Midnight mirror PASS:"),
    # Timecard chain (7 Dec): each route signs, works or reloads the next card and reads what it carried.
    "copy-claims": (1, ["ClaimTest"], "S47 Midnight copy claims PASS:"),
    "watcher": (5, ["WatcherTest"], "S47 Midnight watcher PASS:"),
    "watcher-unseen": (5, ["WatcherTest", "WatcherAway"], "S47 Midnight watcher PASS:"),
    "carried-injury": (1, ["CarryInjuryTest"], "S47 Midnight carried injury PASS:"),
    # G-12 (7 Dec): lose night one, retry and reload; the roster changes with the attempt and not with the reload.
    "retry-reshuffle": (1, ["RetryTest"], "S47 Midnight retry reshuffle PASS:"),
    # G-13 (7 Dec): the final night's two outcomes, read from the closing sheet, the card and Continue.
    "ending-clean": (15, ["EndingTest"], "S47 Midnight contract ending PASS: clean"),
    "ending-taken": (15, ["EndingTest", "EndingTaken"], "S47 Midnight contract ending PASS: taken"),
    # G-13 night 14 (7 Dec review): the tall figure behind the counter, no relief; provoking it is the audit's staff mark.
    "staff-struck": (14, ["TallClerkTest", "TallProvoke", "StaffMarkTest"], "S47 Midnight tall-clerk PASS: night 14 counter clerk provoked, verified pursuit and injury, staff mark 1"),
    "staff-left": (14, ["TallClerkTest", "StaffMarkTest"], "S47 Midnight tall-clerk PASS: night 14 counter clerk left alone, gone without contact, staff mark 0"),
    # Whole shop (s47.caliche.WholeShop): every other route holds the switch at 0 and keeps the three grocery rows.
    "whole-shop": (1, ["WholeShopTest"], "S47 Midnight whole shop PASS:"),
    # 8 Dec: the closer look in Night Shift (s47.caliche.CloserLook): held, released, and nothing with the switch at 0.
    "closer-look": (1, ["CloserLookTest"], "S47 Midnight closer look PASS:"),
    # 8 Dec: hiding rooms (s47.caliche.HideRooms), night 1 hunt, clerk crouched in washroom 1.
    "hide-latched": (1, ["HideTest", "HideLatch"], "S47 Midnight hide PASS: latched washroom held"),
    "hide-found": (1, ["HideTest"], "S47 Midnight hide PASS: unlatched washroom opened and clerk found"),
    # TAKE-FX (s47.caliche.TakeFx): the hide-found route goes on: the find's grab (brownout, strobe, the craft's beam through the ceiling,
    # a picture at its pillar), then the clerk struck down and the taking to its white (pictures at its peak and in the white); the
    # stages and their times, the white, the closing sheet held to the cut and the craft rig shown are checked.
    "take-fx": (1, ["HideTest", "TakeFxTest"], "S47 Midnight take fx PASS:"),
    # S5 Restless (8 Dec, s47.caliche.Restless): night 2, the clerk in the receiving area; the first local left waiting rings, takes a unit off a section and walks out.
    "restless": (2, ["RestlessTest"], "S47 Midnight restless PASS:"),
    # Review 8 Dec: three older hunt routes with HideRooms left at its default 1 (they hold it at 0 otherwise).
    "backroom-hunt-hide-on": (1, ["BackroomHuntTest", "HideOn"], "S47 Midnight PASS: backroom tracker saw clerk, entered stockroom and lost sight during north exit"),
    "footsteps-hide-on": (1, ["FootstepTest", "HideOn"], "S47 Midnight PASS: brief noise faded, tracker followed last heard footsteps, crouched clerk escaped and reported the shift"),
    # Round 3 S1 (8 Dec): the true form (s47.caliche.TrueForm) at the till on night 5; every other route holds it at 0.
    "transform": (5, ["TransformTest"], "S47 Midnight transform PASS:"),
    # D319: the same route with s47.caliche.Gore at 1: the skin moment sprays black-green and costs the clerk nothing.
    "transform-gore": (5, ["TransformTest", "GoreOn"], "S47 Midnight transform PASS:"),
    "brace-hide-on": (1, ["BraceTest", "HideOn"], "S47 Midnight PASS: breach, interrupted fitting preserved material, one repair, two tracker impacts, reopened entry"),
    # S2 GORE (round 3, s47.caliche.Gore): blood at the till, two strikes, the trail the hunter can follow, half mopped, the cleaning charge.
    "gore": (1, ["GoreTest"], "S47 Midnight PASS: gore shots, strikes, trail"),
    # S4 TRAFFIC (round 3, 8 Dec): s47.caliche.Traffic, the clean night one with every customer arriving by car; every other route holds it at 0.
    "traffic": (1, ["TrafficTest"], "S47 Midnight traffic PASS:"),
    # D320/D321: night 5 as the game ships: TrueForm, Gore, Traffic, Restless, Glimpses, Odd, the whole shop, PLAY-1208's eight
    # (EasyUse, IslandWalk, MopWater, EyesOnHead, CleanFirstNight, TowFee, CarryBodies, RealCarSounds), DeathAnims and Locals40 all on;
    # the clean driver to the closing sheet (it fails if Locals40 is on and the night drew from the eight).
    "night-all": (5, ["NightAllTest"], "S47 Midnight night-all PASS:"),
    # LOCALS40 (round 3 S7, s47.caliche.Locals40): the clean night one with forty locals; every face dressed from its recipe and photographed in the game.
    "locals40": (1, ["Locals40Test"], "S47 Midnight locals40 PASS:"),
    # S6 Glimpses (round 3, s47.caliche.Glimpses): one forced glimpse per route, looked at as the clerk would, then the hunt from there.
    "glimpses-1": (1, ["GlimpseTest"], "S47 Midnight glimpses PASS: night 1 road"),
    "glimpses-4": (4, ["GlimpseTest"], "S47 Midnight glimpses PASS: night 4 window"),
    "glimpses-6": (6, ["GlimpseTest"], "S47 Midnight glimpses PASS: night 6 aisle"),
    "glimpses-9": (9, ["GlimpseTest"], "S47 Midnight glimpses PASS: night 9 behind"),
    "glimpses-pumps": (7, ["GlimpseTest", "GlimpseKind=pumps"], "S47 Midnight glimpses PASS: night 7 pumps"),
    "glimpses-car": (6, ["GlimpseTest", "GlimpseKind=undercar"], "S47 Midnight glimpses PASS: night 6 undercar"),
    # S3 Odd (round 3, s47.caliche.OddVisitors): the night's guest forced at the first customer: night 3 the small one in the shirt
    # (water sold for cash, pin), night 5 the singer (pink convertible, warning held, tip), night 9 the hairy one (rear camera, container, shot, bags).
    "odd-visitors-3": (3, ["OddTest"], "S47 Midnight odd visitors PASS: night 3 shirt"),
    "odd-visitors-5": (5, ["OddTest"], "S47 Midnight odd visitors PASS: night 5 singer"),
    "odd-visitors-9": (9, ["OddTest"], "S47 Midnight odd visitors PASS: night 9 hairy"),
    # PLAY-1208 (Tom after d319, s47.caliche.EasyUse): every back door opened and shut by hand from both sides, one from 1.95 m, and the
    # snacks carton set down and picked up at every section and by a shut door, then stocked.
    "easy-use": (1, ["EasyUseTest"], "S47 Midnight easy use PASS:"),
    # PLAY-1208: the gore route with s47.caliche.CarryBodies (a body rolled up, carried and thrown into the refuse container) and the
    # traffic route with s47.caliche.CleanFirstNight and s47.caliche.TowFee (no car in dark on night 1, the fee per car left standing).
    "gore-carry": (1, ["GoreTest", "Play1208=CarryBodies,MopWater"], "changed at the janitor's sink"),
    # BINPILE (s47.caliche.BinPile): the gore-carry route, then four more bodies thrown into the yard bin: the lid props further open with
    # each, an arm over the rim from the third, the fifth against the side (walk block, overflow charge); the card carries the heap into
    # night 2 and the truck after night 3 empties it. Every other route holds BinPile at 0 (night-all at 1, as the game ships).
    "bin-pile": (1, ["GoreTest", "Play1208=CarryBodies,MopWater", "BinPileTest"], "S47 Midnight bin pile PASS:"),
    # PLAY-1208 (s47.caliche.IslandWalk): across the pump island between the pumps, a pump still blocks, the town's block back after.
    "island-walk": (1, ["IslandTest"], "S47 Midnight island walk PASS:"),
    "traffic-1208": (1, ["TrafficTest", "Play1208=CleanFirstNight,TowFee"], "S47 Midnight traffic PASS:"),
    # DEATHANIM (8 Dec, s47.caliche.DeathAnims): night 1, the first driver at the till shot with the station pistol (Fire) falls by its Free100
    # death clip, two more from the side and from behind; each lies on the floor in place of S2's body with a pool; all three are carried
    # out (CarryBodies); then the tall clerk is shot and flinches. Others hold DeathAnims at 0.
    "death-anims": (1, ["DeathAnimTest", "Play1208=CarryBodies"], "S47 Midnight death anims PASS:"),
    # STAFF ROOM (s47.caliche.StaffRoom): the night opens at the time clock; punch in, walk to the board and read it, hide in the end
    # locker (the hunter listens, then tries it), look out of the window, punch out at the close and the ride is let go.
    "staff-room": (1, ["StaffRoomTest"], "S47 Midnight staff room PASS:"),
    # STAFF ROOM (s47.look.StaffRoom): the base game at the station; the room, its window and blocks, a note read, no punch or locker.
    "staff-room-freeform": (1, ["!-S47Freeform", "!-S47FreeformTest", "!-S47StaffRoomFreeformTest"], "S47 Freeform result PASS: staff room"),
    # D330 (Night Shift visual + gameplay lift): DeskRadio 1420/1230/1090 cycle, UV phosphor clue, shop upgrade + timecard persist.
    "d330-features": (1, ["D330Test"], "S47 Midnight D330 PASS:"),
}
# Extra timecard fields for routes that start from a card the chain has already written.
CARD_FIELDS = {
    "watcher": {"watcherStep": 2},
    "watcher-unseen": {"watcherStep": 2},
    "ending-taken": {"closedAccounts": ["C-118", "C-263"], "watcherStep": 3},
    "d330-features": {"floatCents": 800},
}


def checksum(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("route", choices=ROUTES)
    binary = parser.add_mutually_exclusive_group()
    binary.add_argument("--game", type=Path, help="Packaged Signal47 launcher")
    binary.add_argument("--editor", type=Path, help="UnrealEditor executable to run with -game")
    parser.add_argument("--case-save", type=Path, help="Copy one case slot into the test profile and verify it after the shift")
    parser.add_argument("--midnight-card", type=Path, help="Copy the signed D295 order-carry v1 card into an isolated order-legacy profile")
    args = parser.parse_args()
    if (args.route == "order-legacy") != bool(args.midnight_card):
        parser.error("order-legacy requires --midnight-card with the D295 order-carry result")
    source_digest = None
    if args.midnight_card:
        if not args.midnight_card.is_file():
            parser.error("Signed midnight card does not exist")
        raw = args.midnight_card.read_bytes()
        expected_lot = {"version": 1, "invoiceNight": 5, "paidCents": 1100, "receivedMask": 1, "unloaded": True,
                        "shelf": [1, 1, 0], "reserve": [1, 2, 2], "bins": [1, 2, 1], "openCarton": [1, 2, 0, 1, 2, 0, 2]}
        card = json.loads(raw)
        if (card.get("night"), card.get("seed"), card.get("floatCents"), card.get("stockHandover")) != (6, 54, 0, expected_lot):
            parser.error("Expected the signed D295 G-05 order-carry timecard")
        source_digest = hashlib.sha256(raw).hexdigest()
    launcher = (args.editor or args.game or Path.home() / "Games/Signal47/Linux/Signal47.sh").resolve()
    if not launcher.is_file():
        parser.error(f"Executable missing: {launcher}")
    if args.case_save and (not args.case_save.is_file() or args.case_save.suffix != ".json" or args.case_save.name == "caliche-night-shift.json"):
        parser.error("Pass a separate case slot JSON file with --case-save")

    night, flags, marker = ROUTES[args.route]
    seed = {"stock-count": 61, "stock-payroll": 54, "order-insufficient": 54, "order-delivery": 54, "order-carry": 54, "order-wholesale": 54, "order-legacy": 54}.get(args.route, 47)
    with HeavyReservation(f"Caliche Night Shift {args.route}") as lease:
        os.environ.update(lease.environment())
        require_idle()
        run = Path(tempfile.mkdtemp(prefix=f"s47-caliche-{args.route}-", dir="/tmp"))
        profile = run / "profile"
        slots, shots = profile / "Saved/SaveGames", run / "shots"
        slots.mkdir(parents=True)
        shots.mkdir()
        midnight = slots / "caliche-night-shift.json"
        if args.midnight_card:
            midnight.write_bytes(raw)
            if checksum(midnight) != source_digest:
                raise RuntimeError("Signed card copy is not byte-identical")
        else:
            midnight.write_text(json.dumps({"format": 1, "seed": seed, "night": night, **CARD_FIELDS.get(args.route, {})}))
        if args.case_save:
            fixture = slots / args.case_save.name
            shutil.copyfile(args.case_save, fixture)
            before = checksum(fixture)
        command = [str(launcher)]
        if args.editor:
            command.extend([str(PROJECT / "Signal47.uproject"), "-game"])
        freeform = any(flag.startswith("!") for flag in flags)  # STAFF ROOM: a base-game route passes its own flags
        command.extend(([] if freeform else ["-S47Title", "-S47MidnightTest"]) +
                       [flag[1:] if flag.startswith("!") else "-S47Midnight" + flag for flag in flags] + [
                        f"-UserDir={profile}", f"-S47MidnightShots={shots}", "-unattended",
                        "-windowed", "-ResX=1600", "-ResY=900", "-ExecCmds=t.MaxFPS 45", "-log"])
        log = run / "game.log"
        print(run, flush=True)
        # D320: the engine-side limits are 600 s (traffic) and 900 s (night-all) plus start-up; 480 would cut them off.
        timeout = 1600 if "FullWalkTest" in flags else 1100 if "NightAllTest" in flags else 720 if "TrafficTest" in flags else 480
        result = run_owned(command, log, timeout=timeout, env=os.environ.copy(), cwd=PROJECT)
        lines = log.read_text(errors="replace").splitlines()
        hits = [line for line in lines if marker in line]
        failed = any("Freeform result FAIL" in line or "Midnight staff room FAIL:" in line or "Midnight FAIL:" in line or "Midnight walk FAIL:" in line or "Midnight full walk FAIL:" in line for line in lines)
        verified = not args.case_save or fixture.is_file() and checksum(fixture) == before
        signed_digest = None
        if args.midnight_card:
            end_card = json.loads(midnight.read_text())
            saved = end_card.get("stockHandover", {})
            verified = (verified and checksum(args.midnight_card) == source_digest and end_card.get("night") == 7 and
                        saved.get("version") == 2 and saved.get("caseSize") == 1 and saved.get("caseLeft") == [0, 0, 1] and
                        saved.get("receivedMask") == 3 and saved.get("parkedMask") == 0 and saved.get("paidCents") == 1100)
            signed_digest = checksum(midnight)
        passed = result["returncode"] == 0 and not result["stop_reason"] and bool(hits) and not failed and verified
        receipt = {"route": args.route, "seed": seed, "night": night, "pass": passed, "seconds": result["wall_seconds"],
                   "exit": result["returncode"], "stop_reason": result["stop_reason"], "checks": hits, "log": str(log)}
        if args.midnight_card:
            receipt.update(input_card_sha256=source_digest, signed_card_sha256=signed_digest)
        (run / "result.json").write_text(json.dumps(receipt, indent=2) + "\n")
        print(hits[-1] if passed else f"Failed. See {log}")
        return 0 if passed else 1


if __name__ == "__main__":
    raise SystemExit(main())
