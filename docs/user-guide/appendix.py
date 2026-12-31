"""Appendix at the very end of the guide, in English, French and German: exploded views of the whole oven in the order of
its dismantling, its fasteners, and the list of its parts. The pictures are renderings of the owner's own 3D model of the
oven, drawn after the Gaggenau spare parts documentation (no page of it is copied here). Positions and numbers are those
of that documentation; the shapes of the small parts are generic."""
from pathlib import Path

from reportlab.lib import colors
from reportlab.lib.units import mm
from reportlab.lib.utils import ImageReader
from reportlab.platypus import Flowable, PageBreak, Paragraph, Spacer, Table

from exploded import POSITIONS, Exploded

HERE = Path(__file__).resolve().parent
ACCENT = colors.HexColor("#D9570F")
HAIRLINE = colors.HexColor("#D8D4CD")
ORDER = ["en", "fr", "de"]                  # languages of the appendix, and order of the texts below
TEXT = {
    "en": {
        "lang": "English", "name": "Appendix", "title": "Exploded views and parts",
        "intro": "The whole oven, in the order of its dismantling, to name a part and to find it; this is not a repair manual. "
                 "The numbers are the positions of the Gaggenau spare parts documentation, the letters are ours. Touch a label "
                 "to reach its line in the parts list; touch a number of the list to come back.",
        "warning": "Behind the front glass and the casing, parts carry mains voltage: opening the oven is work for a "
                   "qualified professional, with the power supply disconnected. Views 1 and 2: once the oven is "
                   "cold. Not to scale: small parts are enlarged, some places and shapes are indicative.",
        "parts": "Parts list", "columns": ("Pos.", "Part", "Gaggenau no."),
        "note": "* Position deduced from the drawing. – : not a Gaggenau part, or number unknown. Part numbers are given for "
                "information only: have the supplier confirm them for your oven (EB 838-120) before ordering."},
    "fr": {
        "lang": "Français", "name": "Annexe", "title": "Vues éclatées et pièces",
        "intro": "Le four entier, dans l'ordre de son démontage, pour nommer une pièce et la retrouver ; ce n'est pas un manuel "
                 "de réparation. Les numéros sont les repères de la documentation Gaggenau des pièces détachées, les lettres sont "
                 "les nôtres. Touchez une étiquette pour atteindre sa ligne dans la liste, un numéro de la liste pour revenir.",
        "warning": "Derrière la vitre du bandeau et l'enveloppe, des pièces sont sous tension "
                   "secteur : confiez l'ouverture du four à un professionnel qualifié, alimentation coupée. Vues 1 et 2 : une fois le "
                   "four froid. Dessins sans échelle : les petites pièces sont agrandies, certaines places et formes sont indicatives.",
        "parts": "Liste des pièces", "columns": ("Rep.", "Pièce", "N° Gaggenau"),
        "note": "* Repère déduit du dessin. – : pièce hors Gaggenau, ou numéro inconnu. Les numéros sont donnés à titre "
                "indicatif : faites-les confirmer par le fournisseur pour votre four (EB 838-120) avant toute commande."},
    "de": {
        "lang": "Deutsch", "name": "Anhang", "title": "Explosionszeichnungen und Teile",
        "intro": "Der ganze Ofen in der Reihenfolge seiner Demontage, um ein Teil zu benennen und zu finden; dies ist keine "
                 "Reparaturanleitung. Die Nummern sind die Positionen der Gaggenau-Ersatzteilunterlagen, die Buchstaben sind "
                 "unsere. Ein Etikett führt zu seiner Zeile in der Teileliste, eine Nummer der Liste wieder zurück.",
        "warning": "Hinter dem Glas der Blende und dem Gehäuse stehen Teile unter Netzspannung. "
                   "Das Öffnen ist Sache einer qualifizierten Fachkraft, bei abgeschalteter Stromversorgung. Ansichten 1 und 2: bei "
                   "kaltem Ofen. Nicht maßstäblich: Kleinteile sind vergrößert, manche Orte und Formen nur ungefähr.",
        "parts": "Teileliste", "columns": ("Pos.", "Teil", "Gaggenau-Nr."),
        "note": "* Position aus der Zeichnung abgeleitet. – : kein Gaggenau-Teil oder Nummer unbekannt. Die Nummern dienen nur zur "
                "Information: Lassen Sie sie vor einer Bestellung vom Lieferanten für Ihren Ofen (EB 838-120) bestätigen."},
}

