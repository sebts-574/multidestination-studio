"""Multidestination Studio - Guide utilisateur, français."""
from guide_kit import *  # noqa: F401,F403

TITLE = "Guide utilisateur"


def content():
    s = []
    # 1 -------------------------------------------------------------
    s += [P("1. Qu'est-ce que Multidestination Studio ?", h1)]
    s += [P("Lors d'une conférence, d'un concert ou d'un culte, l'équipe vidéo envoie rarement la même image "
            "partout. Le mur LED derrière la scène, les projecteurs des écrans latéraux, le retour pour "
            "l'orateur et le stream ont chacun besoin d'un contenu différent, à des résolutions différentes, "
            "commuté au même moment.")]
    s += [P("<b>Multidestination Studio</b> est un plugin gratuit pour OBS Studio qui fait exactement cela. Il "
            "ajoute à OBS des <b>destinations</b> indépendantes, chacune avec son canevas, sa résolution, son "
            "Aperçu et son Programme, et les pilote toutes depuis une seule fenêtre de studio avec une seule "
            "<b>Transition</b>. Vous gardez tout ce que vous connaissez d'OBS : sources, filtres, transitions, "
            "audio, stream et enregistrement.")]
    s += [P("Ce qu'il apporte", h2)]
    s += bullets([
        "<b>Plusieurs sorties, un seul opérateur.</b> Chaque destination a sa propre image, mais une seule liste "
        "de scènes et une seule Transition les pilotent toutes.",
        "<b>Une mise en page par écran.</b> La même scène peut montrer une caméra plein écran sur le stream, un "
        "visuel large sur le mur LED et rien du tout sur les projecteurs.",
        "<b>Blending de projecteurs intégré.</b> Une destination peut s'étendre sur plusieurs projecteurs, avec "
        "fondu des bords, gamma, niveau de noir et correction de trapèze.",
        "<b>Une sortie live protégée.</b> Ce que vous préparez en Aperçu ne touche jamais l'antenne, sauf si vous "
        "décidez de modifier le Programme directement.",
        "<b>Cues</b> (en option) : enchaîner ou superposer scènes, vidéos et fichiers audio, avec attentes, "
        "fondus et départs par élément (sur GO, après un délai, ou à la fin d'un média) ; GO, Pause / Lecture, "
        "Stop et Tout arrêter.",
        "<b>Graphismes</b> (en option) : logos, bandeaux, vidéos, sources navigateur… à l'antenne au-dessus des "
        "scènes de toutes les destinations, préparés en Aperçu et envoyés avec leur propre <b>Transition "
        "overlay</b>.",
        "<b>Outils de show</b> : horloge et comptes à rebours des médias dans le studio, tous les médias en "
        "lecture dans Contrôles média, sauvegarde automatique avec copies de secours.",
        "<b>Companion et Stream Deck</b> : un module Companion prêt à l'emploi, avec des boutons pour les scènes, "
        "les transitions, les réglages, les cues, les graphismes et un sélecteur de source de groupe.",
    ])
    s += [P("Configuration requise", h2)]
    s += table([
        ["Élément", "Exigence"],
        ["OBS Studio", "Version 31.1 ou plus récente"],
        ["Systèmes", "Windows 10/11 (64 bits), macOS (Apple Silicon et Intel), Ubuntu 24.04 (x86_64)"],
        ["Matériel", "Une carte graphique capable de rendre toutes les destinations à la cadence d'OBS. Chaque "
                     "écran de sortie supplémentaire doit être branché sur l'ordinateur."],
        ["Companion (option)", "Une version récente de Bitfocus Companion, pour piloter le studio depuis un "
                               "Stream Deck (chapitre 12)."],
        ["Langues", "Anglais, français, norvégien (bokmål)"],
    ], [38, 127])

    # 2 -------------------------------------------------------------
    s += [PageBreak(), P("2. Notions clés", h1)]
    s += [ConceptDiagram(), Spacer(1, 6)]
    s += table([
        ["Notion", "Signification"],
        ["Destination", "Une sortie vidéo indépendante, avec son canevas et sa résolution : un écran, un mur "
                        "LED, un groupe de projecteurs blendés. La <b>destination par défaut</b> est le canevas "
                        "principal d'OBS, celui qu'OBS streame et enregistre."],
        ["Scène", "Les scènes sont partagées. Une scène liste les destinations qu'elle <b>couvre</b> ; chaque "
                  "destination couverte a sa propre version de la scène, avec ses sources et sa mise en page."],
        ["Dossier", "Les scènes peuvent être rangées dans des dossiers. Un dossier sert seulement à organiser la "
                    "liste : il ne passe jamais à l'antenne."],
        ["Aperçu / Programme", "Comme dans le Mode Studio d'OBS : l'Aperçu montre ce qui vient, le Programme ce "
                               "qui est à l'antenne. Chaque destination a les deux."],
        ["Transition", "Envoie la scène de l'Aperçu au Programme sur toutes les destinations qu'elle couvre, au "
                       "même moment, avec la transition d'OBS. Les <b>transitions rapides</b> et la <b>T-bar</b> "
                       "font de même avec une autre transition ou à la main."],
        ["Verrouillage", "Une destination verrouillée ignore les transitions et garde son Programme."],
        ["Modifier le PGM", "Le Programme montre une copie de la scène passée à l'antenne. Modifier le PGM permet "
                            "de retoucher directement cette image live ; les changements sont aussi gardés dans "
                            "la scène."],
        ["Blending des sorties", "Une destination répartie sur plusieurs sorties (en général des projecteurs) "
                                 "dont les recouvrements sont fondus pour former une seule image continue."],
        ["Cue", "Une liste de scènes passées à l'antenne l'une après l'autre, chacune avec ses attentes et sa "
                "transition."],
    ], [35, 130])
    s += callout("Une destination qu'une scène ne couvre pas n'est pas touchée quand cette scène passe à "
                 "l'antenne : elle garde simplement son Programme. Vous pouvez ainsi changer un écran sans toucher "
                 "aux autres.", "Bon à savoir")

    # 3 -------------------------------------------------------------
    s += [PageBreak(), P("3. Installation et premier lancement", h1)]
    s += [P("Fermez OBS, puis installez le paquet de votre système, téléchargé depuis la page Releases du projet "
            "sur GitHub.")]
    s += table([
        ["Système", "Paquet", "Remarques"],
        ["Windows", "multidestination-studio-1.4.1-windows-x64-installer.exe",
         "L'installeur n'est pas signé : Windows SmartScreen ou Defender peuvent demander une confirmation."],
        ["macOS", "Paquet .pkg universel", "Non signé : ouvrez Réglages Système → Confidentialité et sécurité → "
                                           "Ouvrir quand même."],
        ["Ubuntu", "multidestination-studio-1.4.1-x86_64-linux-gnu.deb", "sudo apt install ./ suivi du nom du "
                                                                         "fichier."],
        ["Companion", "obs-studio-4.0.0-multidestination.5.tgz", "En option : le module Companion "
                                                                  "(chapitre 12)."],
    ], [22, 70, 73])
    s += [P("Lancez OBS. Un bouton <b>Multidestination Studio</b> apparaît dans le dock <b>Commandes</b> d'OBS, à "
            "côté de <b>Mode Studio</b>. La même commande est dans le menu <b>Outils</b>, et vous pouvez lui "
            "donner un raccourci dans Paramètres → Raccourcis clavier d'OBS.")]
    s += shot("Le bouton Multidestination Studio dans le dock Commandes d'OBS.", 55, "shot01.png")
    s += [P("Multidestination Studio s'ouvre en plein écran sous Windows et Linux, et dans une grande fenêtre sous "
            "macOS. À l'ouverture, le Mode Studio d'OBS est activé (et désactivé en sortant s'il l'était), pour "
            "que la destination par défaut ait elle aussi un vrai Aperçu et un vrai Programme.")]
    s += [P("Le studio est une fenêtre à part, comme un projecteur OBS : il a sa propre entrée dans la barre des "
            "tâches (le Dock et Mission Control sous macOS). Après l'avoir réduit, cliquez sur cette entrée pour "
            "y revenir. Pour quitter le studio : <b>Fichier → Quitter Multidestination Studio</b>, le bouton "
            "<b>Quitter</b> en haut à droite (plein écran), le bouton <b>Quitter</b> du dock Commandes, ou "
            "<b>Échap</b>.")]
    s += [P("Les fenêtres d'OBS ouvertes depuis le studio (propriétés d'une source, filtres, propriétés d'une "
            "transition) s'ouvrent par-dessus. Quand la fenêtre d'OBS est restaurée après avoir été réduite, le "
            "studio repasse devant ; pour travailler dans OBS, cliquez sur sa fenêtre ou choisissez-la avec "
            "Alt+Tab (Cmd+Tab sous macOS).")]
    s += callout("Pour ouvrir le studio automatiquement à chaque démarrage d'OBS, activez <b>Configuration → "
                 "Démarrage… → Ouvrir Multidestination Studio au démarrage d'OBS</b>.")

    # 4 -------------------------------------------------------------
    s += [PageBreak(), P("4. Visite du studio", h1)]
    s += shot("La fenêtre de Multidestination Studio avec trois destinations.", 95, "studio-window.png")
    s += [P("Menus", h2)]
    s += table([
        ["Menu", "Contenu"],
        ["Fichier", "Quitter Multidestination Studio."],
        ["Édition", "Annuler, copier et coller, grouper, supprimer, transformer, ordonner, propriétés et filtres "
                    "de la source sélectionnée (chapitre 7)."],
        ["Destinations", "Un sous-menu par destination, Gérer les destinations, Blending des sorties, Nouvelle "
                         "destination, export et import des configurations de destinations (chapitres 5 et 10), "
                         "MDS Simulator (chapitre 14)."],
        ["Docks", "Afficher ou masquer chaque dock, Réinitialiser les docks, Plein écran (F11)."],
        ["Show", "Nouveau, Enregistrer, Enregistrer sous, Renommer, Charger, Supprimer, Exporter le show ; "
                 "Importer… (fichier de show, dossier de show, dans ce show) ; export et import d'une scène ; "
                 "Sauvegardes (sauvegarde automatique) ; Ouvrir le dossier du show (chapitre 15)."],
        ["Configuration", "Après une transition, Destinations affichées, Cues et graphismes, Démarrage, "
                          "Configuration de destinations par défaut, Langue, Apparence, Horloge, Comptes à "
                          "rebours, Routage audio (chapitre 13)."],
    ], [42, 123])
    s += [P("À côté des menus, une info rappelle que <b>F11</b> active ou désactive le plein écran. En plein "
            "écran, amener la souris dans le coin supérieur droit fait apparaître <b>Réduire</b>, <b>Quitter le "
            "plein écran</b> et <b>Quitter</b> ; ils disparaissent quand la souris s'éloigne.")]
    s += shot("Les commandes de fenêtre en haut à droite en plein écran, et l'info F11 à côté des menus.", 40,
              "shot03.png")
    s += [P("Aperçu et Programme", h2)]
    s += [P("La colonne <b>Aperçu</b> (à gauche) et la colonne <b>Programme</b> (à droite) montrent une vignette "
            "par destination, empilées et mises à l'échelle de la fenêtre. Chaque vignette a un en-tête avec le "
            "nom et la résolution de la destination (en Programme, aussi la scène à l'antenne) et deux "
            "boutons :")]
    s += bullets([
        "<b>Agrandir</b> n'affiche que cette destination, en beaucoup plus grand, pour un placement précis. "
        "<b>Tout afficher</b> fait revenir les autres destinations.",
        "<b>Verrouiller</b> (en Aperçu seulement) tient cette destination à l'écart des transitions.",
    ])
    s += [P("Quand la place manque, les boutons se réduisent à leur icône et le nom rétrécit pour rester entier. "
            "Entre les colonnes se trouvent <b>Modifier le PGM</b>, puis <b>Transition</b> avec son menu "
            "<b>⋮</b>, les <b>transitions rapides</b> et la <b>T-bar</b> (chapitre 8).")]
    s += shot("Un en-tête de vignette : nom de la destination, Agrandir et Verrouiller (déverrouillé et "
              "verrouillé).", 35, "shot04.png")
    s += [P("Docks", h2)]
    s += [P("Par défaut, les docks sont en bas de la fenêtre, dans cet ordre : <b>Scènes</b>, <b>Sources</b>, "
            "<b>Graphismes</b> et <b>Cues</b> (quand ces fonctions sont activées), <b>Contrôles média</b> "
            "au-dessus du <b>Mixeur audio</b>, <b>Transitions de scène</b> et <b>Commandes</b>. Ils se déplacent, "
            "se redimensionnent, se détachent ou se ferment comme les docks d'OBS ; leur disposition est "
            "enregistrée avec la collection de scènes. <b>Docks → Réinitialiser les docks</b> rétablit la "
            "disposition par défaut.")]
    s += table([
        ["Dock", "Rôle"],
        ["Scènes", "La liste de scènes commune, avec dossiers : ajouter, supprimer, réglages, filtres, nouveau "
                   "dossier, réordonner."],
        ["Sources", "Les sources de la tuile active (la dernière destination cliquée), avec groupes : ajouter, "
                    "supprimer, propriétés, nouveau dossier, réordonner ; œil et cadenas sur chaque source."],
        ["Graphismes", "En option : les graphismes à l'antenne au-dessus des scènes, en dossiers, avec le vert "
                       "(Aperçu) et le rouge (Programme) (chapitre 9)."],
        ["Cues", "En option : les cues avec GO, Pause / Lecture, Stop et Tout arrêter (chapitre 9)."],
        ["Contrôles média", "Toutes les sources média en lecture ou en pause, avec un grand compte à rebours "
                            "(chapitre 11)."],
        ["Mixeur audio", "Vumètres, faders, sourdine et monitoring des sources audio actives."],
        ["Transitions de scène", "Choisir la transition d'OBS, sa durée et ses propriétés, ou la supprimer."],
        ["Commandes", "Démarrer ou arrêter le streaming et l'enregistrement, quitter le studio."],
    ], [38, 127])
    s += [P("Entre l'Aperçu et le Programme", h2)]
    s += [P("La colonne du milieu contient, de haut en bas : l'<b>horloge</b>, <b>Modifier le PGM</b>, "
            "<b>Transition</b> avec son menu <b>⋮</b>, <b>Transition overlay</b>, les <b>transitions rapides</b>, "
            "la <b>barre T</b> et les <b>comptes à rebours</b> des médias à l'antenne (chapitre 8).")]
    s += bullets([
        "<b>Horloge</b> : l'heure de l'ordinateur (ou d'un fuseau choisi), avec ou sans secondes, en 24 h ou en "
        "12 h. <b>Configuration → Horloge…</b> la masque ou change sa taille (50 à 200 %) ; elle garde ses "
        "proportions et sa place.",
        "<b>Comptes à rebours</b> : une carte par source média à l'antenne (scènes, cues et graphismes), avec son "
        "nom, son temps restant et une barre de progression. Ambre dans les 10 dernières secondes, rouge dans "
        "les 5 dernières, gris en pause ; trois au plus, puis « +N ». Les cartes apparaissent et disparaissent "
        "en fondu. <b>Configuration → Comptes à rebours…</b> les masque ou change leur taille.",
    ])
    s += [P("Les couleurs du studio et des fenêtres du plugin suivent le thème d'OBS (Yami, Grey, Acri, Classic, "
            "Rachni, Light). <b>Configuration → Apparence…</b> garde à la place les couleurs sombres du plugin. "
            "Le vert de l'Aperçu et le rouge du Programme restent les mêmes partout.")]

    # 5 -------------------------------------------------------------
    s += [PageBreak(), P("5. Destinations", h1)]
    s += [P("Créer une destination", h2)]
    s += steps([
        "Choisissez <b>Destinations → Nouvelle destination…</b>.",
        "Saisissez un <b>nom</b> et une <b>résolution</b>. Choisir un <b>écran de sortie</b> remplit "
        "automatiquement la résolution de cet écran.",
        "Cochez <b>Ajouter aux scènes existantes</b> si la nouvelle destination doit apparaître dans toutes vos "
        "scènes. Laissez décoché pour l'ajouter scène par scène.",
        "Cliquez sur <b>Créer</b>. La destination apparaît en Aperçu et en Programme pour chaque scène qui la "
        "couvre.",
    ])
    s += [P("Quand <b>Toutes les destinations, en permanence</b> est activé (chapitre 13), une note sous la case "
            "rappelle que la nouvelle destination sera visible sous toutes les scènes ; là où elle n'a pas été "
            "ajoutée, elle affiche <b>Absente de cette scène</b> et rien n'y est placé.")]
    s += shot("La fenêtre Nouvelle destination, avec la note affichée quand Toutes les destinations, en "
              "permanence est activé.", 60, "shot05.png")
    s += [P("Le menu Destinations", h2)]
    s += [P("Chaque destination a son sous-menu :")]
    s += table([
        ["Commande", "Effet"],
        ["Paramètres…", "Renommer, changer la résolution ou l'écran de sortie."],
        ["Blending des sorties", "Répartir cette destination sur plusieurs projecteurs (chapitre 10)."],
        ["Ouvrir en plein écran", "Affiche le Programme de la destination en plein écran sur son écran de sortie. "
                                  "Pour une destination blendée : une fenêtre plein écran par projecteur."],
        ["Ouvrir en fenêtre", "Affiche le Programme dans une fenêtre normale, pour contrôle ou capture."],
        ["Fermer la projection", "Ferme la sortie plein écran ou fenêtrée."],
        ["Supprimer", "Supprime la destination et ses mises en page dans toutes les scènes, après "
                      "confirmation."],
    ], [42, 123])
    s += [P("Une sortie plein écran reste au premier plan de son écran, quoi que vous fassiez dans OBS ou dans le "
            "studio, et ne prend pas le focus. Si son écran est débranché, la sortie se cache et revient seule "
            "quand l'écran revient. Cliquez sur une sortie pour lui donner le focus : <b>Échap</b> la ferme alors, "
            "et un double-clic bascule entre plein écran et fenêtre. Le pointeur de la souris est masqué sur les "
            "écrans de sortie. Sous macOS, une sortie couvre tout son écran, barre des menus et Dock compris, et "
            "reste en place sur chaque Space : une autre app en plein écran ou un passage entre les fenêtres d'OBS "
            "ne la déplace pas et ne la cache pas. Réglez « Les écrans disposent de Spaces distincts » comme vous "
            "préférez.")]
    s += shot("Le menu Destinations avec le sous-menu d'une destination ouvert.", 60, "shot06.png")
    s += [P("Gérer toutes les destinations", h2)]
    s += [P("<b>Destinations → Gérer les destinations…</b> montre toutes les destinations dans une seule fenêtre. "
            "Sélectionnez une destination à gauche pour changer son nom, sa résolution, son écran de sortie et "
            "son verrouillage, et pour cocher ou décocher les scènes où elle apparaît ; la fenêtre indique combien "
            "de scènes la couvrent. Cliquez sur <b>Appliquer</b> pour enregistrer ; décocher une scène demande "
            "confirmation, car la mise en page de cette scène sur cette destination est supprimée. La même "
            "fenêtre donne accès au Blending des sorties, à la projection plein écran, à Supprimer (Désactiver ou "
            "Activer pour la destination par défaut) et à Nouvelle destination.")]
    s += shot("La fenêtre Gérer les destinations.", 80, "shot07.png")
    s += [P("La destination par défaut", h2)]
    s += [P("La destination par défaut est le canevas principal d'OBS : sa résolution se règle dans Paramètres → "
            "Vidéo d'OBS, et c'est elle qu'OBS streame et enregistre. Si vous n'en avez pas besoin, choisissez "
            "<b>Désactiver et masquer</b> dans son sous-menu : elle disparaît du studio, ses scènes sont gardées "
            "pour plus tard, et le stream et l'enregistrement sont désactivés jusqu'à ce que vous la "
            "réactiviez.")]
    s += [P("Configurations de destinations", h2)]
    s += [P("Une <b>configuration de destinations</b> garde les destinations d'un show pour les réutiliser dans un "
            "autre : nom, résolution, écran de sortie, verrouillage et tous les réglages de blending, ainsi que "
            "l'état de la destination OBS par défaut. <b>Destinations → Exporter la configuration des "
            "destinations…</b> les enregistre dans un fichier <b>.mdsdest</b> (par défaut dans "
            "Documents/Multidestination Studio/Destination configs) ; <b>Importer une configuration de "
            "destinations…</b> les ajoute au show, ou remplace ses destinations. Chaque <b>Nouveau show</b> "
            "propose de partir de zéro ou d'une configuration de destinations, sauf si cet ordinateur a une "
            "<b>configuration de destinations par défaut</b> (chapitre 13) : le nouveau show démarre alors avec "
            "elle, sans question.")]

    # 6 -------------------------------------------------------------
    s += [PageBreak(), P("6. Scènes", h1)]
    s += [P("Les scènes sont partagées par toutes les destinations. Une scène décide <b>quelles destinations elle "
            "couvre</b> ; chaque destination couverte a sa propre version de la scène, avec ses propres "
            "sources.")]
    s += [P("Créer une scène", h2)]
    s += [P("Cliquez sur <b>+</b> dans le dock Scènes. Donnez un nom à la scène et cochez les destinations sous "
            "<b>Afficher cette scène sur</b> (toutes sont cochées par défaut). Les scènes créées directement dans "
            "OBS, par un Stream Deck ou via obs-websocket ouvrent la même fenêtre.")]
    s += shot("La fenêtre de scène avec sa liste de destinations.", 60, "shot08.png")
    s += [P("Changer les destinations d'une scène", h2)]
    s += [P("Double-cliquez sur une scène, utilisez le bouton engrenage, ou clic droit → <b>Nom et "
            "destinations…</b> pour ouvrir la même fenêtre. Décocher une destination supprime la mise en page de "
            "cette scène sur cette destination : une confirmation est demandée.")]
    s += [P("Sélectionner et organiser", h2)]
    s += bullets([
        "<b>Sélectionner</b> : cliquez sur une scène. Ctrl + clic (Cmd + clic sous macOS) ajoute ou retire une "
        "scène de la sélection ; Maj + clic sélectionne tout entre deux scènes ; glisser depuis une zone vide de "
        "la liste sélectionne plusieurs scènes.",
        "<b>Déplacer</b> : appuyez sur une scène et faites-la glisser, utilisez les boutons ↑ et ↓, ou clic "
        "droit pour Monter, Descendre, Tout en haut, Tout en bas. L'ordre est partagé avec la liste des scènes "
        "d'OBS.",
        "<b>Renommer</b> : F2 (Entrée sous macOS), ou clic droit → Renommer.",
        "<b>Filtres</b> : le bouton filtres ouvre les filtres OBS de la scène sélectionnée.",
        "<b>Supprimer</b> : touche <b>Suppr</b> ou bouton corbeille ; une confirmation est toujours demandée.",
        "<b>Dupliquer</b> : clic droit → <b>Dupliquer…</b>, donnez un nom et choisissez les destinations. La "
        "copie a les mêmes sources, placées pareil, dans chaque destination cochée qui affiche l'original.",
    ])
    s += [P("Dossiers", h2)]
    s += [P("Les dossiers rangent les longues listes de scènes. Le bouton dossier (ou clic droit → <b>Nouveau "
            "dossier</b> / <b>Grouper dans un dossier</b>) crée un dossier ; les scènes sélectionnées, et celles "
            "des dossiers sélectionnés, y entrent. Faites glisser les scènes dans et hors des dossiers ; la flèche "
            "au début d'un dossier l'ouvre ou le ferme. <b>Supprimer le dossier</b> garde ses scènes. Les dossiers "
            "servent seulement à organiser : quand un dossier est sélectionné, <b>Transition</b> et les transitions "
            "rapides sont désactivées et une courte note explique pourquoi.")]
    s += shot("Le dock Scènes avec un dossier ouvert.", 55, "scenes-dock.png")
    s += shot("Clic droit sur une scène : Dupliquer… demande le nom de la copie et ses destinations.", 55,
              "duplicate-scene.png")
    s += [P("Quand une scène ne couvre pas une destination", h2)]
    s += [P("Par défaut, toutes les destinations restent visibles. Quand la scène sélectionnée ne couvre pas une "
            "destination, sa vignette d'Aperçu est hachurée, encadrée de rouge et marquée <b>Absente de cette "
            "scène</b> ; son Programme continue de montrer ce qui est à l'antenne. Vous pouvez à la place "
            "n'afficher que les destinations de la scène sélectionnée (chapitre 13).")]
    s += shot("Une destination que la scène sélectionnée ne couvre pas.", 55, "shot09.png")

    # 7 -------------------------------------------------------------
    s += [PageBreak(), P("7. Sources et édition", h1)]
    s += [P("Cliquez sur une vignette d'Aperçu pour en faire la <b>vignette active</b> : le dock Sources liste "
            "alors les sources de cette destination pour la scène sélectionnée, et un discret cadre vert marque "
            "la vignette. Chaque source montre l'icône de son type, comme dans OBS.")]
    s += [P("Ajouter des sources", h2)]
    s += bullets([
        "<b>+</b> dans le dock Sources liste tous les types de sources d'OBS, plus les sources existantes et les "
        "autres scènes.",
        "Faites glisser des images ou des vidéos de votre ordinateur sur une vignette. Elles sont ajoutées à leur "
        "taille d'origine, centrées ; une nouvelle vidéo montre sa première image sans démarrer.",
    ])
    s += [P("Cadres (frames)", h2)]
    s += [P("Un <b>cadre</b> est une zone vide d'une destination où l'on dépose des fichiers. <b>+</b> dans le dock "
            "Sources → <b>Cadre (frame)…</b> demande son nom, sa largeur et sa hauteur (la taille de la "
            "destination par défaut) et l'ajoute, centré, à la destination active.")]
    s += bullets([
        "Le cadre est un groupe OBS contenant une source cadre invisible et verrouillée. Dans le studio, il "
        "apparaît en pointillés bleus, même vide ; rien n'en apparaît sur les sorties.",
        "Déposez des images ou des vidéos de votre ordinateur sur le cadre : chacune entre dans le groupe du "
        "cadre, ajustée au cadre en gardant ses proportions et centrée. Plusieurs fichiers déposés s'empilent, "
        "le dernier au-dessus.",
        "Cliquez dans le cadre pour sélectionner son groupe, puis déplacez-le ou redimensionnez-le comme tout "
        "groupe : son contenu suit. La taille du cadre se change aussi dans les propriétés de la source cadre.",
        "Avec Companion, le sélecteur de source de groupe d'un cadre fait défiler les fichiers qu'il contient ; "
        "la source cadre elle-même n'en fait pas partie.",
    ])
    s += shot("La fenêtre Nouveau cadre.", 45, "frame-dialog.png")
    s += shot("Un cadre vide dans une vignette d'Aperçu : les pointillés ne sont visibles que dans le studio.", 60,
              "frame-preview.png")
    s += [P("Bibliothèques de sources", h2)]
    s += [P("Une <b>bibliothèque de sources</b> range au même endroit, pour toutes les scènes d'une destination, "
            "les fichiers entre lesquels vous passez, par exemple ses fonds. Ouvrez-la depuis le sous-menu de "
            "la destination : <b>Destinations → (destination) → Bibliothèques de sources…</b>.")]
    s += bullets([
        "<b>Nouvelle bibliothèque…</b> la crée (par exemple Fonds) et la pose, comme un seul groupe partagé, en "
        "bas de chaque scène de la destination. Sous <b>Utilisée dans les scènes</b>, cochez ou décochez les "
        "scènes. La bibliothèque garde la même place et la même taille dans toutes : déplacez-la ou "
        "redimensionnez-la dans une scène, les autres suivent.",
        "<b>Ajouter des fichiers…</b> ajoute des images ou des vidéos : chaque fichier devient une source à son "
        "nom, à sa taille d'origine et centrée comme un fichier déposé, et apparaît aussitôt dans chaque scène qui utilise la bibliothèque. "
        "Les fichiers sont copiés dans le dossier du show. Un nouveau fond s'ajoute à un seul endroit. "
        "<b>Ajouter une source existante…</b> met dans la bibliothèque des sources déjà présentes dans le show, "
        "sans les copier.",
        "Un seul fichier est affiché à la fois. <b>Afficher en Aperçu</b> (ou un double-clic) l'affiche ; comme "
        "pour tout groupe, le changement se fait en Aperçu et passe à l'antenne à la transition suivante.",
        "Faites glisser les fichiers dans l'ordre voulu : c'est l'ordre de « suivant » (le bouton Companion "
        "<b>Group</b>), quel que soit leur ordre dans une scène. Avec Companion, chaque fichier a aussi son "
        "bouton (<b>Group: show …</b>), retrouvé par son nom.",
    ])
    s += [P("Visibilité, verrouillage et dossiers", h2)]
    s += bullets([
        "L'<b>œil</b> affiche ou masque une source ; le <b>cadenas</b> l'empêche d'être déplacée ou "
        "redimensionnée à la souris.",
        "Le bouton <b>dossier</b> crée un dossier (un groupe OBS) avec les sources sélectionnées, prêt à être "
        "renommé. <b>Édition → Grouper les sources sélectionnées</b> (Ctrl+G) et <b>Dégrouper</b> "
        "(Ctrl+Maj+G) font de même depuis le menu.",
        "Faites glisser les sources dans et hors des groupes, ou clic droit sur une source → <b>Mettre dans le "
        "groupe</b> / <b>Sortir du groupe</b> : la source garde sa place à l'écran. Sélectionner une source dans "
        "un groupe ne modifie que cette source, poignées de l'Aperçu comprises.",
        "Clic droit sur une source → <b>Rogner…</b> : la source entière est montrée, les zones rognées "
        "assombries. Tirez les bords ou les coins du cadre, faites-le glisser de l'intérieur, ou tapez les "
        "valeurs en pixels. Les changements s'appliquent en direct ; Ctrl+Z (Cmd+Z) annule dans la fenêtre, "
        "<b>Sans rognage</b> supprime le rognage, <b>Annuler</b> rétablit le précédent.",
    ])
    s += shot("Le dock Sources avec un groupe, l'œil et le cadenas.", 50, "sources-dock.png")
    s += shot("Clic droit sur une source d'un groupe : Mettre dans le groupe / Sortir du groupe, Rogner… et les "
              "raccourcis de collage.", 70, "source-menu.png")
    s += shot("La fenêtre Rogner : la source entière avec les zones rognées assombries et les poignées du "
              "cadre.", 75, "crop-dialog.png")
    s += [P("Éditer à la souris", h2)]
    s += table([
        ["Action", "Comment"],
        ["Déplacer", "Faites glisser la source. Elle s'aimante au centre du canevas ; maintenez Ctrl pour "
                     "désactiver l'aimantation."],
        ["Redimensionner", "Tirez une poignée de coin ou de bord ; les proportions sont gardées. Maintenez Maj "
                           "pour redimensionner librement."],
        ["Rogner", "Maintenez Alt et tirez une poignée, ou clic droit → Rogner… (la source entière avec des "
                   "poignées et les valeurs en pixels ; Ctrl+Z annule dans la fenêtre)."],
        ["Décaler", "Les flèches déplacent la source sélectionnée d'un pixel (10 avec Maj)."],
        ["Plusieurs sources", "Sélectionnez-les dans le dock Sources (Ctrl + clic ou Maj + clic), puis faites "
                              "glisser l'une d'elles dans la vignette pour les déplacer ensemble, ou tirez une "
                              "poignée de leur cadre commun pour les redimensionner ensemble."],
        ["Sélectionner", "Cliquez sur une source dans la vignette : la source la plus haute sous le pointeur est "
                         "sélectionnée seule, même dans un groupe ; cliquer dans un groupe mais à côté de ses "
                         "sources sélectionne le groupe. Ctrl + clic (Cmd + clic sous macOS) sélectionne tout le "
                         "groupe. Dans le dock Sources, Ctrl + clic et Maj + clic sélectionnent plusieurs sources ; "
                         "un clic droit dans la vignette sur l'une d'elles garde la sélection, donc Adapter, "
                         "Étirer et Centrer s'appliquent à toutes."],
        ["Réordonner", "Faites glisser les sources dans le dock Sources, ou utilisez ↑ / ↓ et les commandes "
                       "Édition → Ordre."],
        ["Renommer", "F2 (Entrée sous macOS), ou clic droit → Renommer."],
    ], [30, 135])
    s += [P("Les sources sélectionnées ont un contour vert avec des poignées ; une source qui dépasse du canevas "
            "est entourée d'orange. Cliquer ailleurs dans la fenêtre efface les contours. Une vidéo qui ne joue "
            "pas garde un cadre à sa taille réelle et s'édite comme toute autre source.")]
    s += shot("Édition d'une source en Aperçu : poignées de sélection et repères de centre.", 75, "shot10.png")
    s += shot("Plusieurs sources sélectionnées : un contour sur chacune et des poignées sur leur cadre commun.",
              70, "multi-selection.png")
    s += [P("Menu Édition et raccourcis", h2)]
    s += table([
        ["Commande", "Raccourci"],
        ["Annuler", "Ctrl+Z"],
        ["Copier / Coller (référence)", "Ctrl+C / Ctrl+V"],
        ["Coller (dupliquer) : une copie indépendante, avec ses filtres", "Ctrl+Alt+V (Cmd+Option+V sous "
         "macOS). Le menu du clic droit montre les deux raccourcis de collage."],
        ["Grouper les sources sélectionnées / Dégrouper", "Ctrl+G / Ctrl+Maj+G"],
        ["Supprimer (avec confirmation)", "Suppr ou Retour arrière"],
        ["Copier / Coller la transformation", "Ctrl+Maj+C / Ctrl+Maj+V"],
        ["Réinitialiser la transformation", "Ctrl+R"],
        ["Adapter à l'écran (garde les proportions) / Étirer à l'écran / Centrer à l'écran : sur chaque source "
         "sélectionnée", "Ctrl+F / Ctrl+S / Ctrl+D"],
        ["Monter / Descendre / Premier plan / Arrière-plan", "Ctrl+↑ / Ctrl+↓ / Ctrl+Début / Ctrl+Fin"],
        ["Propriétés, Filtres", "Menu Édition, double-clic ou clic droit"],
    ], [95, 70])
    s += [P("Sous macOS, utilisez Cmd au lieu de Ctrl. Les raccourcis d'édition fonctionnent quand l'Aperçu ou le "
            "dock Sources a le focus : ils ne gênent jamais la saisie dans d'autres champs.", small)]

    # 8 -------------------------------------------------------------
    s += [PageBreak(), P("8. Passer à l'antenne", h1)]
    s += [P("Transition", h2)]
    s += [P("Sélectionnez une scène : elle apparaît en Aperçu sur toutes les destinations qu'elle couvre. Cliquez "
            "sur <b>Transition</b> pour l'envoyer au Programme, avec la transition et la durée choisies dans le "
            "dock Transitions de scène. Toutes les destinations basculent au même moment.")]
    s += bullets([
        "Une destination <b>verrouillée</b> garde son Programme.",
        "Une destination que la scène ne couvre pas garde son Programme.",
        "Après la transition, l'ancien Programme revient en Aperçu, comme dans le Mode Studio d'OBS. Le menu "
        "<b>⋮</b> à côté de Transition active ou désactive ce comportement, et choisit entre toutes les "
        "destinations et seulement celles de la scène sélectionnée (les mêmes réglages qu'au chapitre 13).",
        "Des raccourcis pour <b>Transition</b>, <b>Coupure</b> et l'ouverture du studio se règlent dans "
        "Paramètres → Raccourcis clavier d'OBS (ils commencent par « Multidestination Studio »).",
    ])
    s += [P("Changer de scène dans la fenêtre normale d'OBS ne change que la destination par défaut ; les autres "
            "destinations se pilotent depuis Multidestination Studio (ou Companion, chapitre 12).")]
    s += [P("Transition overlay", h2)]
    s += [P("<b>Transition</b> ne change que les scènes. Juste en dessous, <b>Transition overlay</b> envoie à "
            "l'antenne ce qui est au-dessus des scènes, sans y toucher :")]
    s += bullets([
        "les <b>graphismes</b> : le Programme devient exactement ce qui est en vert dans le dock Graphismes (des "
        "graphismes sont ajoutés et retirés) ;",
        "les retouches faites en Aperçu sur la place d'un <b>média de cue</b> en lecture : la nouvelle place "
        "apparaît en fondu par-dessus l'ancienne.",
    ])
    s += [P("Elle utilise la transition choisie dans le dock Transitions de scène : sa durée pour un fondu, "
            "tout de suite pour un Cut. Les destinations verrouillées ne changent pas.")]
    s += [P("Transitions rapides", h2)]
    s += [P("Les transitions rapides envoient l'Aperçu au Programme avec une transition et une durée données, sans "
            "changer la transition du dock Transitions de scène. La liste est vide au départ.")]
    s += bullets([
        "<b>Ajouter</b> : cliquez sur <b>+</b> à côté de <b>Transitions rapides</b>, réglez la durée en bas du "
        "menu, puis choisissez un type de transition (Coupure, Fondu, Balayage, Glissement, Stinger, Fondu vers "
        "une couleur, Luma Wipe, et les autres types installés dans OBS). Coupure et Fondu utilisent les "
        "transitions intégrées d'OBS ; les autres types ouvrent les fenêtres de nom et de propriétés d'OBS. La "
        "nouvelle transition rapide s'ajoute sous les autres.",
        "<b>Overlay</b> : la première entrée du menu +, <b>Transition overlay ▸</b>, propose <b>Coupure</b> et "
        "<b>Fondu</b>. Elles créent une transition rapide marquée « (overlay) », par exemple « Fondu (overlay) "
        "(500ms) » : elle fait comme <b>Transition overlay</b> (graphismes et médias de cue à l'antenne, sans "
        "toucher aux scènes), avec sa propre durée. Elle reste utilisable quand un dossier de scènes est "
        "sélectionné.",
        "<b>Utiliser</b> : cliquez sur la transition rapide.",
        "<b>Modifier ou supprimer</b> : cliquez sur sa flèche pour <b>Propriétés</b>, la durée ou "
        "<b>Supprimer</b>.",
    ])
    s += shot("Transition et son menu ⋮, les transitions rapides avec le menu + ouvert, et la T-bar.", 60,
              "quick-transitions.png")
    s += [P("T-bar", h2)]
    s += [P("La T-bar sous les transitions rapides fait une transition manuelle sur toutes les destinations. Tirez "
            "sa poignée jusqu'au bout pour finir la transition, ou revenez au début pour l'annuler ; relâchée "
            "entre les deux, la transition attend là. Comme dans OBS, Coupure et Stinger sont remplacés par un "
            "fondu pour la T-bar.")]
    s += [P("Retoucher l'antenne : Modifier le PGM", h2)]
    s += [P("Ce qui est à l'antenne est une copie de la scène : les changements faits en Aperçu n'atteignent "
            "jamais la sortie live par accident. Quand vous devez corriger quelque chose en direct, cliquez sur "
            "<b>Modifier le PGM</b> : le bouton passe au rouge et les vignettes du Programme s'éditent avec les "
            "mêmes outils que l'Aperçu. Vos changements s'appliquent en direct et sont aussi enregistrés dans la "
            "scène. Cliquez à nouveau sur le bouton pour protéger le Programme.")]
    s += shot("Modifier le PGM activé : le bouton est rouge et le Programme s'édite.", 70, "modify-pgm.png")
    s += [P("Groupes en Aperçu et en Programme", h2)]
    s += [P("La scène à l'antenne garde sa propre copie de ses groupes. Afficher une autre source d'un groupe "
            "(l'œil du dock Sources, ou les boutons de groupe de Companion) ne change donc que l'Aperçu ; votre "
            "choix passe à l'antenne à la transition suivante. Sur la destination par défaut, cela repose sur le "
            "réglage <b>Dupliquer la scène</b> du Mode Studio d'OBS (activé par défaut) ; sans lui, le Programme "
            "d'OBS montre la scène elle-même et un changement de groupe se voit tout de suite à l'antenne.")]

    # 9 -------------------------------------------------------------
    s += [PageBreak(), P("9. Cues et graphismes", h1)]
    s += [P("Les deux fonctions sont optionnelles et désactivées par défaut. Activez-les dans <b>Configuration → "
            "Cues et graphismes…</b> : un interrupteur pour le dock Cues, un pour le dock Graphismes. Un dock "
            "désactivé est masqué ; ce qu'il contient reste enregistré avec le show.")]
    s += [P("Cues", h2)]
    s += [P("Une cue est un groupe d'éléments lancés ensemble ou les uns après les autres, comme dans une liste de "
            "cues d'un logiciel de régie : par exemple « Post 3 » = changement de scène + piste de clic + vidéo, "
            "le tout sur un seul GO.")]
    s += table([
        ["Élément", "Ce qu'il fait"],
        ["Changement de scène", "Met une scène à l'antenne, avec sa transition et sa durée."],
        ["Média", "Lit un fichier vidéo ou audio. Les vidéos jouent dans un <b>overlay</b> au-dessus du "
                  "Programme de chaque destination : la scène à l'antenne reste dessous et peut toujours être "
                  "changée à la main. Les fichiers audio n'ont pas d'image."],
        ["Stop / fondu", "Fait disparaître en fondu un média de la cue, ou tous les médias."],
    ], [40, 125])
    s += [P("Créer une cue", h2)]
    s += bullets([
        "<b>+ Cue</b> dans la barre d'outils du dock Cues, ou déposez des fichiers média sur le dock (sur une "
        "cue pour les y ajouter, sur la zone vide pour une nouvelle cue). <b>+ Média</b> ajoute des fichiers "
        "à la cue sélectionnée.",
        "Double-cliquez sur une cue pour ouvrir l'<b>éditeur de cue</b> : les éléments à gauche, les réglages de "
        "l'élément sélectionné à droite.",
        "<b>Départ</b> : le premier élément part <b>Avec la cue</b> ; chacun des suivants <b>Après le "
        "précédent</b> (avec son pré-délai et son post-délai), <b>Sur GO</b>, ou <b>À la fin de</b> un média "
        "choisi (un média de la cue, ou le média d'une scène de la cue).",
        "<b>Fondus</b> : fondu d'entrée et de sortie par média (image et son), 0,5 s par défaut. La durée de "
        "chaque média est affichée, pour régler les attentes.",
        "<b>Placement</b> : sélectionnez un élément vidéo dans le dock Cues : chaque Aperçu le montre au-dessus "
        "de la scène ; déplacez-le et redimensionnez-le avec les poignées. <b>Clic droit → Afficher dans</b> "
        "choisit les destinations. Plein écran par défaut.",
        "Double-cliquez sur un élément média pour ses propriétés OBS (boucle…). Les médias apparaissent dans le "
        "Mixeur audio et utilisent les sorties audio comme toute source.",
    ])
    s += [P("Lancer une cue", h2)]
    s += bullets([
        "Cliquez sur une cue : elle passe en Aperçu. <b>Transition</b> ou une transition rapide la lance (sa "
        "première scène utilise cette transition).",
        "<b>GO</b> (ou la barre d'espace) fait la suite : l'élément suivant qui attend GO, sinon la cue en "
        "Aperçu, et la cue suivante de la liste passe en Aperçu.",
        "<b>Pause / Lecture</b> met en pause la cue en cours (ses médias et ses attentes) ; Lecture ou GO la "
        "reprend.",
        "<b>Stop</b> arrête la cue en cours et fait disparaître ses médias en fondu ; la scène à l'antenne "
        "reste. <b>Tout arrêter</b> fait disparaître en fondu tous les médias de cue.",
        "Un média joue jusqu'au bout (ou en boucle) même quand la cue suivante démarre ; il s'arrête avec un "
        "élément Stop / fondu, Stop ou Tout arrêter.",
        "Pendant la lecture d'un média, les retouches de sa place faites en Aperçu passent à l'antenne avec "
        "<b>Transition overlay</b> (chapitre 8) ou au GO suivant.",
        "Mettre vous-même une scène à l'antenne (Transition, transition rapide, barre T, OBS, Companion) arrête "
        "l'enchaînement de la cue en cours ; ses médias continuent.",
    ])
    s += [P("Graphismes", h2)]
    s += [P("Le dock Graphismes met des graphismes à l'antenne au-dessus des scènes, sur toutes les destinations, "
            "sans les ajouter scène par scène : logos, bandeaux, décomptes, vidéos avec transparence, texte, "
            "sources navigateur ou Syphon. Les graphismes sont au-dessus des scènes et sous les médias de cue, et "
            "restent à l'écran quand la scène change.")]
    s += bullets([
        "<b>Ajouter</b> : <b>+</b> dans le dock (un fichier ou n'importe quel type de source OBS), ou déposez des "
        "fichiers sur le dock ou sur un dossier. Plein écran par défaut sur chaque destination (texte : taille "
        "d'origine, centré).",
        "<b>Vert</b> (Aperçu) : le graphisme apparaît dans les Aperçus ; <b>Transition overlay</b> met à "
        "l'antenne exactement ce qui est en vert. <b>Rouge</b> (Programme) : à l'antenne tout de suite ; éteindre "
        "le rouge le retire de l'antenne.",
        "<b>Dossiers</b> : un graphisme prend les scènes et destinations de son dossier, sauf s'il a les siennes "
        "(<b>clic droit → Scènes et destinations…</b>). Les dossiers ont aussi leur vert et leur rouge : tout le "
        "dossier d'un coup.",
        "<b>Comme des sources dans les Aperçus</b> : cliquez sur un graphisme pour le sélectionner (poignées, "
        "repères), clic droit pour son menu (antenne, Aperçu, propriétés, filtres, transformer, sortie audio, "
        "scènes et destinations, dossier, renommer, retirer). Cliquez à côté pour revenir à la scène. Les "
        "graphismes n'apparaissent jamais dans le dock Sources.",
        "<b>Vidéos</b> : seulement en Aperçu, elles attendent sur leur première image (lancez-les depuis "
        "Contrôles média) ; elles partent du début quand elles passent à l'antenne. En boucle ou non, par "
        "graphisme. Sans boucle, une vidéo quitte le Programme d'elle-même à la fin : coupure par défaut, ou "
        "fondu de sortie qui finit avec la vidéo (<b>clic droit → Fin du média</b>).",
    ])

    # 10 ------------------------------------------------------------
    s += [PageBreak(), P("10. Blending des sorties", h1)]
    s += [P("Le blending des sorties répartit une destination sur plusieurs sorties, en général deux projecteurs "
            "ou plus dont les images se chevauchent sur un écran large. Dans le recouvrement, chaque projecteur "
            "s'efface en douceur pour que le public voie une seule image continue.")]
    s += [P("Créer une destination blendée", h2)]
    s += steps([
        "Choisissez <b>Destinations → Blending des sorties</b>.",
        "Cliquez sur <b>Nouvelle sortie</b> pour chaque projecteur et choisissez son <b>écran</b>.",
        "Faites glisser chaque sortie de la liste sur le <b>layout</b> (ou double-cliquez dessus). Une sortie "
        "prend d'abord la forme de son écran et ne peut pas sortir du layout.",
        "Réglez la <b>taille du layout</b>, par exemple 3500 × 1080 pour deux projecteurs full HD qui se "
        "chevauchent. Les sorties suivent automatiquement. La taille du layout devient la résolution de la "
        "destination.",
        "Placez les sorties pour qu'elles se chevauchent ; les recouvrements sont hachurés et fondus "
        "automatiquement.",
        "Donnez un nom à la destination (« Destination X » si vide) et cliquez sur <b>Enregistrer et créer la "
        "destination</b>.",
    ])
    s += shot("La fenêtre Blending des sorties pour une nouvelle destination : les sorties, le layout et les "
              "réglages de sortie (taille avec verrou des proportions, position, fondus des bords, gamma).", 85,
              "shot12.png")
    s += [P("Placer les sorties", h2)]
    s += [P("Les sorties se déplacent et se redimensionnent à la souris comme des sources : le centre s'aimante "
            "(Ctrl le désactive), les flèches décalent, Suppr retire une sortie du layout et Ctrl+Z annule. Le "
            "<b>verrou</b> entre largeur et hauteur garde les proportions de la sortie quand on la redimensionne, "
            "à la souris ou en tapant une taille (activé par défaut) ; Maj fait l'inverse pendant le glisser. La "
            "position et la taille se tapent aussi, et le coin inférieur droit est affiché ; Entrée valide une "
            "valeur sans fermer la fenêtre. Les largeurs de fondu sont disposées comme les bords de la sortie : "
            "haut, gauche et droite, bas.")]
    s += [P("Réglages du blending", h2)]
    s += table([
        ["Réglage", "Usage"],
        ["Largeurs de fondu automatiques", "Activé : les zones de fondu suivent les recouvrements. Désactivé : "
                                           "réglez Fondu gauche, droite, haut et bas à la main, en pixels du "
                                           "layout."],
        ["Gamma", "Adapte la réponse du projecteur pour un fondu régulier (en général 1,8 à 2,4)."],
        ["Courbe", "Forme du fondu : 1 est linéaire, les valeurs plus hautes sont plus douces au milieu."],
        ["Niveau de noir", "Remonte le noir hors des recouvrements, pour que le recouvrement ne paraisse pas plus "
                           "clair sur les images sombres."],
        ["Correction des coins", "Déplace chaque coin de la sortie, en pixels de sortie, pour corriger le "
                                 "trapèze. Réinitialiser les coins les remet en place."],
        ["Mire", "Remplace l'image sur les sorties, à travers les fondus : <b>Grille</b> (grille de 100 px et "
                 "croix centrale), <b>Contour</b> (bord rouge de la destination, diagonales, cercle, graduations "
                 "tous les 100 px), <b>Couleur par sortie</b> (une couleur par projecteur), <b>Blanc</b>, "
                 "<b>Gris 50 %</b>, <b>Noir</b>, <b>Dégradé et paliers</b>, <b>Barres de couleur</b>."],
        ["Importer / Exporter le blending…", "Enregistre tout le blending dans un fichier .mdsblend (taille du "
                                             "layout, sorties, fondus, gamma, correction des coins, mire), ou en "
                                             "charge un dans cette fenêtre, pour le préparer sur un autre ordinateur. "
                                             "Un écran n'est repris que s'il existe avec la même résolution ; Ctrl+Z "
                                             "annule l'import."],
    ], [42, 123])
    s += [P("Régler en direct et enregistrer", h2)]
    s += [P("Pour une destination blendée existante, ouvrez <b>Blending des sorties</b> depuis son sous-menu ou ses "
            "Paramètres. <b>Ouvrir les sorties</b> affiche chaque sortie en plein écran sur son projecteur, et "
            "chaque changement y apparaît aussitôt. <b>Enregistrer les modifications</b> garde les réglages (le "
            "bouton se grise une fois enregistré). Si vous cliquez sur <b>Fermer</b> avec des changements non "
            "enregistrés, le choix est proposé entre <b>Enregistrer les modifications</b> et <b>Abandonner les "
            "modifications</b> ; abandonner remet les projecteurs aux réglages enregistrés.")]
    s += shot("Deux projecteurs affichant la mire, alignés et blendés.", 70, "shot13.jpg")
    s += callout("Commencez par <b>Contour</b> : amenez chaque bord de la destination sur l'écran avec la "
                 "correction des coins, en gardant le cercle rond. <b>Couleur par sortie</b> montre ce que couvre "
                 "chaque projecteur : réglez le recouvrement. Égalisez ensuite les fondus sur <b>Blanc</b> et "
                 "<b>Gris 50 %</b> (gamma, courbe), réglez le niveau de noir sur <b>Noir</b>, et comparez les "
                 "projecteurs sur le dégradé et les barres de couleur.")

    # 11 ------------------------------------------------------------
    s += [PageBreak(), P("11. Audio et médias", h1)]
    s += [P("Le dock <b>Mixeur audio</b> affiche une tranche par source audio, avec vumètre, fader, sourdine et "
            "menu de monitoring (Monitoring désactivé, Monitoring uniquement, Monitoring et sortie). Il liste les "
            "sources audio actives et celles de la scène sélectionnée ; <b>Tout afficher</b> montre toutes les "
            "sources audio. <b>Configuration → Routage audio…</b> envoie des sources vers d'autres sorties audio "
            "(périphérique, canaux, mono, panoramique).")]
    s += [P("Le dock <b>Contrôles média</b> liste toutes les sources média (fichier vidéo ou audio) en lecture "
            "ou en pause, sans les sélectionner : médias des scènes, des cues et des graphismes, chacun avec sa "
            "scène, « cue » ou « graphisme ». Chaque ligne a redémarrer, lecture / pause, stop, une barre de "
            "position, le temps écoulé / total et un grand <b>compte à rebours</b> : ambre dans les 10 dernières "
            "secondes, rouge dans les 5 dernières, gris en pause. Les images, pages web et textes ne sont pas "
            "listés.")]

    # 12 ------------------------------------------------------------
    s += [PageBreak(), P("12. Companion et Stream Deck", h1)]
    s += [P("Multidestination Studio est livré avec une version du module <b>OBS Studio</b> de Bitfocus "
            "Companion, <b>obs-studio-4.0.0-multidestination.5.tgz</b>, jointe à chaque release. C'est le module "
            "OBS Studio complet, plus une section de presets <b>Multidestination Studio</b>, pour piloter le "
            "studio depuis un Stream Deck.")]
    s += [P("Installer le module", h2)]
    s += steps([
        "Dans OBS : <b>Outils → Paramètres du serveur WebSocket</b>, cochez <b>Activer le serveur WebSocket</b> "
        "et notez le port, l'adresse IP et le mot de passe (<b>Afficher les infos de connexion</b>).",
        "Téléchargez <b>obs-studio-4.0.0-multidestination.5.tgz</b> depuis la release. Ne le décompressez pas et "
        "ne le renommez pas.",
        "Dans Companion : <b>Modules → Import module package</b>, et choisissez le fichier. Il est ajouté comme "
        "une version de plus du module OBS Studio, nommée <b>4.0.0-multidestination.5</b>.",
        "Dans <b>Connections</b>, ajoutez une connexion OBS Studio avec cette version ou, si vous en avez déjà "
        "une, <b>changez sa version de module</b> pour <b>4.0.0-multidestination.5</b>. L'import ne le fait pas "
        "pour vous. Saisissez l'adresse, le port et le mot de passe. La connexion passe au vert.",
        "Dans <b>Buttons → Presets → OBS</b>, ouvrez <b>Multidestination Studio</b> et glissez les boutons sur "
        "vos pages. Les boutons placés avec une ancienne version gardent leur ancien aspect : glissez à nouveau "
        "les presets.",
    ])
    s += [P("Les boutons", h2)]
    s += [P("Les boutons affichent un nom seul (scène, cue, transition, graphisme ou source), sans ligne de titre. "
            "Les boutons de scène se distinguent par la couleur du texte : vert pour l'Aperçu, rouge pour le "
            "Programme.")]
    s += table([
        ["Preset", "Ce qu'il fait", "Couleur"],
        ["Scene to Preview", "Affiche la scène dans l'Aperçu du studio (un bouton par scène)",
         "Fond vert en Aperçu"],
        ["Scene to Program", "Met la scène à l'antenne sur chaque destination non verrouillée qu'elle couvre",
         "Fond rouge à l'antenne"],
        ["Transition", "Envoie l'Aperçu au Programme avec la transition en cours", "—"],
        ["Overlay Transition", "Graphismes et retouches des médias de cue à l'antenne, sans toucher aux scènes "
                               "(chapitre 8)", "—"],
        ["Transition With", "Envoie l'Aperçu avec cette transition (un bouton par transition OBS)", "—"],
        ["After a Transition", "Bascule « l'ancien Programme revient en Aperçu »", "Bleu si activé"],
        ["Destinations Shown", "Bascule toutes les destinations / seulement celles de la scène sélectionnée",
         "Bleu si activé"],
        ["Cue to Preview", "Met la cue en Aperçu ; Transition la lance ensuite", "Bleu nuit en Aperçu, rouge "
                                                                                 "pendant la lecture"],
        ["GO, Pause / Play, Stop, Stop all", "Comme les boutons du dock Cues", "Ambre en pause"],
        ["Running Cue Status", "La cue en cours et le temps de son média ; « Aucune cue » au repos",
         "Rouge pendant une cue"],
        ["Group", "Un par groupe de sources : la source affichée et sa position (2 / 4) ; chaque appui affiche "
                  "la suivante, en Aperçu seulement", "—"],
        ["Group: show …", "Un par source de chaque groupe : l'affiche et masque les autres",
         "Vert quand affichée"],
        ["Graphics to Preview / Program", "Un par graphisme et par dossier : vert ou rouge allumé / éteint",
         "Fond vert / rouge"],
    ], [38, 82, 45])
    s += [P("Les boutons suivent le studio en direct, et les nouvelles scènes, transitions, cues, groupes et "
            "graphismes apparaissent d'eux-mêmes dans les presets. Les mêmes fonctions existent en actions et "
            "feedbacks nommés <b>Multidestination Studio - …</b>. Le plugin répond aussi aux requêtes vendor "
            "d'obs-websocket (vendor <b>multidestination-studio</b>) pour d'autres logiciels de pilotage. Le "
            "guide complet est dans le dépôt du projet (docs/companion-module.md).")]
    s += callout("Une connexion OBS existante garde sa version après l'import : vous devez la passer vous-même "
                 "sur 4.0.0-multidestination.5, sur chaque ordinateur qui fait tourner Companion. Dans "
                 "<b>Modules → OBS Studio</b>, l'icône de prise indique la version utilisée. Gardez la connexion "
                 "sur cette version : une version officielle retire les boutons Multidestination Studio.",
                 "Important")

    # 13 ------------------------------------------------------------
    s += [PageBreak(), P("13. Configuration", h1)]
    s += [P("Ces réglages s'appliquent à toutes vos collections de scènes.")]
    s += table([
        ["Réglage", "Choix"],
        ["Après une transition…", "<b>L'ancien Programme revient en Aperçu</b> (recommandé, par défaut), ou "
                                  "<b>La scène envoyée reste en Aperçu</b>."],
        ["Destinations affichées…", "<b>Toutes les destinations, tout le temps</b> (recommandé, par défaut), ou "
                                    "<b>Seulement les destinations de la scène sélectionnée</b>."],
        ["Cues et graphismes…", "Un interrupteur pour le dock Cues, un pour le dock Graphismes (désactivés par "
                                "défaut ; chapitre 9)."],
        ["Démarrage…", "<b>Lancer Multidestination Studio au démarrage</b> et <b>Ouvrir chaque destination sur "
                       "son écran au démarrage</b> (désactivés par défaut)."],
        ["Configuration de destinations par défaut…", "Un fichier de configuration de destinations (chapitre 5) "
                                                      "avec lequel chaque nouveau show commence. <b>Aucune</b> "
                                                      "le désactive."],
        ["Langue…", "Comme OBS, English, Français ou Norsk (Bokmål). Pris en compte au redémarrage d'OBS."],
        ["Apparence…", "<b>Suivre le thème d'OBS</b> (par défaut) ou <b>Couleurs du plugin</b>."],
        ["Horloge…", "Afficher l'horloge, format (comme l'ordinateur, 24 heures, 12 heures), fuseau (comme "
                     "l'ordinateur ou choisi), secondes, taille 50 à 200 %. Appliqué tout de suite ; Annuler "
                     "revient en arrière."],
        ["Comptes à rebours…", "Afficher les comptes à rebours des médias à l'antenne, taille 50 à 200 %."],
        ["Routage audio…", "Sorties audio des sources (périphérique, canaux, mono, panoramique)."],
    ], [45, 120])

    # 14 ------------------------------------------------------------
    s += [PageBreak(), P("14. MDS Simulator", h1)]
    s += [P("Le <b>MDS Simulator</b> montre votre salle sur un seul écran : chaque <b>layer</b> montre une "
            "destination en direct, déjà blendée si c'est une destination blendée. Il sert à s'entraîner chez soi "
            "sans les vrais écrans, ou à préparer un show et voir son rendu dans la salle. Ouvrez-le avec "
            "<b>Destinations → MDS Simulator…</b>.")]
    s += bullets([
        "<b>Ajouter un layer</b> : donnez-lui un nom et choisissez sa destination. Le layer d'une destination "
        "blendée montre toutes ses sorties à leur place dans le layout du blending ; leurs recouvrements "
        "s'additionnent comme sur les vrais projecteurs.",
        "La salle est le <b>layout</b> : 1920 × 1080 par défaut, sur une grille de 120. Faites glisser un "
        "layer pour le déplacer. Tirez l'une de ses huit poignées (coins et milieu de chaque côté) pour le "
        "redimensionner : les proportions de la destination sont gardées, le coin ou le côté opposé reste en "
        "place, et une destination très large (par exemple 2000×700) est réduite pour tenir.",
        "<b>Taille du layout</b> : tirez les poignées bleues à l'extérieur de la salle (côté droit, bas, coin ; "
        "largeur et hauteur libres), ou cliquez sur <b>Taille du layout…</b> pour taper largeur × hauteur, par "
        "exemple 1920 × 600 pour une salle basse et large. Les layers gardent leur taille ; un layer qui "
        "dépasserait est ramené juste assez pour rester dedans. La taille est enregistrée avec le show et dans "
        "les fichiers .mdslayout.",
        "Double-cliquez sur un layer (ou clic droit → <b>Modifier…</b>) pour taper sa <b>Taille</b> et sa "
        "<b>Position</b> dans la grille de la salle. La hauteur suit la largeur : donnez la même largeur à "
        "plusieurs layers pour qu'ils aient exactement la même taille.",
        "Clic droit sur un layer pour changer sa destination, le modifier, le <b>Dupliquer</b> (la même "
        "destination montrée deux fois) ou le supprimer.",
        "<b>Afficher sur un écran</b> ouvre la vue live dans sa propre fenêtre, qui couvre l'écran choisi : "
        "chaque layer ne montre que son image avec un fin contour (ni en-tête ni poignées) et est verrouillé. "
        "Le layout garde ses proportions, centré sur un fond gris neutre. "
        "La fenêtre du Simulator reste ouverte pour régler les layers ; <b>Fermer la vue live</b>, ou "
        "<b>Échap</b> dans la vue live, la ferme. Elle se ferme aussi si son écran est débranché.",
        "Le layout est enregistré avec le show et part avec lui dans Exporter le show. <b>Exporter le "
        "layout…</b> et <b>Importer un layout…</b> enregistrent ou chargent le layout seul (.mdslayout) ; à "
        "l'import, les layers sont associés aux destinations du show par leur nom.",
    ])
    s += shot("Le MDS Simulator avec une destination blendée et deux écrans.", 80, "simulator.png")

    # 15 ------------------------------------------------------------
    s += [PageBreak(), P("15. Enregistrement, raccourcis et dépannage", h1)]
    s += [P("Ce qui est enregistré, et où", h2)]
    s += bullets([
        "Les destinations, leurs scènes et mises en page, les dossiers de scènes, les cues, les transitions "
        "rapides, le blending des sorties, la disposition des docks et le layout du MDS Simulator sont "
        "enregistrés dans la <b>collection de scènes</b> d'OBS. Changer de collection change tout cela. Les "
        "fichiers médias sont dans le dossier du show (plus bas).",
        "La Configuration est enregistrée dans vos réglages utilisateur d'OBS et vaut pour toutes les "
        "collections.",
    ])
    s += [P("Shows", h2)]
    s += [P("Un <b>show</b> est une collection de scènes OBS avec tout ce que Multidestination Studio y garde. Le "
            "menu <b>Show</b> les gère sans passer par la fenêtre d'OBS :")]
    s += table([
        ["Commande", "Effet"],
        ["Nouveau show…", "Demande un nom et crée une collection de scènes vide, qui devient le show chargé. "
                          "Proposé ensuite : partir de zéro ou d'une configuration de destinations."],
        ["Enregistrer le show", "Enregistre l'état actuel dans le show chargé."],
        ["Enregistrer le show sous…", "Enregistre l'état actuel comme un nouveau show (OBS demande son nom) et le "
                                      "charge. L'ancien show reste tel qu'il était enregistré."],
        ["Charger un show", "Liste les shows ; celui qui est chargé est coché. En choisir un autre le charge."],
        ["Renommer le show…", "Renomme le show chargé (OBS demande le nom) ; son dossier suit."],
        ["Supprimer le show…", "Supprime le show chargé après confirmation, et en charge un autre. Son dossier "
                               "(médias) peut aussi aller à la corbeille. Le dernier show ne peut pas être "
                               "supprimé."],
        ["Exporter le show…", "Enregistre le show dans un seul fichier <b>.mdsshow</b> : la collection de scènes "
                              "avec ses destinations, cues et layout du Simulator, et tous les médias qu'il "
                              "utilise."],
        ["Importer un show…", "Ajoute un show depuis un fichier .mdsshow et le charge ; ses médias vont dans son "
                              "dossier de show."],
        ["Importer un dossier de show…", "Ajoute un show depuis un dossier de show copié d'un autre ordinateur "
                                         "(voir plus bas) et le charge."],
        ["Importer dans ce show…", "Remplace le contenu du show chargé (scènes, destinations, cues, layout "
                                   "du Simulator) par un autre show de cet ordinateur, un fichier .mdsshow ou "
                                   "un dossier de show, en gardant son nom. Les médias sont copiés dans son "
                                   "dossier. Pour partir d'un show existant dans un nouveau show."],
        ["Ouvrir le dossier du show", "Ouvre le dossier du show chargé dans le gestionnaire de fichiers."],
    ], [38, 127])
    s += [P("Une simple collection de scènes OBS (venant d'OBS ou d'un autre logiciel) s'importe ou s'exporte avec "
            "le menu <b>Collection de scènes</b> d'OBS ; elle apparaît ensuite dans <b>Charger un show</b>.")]
    s += [P("Sauvegarde automatique et copies de secours", h2)]
    s += [P("Toutes les 5 minutes, s'il y a eu des changements, une copie de secours datée du show (.mdsshow) "
            "est écrite dans le sous-dossier <b>Autosave</b> du dossier du show. Elle ne contient pas les "
            "médias : elle utilise les fichiers du dossier Media. Quand la liste des médias change, une copie "
            "complète (médias compris) est aussi écrite, en arrière-plan. Le show enregistré n'est jamais "
            "touché. On garde les 10 dernières copies et les 2 dernières copies complètes.")]
    s += bullets([
        "<b>Show → Sauvegardes</b> liste les copies, de la plus récente à la plus ancienne (les complètes sont "
        "marquées). En choisir une l'importe comme un nouveau show nommé « &lt;show&gt; (date heure) » : le "
        "show ouvert n'est pas touché.",
        "<b>Show → Sauvegardes → Sauvegarde automatique…</b> la désactive ou change son intervalle (1 à 60 "
        "minutes) ; <b>Ouvrir le dossier Autosave</b> ouvre le dossier.",
        "Les trois imports de show du tableau ci-dessus sont dans <b>Show → Importer…</b>.",
    ])
    s += [P("Le dossier du show", h2)]
    s += [P("Chaque show a un dossier dans <b>Documents/Multidestination Studio/&lt;show&gt;</b>. Chaque fichier "
            "média ajouté au show (déposé dans le studio, choisi dans les propriétés d'une source, un stinger) est "
            "copié dans son sous-dossier <b>Media</b> et utilisé depuis là : le dossier contient tout ce dont le "
            "show a besoin. <b>Enregistrer le show</b> retire aussi du dossier les médias que le show n'utilise "
            "plus, et écrit <b>show.json</b>. Pour préparer un show chez vous et le jouer sur place, copiez tout "
            "le dossier et utilisez <b>Importer un dossier de show…</b> sur l'autre ordinateur.")]
    s += bullets([
        "Les pages web locales (source Navigateur) ne sont pas copiées, car elles ont souvent besoin de fichiers "
        "à côté d'elles.",
        "Le premier <b>Enregistrer le show</b> d'un show créé avec une version précédente copie tous ses médias "
        "dans le dossier : cela peut prendre du temps avec de grosses vidéos.",
    ])
    s += shot("Le menu Show.", 45, "show-menu.png")
    s += [P("Quand le show a changé, Multidestination Studio demande s'il faut l'enregistrer dans deux cas "
            "seulement : quand vous quittez OBS, et avant Nouveau show ou Charger un show. Fermer le studio ne "
            "demande jamais rien : vous pouvez le quitter et y revenir, les changements sont toujours là. "
            "<b>Enregistrer</b> enregistre dans le show chargé, <b>Ne pas enregistrer</b> garde le show tel qu'il "
            "était enregistré, <b>Annuler</b> revient en arrière (OBS reste ouvert). Ce qui est à l'antenne "
            "(scènes en Aperçu et en Programme) ne compte pas comme un changement.")]
    s += bullets([
        "En quittant OBS, la question précise que des changements ont été faits dans Multidestination Studio. "
        "Avec <b>Ne pas enregistrer</b>, les changements sont perdus, y compris dans la collection de scènes OBS "
        "du show : le show est la collection de scènes.",
        "Sans Multidestination Studio, ou quand le show n'a pas changé, OBS se ferme sans rien demander, comme "
        "d'habitude.",
        "OBS enregistre lui-même la collection de scènes pendant que vous travaillez. Avec <b>Ne pas "
        "enregistrer</b> avant de charger un autre show, Multidestination Studio remet aussitôt le fichier du "
        "show tel qu'il était enregistré.",
        "Changer de collection depuis le menu <b>Collection de scènes</b> d'OBS garde le comportement d'OBS : "
        "les changements sont enregistrés sans question. Si OBS s'arrête brutalement, les derniers changements "
        "sont dans le show.",
    ])
    s += [P("Raccourcis en un coup d'œil", h2)]
    s += table([
        ["Touche", "Action"],
        ["F11", "Plein écran oui / non"],
        ["Échap", "Quitter le studio ; dans une fenêtre de projection (après avoir cliqué dessus), fermer la "
                  "projection ; dans la vue live du MDS Simulator, revenir à la fenêtre"],
        ["Suppr", "Supprimer les scènes ou sources sélectionnées (avec confirmation)"],
        ["F2 (Entrée sous macOS)", "Renommer la scène, le dossier, la source ou le groupe sélectionné"],
        ["Ctrl+Z", "Annuler"],
        ["Espace", "GO : scène suivante d'une cue qui attend le GO, ou lancer la cue en Aperçu (cues activées)"],
        ["Ctrl+G / Ctrl+Maj+G", "Grouper les sources sélectionnées / Dégrouper"],
        ["Flèches", "Décaler la source ou la sortie sélectionnée"],
        ["Maj (en redimensionnant)", "Une source : proportions libres. Une sortie : l'inverse de son verrou de "
                                     "proportions"],
        ["Ctrl+clic (Cmd+clic) en Aperçu", "Sélectionner tout le groupe"],
        ["Ctrl (en déplaçant)", "Désactiver l'aimantation au centre"],
        ["Alt (sur une poignée)", "Rogner"],
    ], [45, 120])
    s += [P("Dépannage", h2)]
    s += table([
        ["Problème", "À vérifier"],
        ["Le bouton n'apparaît pas dans OBS", "Vérifiez qu'OBS est en 31.1 ou plus récent et réinstallez avec OBS "
                                              "fermé. Dans OBS, le journal en cours (menu Aide → Fichiers "
                                              "journaux) doit contenir des lignes commençant par "
                                              "[multidestination-studio]."],
        ["Windows bloque l'installeur", "L'installeur n'est pas signé. Dans SmartScreen, choisissez Informations "
                                        "complémentaires → Exécuter quand même ; dans Defender, autorisez le "
                                        "fichier depuis l'historique de protection."],
        ["Le studio a été réduit", "Cliquez sur son entrée dans la barre des tâches (le Dock sous macOS)."],
        ["Une destination reste vide", "Vérifiez que la scène sélectionnée la couvre et qu'elle n'est pas "
                                       "verrouillée."],
        ["Transition est grisé", "Un dossier de scènes est sélectionné : sélectionnez une scène."],
        ["Un changement de groupe n'est pas à l'antenne", "C'est voulu : il passe à l'antenne à la transition "
                                                          "suivante (chapitre 8)."],
        ["Ouvrir en plein écran est grisé", "Choisissez un écran de sortie dans les Paramètres de la destination, "
                                            "et vérifiez que l'écran est branché."],
        ["Pas de section Multidestination Studio dans Companion", "Le plus souvent, la connexion OBS utilise "
                                                                  "encore la version officielle : passez sa "
                                                                  "version de module en "
                                                                  "4.0.0-multidestination.5. Vérifiez ensuite "
                                                                  "qu'elle est verte et qu'OBS tourne avec le "
                                                                  "plugin."],
        ["Companion refuse le module", "Importez le fichier .tgz lui-même (pas un .zip) ; mettez Companion à "
                                       "jour."],
        ["L'interface n'est pas dans la bonne langue", "Configuration → Langue…, puis redémarrez OBS."],
    ], [52, 113])
    return s
