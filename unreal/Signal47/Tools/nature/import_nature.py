"""UnrealEditor-Cmd Python: /Game/Nature (NATURE-20261201): T_Nature_Height, M_S47_NatureRange and M_S47_NatureMesa.

S47_NATURE_ROOT = the folder with T_Nature_Height.png (bake_height.py); S47_NATURE_REPORT = the JSON to write; S47_MESA_ROCK_JSON as
import_mesas.py. Run by run_import_nature.py under the production lease. Touches nothing outside /Game/Nature: the range's and the mesas'
own materials (/Game/FreeformTerrain, /Game/Mesas) stay as they are, and S47Nature puts these on in their place (s47.look.Nature 1).

The two materials are the range's and the mesas' graphs (import_range.py, import_mesas.py, built by their own code), with:
- one palette: the made colour's saturation and contrast held down (NColSat, NColContrast: the blotchy rust camouflage), the soil toned
  (NSoilTint), red-brown beds on the mid slopes and ochre alluvium on the low ground (NRed*, NAlluv*), the foot's ground layers toned to the
  plain the player stands on (NFootTint) with a foot that is broken by noise, not a contour (NFootNoise), and the mesas' aprons as dark as
  the range's soil round them (NApronK: the range's cavity and shrubs darken its soil, the apron had neither).
- shadow: from each pixel a march toward the sun through T_Nature_Height (the range and the mesas on the range's own map), soft by the
  angle it clears the land by. Only these two meshes take it, so a hill shades itself, its neighbour and the range's plain far out, never
  the ground the player walks on. A shadowed pixel keeps only its sky light: base colour times 1 / (1 + NSunSky * N.L), which is what a
  slope turned from the sun gets from the engine, so a cast shadow and a shade side are one mass.
- air: the haze no longer paints the base colour blue (lit by the sun that read as a white range): the land is dimmed by it
  (NHazeAbsorb) and the air's own light is added (emissive NHazeLight * haze, set by S47Nature from the sun and sky, 0 at night).
- the normal levelled off with the haze by NFlat (0.38 before) so far ranges keep their shade sides.
"""
import json
import os
from pathlib import Path
import sys
import traceback

import unreal

HERE = Path(__file__).resolve().parent
for p in (HERE.parent / 'freeformterrain', HERE.parent / 'mesas', Path(os.environ.get('S47_FF_TOOLS', '/nonexistent')), Path(os.environ.get('S47_MESA_TOOLS', '/nonexistent'))):
    if p.is_dir():
        sys.path.insert(0, str(p))
import import_ground_relief as G
import import_range as IR
import import_mesas as IM

DEST = '/Game/Nature'
FF = '/Game/FreeformTerrain'
OWNER = 'S47Nature_v1'
E = unreal.EditorAssetLibrary
RealL = unreal.MaterialEditingLibrary
T = unreal.AssetToolsHelpers.get_asset_tools()
F1, F2, F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT2, unreal.CustomMaterialOutputType.CMOT_FLOAT3
HEIGHT_LOW, HEIGHT_SPAN = 50.0, 1500.0
MAP_M = 24000.0 * 4097 / 4096   # metres of the range's map from u 0 to u 1

# name -> default (scalar or rgb)
PARAMS = {
    'NColSat': .55, 'NColContrast': .60, 'NSoilTint': (1., 1., 1.), 'NFootTint': (1., 1., 1.), 'NFootNoise': .30, 'NPatch': .5,
    'NRedTint': (1.12, .86, .74), 'NRedAmt': .45, 'NAlluvTint': (1.04, .97, .88), 'NAlluvAmt': .5, 'NRockTint': (1., 1., 1.), 'NCavity': .55,
    'NApronK': .82, 'NShadowK': 1., 'NSunSky': 3., 'NSunL': (0., 0., 1.), 'NSunW': (0., 0., 1.), 'NPenumbra': .02, 'NBias': 3.,
    'NHazeLight': (0., 0., 0.), 'NHazeAbsorb': 1., 'NHazeDesat': .7, 'NHazeNear': (1.15, 1.0, .85), 'NHazeFar': (.85, .95, 1.3), 'NFillShade': (.3, .24, .34), 'NBandM': 22., 'NBandK': 0., 'NBandDark': (.8, .7, .66), 'NBandLight': (1.18, 1.08, .95), 'NFlat': .12, 'NBedsK': 1.,
    'NShadeWarm': (1.25, 1.0, .80), 'NShadeWarmK': .6, 'NFill': (0., 0., 0.),
    # round 8: beds warped and of uneven thickness (NBandWarp), a pale caprock at the rims (NCap*), grey talus under the slopes (NTalus*),
    # junipers as dark speckle past the meshes' reach (NJun*), the dusk's fill kept off the far land (NFillFar)
    'NBandWarp': 1., 'NCapK': .6, 'NCapTint': (1.22, 1.1, .92), 'NTalusK': .85, 'NTalusTint': (.9, .8, .68), 'NTalusTop': 45.,
    'NJunK': .55, 'NJunCell': 11., 'NJunR': 2.2, 'NJunColor': (.034, .038, .028), 'NFillFar': .12, 'NFillLit': (1.35, 1.0, .72),
    # round 12: junipers denser on north-facing slopes (NJunNorth) and in the hollows (NJunDrain), less thinned on the high ground (NJunHigh),
    # kept through more of the haze (NJunHaze), a floor on a small dot's darkness (NJunMin); the sunlit side by day (NSunLift, S47Nature sets
    # it by the sun); coarse blocks in the talus at middle distance (NTalusBlk). All as round 11 at these defaults.
    'NJunNorth': 0., 'NJunDrain': 0., 'NJunHigh': .7, 'NJunHaze': 1.3, 'NJunMin': 0., 'NJunSlope': 46., 'NSunLift': (1., 1., 1.), 'NTalusBlk': 0., 'NDebug': 0.,
    # (round 12, after the masks were looked at: the near hills seen from the highway are 4-5 km out, haze about .5 there. A dot's size in
    # pixels (NJunPx), its edge (NJunEdge, in pixels), the cell in pixels (NJunPxC), how much the rims keep them off (NJunRim), and how far
    # the haze gates the talus and the sun's lift (NNearGate))
    'NJunPx': .75, 'NJunEdge': 1., 'NJunPxC': 3.2, 'NJunRim': 1., 'NNearGate': 1.,
    # (round 14: the groups' edges in the group noise (NJunGrpLo, NJunGrpHi) and a second, larger group noise mixed in (NJunGrpBig))
    'NJunGrpLo': .45, 'NJunGrpHi': .75, 'NJunGrpBig': 0.,
    # (round 21: the dots as shrubs, not holes: the cell's jitter (NJunJit), a wider spread of sizes (NJunSzV), clumps over a few cells
    # (NJunClump; over 1 the bare ground between clumps), a second lobe on a dot (NJunLobe), a softer, lighter edge (NJunSoft); the sunlit
    # face's saturation (NLitSat). All as round 20 at these defaults.)
    'NJunJit': .4, 'NJunSzV': 0., 'NJunClump': 0., 'NJunLobe': 0., 'NJunSoft': 0., 'NLitSat': 1.,
}

