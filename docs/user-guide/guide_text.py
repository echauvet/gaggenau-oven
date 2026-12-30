"""User guide texts, one entry per language (ORDER, at the end = order in the guide).
{KEY} placeholders are screen labels taken from firmware/core/i18n.h (S_KEY),
so the guide always quotes the screen exactly."""

# Sections: key, screenshots (tests/screenshots.py names).
# A section text is a string, or [lead, (step title, step text), ...] for
# numbered steps (first power-up).
SECTIONS = [
    ("first", ["lang", "settime_first"]),
    ("main", ["main"]),
    ("setpoint", ["setpoint", "timer"]),
    ("elements", ["power"]),
    ("probe", ["probe"]),
    ("alarm", ["alarm"]),
    ("menu", ["menu", "settings"]),
    ("sound", ["sound", "theme"]),
    ("wifi", ["wifi"]),
    ("time", ["settime", "sleep"]),
    ("remote", ["order"]),
    ("info", ["info", "autotune"]),
    ("alert", ["alert"]),
    ("safety", []),
]

LABELS = ["BTN_START", "BTN_STOP", "BTN_OK", "REBOOT", "WIFI_DISCONNECT", "ORDER_TITLE",
          "MENU_TIME", "MENU_BT", "SETTIME_LATER", "SPLASH_NO_TIME", "SET_TITLE", "SET_TAB_SCREEN", "MENU_WIFI", "ALERT_TITLE", "AT_TITLE",
          "MODE_FAN", "MODE_CONVECTION", "MODE_BOTTOM", "OVEN_GRILL", "SET_TAB_SOUND", "SET_TAB_THEME", "SET_TAB_OVEN", "SET_TAB_INFO"]

T = {}

T["en"] = {
    "lang": "English", "title": "User guide", "contents": "Contents",
    "intro": "Touch-screen controller of the Gaggenau EB 838 oven. This guide shows each screen and what it does.",
    "first": ('First power-up', [
        'When it is powered up for the first time, or after a factory reset, the oven knows neither a Wi-Fi network nor the time. The screen guides you in a few steps:',
        ('Power-up', "Switch the oven's power back on. After a few seconds the screen lights up with the Gaggenau logo and a sound."),
        ('Language', 'Touch your language. It can be changed later in {SET_TITLE} > {SET_TAB_SCREEN}.'),
        ('Wi-Fi (recommended)', 'For the automatic time, Home Assistant and updates. On your phone, join the Wi-Fi network “GAGGENAU OVEN xxxx” (no password; xxxx is specific to your oven). Its setup page opens by itself (otherwise go to http://192.168.4.1): choose the language, the oven name, then your network and its password. The oven connects to it, the “GAGGENAU OVEN” network disappears and the time sets itself: the date and time page closes.'),
        ('Without Wi-Fi: date and time', 'On the date and time page, set day, month, year, hour and minute by turning the wheels (the date written out lets you check it), then press {BTN_OK}. With {SETTIME_LATER} the screen shows {SPLASH_NO_TIME}: the main screen only appears once the time is known. Wi-Fi can also be set up later in {SET_TITLE} > {MENU_WIFI}.'),
        ('Ready', 'The main screen appears: the oven can be used. To add a Bluetooth probe, see the Bluetooth probe section.'),
    ]),
    "main": ("Main screen",
             "The gauge shows the oven temperature and the setpoint. {BTN_START} starts heating: preheat "
             "first, then the timer counts once the oven is hot. {BTN_STOP} stops it. Tap the setpoint or the "
             "timer to change them. Tap {MODE_CONVECTION}, {MODE_BOTTOM} or {OVEN_GRILL} to choose how the "
             "oven heats; the icon moves while its element heats. {MODE_FAN} is not a button: the fan always "
             "turns with the oven. The line under the gauge shows the Bluetooth probe (tap it for details). "
             "The top bar icons, or a swipe, open the settings menu."),
    "setpoint": ("Setpoint and timer",
                 "Setpoint: − / + buttons, hold to scroll. Raising it while cooking goes back to preheat; the "
                 "timer keeps counting. Timer: hour and minute rollers or presets, 0 = no timer. At the end the "
                 "oven stops and rings."),
    "elements": ("Heating elements",
             "The heating mode is chosen on the main screen: {MODE_CONVECTION}, alone or with {MODE_BOTTOM} or"
             " {OVEN_GRILL} (one or the other, same relay). At least one stays on. Set here the power of each "
             "element with − / +, and the relay minimum time; an element at 0 W is off."),
    "probe": ("Bluetooth probe",
              "Up to three Bluetooth devices: cooking probes (K1, Inkbird / iBBQ, MEATER…) and temperature "
              "sensors. Pick a device in the list to pair it; unknown devices are learned by themselves. The page "
              "shows the tip and ambient temperatures, the battery charge and its remaining life."),
    "alarm": ("Tip alarm",
              "Tap the large tip temperature to set the alarm: “not below” and / or “not above”. It is armed once "
              "the tip is inside the range and rings when it leaves it; touch the screen to stop it. The alarm "
              "never acts on the oven."),
    "menu": ("Settings menu",
             "Eight tiles, each with its status line: {SET_TAB_SCREEN}, {SET_TAB_SOUND}, {SET_TAB_THEME}, "
             "{MENU_TIME}, {MENU_BT}, {MENU_WIFI}, {SET_TAB_OVEN}, {SET_TAB_INFO}. Without a touch for 10 s "
             "the main screen comes back. Display: brightness, language and the other display options."),
    "sound": ("Sound and theme",
              "Sound: volume of each sound (end of preheat, touch, end of cooking, startup), each with a test. "
              "Theme: accent color of the screen, six themes or a custom hue."),
    "wifi": ("Wi-Fi",
             "Scan and connect; up to five networks are remembered. {WIFI_DISCONNECT} turns Wi-Fi off and keeps it "
             "off after a restart: no Home Assistant and no updates until it is turned back on here."),
    "time": ("Date, time and sleep",
             "Without network, set day, month, year, hour and minute, then press {BTN_OK}; the date written out "
             "lets you check it. After 60 s without a touch, oven stopped and cooled, the screen dims to a clock; "
             "a touch wakes it."),
    "remote": ("Remote control",
               "An order from Home Assistant, a voice assistant or an AI assistant wakes the screen and opens the "
               "window “{ORDER_TITLE}”: the state reached and the previous orders, with a soft click. It closes "
               "by itself after 8 s, or on a touch. An assistant can also leave a reminder (“Turn the chicken over” in 20 min): it is confirmed in this window, then shown with the ring until the screen is touched."),
    "info": ("Info and PID autotune",
             "Info: charts of the last 10 minutes, energy, regulation settings, latest errors and what is new in "
             "this version. {REBOOT} (press twice) restarts the screen; a cooking in progress resumes. "
             "“{AT_TITLE}” measures the oven (30 to 60 min) and adjusts the regulation by itself."),
    "alert": ("Oven thermostat alert",
              "The oven's original thermostat stays in charge. When it cuts the heating while the controller asks "
              "for heat, the page “{ALERT_TITLE}” explains it and closes by itself after 10 s; an icon stays in "
              "the top bar."),
    "safety": ("Safety",
               "The controller switches mains-powered heating elements: wiring by a qualified person only. The "
               "original thermostat stays in series and in charge: the screen can switch heating off, never heat "
               "above it. After a power cut shorter than 10 min, a cooking in progress resumes."),
}