# Callouts of each picture: position, x and y from 0 to 1 from its top left corner
MARKS = {
    "front": [
        ("1 · 2", 0.53, 0.061), ("160", 0.562, 0.165), ("101*", 0.45, 0.225), ("133", 0.4, 0.305),
        ("B", 0.629, 0.316), ("163", 0.694, 0.338), ("172", 0.431, 0.403), ("19", 0.199, 0.334), ("24", 0.109, 0.68),
        ("132", 0.36, 0.6), ("13", 0.332, 0.808), ("107", 0.42, 0.55), ("A", 0.72, 0.49), ("30", 0.82, 0.44),
        ("15", 0.95, 0.43), ("159", 0.86, 0.543), ("130 · 131", 0.84, 0.72), ("138", 0.972, 0.688),
        ("141", 0.56, 0.632), ("139", 0.545, 0.7), ("165", 0.637, 0.944), ("145", 0.81, 0.917)],
    "rear": [
        ("1 · 2", 0.536, 0.055), ("160", 0.495, 0.231), ("101*", 0.62, 0.22), ("133", 0.6, 0.3), ("B", 0.453, 0.175),
        ("30", 0.273, 0.26), ("176", 0.33, 0.4), ("159", 0.236, 0.4), ("14", 0.489, 0.4), ("24", 0.108, 0.697),
        ("132", 0.76, 0.52), ("107", 0.56, 0.58), ("172", 0.665, 0.525), ("147", 0.64, 0.655), ("127", 0.725, 0.688)],
    "heating": [
        ("172", 0.314, 0.18), ("172", 0.328, 0.68), ("152", 0.73, 0.158), ("125", 0.314, 0.495),
        ("105", 0.608, 0.577), ("106", 0.651, 0.436), ("140", 0.651, 0.62), ("141", 0.687, 0.561),
        ("139", 0.644, 0.772), ("139", 0.659, 0.354), ("147", 0.177, 0.457), ("127", 0.055, 0.436),
        ("18", 0.587, 0.213), ("14", 0.594, 0.05), ("124", 0.644, 0.876)],
    "door": [
        ("159", 0.157, 0.223), ("138", 0.952, 0.34), ("145", 0.534, 0.868), ("164", 0.069, 0.093),
        ("165", 0.105, 0.88), ("130 · 131", 0.539, 0.416), ("155", 0.291, 0.551), ("156", 0.606, 0.821),
        ("158", 0.198, 0.334)],
    "inside": [
        ("163", 0.278, 0.082), ("159", 0.616, 0.429), ("144", 0.684, 0.908), ("179", 0.03, 0.366),
        ("128", 0.177, 0.35), ("164", 0.881, 0.171), ("162658", 0.92, 0.845), ("165", 0.83, 0.898),
        ("176", 0.616, 0.408), ("143*", 0.701, 0.213), ("129", 0.458, 0.756), ("157", 0.943, 0.129),
        ("166", 0.875, 0.071), ("167", 0.83, 0.945), ("168", 0.182, 0.44), ("169", 0.92, 0.972), ("171", 0.881, 0.008)],
    "panel": [
        ("163", 0.424, 0.224), ("30", 0.399, 0.576), ("15", 0.955, 0.658), ("B", 0.24, 0.257), ("6", 0.022, 0.716),
        ("6", 0.796, 0.421), ("26 · 27", 0.441, 0.396), ("26 · 27", 0.441, 0.83), ("16", 0.712, 0.544),
        ("17", 0.554, 0.199), ("25", 0.746, 0.519), ("23", 0.817, 0.56), ("29", 0.846, 0.584), ("7", 0.846, 0.683),
        ("10", 0.562, 0.781), ("11", 0.47, 0.871), ("120", 0.085, 0.388), ("121", 0.052, 0.511), ("20", 0.587, 0.052),
        ("21", 0.503, 0.093), ("A", 0.24, 0.65)],
    "casing": [
        ("1 · 2", 0.494, 0.063), ("24", 0.112, 0.575), ("19", 0.276, 0.319), ("13", 0.42, 0.742), ("12", 0.965, 0.57),
        ("160", 0.539, 0.208), ("3", 0.484, 0.492), ("4 · 5", 0.216, 0.291), ("9", 0.38, 0.792), ("146", 0.316, 0.731),
        ("170", 0.44, 0.647), ("175", 0.608, 0.375), ("177", 0.688, 0.909), ("180", 0.554, 0.23), ("181", 0.564, 0.43),
        ("182", 0.732, 0.286), ("183", 0.241, 0.28), ("102", 0.479, 0.308), ("110", 0.519, 0.703),
        ("103", 0.554, 0.542), ("150", 0.395, 0.325), ("184", 0.459, 0.519), ("108", 0.668, 0.82)],
    "insulation": [
        ("133", 0.48, 0.238), ("132*", 0.537, 0.787), ("132", 0.667, 0.543), ("135 · 136", 0.256, 0.668),
        ("101*", 0.485, 0.097), ("107", 0.506, 0.488), ("116 · 117", 0.725, 0.271)],
    "hotair": [
        ("172", 0.509, 0.091), ("172", 0.504, 0.92), ("147", 0.498, 0.646), ("127", 0.095, 0.821),
        ("161", 0.7, 0.463), ("109", 0.42, 0.716), ("115", 0.302, 0.583), ("173", 0.694, 0.948), ("149", 0.863, 0.126),
        ("111", 0.605, 0.435), ("112", 0.465, 0.379), ("113", 0.599, 0.66), ("114", 0.465, 0.59),
        ("123", 0.442, 0.238), ("148", 0.734, 0.133), ("174", 0.302, 0.66), ("178", 0.369, 0.042),
        ("119", 0.543, 0.428)],
    "muffle": [
        ("172", 0.158, 0.106), ("172", 0.147, 0.645), ("160", 0.544, 0.169), ("107", 0.456, 0.563),
        ("18", 0.328, 0.184), ("14", 0.328, 0.043), ("159", 0.631, 0.698), ("161", 0.122, 0.378),
        ("173", 0.328, 0.771), ("110", 0.364, 0.863), ("116", 0.647, 0.8), ("117", 0.672, 0.47), ("142", 0.199, 0.703),
        ("118", 0.24, 0.16), ("126", 0.194, 0.121), ("154", 0.477, 0.31), ("151", 0.477, 0.247), ("153", 0.477, 0.179)],
}
# Views, two of the whole oven then the steps of the dismantling: picture (exploded_*.jpg, "draw:" = drawing of
# exploded.py, "tiles" = fasteners), width in mm, titles, notes. "+" = same page as the view before
VIEWS = [
    ("front", 128, ("Whole oven, front", "Four entier, de face", "Ganzer Ofen, von vorn"), None),
    ("rear", 136, ("Whole oven, rear", "Four entier, de dos", "Ganzer Ofen, von hinten"), (
        "The back wall, its insulation and its galvanized sheet are not shown, so that the hot-air fan and its ring heating "
        "element can be seen.",
        "La paroi arrière, son isolation et sa tôle galvanisée ne sont pas représentées, pour laisser voir la turbine et sa "
        "résistance circulaire.",
        "Rückwand, Isolierung und verzinktes Blech sind nicht dargestellt, damit Gebläse und Ringheizkörper sichtbar sind.")),
    ("draw:cavity", 0, ("1. Inside of the oven", "1. Intérieur du four", "1. Innenraum"), (
        "Simplified drawing: what can be taken out by hand, once the oven is cold.",
        "Dessin simplifié : ce qui s'enlève à la main, une fois le four froid.",
        "Vereinfachte Zeichnung: was sich bei kaltem Ofen von Hand herausnehmen lässt.")),
    ("heating", 122, ("2. Heating elements and accessories", "2. Résistances et accessoires", "2. Heizkörper und Zubehör"), (
        "The cavity is not shown. The removable heating element is drawn in its two places; the oven has only one. Bottom heat "
        "or grill, it is the same part.",
        "Le moufle n'est pas représenté. La résistance amovible est dessinée à ses deux places ; le four n'en a qu'une. Sole ou "
        "gril, c'est la même pièce.",
        "Die Muffel ist nicht dargestellt. Der herausnehmbare Heizkörper ist an seinen beiden Plätzen gezeichnet; der Ofen hat nur "
        "einen. Ob Unterhitze oder Grill, es ist dasselbe Teil.")),
    ("door", 136, ("3. Door, outside", "3. Porte, côté extérieur", "3. Tür, außen"), None),
    ("inside", 136, ("4. Door, inside", "4. Porte, côté intérieur", "4. Tür, innen"), (
        "Seen from the cavity: hinges, gasket, catch, and the small parts of their fixings.",
        "Vue depuis le moufle : charnières, joint, fermeture et petites pièces de fixation.",
        "Vom Garraum aus gesehen: Scharniere, Dichtung, Verschluss und Kleinteile der Befestigung.")),
    ("panel", 136, ("5. Control panel", "5. Bandeau de commande", "5. Bedienblende"), None),
    ("+draw:panel", 0, ("Touch control, behind the front glass", "Commande tactile, derrière la vitre",
                        "Touch-Steuerung, hinter dem Glas"), (
        "Simplified drawing. The touch screen fills the window of the original timer and is bonded behind the 3 mm glass.",
        "Dessin simplifié. L'écran tactile occupe toute la fenêtre de l'horloge d'origine, collé derrière la vitre de 3 mm.",
        "Vereinfachte Zeichnung. Der Touchscreen füllt das Fenster der ursprünglichen Uhr und ist hinter das 3-mm-Glas geklebt.")),
    ("casing", 136, ("6. Casing", "6. Enveloppe", "6. Gehäuse"), (
        "Outer sheets, rails, brackets and mains connection, without the cavity nor its insulation.",
        "Tôles extérieures, rails, équerres et raccordement au secteur, sans le moufle ni son isolation.",
        "Außenbleche, Leisten, Winkel und Netzanschluss, ohne Muffel und Isolierung.")),
    ("insulation", 132, ("7. Insulation", "7. Isolation", "7. Isolierung"), (
        "Seen from the rear: rock wool mats around the cavity, then galvanized sheets.",
        "Vue de dos : nattes de laine de roche autour du moufle, puis tôles galvanisées.",
        "Von hinten gesehen: Steinwollmatten um die Muffel, dann verzinkte Bleche.")),
    ("hotair", 136, ("8. Hot air, rear of the cavity", "8. Air pulsé, arrière du moufle", "8. Heißluft, Rückseite der Muffel"), (
        "Seen from the rear: back wall of the cavity, ring heating element, fan, and the small parts around them.",
        "Vue de dos : paroi arrière du moufle, résistance circulaire, turbine et petites pièces qui les entourent.",
        "Von hinten gesehen: Rückwand der Muffel, Ringheizkörper, Gebläse und die Kleinteile darum herum.")),
    ("muffle", 134, ("9. Cavity", "9. Moufle", "9. Backmuffel"), (
        "The bare cavity with its sealing strips, its sockets (gasket 118, flange 126), its lamp taken apart and its thermostat.",
        "Le moufle nu, avec ses bandes d'étanchéité, ses prises (joint 118, bride 126), sa lampe démontée et son thermostat.",
        "Die leere Muffel mit Dichtbändern, Steckdosen (Dichtung 118, Flansch 126), zerlegter Lampe und Thermostat.")),
    ("tiles", 0, ("10. Fasteners and small parts", "10. Visserie et petites pièces", "10. Befestigungs- und Kleinteile"), (
        "Generic shapes, each enlarged to the same size: compare with your own part before ordering. Under the name, the views "
        "where the part is used.",
        "Formes génériques, toutes agrandies à la même taille : comparez avec votre pièce avant de commander. Sous le nom, les "
        "vues où la pièce est utilisée.",
        "Allgemeine Formen, alle auf dieselbe Größe gebracht: Vergleichen Sie vor dem Bestellen mit Ihrem Teil. Unter dem Namen "
        "stehen die Ansichten, in denen das Teil vorkommt.")),
]
SEE = ("view", "vue", "Ansicht")
# exploded_fasteners.jpg: parts from left to right, then downwards, TILE_COLS a row
TILES = ["7", "10", "123", "111 – 114", "128", "129", "169", "157", "168", "C", "171", "23", "166", "167", "29", "118", "119",
         "150", "109", "174", "148", "4 · 5", "115", "173", "126", "180 – 183", "184", "120"]
