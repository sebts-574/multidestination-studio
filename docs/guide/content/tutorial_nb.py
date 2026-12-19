"""Multidestination Studio - Veiledning, norsk (bokmål)."""
from guide_kit import *  # noqa: F401,F403

TITLE = "Veiledning"


def check(text):
    return callout(text, "Sjekk")


def content():
    s = []
    s += [P("Veiledning", h1)]
    s += [P("Lær ved å gjøre: på omtrent 30 minutter bygger du et lite show med to destinasjoner, tre scener og "
            "en cue, og prøver det i MDS Simulator. Du trenger ingen ekstra skjerm. Ha ett bilde og en kort video "
            "for hånden.")]

    s += [P("1 · Start et show", h2)]
    s += steps([
        "I OBS klikker du <b>Multidestination Studio</b> i Kontroller-dokken.",
        "<b>Show → Nytt show…</b>, kall det <b>Øving</b>, og velg <b>Start fra bunnen</b>.",
    ])
    s += check("Tittelen på studioet viser Øving. Forhåndsvisning (til venstre) og Program (til høyre) viser hver "
               "én flis: Standard (OBS).")

    s += [P("2 · Legg til en destinasjon", h2)]
    s += steps([
        "<b>Destinasjoner → Ny destinasjon …</b>",
        "Navn <b>Skjerm</b>, oppløsning 1920 × 1080, ingen utgangsskjerm foreløpig. Klikk <b>Opprett</b>.",
    ])
    s += check("To fliser i hver kolonne: Standard (OBS) og Skjerm.")

    s += [P("3 · Lag tre scener", h2)]
    s += steps([
        "<b>+</b> i Scener-dokken: <b>Velkommen</b>, begge destinasjonene avkrysset.",
        "Igjen: <b>Taler</b>, begge destinasjonene avkrysset.",
        "Igjen: <b>Video</b>, bare <b>Skjerm</b> avkrysset.",
    ])
    s += check("Velg Video: Standard (OBS)-flisen i forhåndsvisningen er skravert og merket Ikke i denne scenen.")

    s += [P("4 · Eget bilde på hver skjerm", h2)]
    s += steps([
        "Velg <b>Velkommen</b>. Klikk på Skjerm-flisen og slipp bildet ditt på den. Klikk på Standard (OBS)-flisen "
        "og legg til en tekstkilde med <b>+</b> i Kilder-dokken.",
        "Velg <b>Taler</b> og legg til et kamera eller et annet bilde, plassert ulikt på hver flis.",
        "Velg <b>Video</b> og slipp videoen din på Skjerm-flisen.",
    ])
    s += check("Samme scene har ulikt oppsett på hver destinasjon. Kilder-dokken viser kildene i flisen du "
               "klikket sist.")

    s += [P("5 · Gå på lufta", h2)]
    s += steps([
        "Velg <b>Velkommen</b> og klikk <b>Overgang</b>.",
        "Klikk <b>+</b> ved Hurtigoverganger, sett 500 ms, velg <b>Fade</b>. Velg <b>Taler</b> og klikk på den nye "
        "hurtigovergangen.",
        "Velg <b>Velkommen</b> igjen og dra <b>T-baren</b> sakte helt ut.",
    ])
    s += check("Begge destinasjonene bytter samtidig. Etter hver overgang går forrige program tilbake til "
               "forhåndsvisningen.")

    s += [P("6 · Beskytt og rett direkte", h2)]
    s += steps([
        "Klikk <b>Lås</b> på forhåndsvisningsflisen Standard (OBS), velg <b>Taler</b>, klikk <b>Overgang</b>: bare "
        "Skjerm endres. Lås opp.",
        "Klikk <b>Endre PGM</b> (den blir rød), flytt noe i en programflis, og klikk på knappen igjen.",
    ])
    s += check("En låst destinasjon, eller en som scenen ikke dekker, beholder programmet sitt.")

    s += [P("7 · Kjør en cue med mellomromstasten", h2)]
    s += steps([
        "<b>Innstillinger → Cues og grafikk …</b>, slå på cues. Cues-dokken vises.",
        "<b>+ Cue</b> i Cues-dokken, kall cuen <b>Intro</b>. Med <b>+ Scene</b>: <b>Velkommen</b>, så "
        "<b>Video</b> (Start <b>Etter forrige</b>, Ventetid etter 3 s), så <b>Taler</b> (Start <b>På GO</b>). "
        "<b>Lagre</b>.",
        "Klikk <b>Intro</b> så den er i forhåndsvisningen, og trykk <b>mellomrom</b>. Når cuen venter, trykker du "
        "<b>mellomrom</b> igjen.",
    ])
    s += check("Scenen som kjører, er merket ▶ med nedtelling; cuen viser at den venter på GO.")

    s += [P("8 · Se rommet i MDS Simulator", h2)]
    s += steps([
        "<b>Destinasjoner → MDS Simulator…</b>, og <b>Legg til lag</b> for Standard (OBS) og for Skjerm.",
        "Dra lagene på plass; endre størrelse med håndtakene.",
        "Dobbeltklikk på hvert lag og skriv samme bredde under <b>Størrelse</b>: de blir nøyaktig like store.",
        "<b>Vis på skjerm</b>, velg en skjerm. Trykk <b>Esc</b> for å komme tilbake.",
    ])
    s += check("Lagene viser programmet til hver destinasjon direkte. På skjermen er de låst: ingen topptekst, "
               "ingen håndtak.")

    s += [P("9 · Lagre og ta det med deg", h2)]
    s += steps([
        "<b>Show → Lagre show</b>.",
        "<b>Show → Åpne showmappen</b>: mediefilene ligger i Media-mappen.",
        "<b>Show → Eksporter show…</b> lager én .mdsshow-fil; <b>Importer show…</b> åpner den på en annen "
        "datamaskin.",
    ])
    s += check("Avslutt OBS etter en liten endring: ett spørsmål spør om endringene i Multidestination Studio skal "
               "lagres.")

    s += [P("Videre", h2)]
    s += bullets([
        "Ekte skjermer: i <b>Innstillinger …</b> for en destinasjon velger du utgangsskjermen, og så <b>Åpne i "
        "fullskjerm</b>.",
        "Projektorer: <b>Utgangsblending</b> (brukerveiledningen, kapittel 10).",
        "Stream Deck: Companion-modulen (brukerveiledningen, kapittel 12).",
        "Rydd opp: <b>Show → Slett show…</b> sletter Øving-showet.",
    ])
    return s