T["fr"] = {
    "lang": "Français", "title": "Guide d'utilisation", "contents": "Sommaire",
    "intro": "Écran tactile de pilotage du four Gaggenau EB 838. Ce guide présente chaque écran et son rôle.",
    "first": ('Première mise sous tension', [
        "À la première mise sous tension, ou après une réinitialisation, le four ne connaît ni réseau Wi-Fi ni heure. L'écran vous guide en quelques étapes :",
        ('Mise sous tension', "Rétablissez le courant du four. Après quelques secondes, l'écran s'allume sur le logo Gaggenau, avec un son."),
        ('Langue', 'Touchez votre langue. Elle se change plus tard dans {SET_TITLE} > {SET_TAB_SCREEN}.'),
        ('Wi-Fi (conseillé)', "Pour l'heure automatique, Home Assistant et les mises à jour. Sur votre téléphone, rejoignez le réseau Wi-Fi « GAGGENAU OVEN xxxx » (sans mot de passe ; xxxx est propre à votre four). Sa page de réglage s'ouvre seule (sinon, allez sur http://192.168.4.1) : choisissez la langue, le nom du four, puis votre réseau et son mot de passe. Le four s'y connecte, le réseau « GAGGENAU OVEN » disparaît et l'heure se règle seule : la page Date et heure se ferme."),
        ('Sans Wi-Fi : date et heure', "Sur la page Date et heure, réglez jour, mois, année, heure et minute en faisant tourner les rouleaux (la date en toutes lettres permet de vérifier), puis appuyez sur {BTN_OK}. Avec {SETTIME_LATER}, l'écran affiche {SPLASH_NO_TIME} : l'écran principal n'apparaît qu'une fois l'heure connue. Le Wi-Fi peut aussi se régler plus tard dans {SET_TITLE} > {MENU_WIFI}."),
        ('Prêt', "L'écran principal s'affiche : le four est utilisable. Pour ajouter une sonde Bluetooth, voir la section Sonde Bluetooth."),
    ]),
    "main": ("Écran principal",
             "La jauge affiche la température du four et la consigne. {BTN_START} lance la chauffe : d'abord "
             "le préchauffage, puis le minuteur décompte une fois le four chaud. {BTN_STOP} l'arrête. Touchez "
             "la consigne ou le minuteur pour les modifier. Touchez {MODE_CONVECTION}, {MODE_BOTTOM} ou "
             "{OVEN_GRILL} pour choisir le mode de cuisson ; l'icône s'anime quand sa résistance chauffe. "
             "{MODE_FAN} n'est pas un bouton : le ventilateur tourne toujours avec le four. La ligne sous la "
             "jauge montre la sonde Bluetooth (touchez-la pour le détail). Les icônes de la barre du haut, ou "
             "un balayage, ouvrent le menu."),
    "setpoint": ("Consigne et minuteur",
                 "Consigne : boutons − / +, appui long pour défiler. La monter en cuisson repasse en "
                 "préchauffage ; le minuteur continue. Minuteur : rouleaux heures et minutes ou raccourcis, "
                 "0 = sans minuteur. À la fin, le four s'arrête et sonne."),
    "elements": ("Résistances",
             "Le mode de cuisson se choisit sur l'écran principal : {MODE_CONVECTION}, seule ou avec "
             "{MODE_BOTTOM} ou {OVEN_GRILL} (l'un ou l'autre, même relais). Il en reste toujours au moins un. "
             "Réglez ici la puissance de chaque résistance avec − / +, et la durée minimale des relais ; une "
             "résistance à 0 W est coupée."),
    "probe": ("Sonde Bluetooth",
              "Jusqu'à trois appareils Bluetooth : sondes de cuisson (K1, Inkbird / iBBQ, MEATER…) et capteurs "
              "de température. Choisissez un appareil dans la liste pour l'associer ; un appareil inconnu est "
              "appris tout seul. La page affiche les températures de pointe et d'ambiance, la charge de la "
              "batterie et son autonomie."),
    "alarm": ("Alarme de pointe",
              "Touchez la grande température de pointe pour régler l'alarme : « pas en dessous de » et / ou "
              "« pas au-dessus de ». Elle s'arme une fois la pointe dans la plage et sonne quand elle en sort ; "
              "touchez l'écran pour l'arrêter. L'alarme n'agit jamais sur le four."),
    "menu": ("Menu Réglages",
             "Huit tuiles, chacune avec sa ligne d'état : {SET_TAB_SCREEN}, {SET_TAB_SOUND}, {SET_TAB_THEME}, "
             "{MENU_TIME}, {MENU_BT}, {MENU_WIFI}, {SET_TAB_OVEN}, {SET_TAB_INFO}. Sans toucher pendant 10 s, "
             "l'écran principal revient. Écran : luminosité, langue et autres options d'affichage."),
    "sound": ("Son et thème",
              "Son : volume de chaque son (fin de préchauffage, toucher, fin de cuisson, démarrage), chacun avec "
              "un essai. Thème : couleur d'accent de l'écran, six thèmes ou une teinte personnalisée."),
    "wifi": ("Wi-Fi",
             "Recherche et connexion ; jusqu'à cinq réseaux mémorisés. {WIFI_DISCONNECT} coupe le Wi-Fi, y "
             "compris après un redémarrage : plus de Home Assistant ni de mise à jour tant qu'il n'est pas "
             "réactivé ici."),
    "time": ("Date, heure et veille",
             "Sans réseau, réglez jour, mois, année, heure et minute, puis appuyez sur {BTN_OK} ; la date en "
             "toutes lettres permet de vérifier. Après 60 s sans toucher, four arrêté et refroidi, l'écran "
             "passe en veille (horloge) ; un toucher le réveille."),
    "remote": ("Commande à distance",
               "Un ordre venu de Home Assistant, d'un assistant vocal ou d'une IA réveille l'écran et ouvre la "
               "fenêtre « {ORDER_TITLE} » : l'état obtenu et les ordres précédents, avec un petit clic. Elle se "
               "ferme seule après 8 s, ou au toucher. Un assistant peut aussi laisser un rappel (« Retourner le poulet » dans 20 min) : il est confirmé dans cette fenêtre, puis affiché avec la sonnerie jusqu'à un toucher de l'écran."),
    "info": ("Infos et auto-réglage PID",
             "Infos : courbes des 10 dernières minutes, énergie, réglages de la régulation, dernières erreurs et "
             "nouveautés de la version. {REBOOT} (deux appuis) redémarre l'écran ; une cuisson en cours "
             "reprend. « {AT_TITLE} » mesure le four (30 à 60 min) et ajuste seul la régulation."),
    "alert": ("Alerte thermostat",
              "Le thermostat d'origine du four reste maître. Quand il coupe la chauffe alors que le contrôleur en "
              "demande, la page « {ALERT_TITLE} » l'explique et se ferme seule après 10 s ; une icône reste dans "
              "la barre du haut."),
    "safety": ("Sécurité",
               "Le contrôleur commute des résistances sur le secteur : câblage par une personne qualifiée "
               "uniquement. Le thermostat d'origine reste en série et maître : l'écran peut couper la chauffe, "
               "jamais chauffer au-delà. Après une coupure de courant de moins de 10 min, une cuisson en cours "
               "reprend."),
}

