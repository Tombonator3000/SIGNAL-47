#!/usr/bin/env python3
"""INVASION-CHIP-20261126: lydene til INVASION sin SID-drakt (s47.invasion.Chip, Tom 26. nov: «Godkjenner de sid der»).

To deler:
  musikk  SID-temaet, boss-loopen og jinglene fra v2 (egen komposisjon og syntese, ~/scratch-bm/sid-invasion-20261126/out/v2/)
          kopieres som WAV-mastere til Content/InvasionChip/Music/ (i Git, LFS). OGG-ene looper ikke sampel-nøyaktig.
  kjøpt   8-bit-lydene fra Ultimate SFX (Toms kjøpte bibliotek) klippes til Content/Licensed/InvasionChip/, som er
          git-ignorert; kjøpt lyd skal aldri inn i Git. Uten dem spiller INVASION bare musikken og sine egne lyder.

Bruk:  python3 chip_sounds.py [--music-only | --bought-only]
Kilder: S47_SID_V2 (musikken) og S47_ULTIMATE_SFX (biblioteket), ellers standardstiene under. Krever ffmpeg.
Spillet leser filene fra disk ved start av INVASION (S47InvasionChip.cpp); de stages som UFS (Config/DefaultGame.ini).
"""
import os
import subprocess
import sys
import wave

HERE = os.path.dirname(os.path.abspath(__file__))
CONTENT = os.path.normpath(os.path.join(HERE, "..", "..", "Content"))
SID = os.environ.get("S47_SID_V2", os.path.expanduser("~/scratch-bm/sid-invasion-20261126/out/v2"))
LIB = os.environ.get("S47_ULTIMATE_SFX", os.path.expanduser("~/Desktop/SIGNAL 47/bt25_ultimatesfxforgames_softwarebundle"))
MUSIC_OUT = os.path.join(CONTENT, "InvasionChip", "Music")
BOUGHT_OUT = os.path.join(CONTENT, "Licensed", "InvasionChip")

MUSIC = ["invasion_theme", "invasion_boss", "wave_clear", "game_over"]

B = "8-Bit SFX/FL_GFX_8Bit_Sfx_"
# navn: (fil, lengde s) — lengden er målt med silencedetect (-55 dB); resten av de 2 s i kilden er stille.
BOUGHT = {
    "chip_shot_1":      (B + "Shot_01.wav", 0.13),
    "chip_shot_2":      (B + "Shot_02.wav", 0.14),
    "chip_explosion_1": (B + "Explosion_01.wav", 0.78),
    "chip_explosion_2": (B + "Explosion_03.wav", 0.90),
    "chip_damage_1":    (B + "Damage_01.wav", 0.26),
    "chip_damage_2":    (B + "Damage_03.wav", 0.30),
    "chip_alarm":       (B + "Alarm_01.wav", 0.53),
    "chip_goal":        (B + "Goal_02.wav", 0.91),
    "chip_coin":        (B + "Coin_01.wav", 0.36),
    "chip_gameover":    (B + "Gameover_01.wav", 1.00),
}


def check_master(path):
    with wave.open(path, "rb") as w:
        ok = w.getnchannels() in (1, 2) and w.getsampwidth() == 2 and w.getframerate() == 44100
        return ok, "%d ch, %d bit, %d Hz, %.3f s" % (w.getnchannels(), w.getsampwidth() * 8, w.getframerate(),
                                                       w.getnframes() / w.getframerate())


def music():
    os.makedirs(MUSIC_OUT, exist_ok=True)
    for name in MUSIC:
        src = os.path.join(SID, name + ".wav")
        ok, what = check_master(src)
        if not ok:
            raise SystemExit("%s: not 16-bit 44.1 kHz PCM (%s)" % (src, what))
        dst = os.path.join(MUSIC_OUT, name + ".wav")
        with open(src, "rb") as a, open(dst, "wb") as b:
            b.write(a.read())  # byte for byte: the loop seam stays exactly as rendered
        print("music  %-18s %s" % (name, what))


def bought():
    os.makedirs(BOUGHT_OUT, exist_ok=True)
    for name, (rel, dur) in BOUGHT.items():
        src = os.path.join(LIB, rel)
        if not os.path.isfile(src):
            print("bought %-18s missing: %s" % (name, src))
            continue
        fo = 0.03
        chain = "pan=mono|c0=0.5*c0+0.5*c1,atrim=0:%.3f,afade=t=out:st=%.3f:d=%.3f" % (dur, dur - fo, fo)
        dst = os.path.join(BOUGHT_OUT, name + ".wav")
        subprocess.run(["ffmpeg", "-v", "error", "-nostdin", "-y", "-i", src, "-af", chain,
                        "-ar", "44100", "-ac", "1", "-c:a", "pcm_s16le", dst], check=True)
        print("bought %-18s %.2f s  <- %s" % (name, dur, rel))


if __name__ == "__main__":
    arg = sys.argv[1] if len(sys.argv) > 1 else ""
    if arg != "--bought-only":
        music()
    if arg != "--music-only":
        bought()
