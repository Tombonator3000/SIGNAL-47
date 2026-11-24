# Skyggemannen

**Status** · Under arbeid. **Gjelder** · Visuelt design og 3D-kandidat for Skyggemannen i SIGNAL / 47. **Sist kontrollert** · 18. november 2026.

På avstand leses figuren som et menneske som står helt stille. Ved nærmere blikk virker underarmene for lange, halsen for smal og det ene øyet litt høyere enn det andre. De store, stående øynene ligger dypt og er nesten svarte. Bare en smal refleks langs kanten kan røpe dem. I svakt lys skal konturen være det første spilleren ser. Ansiktet skal være vanskelig å lese selv når figuren står nærmere.

[Originalt referansebilde til Tripo](shadow-man-tripo-input.png) · [Teksturert GLB](S47_Shadow_Man_H31.glb) · [Privat modell i Tripo Studio](https://studio.tripo3d.ai/workspace/generate/a74ff75d-8f36-44d7-a283-37b5c4784dfe) · [Skyggemannen i designbibelen](../../../DesignBible-2026-10-27/DESIGNBIBEL.md)

Tripo H3.1 genererte en høyoppløst modell fra referansebildet. Eksporten inneholder 1 976 302 trekanter og tre innebygde teksturbilder. 4K var valgt ved eksport. Modellen er kontrollert i Tripo-visningen. Den må retopologiseres før bruk som spillmodell og er foreløpig uprøvd i Unreal.

Referansen er laget med innebygd ImageGen. Den nøytrale bakgrunnen og den åpne posituren gjør kroppskonturen lesbar for 3D-rekonstruksjonen. Materialretningen i Unreal er matt kullsvart hud og en svak refleks i øynene, med emissiv på null. Kontroller kontrasten i vanlig nattlys og i ytterkanten av lommelykta. Designbibelens atferd for Skyggemannen gjelder videre.

## V2 med antydet smil

Kragebeina og ribbeina trer tydeligere fram, med et litt hulere bryst og en smalere midje. Den lukkede munnlinjen går for langt ut i kinnene. I mørket skal den bare skimtes.

[Revidert referanse](shadow-man-tripo-input-v2.png) · [Teksturert V2-GLB](S47_Shadow_Man_H31_V2.glb) · [Privat V2 i Tripo Studio](https://studio.tripo3d.ai/workspace/generate/68c280bb-8d12-4d6c-a2a1-9d91d735b58c)

V2 er kontrollert i Tripo-visningen. GLB-en har 1 886 030 trekanter og tre innebygde 4K-teksturer. Smilelinjen er tydeligere under studiolyset i Tripo enn i referansen. Sjekk hvor svakt det leses i faktisk nattlys etter retopologi.

ImageGen-redigering av originalbildet.

> Precision edit supplied original Shadow Man reference. Change ONLY two things. (1) Make body moderately more gaunt: subtly hollow the abdomen and cheeks, slightly thin upper arms and thighs, sharpen collarbones and faint rib contours under intact skin. Keep near-human anatomy and original height. (2) Replace the small straight mouth with a disquieting very thin closed smile, stretching laterally much too far into BOTH cheeks, approximately 1.7x the original mouth width, corners subtly and unevenly raised, like one faint shallow compressed crease in this nearly black face. No teeth, no open mouth, no torn skin, no wounds, no painted lips. Keep the smile low-contrast, only just visible in soft light yet clear enough to inform image-to-3D. Preserve the figure's identity, head and huge recessed dark eyes without emission, original near-black matte surface, strict front A-pose, centered whole figure including fingertips/toes, exact proportions of frame, gray seamless background and subdued lighting. Preserve the clean silhouette margins and separation useful to Tripo image-to-3D. Portrait.

## Bildeprompt for første versjon

> Generate one production reference image for image-to-3D mesh reconstruction: an original unsettling game creature called Shadow Man. Single isolated full-body figure head to toes, strict front view with only slight natural asymmetry, centered, neutral A-pose with arms 22 degrees away from torso and hands clear at the sides, both feet flat with a gap, whole outline with safe margins. Near-human adult silhouette, vertically stretched but plausible, compact bald egg-shaped head, narrow neck, one shoulder fractionally lower, slightly overlong forearms and bony fingers, narrow ribcage. No visible clothing seams, no props; seamless matte charcoal-black body with minimal surface detail and no visible genital anatomy. Very large deep black vertically oval eyes dominate the face, sunk under subtly raised rims, one a little higher than the other, only thin dim gray reflected edges so pupils are almost impossible to discern; no glowing, white, red, or bright eyes. Nearly effaced nose and barely perceptible closed mouth. Viscerally wrong, disquieting stillness like something trying to stand like a person; the almost entirely obscured face should suggest uncertainty. Subtle charcoal grading to show the full geometry for 3D while preserving near-black skin. Neutral medium-light slate gray flat seamless backdrop with no cast shadows, soft diffuse studio illumination and a thin subdued rim, no dramatic smoke, no scenery, no lettering, one body only, no graphic content. Realistic analog horror art direction, credible anatomy, grounded tactile finish. Portrait orientation.