T["de"] = {
    "lang": "Deutsch", "title": "Bedienungsanleitung", "contents": "Inhalt",
    "intro": "Touchscreen-Steuerung des Backofens Gaggenau EB 838. Diese Anleitung zeigt jeden Bildschirm und "
             "seine Funktion.",
    "first": ('Erste Inbetriebnahme', [
        'Beim ersten Einschalten oder nach einem Zurücksetzen kennt der Ofen weder ein WLAN noch die Uhrzeit. Der Bildschirm führt Sie in wenigen Schritten:',
        ('Einschalten', 'Den Strom des Ofens wieder einschalten. Nach einigen Sekunden leuchtet der Bildschirm mit dem Gaggenau-Logo und einem Klang auf.'),
        ('Sprache', 'Die eigene Sprache antippen. Sie lässt sich später unter {SET_TITLE} > {SET_TAB_SCREEN} ändern.'),
        ('WLAN (empfohlen)', 'Für die automatische Uhrzeit, Home Assistant und Updates. Mit dem Handy das WLAN „GAGGENAU OVEN xxxx“ verbinden (ohne Passwort; xxxx ist für Ihren Ofen eigen). Die Einrichtungsseite öffnet sich von selbst (sonst http://192.168.4.1 aufrufen): Sprache, Ofenname, dann das eigene Netz und sein Passwort wählen. Der Ofen verbindet sich, das Netz „GAGGENAU OVEN“ verschwindet und die Uhrzeit stellt sich selbst: die Seite Datum und Uhrzeit schließt sich.'),
        ('Ohne WLAN: Datum und Uhrzeit', 'Auf der Seite Datum und Uhrzeit Tag, Monat, Jahr, Stunde und Minute mit den Rädchen einstellen (das ausgeschriebene Datum dient zur Kontrolle), dann {BTN_OK} drücken. Mit {SETTIME_LATER} zeigt der Bildschirm {SPLASH_NO_TIME}: der Hauptbildschirm erscheint erst, wenn die Uhrzeit bekannt ist. Das WLAN lässt sich auch später unter {SET_TITLE} > {MENU_WIFI} einrichten.'),
        ('Bereit', 'Der Hauptbildschirm erscheint: der Ofen ist betriebsbereit. Für ein Bluetooth-Thermometer siehe den Abschnitt Bluetooth-Thermometer.'),
    ]),
    "main": ("Hauptbildschirm",
             "Die Anzeige zeigt die Ofentemperatur und die Solltemperatur. {BTN_START} startet das Heizen: "
             "zuerst Vorheizen, dann läuft der Timer, sobald der Ofen heiß ist. {BTN_STOP} beendet es. "
             "Solltemperatur oder Timer antippen, um sie zu ändern. {MODE_CONVECTION}, {MODE_BOTTOM} oder "
             "{OVEN_GRILL} antippen, um die Heizart zu wählen; das Symbol bewegt sich, wenn das Element heizt."
             " {MODE_FAN} ist keine Taste: Das Gebläse läuft immer mit dem Ofen. Die Zeile unter der Anzeige "
             "zeigt den Bluetooth-Fühler (antippen für Details). Die Symbole oben oder eine Wischgeste öffnen "
             "das Menü."),
    "setpoint": ("Solltemperatur und Timer",
                 "Solltemperatur: Tasten − / +, gedrückt halten zum schnellen Ändern. Eine Erhöhung beim Garen "
                 "führt zurück zum Vorheizen; der Timer läuft weiter. Timer: Stunden- und Minutenrollen oder "
                 "Schnellwahl, 0 = kein Timer. Am Ende schaltet der Ofen ab und klingelt."),
    "elements": ("Heizelemente",
             "Die Heizart wird auf dem Hauptbildschirm gewählt: {MODE_CONVECTION}, allein oder mit "
             "{MODE_BOTTOM} oder {OVEN_GRILL} (nur eines von beiden, gleiches Relais). Mindestens eine bleibt "
             "an. Hier die Leistung jedes Elements mit − / + und die Mindestschaltzeit der Relais einstellen; "
             "ein Element mit 0 W ist aus."),
    "probe": ("Bluetooth-Fühler",
              "Bis zu drei Bluetooth-Geräte: Garfühler (K1, Inkbird / iBBQ, MEATER…) und Temperatursensoren. Ein "
              "Gerät in der Liste wählen, um es zu koppeln; unbekannte Geräte werden selbst erlernt. Die Seite "
              "zeigt Kern- und Umgebungstemperatur, Akkuladung und Restlaufzeit."),
    "alarm": ("Kerntemperatur-Alarm",
              "Die große Kerntemperatur antippen, um den Alarm einzustellen: „nicht unter“ und / oder „nicht "
              "über“. Er wird scharf, sobald die Spitze im Bereich ist, und klingelt beim Verlassen; Bildschirm "
              "berühren zum Stoppen. Der Alarm greift nie in den Ofen ein."),
    "menu": ("Einstellungsmenü",
             "Acht Kacheln mit je einer Statuszeile: {SET_TAB_SCREEN}, {SET_TAB_SOUND}, {SET_TAB_THEME}, "
             "{MENU_TIME}, {MENU_BT}, {MENU_WIFI}, {SET_TAB_OVEN}, {SET_TAB_INFO}. Ohne Berührung für 10 s "
             "kehrt der Hauptbildschirm zurück. Anzeige: Helligkeit, Sprache und weitere Anzeigeoptionen."),
    "sound": ("Ton und Design",
              "Ton: Lautstärke jedes Tons (Ende Vorheizen, Berührung, Garende, Start), jeweils mit Test. Design: "
              "Akzentfarbe des Bildschirms, sechs Designs oder ein eigener Farbton."),
    "wifi": ("WLAN",
             "Suchen und verbinden; bis zu fünf Netze werden gespeichert. {WIFI_DISCONNECT} schaltet das WLAN "
             "aus, auch nach einem Neustart: kein Home Assistant und keine Updates, bis es hier wieder "
             "eingeschaltet wird."),
    "time": ("Datum, Uhrzeit und Ruhezustand",
             "Ohne Netz Tag, Monat, Jahr, Stunde und Minute einstellen und {BTN_OK} drücken; das ausgeschriebene "
             "Datum dient zur Kontrolle. Nach 60 s ohne Berührung, Ofen aus und abgekühlt, zeigt der "
             "abgedunkelte Bildschirm eine Uhr; eine Berührung weckt ihn."),
    "remote": ("Fernsteuerung",
               "Ein Befehl aus Home Assistant, von einem Sprachassistenten oder einer KI weckt den Bildschirm und "
               "öffnet das Fenster „{ORDER_TITLE}“: der erreichte Zustand und die vorherigen Befehle, mit einem "
               "leisen Klick. Es schließt sich nach 8 s selbst oder bei Berührung. Ein Assistent kann auch eine Erinnerung hinterlegen („Hähnchen wenden“ in 20 Min.): Sie wird in diesem Fenster bestätigt und dann mit Klingelton angezeigt, bis der Bildschirm berührt wird."),
    "info": ("Info und PID-Selbstoptimierung",
             "Info: Kurven der letzten 10 Minuten, Energie, Regelungseinstellungen, letzte Fehler und Neuheiten "
             "der Version. {REBOOT} (zweimal drücken) startet den Bildschirm neu; ein laufender Garvorgang wird "
             "fortgesetzt. „{AT_TITLE}“ vermisst den Ofen (30 bis 60 min) und passt die Regelung selbst an."),
    "alert": ("Thermostat-Warnung",
              "Der Originalthermostat des Ofens behält die Kontrolle. Schaltet er die Heizung ab, während die "
              "Steuerung heizen will, erklärt es die Seite „{ALERT_TITLE}“, die sich nach 10 s selbst schließt; "
              "ein Symbol bleibt in der oberen Leiste."),
    "safety": ("Sicherheit",
               "Die Steuerung schaltet netzbetriebene Heizelemente: Verkabelung nur durch eine Fachkraft. Der "
               "Originalthermostat bleibt in Reihe und hat Vorrang: der Bildschirm kann die Heizung abschalten, "
               "nie darüber hinaus heizen. Nach einem Stromausfall unter 10 min wird ein laufender Garvorgang "
               "fortgesetzt."),
}