RANGE_EDITS = [
    ("float foot = smoothstep(0.15, 0.85, M.a) * (1.0 - saturate((dist - 700.0) / 900.0));",
     "float fa = saturate(M.a + (D1 - 0.5) * NFootNoise + (P3 - 0.4) * NFootNoise * 0.8);\n"
     "float foot = smoothstep(0.15, 0.85, fa) * (1.0 - saturate((dist - 700.0) / 900.0));"),
    ("float3 soil = lerp(mean * Col.rgb * 2.5, Soil * Tint * Vc * Macro, foot);",
     "float3 colR = Col.rgb * 2.5;\n"
     "colR = max(lerp(dot(colR, float3(0.3, 0.59, 0.11)).xxx, colR, NColSat), 0.001);\n"
     "colR = pow(colR, NColContrast.xxx);\n"
     "float3 soil = lerp(mean * colR * NSoilTint, Soil * Tint * Vc * Macro * NFootTint, foot);"),
    ("soil *= lerp(1.0, 0.90 + 0.20 * saturate((P3 - 0.22) / 0.33), up * (1.0 - saturate(Haze * 3.0)));",
     "soil *= lerp(1.0, 1.0 - 0.10 * NPatch + 0.20 * NPatch * saturate((P3 - 0.22) / 0.33), up * (1.0 - saturate(Haze * 3.0)));"),
    ("Beds * up * (0.15 + 0.85 * smoothstep(14.0, 34.0, deg))", "Beds * NBedsK * up * (0.15 + 0.85 * smoothstep(14.0, 34.0, deg))"),
    ("soil = lerp(soil, darkSoil, Vol * 0.8);",
     "soil = lerp(soil, darkSoil, Vol * 0.8);\n"
     "// NATURE: red-brown beds (Abo, Permian) on the mid slopes, ochre alluvium on the fans and the low ground\n"
     "float redK = NRedAmt * up * smoothstep(8.0, 28.0, deg) * (1.0 - Vol) * (0.6 + 0.8 * saturate((P1 - 0.22) / 0.4));\n"
     "soil *= lerp(float3(1.0, 1.0, 1.0), NRedTint, saturate(redK));\n"
     "float fanK = NAlluvAmt * (1.0 - smoothstep(4.0, 16.0, deg)) * (1.0 - Vol * 0.7);\n"
     "soil *= lerp(float3(1.0, 1.0, 1.0), NAlluvTint, saturate(fanK));"),
    ("float3 stone = mean * RockTint * bedRatio * Stone;", "float3 stone = mean * RockTint * NRockTint * bedRatio * Stone;"),
    ("return c * lerp(0.48, 1.0, M.b);", "return c * lerp(NCavity, 1.0, M.b);"),
]
RANGE_LAND_ADD = ('NFootNoise', 'NColSat', 'NColContrast', 'NSoilTint', 'NFootTint', 'NPatch', 'NBedsK', 'NRedAmt', 'NRedTint', 'NAlluvAmt', 'NAlluvTint', 'NRockTint', 'NCavity')
MESA_EDITS = [
    ("float3 soil = mean * Col.rgb * 2.5;",
     "float3 colR = Col.rgb * 2.5;\n"
     "colR = max(lerp(dot(colR, float3(0.3, 0.59, 0.11)).xxx, colR, NColSat), 0.001);\n"
     "colR = pow(colR, NColContrast.xxx);\n"
     "// (the range's soil round it has its cavity and its shrubs over it: the apron as dark, NApronK)\n"
     "float3 soil = mean * colR * NSoilTint * NApronK;"),
    ("float3 rockC = mean * RockTint * ratio * Stone * Mul;", "float3 rockC = mean * RockTint * NRockTint * ratio * Stone * Mul;"),
]
MESA_LAND_ADD = ('NColSat', 'NColContrast', 'NSoilTint', 'NApronK', 'NRockTint')
NORMAL_EDIT = ("saturate(Haze * 0.38)", "saturate(Haze * NFlat)")

