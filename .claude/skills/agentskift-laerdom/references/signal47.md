# SIGNAL / 47: erfaringer fra fletting, bygg og spillprøver

**Status** · Referanse. Historiske hendelser og kildeanalyse.

**Gjelder** · SIGNAL / 47, november 2026. Kontroller dagens prosjektregler, kode og arbeidsmiljø før en historisk løsning brukes.

**Sist kontrollert** · 19. november 2026.

## Flettekø og avbrudd

- **16. november. Gammel grenref.** Agentens nye commit lå på en annen worktree-gren enn refen som ble gitt til gaten. Den startet på gammel kode. En avbrutt gate etterlot en uprøvd fletting. Før omstart, sammenlign forventet SHA med grenref, sjekk arbeidskopiens eier og se om gate eller barn fortsatt kjører. Ved avvik, stans den berørte jobben og avklar hvilken ref som skal brukes.
- **16. november. Uventet commit mens gaten arbeidet.** En senere commit over flettecommiten hindret automatisk tilbakerulling. Senere grupper arvet samme feil. Gaten sjekker at HEAD fortsatt er committen den flettet. Ved avvik, behold gjeldende arbeid og finn sist verifiserte tilstand før eventuell gjenoppretting. Kjør neste gruppe når du har avklart feilen fra første gruppe.
- **Revert, avhengighet og test.** Ved å gjeninnføre innhold fra en flettet og senere reversert gren, vurder Git-ancestry og den reverserte endringen. En ny merge kan gi «already up to date» selv om innholdet er borte. Velg rett gjeninnføring etter historikken. Gi nye tilleggsprøver eksplisitt startvilkår, tidsgrense og resultat. Skill en prøve som aldri startet fra en prøve som fant en feil.
- **Foreslått forebygging, ikke innført i kjeden.** I `Tools/mergegate/chain/chain.sh` sjekker den viste forhåndsprøven hver ref mot samme base. Den faktiske kjeden bruker forrige syntetiske commit som base for neste gren. Prøv to grener som begge flettes inn mot basen, men endrer samme linje på forskjellige måter. Forhåndsprøven skal oppdage konflikt i gruppen. En annen prøve skal avvise en ref som finnes, men peker på feil SHA. En isolert Git-prøve 19. november bekreftet konflikten, en gyldig gruppe, feil SHA og riktig SHA. Dette prøvde kontrollprinsippet med Git. Selve leveringskjeden ble kildekontrollert. [Flettekjedens kilde](../../../../Tools/mergegate/chain/chain.sh) · [Gatens kilde](../../../../Tools/mergegate/gate.py)

## Import, ressurser og tilbakebygg

- **15. november. Lyd forsvant etter full import.** Importen fjernet 22 genererte filer. Sjekk hva importøren kan tømme og hvilke nødvendige filer som må bevares. Sammenlign relevant fil- eller pakkemanifest med siste fungerende bygg. Bruk samsvarende importør og frosset kilderevisjon. Kontroller faktisk deleliste hvis en eksport endrer antall deler.
- **16. november. Tilbakerullingskandidat manglet.** Leveringsverktøyet ventet en kandidat for faktisk installert bygg. Registrer kandidat og sjekk avhengigheten før rydding. Bruk prosjektets avtalte disk- og gjenopprettingsrutiner og beskytt installert versjon og nødvendige originaler. Sammenlign innhold ved eventuell gjenoppretting.
- **18. november. Modellcache var en avhengighet.** En mappe som så ut som cache inneholdt stemmemodeller som en jobb trengte. Før opprydding, sjekk eier, aktive prosesser og hva som leser mappa. En katalog kan være kritisk for et verktøy selv om navnet tilsier cache.
- **18. november. Arbeidskopi skiftet gren under kjørende jobb.** Mål arbeidskopiens eier og aktive enheter før grenbytte. Bruk unike profiler og utdata per prøve. Kontroller at riktig jobb eier kopien og at en eldre jobb ikke fortsatt bruker den.

## Prosess, kø og lås

- **18. november. Blender-kall under levering.** Også et kort Blender-kall kunne kollidere med pakkingen. Bruk prosjektets gjeldende kø og vakt for alle relevante motorverktøy. Før du bruker et gammelt importskript, sjekk både hvilken revisjon det kommer fra og hvordan gjeldende leveringslås påvirker det.
- **18. november. Vranglås mellom Blender-kø og levering.** Leveringen ventet på en prosess som så ut som Blender fordi et argumentsøk traff den ventende køkommandoen. Køen ventet selv på leveringen. Kontroller faktisk prosessidentitet og låseier. Skill ventende klient fra aktiv motorprosess. Etter en endring i sperrer, se at køen går videre og at en avbrutt forelder har ryddet eller frigitt sine barn.

## Prøver og spillerreisen

- Sammenlign logg fra bestått og feilet prøve ved mistanke om frametid, lydklokke eller fokus. Vent på observerbar tilstand. For båndopptakeren håndteres stopp som i spillet, med PLAY der tilstanden ber om det. Slate-klikk må få forventet hover, trykk og slipp.
- Når en spillregel endres, søk etter prøver som bruker gamle grenseverdier. Vurder målegrunnlaget før du endrer testen. Sjekk at bevegelse over hakk og prøvens venting behandler tid og tilstand på sammenhengende måte.
- Ved spillprøving, registrer konkrete funn med tidspunkt og observerbar virkning. For oppdrag, se på melding, aktiv oppgavelinje, kartmerke og ryddepunkt når fasen skifter. Sjekk at planlagte oppdrag og tilfeldige hendelser har riktig stedseierskap, og at spilleren kan finne nødvendige ledetråder gjennom de faktiske åpningene og utsiktspunktene.
- [Prosjektets Unreal-regler](../../../../unreal/AGENTS.md) og [leveringskjeden](../../../../Tools/mergegate/README.md) styrer dagens prøveomfang. Bruk én rask, relevant kontroll under iterasjon, og den avtalte tyngre prøven ved leveringspunkt.