TILE_COLS, TILE_ROWS = 6, 5

# Names of the legends where they differ from the parts list, in the order of ORDER
NAMES = {
    "A": ("Touch screen, in place of the timer", "Écran tactile, à la place de l'horloge",
        "Touchscreen, anstelle der Uhr"),
    "B": ("Relay and probe boards", "Cartes relais et sonde", "Relais- und Fühlerplatinen"),
    "1 · 2": ("Cover sheets of the casing", "Tôles de recouvrement", "Abdeckbleche des Gehäuses"),
    "4 · 5": ("Distance pieces", "Entretoises", "Distanzstücke"),
    "6": ("End pieces", "Embouts", "Endstücke"),
    "18": ("Thermostat: its bulb in the cavity", "Thermostat : son bulbe dans le moufle",
        "Thermostat: sein Fühler im Garraum"),
    "26 · 27": ("Decorative strips", "Baguettes décoratives", "Zierleisten"),
    "30": ("Control panel, with its 3 mm glass", "Bandeau, avec sa vitre de 3 mm", "Bedienblende mit 3-mm-Glas"),
    "101*": ("Galvanized cover sheet", "Tôle galvanisée", "Verzinktes Blech"),
    "107": ("Oven cavity", "Moufle", "Backmuffel"),
    "116 · 117": ("Sealing strips", "Bandes d'étanchéité", "Dichtbänder"),
    "130 · 131": ("Glass door", "Porte vitrée", "Glastür"),
    "132": ("Insulation, sides", "Isolation des côtés", "Isolierung, Seiten"),
    "132*": ("Insulation, bottom", "Isolation du dessous", "Isolierung, unten"),
    "133": ("Insulation, top", "Isolation du dessus", "Isolierung, oben"),
    "135 · 136": ("Insulation, rear", "Isolation arrière", "Isolierung, hinten"),
    "143*": ("Hinge reinforcement plate, upper", "Renfort de charnière, supérieur", "Scharnierverstärkung oben"),
    "139": ("Removable heating element, 2500 W: above = grill, below = bottom heat",
        "Résistance amovible, 2500 W : en haut = gril, en bas = sole",
        "Herausnehmbarer Heizkörper, 2500 W: oben = Grill, unten = Unterhitze"),
    "152": ("Oven lamp", "Lampe du four", "Backofenlampe"),
    "160": ("Thermal protector", "Protecteur thermique", "Thermoschutz"),
    "172": ("Sockets of the heating element: top = grill, bottom = bottom heat",
        "Prises de la résistance : haut = gril, bas = sole",
        "Steckdosen des Heizkörpers: oben = Grill, unten = Unterhitze"),
    "176": ("Door filling sheet", "Tôle de remplissage de porte", "Türfüllblech"),
    "138": ("Door handle", "Poignée de porte", "Türgriff"),
    "141": ("Rack", "Grille", "Rost"),
    "159": ("Door gasket", "Joint de porte", "Türdichtung"),
    "111 – 114": ("Threaded studs", "Goujons", "Gewindebolzen"),
    "180 – 183": ("Brackets", "Équerres", "Winkel"),
}