FINAL = """
// NATURE-20261201: shadow through the range's height map, then the air
float3 c = Land;
// round 8: where this point stands in its slope: the height map round it and 40 and 120 m up the fall (a texel is 11.7 m)
float h = Local.z * 0.01;
float2 xy = Local.xy * 0.01;
float deg = acos(saturate(normalize(N).z)) * 57.29578;
float nearK = 1.0 - saturate(Haze * 1.6);
float pxm = length(Camera - World) * 0.01 * 0.00125;   // (metres a pixel covers at 1600 across and 90 degrees)
float tx = 1.0 / 2048.0;
float hc = Hmap.SampleLevel(HmapSampler, UV, 0).r;
float hxp = Hmap.SampleLevel(HmapSampler, UV + float2(tx * 1.5, 0.0), 0).r, hxm = Hmap.SampleLevel(HmapSampler, UV - float2(tx * 1.5, 0.0), 0).r;
float hyp = Hmap.SampleLevel(HmapSampler, UV + float2(0.0, tx * 1.5), 0).r, hym = Hmap.SampleLevel(HmapSampler, UV - float2(0.0, tx * 1.5), 0).r;
float gx = hxp - hxm;
float gy = hyp - hym;
// (round 12: how far this point lies under the mean of the ground 18 m round it, metres: a hollow, a drainage, is positive)
float hollow = ((hxp + hxm + hyp + hym) * 0.25 - hc) * %(span)f;
float2 fall = float2(gx, gy) / max(length(float2(gx, gy)), 1e-7);
float riseA = (Hmap.SampleLevel(HmapSampler, UV + fall * (40.0 / %(map)f), 0).r - hc) * %(span)f / 40.0;
float riseB = (Hmap.SampleLevel(HmapSampler, UV + fall * (120.0 / %(map)f), 0).r - hc) * %(span)f / 120.0;
float above = max(riseA, riseB);
float tn = 0.5 + 0.25 * sin(xy.x * 0.0127 + 2.0 * sin(xy.y * 0.0091)) + 0.25 * sin(xy.y * 0.0173 - xy.x * 0.0071 + 1.5 * sin(xy.x * 0.0043));
// talus: grey-brown debris below the steep, on the lower slopes (7-40 degrees) from the foot to some tens of metres, more under a rise
// (round 9: a solid apron in the lowest part, and fingers of it up the fall lines above that, streaks along the fall, not blotches)
float across = dot(xy, float2(-fall.y, fall.x));
float streak = 0.5 + 0.3 * sin(across * 0.11 + 1.7 * sin(across * 0.023 + h * 0.05)) + 0.2 * sin(across * 0.29 + 0.9 * sin(across * 0.051));
float topT = TalusTop * (0.7 + 0.6 * tn);
float apron = 1.0 - smoothstep(topT * 0.45, topT * 0.7, h);
float finger = (1.0 - smoothstep(topT * (0.6 + 0.7 * streak), topT * (0.75 + 0.8 * streak), h)) * smoothstep(0.45, 0.7, streak);
float band = smoothstep(0.5, 3.0, h) * max(apron, finger);
float slopeT = smoothstep(6.0, 13.0, deg) * (1.0 - smoothstep(40.0, 50.0, deg));
float talus = saturate(TalusK * band * slopeT * lerp(0.6, 1.0, smoothstep(0.3, 0.9, above)));
// the beds: dipping a little, warped, each cycle its own (a hard ledge of its own thickness in some, a red bed in some, the rest soft);
// they show on the steep faces, not through the debris on the gentle ones
float warp = 7.0 * sin(xy.x * 0.0061 + 1.7 * sin(xy.y * 0.0043)) + 4.0 * sin(xy.y * 0.0107 - xy.x * 0.0039 + 1.3 * sin(xy.x * 0.0021)) + 1.6 * sin(xy.x * 0.033 + xy.y * 0.021);
float bm = max(BandM, 1.0);
float zb = h + dot(xy, float2(0.021, -0.013)) + warp * BandWarp;
float kb = floor(zb / bm);
float fb = frac(zb / bm);
float r1 = frac(sin(kb * 12.9898 + 4.1) * 43758.5453);
float r2 = frac(sin(kb * 78.233 + 1.7) * 24634.6345);
float r3 = frac(sin(kb * 39.425 + 7.3) * 15731.743);
float hardW = r2 < 0.45 ? 0.08 + 0.42 * r1 : 0.0;
float eb = 0.02 + 0.03 * r3;
float hard = hardW > 0.0 ? smoothstep(1.0 - hardW - eb, 1.0 - hardW + eb, fb) : 0.0;
float redB = (r2 > 0.45 && r2 < 0.68) ? smoothstep(0.15, 0.25, fb) * (1.0 - smoothstep(0.5 + 0.35 * r1, 0.6 + 0.35 * r1, fb)) : 0.0;
float lam = 0.95 + 0.05 * sin(zb * 6.2832 / (bm * 0.19));
float3 bed = lerp(BandDark * (0.92 + 0.22 * r3), BandLight, hard);
bed = lerp(bed, BandDark * float3(1.04, 0.86, 0.8), redB * 0.6) * lam;
float vis = BandK * (0.3 + 0.7 * smoothstep(12.0, 32.0, deg)) * (1.0 - talus) * nearK;
c *= lerp(float3(1.0, 1.0, 1.0), bed, saturate(vis));
// the caprock: a steep face whose ground 40 m up the fall is near level is a rim: a pale hard bed there
// (round 9: also the crest of a rounded hill, where the fall flattens toward the top: the hard bed it is left standing on)
float rim = smoothstep(10.0, 24.0, deg) * (1.0 - smoothstep(0.15, 0.5, riseA)) * (1.0 - smoothstep(0.3, 0.7, riseB)) * smoothstep(25.0, 60.0, h);
// (round 9: the cap keeps the land's own hue, paler and warmer: a grey cap read as snow at dusk)
c *= lerp(float3(1.0, 1.0, 1.0), CapTint, saturate(CapK * rim * nearK));
float lumc;
// the debris itself: the land's own light, grey-brown, in blocks near
float2 qb = frac(floor(xy / 2.5) * float2(0.1031, 0.1030));
qb += dot(qb, qb.yx + 33.33);
float blk = lerp(1.0, 0.82 + 0.36 * frac((qb.x + qb.y) * qb.x), 1.0 - smoothstep(0.6, 2.0, pxm));
// (round 12: and coarser at middle distance, blocks and slides of some metres, so the apron reads as debris and not as a grey wash)
float2 qc = frac(floor(xy / 7.0 + float2(0.0, h * 0.11)) * float2(0.1031, 0.1030));
qc += dot(qc, qc.yx + 33.33);
blk *= lerp(1.0, 0.7 + 0.6 * frac((qc.x + qc.y) * qc.x), TalusBlk * smoothstep(0.4, 1.2, pxm) * (1.0 - smoothstep(5.0, 10.0, pxm)));
lumc = dot(c, float3(0.3, 0.59, 0.11));
// (the debris never brighter than the slope it lies on: TalusTint under 1 (its luminance about .82 of the slope's), warm grey; at dusk it
// must not be the palest land)
float3 deb = lumc * TalusTint * blk;
deb *= min(1.0, lumc * 0.95 / max(dot(deb, float3(0.3, 0.59, 0.11)), 1e-4));
c = lerp(c, deb, talus * (1.0 - saturate(Haze * 1.2 * NearGate)));
// junipers past the meshes' reach: a dark speckle, one in a cell at most, at least a pixel and a half across, fainter for that; a tone
// in their place where a cell is under a few pixels
// (round 10: in groups, on the lower and mid slopes, few on the high ground and none on the rims)
float grp = 0.5 + 0.3 * sin(xy.x * 0.019 + 2.2 * sin(xy.y * 0.013)) + 0.2 * sin(xy.y * 0.047 - xy.x * 0.031);
// (round 14: stands of some hundred metres and bare ground between, so the groups read at 1-3 km)
float grpB = 0.5 + 0.3 * sin(xy.x * 0.0071 + 1.9 * sin(xy.y * 0.0053 + 0.7)) + 0.2 * sin(xy.y * 0.0113 + xy.x * 0.0047 + 2.0);
grp = lerp(grp, grp * 0.5 + grpB * 0.7 - 0.1, JunGrpBig);
// (round 12: more on the slopes that face north, out of the sun, and in the hollows and drainages, as the real ones stand: fall is up the
// slope in the map's u and v, v to the south, so a slope that faces north rises to the south)
float northF = saturate(0.5 + 0.6 * fall.y);
float drainF = smoothstep(0.15, 1.5, hollow);
float dens = JunK * 1.6 * smoothstep(4.0, 12.0, deg) * (1.0 - smoothstep(JunSlope - 10.0, JunSlope, deg)) * (1.0 - talus * 0.6) * (1.0 - JunRim * rim) * smoothstep(JunGrpLo, JunGrpHi, grp + 0.3 * JunDrain * drainF) * (1.0 - JunHigh * smoothstep(60.0, 160.0, h));
dens *= max(0.0, 1.0 + JunNorth * (2.0 * northF - 1.0)) * (1.0 + JunDrain * drainF);
// (round 9: farther, a dot stands for a clump: the cell doubles with distance, two sizes cross-faded so nothing pops)
float lv = log2(max(1.0, pxm * JunPxC / JunCell));
float l0 = floor(lv);
float dotSum = 0.0;
float jFade = (1.0 - saturate(Haze * JunHaze)) * smoothstep(0.25, 0.7, pxm);
// (round 10, cost: the two cells only where a dot can show: on what is near or under the haze's full, and with junipers wanted)
[branch] if (dens > 0.001 && jFade > 0.001)
for (int li = 0; li < 2; li++)
{
    float sz = exp2(l0 + li);
    float cellS = JunCell * sz;
    float2 cellJ = floor(xy / cellS);
    float2 qj = frac(cellJ * float2(0.1031, 0.1030) + sz * 0.0173);
    qj += dot(qj, qj.yx + 33.33);
    float j1 = frac((qj.x + qj.y) * qj.x), j2 = frac((qj.x + qj.x) * qj.y), j3 = frac((qj.y + qj.y) * qj.x), j4 = frac((qj.x + qj.y) * qj.y * 1.37);
    // (round 21: a wider spread of sizes, many small and a few big; the dot anywhere in its cell; clumps over a few cells by a value noise;
    // a second, smaller lobe beside it; the edge softer and lighter than the core)
    float szr = lerp(0.4 + 1.2 * j3 * j3, 0.25 + 2.4 * j3 * j3 * j3, JunSzV);
    float rj = JunR * szr * sqrt(sz) * 1.2;
    float re = max(rj, JunPx * pxm);
    float2 cen = (cellJ + (0.5 - 0.5 * JunJit) + JunJit * float2(j1, j2)) * cellS;
    float dj = length(xy - cen);
    float2 cp = cellJ / 2.3 + sz * 0.37;
    float2 ci = floor(cp), cf = frac(cp);
    cf = cf * cf * (3.0 - 2.0 * cf);
    float n00 = frac(sin(dot(ci, float2(127.1, 311.7))) * 43758.5453), n10 = frac(sin(dot(ci + float2(1.0, 0.0), float2(127.1, 311.7))) * 43758.5453);
    float n01 = frac(sin(dot(ci + float2(0.0, 1.0), float2(127.1, 311.7))) * 43758.5453), n11 = frac(sin(dot(ci + float2(1.0, 1.0), float2(127.1, 311.7))) * 43758.5453);
    float cl = lerp(lerp(n00, n10, cf.x), lerp(n01, n11, cf.x), cf.y);
    float densC = dens * lerp(1.0, 2.0 * smoothstep(0.3, 0.8, cl), JunClump);
    float ang = 6.2832 * frac(j1 * 7.31 + j2 * 3.17);
    float r2 = re * (0.55 + 0.35 * frac(j3 * 5.71));
    float dj2 = length(xy - cen - rj * JunLobe * float2(cos(ang), sin(ang)));
    float eg = max(pxm * JunEdge, 0.05);
    float cov1 = saturate((re - dj) / eg + 0.5) * lerp(1.0, 1.0 - 0.5 * smoothstep(0.35, 1.0, dj / re), JunSoft);
    float cov2 = saturate((r2 - dj2) / eg + 0.5) * lerp(1.0, 1.0 - 0.5 * smoothstep(0.35, 1.0, dj2 / r2), JunSoft) * saturate(JunLobe * 4.0);
    float d1 = (j4 < densC ? 1.0 : 0.0) * max(cov1, cov2) * min(1.0, max(JunMin, (rj * rj) / (re * re) * 1.6));
    dotSum += d1 * (li == 0 ? 1.0 - frac(lv) : frac(lv));
}
float dot1 = saturate(dotSum);
float speck = smoothstep(0.25, 0.7, pxm);
float toneJ = dens * 0.06 * smoothstep(8.0, 20.0, pxm);
float wJ = saturate(dot1 * speck * 0.9 + toneJ) * (1.0 - saturate(Haze * JunHaze));
c = lerp(c, JunColor, wJ);
float lit = 1.0;
float3 L = SunL;
if (ShadowK > 0.001 && L.z > 0.004)
{
    float lxy = max(length(L.xy), 0.0001);
    float2 duv = (L.xy / lxy) / %(map)f;
    float rise = L.z / lxy;
    float h0 = Local.z * 0.01 + Bias;
    float t = 25.0;   // (a texel is 11.7 m: nearer than this the map is the slope itself)
    float m = 1.0;
    for (int i = 0; i < 24; i++)   // (24 steps x1.27: out to 7.6 km; once fully in shade it stops, so low suns cost less)
    {
        float2 uv = UV + duv * t;
        if (uv.x < 0.0 || uv.y < 0.0 || uv.x > 1.0 || uv.y > 1.0) break;
        float H = Hmap.SampleLevel(HmapSampler, uv, 0).r * %(span)f - %(low)f;
        m = min(m, (h0 + rise * t - H) / t);
        if (m < -Pen) break;
        t *= 1.27;
    }
    lit = smoothstep(-Pen, Pen, m);
}
float ndl = saturate(dot(normalize(N), normalize(SunW)));
float keep = 1.0 / (1.0 + SunSky * ndl);
c *= lerp(1.0, keep, (1.0 - lit) * ShadowK);
// (round 12: the face the sun is on, lifted and warmed by day (NSunLift, 1 at dusk and night): more spread between sun and shade, near only)
float sunFace = smoothstep(0.1, 0.55, ndl) * lit * (1.0 - saturate(Haze * 1.5 * NearGate));
c *= lerp(float3(1.0, 1.0, 1.0), SunLift, sunFace);
// (round 21: and its saturation, lower at dusk, so the lit hills read warm earth and not an orange glow)
float lumS = dot(c, float3(0.2126, 0.7152, 0.0722));
c = lerp(c, lerp(lumS.xxx, c, LitSat), sunFace);
// what lies in shade, cast or turned away, takes the warm light thrown back by the sunlit land round it, not only the blue sky's
float shade = 1.0 - smoothstep(0.0, 0.35, ndl * lit);
c *= lerp(float3(1.0, 1.0, 1.0), Warm, shade * WarmK * (1.0 - saturate(Haze * 1.5)));
// aerial perspective: what is far loses its own colour toward grey before the air's light goes over it
float lum = dot(c, float3(0.2126, 0.7152, 0.0722));
c = lerp(c, float3(lum, lum, lum), saturate(Haze * Desat));
float3 outC = c * (1.0 - saturate(Haze * Absorb));
// (a look at the masks, for tuning only: 1 haze, juniper density, rim; 2 talus, height over the plain / 200 m, the dots' fade; 3 the dots)
if (DbgK > 0.5) outC = DbgK < 1.5 ? float3(saturate(Haze), saturate(dens), rim) : (DbgK < 2.5 ? float3(talus, saturate(h / 200.0), jFade) : float3(dot1, speck, saturate(pxm * 0.1)));
// (4-7: one value in grey, half scale, to read against 7's flat .5: the dots' weight, the haze, the dots, nothing)
if (DbgK > 3.5) outC = 0.5 * (DbgK < 4.5 ? wJ : (DbgK < 5.5 ? saturate(Haze) : (DbgK < 6.5 ? dot1 : 1.0))).xxx;
return outC;
"""

