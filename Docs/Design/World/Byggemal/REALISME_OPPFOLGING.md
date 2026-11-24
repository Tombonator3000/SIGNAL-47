# Videre arbeid med realisme i SIGNAL / 47

**Status** · Referanse. Foreslåtte undersøkelser og prøveopplegg.

**Gjelder** · Miljø, romlyd, animasjon og sammenhengende spilltilstander i Unreal-utgaven.

**Sist kontrollert** · 19. november 2026.

Bruk én sammenhengende spillerute som første prøve på hva som hever kvaliteten. **SARO-tunet → serviceinngangen → garasjen → ut igjen** gir terreng, materialskifter, nattlys, romlyd og dørinteraksjon i samme opptak. Start med romlyd og materialkontakt. Bruk funnene når vi arbeider videre med flere steder. [Byggemalen](BYGGEMAL.md) · [Aktiv arbeidsliste](../../../Active/TODO.md)

## Hva vi bør undersøke

| Tema | Hva vi ser eller hører etter | Første prøve |
| --- | --- | --- |
| **Historiske referanser og hverdagsbruk** | Daterte New Mexico-foto viser hvordan folk plasserte skilt, lamper, kabler, verktøy og reparasjoner på steder i bruk. Sammenlign med periodens faktiske bygninger. | Lag et lite referanseark for Sierra Motor Court med gatebilde, inngangsparti og detaljer å overføre. Før sted og år når de er kjent. [New Mexico Digital Collections](https://digitalnm.unm.edu/) |
| **Romlyd og materialkontakt** | Hør hvordan fottrinn, lampesum og utelyd skifter med underlag, avstand og åpen eller lukket dør. Sammenlign det spilleren kan høre med hvordan lyd brukes ved sniking. | Gå fra grus over terskel til betong. Lytt også uten bildet og se om romskiftet og retningen til en lydkilde er forståelige. [Unreal Audio Volumes](https://dev.epicgames.com/documentation/en-us/unreal-engine/audio-volumes-in-unreal-engine) · [Lyddemping og okklusjon](https://dev.epicgames.com/documentation/en-us/unreal-engine/sound-attenuation-in-unreal-engine) |
| **Lyslekkasje, glass og refleksjoner** | Finn ut om en uventet lys flate skyldes mesh, lyskilde, material eller Lumen. Se fra relevante sider før du endrer farge eller eksponering. | Se én SARO-dør og ett motellvindu i Lumen Scene og Surface Cache. Gå rundt og snu deg fra begge sider. [Epics Lumen-guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-technical-details-in-unreal-engine) |
| **Animasjon der kropp møter verden** | Se på fotkontakt, vektforskyvning, timing og håndtreff i en hyppig handling. Kontroller at lyd og kontakt skjer samtidig. | Film fra spillerhøyde og fra siden når servitrisen setter ned en kopp eller en figur går over en terskel. [Motion Warping i Unreal](https://dev.epicgames.com/documentation/en-us/unreal-engine/motion-warping-in-unreal-engine) |
| **Sammenheng når verden skifter tilstand** | Sjekk om strøm, lys, lyd, dører og rekvisitter reagerer som deler av samme hendelse. Kontroller at neste handling og veien ut fortsatt er forståelige. | Gå samme rute med strøm på og av i en spilltilstand som støtter det. Lytt etter om armatur og annet strømdrevet utstyr følger tilstanden. |

## Vind og AI i arbeidsflyten

[Vindoppskriften](../Vind/OPPSKRIFT.md) tar utgangspunkt i Zachs Blender-video, spillerens opplevelse og vindlogikken vi allerede har. [AI i spillutviklingen](AI_I_SPILLUTVIKLING.md) samler lærdom fra våre egne kandidater, eksterne produksjonserfaringer og et avgrenset forslag til sammenligning.

## Første prøve i East Wing

1. Ta et kort nullpunkt fra spillerkameraet. Gå fra tunet inn i garasjen og ut igjen. Noter spilltilstand, klokke, vær og valgt profil. Behold samme utgangspunkt gjennom sammenligningen.
2. Gjenta overgangen fra grus til terskel og betong. Prøv dør åpen og lukket. Lytt etter bakgrunnslyd ute, romklang inne og endring i lyd gjennom åpningen. Gjør én gjennomlytting uten bilde for å sjekke om underlag, retning og romovergang kan høres.
3. Velg én konkret observasjon og rett årsaken i eksisterende system. Ta opp samme strekning igjen. Prøv relevante strømtilstander hvis endringen berører et strømdrevet apparat eller en lampe. Kontroller eventuell snikelyd på den faktiske ruten hvis endringen berører det.
4. Før det som ble bedre i spillopptaket, hva som fortsatt skurrer og hvilket grep som eventuelt kan gjenbrukes. Bruk stillbilder til å undersøke overflaten eller geometrien og klippet til å vurdere opplevelsen i bevegelse. [Overflateoppskriften](../BuildingSurfaces/OPPSKRIFT.md) · [Lys- og tåkeoppskriften](../CinematicFog/OPPSKRIFT.md)

Prosjektbibliotekets Unreal-lydkort ble lest som orientering om romlig lyddemping, miks og lydvariasjon. Kortet er skrevet for UE 5.9. Prøven tar utgangspunkt i spillets eksisterende lyd og Epics dokumentasjon for UE 5.8. [Prosjektbibliotekets lydreferanse](https://github.com/kevinpbuckley/unreal-engine-skills/blob/bbddc3c3b0ac7156d98d187f24495a68fb8f17f3/skills/core/ue-audio-and-metasounds/SKILL.md)
