"""Multidestination Studio - Hurtigguide, norsk (bokmål)."""
from guide_kit import *  # noqa: F401,F403

TITLE = "Hurtigguide"


def content():
    s = []
    s += [P("Hurtigguide", h1)]
    s += [P("Det viktigste for å bruke Multidestination Studio. Resten står i brukerveiledningen.")]

    s += [P("Tre ideer", h2)]
    s += table([
        ["Idé", "Kort fortalt"],
        ["Destinasjon", "Én utgang: en skjerm, en LED-vegg, blendede projektorer. Destinasjonen <b>Standard "
                        "(OBS)</b> er OBS-lerretet du strømmer og tar opp."],
        ["Scene", "Delt av alle destinasjonene. En scene <b>dekker</b> noen av dem, hver med sitt eget oppsett."],
        ["Forhåndsvisning → Program", "Forbered i forhåndsvisningen, trykk <b>Overgang</b>: alle destinasjonene "
                                      "scenen dekker, går på lufta i samme øyeblikk. De andre beholder "
                                      "programmet sitt."],
    ], [38, 127])

    s += [P("Åpne og gå ut", h2)]
    s += bullets([
        "Åpne: <b>Multidestination Studio</b>-knappen i Kontroller-dokken i OBS (eller Verktøy-menyen).",
        "<b>F11</b>: fullskjerm av / på. <b>Esc</b> eller <b>Fil → Avslutt Multidestination Studio</b>: gå ut.",
        "Å gå ut av studioet spør aldri om noe: arbeidet ditt er der når du kommer tilbake.",
    ])

    s += [P("Bygg et show", h2)]
    s += steps([
        "<b>Show → Nytt show…</b>: gi det et navn, og start fra bunnen eller fra et destinasjonsoppsett.",
        "<b>Destinasjoner → Ny destinasjon …</b>: navn, oppløsning, utgangsskjerm. Én per skjerm.",
        "<b>+</b> i Scener-dokken: gi scenen et navn og kryss av for destinasjonene den dekker.",
        "Klikk på en forhåndsvisningsflis, og legg til kilder med <b>+</b> i Kilder-dokken, eller slipp bilde- og "
        "videofiler på flisen. <b>+ → Ramme…</b> lager et område å slippe filer i.",
        "I undermenyen til hver destinasjon: <b>Åpne i fullskjerm</b> sender programmet til skjermen.",
        "<b>Show → Lagre show</b>.",
    ])

    s += [P("På lufta", h2)]
    s += table([
        ["Kontroll", "Hva den gjør"],
        ["Overgang", "Forhåndsvisning til program, med overgangen i Sceneoverganger-dokken."],
        ["Hurtigoverganger", "Det samme med fast overgang og varighet. Legg dem til med <b>+</b>."],
        ["T-bar", "En manuell overgang: dra helt ut for å fullføre, tilbake for å avbryte."],
        ["Lås", "På en forhåndsvisningsflis: denne destinasjonen beholder programmet."],
        ["Endre PGM", "Rød: du redigerer det som er på lufta. Klikk igjen for å beskytte programmet."],
        ["Forstørr", "Viser én destinasjon stort for nøyaktig plassering. <b>Vis alle</b> går tilbake."],
    ], [38, 127])

    s += [P("Cues og GO", h2)]
    s += bullets([
        "Slå på: <b>Innstillinger → Cues og grafikk …</b>.",
        "<b>+ Cue</b> i Cues-dokken: list opp scener, medier og stopp / toning, med ventetider og toninger.",
        "Etter det første starter hvert element <b>Etter forrige</b>, <b>På GO</b> eller <b>Ved slutten av</b> "
        "et medium.",
        "<b>Mellomrom</b> = GO: neste element som venter på GO, eller start cuen i forhåndsvisningen og legg den "
        "neste i forhåndsvisningen. <b>Stopp</b> toner ut mediene i cuen; scenen på lufta blir stående.",
        "Grafikk: <b>+</b> i Grafikk-dokken, grønn = forhåndsvisning, rød = på lufta; <b>Overgang overlay</b> "
        "sender de grønne på lufta.",
    ])

    s += [P("Projektorer", h2)]
    s += [P("<b>Destinasjoner → Utgangsblending</b>: én utgang per projektor, dra dem til layouten så de "
            "overlapper, og sett layoutstørrelsen. Juster med <b>Testbilde</b> (Omriss, Farge per utgang …), deretter gamma og svartnivå.")]

    s += [P("Show og filer", h2)]
    s += bullets([
        "Et show = en scenesamling i OBS med alt studioet lagrer i den.",
        "Mediefilene kopieres til <b>Documents/Multidestination Studio/&lt;show&gt;</b>.",
        "<b>Eksporter show…</b> lager én .mdsshow-fil med alle mediefilene: <b>Importer show…</b> på en annen "
        "datamaskin.",
        "<b>Gi showet nytt navn …</b>, <b>Slett show…</b> (mappen kan flyttes til papirkurven).",
        "<b>Importer til dette showet …</b> kopierer et annet show inn i det lastede: start et nytt show fra et "
        "eksisterende.",
        "<b>Innstillinger → Standard destinasjonsoppsett …</b>: hvert nytt show starter med det.",
        "Ulagrede endringer: du blir spurt én gang, når du avslutter OBS (og før Nytt show eller Åpne show).",
    ])

    s += [P("MDS Simulator", h2)]
    s += [P("<b>Destinasjoner → MDS Simulator…</b>: rommet ditt på én skjerm, ett <b>lag</b> per destinasjon, "
            "direkte. Plasser lagene i vinduet (håndtak, eller skriv inn størrelse og posisjon). <b>Vis på "
            "skjerm</b> åpner den låste direktevisningen i et eget vindu; <b>Lukk direktevisningen</b> eller "
            "<b>Esc</b> lukker den.")]

    s += [P("Kildebiblioteker", h2)]
    s += [P("<b>Destinasjoner → (destinasjon) → Kildebiblioteker …</b>: ett delt sett med filer per destinasjon, "
            "for eksempel bakgrunner, i hver avkrysset scene. Legg til en fil én gang, vis én om gangen i "
            "forhåndsvisningen, og dra dem i rekkefølgen for «neste». På en Stream Deck: én knapp per fil.")]

    s += [P("Taster", h2)]
    s += table([
        ["Tast", "Handling"],
        ["Mellomrom", "GO (cues)"],
        ["F11", "Fullskjerm av / på"],
        ["Esc", "Gå ut av studioet, lukk en klikket projeksjon, gå ut av direktevisningen i Simulator"],
        ["Delete", "Fjern utvalget (med bekreftelse)"],
        ["F2 (Enter på macOS)", "Gi nytt navn"],
        ["Ctrl+Z (Cmd+Z)", "Angre"],
        ["Piltaster", "Finjuster valgt kilde"],
    ], [45, 120])
    return s