state = {}


def param(mat, name, x, y):
    v = PARAMS[name]
    if isinstance(v, tuple):
        return G.node(mat, unreal.MaterialExpressionVectorParameter, x, y, parameter_name=name, default_value=unreal.LinearColor(v[0], v[1], v[2], 1))
    return G.node(mat, unreal.MaterialExpressionScalarParameter, x, y, parameter_name=name, default_value=v)


def pin(mat, name, x, y):
    """A parameter as a custom node's input: a vector's RGB, a scalar as it is."""
    p = param(mat, name, x, y)
    return (p, 'RGB') if isinstance(PARAMS[name], tuple) else p


def edited(code, edits, what):
    for old, new in edits:
        if old not in code:
            raise RuntimeError('%s: the graph has changed, not found: %s' % (what, old[:70]))
        code = code.replace(old, new)
    return code


def patched_custom(real):
    def custom(mat, code, inputs, output, x, y):
        kind = None
        if "// the foot: the ground's own soil" in code:
            kind, code = 'land', edited(code, RANGE_EDITS, 'range land')
            inputs = dict(inputs)
            for i, n in enumerate(RANGE_LAND_ADD):
                inputs[n] = pin(mat, n, x - 300, y + 900 + i * 80)
        elif "// the range's own far soil here" in code:
            kind, code = 'land', edited(code, MESA_EDITS, 'mesa land')
            inputs = dict(inputs)
            for i, n in enumerate(MESA_LAND_ADD):
                inputs[n] = pin(mat, n, x - 300, y + 900 + i * 80)
        elif code.startswith('float d = length(Camera - World) * 0.01; return Most *'):
            kind = 'haze'
        elif 'float3 flat_ = normalize(float3(0, 0, 1) * 0.7 + toEye * 0.7);' in code:
            kind, code = 'normal', edited(code, [NORMAL_EDIT], 'normal')
            inputs = dict(inputs)
            inputs['NFlat'] = pin(mat, 'NFlat', x - 300, y + 300)
        n = real(mat, code, inputs, output, x, y)
        if kind:
            state[kind] = n
        return n
    return custom


