"""Multidestination Studio - Tutoriel, français."""
from guide_kit import *  # noqa: F401,F403

TITLE = "Tutoriel"


def check(text):
    return callout(text, "À vérifier")


def content():
    s = []
    s += [P("Tutoriel", h1)]
    s += [P("Apprendre en pratiquant : en une trentaine de minutes, vous montez un petit show avec deux "
            "destinations, trois scènes et une cue, puis vous l'essayez dans le MDS Simulator. Aucun écran "
            "supplémentaire n'est nécessaire. Gardez sous la main une image et une courte vidéo.")]

    s += [P("1 · Créer un show", h2)]
    s += steps([
        "Dans OBS, cliquez sur <b>Multidestination Studio</b> dans le dock Commandes.",
        "<b>Show → Nouveau show…</b>, nommez-le <b>Essai</b>, puis choisissez <b>Partir de zéro</b>.",
    ])
    s += check("Le titre du studio montre Essai. L'Aperçu (à gauche) et le Programme (à droite) montrent chacun "
               "une vignette : Par défaut (OBS).")

    s += [P("2 · Ajouter une destination", h2)]
    s += steps([
        "<b>Destinations → Nouvelle destination…</b>",
        "Nom <b>Écran</b>, résolution 1920 × 1080, pas d'écran de sortie pour l'instant. Cliquez sur "
        "<b>Créer</b>.",
    ])
    s += check("Deux vignettes dans chaque colonne : Par défaut (OBS) et Écran.")

    s += [P("3 · Créer trois scènes", h2)]
    s += steps([
        "<b>+</b> dans le dock Scènes : <b>Accueil</b>, les deux destinations cochées.",
        "Encore : <b>Orateur</b>, les deux destinations cochées.",
        "Encore : <b>Vidéo</b>, seulement <b>Écran</b> coché.",
    ])
    s += check("Sélectionnez Vidéo : la vignette Par défaut (OBS) de l'Aperçu est hachurée et marquée Absente de "
               "cette scène.")

    s += [P("4 · Une image propre à chaque écran", h2)]
    s += steps([
        "Sélectionnez <b>Accueil</b>. Cliquez sur la vignette Écran et déposez-y votre image. Cliquez sur la "
        "vignette Par défaut (OBS) et ajoutez une source Texte avec <b>+</b> dans le dock Sources.",
        "Sélectionnez <b>Orateur</b> et ajoutez une caméra ou une autre image, placée différemment sur chaque "
        "vignette.",
        "Sélectionnez <b>Vidéo</b> et déposez votre vidéo sur la vignette Écran.",
    ])
    s += check("La même scène a une mise en page différente sur chaque destination. Le dock Sources liste les "
               "sources de la dernière vignette cliquée.")

    s += [P("5 · Passer à l'antenne", h2)]
    s += steps([
        "Sélectionnez <b>Accueil</b> et cliquez sur <b>Transition</b>.",
        "Cliquez sur <b>+</b> à côté de Transitions rapides, réglez 500 ms, choisissez <b>Fondu</b>. Sélectionnez "
        "<b>Orateur</b> et cliquez sur la nouvelle transition rapide.",
        "Sélectionnez de nouveau <b>Accueil</b> et tirez doucement la <b>T-bar</b> jusqu'au bout.",
    ])
    s += check("Les deux destinations basculent ensemble. Après chaque passage, l'ancien Programme revient en "
               "Aperçu.")

    s += [P("6 · Protéger et corriger en direct", h2)]
    s += steps([
        "Cliquez sur <b>Verrouiller</b> sur la vignette d'Aperçu Par défaut (OBS), sélectionnez <b>Orateur</b>, "
        "cliquez sur <b>Transition</b> : seul Écran change. Déverrouillez.",
        "Cliquez sur <b>Modifier le PGM</b> (il passe au rouge), déplacez quelque chose dans une vignette du "
        "Programme, puis recliquez dessus.",
    ])
    s += check("Une destination verrouillée, ou que la scène ne couvre pas, garde son Programme.")

    s += [P("7 · Lancer une cue avec la barre d'espace", h2)]
    s += steps([
        "<b>Configuration → Cues et graphismes…</b>, activez les cues. Le dock Cues apparaît.",
        "<b>+ Cue</b> dans le dock Cues, nommez-la <b>Intro</b>. Avec <b>+ Scène</b> : <b>Accueil</b>, puis "
        "<b>Vidéo</b> (Départ <b>Après le précédent</b>, Post-délai 3 s), puis <b>Orateur</b> (Départ <b>Sur "
        "GO</b>). <b>Enregistrer</b>.",
        "Cliquez sur <b>Intro</b> pour la mettre en Aperçu, puis appuyez sur <b>Espace</b>. Quand la cue attend, "
        "appuyez de nouveau sur <b>Espace</b>.",
    ])
    s += check("La scène en cours est marquée ▶ avec son décompte ; la cue indique qu'elle attend le GO.")

    s += [P("8 · Voir la salle dans le MDS Simulator", h2)]
    s += steps([
        "<b>Destinations → MDS Simulator…</b>, puis <b>Ajouter un layer</b> pour Par défaut (OBS) et pour Écran.",
        "Faites glisser les layers en place ; redimensionnez-les avec les poignées.",
        "Double-cliquez sur chaque layer et tapez la même largeur dans <b>Taille</b> : ils ont exactement la même "
        "taille.",
        "<b>Afficher sur un écran</b>, choisissez un écran. Appuyez sur <b>Échap</b> pour revenir.",
    ])
    s += check("Les layers montrent le Programme de chaque destination en direct. Sur l'écran, ils sont "
               "verrouillés : ni en-tête ni poignées.")

    s += [P("9 · Enregistrer et emporter", h2)]
    s += steps([
        "<b>Show → Enregistrer le show</b>.",
        "<b>Show → Ouvrir le dossier du show</b> : vos médias sont dans son dossier Media.",
        "<b>Show → Exporter le show…</b> crée un seul fichier .mdsshow ; <b>Importer un show…</b> l'ouvre sur un "
        "autre ordinateur.",
    ])
    s += check("Quittez OBS après une petite modification : une seule question demande s'il faut enregistrer les "
               "changements faits dans Multidestination Studio.")

    s += [P("Et ensuite", h2)]
    s += bullets([
        "Vrais écrans : dans les <b>Paramètres…</b> d'une destination, choisissez son écran de sortie, puis "
        "<b>Ouvrir en plein écran</b>.",
        "Projecteurs : <b>Blending des sorties</b> (Guide utilisateur, chapitre 10).",
        "Stream Deck : le module Companion (Guide utilisateur, chapitre 12).",
        "Ranger : <b>Show → Supprimer le show…</b> supprime le show Essai.",
    ])
    return s
