// On-screen text: French (default), English, German and Alsatian.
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
//   - the text fonts (four.yaml) hold printable ASCII, Latin-1, Œ œ Ÿ € and
//     typographic quotes / dashes; any other character is drawn as the
//     nearest letter or a space (esphome_ext/font), never as a box;
//   - a text must fit its widget: German / Alsatian run longer than French /
//     English (check the screen after a change).
//
// Columns: French, English, German, Alsatian (Bas-Rhin, written close to
// German spelling, with à for the open a). Adding a language: add a column to
// every X(...) line (the compiler refuses a line missing it), a value in
// `Lang`, a table in I18N_TABLES, and a button / option in four.yaml.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include "lvgl.h"

// clang-format off
#define I18N_STRINGS(X) \
  /* ---- Main screen: oven state, start button, time block ---- */ \
  X(S_STATE_OFF,        "ARRÊT",            "OFF", \
    "AUS", \
    "ÜSS") \
  X(S_STATE_PREHEAT,    "PRÉCHAUFFAGE",     "PREHEATING", \
    "VORHEIZEN", \
    "VORHEIZE") \
  X(S_STATE_COOKING,    "CUISSON",          "COOKING", \
    "GAREN", \
    "KOCHE") \
  X(S_STATE_COOLING,    "REFROIDISSEMENT",  "COOLING", \
    "ABKÜHLEN", \
    "ABKIEHLE") \
  X(S_BTN_START,        "DÉMARRER",         "START", \
    "STARTEN", \
    "STARTE") \
  X(S_BTN_STOP,         "ARRÊTER",          "STOP", \
    "STOPPEN", \
    "ÀNHALTE") \
  X(S_BTN_OK,           "VALIDER",          "CONFIRM", \
    "BESTÄTIGEN", \
    "BSTÄTIGE") \
  X(S_TIME_READY_IN,    "PRÊT DANS",        "READY IN", \
    "BEREIT IN", \
    "PARAT IN") \
  X(S_TIME_REMAINING,   "RESTE",            "REMAINING", \
    "RESTZEIT", \
    "NOCH") \
  X(S_TIME_DURATION,    "DURÉE",            "ELAPSED", \
    "DAUER", \
    "DÜRT SCHUN") \
  X(S_TIME_DONE_SINCE,  "TERMINÉ DEPUIS",   "DONE FOR", \
    "FERTIG SEIT", \
    "FERTI SITT") \
  X(S_TIME_TIMER,       "MINUTEUR",         "TIMER", \
    "TIMER", \
    "WECKER") \
  X(S_FMT_END_AT,       "Fin prévue à %s", "Ends at %s", \
    "Ende um %s", \
    "Fertig um %s") \
  X(S_SETPOINT,         "Consigne",         "Target", \
    "Solltemperatur", \
    "Sollwert") \
  X(S_SP_HINT,          "Appui long sur - / + pour défiler", "Hold - / + to scroll", \
    "- / + gedrückt halten zum Blättern", \
    "- / + gedruckt hàlte zuem Blättere") \
  \
  /* ---- Sleep screen ---- */ \
  X(S_DAY_SUN, "Dimanche", "Sunday", \
    "Sonntag", \
    "Sunntig") X(S_DAY_MON, "Lundi", "Monday", \
    "Montag", \
    "Mäntig") X(S_DAY_TUE, "Mardi", "Tuesday", \
    "Dienstag", \
    "Zischtig") \
  X(S_DAY_WED, "Mercredi", "Wednesday", \
    "Mittwoch", \
    "Mittwuch") X(S_DAY_THU, "Jeudi", "Thursday", \
    "Donnerstag", \
    "Dunnerstig") X(S_DAY_FRI, "Vendredi", "Friday", \
    "Freitag", \
    "Fridig") \
  X(S_DAY_SAT, "Samedi", "Saturday", \
    "Samstag", \
    "Sàmschtig") \
  X(S_MONTH_JAN, "janvier", "January", \
    "Januar", \
    "Jänner") X(S_MONTH_FEB, "février", "February", \
    "Februar", \
    "Februar") X(S_MONTH_MAR, "mars", "March", \
    "März", \
    "Märze") \
  X(S_MONTH_APR, "avril", "April", \
    "April", \
    "Àpril") X(S_MONTH_MAY, "mai", "May", \
    "Mai", \
    "Mäi") X(S_MONTH_JUN, "juin", "June", \
    "Juni", \
    "Jüni") \
  X(S_MONTH_JUL, "juillet", "July", \
    "Juli", \
    "Jüli") X(S_MONTH_AUG, "août", "August", \
    "August", \
    "Augscht") X(S_MONTH_SEP, "septembre", "September", \
    "September", \
    "September") \
  X(S_MONTH_OCT, "octobre", "October", \
    "Oktober", \
    "Oktober") X(S_MONTH_NOV, "novembre", "November", \
    "November", \
    "Novämber") X(S_MONTH_DEC, "décembre", "December", \
    "Dezember", \
    "Dezämber") \
  X(S_FMT_SLEEP_COOLING, "Refroidissement  %.1f°", "Cooling down  %.1f°", \
    "Abkühlung  %.1f°", \
    "Abkiehle  %.1f°") \
  \
  /* ---- OTA update page ---- */ \
  X(S_OTA_TITLE,        "MISE À JOUR",               "UPDATE", \
    "AKTUALISIERUNG", \
    "UPDATE") \
  X(S_OTA_DONT_UNPLUG,  "NE PAS DÉBRANCHER LE FOUR", "DO NOT UNPLUG THE OVEN", \
    "OFEN NICHT VOM STROM TRENNEN", \
    "DR OFE NIT ÀBSTECKE") \
  X(S_FMT_OTA_VERSIONS, "Version %s vers %s", "Version %s to %s", \
    "Version %s auf %s", \
    "Version %s uf %s") \
  X(S_OTA_CONFIRM_TITLE, "NOUVEAU FIRMWARE", "NEW FIRMWARE", \
    "NEUE FIRMWARE", \
    "NEJI FIRMWARE") \
  X(S_FMT_OTA_CURRENT,  "Actuelle : %s   %s", "Current: %s   %s", \
    "Aktuell: %s   %s", \
    "Jetz: %s   %s") \
  X(S_FMT_OTA_NEW,      "Nouvelle : %s   %s", "New: %s   %s", \
    "Neu: %s   %s", \
    "Nej: %s   %s") \
  X(S_OTA_INSTRUMENTED, "Contient de l'instrumentation de diagnostic", "Includes diagnostic instrumentation", \
    "Enthält Diagnose-Instrumentierung", \
    "Mit Diagnose-Instrumentierung") \
  X(S_OTA_INSTALL_IN,   "Installation dans", "Installing in", \
    "Installation in", \
    "Installiert in") \
  X(S_OTA_CANCEL,       "ANNULER",            "CANCEL", \
    "ABBRECHEN", \
    "ÀBBRECHE") \
  X(S_OTA_CANCELLED,    "MISE À JOUR ANNULÉE", "UPDATE CANCELLED", \
    "AKTUALISIERUNG ABGEBROCHEN", \
    "UPDATE ÀBGEBROCHE") \
  X(S_OTA_DONE,         "TERMINÉ, REDÉMARRAGE",      "DONE, RESTARTING", \
    "FERTIG, NEUSTART", \
    "FERTI, NEJ STARTE") \
  X(S_OTA_FAILED,       "ÉCHEC DE LA MISE À JOUR",   "UPDATE FAILED", \
    "AKTUALISIERUNG FEHLGESCHLAGEN", \
    "UPDATE ISCH SCHIEF GÀNGE") \
  \
  /* ---- Timer page ---- */ \
  X(S_TMR_TITLE,        "Minuteur",        "Timer", \
    "Timer", \
    "Wecker") \
  X(S_TMR_HINT,         "Démarre quand le four est chaud", "Starts when the oven is hot", \
    "Startet, sobald der Ofen heiß ist", \
    "Fàngt à, wenn dr Ofe heiß isch") \
  X(S_TMR_NONE,         "Sans minuteur",   "No timer", \
    "Ohne Timer", \
    "Ohne Wecker") \
  X(S_TMR_PRESET_NONE,  "Sans",            "None", \
    "Ohne", \
    "Kenner") \
  X(S_TMR_PRESET_10,    "10 min",          "10 min", \
    "10 min", \
    "10 min") \
  X(S_TMR_PRESET_20,    "20 min",          "20 min", \
    "20 min", \
    "20 min") \
  X(S_TMR_PRESET_30,    "30 min",          "30 min", \
    "30 min", \
    "30 min") \
  X(S_TMR_PRESET_45,    "45 min",          "45 min", \
    "45 min", \
    "45 min") \
  X(S_TMR_PRESET_60,    "1 h",             "1 hr", \
    "1 Std", \
    "1 Std.") \
  X(S_TMR_PRESET_90,    "1 h 30",          "1 hr 30", \
    "1 Std 30", \
    "1 Std. 30") \
  X(S_TMR_PRESET_120,   "2 h",             "2 hr", \
    "2 Std", \
    "2 Std.") \
  X(S_UNIT_H,           "h",               "hr", \
    "h", \
    "h") \
  X(S_UNIT_MIN,         "min",             "min", \
    "min", \
    "min") \
  X(S_TMR_REMAINING_PREFIX, "Reste ",      "Remaining ", \
    "Noch", \
    "Noch") \
  X(S_FMT_TMR_SUM_MIN,  "%s%d min",        "%s%d min", \
    "%s%d min", \
    "%s%d min") \
  X(S_FMT_TMR_SUM_HM,   "%s%d h %02d",     "%s%d hr %02d", \
    "%s%d Std %02d", \
    "%s%d Std. %02d") \
  X(S_FMT_TMR_REMAINING,  "Reste %s",             "%s left", \
    "Noch %s", \
    "No %s") \
  X(S_FMT_TMR_COOKING_FOR, "En cuisson depuis %s", "Cooking for %s", \
    "Gart seit %s", \
    "Kocht sitt %s") \
  \
  /* ---- Oven thermostat alert page ---- */ \
  X(S_ALERT_TITLE,      "Thermostat du four", "Oven thermostat", \
    "Ofenthermostat", \
    "Thermostat vum Ofe") \
  X(S_ALERT_BTN_IGNORE, "IGNORER",            "IGNORE", \
    "IGNORIEREN", \
    "IGNORIERE") \
  X(S_ALERT_BTN_STOP_OVEN, "ARRÊTER LE FOUR", "STOP THE OVEN", \
    "OFEN AUSSCHALTEN", \
    "OFE ÜSSSCHÀLTE") \
  X(S_ALERT_BLOCKED,    "CHAUFFE BLOQUÉE",    "HEATING BLOCKED", \
    "HEIZUNG BLOCKIERT", \
    "HEIZUNG BLOCKIERT!") \
  X(S_ALERT_RESTORED,   "CHAUFFE RÉTABLIE",   "HEATING RESTORED", \
    "HEIZUNG WIEDER AKTIV", \
    "HEIZUNG WIDDER GUET") \
  X(S_ALERT_SUMMARY_BLOCKED, \
    "La chauffe est commandée mais la température ne monte pas comme prévu.", \
    "Heating is on but the temperature is not rising as expected.", \
    "Die Heizung ist an, aber die Temperatur steigt nicht wie erwartet.", \
    "D'Heizung isch àn, àwer d'Temperatür stiggt nit wie erwàrtet.") \
  X(S_ALERT_SUMMARY_RESTORED, \
    "La température suit de nouveau la chauffe.", \
    "The temperature follows the heating again.", \
    "Die Temperatur folgt wieder der Heizung.", \
    "D'Temperatür folgt widder dr Heizung.") \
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
    "wire broken, door left open.%s", \
    "%s\n\nLETZTE BILANZ (3 MIN)\nHeizrelais %d %% der Zeit geschlossen. Erwarteter Anstieg +%.1f °C, gemessener Anstieg %+.1f °C. Temperatur %.1f °C bei einem Sollwert von %d °C.\n\nWAHRSCHEINLICHE URSACHE\nDer ursprüngliche Thermostat des Ofens ist noch mit den Heizelementen in Reihe geschaltet. Ist seine eigene Einstellung niedriger als der Sollwert am Bildschirm, öffnet er den Stromkreis und unterbricht die Heizung, auch bei geschlossenen Relais.\n\nWAS TUN\nDen Thermostatknopf des Ofens auf Maximum drehen (mindestens über %d °C). Die Regelung des Bildschirms übernimmt dann von selbst, und die Warnung verschwindet, sobald die Temperatur wieder folgt.\n\nWeitere mögliche Ursachen: Sicherheitstemperaturbegrenzer ausgelöst, Heizelement oder Leitung unterbrochen, Tür offen geblieben.%s", \
    "%s\n\nLETSCHTI BILÀNZ (3 MIN)\nHeizrelais %d %% vun dr Zitt züe. Erwàrtet +%.1f °C, gmesse %+.1f °C. Temperatür %.1f °C fer e Sollwert vun %d °C.\n\nWAHRSCHINLICHI ÜRSACH\nDr àlt Thermostat vum Ofe isch noch mit de Heizwiderständ in Reih gschàltet. Wenn sini eigeni Iistellung nidriger isch àls die vum Bildschirm, macht er dr Stromkreis uf un d'Heizung hert uf, au mit züene Relais.\n\nWAS MACHE\nDr Thermostatknopf vum Ofe ufs Maximum drähje (mindeschtens iwwer %d °C). D'Regelung vum Bildschirm üewernimmt noh vun ellein, un d'Wàrnung verschwindt, sowie d'Temperatür widder folgt.\n\nÀndri mögligi Ürsache: Sicherheitsbegrenzer üsgelöst, Heizwiderstànd oder Kàbel kàputt, Dier offe gebliwwe.%s") \
  X(S_ALERT_SIM_NOTE, \
    "\n\nSimulation : le thermostat d'origine est émulé (réglage \"Thermostat " \
    "d'origine (simulation)\" dans Home Assistant).", \
    "\n\nSimulation: the original thermostat is emulated (\"Original " \
    "thermostat (simulation)\" setting in Home Assistant).", \
    "\n\nSimulation: Der ursprüngliche Thermostat wird emuliert (Einstellung \"Original thermostat (simulation)\" in Home Assistant).", \
    "\n\nSimulation: dr àlt Thermostat wird emuliert (Iistellung \"Original thermostat (simulation)\" in Home Assistant).") \
  \
  /* ---- PID autotune page ---- */ \
  X(S_AT_TITLE,         "Auto-réglage PID",   "PID autotune", \
    "PID-Selbstabstimmung", \
    "PID-Selbschtiistellung") \
  X(S_AT_POWER_LABEL,   "Puissance d'essai",  "Test power", \
    "Testleistung", \
    "Teschtleischtung") \
  X(S_AT_BAND_LABEL,    "Bande de bruit",     "Noise band", \
    "Rauschband", \
    "Rüschband") \
  X(S_FMT_AT_POWER,     "Puissance d'essai : %d %%", "Test power: %d %%", \
    "Testleistung: %d %%", \
    "Teschtleischtung: %d %%") \
  X(S_FMT_AT_BAND,      "Bande de bruit : %.1f °C",  "Noise band: %.1f °C", \
    "Rauschband: %.1f °C", \
    "Rüschband: %.1f °C") \
  X(S_AT_BTN_START,     "LANCER L'ESSAI",     "START TEST", \
    "TEST STARTEN", \
    "TESCHT STARTE") \
  X(S_AT_BTN_CANCEL,    "ANNULER L'ESSAI",    "CANCEL TEST", \
    "TEST ABBRECHEN", \
    "TESCHT ÀBBRECHE") \
  X(S_AT_BTN_FACTORY,   "GAINS D'USINE",      "FACTORY GAINS", \
    "WERKSEINSTELLUNG", \
    "FABRIKWERTE") \
  X(S_AT_STATE_RUNNING, "EN COURS",           "RUNNING", \
    "LÄUFT", \
    "LAUFT") \
  X(S_AT_STATE_READY,   "PRÊT",               "READY", \
    "BEREIT", \
    "PARAT") \
  X(S_AT_STATE_OVEN_OFF, "FOUR ARRÊTÉ",       "OVEN OFF", \
    "OFEN AUS", \
    "OFE ÜSS") \
  X(S_FMT_AT_PW_CONVECTION, "chaleur pulsée %d W", "convection %d W", \
    "Umluft %d W", \
    "Umluft %d W") \
  X(S_FMT_AT_PW_GRILL,  " + grill %d W",      " + grill %d W", \
    " + Grill %d W", \
    " + Grill %d W") \
  X(S_FMT_AT_PW_BOTTOM, " + sole %d W",       " + bottom heat %d W", \
    " + Unterhitze %d W", \
    " + Unterhitz %d W") \
  X(S_FMT_AT_GAINS, \
    "Puissance en service : %s.\n" \
    "Gains appliqués : Kp %.4f, Ki %.6f, Kd %.3f.\n" \
    "Gains de base : Kp %.4f, Ki %.6f, Kd %.3f, établis pour %d W (%s), " \
    "multipliés par %d / %d = %.2f pour la puissance en service.", \
    "Power in use: %s.\n" \
    "Applied gains: Kp %.4f, Ki %.6f, Kd %.3f.\n" \
    "Base gains: Kp %.4f, Ki %.6f, Kd %.3f, set for %d W (%s), " \
    "multiplied by %d / %d = %.2f for the power in use.", \
    "Leistung in Betrieb: %s.\nAngewandte Verstärkungen: Kp %.4f, Ki %.6f, Kd %.3f.\nBasisverstärkungen: Kp %.4f, Ki %.6f, Kd %.3f, ermittelt für %d W (%s), multipliziert mit %d / %d = %.2f für die Leistung in Betrieb.", \
    "Leischtung im Betrieb: %s.\nÀngewendeti Verstärkunge: Kp %.4f, Ki %.6f, Kd %.3f.\nGrundverstärkunge: Kp %.4f, Ki %.6f, Kd %.3f, bstimmt fer %d W (%s), mol %d / %d = %.2f fer d'Leischtung im Betrieb.") \
  X(S_AT_GAINS_SRC_AUTO,    "auto-réglage",                 "autotune", \
    "Selbstabstimmung", \
    "Selbschtiistellung") \
  X(S_AT_GAINS_SRC_FACTORY, "usine, validés en simulation", "factory, validated in simulation", \
    "Werk, in Simulation geprüft", \
    "Fabrik, in dr Simulation prüeft") \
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
    "original settings.\n\n%s\n%s", \
    "BERICHT DER LETZTEN SELBSTABSTIMMUNG\nTest beendet in %d min %02d s, Sollwert %d °C, Testleistung %d %%, Rauschband %.1f °C.\nMessungen: Schwingungsperiode Pu = %.0f s, kritische Verstärkung Ku = %.3f.\n\nANPASSUNG DER BASISVERSTÄRKUNGEN (alt -> neu)\nKp: %.4f -> %.4f (%+.0f %%): Reaktion %s auf die Abweichung.\nKi: %.6f -> %.6f (%+.0f %%): bleibende Abweichungen %s ausgeglichen.\nKd: %.3f -> %.3f (%+.0f %%): Bremsen %s bei Annäherung an den Sollwert.\nReferenzleistung: %d W -> %d W (Prozente bei gleicher Leistung berechnet).\n\nDie neuen Verstärkungen sind aktiv und gespeichert. WERKSEINSTELLUNG stellt die ursprünglichen Werte wieder her.\n\n%s\n%s", \
    "BERICHT VUN DR LETSCHTE SELBSCHTIISTELLUNG\nTescht fertig in %d min %02d s, Sollwert %d °C, Teschtleischtung %d %%, Rüschband %.1f °C.\nMessunge: Schwingungsperiod Pu = %.0f s, kritischi Verstärkung Ku = %.3f.\n\nÀNPASSUNG VUN DE GRUNDVERSTÄRKUNGE (àlt -> nej)\nKp: %.4f -> %.4f (%+.0f %%): Reaktion %s uf d'Àbwichung.\nKi: %.6f -> %.6f (%+.0f %%): bliiwendi Àbwichunge %s üsgegliche.\nKd: %.3f -> %.3f (%+.0f %%): Bremse %s, wenn dr Sollwert nooch isch.\nReferenzleischtung: %d W -> %d W (Prozent bi glicher Leischtung grechnet).\n\nD'neije Verstärkunge sin àktiv un gspeichert. FABRIKWERTE holt d'ursprüngliche Wert zruck.\n\n%s\n%s") \
  X(S_AT_KP_UP,   "plus vive",   "livelier", \
    "lebhafter", \
    "lebhàfter") \
  X(S_AT_KP_DOWN, "plus douce",  "gentler", \
    "sanfter", \
    "sànfter") \
  X(S_AT_KI_UP,   "plus vite",   "faster", \
    "schneller", \
    "schneller") \
  X(S_AT_KI_DOWN, "plus lentement (moins de dépassement)", "more slowly (less overshoot)", \
    "langsamer (weniger Überschwingen)", \
    "làngsàmer (weniger Iwwerschwinge)") \
  X(S_AT_KD_UP,   "plus fort",   "stronger", \
    "stärker", \
    "stärker") \
  X(S_AT_KD_DOWN, "plus léger",  "lighter", \
    "leichter", \
    "liichter") \
  X(S_AT_NEXT_READY, "Prêt : un nouvel essai peut être lancé.", "Ready: a new test can be started.", \
    "Bereit: ein neuer Test kann gestartet werden.", \
    "Pàrat: e neijer Tescht kànn gstàrtet were.") \
  X(S_AT_NEXT_START, \
    "Un nouvel essai peut être lancé (il démarre le four si besoin).", \
    "A new test can be started (it starts the oven if needed).", \
    "Ein neuer Test kann gestartet werden (er startet den Ofen bei Bedarf).", \
    "E neijer Tescht kànn gstàrtet were (er stàrtet dr Ofe, wenn's nötig isch).") \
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
    "stopping the oven leaves the gains unchanged.", \
    "TEST LÄUFT SEIT %u MIN %02u S\nTemperatur %.1f °C, Sollwert %d °C (Abweichung %+.1f °C).\nPhase: %s.\nLeistung in Betrieb: %s.\n\nDer PID ist ausgesetzt: Die Heizung wird ein- oder ausgeschaltet. Unter dem Sollwert minus %.1f °C erhält der Ofen %d %% von %d W, also %d W im Mittel (moduliertes Relais); über dem Sollwert plus %.1f °C, 0 %%. Die ermittelten Verstärkungen gelten für %d W. Die Temperatur schwingt daher um den Sollwert.\n\nHaben mehrere aufeinanderfolgende Schwingungen dieselbe Periode Pu und dieselbe Amplitude a, berechnet ESPHome die kritische Verstärkung Ku = 4 x %d %% / (pi x a). Die Verstärkungen folgen dann der Regel \"ohne Überschwingen\": Kp = 0,2 Ku, Ki = 0,4 Ku / Pu, Kd = 0,066 Ku x Pu, auf die Leistung in Betrieb umgerechnet, gespeichert, und der PID übernimmt wieder.\n\nWährend des Tests die Tür nicht öffnen und den Sollwert nicht ändern. Abbrechen oder Ausschalten des Ofens lässt die Verstärkungen unverändert.", \
    "TESCHT LAUFT SITT %u MIN %02u S\nTemperatür %.1f °C, Sollwert %d °C (Àbwichung %+.1f °C).\nPhàs: %s.\nLeischtung im Betrieb: %s.\n\nDr PID isch uf d'Sitt gstellt: d'Heizung isch àn oder üss. Unter em Sollwert minus %.1f °C kriegt dr Ofe %d %% vun %d W, àlso %d W im Mittel (modulierts Relais); iwwer em Sollwert plus %.1f °C, 0 %%. D'Verstärkunge wäre fer %d W bstimmt. D'Temperatür schwingt drum um dr Sollwert.\n\nWenn e pààr Schwingunge hinterenànder d'glichi Period Pu un d'glichi Amplitüd a hàn, rechnet ESPHome d'kritischi Verstärkung Ku = 4 x %d %% / (pi x a). D'Verstärkunge folge noh dr Regel \"ohne Iwwerschwinge\": Kp = 0,2 Ku, Ki = 0,4 Ku / Pu, Kd = 0,066 Ku x Pu, uf d'Leischtung im Betrieb umgrechnet, gspeichert, un dr PID üewernimmt widder.\n\nWährend em Tescht d'Dier nit uffmache un dr Sollwert nit ändere. Àbbreche oder dr Ofe üssschàlte losst d'Verstärkunge wie sie sin.") \
  X(S_AT_PHASE_ARMED, \
    "montée à pleine puissance (PID), l'essai démarre à la consigne - 5 °C", \
    "heating up at full power (PID), the test starts at target - 5 °C", \
    "Aufheizen mit voller Leistung (PID), der Test beginnt bei Sollwert - 5 °C", \
    "Ufheize mit voller Leischtung (PID), dr Tescht fàngt bim Sollwert - 5 °C à") \
  X(S_AT_PHASE_HEAT,  "chauffe (puissance d'essai)", "heating (test power)", \
    "Heizen (Testleistung)", \
    "Heize (Teschtleischtung)") \
  X(S_AT_PHASE_COOL,  "refroidissement (0 %)",       "cooling (0 %)", \
    "Abkühlen (0 %)", \
    "Abkiehle (0 %)") \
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
    "load.", \
    "%s\n%s\n\nRELAISMETHODE (Astrom-Hagglund)\nBeim Start wird der PID ausgesetzt und die Heizung ein- oder ausgeschaltet: Testleistung unter dem Sollwert, 0 %% darüber, mit einem Rauschband, um kleine Schwankungen der Sonde zu ignorieren. Die Temperatur schwingt dann gleichmäßig um den Sollwert.\n\nNach mehreren stabilen Zyklen ergeben die Periode Pu und die Amplitude a der Schwingungen die kritische Verstärkung Ku = 4 x Leistung / (pi x a). Daraus werden die Verstärkungen abgeleitet (Regel \"ohne Überschwingen\": Kp = 0,2 Ku, Ki = 0,4 Ku / Pu, Kd = 0,066 Ku x Pu), an die Leistung in Betrieb angepasst und gespeichert.\n\nTestleistung: höher bedeutet größere Schwingungen und einen kürzeren Test. Rauschband: erhöhen, wenn die Sonde verrauscht ist.\nTypische Dauer: 30 bis 60 min. Tür geschlossen, Ofen leer oder mit der üblichen Beladung.", \
    "%s\n%s\n\nRELAISMETHOD (Astrom-Hagglund)\nBim Stàrt wird dr PID uf d'Sitt gstellt un d'Heizung isch àn oder üss: Teschtleischtung unter em Sollwert, 0 %% driwwer, mit eme Rüschband, fer d'kleine Schwànkunge vun dr Sond nit z'bàchte. D'Temperatür schwingt noh reglmässig um dr Sollwert.\n\nNoh e pààr ruehige Zyklüs gänn d'Period Pu un d'Amplitüd a vun de Schwingunge d'kritischi Verstärkung Ku = 4 x Leischtung / (pi x a). Drüs wäre d'Verstärkunge àbgleitet (Regel \"ohne Iwwerschwinge\": Kp = 0,2 Ku, Ki = 0,4 Ku / Pu, Kd = 0,066 Ku x Pu), àn d'Leischtung im Betrieb àngepàsst un gspeichert.\n\nTeschtleischtung: meh heißt greßeri Schwingunge un e kürzerer Tescht. Rüschband: greßer mache, wenn d'Sond rüscht.\nNormàli Dür: 30 bis 60 min. Dier züe, Ofe leer oder mit dr gwohnte Làdung.") \
  X(S_AT_IDLE_READY, \
    "Prêt : le four est à la consigne, l'essai peut être lancé.", \
    "Ready: the oven is at the target, the test can be started.", \
    "Bereit: Der Ofen hat den Sollwert erreicht, der Test kann gestartet werden.", \
    "Pàrat: dr Ofe isch àm Sollwert, dr Tescht kànn gstàrtet were.") \
  X(S_AT_IDLE_PREHEAT, \
    "Préchauffage en cours : l'essai peut être lancé maintenant, il " \
    "commence par la montée en température.", \
    "Preheating: the test can be started now, it " \
    "begins with the heat-up.", \
    "Vorheizen läuft: Der Test kann jetzt gestartet werden, er beginnt mit dem Aufheizen.", \
    "Vorheize lauft: dr Tescht kànn jetz gstàrtet were, er fàngt mit em Ufheize à.") \
  X(S_AT_IDLE_OFF, \
    "Four arrêté : LANCER L'ESSAI démarre le four à la consigne " \
    "actuelle, et l'essai commence par le préchauffage.", \
    "Oven off: START TEST starts the oven at the current " \
    "target, and the test begins with preheating.", \
    "Ofen aus: TEST STARTEN schaltet den Ofen mit dem aktuellen Sollwert ein, und der Test beginnt mit dem Vorheizen.", \
    "Ofe üss: TESCHT STARTE schàltet dr Ofe mit em jetzige Sollwert in, un dr Tescht fàngt mit em Vorheize à.") \
  \
  /* ---- Settings: menu, page titles and common notes ---- */ \
  X(S_SET_TITLE,        "Réglages", "Settings", \
    "Einstellungen", \
    "Istellunge") \
  X(S_SET_TAB_OVEN,     "Four",     "Oven", \
    "Ofen", \
    "Ofe") \
  X(S_SET_TAB_INFO,     "Infos",    "Info", \
    "Info", \
    "Infos") \
  X(S_SET_TAB_SCREEN,   "Écran",    "Display", \
    "Anzeige", \
    "Bildschirm") \
  X(S_SET_TAB_THEME,    "Thème",    "Theme", \
    "Design", \
    "Àusseh") \
  X(S_SET_TAB_SOUND,    "Son",      "Sound", \
    "Ton", \
    "Tön") \
  X(S_MENU_WIFI,        "Wi-Fi",    "Wi-Fi", \
    "Wi-Fi", \
    "Wi-Fi") \
  X(S_MENU_BT,          "Sonde BT", "BT probe", \
    "BT-Sonde", \
    "BT-Sond") \
  X(S_SET_SAVED_NOTE,   "Réglages enregistrés automatiquement", "Settings saved automatically", \
    "Einstellungen werden automatisch gespeichert", \
    "Istellunge wäre automàtisch gspeichert") \
  \
  /* ---- Settings > Display ---- */ \
  X(S_SET_BRIGHTNESS,   "Luminosité",          "Brightness", \
    "Helligkeit", \
    "Hellichkeit") \
  X(S_SET_TOUCH,        "Sensibilité tactile", "Touch sensitivity", \
    "Touch-Empfindlichkeit", \
    "Empfindlichkeit vum Bildschirm") \
  X(S_SET_LANGUAGE,     "Langue",              "Language", \
    "Sprache", \
    "Sproch") \
  X(S_SET_BRIGHTNESS_NOTE, "Luminosité remise au maximum à chaque démarrage", "Brightness reset to maximum at every start", \
    "Helligkeit bei jedem Start auf Maximum zurückgesetzt", \
    "Hellichkeit bi jedem Stàrt widder uf Maximum") \
  \
  /* ---- Settings > Sound ---- */ \
  X(S_SND_PREHEAT,      "Préchauffage",   "Preheat done", \
    "Vorheizen fertig", \
    "Vorheize fertig") \
  X(S_SND_DONE,         "Fin de cuisson", "Cooking done", \
    "Garen fertig", \
    "Koche fertig") \
  X(S_SND_KEYS,         "Touches",        "Keys", \
    "Tasten", \
    "Taschte") \
  X(S_SND_SPLASH,       "Démarrage",      "Startup", \
    "Start", \
    "Ànfàng") \
  X(S_SND_SAVED_NOTE,   "Volumes enregistrés automatiquement", "Volumes saved automatically", \
    "Lautstärken werden automatisch gespeichert", \
    "Lütstärke wäre automàtisch gspeichert") \
  \
  /* ---- Settings > Theme (color names are the same in both languages) ---- */ \
  X(S_THEME_ACCENT,     "Couleur d'accent", "Accent color", \
    "Akzentfarbe", \
    "Akzentfàrb") \
  X(S_THEME_ACCENT_HINT, "Jauge, consigne, boutons et curseurs", "Gauge, target, buttons and sliders", \
    "Skala, Sollwert, Tasten und Regler", \
    "Skàla, Sollwert, Knepf un Schieber") \
  X(S_THEME_SNOW,       "Neige de Noël",    "Christmas snow", \
    "Weihnachtsschnee", \
    "Wihnàchtsschnee") \
  X(S_THEME_COPPER,     "Copper",   "Copper", \
    "Kupfer", \
    "Kupfer") \
  X(S_THEME_RUBY,       "Ruby",     "Ruby", \
    "Rubin", \
    "Rubin") \
  X(S_THEME_GLACIER,    "Glacier",  "Glacier", \
    "Gletscher", \
    "Gletscher") \
  X(S_THEME_EMERALD,    "Emerald",  "Emerald", \
    "Smaragd", \
    "Smaragd") \
  X(S_THEME_AMETHYST,   "Amethyst", "Amethyst", \
    "Amethyst", \
    "Amethyst") \
  X(S_THEME_GOLD,       "Gold",     "Gold", \
    "Gold", \
    "Gold") \
  X(S_THEME_CUSTOM,     "Couleur libre", "Custom color", \
    "Freie Farbe", \
    "Freiji Fàrb") \
  \
  /* ---- Settings > Oven ---- */ \
  X(S_OVEN_CONVECTION,  "Chaleur pulsée", "Convection", \
    "Umluft", \
    "Umluft") \
  X(S_OVEN_GRILL,       "Grill",          "Grill", \
    "Grill", \
    "Grill") \
  X(S_OVEN_BOTTOM,      "Sole",           "Bottom heat", \
    "Unterhitze", \
    "Unterhitz") \
  X(S_OVEN_RELAY_MIN,   "Durée minimale des relais", "Minimum relay time", \
    "Minimale Relaiszeit", \
    "Kürzeschti Relaiszitt") \
  X(S_POWER_UNPLUGGED,  "Débranchée",     "Disconnected", \
    "Getrennt", \
    "Àbgsteckt") \
  \
  /* ---- Settings > Info: oven name, system, network ---- */ \
  X(S_OVEN_NAME,        "Nom du four",            "Oven name", \
    "Ofenname", \
    "Nàme vum Ofe") \
  X(S_OVEN_NAME_NONE,   "(sans nom)",             "(no name)", \
    "(ohne Namen)", \
    "(ohne Nàme)") \
  X(S_BTN_EDIT,         "MODIFIER",               "EDIT", \
    "ÄNDERN", \
    "ÄNDERE") \
  X(S_INFO_SYSTEM,      "SYSTÈME",        "SYSTEM", \
    "SYSTEM", \
    "SYSCHTEM") \
  X(S_INFO_NETWORK,     "RÉSEAU ET ÉTAT", "NETWORK AND STATUS", \
    "NETZWERK UND STATUS", \
    "NETZ UN ZÜESTÀND") \
  X(S_INFO_SYSTEM_LABELS, \
    "Appareil\nESPHome\nVersion\nPuce\nProcesseur\nFlash\nPSRAM\nRAM\nLVGL", \
    "Device\nESPHome\nVersion\nChip\nProcessor\nFlash\nPSRAM\nRAM\nLVGL", \
    "Gerät\nESPHome\nVersion\nChip\nProzessor\nFlash\nPSRAM\nRAM\nLVGL", \
    "Gerät\nESPHome\nVersion\nChip\nProzessor\nFlash\nPSRAM\nRAM \nLVGL") \
  X(S_INFO_NETWORK_LABELS, \
    "Wi-Fi\nSignal\nAdresse IP\nMAC\nHome Assist.\nEn marche\nRedémarrage\nSonde\nÉcran", \
    "Wi-Fi\nSignal\nIP address\nMAC\nHome Assist.\nUptime\nLast reboot\nProbe\nDisplay", \
    "Wi-Fi\nSignal\nIP-Adresse\nMAC\nHome Assist.\nLaufzeit\nNeustart\nSonde\nAnzeige", \
    "Wi-Fi\nSignal\nIP-Àdress\nMAC\nHome Assist.\nLaufzitt\nNeijstàrt\nSond\nBildschirm") \
  X(S_FMT_INFO_SYSTEM, \
    "%s\n%s\nv%s, %s\nESP32-S3 v%d.%d, %d cœurs\n%d MHz : %s\n%u Mo (QIO)\n%s\n%s\n%d.%d.%d", \
    "%s\n%s\nv%s, %s\nESP32-S3 v%d.%d, %d cores\n%d MHz: %s\n%u MB (QIO)\n%s\n%s\n%d.%d.%d", \
    "%s\n%s\nv%s, %s\nESP32-S3 v%d.%d, %d Kerne\n%d MHz: %s\n%u MB (QIO)\n%s\n%s\n%d.%d.%d", \
    "%s\n%s\nv%s, %s\nESP32-S3 v%d.%d, %d Kärn\n%d MHz: %s\n%u MB (QIO)\n%s\n%s\n%d.%d.%d") \
  X(S_FMT_MEM_USED,     "%s / %s (%d %%)",   "%s / %s (%d %%)", \
    "%s / %s (%d %%)", \
    "%s / %s (%d %%)") \
  X(S_FMT_UPTIME_DAYS,  "%u j %02u:%02u", "%u d %02u:%02u", \
    "%u T %02u:%02u", \
    "%u Dàà %02u:%02u") \
  X(S_FMT_SIZE_MB,      "%.1f Mo",        "%.1f MB", \
    "%.1f MB", \
    "%.1f MB") \
  X(S_FMT_SIZE_KB,      "%u Ko",          "%u KB", \
    "%u KB", \
    "%u KB") \
  X(S_INFO_HA_CONNECTED,    "Connecté",     "Connected", \
    "Verbunden", \
    "Verbunde") \
  X(S_INFO_HA_DISCONNECTED, "Non connecté", "Not connected", \
    "Nicht verbunden", \
    "Nit verbunde") \
  X(S_INFO_PROBE_EMULATED,  "Émulée",       "Emulated", \
    "Emuliert", \
    "Emuliert") \
  X(S_INFO_PROBE_FAULT,     "Réelle, en défaut", "Real, faulty", \
    "Echt, fehlerhaft", \
    "Echt, kàputt") \
  X(S_INFO_PROBE_REAL_RELAYS_ON,  "Réelle, relais actifs", "Real, relays active", \
    "Echt, Relais aktiv", \
    "Echt, Relais àktiv") \
  X(S_INFO_PROBE_REAL_RELAYS_EMU, "Réelle, relais émulés", "Real, relays emulated", \
    "Echt, Relais emuliert", \
    "Echt, Relais emuliert") \
  X(S_RST_POWERON,      "Mise sous tension",     "Power on", \
    "Einschalten", \
    "Iischàlte") \
  X(S_RST_SW,           "Logiciel (OTA, reset)", "Software (OTA, reset)", \
    "Software (OTA, Reset)", \
    "Software (OTA, Reset)") \
  X(S_RST_PANIC,        "Erreur (panique)",      "Error (panic)", \
    "Fehler (Panik)", \
    "Fehler (Pànik)") \
  X(S_RST_WDT,          "Chien de garde",        "Watchdog", \
    "Watchdog", \
    "Watchdog") \
  X(S_RST_BROWNOUT,     "Baisse de tension",     "Brownout", \
    "Spannungsabfall", \
    "Spànnung z'nidrig") \
  X(S_RST_DEEPSLEEP,    "Sortie de veille",      "Wake from sleep", \
    "Aufwachen aus dem Schlaf", \
    "Ufwàche") \
  X(S_RST_EXT,          "Bouton reset",          "Reset button", \
    "Reset-Taste", \
    "Reset-Knopf") \
  X(S_RST_UNKNOWN,      "Inconnue",              "Unknown", \
    "Unbekannt", \
    "Unbekànnt") \
  \
  /* ---- Settings > Info: probe and relays, Bluetooth timeout, CPU / RAM monitor ---- */ \
  X(S_INFO_HW,          "SONDE ET RELAIS",       "PROBE AND RELAYS", \
    "SONDE UND RELAIS", \
    "SOND UN RELAIS") \
  X(S_INFO_HW_PROBE,    "Sonde de température réelle", "Real temperature probe", \
    "Echte Temperatursonde", \
    "Echti Temperatürsond") \
  X(S_INFO_HW_RELAYS,   "Relais réels (résistances)",  "Real relays (heating elements)", \
    "Echte Relais (Heizelemente)", \
    "Echti Relais (Heizwiderständ)") \
  X(S_HW_PROBE_EMULATED_SIM, "Émulée (simulation)", "Emulated (simulation)", \
    "Emuliert (Simulation)", \
    "Emuliert (Simulation)") \
  X(S_HW_PROBE_NONE,    "Émulée : aucune sonde réelle installée", "Emulated: no real probe installed", \
    "Emuliert: keine echte Sonde installiert", \
    "Emuliert: kenni echti Sond installiert") \
  X(S_HW_PROBE_OK,      "Réelle : mesure valide", "Real: valid reading", \
    "Echt: gültige Messung", \
    "Echt: Messung isch güet") \
  X(S_HW_PROBE_FAULT,   "Réelle, EN DÉFAUT : chauffe interdite", "Real, FAULTY: heating blocked", \
    "Echt, FEHLERHAFT: Heizen gesperrt", \
    "Echt, KÀPUTT: Heize gsperrt") \
  X(S_HW_RELAYS_REAL,   "Réels : les résistances chauffent vraiment", "Real: the elements really heat", \
    "Echt: Die Heizelemente heizen wirklich", \
    "Echt: d'Heizwiderständ heize wirkli") \
  X(S_HW_RELAYS_REAL_EMU_PROBE, "Réels, sonde émulée : thermostat du four maître", "Real, emulated probe: oven thermostat in charge", \
    "Echt, emulierte Sonde: Ofenthermostat hat Vorrang", \
    "Echt, emulierti Sond: dr Thermostat vum Ofe het's Sàge") \
  X(S_HW_RELAYS_NOT_DETECTED,   "Émulés : relais non détectés (IO11 / IO21)", "Emulated: relays not detected (IO11 / IO21)", \
    "Emuliert: Relais nicht erkannt (IO11 / IO21)", \
    "Emuliert: Relais nit erkannt (IO11 / IO21)") \
  X(S_HW_RELAYS_EMULATED,       "Émulés : aucune résistance alimentée", "Emulated: no element powered", \
    "Emuliert: kein Heizelement versorgt", \
    "Emuliert: kenner Heizwiderstànd versorgt") \
  X(S_HW_RELAYS_PROBE_FAULT,    "Émulés : sonde réelle en défaut", "Emulated: real probe faulty", \
    "Emuliert: echte Sonde fehlerhaft", \
    "Emuliert: echti Sond kàputt") \
  X(S_INFO_PROBE_TIMEOUT, "Sondes BT hors ligne après", "BT probes offline after", \
    "BT-Sonden offline nach", \
    "BT-Sonde offline noh") \
  X(S_INFO_PERF,        "Moniteur CPU et RAM à l'écran", "On-screen CPU and RAM monitor", \
    "CPU- und RAM-Monitor am Bildschirm", \
    "CPU- un RAM-Àzeig uf em Bildschirm") \
  X(S_INFO_PERF_DESC,   "En bas à gauche, sur toutes les pages", "Bottom left, on every page", \
    "Unten links, auf jeder Seite", \
    "Unte links, uf jeder Sitt") \
  X(S_FMT_PERF_OVERLAY, "CPU %d %% / %d %%   SRAM libre %s", "CPU %d%% / %d%%   free SRAM %s", \
    "CPU %d %% / %d %%   SRAM frei %s", \
    "CPU %d %% / %d %%   SRAM frej %s") \
  \
  /* ---- Settings > Info: CPU per task (diagnostic instrumentation only) ---- */ \
  X(S_INFO_TASKS_TITLE, "CPU PAR TÂCHE, EN % D'UN CŒUR (2 S)", "CPU PER TASK, IN % OF ONE CORE (2 S)", \
    "CPU PRO TASK, IN % EINES KERNS (2 S)", \
    "CPU PRO TASK, IN % VUN EIM KÄRN (2 S)") \
  X(S_INFO_TASK_COL_NAME, "Tâche", "Task", \
    "Task", \
    "Task") \
  X(S_INFO_TASK_COL_CORE, "Cœur", "Core", \
    "Kern", \
    "Kärn") \
  X(S_INFO_TASK_COL_CPU,  "Charge", "Load", \
    "Last", \
    "Làscht") \
  X(S_INFO_TASK_LVGL,   "dont affichage LVGL", "of which LVGL display", \
    "davon LVGL-Anzeige", \
    "drvun LVGL-Àzeig") \
  X(S_INFO_TASK_REST,   "dont reste d'ESPHome", "of which rest of ESPHome", \
    "davon übriges ESPHome", \
    "drvun dr Rescht vun ESPHome") \
  \
  /* ---- Settings > Info: charts, energy, PID, errors, release notes ---- */ \
  X(S_INFO_CHART_TEMP,  "TEMPÉRATURE ET CONSIGNE (10 MIN)", "TEMPERATURE AND TARGET (10 MIN)", \
    "TEMPERATUR UND SOLLWERT (10 MIN)", \
    "TEMPERATÜR UN SOLLWERT (10 MIN)") \
  X(S_INFO_CHART_RELAYS, "Relais",      "Relays", \
    "Relais", \
    "Relais") \
  X(S_INFO_CHART_PID,    "Demande PID", "PID demand", \
    "PID-Anforderung", \
    "PID-Àforderung") \
  X(S_INFO_CHART_HEATING, "Chauffe", "Heating", \
    "Heizen", \
    "Heize") \
  X(S_FMT_CHART_SETPOINT, "Consigne %d°", "Target %d°", \
    "Sollwert %d°", \
    "Sollwert %d°") \
  X(S_INFO_CHART_POWER, "PUISSANCE DES RÉSISTANCES, EN W (10 MIN)", "HEATING ELEMENT POWER, IN W (10 MIN)", \
    "LEISTUNG DER HEIZELEMENTE, IN W (10 MIN)", \
    "LEISCHTUNG VUN DE HEIZWIDERSTÄND, IN W (10 MIN)") \
  X(S_INFO_ENERGY,      "CONSOMMATION",     "ENERGY USE", \
    "ENERGIEVERBRAUCH", \
    "STROMVERBRÜCH") \
  X(S_ENERGY_RESET,     "REMETTRE À ZÉRO",  "RESET TO ZERO", \
    "AUF NULL SETZEN", \
    "UF NÜLL SETZE") \
  X(S_ENERGY_RESET_CONFIRM, "CONFIRMER ?",  "CONFIRM?", \
    "BESTÄTIGEN?", \
    "BSTÄTIGE?") \
  X(S_ENERGY_LAST_NONE, "Dernier cycle : aucun", "Last cycle: none", \
    "Letzter Zyklus: keiner", \
    "Letschter Zyklüs: kenner") \
  X(S_FMT_ENERGY_ENDED, ", fini à %s", ", ended at %s", \
    ", beendet um %s", \
    ", fertig um %s") \
  X(S_FMT_ENERGY_LAST,  "Dernier cycle : %.1f kWh (%dh%02d%s)", "Last cycle: %.1f kWh (%dh%02d%s)", \
    "Letzter Zyklus: %.1f kWh (%dh%02d%s)", \
    "Letschter Zyklüs: %.1f kWh (%dh%02d%s)") \
  X(S_FMT_ENERGY_RUNNING, "\nCycle en cours : %.1f kWh", "\nCurrent cycle: %.1f kWh", \
    "\nAktueller Zyklus: %.1f kWh", \
    "\nJetziger Zyklüs: %.1f kWh") \
  X(S_FMT_ENERGY_TOTAL_SINCE, "\nTotal : %.1f kWh depuis le %02d/%02d/%04d", "\nTotal: %.1f kWh since %02d/%02d/%04d", \
    "\nGesamt: %.1f kWh seit %02d.%02d.%04d", \
    "\nZämme: %.1f kWh sitt em %02d.%02d.%04d") \
  X(S_FMT_ENERGY_TOTAL, "\nTotal : %.1f kWh", "\nTotal: %.1f kWh", \
    "\nGesamt: %.1f kWh", \
    "\nZämme: %.1f kWh") \
  X(S_INFO_PID,         "RÉGULATION PID",   "PID CONTROL", \
    "PID-REGELUNG", \
    "PID-REGELUNG") \
  X(S_INFO_PID_LABELS_L, \
    "Kp\nKi\nKd\nIntégrale max\nPuissance\nÉcart", \
    "Kp\nKi\nKd\nIntegral max\nPower\nError", \
    "Kp\nKi\nKd\nIntegral max\nLeistung\nAbweichung", \
    "Kp\nKi\nKd\nIntegràl max\nLeischtung\nÀbwichung") \
  X(S_INFO_PID_LABELS_R, \
    "Régulation\nDemande\nTerme P\nTerme I\nTerme D\nRelais mini", \
    "Control\nDemand\nP term\nI term\nD term\nRelay min", \
    "Regelung\nAnforderung\nP-Anteil\nI-Anteil\nD-Anteil\nRelais min", \
    "Regelung\nÀforderung\nP-Teil\nI-Teil\nD-Teil\nRelais min") \
  X(S_FMT_PID_GAINS, \
    "%.3f%s\n%.5f\n%.2f\n%.0f %% (pertes x%.2f)\n%d W\n%+.1f °C", \
    "%.3f%s\n%.5f\n%.2f\n%.0f %% (losses x%.2f)\n%d W\n%+.1f °C", \
    "%.3f%s\n%.5f\n%.2f\n%.0f %% (Verluste x%.2f)\n%d W\n%+.1f °C", \
    "%.3f%s\n%.5f\n%.2f\n%.0f %% (Verlüscht x%.2f)\n%d W\n%+.1f °C") \
  X(S_PID_AUTOTUNING,   "Auto-réglage", "Autotuning", \
    "Selbstabstimmung läuft", \
    "Selbschtiistellung lauft") \
  X(S_PID_ACTIVE,       "Active",       "Active", \
    "Aktiv", \
    "Àktiv") \
  X(S_PID_STOPPED,      "Arrêtée",      "Stopped", \
    "Gestoppt", \
    "Àghalte") \
  X(S_INFO_ERRORS,      "DERNIÈRES ERREURS", "LATEST ERRORS", \
    "LETZTE FEHLER", \
    "LETSCHTI FEHLER") \
  X(S_INFO_NO_ERRORS,   "Aucune erreur depuis le démarrage", "No error since startup", \
    "Kein Fehler seit dem Start", \
    "Kenner Fehler sitt em Stàrt") \
  /* error list line prefixes (Info page): error / warning */ \
  X(S_ERR_TAG_ERROR,    "ERR",          "ERR", \
    "ERR", \
    "ERR") \
  X(S_ERR_TAG_WARN,     "ALR",          "WRN", \
    "WRN", \
    "WRN") \
  X(S_INFO_CHANGES,     "NOUVEAUTÉS DE CETTE VERSION", "WHAT'S NEW IN THIS VERSION", \
    "NEU IN DIESER VERSION", \
    "NEJ IN DÄRE VERSION") \
  \
  /* ---- Settings > Info: reset and restart buttons ---- */ \
  X(S_RESET_ALL,        "TOUT RÉINITIALISER",     "RESET EVERYTHING", \
    "ALLES ZURÜCKSETZEN", \
    "ÀLLES ZRUCKSETZE") \
  X(S_RESET_CONFIRM,    "APPUYER POUR CONFIRMER", "PRESS TO CONFIRM", \
    "ZUM BESTÄTIGEN DRÜCKEN", \
    "DRUCKE ZUEM BSTÄTIGE") \
  X(S_RESET_RUNNING,    "RÉINITIALISATION",       "RESETTING", \
    "ZURÜCKSETZEN", \
    "ZRUCKSETZE") \
  X(S_REBOOT,           "REDÉMARRER",             "RESTART", \
    "NEU STARTEN", \
    "NEJ STÀRTE") \
  X(S_REBOOT_CONFIRM,   "APPUYER POUR REDÉMARRER", "PRESS TO RESTART", \
    "ZUM NEUSTART DRÜCKEN", \
    "DRUCKE ZUEM NEJ STÀRTE") \
  X(S_REBOOT_RUNNING,   "REDÉMARRAGE",            "RESTARTING", \
    "NEUSTART", \
    "NEJSTÀRT") \
  \
  /* ---- Wi-Fi pages (networks, password) ---- */ \
  X(S_WIFI_TITLE,     "Réseau Wi-Fi", "Wi-Fi network", \
    "WLAN-Netzwerk", \
    "Wi-Fi-Netz") \
  X(S_WIFI_NEARBY,    "RÉSEAUX À PROXIMITÉ", "NETWORKS NEARBY", \
    "NETZWERKE IN DER NÄHE", \
    "NETZ IN DR NÄCHI") \
  X(S_WIFI_REFRESH,   "ACTUALISER", "REFRESH", \
    "AKTUALISIEREN", \
    "NEJ LÀDE") \
  X(S_WIFI_DISCONNECT, "SE DÉCONNECTER", "DISCONNECT", \
    "TRENNEN", \
    "TRENNE") \
  X(S_WIFI_TURN_ON,   "ACTIVER", "TURN ON", \
    "EINSCHALTEN", \
    "IISCHÀLTE") \
  X(S_FMT_WIFI_CONNECTED, "Connecté à %s", "Connected to %s", \
    "Verbunden mit %s", \
    "Verbunde mit %s") \
  X(S_FMT_WIFI_DETAIL, "IP %s   signal %d dBm", "IP %s   signal %d dBm", \
    "IP %s   Signal %d dBm", \
    "IP %s   Signal %d dBm") \
  X(S_FMT_WIFI_CONNECTING, "Connexion à %s...", "Connecting to %s...", \
    "Verbinde mit %s...", \
    "Verbind mit %s...") \
  X(S_FMT_WIFI_FAILED, "Échec de connexion à %s", "Could not connect to %s", \
    "Verbindung mit %s fehlgeschlagen", \
    "Verbindung mit %s isch schief gànge") \
  X(S_WIFI_OFF,       "Wi-Fi coupé", "Wi-Fi off", \
    "WLAN aus", \
    "Wi-Fi üss") \
  X(S_WIFI_OFF_NOTE,  "Aucun réseau, même après un redémarrage", "No network, even after a restart", \
    "Kein Netzwerk, auch nach einem Neustart", \
    "Kenn Netz, au noh eme Neijstàrt") \
  X(S_WIFI_SEARCHING, "Recherche des réseaux...", "Searching for networks...", \
    "Suche nach Netzwerken...", \
    "Suech noh Netz...") \
  X(S_WIFI_SAVED,     "mémorisé", "saved", \
    "gespeichert", \
    "gspeichert") \
  X(S_WIFI_OPEN,      "ouvert", "open", \
    "offen", \
    "offe") \
  X(S_WIFI_SAVED_OUT, "mémorisé, hors de portée", "saved, out of range", \
    "gespeichert, außer Reichweite", \
    "gspeichert, z'wit ewäg") \
  X(S_WIFI_HOME_OUT,  "réseau du firmware, hors de portée", "firmware network, out of range", \
    "Firmware-Netzwerk, außer Reichweite", \
    "Netz vun dr Firmware, z'wit ewäg") \
  X(S_FMT_WIFI_NETWORK, "Réseau : %s", "Network: %s", \
    "Netzwerk: %s", \
    "Netz: %s") \
  X(S_WIFI_PASSWORD,  "Mot de passe", "Password", \
    "Passwort", \
    "Pàsswort") \
  X(S_WIFI_CONNECT,   "SE CONNECTER", "CONNECT", \
    "VERBINDEN", \
    "VERBINDE") \
  \
  /* ---- Manual time page and boot splash ---- */ \
  X(S_SETTIME_TITLE,  "DATE ET HEURE", "DATE AND TIME", \
    "DATUM UND UHRZEIT", \
    "DÀTUM UN ZITT") \
  X(S_SETTIME_NOTE,   "Heure non reçue du réseau", "No time received from the network", \
    "Keine Uhrzeit vom Netzwerk erhalten", \
    "Kenni Zitt vum Netz bikumme") \
  X(S_SETTIME_LATER,  "PLUS TARD", "LATER", \
    "SPÄTER", \
    "SPÄTER") \
  X(S_SETTIME_NOTE_NTP, "Heure du réseau : un réglage manuel est remplacé à la synchro suivante", \
    "Network time: a manual setting is replaced at the next synchronization", \
    "Netzwerkzeit: eine manuelle Einstellung wird beim nächsten Abgleich ersetzt", \
    "Zitt vum Netz: e Istellung vun Hànd wird bim nächschte Àbglich ersetzt") \
  X(S_MENU_TIME,      "Date et heure", "Date & time", \
    "Datum & Uhrzeit", \
    "Dàtum un Zitt") \
  X(S_ST_DAY,         "Jour", "Day", \
    "Tag", \
    "Dàà") \
  X(S_ST_MONTH,       "Mois", "Month", \
    "Monat", \
    "Monet") \
  X(S_ST_YEAR,        "Année", "Year", \
    "Jahr", \
    "Johr") \
  X(S_ST_HOUR,        "Heure", "Hour", \
    "Stunde", \
    "Stund") \
  X(S_ST_MINUTE,      "Minute", "Minute", \
    "Minute", \
    "Minüt") \
  X(S_SPLASH_TAGLINE,   "DEPUIS 1683", "SINCE 1683", \
    "SEIT 1683", \
    "SITT 1683") \
  X(S_SPLASH_NO_TIME,   "Heure non définie  -  toucher l'écran pour la régler", "Time not set  -  tap the screen to set it", \
    "Uhrzeit nicht eingestellt  -  zum Einstellen Bildschirm berühren", \
    "Zitt nit iigstellt  -  Bildschirm àlànge fer sie z'stelle") \
  X(S_BOOT_WIFI_SEARCH, "Recherche des réseaux Wi-Fi...", "Looking for Wi-Fi networks...", \
    "Suche nach WLAN-Netzwerken...", \
    "Suech noh Wi-Fi-Netz...") \
  X(S_FMT_BOOT_WIFI,    "Connexion au Wi-Fi « %s »...", "Connecting to Wi-Fi \"%s\"...", \
    "Verbinde mit WLAN \"%s\"...", \
    "Verbind mit Wi-Fi \"%s\"...") \
  X(S_FMT_BOOT_NTP,     "Attente de la synchronisation de l'heure...  %d s", "Waiting for time synchronization...  %d s", \
    "Warte auf Zeitsynchronisierung...  %d s", \
    "Wàrt uf d'Zitt vum Netz...  %d s") \
  \
  /* ---- Bluetooth probe page: state, values, battery ---- */ \
  X(S_PROBE_TITLE,      "Sonde Bluetooth",       "Bluetooth probe", \
    "Bluetooth-Sonde", \
    "Bluetooth-Sond") \
  X(S_PROBE_NONE,       "Aucune sonde associée", "No probe paired", \
    "Keine Sonde gekoppelt", \
    "Kenni Sond verbunde") \
  X(S_PROBE_SEARCHING,  "Recherche de la sonde", "Looking for the probe", \
    "Suche nach der Sonde", \
    "Suech noh dr Sond") \
  X(S_PROBE_CONNECTED,  "Sonde connectée",       "Probe connected", \
    "Sonde verbunden", \
    "Sond verbunde") \
  X(S_PROBE_LOST,       "Sonde déconnectée",     "Probe disconnected", \
    "Sonde getrennt", \
    "Sond getrennt") \
  X(S_PROBE_BLE_FAILED, \
    "Bluetooth en échec au démarrage précédent : écoute suspendue jusqu'au prochain scan.", \
    "Bluetooth failed at the previous start: listening paused until the next scan.", \
    "Bluetooth beim letzten Start fehlgeschlagen: Empfang bis zum nächsten Scan pausiert.", \
    "Bluetooth isch bim letschte Stàrt schief gànge: Empfàng bis zuem nächschte Scan àghalte.") \
  X(S_PROBE_HINT, \
    "Lancer un scan, puis toucher la sonde dans la liste pour l'associer.", \
    "Run a scan, then tap the probe in the list to pair it.", \
    "Scan starten, dann die Sonde in der Liste antippen, um sie zu koppeln.", \
    "E Scan stàrte, noh d'Sond in dr Lischt àlànge fer sie z'verbinde.") \
  X(S_FMT_PROBE_SEEN,   "signal %d dBm, vue il y a %u s", "signal %d dBm, seen %u s ago", \
    "Signal %d dBm, gesehen vor %u s", \
    "Signal %d dBm, gsehn vor %u s") \
  X(S_PROBE_NOT_SEEN,   "pas encore vue depuis le démarrage", "not seen since startup", \
    "seit dem Start noch nicht gesehen", \
    "sitt em Stàrt noch nit gsehn") \
  X(S_FMT_PROBE_DATA_AGE, "Vu il y a %u s", "Seen %u s ago", \
    "Gesehen vor %u s", \
    "Gsehn vor %u s") \
  X(S_PROBE_DATA_NOW,   "Vu maintenant",  "Seen now", \
    "Gerade gesehen", \
    "Grad gsehn") \
  X(S_PROBE_TEMPS,      "TEMPÉRATURES DE LA SONDE", "PROBE TEMPERATURES", \
    "SONDENTEMPERATUREN", \
    "TEMPERATÜRE VUN DR SOND") \
  X(S_PROBE_SENSOR_VALS, "MESURES DU CAPTEUR", "SENSOR READINGS", \
    "SENSORMESSWERTE", \
    "MESSWERT VUM SENSOR") \
  X(S_PROBE_TIP,        "Pointe (à cœur)", "Tip (core)", \
    "Spitze (Kern)", \
    "Spitz (Kärn)") \
  X(S_PROBE_AMBIENT,    "Ambiance",         "Ambient", \
    "Umgebung", \
    "Umgebung") \
  X(S_PROBE_TEMP,       "Température", "Temperature", \
    "Temperatur", \
    "Temperatür") \
  X(S_PROBE_HUM,        "Humidité (%)", "Humidity (%)", \
    "Feuchte (%)", \
    "Fiechtigkeit (%)") \
  X(S_PROBE_SOIL,       "Humidité du sol (%)", "Soil moisture (%)", \
    "Bodenfeuchte (%)", \
    "Bodefiechtigkeit (%)") \
  X(S_PROBE_CH1,        "Voie 1",      "Channel 1", \
    "Kanal 1", \
    "Kànàl 1") \
  X(S_PROBE_CH2,        "Voie 2",      "Channel 2", \
    "Kanal 2", \
    "Kànàl 2") \
  X(S_FMT_MAIN_PROBE_TIP, "Pointe %s",   "Tip %s", \
    "Spitze %s", \
    "Spitz %s") \
  X(S_PROBE_LIFE_WAIT,  "Estimation...", "Estimating...", \
    "Schätzung...", \
    "Schätzung...") \
  X(S_FMT_PROBE_LIFE,   "~%d h %02d",   "~%dh %02dm", \
    "~%d Std %02d", \
    "~%d Std. %02d") \
  X(S_PROBE_LIFE_LONG,  "> 24 h",       "> 24h", \
    "> 24 Std", \
    "> 24 Std.") \
  X(S_PROBE_BATTERY,    "Batterie",         "Battery", \
    "Akku", \
    "Bàtterie") \
  X(S_PROBE_FRAMES_TITLE, "DONNÉES REÇUES",     "RECEIVED DATA", \
    "EMPFANGENE DATEN", \
    "BIKUMMENI DÀTE") \
  X(S_PROBE_NO_DATA,    "Aucune donnée reçue pour l'instant", "No data received yet", \
    "Noch keine Daten empfangen", \
    "Noch kenni Dàte bikumme") \
  X(S_PROBE_BTN_FORGET, "OUBLIER", "FORGET", \
    "VERGESSEN", \
    "VERGESSE") \
  \
  /* ---- Bluetooth probe page: scan, new device found ---- */ \
  X(S_BLE_TITLE,        "BLUETOOTH À PROXIMITÉ", "NEARBY BLUETOOTH", \
    "BLUETOOTH IN DER NÄHE", \
    "BLUETOOTH IN DR NÄCHI") \
  X(S_BLE_BTN_SCAN,     "SCANNER",   "SCAN", \
    "SUCHEN", \
    "SUECHE") \
  X(S_BLE_BTN_SCANNING, "RECHERCHE", "SEARCHING", \
    "SUCHE LÄUFT", \
    "SUECHT...") \
  X(S_BLE_IDLE, \
    "Appuyer sur SCANNER pour lister les appareils proches.", \
    "Press SCAN to list nearby devices.", \
    "SUCHEN drücken, um Geräte in der Nähe aufzulisten.", \
    "SUECHE drucke fer d'Geräte in dr Nächi z'sehn.") \
  X(S_FMT_BLE_RUNNING,  "Recherche en cours : %d s, %d appareils vus", "Searching: %d s, %d devices seen", \
    "Suche läuft: %d s, %d Geräte gesehen", \
    "Suech lauft: %d s, %d Geräte gsehn") \
  X(S_FMT_BLE_DONE,     "%d appareils trouvés : %d avec un nom, %d sans nom", "%d devices found: %d named, %d unnamed", \
    "%d Geräte gefunden: %d mit Namen, %d ohne Namen", \
    "%d Geräte gfunde: %d mit Nàme, %d ohne Nàme") \
  X(S_BLE_NONE,         "Aucun appareil nommé", "No named device", \
    "Kein Gerät mit Namen", \
    "Kenn Gerät mit Nàme") \
  X(S_BLE_UNNAMED,      "(sans nom)", "(no name)", \
    "(ohne Namen)", \
    "(ohne Nàme)") \
  X(S_FMT_BLE_IN_SLOT,  "Sonde %d",   "Probe %d", \
    "Sonde %d", \
    "Sond %d") \
  X(S_BLE_LATER,        "Proposé",    "Suggested", \
    "Vorgeschlagen", \
    "Vorgschlàge") \
  X(S_DISC_TITLE,       "Nouvelle sonde détectée", "New probe found", \
    "Neue Sonde gefunden", \
    "Neiji Sond gfunde") \
  X(S_DISC_ADD,         "AJOUTER",                "ADD", \
    "HINZUFÜGEN", \
    "DRZÜEDÜEN") \
  X(S_DISC_IGNORE,      "IGNORER",                "IGNORE", \
    "IGNORIEREN", \
    "IGNORIERE") \
  X(S_FMT_DISC_PROTO,   "Protocole : %s",         "Protocol: %s", \
    "Protokoll: %s", \
    "Protokoll: %s") \
  X(S_FMT_DISC_FRAME,   "Dernière trame : %s",    "Last frame: %s", \
    "Letzter Frame: %s", \
    "Letschter Frame: %s") \
  X(S_DISC_NO_FRAME,    "Dernière trame : aucune (rien dans ses annonces)", "Last frame: none (nothing in its advertisements)", \
    "Letzter Frame: keiner (nichts in den Advertisements)", \
    "Letschter Frame: kenner (nix in sine Àküendigunge)") \
  \
  /* ---- Bluetooth probe page: tip alarm (panel and alarm message) ---- */ \
  X(S_PROBE_ALARM_TITLE, "ALARME DE LA POINTE", "TIP ALARM", \
    "SPITZENALARM", \
    "ÀLÀRM VUN DR SPITZ") \
  X(S_FMT_PROBE_ALARM_NOW, "Actuellement %s", "Now %s", \
    "Aktuell %s", \
    "Jetz %s") \
  X(S_FMT_PROBE_ALARM_CAP, "Alarme de la pointe : %s", "Tip alarm: %s", \
    "Spitzenalarm: %s", \
    "Àlàrm vun dr Spitz: %s") \
  X(S_ALARM_LO,         "PAS EN DESSOUS DE", "NOT BELOW", \
    "NICHT UNTER", \
    "NIT UNTER") \
  X(S_ALARM_HI,         "PAS AU-DESSUS DE",  "NOT ABOVE", \
    "NICHT ÜBER", \
    "NIT IWWER") \
  X(S_FMT_ALARM_MIN,    "min %d°",     "min. %d°", \
    "min %d°", \
    "min. %d°") \
  X(S_FMT_ALARM_MAX,    "max %d°",     "max. %d°", \
    "max %d°", \
    "max. %d°") \
  X(S_FMT_ALARM_ETA_M,  "%s (~%d min)", "%s (~%d min.)", \
    "%s (~%d min)", \
    "%s (~%d min.)") \
  X(S_FMT_ALARM_ETA_H,  "%s (~%d h %02d)", "%s (~%dh%02d)", \
    "%s (~%d Std %02d)", \
    "%s (~%d Std. %02d)") \
  X(S_FMT_PROBE_ALARM_MSG, "Sonde %d : %s", "Probe %d: %s", \
    "Sonde %d: %s", \
    "Sond %d: %s") \
  X(S_FMT_ALARM_SUB_LO, "En dessous de %d° !", "Below %d°!", \
    "Unter %d°!", \
    "Unter %d° !") \
  X(S_FMT_ALARM_SUB_HI, "Au-dessus de %d° !", "Above %d°!", \
    "Über %d°!", \
    "Iwwer %d° !") \
  X(S_ALARM_TOUCH,      "Toucher l'écran pour arrêter", "Touch the screen to stop", \
    "Bildschirm berühren zum Stoppen", \
    "Bildschirm àlànge fer àbzstelle") \
  \
  /* ---- Diagnostic test pill (validate.py runs, instrumentation only) ---- */ \
  X(S_FMT_DIAG_ARM,    "TOUCHER POUR LANCER LES TESTS (AUTO DANS %d S)", "TAP TO START THE TESTS (AUTO IN %d S)", \
    "TIPPEN, UM DIE TESTS ZU STARTEN (AUTO IN %d S)", \
    "ÀLÀNGE FER D'TESCHT Z'STÀRTE (AUTO IN %d S)") \
  X(S_FMT_DIAG_TEST,   "TEST : %s - TOUCHER POUR ANNULER", "TEST: %s - TAP TO CANCEL", \
    "TEST: %s - TIPPEN ZUM ABBRECHEN", \
    "TESCHT: %s - ÀLÀNGE ZUEM ÀBBRECHE") \
  X(S_DIAG_TEST_RUNNING, "TEST EN COURS - TOUCHER POUR ANNULER", "TEST RUNNING - TAP TO CANCEL", \
    "TEST LÄUFT - TIPPEN ZUM ABBRECHEN", \
    "TESCHT LAUFT - ÀLÀNGE ZUEM ÀBBRECHE") \
  X(S_DIAG_TEST_PASS,  "TEST TERMINÉ : OK - TOUCHER POUR FERMER", "TEST DONE: OK - TAP TO CLOSE", \
    "TEST FERTIG: OK - TIPPEN ZUM SCHLIESSEN", \
    "TESCHT FERTI: OK - ÀLÀNGE ZUEM ZÜEMACHE") \
  X(S_DIAG_TEST_WARN,  "TEST TERMINÉ : AVERTISSEMENTS - TOUCHER POUR FERMER", "TEST DONE: WARNINGS - TAP TO CLOSE", \
    "TEST FERTIG: WARNUNGEN - TIPPEN ZUM SCHLIESSEN", \
    "TESCHT FERTI: WÀRNUNGE - ÀLÀNGE ZUEM ZÜEMACHE") \
  X(S_DIAG_TEST_FAIL,  "TEST TERMINÉ : ÉCHEC - TOUCHER POUR FERMER", "TEST DONE: FAILED - TAP TO CLOSE", \
    "TEST FERTIG: FEHLGESCHLAGEN - TIPPEN ZUM SCHLIESSEN", \
    "TESCHT FERTI: SCHIEF GÀNGE - ÀLÀNGE ZUEM ZÜEMACHE")