class LProxy:
    """MaterialEditingLibrary with base colour and emissive taken over: the graph's own lerp(land, HazeColor, haze) is left unused."""
    def __getattr__(self, name):
        return getattr(RealL, name)

    @staticmethod
    def connect_material_property(expr, out, prop):
        if prop == unreal.MaterialProperty.MP_BASE_COLOR:
            return finish(state['mat'])
        return RealL.connect_material_property(expr, out, prop)


def finish(mat):
    node = G.node
    for k in ('land', 'haze', 'normal'):
        if k not in state:
            raise RuntimeError('the graph has changed: no %s node found' % k)
    wp = node(mat, unreal.MaterialExpressionWorldPosition, 0, 600)
    local = node(mat, unreal.MaterialExpressionTransformPosition, 200, 600)
    local.set_editor_property('transform_source_type', unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD)
    local.set_editor_property('transform_type', unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
    G.wire(wp, '', local, '')
    uv0 = node(mat, unreal.MaterialExpressionTextureCoordinate, 0, 700, coordinate_index=0)
    hobj = node(mat, unreal.MaterialExpressionTextureObject, 0, 800)
    hobj.set_editor_property('texture', state['height'])
    hobj.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE)
    cam = node(mat, unreal.MaterialExpressionCameraPositionWS, 0, 500)
    final = G.custom(mat, FINAL % dict(map=MAP_M, span=HEIGHT_SPAN, low=HEIGHT_LOW),
                     dict(Land=state['land'], Haze=state['haze'], N=state['normal'], UV=uv0, Local=local, Hmap=hobj,
                          SunL=pin(mat, 'NSunL', 0, 900), SunW=pin(mat, 'NSunW', 0, 980), ShadowK=pin(mat, 'NShadowK', 0, 1060),
                          SunSky=pin(mat, 'NSunSky', 0, 1140), Pen=pin(mat, 'NPenumbra', 0, 1220), Bias=pin(mat, 'NBias', 0, 1300),
                          Absorb=pin(mat, 'NHazeAbsorb', 0, 1380), Warm=pin(mat, 'NShadeWarm', 0, 1540), WarmK=pin(mat, 'NShadeWarmK', 0, 1620), Desat=pin(mat, 'NHazeDesat', 0, 1780),
                          BandM=pin(mat, 'NBandM', 0, 2180), BandK=pin(mat, 'NBandK', 0, 2260), BandDark=pin(mat, 'NBandDark', 0, 2340), BandLight=pin(mat, 'NBandLight', 0, 2420),
                          Camera=cam, World=wp, BandWarp=pin(mat, 'NBandWarp', 0, 2500), CapK=pin(mat, 'NCapK', 0, 2580), CapTint=pin(mat, 'NCapTint', 0, 2660),
                          TalusK=pin(mat, 'NTalusK', 0, 2740), TalusTint=pin(mat, 'NTalusTint', 0, 2820), TalusTop=pin(mat, 'NTalusTop', 0, 2900),
                          JunK=pin(mat, 'NJunK', 0, 2980), JunCell=pin(mat, 'NJunCell', 0, 3060), JunR=pin(mat, 'NJunR', 0, 3140), JunColor=pin(mat, 'NJunColor', 0, 3220),
                          JunNorth=pin(mat, 'NJunNorth', 0, 3300), JunDrain=pin(mat, 'NJunDrain', 0, 3380), JunHigh=pin(mat, 'NJunHigh', 0, 3460), JunHaze=pin(mat, 'NJunHaze', 0, 3540),
                          JunMin=pin(mat, 'NJunMin', 0, 3620), JunSlope=pin(mat, 'NJunSlope', 0, 3700), SunLift=pin(mat, 'NSunLift', 0, 3780), TalusBlk=pin(mat, 'NTalusBlk', 0, 3860), DbgK=pin(mat, 'NDebug', 0, 3940),
                          JunPx=pin(mat, 'NJunPx', 0, 4020), JunEdge=pin(mat, 'NJunEdge', 0, 4100), JunPxC=pin(mat, 'NJunPxC', 0, 4180), JunRim=pin(mat, 'NJunRim', 0, 4260), NearGate=pin(mat, 'NNearGate', 0, 4340),
                          JunGrpLo=pin(mat, 'NJunGrpLo', 0, 4420), JunGrpHi=pin(mat, 'NJunGrpHi', 0, 4500), JunGrpBig=pin(mat, 'NJunGrpBig', 0, 4580),
                          JunJit=pin(mat, 'NJunJit', 0, 4660), JunSzV=pin(mat, 'NJunSzV', 0, 4740), JunClump=pin(mat, 'NJunClump', 0, 4820), JunLobe=pin(mat, 'NJunLobe', 0, 4900),
                          JunSoft=pin(mat, 'NJunSoft', 0, 4980), LitSat=pin(mat, 'NLitSat', 0, 5060)), F3, 400, 700)
    RealL.connect_material_property(final, '', unreal.MaterialProperty.MP_BASE_COLOR)
    # the air's light over the far land, and a fill of the sky's own light on the land itself (dusk: the sky still lights the ground)
    # (the air's colour by how much of it there is: warm grey in the first of it, blue-violet in the most)
    # (round 5: the dusk's fill by the face's turn to the sun: full on what faces it, a dark mauve on what does not, so the land is not self-lit)
    air = G.custom(mat, 'float ndl = saturate(dot(normalize(N), normalize(SunW)));\n'
                        'float3 f = Fill * Land * lerp(Shade, Lit, smoothstep(0.0, 0.45, ndl));\n'
                        '// (round 8: the fill on the near land, not on the far: the far ranges stay a dark silhouette at dusk)\n'
                        'f *= lerp(1.0, FillFar, smoothstep(0.06, 0.4, Haze));\n'
                        'return Light * lerp(Near, Far, smoothstep(0.2, 0.8, Haze)) * Haze + f;',
                   dict(Light=pin(mat, 'NHazeLight', 0, 1460), Haze=state['haze'], Fill=pin(mat, 'NFill', 0, 1700), Land=final,
                        Near=pin(mat, 'NHazeNear', 0, 1860), Far=pin(mat, 'NHazeFar', 0, 1940), N=state['normal'], SunW=pin(mat, 'NSunW', 0, 2020),
                        Shade=pin(mat, 'NFillShade', 0, 2100), FillFar=pin(mat, 'NFillFar', 0, 2180), Lit=pin(mat, 'NFillLit', 0, 2260)), F3, 400, 1000)
    RealL.connect_material_property(air, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    return True


def import_height(root, name='T_Nature_Height', creosote=False):
    path = DEST + '/' + name
    if E.does_asset_exist(path):
        if E.get_metadata_tag(E.load_asset(path), 'S47Owner') != OWNER or not E.delete_asset(path):
            raise RuntimeError('not owned or not replaceable: ' + path)
    task = unreal.AssetImportTask()
    task.set_editor_property('filename', str(root / (name + '.png')))
    task.set_editor_property('destination_path', DEST)
    task.set_editor_property('destination_name', name)
    task.set_editor_property('replace_existing', True)
    task.set_editor_property('automated', True)
    task.set_editor_property('save', False)
    T.import_asset_tasks([task])
    tex = E.load_asset(path)
    if tex is None:
        raise RuntimeError(name + ' did not import')
    if creosote:
        # (as Tools/desertplants/import_assets.py's own atlas: the flora master's Map is SAMPLERTYPE_COLOR)
        tex.set_editor_property('srgb', True)
        tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_DEFAULT)
        E.set_metadata_tag(tex, 'S47Owner', OWNER)
        if not E.save_loaded_asset(tex):
            raise RuntimeError('could not save ' + path)
        return tex
    tex.set_editor_property('srgb', False)
    tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_GRAYSCALE)
    tex.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_WORLD)
    tex.set_editor_property('never_stream', True)
    tex.set_editor_property('address_x', unreal.TextureAddress.TA_CLAMP)
    tex.set_editor_property('address_y', unreal.TextureAddress.TA_CLAMP)
    tex.set_editor_property('filter', unreal.TextureFilter.TF_BILINEAR)
    E.set_metadata_tag(tex, 'S47Owner', OWNER)
    if not E.save_loaded_asset(tex):
        raise RuntimeError('could not save ' + path)
    return tex


