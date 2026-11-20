# AnyMachine: referanser først, modellen som kode

**Status:** Referanse, ikke prøvd hos oss · **Lagt til:** 20. november 2026 (Tom) · **Kilde:** [apekshik/anymachine](https://github.com/apekshik/anymachine), MIT-lisens, commit `d5e8889` · **Lokal kopi:** `~/Assets/tools/anymachine` (536 MB, utenfor Git)

AnyMachine er en arbeidsmåte for å la en agent bygge mekaniske modeller i Blender med Python. Metoden står i [PIPELINE.md](https://github.com/apekshik/anymachine/blob/main/PIPELINE.md). Den utfyller [Blender-arbeidsflyten for bygg](BLENDER_BUILDING_WORKFLOW.md) og regelen vår for viktige objekter (referansepakke, én modell, baket PBR, kritiker i spillet).

## Hva metoden går ut på

- **Referanser før geometri.** Ett konseptbilde blir til et turnaround-ark (seks retninger på grå bakgrunn), enkeltvisninger og et nærbildeark per mekanisme. Ingenting modelleres fra et helbilde alene.
- **Deleliste før skript.** `PARTS.md` fastsetter skala, akser, mål, hver del og hvert ledd før modelleringen starter.
- **Modellen er kode.** Ett Python-skript bygger deler, materialer, UV, baking, rigg, animasjoner og eksport. En designendring er en endring i skriptet.
- **To slags geometri.** Det som endrer silhuetten på spilleavstand, er ekte geometri. Bolter, sveiser og nagler under ca. 8 mm bygges også, men bare for normalkartet.
- **Sammenlign, så en planlagt andre runde.** Modellen rendres fra de samme retningene som arket og legges ved siden av. Første runde blir alltid enklere enn arket, så andre runde er en del av planen.
- **Maskinkontroll.** Hver parameter sveipes for deler som går gjennom hverandre, fotgliding måles, og GLB-en importeres på nytt og sammenlignes.
- **Ledd som 0–1-parametre.** Hvert ledd får en egenskap fra 0 til 1 med grenser, og bakes til lineære glTF-klipp.

Bildegenererte 3D-modeller (Tripo, Meshy) brukes bare som «hud» å måle leddakser på, eller til bakgrunnsrekvisitter ingen går bort til.

## Hvor det passer hos oss

| Oppgave | Bruk |
| --- | --- |
| **JEEP2-ROUND2** (kritikere 5/10: panser, skjermbreddere, dashbord) | Del 2 av metoden: ark fra seks retninger og nærbildeark av cowl, skjermer og dashbord, så deleliste og én andre runde mot arkene. |
| **Parabolene og array-reparasjonen** | Del 1: elevasjon og asimut som 0–1-parametre med kollisjonssveip, synlige drev og kabler man kan følge. |
| **Dører, luker, porter, generatoren** | Hengsler bygd på målte akser, så ingenting går gjennom karmen. |
| **Viktige objekter** (mottaker, telex, oscilloskop, kamera) | Nærbildeark per betjeningsdel, og detaljer under 8 mm bare i normalkartet. |
| **Vesenenes gange** | Målingen av fotgliding kan brukes som kontroll. Selve bevegelsen følger animasjonsregelen vår (ekte bevegelse, retargetet). |

## Forbehold

- **Ikke prøvd hos oss.** Ingen skript fra kopien er kjørt her. Blender 5.2.2 er installert, og metoden oppgir Blender 5.2.
- **Les skriptene før de kjøres.** Koden er hentet utenfra. Bygging, rendering og kontroll skal ikke trenge nett.
- **Referansebildene i metoden lages med en betalt tjeneste** (`FAL_KEY`). Hos oss lager Tom eller ChatGPT referansearkene, som i regelen for viktige objekter.
- **Baking på GPU-farm har vi ikke.** Lokalt kjøres geometrikontroll (`--nobake`) og små bakinger gjennom `q.py`, én motorjobb om gangen.
- **Resultatene er spillrekvisitter**, og forfatteren sier selv at de er enklere og flatere enn arkene.
- **Modellene i kopien** (helikopter, rifler, oljeriggutstyr, gåmaskin) passer ikke 1986 i New Mexico og tas ikke inn i spillet. Det er metoden og de delte delebyggerne (`hardsurface/rig2_blender/kit`, `hs.py`) som er nyttige.
- **Varemerker:** jeepen skal fortsatt være generisk, uten logo, grill eller profil fra et bestemt merke.

## Første prøve

Jeep 2, runde 2, én del: dashbordet. Lag ark, deleliste og byggeskript etter del 2, sammenlign mot arket, og la en kritiker vurdere den i spillet. Gir det bedre resultat enn dagens runde, brukes metoden på resten av bilen.
