"""Multidestination Studio - Guide rapide, français."""
from guide_kit import *  # noqa: F401,F403

TITLE = "Guide rapide"


def content():
    s = []
    s += [P("Guide rapide", h1)]
    s += [P("L'essentiel pour utiliser Multidestination Studio. Tout le reste est dans le Guide utilisateur.")]

    s += [P("Trois idées", h2)]
    s += table([
        ["Idée", "En bref"],
        ["Destination", "Une sortie : un écran, un mur LED, des projecteurs blendés. La destination <b>Par défaut "
                        "(OBS)</b> est le canevas d'OBS que vous streamez et enregistrez."],
        ["Scène", "Partagée par toutes les destinations. Une scène en <b>couvre</b> certaines, chacune avec sa "
                  "propre mise en page."],
        ["Aperçu → Programme", "Préparez en Aperçu, appuyez sur <b>Transition</b> : toutes les destinations que la "
                               "scène couvre passent à l'antenne au même moment. Les autres gardent leur "
                               "Programme."],
    ], [38, 127])

    s += [P("Ouvrir et quitter", h2)]
    s += bullets([
        "Ouvrir : le bouton <b>Multidestination Studio</b> du dock Commandes d'OBS (ou le menu Outils).",
        "<b>F11</b> : plein écran oui / non. <b>Échap</b> ou <b>Fichier → Quitter Multidestination Studio</b> : "
        "quitter.",
        "Quitter le studio ne demande jamais rien : votre travail est toujours là quand vous revenez.",
    ])

    s += [P("Monter un show", h2)]
    s += steps([
        "<b>Show → Nouveau show…</b> : nommez-le, puis partez de zéro ou d'une configuration de destinations.",
        "<b>Destinations → Nouvelle destination…</b> : nom, résolution, écran de sortie. Une par écran.",
        "<b>+</b> dans le dock Scènes : nommez la scène et cochez les destinations qu'elle couvre.",
        "Cliquez sur une vignette d'Aperçu, puis ajoutez des sources avec <b>+</b> dans le dock Sources, ou "
        "déposez des images et des vidéos sur la vignette. <b>+ → Cadre (frame)…</b> crée une zone où déposer "
        "des fichiers.",
        "Dans le sous-menu de chaque destination : <b>Ouvrir en plein écran</b> envoie son Programme sur son "
        "écran.",
        "<b>Show → Enregistrer le show</b>.",
    ])

    s += [P("Passer à l'antenne", h2)]
    s += table([
        ["Commande", "Effet"],
        ["Transition", "L'Aperçu passe au Programme, avec la transition du dock Transitions de scène."],
        ["Transitions rapides", "Pareil avec une transition et une durée fixes. Ajoutez-les avec <b>+</b>."],
        ["T-bar", "Une transition à la main : tirez jusqu'au bout pour finir, revenez pour annuler."],
        ["Verrouiller", "Sur une vignette d'Aperçu : cette destination garde son Programme."],
        ["Modifier le PGM", "Rouge : vous modifiez ce qui est à l'antenne. Recliquez pour protéger le Programme."],
        ["Agrandir", "Montre une destination en grand pour un placement précis. <b>Tout afficher</b> revient."],
    ], [38, 127])

    s += [P("Cues et GO", h2)]
    s += bullets([
        "Activer : <b>Configuration → Cues et graphismes…</b>.",
        "<b>+ Cue</b> dans le dock Cues : listez scènes, médias et stops / fondus, avec attentes et fondus.",
        "Après le premier, chaque élément part <b>Après le précédent</b>, <b>Sur GO</b> ou <b>À la fin de</b> "
        "un média.",
        "<b>Espace</b> = GO : élément suivant qui attend le GO, ou lancer la cue en Aperçu et mettre la suivante "
        "en Aperçu. <b>Stop</b> fait disparaître les médias de la cue en fondu ; la scène à l'antenne reste.",
        "Graphismes : <b>+</b> dans le dock Graphismes, vert = Aperçu, rouge = antenne ; <b>Transition "
        "overlay</b> met à l'antenne ceux en vert.",
    ])

    s += [P("Projecteurs", h2)]
    s += [P("<b>Destinations → Blending des sorties</b> : une sortie par projecteur, faites-les glisser sur le "
            "layout pour qu'elles se chevauchent, réglez la taille du layout. Alignez avec la <b>Mire</b> (Contour, Couleur par sortie…), puis "
            "réglez le gamma et le niveau de noir.")]

    s += [P("Shows et fichiers", h2)]
    s += bullets([
        "Un show = une collection de scènes OBS avec tout ce que le studio y garde.",
        "Ses médias sont copiés dans <b>Documents/Multidestination Studio/&lt;show&gt;</b>.",
        "<b>Exporter le show…</b> crée un seul fichier .mdsshow avec tous les médias : <b>Importer un show…</b> "
        "sur un autre ordinateur.",
        "<b>Renommer le show…</b>, <b>Supprimer le show…</b> (son dossier peut aller à la corbeille).",
        "<b>Importer dans ce show…</b> copie un autre show dans le show chargé : pour partir d'un show "
        "existant.",
        "<b>Configuration → Configuration de destinations par défaut…</b> : chaque nouveau show démarre avec "
        "elle.",
        "Changements non enregistrés : la question est posée une fois, en quittant OBS (et avant Nouveau show "
        "ou Charger un show).",
    ])

    s += [P("MDS Simulator", h2)]
    s += [P("<b>Destinations → MDS Simulator…</b> : votre salle sur un seul écran, un <b>layer</b> par destination, "
            "en direct. Placez les layers dans la fenêtre (poignées, ou taille et position tapées). <b>Afficher "
            "sur un écran</b> ouvre la vue live verrouillée dans sa propre fenêtre ; <b>Fermer la vue live</b> "
            "ou <b>Échap</b> la ferme.")]

    s += [P("Bibliothèques de sources", h2)]
    s += [P("<b>Destinations → (destination) → Bibliothèques de sources…</b> : un ensemble de fichiers partagé "
            "par destination, par exemple les fonds, dans chaque scène cochée. Ajoutez un fichier une seule "
            "fois, affichez-en un à la fois en Aperçu, et rangez-les dans l'ordre de « suivant ». Sur un Stream "
            "Deck : un bouton par fichier.")]

    s += [P("Touches", h2)]
    s += table([
        ["Touche", "Action"],
        ["Espace", "GO (cues)"],
        ["F11", "Plein écran oui / non"],
        ["Échap", "Quitter le studio, fermer une projection cliquée, quitter la vue live du Simulator"],
        ["Suppr", "Supprimer la sélection (avec confirmation)"],
        ["F2 (Entrée sous macOS)", "Renommer"],
        ["Ctrl+Z (Cmd+Z)", "Annuler"],
        ["Flèches", "Décaler la source sélectionnée"],
    ], [45, 120])
    return s