def new_material(name):
    path = DEST + '/' + name
    mat = E.load_asset(path) if E.does_asset_exist(path) else None
    if mat is not None and E.get_metadata_tag(mat, 'S47Owner') != OWNER:
        raise RuntimeError('not owned: ' + path)
    if mat is None:
        mat = T.create_asset(name, DEST, unreal.Material, unreal.MaterialFactoryNew())
    else:
        RealL.delete_all_material_expressions(mat)
    return mat


def save_material(mat, out):
    errors = [str(e) for e in RealL.recompile_material(mat)]
    out['compile_errors'] = errors
    if errors:
        raise RuntimeError(mat.get_name() + ' failed: ' + '; '.join(errors))
    E.set_metadata_tag(mat, 'S47Owner', OWNER)
    if not E.save_loaded_asset(mat):
        raise RuntimeError('could not save ' + mat.get_name())
    out['path'] = mat.get_path_name()
    out['status'] = 'PASS'


def build_range(report):
    out = report.setdefault('range', {})
    rock = {'Cliff': E.load_asset(FF + '/T_FF_RangeCliff_D'), 'Basalt': E.load_asset(FF + '/T_FF_RangeBasalt_D'), 'N': E.load_asset(FF + '/T_FF_RangeRock_N'),
            'means': json.loads(Path(os.environ['S47_MESA_ROCK_JSON']).read_text())['means_linear']}
    tex = {}
    for layer in ('Sand', 'Crust', 'Gravel'):
        for role in ('D', 'H'):
            tex[layer, role] = E.load_asset('/Game/Backdrop/Textures/T_Ground%s_%s' % (layer, role))
    maps = [E.load_asset(FF + '/' + n) for n in ('T_FF_Range_N', 'T_FF_Range_M', 'T_FF_Noise', 'T_FF_Range_C', 'T_FF_Range_B')]
    if report.get('_normal') is not None:
        maps[0] = report['_normal']   # the sharpened range's own normal (sharpen_range.py)
    macro = unreal.load_asset('/Game/Web/Tex/T4.T4')
    if None in maps or macro is None or None in rock.values() or None in tex.values():
        raise RuntimeError('a range texture is missing')
    mat = new_material('M_S47_NatureRange')
    state.clear()
    state.update(mat=mat, height=report['_height'])
    IR.build_material(mat, tex, rock, macro, maps[0], maps[1], maps[2], maps[3], maps[4], out)
    save_material(mat, out)
    return mat


