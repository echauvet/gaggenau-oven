// On-screen text: French (default) and English.
//
// Every text the display shows is listed below once, with its key and one
// column per language. Code uses tr(S_KEY) instead of a string literal; in
// four.yaml a static label reads:
//     text: !lambda "return std::string(tr(S_KEY));"
//
// NOT covered on purpose: log messages (ESP_LOGx), Home Assistant entity
// names and states (kept in English), numbers, icons and the language
// names on the language buttons (always shown in their own language).
//
// Changing language at run time: set_language script in four.yaml. It calls
// i18n_relabel() on every page (labels showing a table text are switched to
// the new language), then reruns the scripts that build the dynamic texts.
//
// Rules for every language:
//   - format strings (%d, %s...) keep the same specifiers in the same order:
//     the argument list in the code is shared;
//   - texts must stay unique within a column (i18n_relabel finds the key
//     from the text), unless two keys have the same text in every column
//     (e.g. "IGNORER" / "IGNORE");
//   - every character must exist in the `glyphs:` of the font used
//     (four.yaml), otherwise it is drawn as an empty box. The uppercase
//     state labels only have A-Z, accented capitals and space, plus digits
//     (txt_b16) or comma (txt_b22); "œ" / "Œ" exist in txt_12 only.
//
// Adding a third language: add a column to every X(...) line (the compiler
// refuses a line missing it), a value in `Lang`, a table in I18N_TABLES,
// and a button / option in four.yaml.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include "lvgl.h"