PER_PAGE = 76                               # parts on a page of the list, in two columns
# Position, names in the order of ORDER, Gaggenau number
PARTS_LIST = [
    ("1", "Cover sheet", "Tôle de recouvrement", "Abdeckblech", "292267"),
    ("2", "Cover sheet", "Tôle de recouvrement", "Abdeckblech", "292260"),
    ("3", "Connecting panel", "Cache de raccordement", "Anschlussabdeckung", "291984"),
    ("4", "Distance piece", "Entretoise", "Distanzstück", "321158"),
    ("5", "Distance piece", "Entretoise", "Distanzstück", "156554"),
    ("6", "End piece (black / white)", "Embout (noir / blanc)", "Endstück (schwarz / weiß)", "156824 / 097993"),
    ("7", "Spring", "Ressort", "Feder", "320849"),
    ("9", "Fixing sheet", "Tôle de fixation", "Befestigungsblech", "320962"),
    ("10", "Retaining spring", "Ressort de maintien", "Haltefeder", "156756"),
    ("11", "Holder", "Support", "Halter", "156959"),
    ("12", "Fixing rail, right (black / white)", "Rail de fixation droit (noir / blanc)",
     "Befestigungsleiste rechts (schwarz / weiß)", "292221 / 290947"),
    ("13", "Fixing rail, left (black / white)", "Rail de fixation gauche (noir / blanc)",
     "Befestigungsleiste links (schwarz / weiß)", "292222 / 290948"),
    ("14", "Insulating hose of the thermostat capillary", "Gaine isolante du capillaire du thermostat",
     "Isolierschlauch des Thermostat-Kapillarrohrs", "323739"),
    ("15", "Knob (black / white)", "Bouton (noir / blanc)", "Knebel (schwarz / weiß)", "157252 / 157253"),
    ("16", "Signal light", "Voyant lumineux", "Kontrolllampe", "156532"),
    ("17", "Signal light", "Voyant lumineux", "Kontrolllampe", "156506"),
    ("18", "Thermostat", "Thermostat", "Thermostat", "097798"),
    ("19", "Back wall of the casing", "Paroi arrière de l'enveloppe", "Rückwand des Gehäuses", "211338"),
    ("20", "Switch", "Commutateur", "Schalter", "156615"),
    ("21", "Switch holder", "Support de commutateur", "Schalterhalter", "292282"),
    ("22", "Timer, replaced by the touch screen (A)", "Horloge, remplacée par l'écran tactile (A)",
     "Uhr, ersetzt durch den Touchscreen (A)", "097905"),
    ("22a", "Timer knobs, white (×2), removed with the timer", "Boutons blancs de l'horloge (×2), retirés avec elle",
     "Weiße Knöpfe der Uhr (×2), mit ihr entfernt", "322588"),
    ("23", "Washer", "Rondelle", "Scheibe", "156781"),
    ("24", "Side wall of the casing", "Paroi latérale de l'enveloppe", "Seitenwand des Gehäuses", "291922"),
    ("25", "Graduated dial", "Cadran gradué", "Skalenscheibe", "156898"),
    ("26", "Decorative strip", "Baguette décorative", "Zierleiste", "290811"),
    ("27", "Decorative strip", "Baguette décorative", "Zierleiste", "290809"),
    ("29", "Knob gasket (-110)", "Joint de bouton (-110)", "Knebeldichtung (-110)", "320119"),
    ("30", "Control panel, complete", "Bandeau de commande complet", "Bedienblende komplett", "290879"),
    ("101", "Cover sheet", "Tôle de recouvrement", "Abdeckblech", "291874"),
    ("102", "Cover sheet", "Tôle de recouvrement", "Abdeckblech", "097766"),
    ("103", "Connecting terminal", "Borne de raccordement", "Anschlussklemme", "210669"),
    ("105", "Side frame (rack guides)", "Gradins latéraux", "Seitengitter", "291911"),
    ("106", "Baking tray", "Plaque à pâtisserie", "Backblech", "291035"),
    ("107", "Oven cavity (muffle)", "Moufle (cavité)", "Backmuffel (Garraum)", "233258"),
    ("108", "Ventilation grid", "Grille de ventilation", "Lüftungsgitter", "290799"),
    ("109", "Blind plug (unused socket)", "Bouchon (prise inutilisée)", "Stopfen (unbenutzte Steckdose)", "155739"),
    ("110", "Bottom sheet", "Tôle de fond", "Bodenblech", "211477"),
    ("111", "Threaded stud", "Goujon", "Gewindebolzen", "321241"),
    ("112", "Threaded stud", "Goujon", "Gewindebolzen", "320714"),
    ("113", "Threaded stud", "Goujon", "Gewindebolzen", "320814"),
    ("114", "Threaded stud", "Goujon", "Gewindebolzen", "321243"),
    ("115", "Jumper", "Pontet", "Brücke", "321194"),
    ("116", "Sealing strip", "Bande d'étanchéité", "Dichtband", "156560"),
    ("117", "Sealing strip", "Bande d'étanchéité", "Dichtband", "155807"),
    ("118", "Gasket of the sockets 172", "Joint des prises 172", "Dichtung der Steckdosen 172", "321231"),
    ("119", "Gasket of the heating element 147", "Joint de la résistance 147", "Dichtung des Heizkörpers 147",
     "155791"),
    ("120", "Diode", "Diode", "Diode", "155684"),
    ("121", "Diode holder", "Support de diode", "Diodenhalter", "320681"),
    ("123", "Spring", "Ressort", "Feder", "155751"),
    ("124", "Grease tray", "Bac récupérateur de graisse", "Fettauffangschale", "210853"),
    ("125", "Grease filter", "Filtre à graisse", "Fettfilter", "291304 → 00097237"),
    ("126", "Flange of the sockets 172", "Bride des prises 172", "Flansch der Steckdosen 172", "156828"),
    ("127", "Hot-air fan with motor", "Turbine et son moteur", "Heißluftgebläse mit Motor", "098431"),
    ("128", "Door catch pin", "Pion de fermeture de porte", "Schließbolzen der Tür", "321197"),
    ("129", "Set screw", "Vis sans tête", "Gewindestift", "320813"),
    ("130", "Door glass", "Vitre de porte", "Türscheibe", "211431"),
    ("131", "Door glass, inner", "Vitre de porte, intérieure", "Türscheibe, innen", "211411"),
    ("132", "Rock wool mat", "Natte de laine de roche", "Steinwollmatte", "292734"),
    ("133", "Rock wool mat", "Natte de laine de roche", "Steinwollmatte", "292737"),
    ("135", "Rock wool mat", "Natte de laine de roche", "Steinwollmatte", "292872"),
    ("136", "Rock wool mat", "Natte de laine de roche", "Steinwollmatte", "292873"),
    ("138", "Door handle, white", "Poignée de porte, blanche", "Türgriff, weiß", "291236"),
    ("139", "Removable heating element, 2500 W", "Résistance amovible, 2500 W", "Herausnehmbarer Heizkörper, 2500 W",
     "291957"),
    ("140", "Grill pan", "Lèchefrite", "Fettpfanne", "291071"),
    ("141", "Rack, 430 × 328 mm", "Grille, 430 × 328 mm", "Rost, 430 × 328 mm", "292352"),
    ("142", "Fixing sheet", "Tôle de fixation", "Befestigungsblech", "320847"),
    ("143", "Hinge reinforcement plate, upper *", "Renfort de charnière, supérieur *", "Scharnierverstärkung oben *",
     "098194"),
    ("144", "Hinge reinforcement plate, lower", "Renfort de charnière, inférieur", "Scharnierverstärkung unten",
     "098195"),
    ("145", "Lower door strip", "Réglette inférieure de porte", "Untere Türleiste", "291147"),
    ("146", "Fixing rail (black / white)", "Rail de fixation (noir / blanc)", "Befestigungsleiste (schwarz / weiß)",
     "291149 / 291150"),
    ("147", "Ring heating element, 2200 W", "Résistance circulaire, 2200 W", "Ringheizkörper, 2200 W", "097860"),
    ("148", "Cap", "Capuchon", "Kappe", "321201"),
    ("149", "Terminal connector, 2 poles", "Bornier 2 pôles", "Klemme, 2-polig", "156318"),
    ("150", "Grommet", "Passe-câble", "Kabeldurchführung", "156455"),
    ("151", "Bulb of the oven lamp", "Ampoule de la lampe", "Glühlampe", "156502"),
    ("152", "Oven lamp, complete (glass, socket, bulb)", "Lampe complète (verre, douille, ampoule)",
     "Backofenlampe komplett (Glas, Fassung, Glühlampe)", "156947 (BSH 00650242)"),
    ("153", "Lamp socket", "Douille de lampe", "Lampenfassung", "157451"),
    ("154", "Lamp glass", "Verre de lampe", "Lampenglas", "157440"),
    ("155", "Strip", "Baguette", "Leiste", "292484"),
    ("156", "Strip", "Baguette", "Leiste", "292486"),
    ("157", "Nut", "Écrou", "Mutter", "155787"),
    ("158", "Gasket", "Joint profilé", "Profildichtung", "097812"),
    ("159", "Door gasket (side / all around)", "Joint de porte (latéral / périphérique)",
     "Türdichtung (seitlich / umlaufend)", "211371 / 097817"),
    ("160", "Thermal protector (100 °C green / 65 °C)", "Protecteur thermique (100 °C vert / 65 °C)",
     "Thermoschutz (100 °C grün / 65 °C)", "156408 / 322686"),
    ("161", "Back wall of the cavity, complete", "Paroi arrière du moufle, complète",
     "Rückwand der Muffel, komplett", "210966"),
    ("162", "Rear panel", "Tôle arrière", "Rückblech", "211336"),
    ("163", "Door safety switch", "Interrupteur de sécurité de porte", "Türsicherheitsschalter", "157185"),
    ("164", "Door hinge, upper", "Charnière de porte, supérieure", "Türscharnier oben", "097154"),
    ("165", "Door hinge, lower", "Charnière de porte, inférieure", "Türscharnier unten", "155553"),
    ("166", "Washer", "Rondelle", "Scheibe", "321239"),
    ("167", "Washer", "Rondelle", "Scheibe", "321271"),
    ("168", "Snap-in nut", "Écrou à clipser", "Klemmmutter", "321169"),
    ("169", "Screw", "Vis", "Schraube", "155398"),
    ("170", "Side panel", "Tôle latérale", "Seitenblech", "290806"),
    ("171", "Securing ring", "Circlip", "Sicherungsring", "321195"),
    ("172", "Socket of the removable heating element", "Prise de la résistance amovible",
     "Steckdose des herausnehmbaren Heizkörpers", "156830"),
    ("173", "Plug", "Fiche", "Stecker", "321269"),
    ("174", "Stopper", "Bouchon", "Stopfen", "321152"),
    ("175", "Dividing sheet", "Tôle de séparation", "Trennblech", "291969"),
    ("176", "Door filling sheet (gasket 159 side / all around)",
     "Tôle de remplissage de porte (joint 159 latéral / périphérique)",
     "Türfüllblech (Dichtung 159 seitlich / umlaufend)", "210755 / 210756"),
    ("177", "Base", "Embase", "Sockel", "518270"),
    ("178", "Connector", "Raccord", "Verbinder", "155770"),
    ("179", "Door catch", "Fermeture de porte", "Türverschluss", "155633"),
    ("180", "Bracket", "Équerre", "Winkel", "156364"),
    ("181", "Bracket", "Équerre", "Winkel", "320689"),
    ("182", "Bracket", "Équerre", "Winkel", "321680"),
    ("183", "Bracket", "Équerre", "Winkel", "323216"),
    ("184", "Cable strain relief", "Serre-câble", "Zugentlastung", "156380"),
    ("–", "Door, complete", "Porte complète", "Tür komplett", "210629"),
    ("–", "Insulation, complete", "Isolation complète", "Isolierung komplett", "291548"),
    ("162658", "Hinge spacer, brass", "Entretoise de charnière, laiton", "Scharnier-Distanzstück, Messing", "00162658"),
    ("A", "Touch screen of the control, in place of the timer 22",
     "Écran tactile de la commande, à la place de l'horloge 22", "Touchscreen der Steuerung, anstelle der Uhr 22", "–"),
    ("B", "Relay and probe boards of the control", "Cartes relais et sonde de la commande",
     "Relais- und Fühlerplatinen der Steuerung", "–"),
    ("C", "Knurled nut of the side frame (×2)", "Écrou moleté des gradins (×2)",
     "Rändelmutter des Seitengitters (×2)", "–"),
    ("D", "Catalytic side panel (×2)", "Plaque latérale catalytique (×2)", "Katalytische Seitenplatte (×2)", "–"),
]


