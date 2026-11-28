#!/usr/bin/env python3
"""Erzeugt die Airwindows-Einbindung (Quellen kopieren + Wrapper + Liste).
Aufruf: python3 Scripts/gen_airwindows.py /pfad/zu/airwindows/plugins/LinuxVST/src
Airwindows steht unter der MIT-Lizenz (Chris Johnson)."""
import os, re, shutil, sys

SRC = sys.argv[1]
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DST = os.path.join(ROOT, "ThirdParty", "Airwindows")
GEN = os.path.join(ROOT, "Source", "Airwindows", "gen")

GROUPS = {
 "Hall & Raum": "Galactic Galactic2 Galactic3 Verbity Verbity2 Chamber Chamber2 MatrixVerb NonlinearSpace PocketVerbs VerbSixes VerbSevens VerbThic VerbTiny kPlate140 kPlate240 kPlateA kPlateB kPlateC kPlateD kCathedral kCathedral2 kCathedral3 kCathedral4 kCathedral5 kChamberAR kGuitarHall kGuitarHall2 kCosmos kStation kRockstar kRockstar2 kWoodRoom kBeyond kAlienSpaceship kCyberCity Reverb Infinity Infinity2 Distance Distance2 Distance3 BrightAmbience3 Dattorro Cojones".split(),
 "Sättigung & Zerre": "Drive Distortion Density Density2 Density3 Tube Tube2 SingleEndedTriode HardVacuum Mojo PurestDrive PurestSaturation Edge CrunchCoat Fracture Fracture2 Dirt Pafnuty BassDrive Cans Inflamer Srsly3 Spiral Spiral2 Spiral3 Hypersoft Righteous4 Zoom Facet MultiBandDistortion Crystal ClipSoftly Clipper GoldenSlew PowerSag PowerSag2 Pop3 Elation DeRez3 Disintegrate Texturize Desk Desk4 TubeDesk Capacitor2 Console7Crunch Console7Cascade".split(),
 "Band & Vintage": "ToTape5 ToTape6 ToTape7 ToTape8 ToTape9 Tape TapeHack TapeHack2 TapeHack3 IronOxide5 IronOxideClassic2 TapeBias TapeFat TapeDust Flutter Flutter2 FromTape Discontapeity Pyewacket Creature DustBunny GrooveWear CrunchyGrooveWear ToVinyl4 Cider Silken Slew3".split(),
 "Dynamik": "ButterComp ButterComp2 Pressure4 Pressure5 Pressure6 Dynamics Dynamics2 Dynamics3 VariMu StoneFireComp Logical4 BrassRider BeziComp Gatelope SoftGate Surge SurgeTide PurestSquish Mackity Compresaturator Point Focus Swell DrumSlam Holt Holt2".split(),
 "EQ & Ton": "Baxandall Baxandall2 BezEQ FatEQ PearEQ SmoothEQ3 MackEQ ToneSlant Parametric EQ ResEQ ResEQ2 Air Air3 PurestAir Exciter GuitarConditioner Weight Hull Hermepass Highpass2 Lowpass2 SubTight Sweeten Pear Pear2 Baxandall3 DarkNoise Dark Hype Luxor Biquad2 BiquadPlus AngleEQ Podcast Isolator3 SideDull Sidepass StudioTan ChimeyGuitar ChimeyGuitar2 PointyGuitar PunchyGuitar Cabs2 CansAW Aura Ultrasonic Infrasonic".split(),
 "Modulation": "Chorus ChorusEnsemble StereoChorus Ensemble StereoEnsemble Vibrato Tremolo TremoSquare AutoPan ADT StereoDoubler PitchNasty RingModulator Trianglizer Wolfbot Melt Meltdown GlitchShifter Wider StereoFX Galactic GalacticVibe Weave Uni".split(),
 "Delay": "TapeDelay TapeDelay2 PurestEcho Echojam Doublelay PitchDelay Dubly Dubly2 DubPlate DubPlate2 Doublelay SampleDelay".split(),
}
# Nicht passende (Mastering, Dither, Utility, Cabs/Amps ohne NAM-Bezug) bleiben bewusst draussen.
seen = set()
chosen = []
for g, names in GROUPS.items():
    for n in names:
        if n in seen: continue
        d = os.path.join(SRC, n)
        h = os.path.join(d, n + ".h")
        if not os.path.isfile(h): continue
        txt = open(h, encoding="latin-1").read()
        m = re.search(r"kNumParameters\s*=\s*(\d+)", txt)
        if not m: continue
        k = int(m.group(1))
        if k > 16 or k < 1: continue
        seen.add(n)
        chosen.append((g, n, k))

if os.path.isdir(DST): shutil.rmtree(DST)
if os.path.isdir(GEN): shutil.rmtree(GEN)
os.makedirs(DST); os.makedirs(GEN)
lic = os.path.join(SRC, "..", "..", "..", "LICENSE")
if os.path.isfile(lic): shutil.copy(lic, os.path.join(DST, "LICENSE-Airwindows-MIT.txt"))

list_lines = []
for i, (g, n, k) in enumerate(chosen):
    shutil.copytree(os.path.join(SRC, n), os.path.join(DST, n))
    for f in os.listdir(os.path.join(DST, n)):
        if f.endswith(".txt") or f.endswith(".md"): os.remove(os.path.join(DST, n, f))
    srcs = sorted(f for f in os.listdir(os.path.join(DST, n)) if f.endswith(".cpp"))
    w = ['#include "../audioeffectx.h"', f"namespace aw_{n}", "{"]
    w += [f'#include "../../../ThirdParty/Airwindows/{n}/{n}.h"']
    w += [f'#include "../../../ThirdParty/Airwindows/{n}/{s}"' for s in srcs]
    w += ["}", f"AudioEffect* aw_make_{n} (void* cb) {{ return aw_{n}::createEffectInstance ((audioMasterCallback) cb); }}"]
    open(os.path.join(GEN, f"aw_{n}.cpp"), "w").write("\n".join(w) + "\n")
    list_lines.append((g, n, k))

with open(os.path.join(GEN, "AirwindowsList.inc"), "w") as f:
    f.write("// automatisch erzeugt von Scripts/gen_airwindows.py\n")
    for g, n, k in list_lines: f.write(f'AW_DECL ({n})\n')
with open(os.path.join(GEN, "AirwindowsEntries.inc"), "w") as f:
    for g, n, k in list_lines: f.write(f'    {{ "{n}", "{g}", {k}, &aw_make_{n} }},\n')
print(len(list_lines), "Effekte")