// clang-format off
#define I18N_STRINGS(X) \
  /* ---- Main screen: oven state, start button, time block ---- */ \
  X(S_STATE_OFF,        "ARRÊT",            "OFF") \
  X(S_STATE_PREHEAT,    "PRÉCHAUFFAGE",     "PREHEATING") \
  X(S_STATE_COOKING,    "CUISSON",          "COOKING") \
  X(S_STATE_COOLING,    "REFROIDISSEMENT",  "COOLING") \
  X(S_BTN_START,        "DÉMARRER",         "START") \
  X(S_BTN_STOP,         "ARRÊTER",          "STOP") \
  X(S_BTN_OK,           "VALIDER",          "CONFIRM") \
  X(S_TIME_READY_IN,    "PRÊT DANS",        "READY IN") \
  X(S_TIME_REMAINING,   "RESTE",            "REMAINING") \
  X(S_TIME_DURATION,    "DURÉE",            "ELAPSED") \
  X(S_TIME_DONE_SINCE,  "TERMINÉ DEPUIS",   "DONE FOR") \
  X(S_TIME_TIMER,       "MINUTEUR",         "TIMER") \
  X(S_FMT_END_AT,       "Fin prévue à %s", "Ends at %s") \
  X(S_SETPOINT,         "Consigne",         "Target") \
  X(S_SP_HINT,          "Appui long sur - / + pour défiler", "Hold - / + to scroll") \
  \
  /* ---- Sleep screen ---- */ \
  X(S_DAY_SUN, "Dimanche", "Sunday") X(S_DAY_MON, "Lundi", "Monday") X(S_DAY_TUE, "Mardi", "Tuesday") \
  X(S_DAY_WED, "Mercredi", "Wednesday") X(S_DAY_THU, "Jeudi", "Thursday") X(S_DAY_FRI, "Vendredi", "Friday") \
  X(S_DAY_SAT, "Samedi", "Saturday") \
  X(S_MONTH_JAN, "janvier", "January") X(S_MONTH_FEB, "février", "February") X(S_MONTH_MAR, "mars", "March") \
  X(S_MONTH_APR, "avril", "April") X(S_MONTH_MAY, "mai", "May") X(S_MONTH_JUN, "juin", "June") \
  X(S_MONTH_JUL, "juillet", "July") X(S_MONTH_AUG, "août", "August") X(S_MONTH_SEP, "septembre", "September") \
  X(S_MONTH_OCT, "octobre", "October") X(S_MONTH_NOV, "novembre", "November") X(S_MONTH_DEC, "décembre", "December") \
  X(S_FMT_SLEEP_COOLING, "Refroidissement  %.1f°", "Cooling down  %.1f°") \
  \
  /* ---- OTA update page ---- */ \
  X(S_OTA_TITLE,        "MISE À JOUR",               "UPDATE") \
  X(S_OTA_DONT_UNPLUG,  "NE PAS DÉBRANCHER LE FOUR", "DO NOT UNPLUG THE OVEN") \
  X(S_FMT_OTA_VERSIONS, "Version %s vers %s", "Version %s to %s") \
  X(S_OTA_CONFIRM_TITLE, "NOUVEAU FIRMWARE", "NEW FIRMWARE") \
  X(S_FMT_OTA_CURRENT,  "Actuelle : %s   %s", "Current: %s   %s") \
  X(S_FMT_OTA_NEW,      "Nouvelle : %s   %s", "New: %s   %s") \
  X(S_OTA_INSTRUMENTED, "Contient de l'instrumentation de diagnostic", "Includes diagnostic instrumentation") \
  X(S_OTA_INSTALL_IN,   "Installation dans", "Installing in") \
  X(S_OTA_CANCEL,       "ANNULER",            "CANCEL") \
  X(S_OTA_CANCELLED,    "MISE À JOUR ANNULÉE", "UPDATE CANCELLED") \
  X(S_OTA_DONE,         "TERMINÉ, REDÉMARRAGE",      "DONE, RESTARTING") \
  X(S_OTA_FAILED,       "ÉCHEC DE LA MISE À JOUR",   "UPDATE FAILED") \
  \
  /* ---- Timer page ---- */ \
  X(S_TMR_TITLE,        "Minuteur",        "Timer") \
  X(S_TMR_HINT,         "Démarre quand le four est chaud", "Starts when the oven is hot") \
  X(S_TMR_NONE,         "Sans minuteur",   "No timer") \
  X(S_TMR_PRESET_NONE,  "Sans",            "None") \
  X(S_TMR_PRESET_10,    "10 min",          "10 min") \
  X(S_TMR_PRESET_20,    "20 min",          "20 min") \
  X(S_TMR_PRESET_30,    "30 min",          "30 min") \
  X(S_TMR_PRESET_45,    "45 min",          "45 min") \
  X(S_TMR_PRESET_60,    "1 h",             "1 hr") \
  X(S_TMR_PRESET_90,    "1 h 30",          "1 hr 30") \
  X(S_TMR_PRESET_120,   "2 h",             "2 hr") \
  X(S_UNIT_H,           "h",               "hr") \
  X(S_UNIT_MIN,         "min",             "min") \
  X(S_TMR_REMAINING_PREFIX, "Reste ",      "Remaining ") \
  X(S_FMT_TMR_SUM_MIN,  "%s%d min",        "%s%d min") \
  X(S_FMT_TMR_SUM_HM,   "%s%d h %02d",     "%s%d hr %02d") \
  X(S_FMT_TMR_MIN,      "Minuteur  %d min",  "Timer  %d min") \
  X(S_FMT_TMR_HM,       "Minuteur  %dh%02d", "Timer  %dh%02d") \
  X(S_FMT_TMR_REMAINING,  "Reste %s",             "%s left") \
  X(S_FMT_TMR_COOKING_FOR, "En cuisson depuis %s", "Cooking for %s") \
  \
  /* ---- Oven thermostat alert page ---- */ \
  X(S_ALERT_TITLE,      "Thermostat du four", "Oven thermostat") \
  X(S_ALERT_BTN_IGNORE, "IGNORER",            "IGNORE") \
  X(S_ALERT_BTN_STOP_OVEN, "ARRÊTER LE FOUR", "STOP THE OVEN") \
  X(S_ALERT_BLOCKED,    "CHAUFFE BLOQUÉE",    "HEATING BLOCKED") \
  X(S_ALERT_RESTORED,   "CHAUFFE RÉTABLIE",   "HEATING RESTORED") \
  X(S_ALERT_SUMMARY_BLOCKED, \
    "La chauffe est commandée mais la température ne monte pas comme prévu.", \
    "Heating is on but the temperature is not rising as expected.") \
  X(S_ALERT_SUMMARY_RESTORED, \
    "La température suit de nouveau la chauffe.", \
    "The temperature follows the heating again.") \
  X(S_FMT_ALERT_BODY, \
    "%s\n\n" \
    "DERNIER BILAN (3 MIN)\n" \
    "Relais de chauffe fermé %d %% du temps. Montée attendue +%.1f °C, montée " \
    "mesurée %+.1f °C. Température %.1f °C pour une consigne de %d °C.\n\n" \
    "CAUSE PROBABLE\n" \
    "Le thermostat d'origine du four est resté en série avec les résistances. " \
    "Quand sa propre consigne est plus basse que celle de l'écran, il ouvre le " \
    "circuit et coupe la chauffe, même avec les relais fermés.\n\n" \
    "QUE FAIRE\n" \
    "Tourner le bouton du thermostat du four au maximum (au moins au-dessus de " \
    "%d °C). La régulation de l'écran reprend alors seule et l'alerte disparaît " \
    "quand la température suit de nouveau.\n\n" \
    "Autres causes possibles : limiteur de sécurité déclenché, résistance ou " \
    "fil coupé, porte restée ouverte.%s", \
    "%s\n\n" \
    "LAST CHECK (3 MIN)\n" \
    "Heating relay closed %d %% of the time. Expected rise +%.1f °C, measured " \
    "rise %+.1f °C. Temperature %.1f °C for a target of %d °C.\n\n" \
    "PROBABLE CAUSE\n" \
    "The oven's original thermostat is still wired in series with the heating " \
    "elements. When its own setting is lower than the screen's target, it opens " \
    "the circuit and cuts the heating, even with the relays closed.\n\n" \
    "WHAT TO DO\n" \
    "Turn the oven's thermostat knob to maximum (at least above " \
    "%d °C). The screen's control then resumes on its own and the alert clears " \
    "once the temperature follows again.\n\n" \
    "Other possible causes: safety cut-out tripped, heating element or " \
    "wire broken, door left open.%s") \
  X(S_ALERT_SIM_NOTE, \
    "\n\nSimulation : le thermostat d'origine est émulé (réglage \"Thermostat " \
    "d'origine (simulation)\" dans Home Assistant).", \
    "\n\nSimulation: the original thermostat is emulated (\"Original " \
    "thermostat (simulation)\" setting in Home Assistant).") \
  \
  /* ---- PID autotune page ---- */ \
  X(S_AT_TITLE,         "Auto-réglage PID",   "PID autotune") \
  X(S_AT_POWER_LABEL,   "Puissance d'essai",  "Test power") \
  X(S_AT_BAND_LABEL,    "Bande de bruit",     "Noise band") \
  X(S_FMT_AT_POWER,     "Puissance d'essai : %d %%", "Test power: %d %%") \
  X(S_FMT_AT_BAND,      "Bande de bruit : %.1f °C",  "Noise band: %.1f °C") \
  X(S_AT_BTN_START,     "LANCER L'ESSAI",     "START TEST") \
  X(S_AT_BTN_CANCEL,    "ANNULER L'ESSAI",    "CANCEL TEST") \
  X(S_AT_BTN_FACTORY,   "GAINS D'USINE",      "FACTORY GAINS") \
  X(S_AT_STATE_RUNNING, "EN COURS",           "RUNNING") \
  X(S_AT_STATE_READY,   "PRÊT",               "READY") \
  X(S_AT_STATE_OVEN_OFF, "FOUR ARRÊTÉ",       "OVEN OFF") \
  X(S_FMT_AT_PW_CONVECTION, "chaleur pulsée %d W", "convection %d W") \
  X(S_FMT_AT_PW_GRILL,  " + grill %d W",      " + grill %d W") \
  X(S_FMT_AT_PW_BOTTOM, " + sole %d W",       " + bottom heat %d W") \
  X(S_FMT_AT_GAINS, \
    "Puissance en service : %s.\n" \
    "Gains appliqués : Kp %.4f, Ki %.6f, Kd %.3f.\n" \
    "Gains de base : Kp %.4f, Ki %.6f, Kd %.3f, établis pour %d W (%s), " \
    "multipliés par %d / %d = %.2f pour la puissance en service.", \
    "Power in use: %s.\n" \
    "Applied gains: Kp %.4f, Ki %.6f, Kd %.3f.\n" \
    "Base gains: Kp %.4f, Ki %.6f, Kd %.3f, set for %d W (%s), " \
    "multiplied by %d / %d = %.2f for the power in use.") \
  X(S_AT_GAINS_SRC_AUTO,    "auto-réglage",                 "autotune") \
  X(S_AT_GAINS_SRC_FACTORY, "usine, validés en simulation", "factory, validated in simulation") \
  X(S_FMT_AT_REPORT, \
    "RAPPORT DU DERNIER AUTO-RÉGLAGE\n" \
    "Essai terminé en %d min %02d s, consigne %d °C, puissance d'essai %d %%, " \
    "bande de bruit %.1f °C.\n" \
    "Mesures : période des oscillations Pu = %.0f s, gain critique Ku = %.3f.\n\n" \
    "AJUSTEMENT DES GAINS DE BASE (anciens -> nouveaux)\n" \
    "Kp : %.4f -> %.4f (%+.0f %%) : réaction %s à l'écart.\n" \
    "Ki : %.6f -> %.6f (%+.0f %%) : écarts durables rattrapés %s.\n" \
    "Kd : %.3f -> %.3f (%+.0f %%) : freinage %s à l'approche de la consigne.\n" \
    "Puissance de référence : %d W -> %d W (pourcentages calculés à puissance égale).\n\n" \
    "Les nouveaux gains sont en service et mémorisés. GAINS D'USINE revient aux " \
    "anciens réglages d'origine.\n\n%s\n%s", \
    "LAST AUTOTUNE REPORT\n" \
    "Test finished in %d min %02d s, target %d °C, test power %d %%, " \
    "noise band %.1f °C.\n" \
    "Measurements: oscillation period Pu = %.0f s, ultimate gain Ku = %.3f.\n\n" \
    "BASE GAIN ADJUSTMENT (old -> new)\n" \
    "Kp: %.4f -> %.4f (%+.0f %%): %s reaction to the error.\n" \
    "Ki: %.6f -> %.6f (%+.0f %%): lasting errors corrected %s.\n" \
    "Kd: %.3f -> %.3f (%+.0f %%): %s braking when nearing the target.\n" \
    "Reference power: %d W -> %d W (percentages computed at equal power).\n\n" \
    "The new gains are in use and saved. FACTORY GAINS goes back to the " \
    "original settings.\n\n%s\n%s") \
  X(S_AT_KP_UP,   "plus vive",   "livelier") \
  X(S_AT_KP_DOWN, "plus douce",  "gentler") \
  X(S_AT_KI_UP,   "plus vite",   "faster") \
  X(S_AT_KI_DOWN, "plus lentement (moins de dépassement)", "more slowly (less overshoot)") \
  X(S_AT_KD_UP,   "plus fort",   "stronger") \
  X(S_AT_KD_DOWN, "plus léger",  "lighter") \
  X(S_AT_NEXT_READY, "Prêt : un nouvel essai peut être lancé.", "Ready: a new test can be started.") \
  X(S_AT_NEXT_START, \
    "Un nouvel essai peut être lancé (il démarre le four si besoin).", \
    "A new test can be started (it starts the oven if needed).") \
  X(S_FMT_AT_RUNNING, \
    "ESSAI EN COURS DEPUIS %u MIN %02u S\n" \
    "Température %.1f °C, consigne %d °C (écart %+.1f °C).\n" \
    "Phase : %s.\n" \
    "Puissance en service : %s.\n\n" \
    "Le PID est mis de côté : la chauffe est commandée en tout ou rien. Sous " \
    "la consigne moins %.1f °C, le four reçoit %d %% de %d W, soit %d W en " \
    "moyenne (relais modulé) ; au-dessus de la consigne plus %.1f °C, 0 %%. " \
    "Les gains obtenus seront établis pour %d W. La température " \
    "oscille donc autour de la consigne.\n\n" \
    "Quand plusieurs oscillations successives ont la même période Pu et la " \
    "même amplitude a, ESPHome calcule le gain critique Ku = 4 x %d %% / (pi x a). " \
    "Les gains sont alors fixés selon la règle \"sans dépassement\" : " \
    "Kp = 0,2 Ku, Ki = 0,4 Ku / Pu, Kd = 0,066 Ku x Pu, ramenés à la puissance " \
    "en service, mémorisés, et le PID reprend la main.\n\n" \
    "Ne pas ouvrir la porte ni changer la consigne pendant l'essai. Annuler ou " \
    "arrêter le four laisse les gains inchangés.", \
    "TEST RUNNING FOR %u MIN %02u S\n" \
    "Temperature %.1f °C, target %d °C (error %+.1f °C).\n" \
    "Phase: %s.\n" \
    "Power in use: %s.\n\n" \
    "The PID is set aside: heating is switched on or off. Below " \
    "the target minus %.1f °C, the oven gets %d %% of %d W, i.e. %d W on " \
    "average (modulated relay); above the target plus %.1f °C, 0 %%. " \
    "The resulting gains will be set for %d W. The temperature " \
    "therefore oscillates around the target.\n\n" \
    "When several successive oscillations have the same period Pu and the " \
    "same amplitude a, ESPHome computes the ultimate gain Ku = 4 x %d %% / (pi x a). " \
    "The gains then follow the \"no overshoot\" rule: " \
    "Kp = 0.2 Ku, Ki = 0.4 Ku / Pu, Kd = 0.066 Ku x Pu, scaled to the power " \
    "in use, saved, and the PID takes over again.\n\n" \
    "Do not open the door or change the target during the test. Cancelling or " \
    "stopping the oven leaves the gains unchanged.") \
  X(S_AT_PHASE_ARMED, \
    "montée à pleine puissance (PID), l'essai démarre à la consigne - 5 °C", \
    "heating up at full power (PID), the test starts at target - 5 °C") \
  X(S_AT_PHASE_HEAT,  "chauffe (puissance d'essai)", "heating (test power)") \
  X(S_AT_PHASE_COOL,  "refroidissement (0 %)",       "cooling (0 %)") \
  X(S_FMT_AT_IDLE, \
    "%s\n%s\n\n" \
    "MÉTHODE DU RELAIS (Astrom-Hagglund)\n" \
    "Au lancement, le PID est mis de côté et la chauffe passe en tout ou rien : " \
    "puissance d'essai sous la consigne, 0 %% au-dessus, avec une bande de bruit " \
    "pour ignorer les petites fluctuations de la sonde. La température oscille " \
    "alors régulièrement autour de la consigne.\n\n" \
    "Après plusieurs cycles stables, la période Pu et l'amplitude a des " \
    "oscillations donnent le gain critique Ku = 4 x puissance / (pi x a). Les " \
    "gains en sont déduits (règle \"sans dépassement\" : Kp = 0,2 Ku, " \
    "Ki = 0,4 Ku / Pu, Kd = 0,066 Ku x Pu), adaptés à la puissance en service " \
    "et mémorisés.\n\n" \
    "Puissance d'essai : plus forte, oscillations plus amples et essai plus " \
    "court. Bande de bruit : à augmenter si la sonde est bruitée.\n" \
    "Durée typique : 30 à 60 min. Porte fermée, four vide ou avec la charge " \
    "habituelle.", \
    "%s\n%s\n\n" \
    "RELAY METHOD (Astrom-Hagglund)\n" \
    "At start, the PID is set aside and heating becomes on/off: " \
    "test power below the target, 0 %% above, with a noise band " \
    "to ignore small probe fluctuations. The temperature then oscillates " \
    "steadily around the target.\n\n" \
    "After several stable cycles, the period Pu and the amplitude a of the " \
    "oscillations give the ultimate gain Ku = 4 x power / (pi x a). The " \
    "gains are derived from it (\"no overshoot\" rule: Kp = 0.2 Ku, " \
    "Ki = 0.4 Ku / Pu, Kd = 0.066 Ku x Pu), scaled to the power in use " \
    "and saved.\n\n" \
    "Test power: higher means wider oscillations and a shorter " \
    "test. Noise band: increase it if the probe is noisy.\n" \
    "Typical duration: 30 to 60 min. Door closed, oven empty or with its usual " \
    "load.") \
  X(S_AT_IDLE_READY, \
    "Prêt : le four est à la consigne, l'essai peut être lancé.", \
    "Ready: the oven is at the target, the test can be started.") \
  X(S_AT_IDLE_PREHEAT, \
    "Préchauffage en cours : l'essai peut être lancé maintenant, il " \
    "commence par la montée en température.", \
    "Preheating: the test can be started now, it " \
    "begins with the heat-up.") \
  X(S_AT_IDLE_OFF, \
    "Four arrêté : LANCER L'ESSAI démarre le four à la consigne " \
    "actuelle, et l'essai commence par le préchauffage.", \
    "Oven off: START TEST starts the oven at the current " \
    "target, and the test begins with preheating.") \
  \
  /* ---- Settings: menu, page titles and common notes ---- */ \
  X(S_SET_TITLE,        "Réglages", "Settings") \
  X(S_SET_TAB_OVEN,     "Four",     "Oven") \
  X(S_SET_TAB_INFO,     "Infos",    "Info") \
  X(S_SET_TAB_SCREEN,   "Écran",    "Display") \
  X(S_SET_TAB_THEME,    "Thème",    "Theme") \
  X(S_SET_TAB_SOUND,    "Son",      "Sound") \
  X(S_MENU_WIFI,        "Wi-Fi",    "Wi-Fi") \
  X(S_MENU_BT,          "Sonde BT", "BT probe") \
  X(S_SET_SAVED_NOTE,   "Réglages enregistrés automatiquement", "Settings saved automatically") \
  \
  /* ---- Settings > Display ---- */ \
  X(S_SET_BRIGHTNESS,   "Luminosité",          "Brightness") \
  X(S_SET_TOUCH,        "Sensibilité tactile", "Touch sensitivity") \
  X(S_SET_LANGUAGE,     "Langue",              "Language") \
  X(S_SET_BRIGHTNESS_NOTE, "Luminosité remise au maximum à chaque démarrage", "Brightness reset to maximum at every start") \
  \
  /* ---- Settings > Sound ---- */ \
  X(S_SND_PREHEAT,      "Préchauffage",   "Preheat done") \
  X(S_SND_DONE,         "Fin de cuisson", "Cooking done") \
  X(S_SND_KEYS,         "Touches",        "Keys") \
  X(S_SND_SPLASH,       "Démarrage",      "Startup") \
  X(S_SND_SAVED_NOTE,   "Volumes enregistrés automatiquement", "Volumes saved automatically") \
  \
  /* ---- Settings > Theme (color names are the same in both languages) ---- */ \
  X(S_THEME_ACCENT,     "Couleur d'accent", "Accent color") \
  X(S_THEME_ACCENT_HINT, "Jauge, consigne, boutons et curseurs", "Gauge, target, buttons and sliders") \
  X(S_THEME_SNOW,       "Neige de Noël",    "Christmas snow") \
  X(S_THEME_COPPER,     "Copper",   "Copper") \
  X(S_THEME_RUBY,       "Ruby",     "Ruby") \
  X(S_THEME_GLACIER,    "Glacier",  "Glacier") \
  X(S_THEME_EMERALD,    "Emerald",  "Emerald") \
  X(S_THEME_AMETHYST,   "Amethyst", "Amethyst") \
  X(S_THEME_GOLD,       "Gold",     "Gold") \
  X(S_THEME_CUSTOM,     "Couleur libre", "Custom color") \
  \
  /* ---- Settings > Oven ---- */ \
  X(S_OVEN_CONVECTION,  "Chaleur pulsée", "Convection") \
  X(S_OVEN_GRILL,       "Grill",          "Grill") \
  X(S_OVEN_BOTTOM,      "Sole",           "Bottom heat") \
  X(S_OVEN_RELAY_MIN,   "Durée minimale des relais", "Minimum relay time") \
  X(S_POWER_UNPLUGGED,  "Débranchée",     "Disconnected") \
  \
  /* ---- Settings > Info: oven name, system, network ---- */ \
  X(S_OVEN_NAME,        "Nom du four",            "Oven name") \
  X(S_OVEN_NAME_NONE,   "(sans nom)",             "(no name)") \
  X(S_BTN_EDIT,         "MODIFIER",               "EDIT") \
  X(S_INFO_SYSTEM,      "SYSTÈME",        "SYSTEM") \
  X(S_INFO_NETWORK,     "RÉSEAU ET ÉTAT", "NETWORK AND STATUS") \
  X(S_INFO_SYSTEM_LABELS, \
    "Appareil\nESPHome\nVersion\nPuce\nProcesseur\nFlash\nPSRAM\nRAM\nLVGL", \
    "Device\nESPHome\nVersion\nChip\nProcessor\nFlash\nPSRAM\nRAM\nLVGL") \
  X(S_INFO_NETWORK_LABELS, \
    "Wi-Fi\nSignal\nAdresse IP\nMAC\nHome Assist.\nEn marche\nRedémarrage\nSonde\nÉcran", \
    "Wi-Fi\nSignal\nIP address\nMAC\nHome Assist.\nUptime\nLast reboot\nProbe\nDisplay") \
  X(S_FMT_INFO_SYSTEM, \
    "%s\n%s\nv%s, %s\nESP32-S3 v%d.%d, %d cœurs\n%d MHz : %s\n%u Mo (QIO)\n%s\n%s\n%d.%d.%d", \
    "%s\n%s\nv%s, %s\nESP32-S3 v%d.%d, %d cores\n%d MHz: %s\n%u MB (QIO)\n%s\n%s\n%d.%d.%d") \
  X(S_FMT_MEM_USED,     "%s / %s (%d %%)",   "%s / %s (%d %%)") \
  X(S_FMT_UPTIME_DAYS,  "%u j %02u:%02u", "%u d %02u:%02u") \
  X(S_FMT_SIZE_MB,      "%.1f Mo",        "%.1f MB") \
  X(S_FMT_SIZE_KB,      "%u Ko",          "%u KB") \
  X(S_INFO_HA_CONNECTED,    "Connecté",     "Connected") \
  X(S_INFO_HA_DISCONNECTED, "Non connecté", "Not connected") \
  X(S_INFO_PROBE_EMULATED,  "Émulée",       "Emulated") \
  X(S_INFO_PROBE_FAULT,     "Réelle, en défaut", "Real, faulty") \
  X(S_INFO_PROBE_REAL_RELAYS_ON,  "Réelle, relais actifs", "Real, relays active") \
  X(S_INFO_PROBE_REAL_RELAYS_EMU, "Réelle, relais émulés", "Real, relays emulated") \
  X(S_RST_POWERON,      "Mise sous tension",     "Power on") \
  X(S_RST_SW,           "Logiciel (OTA, reset)", "Software (OTA, reset)") \
  X(S_RST_PANIC,        "Erreur (panique)",      "Error (panic)") \
  X(S_RST_WDT,          "Chien de garde",        "Watchdog") \
  X(S_RST_BROWNOUT,     "Baisse de tension",     "Brownout") \
  X(S_RST_DEEPSLEEP,    "Sortie de veille",      "Wake from sleep") \
  X(S_RST_EXT,          "Bouton reset",          "Reset button") \
  X(S_RST_UNKNOWN,      "Inconnue",              "Unknown") \
  \
  /* ---- Settings > Info: probe and relays, Bluetooth timeout, CPU / RAM monitor ---- */ \
  X(S_INFO_HW,          "SONDE ET RELAIS",       "PROBE AND RELAYS") \
  X(S_INFO_HW_PROBE,    "Sonde de température réelle", "Real temperature probe") \
  X(S_INFO_HW_RELAYS,   "Relais réels (résistances)",  "Real relays (heating elements)") \
  X(S_HW_PROBE_EMULATED_SIM, "Émulée (simulation)", "Emulated (simulation)") \
  X(S_HW_PROBE_NONE,    "Émulée : aucune sonde réelle installée", "Emulated: no real probe installed") \
  X(S_HW_PROBE_OK,      "Réelle : mesure valide", "Real: valid reading") \
  X(S_HW_PROBE_FAULT,   "Réelle, EN DÉFAUT : chauffe interdite", "Real, FAULTY: heating blocked") \
  X(S_HW_RELAYS_REAL,   "Réels : les résistances chauffent vraiment", "Real: the elements really heat") \
  X(S_HW_RELAYS_REAL_EMU_PROBE, "Réels, sonde émulée : thermostat du four maître", "Real, emulated probe: oven thermostat in charge") \
  X(S_HW_RELAYS_NOT_DETECTED,   "Émulés : relais non détectés (IO11 / IO21)", "Emulated: relays not detected (IO11 / IO21)") \
  X(S_HW_RELAYS_EMULATED,       "Émulés : aucune résistance alimentée", "Emulated: no element powered") \
  X(S_HW_RELAYS_PROBE_FAULT,    "Émulés : sonde réelle en défaut", "Emulated: real probe faulty") \
  X(S_INFO_PROBE_TIMEOUT, "Sondes BT hors ligne après", "BT probes offline after") \
  X(S_INFO_PERF,        "Moniteur CPU et RAM à l'écran", "On-screen CPU and RAM monitor") \
  X(S_INFO_PERF_DESC,   "En bas à gauche, sur toutes les pages", "Bottom left, on every page") \
  X(S_FMT_PERF_OVERLAY, "CPU %d %% / %d %%   SRAM libre %s", "CPU %d%% / %d%%   free SRAM %s") \
  \
  /* ---- Settings > Info: CPU per task (diagnostic instrumentation only) ---- */ \
  X(S_INFO_TASKS_TITLE, "CPU PAR TÂCHE, EN % D'UN CŒUR (2 S)", "CPU PER TASK, IN % OF ONE CORE (2 S)") \
  X(S_INFO_TASK_COL_NAME, "Tâche", "Task") \
  X(S_INFO_TASK_COL_CORE, "Cœur", "Core") \
  X(S_INFO_TASK_COL_CPU,  "Charge", "Load") \
  X(S_INFO_TASK_LVGL,   "dont affichage LVGL", "of which LVGL display") \
  X(S_INFO_TASK_REST,   "dont reste d'ESPHome", "of which rest of ESPHome") \
  \
  /* ---- Settings > Info: charts, energy, PID, errors, release notes ---- */ \
  X(S_INFO_CHART_TEMP,  "TEMPÉRATURE ET CONSIGNE (10 MIN)", "TEMPERATURE AND TARGET (10 MIN)") \
  X(S_INFO_CHART_RELAYS, "Relais",      "Relays") \
  X(S_INFO_CHART_PID,    "Demande PID", "PID demand") \
  X(S_INFO_CHART_HEATING, "Chauffe", "Heating") \
  X(S_FMT_CHART_SETPOINT, "Consigne %d°", "Target %d°") \
  X(S_INFO_CHART_POWER, "PUISSANCE DES RÉSISTANCES, EN W (10 MIN)", "HEATING ELEMENT POWER, IN W (10 MIN)") \
  X(S_INFO_ENERGY,      "CONSOMMATION",     "ENERGY USE") \
  X(S_ENERGY_RESET,     "REMETTRE À ZÉRO",  "RESET TO ZERO") \
  X(S_ENERGY_RESET_CONFIRM, "CONFIRMER ?",  "CONFIRM?") \
  X(S_ENERGY_LAST_NONE, "Dernier cycle : aucun", "Last cycle: none") \
  X(S_FMT_ENERGY_ENDED, ", fini à %s", ", ended at %s") \
  X(S_FMT_ENERGY_LAST,  "Dernier cycle : %.1f kWh (%dh%02d%s)", "Last cycle: %.1f kWh (%dh%02d%s)") \
  X(S_FMT_ENERGY_RUNNING, "\nCycle en cours : %.1f kWh", "\nCurrent cycle: %.1f kWh") \
  X(S_FMT_ENERGY_TOTAL_SINCE, "\nTotal : %.1f kWh depuis le %02d/%02d/%04d", "\nTotal: %.1f kWh since %02d/%02d/%04d") \
  X(S_FMT_ENERGY_TOTAL, "\nTotal : %.1f kWh", "\nTotal: %.1f kWh") \
  X(S_INFO_PID,         "RÉGULATION PID",   "PID CONTROL") \
  X(S_INFO_PID_LABELS_L, \
    "Kp\nKi\nKd\nIntégrale max\nPuissance\nÉcart", \
    "Kp\nKi\nKd\nIntegral max\nPower\nError") \
  X(S_INFO_PID_LABELS_R, \
    "Régulation\nDemande\nTerme P\nTerme I\nTerme D\nRelais mini", \
    "Control\nDemand\nP term\nI term\nD term\nRelay min") \
  X(S_FMT_PID_GAINS, \
    "%.3f%s\n%.5f\n%.2f\n%.0f %% (pertes x%.2f)\n%d W\n%+.1f °C", \
    "%.3f%s\n%.5f\n%.2f\n%.0f %% (losses x%.2f)\n%d W\n%+.1f °C") \
  X(S_PID_AUTOTUNING,   "Auto-réglage", "Autotuning") \
  X(S_PID_ACTIVE,       "Active",       "Active") \
  X(S_PID_STOPPED,      "Arrêtée",      "Stopped") \
  X(S_INFO_ERRORS,      "DERNIÈRES ERREURS", "LATEST ERRORS") \
  X(S_INFO_NO_ERRORS,   "Aucune erreur depuis le démarrage", "No error since startup") \
  /* error list line prefixes (Info page): error / warning */ \
  X(S_ERR_TAG_ERROR,    "ERR",          "ERR") \
  X(S_ERR_TAG_WARN,     "ALR",          "WRN") \
  X(S_INFO_CHANGES,     "NOUVEAUTÉS DE CETTE VERSION", "WHAT'S NEW IN THIS VERSION") \
  \
  /* ---- Settings > Info: reset and restart buttons ---- */ \
  X(S_RESET_ALL,        "TOUT RÉINITIALISER",     "RESET EVERYTHING") \
  X(S_RESET_CONFIRM,    "APPUYER POUR CONFIRMER", "PRESS TO CONFIRM") \
  X(S_RESET_RUNNING,    "RÉINITIALISATION",       "RESETTING") \
  X(S_REBOOT,           "REDÉMARRER",             "RESTART") \
  X(S_REBOOT_CONFIRM,   "APPUYER POUR REDÉMARRER", "PRESS TO RESTART") \
  X(S_REBOOT_RUNNING,   "REDÉMARRAGE",            "RESTARTING") \
  \
  /* ---- Wi-Fi pages (networks, password) ---- */ \
  X(S_WIFI_TITLE,     "Réseau Wi-Fi", "Wi-Fi network") \
  X(S_WIFI_NEARBY,    "RÉSEAUX À PROXIMITÉ", "NETWORKS NEARBY") \
  X(S_WIFI_REFRESH,   "ACTUALISER", "REFRESH") \
  X(S_WIFI_DISCONNECT, "SE DÉCONNECTER", "DISCONNECT") \
  X(S_WIFI_TURN_ON,   "ACTIVER", "TURN ON") \
  X(S_FMT_WIFI_CONNECTED, "Connecté à %s", "Connected to %s") \
  X(S_FMT_WIFI_DETAIL, "IP %s   signal %d dBm", "IP %s   signal %d dBm") \
  X(S_FMT_WIFI_CONNECTING, "Connexion à %s...", "Connecting to %s...") \
  X(S_FMT_WIFI_FAILED, "Échec de connexion à %s", "Could not connect to %s") \
  X(S_WIFI_OFF,       "Wi-Fi coupé", "Wi-Fi off") \
  X(S_WIFI_OFF_NOTE,  "Aucun réseau, même après un redémarrage", "No network, even after a restart") \
  X(S_WIFI_SEARCHING, "Recherche des réseaux...", "Searching for networks...") \
  X(S_WIFI_SAVED,     "mémorisé", "saved") \
  X(S_WIFI_OPEN,      "ouvert", "open") \
  X(S_WIFI_SAVED_OUT, "mémorisé, hors de portée", "saved, out of range") \
  X(S_WIFI_HOME_OUT,  "réseau du firmware, hors de portée", "firmware network, out of range") \
  X(S_FMT_WIFI_NETWORK, "Réseau : %s", "Network: %s") \
  X(S_WIFI_PASSWORD,  "Mot de passe", "Password") \
  X(S_WIFI_CONNECT,   "SE CONNECTER", "CONNECT") \
  \
  /* ---- Manual time page and boot splash ---- */ \
  X(S_SETTIME_TITLE,  "RÉGLER L'HEURE", "SET THE TIME") \
  X(S_SETTIME_NOTE,   "Heure non reçue du réseau", "No time received from the network") \
  X(S_SETTIME_LATER,  "PLUS TARD", "LATER") \
  X(S_SPLASH_TAGLINE,   "DEPUIS 1683", "SINCE 1683") \
  X(S_SPLASH_NO_TIME,   "Heure non définie  -  toucher l'écran pour la régler", "Time not set  -  tap the screen to set it") \
  X(S_BOOT_WIFI_SEARCH, "Recherche des réseaux Wi-Fi...", "Looking for Wi-Fi networks...") \
  X(S_FMT_BOOT_WIFI,    "Connexion au Wi-Fi « %s »...", "Connecting to Wi-Fi \"%s\"...") \
  X(S_FMT_BOOT_NTP,     "Attente de la synchronisation de l'heure...  %d s", "Waiting for time synchronization...  %d s") \
  \
  /* ---- Bluetooth probe page: state, values, battery ---- */ \
  X(S_PROBE_TITLE,      "Sonde Bluetooth",       "Bluetooth probe") \
  X(S_PROBE_NONE,       "Aucune sonde associée", "No probe paired") \
  X(S_PROBE_SEARCHING,  "Recherche de la sonde", "Looking for the probe") \
  X(S_PROBE_CONNECTED,  "Sonde connectée",       "Probe connected") \
  X(S_PROBE_LOST,       "Sonde déconnectée",     "Probe disconnected") \
  X(S_PROBE_BLE_FAILED, \
    "Bluetooth en échec au démarrage précédent : écoute suspendue jusqu'au prochain scan.", \
    "Bluetooth failed at the previous start: listening paused until the next scan.") \
  X(S_PROBE_HINT, \
    "Lancer un scan, puis toucher la sonde dans la liste pour l'associer.", \
    "Run a scan, then tap the probe in the list to pair it.") \
  X(S_FMT_PROBE_SEEN,   "signal %d dBm, vue il y a %u s", "signal %d dBm, seen %u s ago") \
  X(S_PROBE_NOT_SEEN,   "pas encore vue depuis le démarrage", "not seen since startup") \
  X(S_FMT_PROBE_DATA_AGE, "Vu il y a %u s", "Seen %u s ago") \
  X(S_PROBE_DATA_NOW,   "Vu maintenant",  "Seen now") \
  X(S_PROBE_TEMPS,      "TEMPÉRATURES DE LA SONDE", "PROBE TEMPERATURES") \
  X(S_PROBE_SENSOR_VALS, "MESURES DU CAPTEUR", "SENSOR READINGS") \
  X(S_PROBE_TIP,        "Pointe (à cœur)", "Tip (core)") \
  X(S_PROBE_AMBIENT,    "Ambiance",         "Ambient") \
  X(S_PROBE_TEMP,       "Température", "Temperature") \
  X(S_PROBE_HUM,        "Humidité (%)", "Humidity (%)") \
  X(S_PROBE_SOIL,       "Humidité du sol (%)", "Soil moisture (%)") \
  X(S_PROBE_CH1,        "Voie 1",      "Channel 1") \
  X(S_PROBE_CH2,        "Voie 2",      "Channel 2") \
  X(S_FMT_MAIN_PROBE_TIP, "Pointe %s",   "Tip %s") \
  X(S_PROBE_LIFE_WAIT,  "Estimation...", "Estimating...") \
  X(S_FMT_PROBE_LIFE,   "~%d h %02d",   "~%dh %02dm") \
  X(S_PROBE_LIFE_LONG,  "> 24 h",       "> 24h") \
  X(S_PROBE_BATTERY,    "Batterie",         "Battery") \
  X(S_PROBE_FRAMES_TITLE, "DONNÉES REÇUES",     "RECEIVED DATA") \
  X(S_PROBE_NO_DATA,    "Aucune donnée reçue pour l'instant", "No data received yet") \
  X(S_PROBE_BTN_FORGET, "OUBLIER", "FORGET") \
  \
  /* ---- Bluetooth probe page: scan, new device found ---- */ \
  X(S_BLE_TITLE,        "BLUETOOTH À PROXIMITÉ", "NEARBY BLUETOOTH") \
  X(S_BLE_BTN_SCAN,     "SCANNER",   "SCAN") \
  X(S_BLE_BTN_SCANNING, "RECHERCHE", "SEARCHING") \
  X(S_BLE_IDLE, \
    "Appuyer sur SCANNER pour lister les appareils proches.", \
    "Press SCAN to list nearby devices.") \
  X(S_FMT_BLE_RUNNING,  "Recherche en cours : %d s, %d appareils vus", "Searching: %d s, %d devices seen") \
  X(S_FMT_BLE_DONE,     "%d appareils trouvés : %d avec un nom, %d sans nom", "%d devices found: %d named, %d unnamed") \
  X(S_BLE_NONE,         "Aucun appareil nommé", "No named device") \
  X(S_BLE_UNNAMED,      "(sans nom)", "(no name)") \
  X(S_FMT_BLE_IN_SLOT,  "Sonde %d",   "Probe %d") \
  X(S_BLE_LATER,        "Proposé",    "Suggested") \
  X(S_DISC_TITLE,       "Nouvelle sonde détectée", "New probe found") \
  X(S_DISC_ADD,         "AJOUTER",                "ADD") \
  X(S_DISC_IGNORE,      "IGNORER",                "IGNORE") \
  X(S_FMT_DISC_PROTO,   "Protocole : %s",         "Protocol: %s") \
  X(S_FMT_DISC_FRAME,   "Dernière trame : %s",    "Last frame: %s") \
  X(S_DISC_NO_FRAME,    "Dernière trame : aucune (rien dans ses annonces)", "Last frame: none (nothing in its advertisements)") \
  \
  /* ---- Bluetooth probe page: tip alarm (panel and alarm message) ---- */ \
  X(S_PROBE_ALARM_TITLE, "ALARME DE LA POINTE", "TIP ALARM") \
  X(S_FMT_PROBE_ALARM_NOW, "Actuellement %s", "Now %s") \
  X(S_FMT_PROBE_ALARM_CAP, "Alarme de la pointe : %s", "Tip alarm: %s") \
  X(S_ALARM_LO,         "PAS EN DESSOUS DE", "NOT BELOW") \
  X(S_ALARM_HI,         "PAS AU-DESSUS DE",  "NOT ABOVE") \
  X(S_FMT_ALARM_MIN,    "min %d°",     "min. %d°") \
  X(S_FMT_ALARM_MAX,    "max %d°",     "max. %d°") \
  X(S_FMT_ALARM_ETA_M,  "%s (~%d min)", "%s (~%d min.)") \
  X(S_FMT_ALARM_ETA_H,  "%s (~%d h %02d)", "%s (~%dh%02d)") \
  X(S_FMT_PROBE_ALARM_MSG, "Sonde %d : %s", "Probe %d: %s") \
  X(S_FMT_ALARM_SUB_LO, "En dessous de %d° !", "Below %d°!") \
  X(S_FMT_ALARM_SUB_HI, "Au-dessus de %d° !", "Above %d°!") \
  X(S_ALARM_TOUCH,      "Toucher l'écran pour arrêter", "Touch the screen to stop") \
  \
  /* ---- Diagnostic test pill (validate.py runs, instrumentation only) ---- */ \
  X(S_FMT_DIAG_ARM,    "TOUCHER POUR LANCER LES TESTS (AUTO DANS %d S)", "TAP TO START THE TESTS (AUTO IN %d S)") \
  X(S_FMT_DIAG_TEST,   "TEST : %s - TOUCHER POUR ANNULER", "TEST: %s - TAP TO CANCEL") \
  X(S_DIAG_TEST_RUNNING, "TEST EN COURS - TOUCHER POUR ANNULER", "TEST RUNNING - TAP TO CANCEL") \
  X(S_DIAG_TEST_PASS,  "TEST TERMINÉ : OK - TOUCHER POUR FERMER", "TEST DONE: OK - TAP TO CLOSE") \
  X(S_DIAG_TEST_WARN,  "TEST TERMINÉ : AVERTISSEMENTS - TOUCHER POUR FERMER", "TEST DONE: WARNINGS - TAP TO CLOSE") \
  X(S_DIAG_TEST_FAIL,  "TEST TERMINÉ : ÉCHEC - TOUCHER POUR FERMER", "TEST DONE: FAILED - TAP TO CLOSE")