T["als"] = {
    "lang": "Elsässisch", "title": "Gebrüchsààleitung", "contents": "Inhàlt",
    "intro": "Touchscreen-Steierung fer de Gaggenau-Ofe EB 838. Do sieht mr jeder Bildschirm un was er màcht.",
    "first": ('Erschti Inbetriebnàhm', [
        "Bim erschte Iischàlte, odder nooch em Zruckstelle, kennt de Ofe weder e WLAN noch d'Zitt. De Bildschirm fiehrt Eich in e paar Schritt:",
        ('Iischàlte', 'De Strom vum Ofe widder iischàlte. Nooch e paar Sekunde gäht de Bildschirm mit em Gaggenau-Logo un emme Klàng àn.'),
        ('Sproch', "D'eiji Sproch àntippe. Mer kànn se speter unter {SET_TITLE} > {SET_TAB_SCREEN} ändere."),
        ('WLAN (empfohle)', "Fer d'automatischi Zitt, Home Assistant un d'Updates. Mit em Händy s'WLAN „GAGGENAU OVEN xxxx“ verbinde (ohne Passwort; xxxx ghert nur zu Eierem Ofe). D'Istellsitt gäht vun sälbscht uf (sunscht uf http://192.168.4.1 geh): d'Sproch, de Nàme vum Ofe, dànn s'eije Netz un sin Passwort wähle. De Ofe verbindt sich, s'Netz „GAGGENAU OVEN“ verschwindt un d'Zitt stellt sich sälbscht: d'Sitt Datum un Zitt gäht zue."),
        ('Ohne WLAN: Datum un Zitt', "Uf de Sitt Datum un Zitt Dàà, Monet, Johr, Stund un Minüt mit de Rädle istelle (s'üssgschriwwene Datum isch zum Noochluege), dànn {BTN_OK} drucke. Mit {SETTIME_LATER} zeigt de Bildschirm {SPLASH_NO_TIME}: de Hauptbildschirm kummt erscht, wenn d'Zitt bekànnt isch. S'WLAN kànn mer au speter unter {SET_TITLE} > {MENU_WIFI} istelle."),
        ('Bereit', 'De Hauptbildschirm kummt: de Ofe isch bereit. Fer e Bluetooth-Sond, lüej de Àbschnitt Bluetooth-Sond.'),
    ]),
    "main": ("Hauptbildschirm",
             "D'Àànzeig zeigt d'Ofetemperatür un d'Solltemperatür. {BTN_START} fàngt s'Heize àn: zerscht "
             "Vorheize, dernoh lauft de Wecker, sobàld de Ofe heiss isch. {BTN_STOP} hàlt àà. Solltemperatür "
             "oder Wecker àlànge, fer se ze ändere. {MODE_CONVECTION}, {MODE_BOTTOM} oder {OVEN_GRILL} àlànge,"
             " fer d'Heizàrt ze wähle; s'Symbol bewejt sich, wenn s'Element heizt. {MODE_FAN} isch ken Knopf: "
             "de Ventilator lauft immer mit'm Ofe. D'Zeil unter de Àànzeig zeigt de Bluetooth-Fühler (àlànge "
             "fer meh). D'Symbol owe oder e Wischbewegung mache s'Menü uf."),
    "setpoint": ("Solltemperatür un Wecker",
                 "Solltemperatür: Knopf − / +, druckt hàlte fer schnell. Bim Koche höcher stelle gäht zruck ins "
                 "Vorheize; de Wecker lauft witter. Wecker: Rolle fer Stunde un Minüte oder Schnellwàhl, 0 = "
                 "kenn Wecker. Àm End hàlt de Ofe àà un klingelt."),
    "elements": ("Heizelement",
             "D'Heizàrt wählt m'r uf'm Hauptbildschirm: {MODE_CONVECTION}, ellein oder mit {MODE_BOTTOM} oder "
             "{OVEN_GRILL} (nur eins vun beide, s'gliche Relais). Mindeschtens eins blibt àn. Do d'Leischtung "
             "vun jedem Element mit − / + un d'Mindestzitt vun de Relais istelle; e Element mit 0 W isch üs."),
    "probe": ("Bluetooth-Fühler",
              "Bis drei Bluetooth-Gerät: Kochfühler (K1, Inkbird / iBBQ, MEATER…) un Temperatürsensore. E Gerät "
              "in de Lischt wähle fer's ze koppele; unbekànnti Gerät wäre vun ellein glehrt. D'Sitt zeigt Spitz- "
              "un Umgebungstemperatür, d'Batterie un wie lang se noch hebt."),
    "alarm": ("Spitze-Alàrm",
              "D'gross Spitzetemperatür àlànge fer de Alàrm: „nit drunter“ un / oder „nit drüwer“. Er isch "
              "schàrf, sobàld d'Spitz im Bereich isch, un klingelt wenn se nüsgäht; Bildschirm àlànge fer "
              "àbzstelle. De Alàrm màcht nie ebbs àm Ofe."),
    "menu": ("Istellungsmenü",
             "Àcht Kachle, jedi mit ihrer Zeil: {SET_TAB_SCREEN}, {SET_TAB_SOUND}, {SET_TAB_THEME}, "
             "{MENU_TIME}, {MENU_BT}, {MENU_WIFI}, {SET_TAB_OVEN}, {SET_TAB_INFO}. Ohne Àlànge fer 10 s kummt "
             "de Hauptbildschirm zruck. Bildschirm: Helligkeit, Sproch un àndri Àànzeigoptione."),
    "sound": ("Ton un Thema",
              "Ton: Lütstärk vun jedem Ton (End vum Vorheize, Àlànge, End vum Koche, Start), jeder mit Tescht. "
              "Thema: Akzentfàrb vum Bildschirm, sechs Theme oder e eijeni Fàrb."),
    "wifi": ("WLAN",
             "Sueche un verbinde; bis fünf Netz wäre gspeichert. {WIFI_DISCONNECT} schàltet s'WLAN üs, àà nooch "
             "em Neistart: kenn Home Assistant un kenn Update meh, bis's do wieder àgschàltet isch."),
    "time": ("Datum, Zitt un Ruehzüestànd",
             "Ohne Netz Dàà, Monet, Johr, Stund un Minüt istelle, dernoh {BTN_OK} drucke; s'üsgschriewe Datum "
             "zeigt ob's stimmt. Nooch 60 s ohne Àlànge, Ofe üs un àbkühlt, zeigt de dunkle Bildschirm e Uhr; "
             "Àlànge weckt ne uf."),
    "remote": ("Fernsteierung",
               "E Befehl üs Home Assistant, vun eme Sprochassistent oder ere KI weckt de Bildschirm un màcht "
               "s'Fenschter „{ORDER_TITLE}“ uf: de Züestànd un d'vorige Befehle, mit eme liesliche Klick. Es "
               "gäht nooch 8 s vun ellein züe, oder bim Àlànge. E Assistent kànn au e Erinnerung hinterlonn („s'Hähnel wende“ in 20 Min.): Si wurd in dem Fenschter bstätigt, dann mit em Klingle àngezeigt, bis mer de Bildschirm àlàngt."),
    "info": ("Info un PID-Selbschtistellung",
             "Info: Kurve vun de letschte 10 Minüte, Energie, Regelung, letschti Fehler un s'Nej in dere "
             "Version. {REBOOT} (zweimol drucke) startet de Bildschirm nej; e làufend Koche gäht witter. "
             "„{AT_TITLE}“ misst de Ofe (30 bis 60 min) un stellt d'Regelung vun ellein i."),
    "alert": ("Thermostat-Wàrnung",
              "De Originàlthermostat vum Ofe het s'letscht Wort. Wenn er d'Heizung àbstellt, während d'Steierung "
              "heize will, erklärt's d'Sitt „{ALERT_TITLE}“, wo nooch 10 s vun ellein züegäht; e Symbol blibt "
              "owe in de Leischt."),
    "safety": ("Sicherheit",
               "D'Steierung schàltet Heizelement àm Stroomnetz: Verkàbelung nur dürch e Fàchmànn. De "
               "Originàlthermostat blibt in Reih un het Vorrang: de Bildschirm kànn d'Heizung àbstelle, nie "
               "drüwer nüs heize. Nooch eme Stroomüsfàll unter 10 min gäht e làufend Koche witter."),
}

