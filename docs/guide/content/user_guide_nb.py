"""Multidestination Studio - Brukerveiledning, norsk (bokmål)."""
from guide_kit import *  # noqa: F401,F403

TITLE = "Brukerveiledning"


def content():
    s = []
    # 1 -------------------------------------------------------------
    s += [P("1. Hva er Multidestination Studio?", h1)]
    s += [P("På en konferanse, en konsert eller et gudstjenestemøte sender videoteamet sjelden det samme bildet "
            "overalt. LED-veggen bak scenen, projektorene på sideskjermene, talermonitoren og strømmen trenger "
            "hvert sitt innhold, i ulike oppløsninger, byttet i samme øyeblikk.")]
    s += [P("<b>Multidestination Studio</b> er en gratis plugin for OBS Studio som gjør nettopp dette. Den legger "
            "til uavhengige <b>destinasjoner</b> i OBS, hver med sitt eget lerret, sin oppløsning, sin "
            "forhåndsvisning og sitt program, og styrer dem alle fra ett studiovindu med én <b>Overgang</b>. Du "
            "beholder alt du kan fra OBS: kilder, filtre, overganger, lyd, strømming og opptak.")]
    s += [P("Hva du får", h2)]
    s += bullets([
        "<b>Flere utganger, én operatør.</b> Hver destinasjon har sitt eget bilde, men én sceneliste og én "
        "Overgang styrer alle.",
        "<b>Eget oppsett per skjerm.</b> Samme scene kan vise et kamera i fullskjerm på strømmen, en bred grafikk "
        "på LED-veggen og ingenting på projektorene.",
        "<b>Projektorblending innebygd.</b> Fordel én destinasjon over flere projektorer med myk kantblending, "
        "gamma, svartnivå og keystone-korrigering.",
        "<b>En trygg direkteutgang.</b> Det du forbereder i forhåndsvisningen, når aldri sendingen, med mindre du "
        "velger å redigere programmet direkte.",
        "<b>Cues</b> (valgfritt): spill flere scener etter hverandre, med ventetider, overgang per scene og "
        "Auto-follow når en video er ferdig.",
        "<b>Companion og Stream Deck</b>: en ferdig Companion-modul med knapper for scener, overganger, "
        "innstillinger, cues og en gruppevelger for kilder.",
    ])
    s += [P("Krav", h2)]
    s += table([
        ["Element", "Krav"],
        ["OBS Studio", "Versjon 31.1 eller nyere"],
        ["Systemer", "Windows 10/11 (64-bit), macOS (Apple Silicon og Intel), Ubuntu 24.04 (x86_64)"],
        ["Maskinvare", "Ett grafikkort som klarer å rendre alle destinasjonene i OBS-bildefrekvensen. Hver ekstra "
                       "utgangsskjerm må være koblet til datamaskinen."],
        ["Companion (valgfritt)", "En nyere Bitfocus Companion, for å styre studioet fra en Stream Deck "
                                  "(kapittel 12)."],
        ["Språk", "Engelsk, fransk, norsk (bokmål)"],
    ], [38, 127])

    # 2 -------------------------------------------------------------
    s += [PageBreak(), P("2. Grunnbegreper", h1)]
    s += [ConceptDiagram(), Spacer(1, 6)]
    s += table([
        ["Begrep", "Betydning"],
        ["Destinasjon", "En uavhengig videoutgang med eget lerret og egen oppløsning: en skjerm, en LED-vegg, en "
                        "gruppe blendede projektorer. <b>Standarddestinasjonen</b> er hovedlerretet i OBS, det OBS "
                        "strømmer og tar opp."],
        ["Scene", "Scenene er delte. En scene lister destinasjonene den <b>dekker</b>; hver dekket destinasjon har "
                  "sin egen versjon av scenen, med egne kilder og eget oppsett."],
        ["Mappe", "Scener kan ordnes i mapper. En mappe ordner bare listen: den går aldri på lufta."],
        ["Forhåndsvisning / Program", "Som i studiomodus i OBS: forhåndsvisningen viser det som kommer, programmet "
                                      "det som er på lufta. Hver destinasjon har begge."],
        ["Overgang", "Sender scenen i forhåndsvisningen til programmet på alle destinasjonene den dekker, i samme "
                     "øyeblikk, med OBS-overgangen. <b>Hurtigoverganger</b> og <b>T-baren</b> gjør det samme med "
                     "en annen overgang eller for hånd."],
        ["Lås", "En låst destinasjon ignorerer overganger og beholder sitt program."],
        ["Endre PGM", "Programmet viser en kopi av scenen som ble sendt på lufta. Endre PGM lar deg redigere "
                      "dette direktebildet; endringene lagres også i scenen."],
        ["Utgangsblending", "En destinasjon fordelt over flere utganger (vanligvis projektorer) der overlappene "
                            "blendes mykt til ett sømløst bilde."],
        ["Cue", "En liste med scener som går på lufta etter hverandre, hver med egne ventetider og egen overgang."],
    ], [35, 130])
    s += callout("En destinasjon som en scene ikke dekker, berøres ikke når scenen går på lufta: den viser bare "
                 "fortsatt sitt program. Slik kan du bytte én skjerm uten å røre de andre.", "Greit å vite")

    # 3 -------------------------------------------------------------
    s += [PageBreak(), P("3. Installasjon og første oppstart", h1)]
    s += [P("Lukk OBS, og installer pakken for systemet ditt, lastet ned fra Releases-siden til prosjektet på "
            "GitHub.")]
    s += table([
        ["System", "Pakke", "Merknader"],
        ["Windows", "multidestination-studio-1.4.1-windows-x64-installer.exe",
         "Installasjonsprogrammet er ikke signert: Windows SmartScreen eller Defender kan be deg bekrefte."],
        ["macOS", "Universell .pkg-pakke", "Ikke signert: åpne Systeminnstillinger → Personvern og sikkerhet → "
                                           "Åpne likevel."],
        ["Ubuntu", "multidestination-studio-1.4.1-x86_64-linux-gnu.deb", "sudo apt install ./ etterfulgt av "
                                                                         "filnavnet."],
        ["Companion", "obs-studio-4.0.0-multidestination.3.tgz", "Valgfritt: Companion-modulen (kapittel 12)."],
    ], [22, 70, 73])
    s += [P("Start OBS. En <b>Multidestination Studio</b>-knapp vises i <b>Kontroller</b>-dokken i OBS, ved siden "
            "av <b>Studiomodus</b>. Samme kommando finnes i <b>Verktøy</b>-menyen, og du kan gi den en hurtigtast "
            "i Innstillinger → Hurtigtaster i OBS.")]
    s += shot("Multidestination Studio-knappen i Kontroller-dokken i OBS.", 55, "shot01.png")
    s += [P("Multidestination Studio åpnes i fullskjerm på Windows og Linux, og i et stort vindu på macOS. Når det "
            "åpnes, slås studiomodus i OBS på (og av igjen når du går ut, hvis den var av), slik at også "
            "standarddestinasjonen får en ekte forhåndsvisning og et ekte program.")]
    s += [P("Studioet er et eget vindu, som en OBS-projektor: det har sin egen oppføring på oppgavelinjen (Dock og "
            "Mission Control på macOS). Etter at det er minimert, klikker du på oppføringen for å komme tilbake. "
            "For å gå ut av studioet: <b>Fil → Avslutt Multidestination Studio</b>, <b>Avslutt</b>-knappen øverst "
            "til høyre (fullskjerm), avslutt-knappen i Kontrollere-dokken, eller <b>Esc</b>.")]
    s += [P("OBS-vinduer som åpnes fra studioet (kildeegenskaper, filtre, overgangsegenskaper), åpnes over det. Når "
            "OBS-vinduet gjenopprettes etter å ha vært minimert, kommer studioet foran igjen; for å jobbe i "
            "OBS-vinduet klikker du på det eller velger det med Alt+Tab (Cmd+Tab på macOS).")]
    s += callout("For å åpne studioet automatisk hver gang OBS starter, slå på <b>Innstillinger → "
                 "Oppstartsinnstillinger … → Start Multidestination Studio når OBS starter</b>.")

    # 4 -------------------------------------------------------------
    s += [PageBreak(), P("4. En omvisning i studioet", h1)]
    s += shot("Multidestination Studio-vinduet med tre destinasjoner.", 95, "studio-window.png")
    s += [P("Menyer", h2)]
    s += table([
        ["Meny", "Innhold"],
        ["Fil", "Avslutt Multidestination Studio."],
        ["Redigér", "Angre, kopier og lim inn, grupper, fjern, transformer, rekkefølge, egenskaper og filtre for "
                    "valgt kilde (kapittel 7)."],
        ["Destinasjoner", "En undermeny per destinasjon, Administrer destinasjoner, Utgangsblending, Ny "
                          "destinasjon, eksport og import av destinasjonsoppsett (kapittel 5 og 10), MDS "
                          "Simulator (kapittel 14)."],
        ["Dokker", "Vis eller skjul hver dokk, Tilbakestill dokker, Fullskjerm (F11)."],
        ["Show", "Nytt show, Lagre show, Lagre show som, Gi showet nytt navn, Åpne show, Slett show, "
                 "Eksporter show, Importer show, Importer showmappe, Importer til dette showet, Åpne showmappen "
                 "(kapittel 15)."],
        ["Innstillinger", "Etter en overgang, Viste destinasjoner, Cues, Oppstartsinnstillinger, Standard "
                          "destinasjonsoppsett, Språk (kapittel 13)."],
    ], [42, 123])
    s += [P("Ved siden av menyene minner et infotegn om at <b>F11</b> slår fullskjerm av og på. I fullskjerm viser "
            "musen i øvre høyre hjørne <b>Minimer</b>, <b>Avslutt fullskjerm</b> og <b>Avslutt</b>; de forsvinner "
            "når musen flyttes bort.")]
    s += shot("Vinduskontroller øverst til høyre i fullskjerm, og F11-infoen ved menyene.", 40, "shot03.png")
    s += [P("Forhåndsvisning og program", h2)]
    s += [P("Kolonnen <b>Forhåndsvisning</b> (til venstre) og kolonnen <b>Program</b> (til høyre) viser én flis per "
            "destinasjon, stablet og skalert til vinduet. Hver flis har en topptekst med navn og oppløsning for "
            "destinasjonen (i programmet også scenen på lufta) og to knapper:")]
    s += bullets([
        "<b>Forstørr</b> viser bare denne destinasjonen, mye større, for nøyaktig plassering. <b>Vis alle</b> "
        "henter de andre destinasjonene tilbake.",
        "<b>Lås</b> (bare i forhåndsvisningen) holder denne destinasjonen utenfor overganger.",
    ])
    s += [P("Når plassen er liten, krymper knappene til ikonene sine, og navnet skaleres ned så det alltid vises "
            "helt. Mellom kolonnene finner du <b>Endre PGM</b>, så <b>Overgang</b> med <b>⋮</b>-menyen, "
            "<b>Hurtigoverganger</b> og <b>T-baren</b> (kapittel 8).")]
    s += shot("En flistopptekst: destinasjonsnavn, Forstørr og Lås (ulåst og låst).", 35, "shot04.png")
    s += [P("Dokker", h2)]
    s += [P("Som standard står dokkene side om side nederst i vinduet: <b>Scener</b>, <b>Kilder</b>, <b>Cues</b> "
            "(når cues er slått på), <b>Mediekontroller</b>, <b>Lydmikser</b>, <b>Sceneoverganger</b> og "
            "<b>Kontrollere</b>. De kan flyttes, endre størrelse, løsnes eller lukkes som OBS-dokker; oppsettet "
            "lagres med scenesamlingen. <b>Dokker → Tilbakestill dokker</b> gir standardoppsettet tilbake. "
            "Dokkene Scener, Kilder og Cues ser ut og virker som i OBS, med de samme ikonene.")]
    s += table([
        ["Dokk", "Rolle"],
        ["Scener", "Den delte scenelisten, med mapper: legg til, fjern, innstillinger, filtre, ny mappe, endre "
                   "rekkefølge."],
        ["Kilder", "Kildene i den aktive flisen (destinasjonen du klikket sist), med grupper: legg til, fjern, "
                   "egenskaper, ny mappe, endre rekkefølge; øye og lås på hver kilde."],
        ["Cues", "Valgfritt: cues og scenene deres, med status i sanntid (kapittel 9)."],
        ["Mediekontroller", "Spill av / pause, start på nytt og stopp valgt mediekilde."],
        ["Lydmikser", "Nivåmålere, fadere, demping og avlytting for de aktive lydkildene."],
        ["Sceneoverganger", "Velg OBS-overgangen, varigheten og egenskapene, eller fjern den."],
        ["Kontrollere", "Start eller stopp strømming og opptak, gå ut av studioet."],
    ], [35, 130])

    # 5 -------------------------------------------------------------
    s += [PageBreak(), P("5. Destinasjoner", h1)]
    s += [P("Opprette en destinasjon", h2)]
    s += steps([
        "Velg <b>Destinasjoner → Ny destinasjon …</b>.",
        "Skriv inn et <b>navn</b> og en <b>oppløsning</b>. Velger du en <b>utgangsskjerm</b>, fylles skjermens "
        "oppløsning inn automatisk.",
        "Kryss av for <b>Legg til i eksisterende scener</b> hvis den nye destinasjonen skal vises i alle scenene "
        "du allerede har. La stå umerket for å legge den til scene for scene.",
        "Klikk <b>Opprett</b>. Destinasjonen vises i forhåndsvisning og program for hver scene som dekker den.",
    ])
    s += [P("Når <b>Alle destinasjoner, hele tiden</b> er slått på (kapittel 13), minner en merknad under "
            "avkrysningsboksen om at den nye destinasjonen vises under alle scener; der den ikke er lagt til, "
            "viser den <b>Ikke i denne scenen</b>, og ingenting er plassert på den.")]
    s += shot("Dialogen Ny destinasjon, med merknaden som vises når Alle destinasjoner, hele tiden er på.", 60,
              "shot05.png")
    s += [P("Destinasjoner-menyen", h2)]
    s += [P("Hver destinasjon har sin egen undermeny:")]
    s += table([
        ["Kommando", "Hva den gjør"],
        ["Innstillinger …", "Gi nytt navn, endre oppløsningen eller utgangsskjermen."],
        ["Utgangsblending", "Fordel denne destinasjonen over flere projektorer (kapittel 10)."],
        ["Åpne i fullskjerm", "Viser programmet til destinasjonen i fullskjerm på utgangsskjermen. For en "
                              "blendet destinasjon: ett fullskjermvindu per projektor."],
        ["Åpne i vindu", "Viser programmet i et vanlig vindu, for kontroll eller opptak."],
        ["Lukk projektor", "Lukker fullskjerm- eller vindusutgangen."],
        ["Slett", "Sletter destinasjonen og oppsettene dens i alle scener, etter bekreftelse."],
    ], [42, 123])
    s += [P("En fullskjermutgang blir liggende øverst på skjermen sin, uansett hva du gjør i OBS eller i studioet, "
            "og tar ikke fokus. Kobles skjermen fra, skjules utgangen og kommer tilbake av seg selv når skjermen "
            "kommer tilbake. Klikk på en utgang for å gi den fokus: <b>Esc</b> lukker den da, og et dobbeltklikk "
            "bytter mellom fullskjerm og vindu. Musepekeren skjules på utgangsskjermer. På macOS dekker en utgang "
            "hele skjermen, menylinje og Dock inkludert, og blir stående på alle Spaces: en annen app i fullskjerm "
            "eller et bytte mellom OBS-vinduer flytter eller skjuler den ikke. Sett «Skjermer har separate "
            "Spaces» som du vil.")]
    s += shot("Destinasjoner-menyen med undermenyen til en destinasjon åpen.", 60, "shot06.png")
    s += [P("Administrere alle destinasjoner", h2)]
    s += [P("<b>Destinasjoner → Administrer destinasjoner …</b> viser alle destinasjonene i ett vindu. Velg en "
            "destinasjon til venstre for å endre navn, oppløsning, utgangsskjerm og lås, og for å krysse av eller "
            "fjerne krysset for scenene den vises i; vinduet viser hvor mange scener som dekker den. Klikk "
            "<b>Bruk</b> for å lagre endringene; å fjerne krysset for en scene krever bekreftelse, fordi oppsettet "
            "til den scenen på denne destinasjonen slettes. Samme vindu gir direkte tilgang til utgangsblending, "
            "fullskjermprojeksjon, Slett (Deaktiver eller Aktiver for standarddestinasjonen) og Ny destinasjon.")]
    s += shot("Vinduet Administrer destinasjoner.", 80, "shot07.png")
    s += [P("Standarddestinasjonen", h2)]
    s += [P("Standarddestinasjonen er hovedlerretet i OBS: oppløsningen settes i Innstillinger → Video i OBS, og "
            "det er den OBS strømmer og tar opp. Trenger du den ikke, velger du <b>Deaktiver og skjul</b> i "
            "undermenyen: den forsvinner fra studioet, scenene beholdes til senere, og strømming og opptak er "
            "slått av til du aktiverer den igjen.")]
    s += [P("Destinasjonsoppsett", h2)]
    s += [P("Et <b>destinasjonsoppsett</b> tar vare på destinasjonene i et show, slik at du kan bruke dem igjen i "
            "et annet show: navn, oppløsning, utgangsskjerm, lås og alle innstillinger for utgangsblending, og om "
            "standarddestinasjonen i OBS er aktiv. <b>Destinasjoner → Eksporter destinasjonsoppsett…</b> lagrer "
            "dem i en <b>.mdsdest</b>-fil (som standard i Documents/Multidestination Studio/Destination configs); "
            "<b>Importer destinasjonsoppsett…</b> legger dem til i showet eller erstatter destinasjonene. Hvert "
            "<b>Nytt show</b> spør om du vil starte fra bunnen eller fra et destinasjonsoppsett, med mindre "
            "denne datamaskinen har et <b>standard destinasjonsoppsett</b> (kapittel 13): da starter det nye "
            "showet med det, uten spørsmål.")]

    # 6 -------------------------------------------------------------
    s += [PageBreak(), P("6. Scener", h1)]
    s += [P("Scenene deles av alle destinasjonene. En scene bestemmer <b>hvilke destinasjoner den dekker</b>; hver "
            "dekket destinasjon har sin egen versjon av scenen med egne kilder.")]
    s += [P("Opprette en scene", h2)]
    s += [P("Klikk <b>+</b> i Scener-dokken. Gi scenen et navn og kryss av for destinasjonene under <b>Vis denne "
            "scenen på</b> (alle er krysset av som standard). Scener som opprettes direkte i OBS, fra en Stream "
            "Deck eller via obs-websocket, åpner samme dialog.")]
    s += shot("Scenedialogen med listen over destinasjoner.", 60, "shot08.png")
    s += [P("Endre hvilke destinasjoner en scene dekker", h2)]
    s += [P("Dobbeltklikk på en scene, bruk tannhjulknappen, eller høyreklikk → <b>Navn og destinasjoner …</b> for "
            "å åpne samme dialog. Fjerner du krysset for en destinasjon, slettes oppsettet til scenen på den "
            "destinasjonen, så du blir bedt om å bekrefte.")]
    s += [P("Velge og ordne", h2)]
    s += bullets([
        "<b>Velg</b>: klikk på en scene. Ctrl + klikk (Cmd + klikk på macOS) legger til eller fjerner en scene "
        "fra utvalget; Shift + klikk velger alt mellom to scener; å dra fra et tomt område i listen velger flere "
        "scener.",
        "<b>Flytt</b>: trykk på en scene og dra den, bruk knappene ↑ og ↓, eller høyreklikk for Flytt opp, Flytt "
        "ned, Legg på toppen og Legg nederst. Rekkefølgen deles med scenelisten i OBS.",
        "<b>Gi nytt navn</b>: F2 (Enter på macOS), eller høyreklikk → Gi nytt navn.",
        "<b>Filtre</b>: filterknappen åpner OBS-filtrene til valgt scene.",
        "<b>Fjern</b>: trykk <b>Delete</b> eller bruk søppelbøtteknappen; bekreftelse vises alltid.",
        "<b>Dupliser</b>: høyreklikk → <b>Dupliser…</b>, gi et navn og velg destinasjonene. Kopien har de samme "
        "kildene, plassert likt, i hver avkrysset destinasjon som viser originalen.",
    ])
    s += [P("Mapper", h2)]
    s += [P("Mapper holder lange scenelister ryddige. Mappeknappen (eller høyreklikk → <b>Ny mappe</b> / "
            "<b>Grupper i en mappe</b>) oppretter en mappe; de valgte scenene, og scenene i valgte mapper, legges "
            "i den. Dra scener inn i og ut av mapper; pilen foran en mappe åpner eller lukker den. <b>Fjern "
            "mappe</b> beholder scenene. Mapper ordner bare listen: når en mappe er valgt, er <b>Overgang</b> og "
            "hurtigovergangene slått av, og en kort merknad forklarer hvorfor.")]
    s += shot("Scener-dokken med en åpen mappe.", 55, "scenes-dock.png")
    s += shot("Høyreklikk på en scene: Dupliser… spør om navnet på kopien og destinasjonene.", 55,
              "duplicate-scene.png")
    s += [P("Når en scene ikke dekker en destinasjon", h2)]
    s += [P("Som standard er alle destinasjoner synlige. Når den valgte scenen ikke dekker en destinasjon, er "
            "forhåndsvisningsflisen skravert, har rød ramme og er merket <b>Ikke i denne scenen</b>; programmet "
            "viser fortsatt det som er på lufta. Du kan i stedet vise bare destinasjonene til den valgte scenen "
            "(kapittel 13).")]
    s += shot("En destinasjon som den valgte scenen ikke dekker.", 55, "shot09.png")

    # 7 -------------------------------------------------------------
    s += [PageBreak(), P("7. Kilder og redigering", h1)]
    s += [P("Klikk på en forhåndsvisningsflis for å gjøre den til <b>aktiv flis</b>: Kilder-dokken viser da kildene "
            "til denne destinasjonen for valgt scene, og en diskret grønn ramme markerer flisen. Hver kilde viser "
            "ikonet for sin type, som i OBS.")]
    s += [P("Legge til kilder", h2)]
    s += bullets([
        "<b>+</b> i Kilder-dokken viser alle kildetypene i OBS, pluss eksisterende kilder og andre scener.",
        "Dra bilde- eller videofiler fra datamaskinen til en destinasjonsflis. De legges til i originalstørrelse, "
        "sentrert; en ny video viser første bilde uten å spille.",
    ])
    s += [P("Rammer", h2)]
    s += [P("En <b>ramme</b> er et tomt område på en destinasjon der du slipper filer. <b>+</b> i Kilder-dokken → "
            "<b>Ramme…</b> spør om navn, bredde og høyde (destinasjonens størrelse som standard) og legger den "
            "til, sentrert, i den aktive destinasjonen.")]
    s += bullets([
        "Rammen er en OBS-gruppe med en usynlig, låst rammekilde. I studioet vises den med stiplet blå kant, "
        "også når den er tom; ingenting av den vises på utgangene.",
        "Slipp bilde- eller videofiler fra datamaskinen på rammen: hver fil legges i rammens gruppe, tilpasset "
        "rammen med proporsjonene beholdt og sentrert. Flere filer stables, den siste øverst.",
        "Klikk inne i rammen for å velge gruppen, og flytt eller endre størrelse som på en hvilken som helst "
        "gruppe: innholdet følger med. Rammestørrelsen kan også endres i egenskapene til rammekilden.",
        "Med Companion blar gruppevelgeren for en ramme gjennom filene i den; selve rammekilden er ikke et av "
        "valgene.",
    ])
    s += shot("Dialogen Ny ramme.", 45, "frame-dialog.png")
    s += shot("En tom ramme i en forhåndsvisningsflis: den stiplede kanten vises bare i studioet.", 60,
              "frame-preview.png")
    s += [P("Kildebiblioteker", h2)]
    s += [P("Et <b>kildebibliotek</b> samler filene du bytter mellom på én destinasjon, for eksempel "
            "bakgrunnene, på ett sted for alle scenene. Åpne det fra undermenyen til destinasjonen: "
            "<b>Destinasjoner → (destinasjon) → Kildebiblioteker …</b>.")]
    s += bullets([
        "<b>Nytt bibliotek …</b> oppretter det (for eksempel Bakgrunner) og legger det, som én delt gruppe, "
        "nederst i hver scene for destinasjonen. Under <b>Brukt i scenene</b> krysser du av eller fjerner "
        "krysset for scenene. Biblioteket har samme plass og størrelse i alle: flytter du det eller endrer "
        "størrelsen i én scene, følger de andre etter.",
        "<b>Legg til filer …</b> legger til bilder eller videoer: hver fil blir en kilde med filens navn, i "
        "originalstørrelse og sentrert som en sluppet fil, og vises med en gang i hver scene som bruker biblioteket. Filene kopieres til "
        "showmappen. En ny bakgrunn legges til på ett sted. <b>Legg til eksisterende kilde …</b> legger kilder "
        "som allerede finnes i showet, inn i biblioteket uten å kopiere dem.",
        "Én fil vises om gangen. <b>Vis i forhåndsvisning</b> (eller et dobbeltklikk) viser den; som for alle "
        "grupper skjer endringen i forhåndsvisningen og går på lufta ved neste overgang.",
        "Dra filene i ønsket rekkefølge: det er rekkefølgen for «neste» (Companion-knappen <b>Group</b>), "
        "uansett rekkefølge i en scene. Med Companion har hver fil også sin egen knapp (<b>Group: show …</b>), "
        "funnet etter navnet.",
    ])
    s += [P("Synlighet, lås og mapper", h2)]
    s += bullets([
        "<b>Øyet</b> viser eller skjuler en kilde; <b>låsen</b> hindrer at den flyttes eller endrer størrelse med "
        "musen.",
        "<b>Mappeknappen</b> lager en mappe (en OBS-gruppe) med de valgte kildene, klar til å få nytt navn. "
        "<b>Redigér → Grupper valgte kilder</b> (Ctrl+G) og <b>Opphev gruppering</b> (Ctrl+Shift+G) gjør det "
        "samme fra menyen.",
        "Dra kilder inn i og ut av grupper, eller høyreklikk en kilde → <b>Flytt til gruppe</b> / <b>Fjern fra "
        "gruppe</b>: kilden beholder plassen sin på skjermen. Velger du en kilde inne i en gruppe, redigeres "
        "bare den kilden, også med håndtakene i forhåndsvisningen.",
        "Høyreklikk en kilde → <b>Beskjær…</b>: hele kilden vises med de beskårne områdene mørklagt. Dra kantene "
        "eller hjørnene på rammen, dra inne i den for å flytte den, eller skriv verdiene i piksler. Endringene "
        "gjelder med en gang; Ctrl+Z (Cmd+Z) angrer i dialogen, <b>Ingen beskjæring</b> fjerner beskjæringen, "
        "<b>Avbryt</b> gir den forrige tilbake.",
    ])
    s += shot("Kilder-dokken med en gruppe, øyet og låsen.", 50, "sources-dock.png")
    s += shot("Høyreklikk på en kilde i en gruppe: Flytt til gruppe / Fjern fra gruppe, Beskjær… og "
              "snarveiene for innliming.", 70, "source-menu.png")
    s += shot("Beskjær-dialogen: hele kilden med de beskårne områdene mørklagt og rammens håndtak.", 75,
              "crop-dialog.png")
    s += [P("Redigere med musen", h2)]
    s += table([
        ["Handling", "Slik gjør du"],
        ["Flytt", "Dra kilden. Den festes til midten av lerretet; hold Ctrl for å slå av festingen."],
        ["Endre størrelse", "Dra et hjørne- eller kanthåndtak; proporsjonene beholdes. Hold Shift for fri "
                            "størrelse."],
        ["Beskjær", "Hold Alt og dra et håndtak, eller høyreklikk → Beskjær… (hele kilden med håndtak, og "
                    "verdiene i piksler; Ctrl+Z angrer i dialogen)."],
        ["Finjuster", "Piltastene flytter valgt kilde én piksel (10 med Shift)."],
        ["Flere kilder", "Velg dem i Kilder-dokken (Ctrl + klikk eller Shift + klikk), og dra én av dem i flisen "
                         "for å flytte dem sammen, eller dra et håndtak på den felles rammen for å endre "
                         "størrelsen på alle."],
        ["Velg", "Klikk på en kilde i flisen: den øverste kilden under pekeren velges alene, også inne i en "
                 "gruppe; klikker du i en gruppe men ved siden av kildene, velges gruppen. Ctrl + klikk (Cmd + "
                 "klikk på macOS) velger hele gruppen. I Kilder-dokken velger Ctrl + klikk og Shift + klikk flere "
                 "kilder; et høyreklikk i flisen på én av dem beholder utvalget, så Tilpass, Strekk og Sentrer "
                 "gjelder alle."],
        ["Endre rekkefølge", "Dra kilder i Kilder-dokken, eller bruk ↑ / ↓ og kommandoene i Redigér → "
                             "Rekkefølge."],
        ["Gi nytt navn", "F2 (Enter på macOS), eller høyreklikk → Gi nytt navn."],
    ], [30, 135])
    s += [P("Valgte kilder har en grønn kant med håndtak; en kilde som går utenfor lerretet, har oransje kant. "
            "Klikker du et annet sted i vinduet, fjernes kantene. En video som ikke spiller, beholder en ramme i "
            "sin virkelige størrelse og kan redigeres som andre kilder.")]
    s += shot("Redigering av en kilde i forhåndsvisningen: håndtak og midtlinjer.", 75, "shot10.png")
    s += shot("Flere kilder valgt: en kant på hver og håndtak på den felles rammen.", 70, "multi-selection.png")
    s += [P("Redigér-menyen og hurtigtaster", h2)]
    s += table([
        ["Kommando", "Hurtigtast"],
        ["Angre", "Ctrl+Z"],
        ["Kopier / Lim inn (referanse)", "Ctrl+C / Ctrl+V"],
        ["Lim inn (dupliser): en uavhengig kopi, med filtrene", "Ctrl+Alt+V (Cmd+Option+V på macOS). "
         "Høyreklikkmenyen viser begge snarveiene for innliming."],
        ["Grupper valgte kilder / Opphev gruppering", "Ctrl+G / Ctrl+Shift+G"],
        ["Fjern (med bekreftelse)", "Delete eller Backspace"],
        ["Kopier / Lim inn transformering", "Ctrl+Shift+C / Ctrl+Shift+V"],
        ["Tilbakestill transformering", "Ctrl+R"],
        ["Tilpass skjerm (beholder proporsjonene) / Strekk til skjerm / Sentrer på skjerm: på hver valgt kilde",
         "Ctrl+F / Ctrl+S / Ctrl+D"],
        ["Flytt opp / ned / øverst / nederst", "Ctrl+↑ / Ctrl+↓ / Ctrl+Home / Ctrl+End"],
        ["Egenskaper, Filtre", "Redigér-menyen, dobbeltklikk eller høyreklikk"],
    ], [95, 70])
    s += [P("På macOS bruker du Cmd i stedet for Ctrl. Redigeringstastene virker når forhåndsvisningen eller "
            "Kilder-dokken har fokus, så de forstyrrer aldri skriving i andre felt.", small)]

    # 8 -------------------------------------------------------------
    s += [PageBreak(), P("8. På lufta", h1)]
    s += [P("Overgang", h2)]
    s += [P("Velg en scene: den vises i forhåndsvisningen på alle destinasjonene den dekker. Klikk <b>Overgang</b> "
            "for å sende den til programmet med overgangen og varigheten som er valgt i Sceneoverganger-dokken. "
            "Alle destinasjonene bytter i samme øyeblikk.")]
    s += bullets([
        "En <b>låst</b> destinasjon beholder programmet sitt.",
        "En destinasjon som scenen ikke dekker, beholder programmet sitt.",
        "Etter overgangen går forrige program tilbake til forhåndsvisningen, som i studiomodus i OBS. "
        "<b>⋮</b>-menyen ved Overgang slår dette av og på, og bytter mellom alle destinasjoner og bare "
        "destinasjonene til valgt scene (de samme innstillingene som i kapittel 13).",
        "Hurtigtaster for <b>Overgang</b>, <b>Kutt</b> og åpning av studioet settes i Innstillinger → "
        "Hurtigtaster i OBS (de begynner med «Multidestination Studio»).",
    ])
    s += [P("Å bytte scene i det vanlige OBS-vinduet endrer bare standarddestinasjonen; de andre destinasjonene "
            "styres fra Multidestination Studio (eller fra Companion, kapittel 12).")]
    s += [P("Hurtigoverganger", h2)]
    s += [P("Hurtigoverganger sender forhåndsvisningen til programmet med en bestemt overgang og varighet, uten å "
            "endre overgangen i Sceneoverganger-dokken. Listen er tom til å begynne med.")]
    s += bullets([
        "<b>Legg til</b>: klikk <b>+</b> ved <b>Hurtigoverganger</b>, sett varigheten nederst i menyen, og velg en "
        "overgangstype (Kutt, Fade, Swipe, Slide, Stinger, Fade til farge, Luma Wipe og de andre typene som er "
        "installert i OBS). Kutt og Fade bruker de innebygde overgangene i OBS; de andre typene åpner navne- og "
        "egenskapsvinduene i OBS. Den nye hurtigovergangen legges under de andre.",
        "<b>Bruk</b>: klikk på hurtigovergangen.",
        "<b>Endre eller fjerne</b>: klikk på pilen for <b>Egenskaper</b>, varigheten eller <b>Fjern</b>.",
    ])
    s += shot("Overgang og ⋮-menyen, hurtigoverganger med +-menyen åpen, og T-baren.", 60, "quick-transitions.png")
    s += [P("T-bar", h2)]
    s += [P("T-baren under hurtigovergangene gjør en manuell overgang på alle destinasjoner. Dra håndtaket helt ut "
            "for å fullføre overgangen, eller tilbake til start for å avbryte; slippes den imellom, venter "
            "overgangen der. Som i OBS erstattes Kutt og Stinger av en fade for T-baren.")]
    s += [P("Redigere det som er på lufta: Endre PGM", h2)]
    s += [P("Det som er på lufta, er en kopi av scenen, så endringer i forhåndsvisningen når aldri direkteutgangen "
            "ved et uhell. Når du må rette noe direkte, klikker du <b>Endre PGM</b>: knappen blir rød, og "
            "programflisene kan redigeres med de samme verktøyene som forhåndsvisningen. Endringene gjelder med en "
            "gang og lagres også i scenen. Klikk knappen igjen for å beskytte programmet.")]
    s += shot("Endre PGM slått på: knappen er rød og programmet kan redigeres.", 70, "modify-pgm.png")
    s += [P("Grupper i forhåndsvisning og program", h2)]
    s += [P("Scenen på lufta har sin egen kopi av gruppene sine. Å vise en annen kilde i en gruppe (øyet i "
            "Kilder-dokken, eller gruppeknappene i Companion) endrer derfor bare forhåndsvisningen; valget ditt går "
            "på lufta med neste overgang. På standarddestinasjonen bygger dette på innstillingen <b>Dupliser "
            "scene</b> i studiomodus i OBS (på som standard); uten den viser OBS-programmet selve scenen, og en "
            "gruppeendring ses på lufta med en gang.")]

    # 9 -------------------------------------------------------------
    s += [PageBreak(), P("9. Cues", h1)]
    s += [P("En cue spiller flere scener etter hverandre, som en cue-liste i et showkontrollprogram: for eksempel "
            "en nedtellingsvideo, så åpningsgrafikken, så kameraet. Funksjonen er valgfri og av som standard: slå "
            "den på med <b>Innstillinger → Cues … → Aktiver cues</b>. Cues-dokken vises da mellom Kilder og "
            "Mediekontroller.")]
    s += shot("Innstillingsdialogen for cues.", 35, "cues-setting.png")
    s += [P("Opprette en cue", h2)]
    s += steps([
        "Velg eventuelt, i Scener-dokken, scenene cuen skal begynne med.",
        "Klikk <b>+</b> i Cues-dokken. Gi cuen et navn.",
        "For hver scene, ovenfra og ned, setter du kolonnene som er beskrevet nedenfor. <b>Legg til scene</b>, "
        "<b>Fjern scene</b>, <b>Flytt opp</b> og <b>Flytt ned</b> endrer listen.",
        "Klikk <b>Lagre</b>.",
    ])
    s += table([
        ["Kolonne", "Betydning"],
        ["Scene", "Scenen som går på lufta i dette steget."],
        ["Start", "<b>Automatisk</b>: scenen følger den forrige. <b>På GO (mellomrom)</b>: cuen venter på "
                  "operatøren før denne scenen (ventetiden etter og Auto-follow for forrige scene brukes da "
                  "ikke). Første scene starter med cuen."],
        ["Ventetid før", "Venting før scenen går på lufta."],
        ["Overgang", "<b>Standard</b> (overgangen i Sceneoverganger-dokken) eller en hvilken som helst "
                     "OBS-overgang. Første scene har ingen egen: den bruker overgangen som starter cuen."],
        ["Varighet", "Følger overgangen, som i OBS-dokken: med Standard, standardvarigheten (kan ikke endres); "
                     "med Kutt, grå; med andre overganger kan den endres (300 ms foreslått)."],
        ["Auto-follow", "Neste scene starter så snart videoen eller lyden i denne scenen er ferdig, i stedet for "
                        "etter ventetiden. Mediet søkes i alle destinasjoner."],
        ["Ventetid etter", "Venting etter at scenen starter, før neste scene. Den varer alltid minst like lenge "
                           "som overgangen."],
    ], [38, 127])
    s += shot("Cue-redigeringen.", 70, "cue-editor.png")
    s += [P("Kjøre en cue", h2)]
    s += bullets([
        "Klikk på en cue: cuen er i forhåndsvisningen (tittelen på forhåndsvisningen viser navnet, og første "
        "scene vises). Trykk <b>Overgang</b> eller en <b>hurtigovergang</b> for å kjøre den: første scene bruker "
        "den overgangen, deretter går scenene på lufta etter hverandre.",
        "Knappen <b>Kjør cue</b> kjører valgt cue direkte, med standardovergangen. <b>Stopp</b> stopper cuen med "
        "fade til svart på alle ulåste destinasjoner.",
        "Cuen som kjører, åpnes, og den aktuelle scenen er merket ▶, med status: nedtellingen av ventetiden før "
        "eller etter, eller medietiden (0:12 / 0:45) med Auto-follow.",
        "Mens en cue kjører, kan du jobbe videre: å endre forhåndsvisningen påvirker den ikke. Sender du selv en "
        "scene på lufta (Overgang, hurtigovergang, T-bar, OBS, Companion), stopper cuen.",
        "Når en cue er ferdig, blir siste scene stående på lufta, og forhåndsvisningen er uendret: neste steg er "
        "opp til operatøren (eller legg overgangen til en bakgrunn i selve cuen).",
        "Delete (Backspace på et Mac-tastatur) sletter valgt cue.",
    ])
    s += [P("GO med mellomromstasten", h2)]
    s += [P("Som i en cue-liste kan du forberede alt på forhånd og kjøre showet med én tast. I studioet gjør "
            "<b>mellomrom</b> (eller <b>GO</b>-knappen i Cues-dokken) det neste steget:")]
    s += bullets([
        "en cue som venter på GO, går videre til neste scene;",
        "ellers startes cuen i forhåndsvisningen, med standardovergangen, og neste cue i listen legges i "
        "forhåndsvisningen, klar for neste GO;",
        "er det ingen cue i forhåndsvisningen, legges den første cuen der.",
    ])
    s += [P("Gi cuene navn som du vil, for eksempel med nummeret på programposten. Mellomrom ignoreres mens du "
            "skriver i et tekstfelt. Companion kan sende samme GO med vendor-forespørselen <b>GoNextCue</b>.")]
    s += shot("Cues-dokken med en cue som kjører.", 50, "cues-dock.png")
    s += shot("En cue i forhåndsvisningen: tittelen viser cuens navn.", 45, "cue-preview.png")
    s += [P("Cues lagres med scenesamlingen. Dobbeltklikk på en cue for å redigere den; dra cuer for å endre "
            "rekkefølgen.")]

    # 10 ------------------------------------------------------------
    s += [PageBreak(), P("10. Utgangsblending", h1)]
    s += [P("Utgangsblending fordeler én destinasjon over flere utganger, vanligvis to eller flere projektorer der "
            "bildene overlapper på et bredt lerret. I overlappen toner hver projektor mykt ut, slik at publikum "
            "ser ett sømløst bilde.")]
    s += [P("Opprette en blendet destinasjon", h2)]
    s += steps([
        "Velg <b>Destinasjoner → Utgangsblending</b>.",
        "Klikk <b>Ny utgang</b> for hver projektor og velg <b>skjermen</b>.",
        "Dra hver utgang fra listen til <b>layouten</b> (eller dobbeltklikk på den). En utgang starter med "
        "skjermens form og kan ikke gå utenfor layouten.",
        "Sett <b>layoutstørrelsen</b>, for eksempel 3500 × 1080 for to overlappende full HD-projektorer. "
        "Utgangene følger automatisk. Layoutstørrelsen blir destinasjonens oppløsning.",
        "Plasser utgangene slik at de overlapper; overlappene skraveres og blendes automatisk.",
        "Gi destinasjonen et navn («Destination X» hvis feltet er tomt) og klikk <b>Lagre og opprett "
        "destinasjon</b>.",
    ])
    s += shot("Vinduet Utgangsblending for en ny destinasjon: utgangene, layouten og utgangsinnstillingene "
              "(størrelse med proporsjonslås, posisjon, kantblending, gamma).", 85, "shot12.png")
    s += [P("Plassere utganger", h2)]
    s += [P("Utganger flyttes og endrer størrelse med musen som kilder: midten festes (Ctrl slår det av), "
            "piltastene finjusterer, Delete fjerner en utgang fra layouten, og Ctrl+Z angrer. <b>Låsen</b> mellom "
            "bredde og høyde beholder proporsjonene når utgangen endrer størrelse, med musen eller ved å skrive en "
            "størrelse (på som standard); Shift gjør det motsatte mens du drar. Posisjon og størrelse kan også "
            "skrives inn, og nedre høyre hjørne vises; Enter bekrefter en verdi uten å lukke vinduet. "
            "Blendingsbreddene er ordnet som kantene på utgangen: topp, venstre og høyre, bunn.")]
    s += [P("Blendingsinnstillinger", h2)]
    s += table([
        ["Innstilling", "Bruk"],
        ["Automatisk blendingsbredde", "På: blendingsområdene følger overlappene. Av: sett Blending venstre, "
                                       "høyre, topp og bunn for hånd, i layoutpiksler."],
        ["Gamma", "Tilpasser responsen til projektoren så blendingen blir jevn (vanligvis 1,8 til 2,4)."],
        ["Kurve", "Formen på fadingen: 1 er lineær, høyere verdier er mykere på midten."],
        ["Svartnivå", "Løfter svart utenfor overlappene, så overlappen ikke ser lysere ut på mørke bilder."],
        ["Hjørnekorrigering", "Flytter hvert hjørne av utgangen, i utgangspiksler, for å rette keystone. "
                              "Tilbakestill hjørner setter dem tilbake."],
        ["Testbilde", "Erstatter bildet med et rutenett og et midtkors for å justere projektorene."],
    ], [42, 123])
    s += [P("Justere direkte og lagre", h2)]
    s += [P("For en eksisterende blendet destinasjon åpner du <b>Utgangsblending</b> fra undermenyen eller fra "
            "Innstillinger. <b>Åpne utganger</b> viser hver utgang i fullskjerm på projektoren, og hver endring "
            "vises der med en gang. <b>Lagre endringer</b> lagrer innstillingene (knappen blir grå når de er "
            "lagret). Klikker du <b>Lukk</b> med ulagrede endringer, får du velge <b>Lagre endringer</b> eller "
            "<b>Forkast endringer</b>; å forkaste setter projektorene tilbake til de lagrede innstillingene.")]
    s += shot("To projektorer som viser testbildet, justert og blendet.", 70, "shot13.jpg")
    s += callout("Begynn med testbildet: juster projektorene med rutenettet og hjørnekorrigeringen, juster "
                 "overlappen, så gamma, og til slutt svartnivået på et mørkt bilde.")

    # 11 ------------------------------------------------------------
    s += [PageBreak(), P("11. Lyd og media", h1)]
    s += [P("<b>Lydmikser</b>-dokken viser en stripe per lydkilde med nivåmåler, fader, dempeknapp og en "
            "avlyttingsmeny (Ikke hør kilden, Bare avlytting, Avlytting og utgang). Den viser de aktive lydkildene "
            "og kildene i valgt scene; <b>Vis alle</b> viser alle lydkildene. Lyden er OBS-lyden: den mikses og "
            "sendes én gang, med standarddestinasjonen.")]
    s += [P("<b>Mediekontroller</b>-dokken styrer valgt mediekilde: spill av / pause, start på nytt og stopp, med "
            "tiden.")]
    s += shot("Dokkene Mediekontroller og Lydmikser.", 50, "shot14.png")

    # 12 ------------------------------------------------------------
    s += [PageBreak(), P("12. Companion og Stream Deck", h1)]
    s += [P("Multidestination Studio leveres med en versjon av <b>OBS Studio</b>-modulen til Bitfocus Companion, "
            "<b>obs-studio-4.0.0-multidestination.3.tgz</b>, vedlagt hver release. Det er hele OBS "
            "Studio-modulen pluss en <b>Multidestination Studio</b>-seksjon med presets, så en Stream Deck kan "
            "styre studioet. Companion er på engelsk: navnene der er gjengitt som de er.")]
    s += [P("Installere modulen", h2)]
    s += steps([
        "I OBS: <b>Verktøy → Innstillinger for WebSocket-server</b>, slå på WebSocket-serveren, og noter porten, "
        "IP-adressen og passordet (vis tilkoblingsinformasjon).",
        "Last ned <b>obs-studio-4.0.0-multidestination.3.tgz</b> fra releasen. Ikke pakk den ut og ikke gi den "
        "nytt navn.",
        "I Companion: <b>Modules → Import module package</b>, og velg filen. Den legges til som en ny versjon av "
        "OBS Studio-modulen, kalt <b>4.0.0-multidestination.3</b>.",
        "Under <b>Connections</b> legger du til en OBS Studio-tilkobling med denne versjonen, eller, hvis du "
        "allerede har en, <b>bytter du modulversjonen</b> fra den offisielle versjonen til "
        "<b>4.0.0-multidestination.3</b>. Importen gjør ikke dette for deg. Skriv inn adresse, port og passord. "
        "Tilkoblingen blir grønn.",
        "Under <b>Buttons → Presets → OBS</b> åpner du <b>Multidestination Studio</b> og drar knappene til sidene "
        "dine.",
    ])
    s += shot("Companion: OBS Studio-modulen i versjon 4.0.0-multidestination.3.", 55, "companion-module.png")
    s += [P("Knappene", h2)]
    s += table([
        ["Preset", "Hva den gjør", "Farge"],
        ["Scene to Preview", "Viser scenen i forhåndsvisningen i studioet (én knapp per scene)",
         "Grønn i forhåndsvisning, rød i program"],
        ["Scene to Program", "Sender scenen på lufta på alle ulåste destinasjoner den dekker",
         "Grønn i forhåndsvisning, rød i program"],
        ["Transition", "Sender forhåndsvisningen til programmet med gjeldende overgang", "—"],
        ["Transition With", "Sender forhåndsvisningen med den overgangen (én knapp per OBS-overgang)", "—"],
        ["After a Transition", "Slår av og på «forrige program går tilbake til forhåndsvisning»", "Lyser når på"],
        ["Destinations Shown", "Bytter mellom alle destinasjoner / bare de til valgt scene", "Lyser når på"],
        ["Cue to Preview", "Viser cuen i forhåndsvisningen; Transition kjører den deretter (når cues er på)",
         "Grønn i forhåndsvisning, rød mens den kjører"],
        ["Stop Cue", "Stopper cuen som kjører, med fade til svart", "—"],
        ["Running Cue Status", "Cuen som kjører, steget og tiden igjen; «No cue running» når ingenting kjører",
         "Rød mens en cue kjører"],
        ["Group", "Én per kildegruppe: viser kilden som vises; hvert trykk viser den neste, bare i "
                  "forhåndsvisningen (på lufta ved neste overgang)", "—"],
        ["Group: show …", "Én per kilde i hver gruppe: viser den og skjuler de andre", "Lyser mens den vises"],
    ], [35, 85, 45])
    s += shot("Companion: Multidestination Studio-presetene.", 60, "companion-presets.png")
    s += shot("Companion: Group Source Selector-knappene og Running Cue Status-knappen på en side.", 55,
              "companion-groups.png")
    s += [P("Knappene følger studioet i sanntid, og nye scener, overganger og cuer dukker opp i presetene av seg "
            "selv. De samme funksjonene finnes som actions og feedbacks kalt <b>Multidestination Studio - …</b>. "
            "Pluginen svarer også på vendor-forespørsler i obs-websocket (vendor <b>multidestination-studio</b>) "
            "for annen kontrollprogramvare. Den fullstendige veiledningen ligger i prosjektets repository "
            "(docs/companion-module.md).")]
    s += callout("En eksisterende OBS-tilkobling beholder den offisielle versjonen etter importen: du må selv bytte "
                 "den til 4.0.0-multidestination.3, på hver datamaskin som kjører Companion. Under <b>Modules → OBS "
                 "Studio</b> viser plugg-ikonet hvilken versjon som brukes. Behold tilkoblingen på denne versjonen: "
                 "en offisiell versjon fjerner Multidestination Studio-knappene.", "Viktig")

    # 13 ------------------------------------------------------------
    s += [PageBreak(), P("13. Innstillinger", h1)]
    s += [P("Disse innstillingene gjelder alle scenesamlingene dine.")]
    s += table([
        ["Innstilling", "Valg"],
        ["Etter en overgang …", "<b>Forrige program går tilbake til forhåndsvisning</b> (anbefalt, standard), eller "
                                "<b>Scenen som ble sendt på lufta, blir i forhåndsvisning</b>, nyttig når scenene "
                                "dine ikke dekker de samme destinasjonene."],
        ["Viste destinasjoner …", "<b>Alle destinasjoner, hele tiden</b> (anbefalt, standard), eller <b>Bare "
                                  "destinasjonene til den valgte scenen</b>."],
        ["Cues …", "<b>Aktiver cues</b>: på eller av (av som standard). Viser Cues-dokken (kapittel 9)."],
        ["Oppstartsinnstillinger …", "<b>Start Multidestination Studio når OBS starter</b> og <b>Åpne hver "
                                     "destinasjon på utgangsskjermen ved oppstart</b>: på eller av (begge av som "
                                     "standard)."],
        ["Standard destinasjonsoppsett …", "En fil med destinasjonsoppsett (kapittel 5) som hvert nytt show "
                                           "starter med, uten spørsmål. <b>Bruk destinasjonene i dette "
                                           "showet</b> gjør dem til standard; <b>Ingen</b> slår det av."],
        ["Språk …", "Samme som OBS, English, Français eller Norsk (bokmål). Gjelder når OBS startes på nytt."],
    ], [42, 123])
    s += shot("Innstillinger-menyen.", 40, "settings-menu.png")
    s += shot("Dialogen Etter en overgang.", 45, "after-transition.png")
    s += shot("Dialogene Viste destinasjoner og Språk.", 60, "shot16.png")
    s += shot("Dialogen Oppstartsinnstillinger.", 35, "startup-settings.png")

    # 14 ------------------------------------------------------------
    s += [PageBreak(), P("14. MDS Simulator", h1)]
    s += [P("<b>MDS Simulator</b> viser rommet ditt på én skjerm: hvert <b>lag</b> viser én destinasjon direkte, "
            "allerede blendet hvis det er en blendet destinasjon. Bruk den til å øve hjemme uten de ekte skjermene, "
            "eller til å forberede et show og se hvordan det blir i rommet. Åpne den med <b>Destinasjoner → MDS "
            "Simulator…</b>.")]
    s += bullets([
        "<b>Legg til lag</b>: gi laget et navn og velg destinasjonen. Et lag med en blendet destinasjon viser "
        "alle utgangene på plassen sin i blendingslayouten; overlappene legges sammen som på de ekte "
        "projektorene.",
        "Rommet er et 16:9-område (et rutenett på 1920 × 1080) som passer på alle skjermer. Dra et lag for å "
        "flytte det. Dra ett av de åtte håndtakene (hjørnene og midt på hver side) for å endre størrelsen: "
        "destinasjonens proporsjoner beholdes, motsatt hjørne eller side blir stående, og en svært bred "
        "destinasjon (for eksempel 2000×700) skaleres ned så den får plass.",
        "Dobbeltklikk på et lag (eller høyreklikk → <b>Rediger…</b>) for å skrive inn <b>Størrelse</b> og "
        "<b>Posisjon</b> i rutenettet for rommet. Høyden følger bredden: gi flere lag samme bredde for å gjøre "
        "dem nøyaktig like store.",
        "Høyreklikk et lag for å bytte destinasjon, redigere det, duplisere det (<b>Dupliser</b>: samme "
        "destinasjon vist to ganger) eller fjerne det.",
        "<b>Vis på skjerm</b> åpner direktevisningen i et eget vindu som dekker skjermen du velger: hvert lag "
        "viser bare bildet med en tynn kant (ingen topptekst, ingen håndtak) og er låst. Simulator-vinduet "
        "forblir åpent for å sette opp lagene; <b>Lukk direktevisningen</b> der, eller <b>Esc</b> i "
        "direktevisningen, lukker den. Den lukkes også hvis skjermen kobles fra.",
        "Layouten lagres med showet og følger med i Eksporter show. <b>Eksporter layout…</b> og <b>Importer "
        "layout…</b> lagrer eller åpner bare layouten (.mdslayout); ved import kobles lagene til destinasjonene "
        "i showet etter navn.",
    ])
    s += shot("MDS Simulator med en blendet destinasjon og to skjermer.", 80, "simulator.png")

    # 15 ------------------------------------------------------------
    s += [PageBreak(), P("15. Lagring, hurtigtaster og feilsøking", h1)]
    s += [P("Hva som lagres, og hvor", h2)]
    s += bullets([
        "Destinasjonene, scenene og oppsettene deres, scenemapper, cues, hurtigoverganger, utgangsblending, "
        "dokkoppsettet og layouten i MDS Simulator lagres i <b>scenesamlingen</b> i OBS. Bytter du samling, "
        "byttes alt dette. Mediefilene ligger i showmappen (se nedenfor).",
        "Innstillinger lagres i brukerinnstillingene dine i OBS og gjelder alle samlinger.",
    ])
    s += [P("Show", h2)]
    s += [P("Et <b>show</b> er en scenesamling i OBS med alt Multidestination Studio lagrer i den. <b>Show</b>-menyen "
            "håndterer dem uten å gå via OBS-vinduet:")]
    s += table([
        ["Kommando", "Hva den gjør"],
        ["Nytt show…", "Spør om et navn og lager en ny, tom scenesamling, som blir det lastede showet. Deretter "
                       "spørres det om du vil starte fra bunnen eller fra et destinasjonsoppsett."],
        ["Lagre show", "Lagrer gjeldende tilstand i det lastede showet."],
        ["Lagre show som…", "Lagrer gjeldende tilstand som et nytt show (OBS spør om navnet) og laster det. Det "
                            "forrige showet blir slik det sist ble lagret."],
        ["Åpne show", "Viser showene; det lastede er avkrysset. Velger du et annet, lastes det."],
        ["Gi showet nytt navn …", "Gir det lastede showet nytt navn (OBS spør om navnet); showmappen følger "
                                  "med."],
        ["Slett show…", "Sletter det lastede showet etter bekreftelse og laster et annet. Showmappen (mediefiler) "
                        "kan også flyttes til papirkurven. Det siste showet kan ikke slettes."],
        ["Eksporter show…", "Lagrer showet i én <b>.mdsshow</b>-fil: scenesamlingen med destinasjoner, cues og "
                            "Simulator-layout, og alle mediefilene showet bruker."],
        ["Importer show…", "Legger til et show fra en .mdsshow-fil og laster det; mediefilene havner i "
                           "showmappen."],
        ["Importer showmappe…", "Legger til et show fra en showmappe kopiert fra en annen datamaskin (se nedenfor) "
                                "og laster det."],
        ["Importer til dette showet …", "Erstatter innholdet i det lastede showet (scener, destinasjoner, cues, "
                                        "Simulator-layout) med et annet show på denne datamaskinen, en "
                                        ".mdsshow-fil eller en showmappe, og beholder navnet. Mediefilene "
                                        "kopieres til mappen. Slik starter du et nytt show fra et "
                                        "eksisterende."],
        ["Åpne showmappen", "Åpner mappen til det lastede showet i filbehandleren."],
    ], [38, 127])
    s += [P("En vanlig scenesamling i OBS (fra OBS eller et annet program) importeres eller eksporteres med "
            "<b>Scenesamling</b>-menyen i OBS; den vises deretter under <b>Åpne show</b>.")]
    s += [P("Showmappen", h2)]
    s += [P("Hvert show har en mappe i <b>Documents/Multidestination Studio/&lt;show&gt;</b> (mappen Dokumenter). "
            "Hver mediefil du legger til i showet (sluppet i studioet, valgt i egenskapene til en kilde, en "
            "stinger), kopieres til undermappen <b>Media</b> og brukes derfra, slik at mappen inneholder alt "
            "showet trenger. <b>Lagre show</b> fjerner også mediefiler som showet ikke lenger bruker, og skriver "
            "<b>show.json</b>. For å forberede et show hjemme og spille det i lokalet kopierer du hele mappen og "
            "bruker <b>Importer showmappe…</b> på den andre datamaskinen.")]
    s += bullets([
        "Lokale nettsider (nettleserkilde) kopieres ikke, fordi de ofte trenger filer ved siden av seg.",
        "Første <b>Lagre show</b> for et show laget med en tidligere versjon kopierer alle mediefilene til "
        "mappen: det kan ta litt tid med store videoer.",
    ])
    s += shot("Show-menyen.", 45, "show-menu.png")
    s += [P("Når showet er endret, spør Multidestination Studio om det skal lagres i bare to tilfeller: når du "
            "avslutter OBS, og før Nytt show eller Åpne show. Å lukke studioet spør aldri: du kan gå ut og komme "
            "tilbake, endringene er der fortsatt. <b>Lagre</b> lagrer i det lastede showet, <b>Ikke lagre</b> "
            "beholder showet slik det sist ble lagret, <b>Avbryt</b> går tilbake (OBS forblir åpent). Det som er "
            "på lufta (scenene i forhåndsvisning og program), regnes ikke som en endring.")]
    s += bullets([
        "Når du avslutter OBS, sier spørsmålet at det er gjort endringer i Multidestination Studio. Med <b>Ikke "
        "lagre</b> går endringene tapt, også i OBS-scenesamlingen til showet: showet er scenesamlingen.",
        "Uten Multidestination Studio, eller når showet ikke er endret, avslutter OBS uten å spørre, som vanlig.",
        "OBS lagrer selv scenesamlingen mens du jobber. Med <b>Ikke lagre</b> før du åpner et annet show, setter "
        "Multidestination Studio showfilen tilbake slik den sist ble lagret, med en gang.",
        "Å bytte samling fra <b>Scenesamling</b>-menyen i OBS beholder OBS-oppførselen: endringene lagres uten "
        "spørsmål. Stopper OBS uventet, ligger de siste endringene i showet.",
    ])
    s += [P("Hurtigtaster i korte trekk", h2)]
    s += table([
        ["Tast", "Handling"],
        ["F11", "Fullskjerm av / på"],
        ["Esc", "Gå ut av studioet; i et projeksjonsvindu (etter at du har klikket på det), lukk projeksjonen; i "
                "direktevisningen i MDS Simulator, tilbake til vinduet"],
        ["Delete", "Fjern valgte scener eller kilder (med bekreftelse)"],
        ["F2 (Enter på macOS)", "Gi nytt navn til valgt scene, mappe, kilde eller gruppe"],
        ["Ctrl+Z", "Angre"],
        ["Mellomrom", "GO: neste scene i en cue som venter på GO, eller start cuen i forhåndsvisningen (cues på)"],
        ["Ctrl+G / Ctrl+Shift+G", "Grupper valgte kilder / Opphev gruppering"],
        ["Piltaster", "Finjuster valgt kilde eller utgang"],
        ["Shift (ved størrelsesendring)", "En kilde: fri proporsjon. En utgang: det motsatte av proporsjonslåsen"],
        ["Ctrl+klikk (Cmd+klikk) i forhåndsvisningen", "Velg hele gruppen"],
        ["Ctrl (ved flytting)", "Slå av festing til midten"],
        ["Alt (på et håndtak)", "Beskjær"],
    ], [45, 120])
    s += [P("Feilsøking", h2)]
    s += table([
        ["Problem", "Hva du sjekker"],
        ["Knappen vises ikke i OBS", "Sjekk at OBS er 31.1 eller nyere, og installer på nytt med OBS lukket. I OBS "
                                     "skal gjeldende logg (Hjelp → Loggfiler) inneholde linjer som begynner med "
                                     "[multidestination-studio]."],
        ["Windows blokkerer installasjonen", "Installasjonsprogrammet er ikke signert. I SmartScreen velger du Mer "
                                             "informasjon → Kjør likevel; i Defender tillater du filen fra "
                                             "beskyttelsesloggen."],
        ["Studioet ble minimert", "Klikk på oppføringen på oppgavelinjen (Dock på macOS)."],
        ["En destinasjon er tom", "Sjekk at valgt scene dekker den, og at den ikke er låst."],
        ["Overgang er grå", "En scenemappe er valgt: velg en scene."],
        ["En gruppeendring er ikke på lufta", "Med vilje: den går på lufta med neste overgang (kapittel 8)."],
        ["Åpne i fullskjerm er grå", "Velg en utgangsskjerm i innstillingene til destinasjonen, og sjekk at "
                                     "skjermen er tilkoblet."],
        ["Ingen Multidestination Studio-seksjon i Companion", "Som oftest bruker OBS-tilkoblingen fortsatt den "
                                                              "offisielle versjonen: sett modulversjonen til "
                                                              "4.0.0-multidestination.3. Sjekk deretter at den er "
                                                              "grønn og at OBS kjører med pluginen."],
        ["Companion avviser modulen", "Importer selve .tgz-filen (ikke en .zip); oppdater Companion."],
        ["Grensesnittet er på feil språk", "Innstillinger → Språk …, og start OBS på nytt."],
    ], [52, 113])
    return s