// clang-format on

// Keys: S_BTN_START, S_STATE_OFF...
enum StrId : uint16_t {
#define I18N_KEY(key, fr, en, de, als) key,
  I18N_STRINGS(I18N_KEY)
#undef I18N_KEY
  S_COUNT
};

// Languages, in the order of the columns above
enum Lang : uint8_t { LANG_FR = 0, LANG_EN = 1, LANG_DE = 2, LANG_ALS = 3, LANG_COUNT };

static const char *const I18N_FR[S_COUNT] = {
#define I18N_FR_TEXT(key, fr, en, de, als) fr,
    I18N_STRINGS(I18N_FR_TEXT)
#undef I18N_FR_TEXT
};
static const char *const I18N_EN[S_COUNT] = {
#define I18N_EN_TEXT(key, fr, en, de, als) en,
    I18N_STRINGS(I18N_EN_TEXT)
#undef I18N_EN_TEXT
};
static const char *const I18N_DE[S_COUNT] = {
#define I18N_DE_TEXT(key, fr, en, de, als) de,
    I18N_STRINGS(I18N_DE_TEXT)
#undef I18N_DE_TEXT
};
static const char *const I18N_ALS[S_COUNT] = {
#define I18N_ALS_TEXT(key, fr, en, de, als) als,
    I18N_STRINGS(I18N_ALS_TEXT)
#undef I18N_ALS_TEXT
};

static const char *const *const I18N_TABLES[LANG_COUNT] = {I18N_FR, I18N_EN, I18N_DE, I18N_ALS};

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