def part_key(lang: str, pos: str) -> str:
    """Bookmark of the line of a part in the list, from a label such as "130 · 131" or "101*" (the first one)"""
    return f"{lang}_part_" + pos.split(" ")[0].rstrip("*")


def name(lang: str, pos: str) -> str:
    """Name of a label in a legend"""
    if pos in NAMES:
        return NAMES[pos][ORDER.index(lang)]
    return next(row[1 + ORDER.index(lang)] for row in PARTS_LIST if row[0] == pos.rstrip("*"))


def single(pos: str) -> list:
    """Positions of a label: "130 · 131", "111 – 114" (from, to), "101*" """
    if " – " in pos:
        first, last = pos.split(" – ")
        return [str(n) for n in range(int(first), int(last) + 1)]
    return pos.rstrip("*").split(" · ")


class Callouts(Flowable):
    """Picture with its positions on both sides, each joined to its part by a thin line."""

    SIDE, ROW = 17 * mm, 6.4 * mm

    def __init__(self, picture: str, marks: list, pic_w: float, lang: str):
        super().__init__()
        self.picture, self.marks, self.pic_w, self.lang = str(HERE / picture), marks, pic_w, lang
        w, h = ImageReader(self.picture).getSize()
        self.pic_h = pic_w * h / w

    def wrap(self, avail_w, _avail_h):
        self.width = avail_w
        return avail_w, self.pic_h

    def column(self, marks: list) -> list:
        """Heights of the labels of one side: as close as possible to their parts, never one over another"""
        ys = []
        for *_, y in marks:
            ys.append(min(self.pic_h * (1 - y), ys[-1] - self.ROW if ys else self.pic_h - self.ROW / 2))
        low = self.ROW / 2
        for i in range(len(ys) - 1, -1, -1):
            ys[i] = max(ys[i], low)
            low = ys[i] + self.ROW
        return ys

    def draw(self):
        c = self.canv
        left = (self.width - self.pic_w) / 2
        c.drawImage(self.picture, left, 0, self.pic_w, self.pic_h)
        order = sorted(self.marks, key=lambda m: m[1])
        half = len(order) // 2
        for marks, x, inner in ((order[:half], 0, 1), (order[half:], self.width - self.SIDE, 0)):
            marks = sorted(marks, key=lambda m: m[2])
            for (pos, px, py), y in zip(marks, self.column(marks)):
                w = max(9 * mm, c.stringWidth(pos, "Body-Bold", 8.5) + 3.4 * mm)
                bx = x if inner else self.width - w
                to = (left + px * self.pic_w, self.pic_h * (1 - py))
                c.setStrokeColor(ACCENT)
                c.setLineWidth(0.6)
                c.line(bx + w if inner else bx, y, *to)
                c.setFillColor(colors.white)
                c.circle(*to, 1 * mm, stroke=0, fill=1)
                c.setFillColor(ACCENT)
                c.circle(*to, 0.7 * mm, stroke=0, fill=1)
                c.roundRect(bx, y - 2.5 * mm, w, 5 * mm, 2.5 * mm, stroke=0, fill=1)
                c.setFillColor(colors.white)
                c.setFont("Body-Bold", 8.5)
                c.drawCentredString(bx + w / 2, y - 3, pos)
                c.linkRect("", part_key(self.lang, pos), (bx, y - 3 * mm, bx + w, y + 3 * mm), relative=1, thickness=0)