T["es"] = {
    "lang": "Español", "title": "Guía de uso", "contents": "Índice",
    "intro": "Pantalla táctil de control del horno Gaggenau EB 838. Esta guía muestra cada pantalla y su función.",
    "first": ('Primera puesta en marcha', [
        'Al conectarlo por primera vez, o tras un restablecimiento, el horno no conoce ninguna red Wi-Fi ni la hora. La pantalla le guía en unos pocos pasos:',
        ('Encendido', 'Vuelva a dar corriente al horno. Tras unos segundos, la pantalla se enciende con el logotipo de Gaggenau y un sonido.'),
        ('Idioma', 'Toque su idioma. Se puede cambiar más tarde en {SET_TITLE} > {SET_TAB_SCREEN}.'),
        ('Wi-Fi (recomendado)', 'Para la hora automática, Home Assistant y las actualizaciones. En su teléfono, conéctese a la red Wi-Fi «GAGGENAU OVEN xxxx» (sin contraseña; xxxx es propio de su horno). Su página de configuración se abre sola (si no, vaya a http://192.168.4.1): elija el idioma, el nombre del horno y luego su red y su contraseña. El horno se conecta, la red «GAGGENAU OVEN» desaparece y la hora se ajusta sola: la página Fecha y hora se cierra.'),
        ('Sin Wi-Fi: fecha y hora', 'En la página Fecha y hora, ajuste día, mes, año, hora y minuto girando las ruedas (la fecha escrita en letras permite comprobarla) y pulse {BTN_OK}. Con {SETTIME_LATER} la pantalla muestra {SPLASH_NO_TIME}: la pantalla principal solo aparece cuando se conoce la hora. El Wi-Fi también se puede configurar más tarde en {SET_TITLE} > {MENU_WIFI}.'),
        ('Listo', 'Aparece la pantalla principal: el horno está listo para usar. Para añadir una sonda Bluetooth, vea la sección Sonda Bluetooth.'),
    ]),
    "main": ("Pantalla principal",
             "El indicador muestra la temperatura del horno y la consigna. {BTN_START} inicia el "
             "calentamiento: primero el precalentamiento, luego el temporizador cuenta cuando el horno está "
             "caliente. {BTN_STOP} lo detiene. Toque la consigna o el temporizador para cambiarlos. Toque "
             "{MODE_CONVECTION}, {MODE_BOTTOM} o {OVEN_GRILL} para elegir cómo calienta el horno; el icono se "
             "mueve cuando su resistencia calienta. {MODE_FAN} no es un botón: el ventilador siempre gira con "
             "el horno. La línea bajo el indicador muestra la sonda Bluetooth (tóquela para ver el detalle). "
             "Los iconos de la barra superior, o un deslizamiento, abren el menú."),
    "setpoint": ("Consigna y temporizador",
                 "Consigna: botones − / +, mantenga pulsado para avanzar rápido. Subirla durante la cocción "
                 "vuelve al precalentamiento; el temporizador sigue. Temporizador: rodillos de horas y minutos o "
                 "accesos rápidos, 0 = sin temporizador. Al final el horno se apaga y suena."),
    "elements": ("Resistencias",
             "El modo de calor se elige en la pantalla principal: {MODE_CONVECTION}, solo o con {MODE_BOTTOM} "
             "o {OVEN_GRILL} (uno u otro, mismo relé). Siempre queda al menos uno. Ajuste aquí la potencia de "
             "cada resistencia con − / + y el tiempo mínimo de los relés; una resistencia a 0 W está apagada."),
    "probe": ("Sonda Bluetooth",
              "Hasta tres dispositivos Bluetooth: sondas de cocina (K1, Inkbird / iBBQ, MEATER…) y sensores de "
              "temperatura. Elija un dispositivo de la lista para vincularlo; los desconocidos se aprenden solos. "
              "La página muestra las temperaturas de la punta y ambiente, la carga de la batería y su autonomía."),
    "alarm": ("Alarma de punta",
              "Toque la temperatura grande de la punta para ajustar la alarma: «no por debajo de» y / o «no por "
              "encima de». Se activa cuando la punta entra en el rango y suena cuando sale; toque la pantalla para "
              "pararla. La alarma nunca actúa sobre el horno."),
    "menu": ("Menú de ajustes",
             "Ocho mosaicos, cada uno con su línea de estado: {SET_TAB_SCREEN}, {SET_TAB_SOUND}, "
             "{SET_TAB_THEME}, {MENU_TIME}, {MENU_BT}, {MENU_WIFI}, {SET_TAB_OVEN}, {SET_TAB_INFO}. Sin tocar "
             "durante 10 s vuelve la pantalla principal. Pantalla: brillo, idioma y otras opciones de "
             "visualización."),
    "sound": ("Sonido y tema",
              "Sonido: volumen de cada sonido (fin del precalentamiento, toque, fin de cocción, arranque), cada "
              "uno con prueba. Tema: color de acento de la pantalla, seis temas o un tono personalizado."),
    "wifi": ("Wi-Fi",
             "Buscar y conectar; se recuerdan hasta cinco redes. {WIFI_DISCONNECT} apaga el Wi-Fi, también tras "
             "un reinicio: sin Home Assistant ni actualizaciones hasta volver a activarlo aquí."),
    "time": ("Fecha, hora y reposo",
             "Sin red, ajuste día, mes, año, hora y minuto y pulse {BTN_OK}; la fecha escrita en letras permite "
             "comprobarla. Tras 60 s sin tocar, con el horno apagado y frío, la pantalla se atenúa y muestra un "
             "reloj; un toque la despierta."),
    "remote": ("Control remoto",
               "Una orden de Home Assistant, de un asistente de voz o de una IA despierta la pantalla y abre la "
               "ventana «{ORDER_TITLE}»: el estado alcanzado y las órdenes anteriores, con un clic suave. Se "
               "cierra sola tras 8 s, o al tocarla. Un asistente también puede dejar un recordatorio («Dar la vuelta al pollo» en 20 min): se confirma en esta ventana y luego aparece con el timbre hasta que se toca la pantalla."),
    "info": ("Info y autoajuste PID",
             "Info: curvas de los últimos 10 minutos, energía, ajustes de la regulación, últimos errores y "
             "novedades de la versión. {REBOOT} (dos pulsaciones) reinicia la pantalla; una cocción en curso se "
             "reanuda. «{AT_TITLE}» mide el horno (30 a 60 min) y ajusta la regulación por sí solo."),
    "alert": ("Alerta del termostato",
              "El termostato original del horno sigue mandando. Cuando corta el calor mientras el controlador lo "
              "pide, la página «{ALERT_TITLE}» lo explica y se cierra sola tras 10 s; un icono queda en la barra "
              "superior."),
    "safety": ("Seguridad",
               "El controlador conmuta resistencias conectadas a la red eléctrica: cableado solo por una persona "
               "cualificada. El termostato original sigue en serie y al mando: la pantalla puede cortar el calor, "
               "nunca calentar más allá. Tras un corte de luz de menos de 10 min, una cocción en curso se "
               "reanuda."),
}

T["pt"] = {
    "lang": "Português", "title": "Guia de utilização", "contents": "Índice",
    "intro": "Ecrã tátil de comando do forno Gaggenau EB 838. Este guia apresenta cada ecrã e a sua função.",
    "first": ('Primeira ligação', [
        'Na primeira ligação à corrente, ou depois de uma reposição, o forno não conhece nenhuma rede Wi-Fi nem a hora. O ecrã guia-o em poucos passos:',
        ('Ligação', 'Volte a ligar a corrente do forno. Após alguns segundos, o ecrã acende-se com o logótipo Gaggenau e um som.'),
        ('Idioma', 'Toque no seu idioma. Pode ser alterado mais tarde em {SET_TITLE} > {SET_TAB_SCREEN}.'),
        ('Wi-Fi (recomendado)', 'Para a hora automática, o Home Assistant e as atualizações. No telemóvel, ligue-se à rede Wi-Fi «GAGGENAU OVEN xxxx» (sem palavra-passe; xxxx é próprio do seu forno). A página de configuração abre-se sozinha (caso contrário, vá a http://192.168.4.1): escolha o idioma, o nome do forno e depois a sua rede e a palavra-passe. O forno liga-se, a rede «GAGGENAU OVEN» desaparece e a hora acerta-se sozinha: a página Data e hora fecha-se.'),
        ('Sem Wi-Fi: data e hora', 'Na página Data e hora, acerte dia, mês, ano, hora e minuto rodando as rodas (a data por extenso permite verificar) e prima {BTN_OK}. Com {SETTIME_LATER} o ecrã mostra {SPLASH_NO_TIME}: o ecrã principal só aparece quando a hora é conhecida. O Wi-Fi também pode ser configurado mais tarde em {SET_TITLE} > {MENU_WIFI}.'),
        ('Pronto', 'Aparece o ecrã principal: o forno pode ser usado. Para adicionar uma sonda Bluetooth, veja a secção Sonda Bluetooth.'),
    ]),
    "main": ("Ecrã principal",
             "O indicador mostra a temperatura do forno e a temperatura alvo. {BTN_START} inicia o "
             "aquecimento: primeiro o pré-aquecimento, depois o temporizador conta quando o forno está quente."
             " {BTN_STOP} para-o. Toque na temperatura alvo ou no temporizador para os alterar. Toque em "
             "{MODE_CONVECTION}, {MODE_BOTTOM} ou {OVEN_GRILL} para escolher como o forno aquece; o ícone "
             "move-se quando a sua resistência aquece. {MODE_FAN} não é um botão: a ventoinha roda sempre com "
             "o forno. A linha sob o indicador mostra a sonda Bluetooth (toque para ver o detalhe). Os ícones "
             "da barra superior, ou um deslize, abrem o menu."),
    "setpoint": ("Temperatura alvo e temporizador",
                 "Temperatura alvo: botões − / +, mantenha premido para avançar depressa. Aumentá-la durante a "
                 "cozedura volta ao pré-aquecimento; o temporizador continua. Temporizador: rolos de horas e "
                 "minutos ou atalhos, 0 = sem temporizador. No fim o forno desliga-se e toca."),
    "elements": ("Resistências",
             "O modo de aquecimento escolhe-se no ecrã principal: {MODE_CONVECTION}, sozinho ou com "
             "{MODE_BOTTOM} ou {OVEN_GRILL} (um ou outro, mesmo relé). Fica sempre pelo menos um ligado. "
             "Defina aqui a potência de cada resistência com − / + e o tempo mínimo dos relés; uma resistência"
             " a 0 W está desligada."),
    "probe": ("Sonda Bluetooth",
              "Até três dispositivos Bluetooth: sondas de cozinha (K1, Inkbird / iBBQ, MEATER…) e sensores de "
              "temperatura. Escolha um dispositivo na lista para o emparelhar; os desconhecidos são aprendidos "
              "sozinhos. A página mostra as temperaturas da ponta e ambiente, a carga da bateria e a autonomia."),
    "alarm": ("Alarme da ponta",
              "Toque na temperatura grande da ponta para definir o alarme: «não abaixo de» e / ou «não acima "
              "de». Fica ativo quando a ponta entra no intervalo e toca quando sai; toque no ecrã para o parar. "
              "O alarme nunca atua no forno."),
    "menu": ("Menu de definições",
             "Oito mosaicos, cada um com a sua linha de estado: {SET_TAB_SCREEN}, {SET_TAB_SOUND}, "
             "{SET_TAB_THEME}, {MENU_TIME}, {MENU_BT}, {MENU_WIFI}, {SET_TAB_OVEN}, {SET_TAB_INFO}. Sem toque "
             "durante 10 s volta o ecrã principal. Ecrã: brilho, idioma e outras opções de visualização."),
    "sound": ("Som e tema",
              "Som: volume de cada som (fim do pré-aquecimento, toque, fim da cozedura, arranque), cada um com "
              "teste. Tema: cor de destaque do ecrã, seis temas ou uma tonalidade personalizada."),
    "wifi": ("Wi-Fi",
             "Procurar e ligar; até cinco redes ficam memorizadas. {WIFI_DISCONNECT} desliga o Wi-Fi, mesmo após "
             "um reinício: sem Home Assistant nem atualizações até ser reativado aqui."),
    "time": ("Data, hora e repouso",
             "Sem rede, acerte dia, mês, ano, hora e minuto e prima {BTN_OK}; a data por extenso permite "
             "verificar. Após 60 s sem toque, com o forno desligado e frio, o ecrã escurece e mostra um relógio; "
             "um toque acorda-o."),
    "remote": ("Controlo remoto",
               "Uma ordem do Home Assistant, de um assistente de voz ou de uma IA acorda o ecrã e abre a janela "
               "«{ORDER_TITLE}»: o estado obtido e as ordens anteriores, com um clique suave. Fecha-se sozinha "
               "após 8 s, ou ao toque. Um assistente também pode deixar um lembrete («Virar o frango» daqui a 20 min): é confirmado nesta janela e depois mostrado com o toque sonoro até se tocar no ecrã."),
    "info": ("Info e autoajuste PID",
             "Info: curvas dos últimos 10 minutos, energia, definições da regulação, últimos erros e novidades "
             "da versão. {REBOOT} (dois toques) reinicia o ecrã; uma cozedura em curso é retomada. "
             "«{AT_TITLE}» mede o forno (30 a 60 min) e ajusta a regulação sozinho."),
    "alert": ("Alerta do termóstato",
              "O termóstato original do forno continua a mandar. Quando corta o aquecimento enquanto o "
              "controlador o pede, a página «{ALERT_TITLE}» explica-o e fecha-se sozinha após 10 s; um ícone "
              "fica na barra superior."),
    "safety": ("Segurança",
               "O controlador comuta resistências ligadas à rede elétrica: ligação apenas por uma pessoa "
               "qualificada. O termóstato original continua em série e no comando: o ecrã pode cortar o "
               "aquecimento, nunca aquecer além dele. Após um corte de energia inferior a 10 min, uma cozedura em "
               "curso é retomada."),
}