// clang-format on

// Keys: S_BTN_START, S_STATE_OFF...
enum StrId : uint16_t {
#define I18N_KEY(key, fr, en) key,
  I18N_STRINGS(I18N_KEY)
#undef I18N_KEY
  S_COUNT
};

// Languages, in the order of the columns above
enum Lang : uint8_t { LANG_FR = 0, LANG_EN = 1, LANG_COUNT };

static const char *const I18N_FR[S_COUNT] = {
#define I18N_FR_TEXT(key, fr, en) fr,
    I18N_STRINGS(I18N_FR_TEXT)
#undef I18N_FR_TEXT
};
static const char *const I18N_EN[S_COUNT] = {
#define I18N_EN_TEXT(key, fr, en) en,
    I18N_STRINGS(I18N_EN_TEXT)
#undef I18N_EN_TEXT
};

static const char *const *const I18N_TABLES[LANG_COUNT] = {I18N_FR, I18N_EN};

// Current language. Widgets are created in French; at boot and on every
// change, the set_language script (four.yaml) switches them.
static uint8_t i18n_lang = LANG_FR;

// Text of a key in the current language
static inline const char *tr(StrId id) {
  return (id < S_COUNT && i18n_lang < LANG_COUNT) ? I18N_TABLES[i18n_lang][id] : "";
}