class Fasteners(Flowable):
    """The small parts one by one: picture, label linked to the parts list, name, views that show it."""

    PICTURE, TEXT_H = str(HERE / "exploded_fasteners.jpg"), 16 * mm

    def __init__(self, lang: str, style, used: dict):
        """used: position -> numbers of the views"""
        super().__init__()
        self.lang, self.style, self.used = lang, style, used

    def wrap(self, avail_w, _avail_h):
        self.width, self.cell = avail_w, avail_w / TILE_COLS
        self.height = TILE_ROWS * (self.cell * 0.86 + self.TEXT_H)
        return self.width, self.height

    def draw(self):
        c, w = self.canv, self.cell
        h = w * 0.86                                 # the cells of the picture are square, with a margin
        for n, pos in enumerate(TILES):
            col, row = n % TILE_COLS, n // TILE_COLS
            x, y = col * w, self.height - row * (h + self.TEXT_H) - h
            c.saveState()
            clip = c.beginPath()
            clip.rect(x, y, w, h)
            c.clipPath(clip, stroke=0)
            c.drawImage(self.PICTURE, x - col * w, y - (w - h) / 2 - (TILE_ROWS - 1 - row) * w, TILE_COLS * w, TILE_ROWS * w)
            c.restoreState()
            pill = max(9 * mm, c.stringWidth(pos, "Body-Bold", 8.5) + 3.4 * mm)
            c.setFillColor(ACCENT)
            c.roundRect(x + (w - pill) / 2, y - 5 * mm, pill, 5 * mm, 2.5 * mm, stroke=0, fill=1)
            c.setFillColor(colors.white)
            c.setFont("Body-Bold", 8.5)
            c.drawCentredString(x + w / 2, y - 2.5 * mm - 3, pos)
            c.linkRect("", part_key(self.lang, pos), (x, y - 6 * mm, x + w, y + h), relative=1, thickness=0)
            views = ", ".join(str(v) for v in sorted({v for p in single(pos) for v in self.used.get(p, [])}))
            see = f'<br/><font color="#8A857C">{SEE[ORDER.index(self.lang)]} {views}</font>' if views else ""
            text = Paragraph(name(self.lang, pos) + see, self.style)
            _, text_h = text.wrap(w - 1.5 * mm, self.TEXT_H)
            text.drawOn(c, x + 0.75 * mm, y - 5.6 * mm - text_h)