T["it"] = {
    "lang": "Italiano", "title": "Guida all'uso", "contents": "Indice",
    "intro": "Schermo tattile di comando del forno Gaggenau EB 838. Questa guida presenta ogni schermata e la "
             "sua funzione.",
    "first": ('Prima accensione', [
        "Alla prima accensione, o dopo un ripristino, il forno non conosce né una rete Wi-Fi né l'ora. Lo schermo vi guida in pochi passi:",
        ('Accensione', 'Ridate corrente al forno. Dopo alcuni secondi lo schermo si accende con il logo Gaggenau e un suono.'),
        ('Lingua', 'Toccate la vostra lingua. Si può cambiare più tardi in {SET_TITLE} > {SET_TAB_SCREEN}.'),
        ('Wi-Fi (consigliato)', "Per l'ora automatica, Home Assistant e gli aggiornamenti. Con lo smartphone collegatevi alla rete Wi-Fi «GAGGENAU OVEN xxxx» (senza password; xxxx è proprio del vostro forno). La pagina di configurazione si apre da sola (altrimenti andate su http://192.168.4.1): scegliete la lingua, il nome del forno, poi la vostra rete e la sua password. Il forno si connette, la rete «GAGGENAU OVEN» scompare e l'ora si imposta da sola: la pagina Data e ora si chiude."),
        ('Senza Wi-Fi: data e ora', "Nella pagina Data e ora impostate giorno, mese, anno, ora e minuti facendo scorrere le rotelle (la data scritta per esteso permette di verificare), poi premete {BTN_OK}. Con {SETTIME_LATER} lo schermo mostra {SPLASH_NO_TIME}: la schermata principale compare solo quando l'ora è nota. Il Wi-Fi si può configurare anche più tardi in {SET_TITLE} > {MENU_WIFI}."),
        ('Pronto', "Compare la schermata principale: il forno è pronto all'uso. Per aggiungere una sonda Bluetooth, vedere la sezione Sonda Bluetooth."),
    ]),
    "main": ("Schermata principale",
             "L'indicatore mostra la temperatura del forno e quella impostata. {BTN_START} avvia il "
             "riscaldamento: prima il preriscaldamento, poi il timer conta quando il forno è caldo. {BTN_STOP}"
             " lo ferma. Toccate la temperatura impostata o il timer per modificarli. Toccate "
             "{MODE_CONVECTION}, {MODE_BOTTOM} o {OVEN_GRILL} per scegliere come scalda il forno; l'icona si "
             "muove quando la sua resistenza scalda. {MODE_FAN} non è un pulsante: la ventola gira sempre con "
             "il forno. La riga sotto l'indicatore mostra la sonda Bluetooth (toccatela per i dettagli). Le "
             "icone della barra in alto, o uno scorrimento, aprono il menu."),
    "setpoint": ("Temperatura e timer",
                 "Temperatura: tasti − / +, tenete premuto per scorrere. Alzarla in cottura torna al "
                 "preriscaldamento; il timer continua. Timer: rulli di ore e minuti o scelte rapide, 0 = senza "
                 "timer. Alla fine il forno si spegne e suona."),
    "elements": ("Resistenze",
             "Il modo di riscaldamento si sceglie nella schermata principale: {MODE_CONVECTION}, da solo o con"
             " {MODE_BOTTOM} o {OVEN_GRILL} (uno o l'altro, stesso relè). Ne resta sempre almeno uno. "
             "Impostate qui la potenza di ogni resistenza con − / + e il tempo minimo dei relè; una resistenza"
             " a 0 W è spenta."),
    "probe": ("Sonda Bluetooth",
              "Fino a tre dispositivi Bluetooth: sonde da cucina (K1, Inkbird / iBBQ, MEATER…) e sensori di "
              "temperatura. Scegliete un dispositivo nell'elenco per associarlo; quelli sconosciuti vengono "
              "appresi da soli. La pagina mostra le temperature di punta e ambiente, la carica della batteria e "
              "la sua autonomia."),
    "alarm": ("Allarme della punta",
              "Toccate la grande temperatura di punta per impostare l'allarme: «non sotto» e / o «non sopra». Si "
              "arma quando la punta entra nell'intervallo e suona quando ne esce; toccate lo schermo per "
              "fermarlo. L'allarme non agisce mai sul forno."),
    "menu": ("Menu impostazioni",
             "Otto riquadri, ciascuno con la sua riga di stato: {SET_TAB_SCREEN}, {SET_TAB_SOUND}, "
             "{SET_TAB_THEME}, {MENU_TIME}, {MENU_BT}, {MENU_WIFI}, {SET_TAB_OVEN}, {SET_TAB_INFO}. Senza "
             "tocchi per 10 s torna la schermata principale. Schermo: luminosità, lingua e altre opzioni di "
             "visualizzazione."),
    "sound": ("Suono e tema",
              "Suono: volume di ogni suono (fine preriscaldamento, tocco, fine cottura, avvio), ciascuno con una "
              "prova. Tema: colore d'accento dello schermo, sei temi o una tinta personalizzata."),
    "wifi": ("Wi-Fi",
             "Cerca e collega; si ricordano fino a cinque reti. {WIFI_DISCONNECT} spegne il Wi-Fi, anche dopo un "
             "riavvio: niente Home Assistant né aggiornamenti finché non viene riattivato qui."),
    "time": ("Data, ora e riposo",
             "Senza rete impostate giorno, mese, anno, ora e minuto e premete {BTN_OK}; la data scritta per "
             "esteso permette di controllarla. Dopo 60 s senza tocchi, forno spento e freddo, lo schermo si "
             "oscura e mostra un orologio; un tocco lo riattiva."),
    "remote": ("Comando remoto",
               "Un ordine da Home Assistant, da un assistente vocale o da un'IA riattiva lo schermo e apre la "
               "finestra «{ORDER_TITLE}»: lo stato raggiunto e gli ordini precedenti, con un clic leggero. Si "
               "chiude da sola dopo 8 s, o al tocco. Un assistente può anche lasciare un promemoria («Girare il pollo» tra 20 min): viene confermato in questa finestra, poi mostrato con la suoneria finché non si tocca lo schermo."),
    "info": ("Info e autotaratura PID",
             "Info: curve degli ultimi 10 minuti, energia, impostazioni della regolazione, ultimi errori e novità "
             "della versione. {REBOOT} (due pressioni) riavvia lo schermo; una cottura in corso riprende. "
             "«{AT_TITLE}» misura il forno (da 30 a 60 min) e regola da solo la regolazione."),
    "alert": ("Allarme del termostato",
              "Il termostato originale del forno resta al comando. Quando interrompe il calore mentre il "
              "controllore lo chiede, la pagina «{ALERT_TITLE}» lo spiega e si chiude da sola dopo 10 s; "
              "un'icona resta nella barra in alto."),
    "safety": ("Sicurezza",
               "Il controllore comanda resistenze collegate alla rete elettrica: cablaggio solo da parte di una "
               "persona qualificata. Il termostato originale resta in serie e al comando: lo schermo può "
               "spegnere il calore, mai scaldare oltre. Dopo un'interruzione di corrente inferiore a 10 min, una "
               "cottura in corso riprende."),
}