def with_nature_dest(fn, *args):
    """import_range's own mesh and texture import, into /Game/Nature under our owner tag."""
    was = IR.DEST, IR.MESH, IR.OWNER
    IR.DEST, IR.MESH, IR.OWNER = DEST, 'SM_S47_NatureRange', OWNER
    try:
        return fn(*args)
    finally:
        IR.DEST, IR.MESH, IR.OWNER = was


def build_mesa(report):
    out = report.setdefault('mesa', {})
    mat = new_material('M_S47_NatureMesa')
    state.clear()
    state.update(mat=mat, height=report['_height'])
    IM.build_material(mat, out)
    save_material(mat, out)


def main():
    root = Path(os.environ['S47_NATURE_ROOT'])
    path = Path(os.environ['S47_NATURE_REPORT'])
    report = {'status': 'RUNNING'}
    try:
        if not E.does_directory_exist(DEST):
            E.make_directory(DEST)
        G.custom = patched_custom(G.custom)
        IR.L = LProxy()
        IM.L = LProxy()
        # S47_NATURE_MATONLY=1 (round 8): the materials only, on the height map, the normal and the mesh already in /Game/Nature
        mat_only = os.environ.get('S47_NATURE_MATONLY') == '1'
        if mat_only:
            report['_height'] = E.load_asset(DEST + '/T_Nature_Height')
            report['_normal'] = E.load_asset(DEST + '/T_Nature_Range_N')
            if report['_height'] is None or report['_normal'] is None:
                raise RuntimeError('materials only, but T_Nature_Height or T_Nature_Range_N is not in ' + DEST)
        else:
            report['_height'] = import_height(root)
        # round 8: the creosote's dusty atlas (make_creosote_dusty.py), if it is in the root
        if (root / 'T_Nature_CreosoteDusty.png').is_file():
            report['creosote'] = import_height(root, 'T_Nature_CreosoteDusty', True).get_path_name()
        # S47_NATURE_RANGE: sharpen_range.py's out, laid out as import_range.py reads (mesh/SM_S47_NatureRange.glb, range/T_Nature_Range_N.png)
        rroot = Path(os.environ['S47_NATURE_RANGE']) if os.environ.get('S47_NATURE_RANGE') and not mat_only else None
        if rroot:
            report['_normal'] = with_nature_dest(IR.import_texture, rroot, 'T_Nature_Range_N', False, unreal.TextureCompressionSettings.TC_NORMALMAP,
                                                 unreal.TextureGroup.TEXTUREGROUP_WORLD_NORMAL_MAP)
        mat = build_range(report)
        if rroot:
            report['mesh'] = {}
            with_nature_dest(IR.import_mesh, rroot, mat, report['mesh'])
        build_mesa(report)
        report['status'] = 'PASS_NATURE'
    except Exception:
        report['status'] = 'FAIL'
        report['error'] = traceback.format_exc()
    report.pop('_height', None)
    report.pop('_normal', None)
    path.write_text(json.dumps(report, indent=1, default=str) + '\n')


if os.environ.get('S47_NATURE_APPLY') == '1':
    main()