def columns(cells: list, count: int, width: float) -> Table:
    """Cells laid out in columns, read downwards"""
    rows = -(-len(cells) // count)
    cells = cells + [""] * (rows * count - len(cells))
    return Table([[cells[c * rows + r] for c in range(count)] for r in range(rows)], colWidths=[width / count] * count,
                 style=[("LEFTPADDING", (0, 0), (-1, -1), 0), ("RIGHTPADDING", (0, 0), (-1, -1), 4 * mm),
                        ("TOPPADDING", (0, 0), (-1, -1), 0.6), ("BOTTOMPADDING", (0, 0), (-1, -1), 0.6),
                        ("VALIGN", (0, 0), (-1, -1), "TOP")])


def key(lang: str, positions, style) -> list:
    """Legend of a view, each line linked to the parts list"""
    number = lambda p: (not p[0].isalpha(), int("".join(ch for ch in p.split(" ")[0] if ch.isdigit()) or 0), p)
    return [Paragraph(f'<a href="#{part_key(lang, p)}"><font name="Body-Bold" color="#D9570F">{p}</font>&nbsp;&nbsp;{name(lang, p)}</a>', style)
            for p in sorted(set(positions), key=number)]


def pages(lang: str, st: dict, width: float, heading, shot: str) -> list:
    """heading(text, key): chapter title with its bookmark; shot: picture on the touch screen of the drawing"""
    t, i = TEXT[lang], ORDER.index(lang)
    small = st["cell"].clone("part", fontSize=7.8, leading=9.6)
    head = st["cell"].clone("part_h", fontName="Body-Bold", fontSize=7.8, leading=9.6, textColor=ACCENT)
    s = [Spacer(1, 2 * mm), Paragraph(t["warning"], st["body"])]
    first_view, used = {}, {}                        # part -> first view that shows it, numbers of all its views
    step = 0
    for n, (view, size, titles, notes) in enumerate(VIEWS):
        same_page, view = view.startswith("+"), view.lstrip("+")
        if n and not same_page:
            s.append(PageBreak())
        s += heading(titles[i], f"{lang}_appendix_{n}")
        if notes:
            s.append(Paragraph(notes[i], st["body"]))
        if titles[i][0].isdigit():
            step = int(titles[i].split(".")[0])
        if view == "tiles":
            positions = TILES
            s += [Spacer(1, 2 * mm), Fasteners(lang, small.clone("tile", alignment=1, fontSize=7.2, leading=8.6), used)]
        else:
            if view.startswith("draw:"):
                drawing = view.removeprefix("draw:")
                positions = POSITIONS[drawing]
                s.append(Exploded(drawing, shot, lambda pos: part_key(lang, pos)))
            else:
                positions = [m[0] for m in MARKS[view]]
                s.append(Callouts(f"exploded_{view}.jpg", MARKS[view], size * mm, lang))
            s += [Spacer(1, 4 * mm), columns(key(lang, positions, small), 3, width)]
        for p in (one for pos in positions for one in single(pos)):
            first_view.setdefault(p, f"{lang}_appendix_{n}")
            if step and view != "tiles":
                used.setdefault(p, []).append(step)
    s += [PageBreak(), *heading(t["parts"], f"{lang}_appendix_parts"), Paragraph(t["note"], st["body"]), Spacer(1, 1 * mm)]

    def position(pos):                               # target of the labels, and way back to the view
        anchor = f'<a name="{part_key(lang, pos)}"/>' if pos != "–" else ""
        view = first_view.get(pos)
        return anchor + (f'<a href="#{view}"><font name="Body-Bold" color="#D9570F">{pos}</font></a>' if view else pos)
    rows = [[Paragraph(v, small) for v in (position(row[0]), row[1 + i], row[-1])] for row in PARTS_LIST]
    title = [Paragraph(c, head) for c in t["columns"]]
    w = (width - 6 * mm) / 2
    cols = [11 * mm, w - 38 * mm, 27 * mm]
    for first in range(0, len(rows), PER_PAGE):       # one table a page, so that each page reads column by column
        page = rows[first:first + PER_PAGE]
        half = -(-len(page) // 2)
        page += [["", "", ""]] * (2 * half - len(page))
        table = [title + [""] + title] + [page[r] + [""] + page[half + r] for r in range(half)]
        s += [PageBreak()] if first else []
        s.append(Table(table, colWidths=cols + [6 * mm] + cols,
                       style=[("LEFTPADDING", (0, 0), (-1, -1), 0), ("RIGHTPADDING", (0, 0), (-1, -1), 2),
                              ("TOPPADDING", (0, 0), (-1, -1), 1.2), ("BOTTOMPADDING", (0, 0), (-1, -1), 1.8),
                              ("VALIGN", (0, 0), (-1, -1), "TOP"), ("LINEBELOW", (0, 0), (2, -1), 0.3, HAIRLINE),
                              ("LINEBELOW", (4, 0), (6, -1), 0.3, HAIRLINE)]))
    return s