T["hr"] = {
    "lang": "Hrvatski", "title": "Upute za uporabu", "contents": "Sadržaj",
    "intro": "Zaslon osjetljiv na dodir za upravljanje pećnicom Gaggenau EB 838. Ove upute prikazuju svaki "
             "zaslon i njegovu namjenu.",
    "first": ('Prvo uključivanje', [
        'Pri prvom uključivanju, ili nakon vraćanja na tvorničke postavke, pećnica ne poznaje ni Wi-Fi mrežu ni vrijeme. Zaslon vas vodi u nekoliko koraka:',
        ('Uključivanje', 'Ponovno uključite napajanje pećnice. Nakon nekoliko sekundi zaslon se pali s logotipom Gaggenau i zvukom.'),
        ('Jezik', 'Dodirnite svoj jezik. Kasnije se mijenja u {SET_TITLE} > {SET_TAB_SCREEN}.'),
        ('Wi-Fi (preporučeno)', 'Za automatsko vrijeme, Home Assistant i ažuriranja. Mobitelom se spojite na Wi-Fi mrežu „GAGGENAU OVEN xxxx” (bez lozinke; xxxx je svojstven vašoj pećnici). Stranica za postavljanje otvara se sama (inače idite na http://192.168.4.1): odaberite jezik, naziv pećnice, zatim svoju mrežu i njezinu lozinku. Pećnica se spaja, mreža „GAGGENAU OVEN” nestaje i vrijeme se postavlja samo: stranica Datum i vrijeme se zatvara.'),
        ('Bez Wi-Fija: datum i vrijeme', 'Na stranici Datum i vrijeme okretanjem kotačića namjestite dan, mjesec, godinu, sat i minutu (datum ispisan riječima služi za provjeru), zatim pritisnite {BTN_OK}. Uz {SETTIME_LATER} zaslon prikazuje {SPLASH_NO_TIME}: glavni zaslon pojavljuje se tek kad je vrijeme poznato. Wi-Fi se može postaviti i kasnije u {SET_TITLE} > {MENU_WIFI}.'),
        ('Spremno', 'Pojavljuje se glavni zaslon: pećnica je spremna za upotrebu. Za dodavanje Bluetooth sonde pogledajte odjeljak Bluetooth sonda.'),
    ]),
    "main": ("Glavni zaslon",
             "Pokazivač prikazuje temperaturu pećnice i zadanu temperaturu. {BTN_START} pokreće grijanje: prvo"
             " predgrijavanje, zatim mjerač vremena odbrojava kad je pećnica vruća. {BTN_STOP} ga zaustavlja. "
             "Dodirnite zadanu temperaturu ili mjerač vremena da ih promijenite. Dodirnite {MODE_CONVECTION}, "
             "{MODE_BOTTOM} ili {OVEN_GRILL} da odaberete način grijanja; ikona se pomiče dok njezin grijač "
             "grije. {MODE_FAN} nije tipka: ventilator se uvijek vrti s pećnicom. Redak ispod pokazivača "
             "prikazuje Bluetooth sondu (dodirnite za pojedinosti). Ikone gornje trake ili povlačenje otvaraju"
             " izbornik."),
    "setpoint": ("Zadana temperatura i mjerač vremena",
                 "Zadana temperatura: tipke − / +, držite za brzo pomicanje. Povećanje tijekom pečenja vraća na "
                 "predgrijavanje; mjerač vremena nastavlja. Mjerač vremena: valjci sati i minuta ili brzi izbor, "
                 "0 = bez mjerača. Na kraju se pećnica gasi i zvoni."),
    "elements": ("Grijači",
             "Način grijanja bira se na glavnom zaslonu: {MODE_CONVECTION}, samostalno ili uz {MODE_BOTTOM} "
             "ili {OVEN_GRILL} (jedno ili drugo, isti relej). Uvijek ostaje barem jedan. Ovdje namjestite "
             "snagu svakog grijača tipkama − / + i najkraće vrijeme releja; grijač na 0 W je isključen."),
    "probe": ("Bluetooth sonda",
              "Do tri Bluetooth uređaja: sonde za pečenje (K1, Inkbird / iBBQ, MEATER…) i senzori temperature. "
              "Odaberite uređaj na popisu da ga uparite; nepoznati uređaji uče se sami. Stranica prikazuje "
              "temperature vrha i okoline, napunjenost baterije i njezino trajanje."),
    "alarm": ("Alarm vrha",
              "Dodirnite veliku temperaturu vrha da namjestite alarm: „ne ispod” i / ili „ne iznad”. Uključuje "
              "se kad vrh uđe u raspon i zvoni kad iz njega izađe; dodirnite zaslon da ga zaustavite. Alarm nikad "
              "ne djeluje na pećnicu."),
    "menu": ("Izbornik postavki",
             "Osam pločica, svaka sa svojim retkom stanja: {SET_TAB_SCREEN}, {SET_TAB_SOUND}, {SET_TAB_THEME},"
             " {MENU_TIME}, {MENU_BT}, {MENU_WIFI}, {SET_TAB_OVEN}, {SET_TAB_INFO}. Bez dodira 10 s vraća se "
             "glavni zaslon. Zaslon: svjetlina, jezik i ostale postavke prikaza."),
    "sound": ("Zvuk i tema",
              "Zvuk: glasnoća svakog zvuka (kraj predgrijavanja, dodir, kraj pečenja, pokretanje), svaki s "
              "probom. Tema: istaknuta boja zaslona, šest tema ili vlastita nijansa."),
    "wifi": ("Wi-Fi",
             "Pretraživanje i spajanje; pamti se do pet mreža. {WIFI_DISCONNECT} isključuje Wi-Fi, i nakon "
             "ponovnog pokretanja: nema Home Assistanta ni ažuriranja dok se ovdje ponovno ne uključi."),
    "time": ("Datum, vrijeme i mirovanje",
             "Bez mreže namjestite dan, mjesec, godinu, sat i minutu pa pritisnite {BTN_OK}; datum ispisan "
             "riječima služi za provjeru. Nakon 60 s bez dodira, kad je pećnica isključena i ohlađena, zaslon se "
             "zatamni i prikazuje sat; dodir ga budi."),
    "remote": ("Daljinsko upravljanje",
               "Naredba iz Home Assistanta, glasovnog asistenta ili umjetne inteligencije budi zaslon i otvara "
               "prozor „{ORDER_TITLE}”: postignuto stanje i prethodne naredbe, uz tihi klik. Zatvara se sam "
               "nakon 8 s ili na dodir. Asistent može ostaviti i podsjetnik („Okrenuti piletinu” za 20 min): potvrđuje se u ovom prozoru, a zatim prikazuje uz zvono dok se ne dodirne zaslon."),
    "info": ("Info i automatsko podešavanje PID-a",
             "Info: krivulje zadnjih 10 minuta, energija, postavke regulacije, zadnje pogreške i novosti verzije. "
             "{REBOOT} (dva pritiska) ponovno pokreće zaslon; pečenje u tijeku se nastavlja. „{AT_TITLE}” mjeri "
             "pećnicu (30 do 60 min) i sam podešava regulaciju."),
    "alert": ("Upozorenje termostata",
              "Izvorni termostat pećnice ostaje glavni. Kad isključi grijanje dok ga upravljač traži, stranica "
              "„{ALERT_TITLE}” to objašnjava i sama se zatvara nakon 10 s; ikona ostaje u gornjoj traci."),
    "safety": ("Sigurnost",
               "Upravljač uključuje grijače spojene na električnu mrežu: spajanje samo stručna osoba. Izvorni "
               "termostat ostaje u seriji i glavni: zaslon može isključiti grijanje, nikad grijati iznad njega. "
               "Nakon nestanka struje kraćeg od 10 min pečenje u tijeku se nastavlja."),
}