// Switches, in a widget tree, every label showing a table text in language
// `from` to the same text in language `to`. Labels with other content
// (numbers, formatted texts) are left alone: their scripts rewrite them.
static inline void i18n_relabel(lv_obj_t *obj, uint8_t from, uint8_t to) {
  if (obj == nullptr || from >= LANG_COUNT || to >= LANG_COUNT || from == to) return;
  if (lv_obj_check_type(obj, &lv_label_class)) {
    const char *t = lv_label_get_text(obj);
    if (t != nullptr && t[0] != 0) {
      for (int k = 0; k < S_COUNT; k++) {
        if (strcmp(t, I18N_TABLES[from][k]) == 0) {
          lv_label_set_text(obj, I18N_TABLES[to][k]);
          break;
        }
      }
    }
  }
  uint32_t n = lv_obj_get_child_count(obj);
  for (uint32_t i = 0; i < n; i++) i18n_relabel(lv_obj_get_child(obj, i), from, to);
}

// Time of day in the format of the language: 24 h in French ("14:05"),
// 12 h with AM / PM in English ("2:05 PM"). ampm = false: without the AM / PM
// (sleep screen: shown apart)
static inline void fmt_clock(char *b, size_t n, int h, int m, bool ampm = true) {
  if (i18n_lang == LANG_EN) {
    int h12 = h % 12;
    if (h12 == 0) h12 = 12;
    if (ampm) snprintf(b, n, "%d:%02d %s", h12, m, h < 12 ? "AM" : "PM");
    else      snprintf(b, n, "%d:%02d", h12, m);
  } else {
    snprintf(b, n, "%02d:%02d", h, m);
  }
}