T["uk"] = {
    "lang": "Українська", "title": "Посібник користувача", "contents": "Зміст",
    "intro": "Сенсорний екран керування духовкою Gaggenau EB 838. Посібник показує кожен екран і його "
             "призначення.",
    "first": ('Перше ввімкнення', [
        'Під час першого ввімкнення або після скидання налаштувань духовка не знає ні мережі Wi-Fi, ні часу. Екран проведе вас кількома кроками:',
        ('Ввімкнення', 'Знову подайте живлення на духовку. За кілька секунд екран засвітиться з логотипом Gaggenau і звуком.'),
        ('Мова', 'Торкніться своєї мови. Її можна змінити пізніше в {SET_TITLE} > {SET_TAB_SCREEN}.'),
        ('Wi-Fi (рекомендовано)', "Для автоматичного часу, Home Assistant та оновлень. На телефоні під'єднайтеся до мережі Wi-Fi «GAGGENAU OVEN xxxx» (без пароля; xxxx — власний код вашої духовки). Сторінка налаштування відкриється сама (інакше перейдіть на http://192.168.4.1): виберіть мову, назву духовки, потім свою мережу та її пароль. Духовка під'єднається, мережа «GAGGENAU OVEN» зникне, а час встановиться сам: сторінка дати й часу закриється."),
        ('Без Wi-Fi: дата й час', "На сторінці дати й часу встановіть, прокручуючи коліщата, день, місяць, рік, години та хвилини (дата словами допомагає перевірити), потім натисніть {BTN_OK}. Після {SETTIME_LATER} екран показує {SPLASH_NO_TIME}: головний екран з'являється лише тоді, коли час відомий. Wi-Fi можна налаштувати й пізніше в {SET_TITLE} > {MENU_WIFI}."),
        ('Готово', "З'являється головний екран: духовкою можна користуватися. Щоб додати Bluetooth-зонд, див. розділ про Bluetooth-зонд."),
    ]),
    "main": ("Головний екран",
             "Шкала показує температуру духовки й задану температуру. {BTN_START} вмикає нагрів: спершу "
             "розігрів, потім таймер відлічує, коли духовка гаряча. {BTN_STOP} зупиняє його. Торкніться "
             "заданої температури або таймера, щоб змінити їх. Торкніться {MODE_CONVECTION}, {MODE_BOTTOM} або"
             " {OVEN_GRILL}, щоб вибрати спосіб нагріву; значок рухається, коли його елемент гріє. {MODE_FAN} "
             "— не кнопка: вентилятор завжди працює разом із духовкою. Рядок під шкалою показує Bluetooth-щуп "
             "(торкніться для подробиць). Значки верхньої панелі або змах відкривають меню."),
    "setpoint": ("Задана температура й таймер",
                 "Задана температура: кнопки − / +, утримуйте для швидкої зміни. Підвищення під час готування "
                 "повертає до розігріву; таймер продовжує. Таймер: барабани годин і хвилин або швидкий вибір, "
                 "0 = без таймера. Наприкінці духовка вимикається й дзвонить."),
    "elements": ("Нагрівальні елементи",
             "Спосіб нагріву вибирають на головному екрані: {MODE_CONVECTION}, окремо або разом із "
             "{MODE_BOTTOM} чи {OVEN_GRILL} (одне з двох, одне реле). Щонайменше один завжди ввімкнений. Тут "
             "задайте потужність кожного елемента кнопками − / + і мінімальний час реле; елемент на 0 Вт "
             "вимкнено."),
    "probe": ("Bluetooth-щуп",
              "До трьох пристроїв Bluetooth: кулінарні щупи (K1, Inkbird / iBBQ, MEATER…) і датчики "
              "температури. Виберіть пристрій у списку, щоб під'єднати його; невідомі пристрої вивчаються "
              "самостійно. Сторінка показує температуру кінчика й довкілля, заряд батареї та час роботи."),
    "alarm": ("Сигнал кінчика",
              "Торкніться великої температури кінчика, щоб налаштувати сигнал: «не нижче» та / або «не вище». "
              "Він вмикається, коли кінчик потрапляє в діапазон, і дзвонить, коли виходить з нього; торкніться "
              "екрана, щоб зупинити. Сигнал ніколи не впливає на духовку."),
    "menu": ("Меню налаштувань",
             "Вісім плиток, кожна з рядком стану: {SET_TAB_SCREEN}, {SET_TAB_SOUND}, {SET_TAB_THEME}, "
             "{MENU_TIME}, {MENU_BT}, {MENU_WIFI}, {SET_TAB_OVEN}, {SET_TAB_INFO}. Без дотику протягом 10 с "
             "повертається головний екран. Екран: яскравість, мова та інші параметри відображення."),
    "sound": ("Звук і тема",
              "Звук: гучність кожного звуку (кінець розігріву, дотик, кінець готування, запуск), кожен із "
              "перевіркою. Тема: акцентний колір екрана, шість тем або власний відтінок."),
    "wifi": ("Wi-Fi",
             "Пошук і під'єднання; запам'ятовується до п'яти мереж. {WIFI_DISCONNECT} вимикає Wi-Fi, навіть "
             "після перезапуску: без Home Assistant і оновлень, доки його тут знову не ввімкнуть."),
    "time": ("Дата, час і сон",
             "Без мережі встановіть день, місяць, рік, годину й хвилину та натисніть {BTN_OK}; дата словами "
             "допомагає перевірити. Через 60 с без дотику, коли духовку вимкнено й охолоджено, екран тьмяніє й "
             "показує годинник; дотик пробуджує його."),
    "remote": ("Дистанційне керування",
               "Команда з Home Assistant, від голосового асистента або ШІ пробуджує екран і відкриває вікно "
               "«{ORDER_TITLE}»: досягнутий стан і попередні команди, з тихим клацанням. Воно закривається "
               "саме через 8 с або від дотику. Асистент також може залишити нагадування («Перевернути курку» через 20 хв): воно підтверджується в цьому вікні, а потім показується з дзвінком, доки не торкнутися екрана."),
    "info": ("Інфо й автоналаштування ПІД",
             "Інфо: графіки за останні 10 хвилин, енергія, параметри регулювання, останні помилки й новинки "
             "версії. {REBOOT} (двічі натиснути) перезапускає екран; готування, що триває, продовжується. "
             "«{AT_TITLE}» вимірює духовку (30–60 хв) і саме налаштовує регулювання."),
    "alert": ("Попередження термостата",
              "Оригінальний термостат духовки залишається головним. Коли він вимикає нагрів, а контролер його "
              "просить, сторінка «{ALERT_TITLE}» пояснює це й закривається сама через 10 с; значок лишається на "
              "верхній панелі."),
    "safety": ("Безпека",
               "Контролер вмикає нагрівальні елементи від мережі: підключення лише кваліфікованим фахівцем. "
               "Оригінальний термостат лишається послідовно й головним: екран може вимкнути нагрів, але ніколи "
               "не гріти понад нього. Після вимкнення живлення до 10 хв готування, що триває, продовжується."),
}

I18N_ORDER = ["fr", "en", "de", "als", "es", "pt", "it", "hr", "uk"]   # columns of firmware/core/i18n.h (LANG_*)
ORDER = ["en", "als", "fr", "de", "es", "pt", "it", "hr", "uk"]        # order of the guide
