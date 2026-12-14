// On-screen text: French (default), English, German, Alsatian, Spanish,
// Portuguese, Italian, Croatian and Ukrainian.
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
// German spelling, with à for the open a), Spanish, European Portuguese,
// Italian, Croatian, Ukrainian. Croatian and Ukrainian months are in the
// genitive: they are only used in dates ("12. prosinca", "12 грудня"). Adding a language: add a column to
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
    "ÜSS", \
    "APAGADO", \
    "DESLIGADO", \
    "SPENTO", \
    "ISKLJUČENO", \
    "ВИМКНЕНО") \
  X(S_STATE_PREHEAT,    "PRÉCHAUFFAGE",     "PREHEATING", \
    "VORHEIZEN", \
    "VORHEIZE", \
    "PRECALENTANDO", \
    "PRÉ-AQUECIMENTO", \
    "PRERISCALDAMENTO", \
    "PREDGRIJAVANJE", \
    "РОЗІГРІВ") \
  X(S_STATE_COOKING,    "CUISSON",          "COOKING", \
    "GAREN", \
    "KOCHE", \
    "COCCIÓN", \
    "COZEDURA", \
    "COTTURA", \
    "PEČENJE", \
    "ПРИГОТУВАННЯ") \
  X(S_STATE_COOLING,    "REFROIDISSEMENT",  "COOLING", \
    "ABKÜHLEN", \
    "ABKIEHLE", \
    "ENFRIAMIENTO", \
    "ARREFECIMENTO", \
    "RAFFREDDAMENTO", \
    "HLAĐENJE", \
    "ОХОЛОДЖЕННЯ") \
  X(S_BTN_START,        "DÉMARRER",         "START", \
    "STARTEN", \
    "STARTE", \
    "INICIAR", \
    "INICIAR", \
    "AVVIA", \
    "POKRENI", \
    "ПУСК") \
  X(S_BTN_STOP,         "ARRÊTER",          "STOP", \
    "STOPPEN", \
    "ÀNHALTE", \
    "DETENER", \
    "PARAR", \
    "FERMA", \
    "ZAUSTAVI", \
    "СТОП") \
  X(S_BTN_OK,           "VALIDER",          "CONFIRM", \
    "BESTÄTIGEN", \
    "BSTÄTIGE", \
    "ACEPTAR", \
    "CONFIRMAR", \
    "CONFERMA", \
    "POTVRDI", \
    "ПІДТВЕРДИТИ") \
  X(S_TIME_READY_IN,    "PRÊT DANS",        "READY IN", \
    "BEREIT IN", \
    "PARAT IN", \
    "LISTO EN", \
    "PRONTO EM", \
    "PRONTO TRA", \
    "SPREMNO ZA", \
    "ГОТОВО ЧЕРЕЗ") \
  X(S_TIME_REMAINING,   "RESTE",            "REMAINING", \
    "RESTZEIT", \
    "NOCH", \
    "QUEDAN", \
    "FALTAM", \
    "RESTANO", \
    "PREOSTALO", \
    "ЗАЛИШИЛОСЬ") \
  X(S_TIME_DURATION,    "DURÉE",            "ELAPSED", \
    "DAUER", \
    "DÜRT SCHUN", \
    "DURACIÓN", \
    "DURAÇÃO", \
    "DURATA", \
    "TRAJANJE", \
    "ТРИВАЛІСТЬ") \
  X(S_TIME_DONE_SINCE,  "TERMINÉ DEPUIS",   "DONE FOR", \
    "FERTIG SEIT", \
    "FERTI SITT", \
    "TERMINADO HACE", \
    "TERMINADO HÁ", \
    "FINITO DA", \
    "GOTOVO PRIJE", \
    "ГОТОВО ВЖЕ") \
  X(S_TIME_TIMER,       "MINUTEUR",         "TIMER", \
    "TIMER", \
    "WECKER", \
    "TEMPORIZADOR", \
    "TEMPORIZADOR", \
    "TIMER", \
    "TIMER", \
    "ТАЙМЕР") \
  X(S_FMT_END_AT,       "Fin prévue à %s", "Ends at %s", \
    "Ende um %s", \
    "Fertig um %s", \
    "Fin previsto a las %s", \
    "Fim previsto às %s", \
    "Fine prevista alle %s", \
    "Kraj u %s", \
    "Завершення о %s") \
  X(S_SETPOINT,         "Consigne",         "Target", \
    "Solltemperatur", \
    "Sollwert", \
    "Consigna", \
    "Objetivo", \
    "Impostazione", \
    "Zadano", \
    "Задано") \
  X(S_SP_HINT,          "Appui long sur - / + pour défiler", "Hold - / + to scroll", \
    "- / + gedrückt halten zum Blättern", \
    "- / + gedruckt hàlte zuem Blättere", \
    "Mantener - / + para desplazar", \
    "Manter - / + premido para avançar", \
    "Tieni premuto - / + per scorrere", \
    "Držite - / + za brzo listanje", \
    "Утримуйте - / + для прокрутки") \
  \
  /* ---- Sleep screen ---- */ \
  X(S_DAY_SUN, "Dimanche", "Sunday", \
    "Sonntag", \
    "Sunntig", \
    "Domingo", \
    "Domingo", \
    "Domenica", \
    "Nedjelja", \
    "Неділя") X(S_DAY_MON, "Lundi", "Monday", \
    "Montag", \
    "Mäntig", \
    "Lunes", \
    "Segunda", \
    "Lunedì", \
    "Ponedjeljak", \
    "Понеділок") X(S_DAY_TUE, "Mardi", "Tuesday", \
    "Dienstag", \
    "Zischtig", \
    "Martes", \
    "Terça", \
    "Martedì", \
    "Utorak", \
    "Вівторок") \
  X(S_DAY_WED, "Mercredi", "Wednesday", \
    "Mittwoch", \
    "Mittwuch", \
    "Miércoles", \
    "Quarta", \
    "Mercoledì", \
    "Srijeda", \
    "Середа") X(S_DAY_THU, "Jeudi", "Thursday", \
    "Donnerstag", \
    "Dunnerstig", \
    "Jueves", \
    "Quinta", \
    "Giovedì", \
    "Četvrtak", \
    "Четвер") X(S_DAY_FRI, "Vendredi", "Friday", \
    "Freitag", \
    "Fridig", \
    "Viernes", \
    "Sexta", \
    "Venerdì", \
    "Petak", \
    "П’ятниця") \
  X(S_DAY_SAT, "Samedi", "Saturday", \
    "Samstag", \
    "Sàmschtig", \
    "Sábado", \
    "Sábado", \
    "Sabato", \
    "Subota", \
    "Субота") \
  X(S_MONTH_JAN, "janvier", "January", \
    "Januar", \
    "Jänner", \
    "enero", \
    "janeiro", \
    "gennaio", \
    "siječnja", \
    "січня") X(S_MONTH_FEB, "février", "February", \
    "Februar", \
    "Februar", \
    "febrero", \
    "fevereiro", \
    "febbraio", \
    "veljače", \
    "лютого") X(S_MONTH_MAR, "mars", "March", \
    "März", \
    "Märze", \
    "marzo", \
    "março", \
    "marzo", \
    "ožujka", \
    "березня") \
  X(S_MONTH_APR, "avril", "April", \
    "April", \
    "Àpril", \
    "abril", \
    "abril", \
    "aprile", \
    "travnja", \
    "квітня") X(S_MONTH_MAY, "mai", "May", \
    "Mai", \
    "Mäi", \
    "mayo", \
    "maio", \
    "maggio", \
    "svibnja", \
    "травня") X(S_MONTH_JUN, "juin", "June", \
    "Juni", \
    "Jüni", \
    "junio", \
    "junho", \
    "giugno", \
    "lipnja", \
    "червня") \
  X(S_MONTH_JUL, "juillet", "July", \
    "Juli", \
    "Jüli", \
    "julio", \
    "julho", \
    "luglio", \
    "srpnja", \
    "липня") X(S_MONTH_AUG, "août", "August", \
    "August", \
    "Augscht", \
    "agosto", \
    "agosto", \
    "agosto", \
    "kolovoza", \
    "серпня") X(S_MONTH_SEP, "septembre", "September", \
    "September", \
    "September", \
    "septiembre", \
    "setembro", \
    "settembre", \
    "rujna", \
    "вересня") \
  X(S_MONTH_OCT, "octobre", "October", \
    "Oktober", \
    "Oktober", \
    "octubre", \
    "outubro", \
    "ottobre", \
    "listopada", \
    "жовтня") X(S_MONTH_NOV, "novembre", "November", \
    "November", \
    "Novämber", \
    "noviembre", \
    "novembro", \
    "novembre", \
    "studenoga", \
    "листопада") X(S_MONTH_DEC, "décembre", "December", \
    "Dezember", \
    "Dezämber", \
    "diciembre", \
    "dezembro", \
    "dicembre", \
    "prosinca", \
    "грудня") \
  X(S_FMT_SLEEP_COOLING, "Refroidissement  %.1f°", "Cooling down  %.1f°", \
    "Abkühlung  %.1f°", \
    "Abkiehle  %.1f°", \
    "Enfriando  %.1f°", \
    "A arrefecer  %.1f°", \
    "Raffreddamento  %.1f°", \
    "Hlađenje  %.1f°", \
    "Охолодження  %.1f°") \
  \
  /* ---- OTA update page ---- */ \
  X(S_OTA_TITLE,        "MISE À JOUR",               "UPDATE", \
    "AKTUALISIERUNG", \
    "UPDATE", \
    "ACTUALIZACIÓN", \
    "ATUALIZAÇÃO", \
    "AGGIORNAMENTO", \
    "AŽURIRANJE", \
    "ОНОВЛЕННЯ") \
  X(S_OTA_DONT_UNPLUG,  "NE PAS DÉBRANCHER LE FOUR", "DO NOT UNPLUG THE OVEN", \
    "OFEN NICHT VOM STROM TRENNEN", \
    "DR OFE NIT ÀBSTECKE", \
    "NO DESENCHUFAR EL HORNO", \
    "NÃO DESLIGAR O FORNO", \
    "NON SCOLLEGARE IL FORNO", \
    "NE ISKLJUČUJTE PEĆNICU", \
    "НЕ ВІДКЛЮЧАЙТЕ ДУХОВКУ") \
  X(S_FMT_OTA_VERSIONS, "Version %s vers %s", "Version %s to %s", \
    "Version %s auf %s", \
    "Version %s uf %s", \
    "Versión %s a %s", \
    "Versão %s para %s", \
    "Versione %s a %s", \
    "Verzija %s na %s", \
    "Версія %s на %s") \
  X(S_OTA_CONFIRM_TITLE, "NOUVEAU FIRMWARE", "NEW FIRMWARE", \
    "NEUE FIRMWARE", \
    "NEJI FIRMWARE", \
    "NUEVO FIRMWARE", \
    "NOVO FIRMWARE", \
    "NUOVO FIRMWARE", \
    "NOVI FIRMWARE", \
    "НОВА ПРОШИВКА") \
  X(S_FMT_OTA_CURRENT,  "Actuelle : %s   %s", "Current: %s   %s", \
    "Aktuell: %s   %s", \
    "Jetz: %s   %s", \
    "Actual: %s   %s", \
    "Atual: %s   %s", \
    "Attuale: %s   %s", \
    "Trenutna: %s   %s", \
    "Поточна: %s   %s") \
  X(S_FMT_OTA_NEW,      "Nouvelle : %s   %s", "New: %s   %s", \
    "Neu: %s   %s", \
    "Nej: %s   %s", \
    "Nueva: %s   %s", \
    "Nova: %s   %s", \
    "Nuova: %s   %s", \
    "Nova: %s   %s", \
    "Нова: %s   %s") \
  X(S_OTA_INSTRUMENTED, "Contient de l'instrumentation de diagnostic", "Includes diagnostic instrumentation", \
    "Enthält Diagnose-Instrumentierung", \
    "Mit Diagnose-Instrumentierung", \
    "Incluye instrumentación de diagnóstico", \
    "Inclui instrumentação de diagnóstico", \
    "Include strumentazione di diagnostica", \
    "Sadrži dijagnostičku instrumentaciju", \
    "Містить діагностичні засоби") \
  X(S_OTA_INSTALL_IN,   "Installation dans", "Installing in", \
    "Installation in", \
    "Installiert in", \
    "Instalación en", \
    "Instalação em", \
    "Installazione tra", \
    "Instalacija za", \
    "Встановлення через") \
  X(S_OTA_CANCEL,       "ANNULER",            "CANCEL", \
    "ABBRECHEN", \
    "ÀBBRECHE", \
    "CANCELAR", \
    "CANCELAR", \
    "ANNULLA", \
    "ODUSTANI", \
    "СКАСУВАТИ") \
  X(S_OTA_CANCELLED,    "MISE À JOUR ANNULÉE", "UPDATE CANCELLED", \
    "AKTUALISIERUNG ABGEBROCHEN", \
    "UPDATE ÀBGEBROCHE", \
    "ACTUALIZACIÓN CANCELADA", \
    "ATUALIZAÇÃO CANCELADA", \
    "AGGIORNAMENTO ANNULLATO", \
    "AŽURIRANJE OTKAZANO", \
    "ОНОВЛЕННЯ СКАСОВАНО") \
  X(S_OTA_DONE,         "TERMINÉ, REDÉMARRAGE",      "DONE, RESTARTING", \
    "FERTIG, NEUSTART", \
    "FERTI, NEJ STARTE", \
    "LISTO, REINICIANDO", \
    "CONCLUÍDO, A REINICIAR", \
    "FATTO, RIAVVIO", \
    "GOTOVO, PONOVNO POKRETANJE", \
    "ГОТОВО, ПЕРЕЗАПУСК") \
  X(S_OTA_FAILED,       "ÉCHEC DE LA MISE À JOUR",   "UPDATE FAILED", \
    "AKTUALISIERUNG FEHLGESCHLAGEN", \
    "UPDATE ISCH SCHIEF GÀNGE", \
    "ERROR DE ACTUALIZACIÓN", \
    "FALHA NA ATUALIZAÇÃO", \
    "AGGIORNAMENTO NON RIUSCITO", \
    "AŽURIRANJE NIJE USPJELO", \
    "ПОМИЛКА ОНОВЛЕННЯ") \
  \
  /* ---- Timer page ---- */ \
  X(S_TMR_TITLE,        "Minuteur",        "Timer", \
    "Timer", \
    "Wecker", \
    "Temporizador", \
    "Temporizador", \
    "Timer", \
    "Timer", \
    "Таймер") \
  X(S_TMR_HINT,         "Démarre quand le four est chaud", "Starts when the oven is hot", \
    "Startet, sobald der Ofen heiß ist", \
    "Fàngt à, wenn dr Ofe heiß isch", \
    "Empieza cuando el horno está caliente", \
    "Começa quando o forno está quente", \
    "Parte quando il forno è caldo", \
    "Kreće kad je pećnica vruća", \
    "Стартує, коли духовка гаряча") \
  X(S_TMR_NONE,         "Sans minuteur",   "No timer", \
    "Ohne Timer", \
    "Ohne Wecker", \
    "Sin temporizador", \
    "Sem temporizador", \
    "Senza timer", \
    "Bez timera", \
    "Без таймера") \
  X(S_TMR_PRESET_NONE,  "Sans",            "None", \
    "Ohne", \
    "Kenner", \
    "Sin", \
    "Sem", \
    "Nessuno", \
    "Bez", \
    "Без") \
  X(S_TMR_PRESET_10,    "10 min",          "10 min", \
    "10 min", \
    "10 min", \
    "10 min", \
    "10 min", \
    "10 min", \
    "10 min", \
    "10 хв") \
  X(S_TMR_PRESET_20,    "20 min",          "20 min", \
    "20 min", \
    "20 min", \
    "20 min", \
    "20 min", \
    "20 min", \
    "20 min", \
    "20 хв") \
  X(S_TMR_PRESET_30,    "30 min",          "30 min", \
    "30 min", \
    "30 min", \
    "30 min", \
    "30 min", \
    "30 min", \
    "30 min", \
    "30 хв") \
  X(S_TMR_PRESET_45,    "45 min",          "45 min", \
    "45 min", \
    "45 min", \
    "45 min", \
    "45 min", \
    "45 min", \
    "45 min", \
    "45 хв") \
  X(S_TMR_PRESET_60,    "1 h",             "1 hr", \
    "1 Std", \
    "1 Std.", \
    "1 h", \
    "1 h", \
    "1 h", \
    "1 h", \
    "1 год") \
  X(S_TMR_PRESET_90,    "1 h 30",          "1 hr 30", \
    "1 Std 30", \
    "1 Std. 30", \
    "1 h 30", \
    "1 h 30", \
    "1 h 30", \
    "1 h 30", \
    "1 год 30") \
  X(S_TMR_PRESET_120,   "2 h",             "2 hr", \
    "2 Std", \
    "2 Std.", \
    "2 h", \
    "2 h", \
    "2 h", \
    "2 h", \
    "2 год") \
  X(S_UNIT_H,           "h",               "hr", \
    "h", \
    "h", \
    "h", \
    "h", \
    "h", \
    "h", \
    "г") \
  X(S_UNIT_MIN,         "min",             "min", \
    "min", \
    "min", \
    "min", \
    "min", \
    "min", \
    "min", \
    "хв") \
  X(S_TMR_REMAINING_PREFIX, "Reste ",      "Remaining ", \
    "Noch", \
    "Noch", \
    "Quedan ", \
    "Faltam ", \
    "Restano ", \
    "Još ", \
    "Залишилось ") \
  X(S_FMT_TMR_SUM_MIN,  "%s%d min",        "%s%d min", \
    "%s%d min", \
    "%s%d min", \
    "%s%d min", \
    "%s%d min", \
    "%s%d min", \
    "%s%d min", \
    "%s%d хв") \
  X(S_FMT_TMR_SUM_HM,   "%s%d h %02d",     "%s%d hr %02d", \
    "%s%d Std %02d", \
    "%s%d Std. %02d", \
    "%s%d h %02d", \
    "%s%d h %02d", \
    "%s%d h %02d", \
    "%s%d h %02d", \
    "%s%d год %02d") \
  X(S_FMT_TMR_REMAINING,  "Reste %s",             "%s left", \
    "Noch %s", \
    "No %s", \
    "Quedan %s", \
    "Faltam %s", \
    "Restano %s", \
    "Još %s", \
    "Залишилось %s") \
  X(S_FMT_TMR_COOKING_FOR, "En cuisson depuis %s", "Cooking for %s", \
    "Gart seit %s", \
    "Kocht sitt %s", \
    "Cocinando desde hace %s", \
    "A cozinhar há %s", \
    "In cottura da %s", \
    "Peče se već %s", \
    "Готується вже %s") \
  \
  /* ---- Oven thermostat alert page ---- */ \
  X(S_ALERT_TITLE,      "Thermostat du four", "Oven thermostat", \
    "Ofenthermostat", \
    "Thermostat vum Ofe", \
    "Termostato del horno", \
    "Termóstato", \
    "Termostato", \
    "Termostat pećnice", \
    "Термостат духовки") \
  X(S_ALERT_BTN_IGNORE, "IGNORER",            "IGNORE", \
    "IGNORIEREN", \
    "IGNORIERE", \
    "IGNORAR", \
    "IGNORAR", \
    "IGNORA", \
    "ZANEMARI", \
    "ІГНОРУВАТИ") \
  X(S_ALERT_BTN_STOP_OVEN, "ARRÊTER LE FOUR", "STOP THE OVEN", \
    "OFEN AUSSCHALTEN", \
    "OFE ÜSSSCHÀLTE", \
    "APAGAR EL HORNO", \
    "DESLIGAR O FORNO", \
    "SPEGNI IL FORNO", \
    "ISKLJUČI PEĆNICU", \
    "ВИМКНУТИ ДУХОВКУ") \
  X(S_ALERT_BLOCKED,    "CHAUFFE BLOQUÉE",    "HEATING BLOCKED", \
    "HEIZUNG BLOCKIERT", \
    "HEIZUNG BLOCKIERT!", \
    "CALOR BLOQUEADO", \
    "AQUECIMENTO BLOQUEADO", \
    "CALORE BLOCCATO", \
    "GRIJANJE BLOKIRANO", \
    "НАГРІВ ЗАБЛОКОВАНО") \
  X(S_ALERT_RESTORED,   "CHAUFFE RÉTABLIE",   "HEATING RESTORED", \
    "HEIZUNG WIEDER AKTIV", \
    "HEIZUNG WIDDER GUET", \
    "CALOR RESTABLECIDO", \
    "AQUECIMENTO RETOMADO", \
    "CALORE RIPRISTINATO", \
    "GRIJANJE VRAĆENO", \
    "НАГРІВ ВІДНОВЛЕНО") \
  X(S_ALERT_SUMMARY_BLOCKED, \
    "La chauffe est commandée mais la température ne monte pas comme prévu.", \
    "Heating is on but the temperature is not rising as expected.", \
    "Die Heizung ist an, aber die Temperatur steigt nicht wie erwartet.", \
    "D'Heizung isch àn, àwer d'Temperatür stiggt nit wie erwàrtet.", \
    "El calor está activo pero la temperatura no sube como se esperaba.", \
    "O aquecimento está ligado mas a temperatura não sobe como esperado.", \
    "Il riscaldamento è attivo ma la temperatura non sale come previsto.", \
    "Grijanje je uključeno, ali temperatura ne raste kako se očekuje.", \
    "Нагрів увімкнено, але температура не зростає, як очікувалося.") \
  X(S_ALERT_SUMMARY_RESTORED, \
    "La température suit de nouveau la chauffe.", \
    "The temperature follows the heating again.", \
    "Die Temperatur folgt wieder der Heizung.", \
    "D'Temperatür folgt widder dr Heizung.", \
    "La temperatura vuelve a seguir el calor.", \
    "A temperatura volta a acompanhar o aquecimento.", \
    "La temperatura segue di nuovo il riscaldamento.", \
    "Temperatura ponovno prati grijanje.", \
    "Температура знову відповідає нагріву.") \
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
    "%s\n\nLETSCHTI BILÀNZ (3 MIN)\nHeizrelais %d %% vun dr Zitt züe. Erwàrtet +%.1f °C, gmesse %+.1f °C. Temperatür %.1f °C fer e Sollwert vun %d °C.\n\nWAHRSCHINLICHI ÜRSACH\nDr àlt Thermostat vum Ofe isch noch mit de Heizwiderständ in Reih gschàltet. Wenn sini eigeni Iistellung nidriger isch àls die vum Bildschirm, macht er dr Stromkreis uf un d'Heizung hert uf, au mit züene Relais.\n\nWAS MACHE\nDr Thermostatknopf vum Ofe ufs Maximum drähje (mindeschtens iwwer %d °C). D'Regelung vum Bildschirm üewernimmt noh vun ellein, un d'Wàrnung verschwindt, sowie d'Temperatür widder folgt.\n\nÀndri mögligi Ürsache: Sicherheitsbegrenzer üsgelöst, Heizwiderstànd oder Kàbel kàputt, Dier offe gebliwwe.%s", \
    "%s\n\nÚLTIMO BALANCE (3 MIN)\nRelé de calor cerrado el %d %% del tiempo. Subida esperada +%.1f °C, subida medida %+.1f °C. Temperatura %.1f °C para una consigna de %d °C.\n\nCAUSA PROBABLE\nEl termostato original del horno sigue en serie con las resistencias. Cuando su propio ajuste es más bajo que la consigna de la pantalla, abre el circuito y corta el calor, incluso con los relés cerrados.\n\nQUÉ HACER\nGirar el mando del termostato del horno al máximo (al menos por encima de %d °C). La regulación de la pantalla se reanuda sola y la alerta desaparece cuando la temperatura vuelve a seguir.\n\nOtras causas posibles: limitador de seguridad disparado, resistencia o cable cortado, puerta abierta.%s", \
    "%s\n\nÚLTIMO BALANÇO (3 MIN)\nRelé de aquecimento fechado %d %% do tempo. Subida esperada +%.1f °C, subida medida %+.1f °C. Temperatura %.1f °C para um objetivo de %d °C.\n\nCAUSA PROVÁVEL\nO termóstato original do forno continua em série com as resistências. Quando a sua própria regulação é mais baixa do que o objetivo do ecrã, abre o circuito e corta o aquecimento, mesmo com os relés fechados.\n\nO QUE FAZER\nRodar o botão do termóstato do forno para o máximo (pelo menos acima de %d °C). A regulação do ecrã retoma sozinha e o alerta desaparece quando a temperatura voltar a acompanhar.\n\nOutras causas possíveis: limitador de segurança disparado, resistência ou fio cortado, porta aberta.%s", \
    "%s\n\nULTIMO BILANCIO (3 MIN)\nRelè di riscaldamento chiuso il %d %% del tempo. Salita attesa +%.1f °C, salita misurata %+.1f °C. Temperatura %.1f °C per un’impostazione di %d °C.\n\nCAUSA PROBABILE\nIl termostato originale del forno è ancora in serie con le resistenze. Quando la sua impostazione è più bassa di quella dello schermo, apre il circuito e interrompe il riscaldamento, anche con i relè chiusi.\n\nCOSA FARE\nRuotare la manopola del termostato del forno al massimo (almeno sopra %d °C). La regolazione dello schermo riprende da sola e l’allarme scompare quando la temperatura torna a seguire.\n\nAltre cause possibili: limitatore di sicurezza scattato, resistenza o filo interrotto, porta rimasta aperta.%s", \
    "%s\n\nZADNJA PROVJERA (3 MIN)\nRelej grijanja zatvoren %d %% vremena. Očekivani porast +%.1f °C, izmjereni porast %+.1f °C. Temperatura %.1f °C uz zadanih %d °C.\n\nVJEROJATAN UZROK\nIzvorni termostat pećnice i dalje je spojen u seriju s grijačima. Kad je njegova postavka niža od zadane na zaslonu, otvara strujni krug i prekida grijanje, čak i kad su releji zatvoreni.\n\nŠTO UČINITI\nOkrenite gumb termostata pećnice na maksimum (barem iznad %d °C). Regulacija zaslona tada se sama nastavlja, a upozorenje nestaje kad temperatura ponovno prati.\n\nOstali mogući uzroci: aktiviran sigurnosni limitator, prekinut grijač ili žica, otvorena vrata.%s", \
    "%s\n\nОСТАННЯ ПЕРЕВІРКА (3 ХВ)\nРеле нагріву замкнене %d %% часу. Очікуване зростання +%.1f °C, виміряне %+.1f °C. Температура %.1f °C при заданій %d °C.\n\nЙМОВІРНА ПРИЧИНА\nШтатний термостат духовки досі ввімкнений послідовно з нагрівачами. Коли його власне налаштування нижче за задане на екрані, він розмикає коло й вимикає нагрів, навіть коли реле замкнені.\n\nЩО РОБИТИ\nПоверніть ручку термостата духовки на максимум (принаймні вище %d °C). Регулювання екрана відновиться саме, а попередження зникне, щойно температура знову почне відповідати.\n\nІнші можливі причини: спрацював запобіжний обмежувач, обрив нагрівача чи дроту, відчинені дверцята.%s") \
  X(S_ALERT_SIM_NOTE, \
    "\n\nSimulation : le thermostat d'origine est émulé (réglage \"Thermostat " \
    "d'origine (simulation)\" dans Home Assistant).", \
    "\n\nSimulation: the original thermostat is emulated (\"Original " \
    "thermostat (simulation)\" setting in Home Assistant).", \
    "\n\nSimulation: Der ursprüngliche Thermostat wird emuliert (Einstellung \"Original thermostat (simulation)\" in Home Assistant).", \
    "\n\nSimulation: dr àlt Thermostat wird emuliert (Iistellung \"Original thermostat (simulation)\" in Home Assistant).", \
    "\n\nSimulación: el termostato original está emulado (ajuste \"Original thermostat (simulation)\" en Home Assistant).", \
    "\n\nSimulação: o termóstato original é emulado (definição \"Original thermostat (simulation)\" no Home Assistant).", \
    "\n\nSimulazione: il termostato originale è emulato (impostazione \"Original thermostat (simulation)\" in Home Assistant).", \
    "\n\nSimulacija: izvorni termostat je emuliran (postavka \"Original thermostat (simulation)\" u Home Assistantu).", \
    "\n\nСимуляція: штатний термостат емульовано (налаштування \"Original thermostat (simulation)\" у Home Assistant).") \
  \
  /* ---- PID autotune page ---- */ \
  X(S_AT_TITLE,         "Auto-réglage PID",   "PID autotune", \
    "PID-Selbstabstimmung", \
    "PID-Selbschtiistellung", \
    "Autoajuste PID", \
    "Autoajuste PID", \
    "Autotuning PID", \
    "PID podešavanje", \
    "PID-налаштування") \
  X(S_AT_POWER_LABEL,   "Puissance d'essai",  "Test power", \
    "Testleistung", \
    "Teschtleischtung", \
    "Potencia de prueba", \
    "Potência de teste", \
    "Potenza di prova", \
    "Snaga testa", \
    "Потужність тесту") \
  X(S_AT_BAND_LABEL,    "Bande de bruit",     "Noise band", \
    "Rauschband", \
    "Rüschband", \
    "Banda de ruido", \
    "Banda de ruído", \
    "Banda di rumore", \
    "Pojas šuma", \
    "Смуга шуму") \
  X(S_FMT_AT_POWER,     "Puissance d'essai : %d %%", "Test power: %d %%", \
    "Testleistung: %d %%", \
    "Teschtleischtung: %d %%", \
    "Potencia de prueba: %d %%", \
    "Potência de teste: %d %%", \
    "Potenza di prova: %d %%", \
    "Snaga testa: %d %%", \
    "Потужність тесту: %d %%") \
  X(S_FMT_AT_BAND,      "Bande de bruit : %.1f °C",  "Noise band: %.1f °C", \
    "Rauschband: %.1f °C", \
    "Rüschband: %.1f °C", \
    "Banda de ruido: %.1f °C", \
    "Banda de ruído: %.1f °C", \
    "Banda di rumore: %.1f °C", \
    "Pojas šuma: %.1f °C", \
    "Смуга шуму: %.1f °C") \
  X(S_AT_BTN_START,     "LANCER L'ESSAI",     "START TEST", \
    "TEST STARTEN", \
    "TESCHT STARTE", \
    "INICIAR PRUEBA", \
    "INICIAR TESTE", \
    "AVVIA PROVA", \
    "POKRENI TEST", \
    "ПОЧАТИ ТЕСТ") \
  X(S_AT_BTN_CANCEL,    "ANNULER L'ESSAI",    "CANCEL TEST", \
    "TEST ABBRECHEN", \
    "TESCHT ÀBBRECHE", \
    "CANCELAR PRUEBA", \
    "CANCELAR TESTE", \
    "ANNULLA PROVA", \
    "PREKINI TEST", \
    "СКАСУВАТИ ТЕСТ") \
  X(S_AT_BTN_FACTORY,   "GAINS D'USINE",      "FACTORY GAINS", \
    "WERKSEINSTELLUNG", \
    "FABRIKWERTE", \
    "DE FÁBRICA", \
    "DE FÁBRICA", \
    "DI FABBRICA", \
    "TVORNIČKI", \
    "ЗАВОДСЬКІ") \
  X(S_AT_STATE_RUNNING, "EN COURS",           "RUNNING", \
    "LÄUFT", \
    "LAUFT", \
    "EN CURSO", \
    "EM CURSO", \
    "IN CORSO", \
    "U TIJEKU", \
    "ТРИВАЄ") \
  X(S_AT_STATE_READY,   "PRÊT",               "READY", \
    "BEREIT", \
    "PARAT", \
    "LISTO", \
    "PRONTO", \
    "PRONTO", \
    "SPREMNO", \
    "ГОТОВО") \
  X(S_AT_STATE_OVEN_OFF, "FOUR ARRÊTÉ",       "OVEN OFF", \
    "OFEN AUS", \
    "OFE ÜSS", \
    "HORNO APAGADO", \
    "FORNO DESLIGADO", \
    "FORNO SPENTO", \
    "PEĆNICA ISKLJUČENA", \
    "ДУХОВКУ ВИМКНЕНО") \
  X(S_FMT_AT_PW_CONVECTION, "chaleur pulsée %d W", "convection %d W", \
    "Umluft %d W", \
    "Umluft %d W", \
    "convección %d W", \
    "convecção %d W", \
    "ventilato %d W", \
    "vrući zrak %d W", \
    "конвекція %d Вт") \
  X(S_FMT_AT_PW_GRILL,  " + grill %d W",      " + grill %d W", \
    " + Grill %d W", \
    " + Grill %d W", \
    " + grill %d W", \
    " + grelhador %d W", \
    " + grill %d W", \
    " + grill %d W", \
    " + гриль %d Вт") \
  X(S_FMT_AT_PW_BOTTOM, " + sole %d W",       " + bottom heat %d W", \
    " + Unterhitze %d W", \
    " + Unterhitz %d W", \
    " + calor inferior %d W", \
    " + calor inferior %d W", \
    " + calore inferiore %d W", \
    " + donji grijač %d W", \
    " + нижній нагрів %d Вт") \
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
    "Leischtung im Betrieb: %s.\nÀngewendeti Verstärkunge: Kp %.4f, Ki %.6f, Kd %.3f.\nGrundverstärkunge: Kp %.4f, Ki %.6f, Kd %.3f, bstimmt fer %d W (%s), mol %d / %d = %.2f fer d'Leischtung im Betrieb.", \
    "Potencia en servicio: %s.\nGanancias aplicadas: Kp %.4f, Ki %.6f, Kd %.3f.\nGanancias base: Kp %.4f, Ki %.6f, Kd %.3f, fijadas para %d W (%s), multiplicadas por %d / %d = %.2f para la potencia en servicio.", \
    "Potência em serviço: %s.\nGanhos aplicados: Kp %.4f, Ki %.6f, Kd %.3f.\nGanhos de base: Kp %.4f, Ki %.6f, Kd %.3f, definidos para %d W (%s), multiplicados por %d / %d = %.2f para a potência em serviço.", \
    "Potenza in uso: %s.\nGuadagni applicati: Kp %.4f, Ki %.6f, Kd %.3f.\nGuadagni di base: Kp %.4f, Ki %.6f, Kd %.3f, fissati per %d W (%s), moltiplicati per %d / %d = %.2f per la potenza in uso.", \
    "Snaga u radu: %s.\nPrimijenjena pojačanja: Kp %.4f, Ki %.6f, Kd %.3f.\nOsnovna pojačanja: Kp %.4f, Ki %.6f, Kd %.3f, određena za %d W (%s), pomnožena s %d / %d = %.2f za snagu u radu.", \
    "Потужність у роботі: %s.\nЗастосовані коефіцієнти: Kp %.4f, Ki %.6f, Kd %.3f.\nБазові коефіцієнти: Kp %.4f, Ki %.6f, Kd %.3f, визначені для %d Вт (%s), помножені на %d / %d = %.2f для потужності в роботі.") \
  X(S_AT_GAINS_SRC_AUTO,    "auto-réglage",                 "autotune", \
    "Selbstabstimmung", \
    "Selbschtiistellung", \
    "autoajuste", \
    "autoajuste", \
    "autotuning", \
    "automatsko podešavanje", \
    "автоналаштування") \
  X(S_AT_GAINS_SRC_FACTORY, "usine, validés en simulation", "factory, validated in simulation", \
    "Werk, in Simulation geprüft", \
    "Fabrik, in dr Simulation prüeft", \
    "fábrica, validados en simulación", \
    "fábrica, validados em simulação", \
    "di fabbrica, validati in simulazione", \
    "tvorničke, provjerene simulacijom", \
    "заводські, перевірені симуляцією") \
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
    "BERICHT VUN DR LETSCHTE SELBSCHTIISTELLUNG\nTescht fertig in %d min %02d s, Sollwert %d °C, Teschtleischtung %d %%, Rüschband %.1f °C.\nMessunge: Schwingungsperiod Pu = %.0f s, kritischi Verstärkung Ku = %.3f.\n\nÀNPASSUNG VUN DE GRUNDVERSTÄRKUNGE (àlt -> nej)\nKp: %.4f -> %.4f (%+.0f %%): Reaktion %s uf d'Àbwichung.\nKi: %.6f -> %.6f (%+.0f %%): bliiwendi Àbwichunge %s üsgegliche.\nKd: %.3f -> %.3f (%+.0f %%): Bremse %s, wenn dr Sollwert nooch isch.\nReferenzleischtung: %d W -> %d W (Prozent bi glicher Leischtung grechnet).\n\nD'neije Verstärkunge sin àktiv un gspeichert. FABRIKWERTE holt d'ursprüngliche Wert zruck.\n\n%s\n%s", \
    "INFORME DEL ÚLTIMO AUTOAJUSTE\nPrueba terminada en %d min %02d s, consigna %d °C, potencia de prueba %d %%, banda de ruido %.1f °C.\nMedidas: periodo de oscilación Pu = %.0f s, ganancia crítica Ku = %.3f.\n\nAJUSTE DE LAS GANANCIAS BASE (antes -> ahora)\nKp: %.4f -> %.4f (%+.0f %%): reacción %s al error.\nKi: %.6f -> %.6f (%+.0f %%): errores duraderos corregidos %s.\nKd: %.3f -> %.3f (%+.0f %%): frenado %s al acercarse a la consigna.\nPotencia de referencia: %d W -> %d W (porcentajes calculados a igual potencia).\n\nLas nuevas ganancias están en servicio y guardadas. DE FÁBRICA vuelve a los ajustes originales.\n\n%s\n%s", \
    "RELATÓRIO DO ÚLTIMO AUTOAJUSTE\nTeste concluído em %d min %02d s, objetivo %d °C, potência de teste %d %%, banda de ruído %.1f °C.\nMedições: período de oscilação Pu = %.0f s, ganho crítico Ku = %.3f.\n\nAJUSTE DOS GANHOS DE BASE (antes -> agora)\nKp: %.4f -> %.4f (%+.0f %%): reação %s ao erro.\nKi: %.6f -> %.6f (%+.0f %%): erros persistentes corrigidos %s.\nKd: %.3f -> %.3f (%+.0f %%): travagem %s ao aproximar-se do objetivo.\nPotência de referência: %d W -> %d W (percentagens calculadas a potência igual).\n\nOs novos ganhos estão em serviço e guardados. DE FÁBRICA repõe as definições originais.\n\n%s\n%s", \
    "RAPPORTO DELL’ULTIMO AUTOTUNING\nProva terminata in %d min %02d s, impostazione %d °C, potenza di prova %d %%, banda di rumore %.1f °C.\nMisure: periodo di oscillazione Pu = %.0f s, guadagno critico Ku = %.3f.\n\nREGOLAZIONE DEI GUADAGNI DI BASE (vecchi -> nuovi)\nKp: %.4f -> %.4f (%+.0f %%): reazione %s all’errore.\nKi: %.6f -> %.6f (%+.0f %%): errori persistenti corretti %s.\nKd: %.3f -> %.3f (%+.0f %%): frenata %s avvicinandosi all’impostazione.\nPotenza di riferimento: %d W -> %d W (percentuali calcolate a pari potenza).\n\nI nuovi guadagni sono in uso e salvati. DI FABBRICA torna alle impostazioni originali.\n\n%s\n%s", \
    "IZVJEŠĆE ZADNJEG PODEŠAVANJA\nTest završen za %d min %02d s, zadano %d °C, snaga testa %d %%, pojas šuma %.1f °C.\nMjerenja: period oscilacija Pu = %.0f s, kritično pojačanje Ku = %.3f.\n\nPRILAGODBA OSNOVNIH POJAČANJA (staro -> novo)\nKp: %.4f -> %.4f (%+.0f %%): reakcija na odstupanje %s.\nKi: %.6f -> %.6f (%+.0f %%): trajna odstupanja ispravljaju se %s.\nKd: %.3f -> %.3f (%+.0f %%): kočenje %s pri približavanju zadanom.\nReferentna snaga: %d W -> %d W (postoci izračunati pri jednakoj snazi).\n\nNova pojačanja su u radu i spremljena. TVORNIČKI vraća izvorne postavke.\n\n%s\n%s", \
    "ЗВІТ ОСТАННЬОГО АВТОНАЛАШТУВАННЯ\nТест завершено за %d хв %02d с, задано %d °C, потужність тесту %d %%, смуга шуму %.1f °C.\nВиміри: період коливань Pu = %.0f с, критичний коефіцієнт Ku = %.3f.\n\nЗМІНА БАЗОВИХ КОЕФІЦІЄНТІВ (було -> стало)\nKp: %.4f -> %.4f (%+.0f %%): реакція на похибку %s.\nKi: %.6f -> %.6f (%+.0f %%): тривалі похибки виправляються %s.\nKd: %.3f -> %.3f (%+.0f %%): гальмування %s біля заданої.\nОпорна потужність: %d Вт -> %d Вт (відсотки при однаковій потужності).\n\nНові коефіцієнти діють і збережені. ЗАВОДСЬКІ повертає початкові налаштування.\n\n%s\n%s") \
  X(S_AT_KP_UP,   "plus vive",   "livelier", \
    "lebhafter", \
    "lebhàfter", \
    "más viva", \
    "mais viva", \
    "più vivace", \
    "živahnije", \
    "жвавіше") \
  X(S_AT_KP_DOWN, "plus douce",  "gentler", \
    "sanfter", \
    "sànfter", \
    "más suave", \
    "mais suave", \
    "più dolce", \
    "blaže", \
    "м’якше") \
  X(S_AT_KI_UP,   "plus vite",   "faster", \
    "schneller", \
    "schneller", \
    "más rápido", \
    "mais rápido", \
    "più veloce", \
    "brže", \
    "швидше") \
  X(S_AT_KI_DOWN, "plus lentement (moins de dépassement)", "more slowly (less overshoot)", \
    "langsamer (weniger Überschwingen)", \
    "làngsàmer (weniger Iwwerschwinge)", \
    "más despacio (menos sobreimpulso)", \
    "mais devagar (menos ultrapassagem)", \
    "più lento (meno sovraelongazione)", \
    "sporije (manje prebačaja)", \
    "повільніше (менше перерегулювання)") \
  X(S_AT_KD_UP,   "plus fort",   "stronger", \
    "stärker", \
    "stärker", \
    "más fuerte", \
    "mais forte", \
    "più forte", \
    "jače", \
    "сильніше") \
  X(S_AT_KD_DOWN, "plus léger",  "lighter", \
    "leichter", \
    "liichter", \
    "más ligero", \
    "mais leve", \
    "più leggero", \
    "lakše", \
    "легше") \
  X(S_AT_NEXT_READY, "Prêt : un nouvel essai peut être lancé.", "Ready: a new test can be started.", \
    "Bereit: ein neuer Test kann gestartet werden.", \
    "Pàrat: e neijer Tescht kànn gstàrtet were.", \
    "Listo: se puede iniciar una nueva prueba.", \
    "Pronto: pode ser iniciado um novo teste.", \
    "Pronto: si può avviare una nuova prova.", \
    "Spremno: može se pokrenuti novi test.", \
    "Готово: можна почати новий тест.") \
  X(S_AT_NEXT_START, \
    "Un nouvel essai peut être lancé (il démarre le four si besoin).", \
    "A new test can be started (it starts the oven if needed).", \
    "Ein neuer Test kann gestartet werden (er startet den Ofen bei Bedarf).", \
    "E neijer Tescht kànn gstàrtet were (er stàrtet dr Ofe, wenn's nötig isch).", \
    "Se puede iniciar una nueva prueba (enciende el horno si hace falta).", \
    "Pode ser iniciado um novo teste (liga o forno se necessário).", \
    "Si può avviare una nuova prova (accende il forno se serve).", \
    "Može se pokrenuti novi test (uključuje pećnicu ako treba).", \
    "Можна почати новий тест (за потреби вмикає духовку).") \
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
    "TESCHT LAUFT SITT %u MIN %02u S\nTemperatür %.1f °C, Sollwert %d °C (Àbwichung %+.1f °C).\nPhàs: %s.\nLeischtung im Betrieb: %s.\n\nDr PID isch uf d'Sitt gstellt: d'Heizung isch àn oder üss. Unter em Sollwert minus %.1f °C kriegt dr Ofe %d %% vun %d W, àlso %d W im Mittel (modulierts Relais); iwwer em Sollwert plus %.1f °C, 0 %%. D'Verstärkunge wäre fer %d W bstimmt. D'Temperatür schwingt drum um dr Sollwert.\n\nWenn e pààr Schwingunge hinterenànder d'glichi Period Pu un d'glichi Amplitüd a hàn, rechnet ESPHome d'kritischi Verstärkung Ku = 4 x %d %% / (pi x a). D'Verstärkunge folge noh dr Regel \"ohne Iwwerschwinge\": Kp = 0,2 Ku, Ki = 0,4 Ku / Pu, Kd = 0,066 Ku x Pu, uf d'Leischtung im Betrieb umgrechnet, gspeichert, un dr PID üewernimmt widder.\n\nWährend em Tescht d'Dier nit uffmache un dr Sollwert nit ändere. Àbbreche oder dr Ofe üssschàlte losst d'Verstärkunge wie sie sin.", \
    "PRUEBA EN CURSO DESDE HACE %u MIN %02u S\nTemperatura %.1f °C, consigna %d °C (error %+.1f °C).\nFase: %s.\nPotencia en servicio: %s.\n\nEl PID queda en pausa: el calor se conmuta en todo o nada. Por debajo de la consigna menos %.1f °C, el horno recibe el %d %% de %d W, es decir %d W de media (relé modulado); por encima de la consigna más %.1f °C, 0 %%. Las ganancias obtenidas se fijarán para %d W. La temperatura oscila así alrededor de la consigna.\n\nCuando varias oscilaciones seguidas tienen el mismo periodo Pu y la misma amplitud a, ESPHome calcula la ganancia crítica Ku = 4 x %d %% / (pi x a). Las ganancias siguen entonces la regla \"sin sobreimpulso\": Kp = 0,2 Ku, Ki = 0,4 Ku / Pu, Kd = 0,066 Ku x Pu, ajustadas a la potencia en servicio, guardadas, y el PID retoma el control.\n\nNo abrir la puerta ni cambiar la consigna durante la prueba. Cancelar o apagar el horno deja las ganancias sin cambios.", \
    "TESTE EM CURSO HÁ %u MIN %02u S\nTemperatura %.1f °C, objetivo %d °C (erro %+.1f °C).\nFase: %s.\nPotência em serviço: %s.\n\nO PID fica em pausa: o aquecimento é ligado ou desligado. Abaixo do objetivo menos %.1f °C, o forno recebe %d %% de %d W, ou seja %d W em média (relé modulado); acima do objetivo mais %.1f °C, 0 %%. Os ganhos obtidos serão definidos para %d W. A temperatura oscila assim em torno do objetivo.\n\nQuando várias oscilações seguidas têm o mesmo período Pu e a mesma amplitude a, o ESPHome calcula o ganho crítico Ku = 4 x %d %% / (pi x a). Os ganhos seguem então a regra \"sem ultrapassagem\": Kp = 0,2 Ku, Ki = 0,4 Ku / Pu, Kd = 0,066 Ku x Pu, ajustados à potência em serviço, guardados, e o PID retoma o controlo.\n\nNão abrir a porta nem alterar o objetivo durante o teste. Cancelar ou desligar o forno mantém os ganhos inalterados.", \
    "PROVA IN CORSO DA %u MIN %02u S\nTemperatura %.1f °C, impostazione %d °C (errore %+.1f °C).\nFase: %s.\nPotenza in uso: %s.\n\nIl PID è messo da parte: il riscaldamento è acceso o spento. Sotto l’impostazione meno %.1f °C, il forno riceve il %d %% di %d W, cioè %d W in media (relè modulato); sopra l’impostazione più %.1f °C, 0 %%. I guadagni ottenuti saranno fissati per %d W. La temperatura oscilla quindi attorno all’impostazione.\n\nQuando più oscillazioni successive hanno lo stesso periodo Pu e la stessa ampiezza a, ESPHome calcola il guadagno critico Ku = 4 x %d %% / (pi x a). I guadagni seguono allora la regola \"senza sovraelongazione\": Kp = 0,2 Ku, Ki = 0,4 Ku / Pu, Kd = 0,066 Ku x Pu, riportati alla potenza in uso, salvati, e il PID riprende il controllo.\n\nNon aprire la porta né cambiare l’impostazione durante la prova. Annullare o spegnere il forno lascia i guadagni invariati.", \
    "TEST TRAJE %u MIN %02u S\nTemperatura %.1f °C, zadano %d °C (odstupanje %+.1f °C).\nFaza: %s.\nSnaga u radu: %s.\n\nPID je isključen: grijanje se samo uključuje ili isključuje. Ispod zadanog minus %.1f °C pećnica dobiva %d %% od %d W, tj. prosječno %d W (modulirani relej); iznad zadanog plus %.1f °C, 0 %%. Dobivena pojačanja vrijedit će za %d W. Temperatura zato oscilira oko zadane.\n\nKad nekoliko uzastopnih oscilacija ima isti period Pu i istu amplitudu a, ESPHome izračuna kritično pojačanje Ku = 4 x %d %% / (pi x a). Pojačanja tada slijede pravilo \"bez prebačaja\": Kp = 0,2 Ku, Ki = 0,4 Ku / Pu, Kd = 0,066 Ku x Pu, preračunata na snagu u radu, spremljena, i PID ponovno preuzima.\n\nTijekom testa ne otvarajte vrata i ne mijenjajte zadano. Prekid ili isključivanje pećnice ne mijenja pojačanja.", \
    "ТЕСТ ТРИВАЄ %u ХВ %02u С\nТемпература %.1f °C, задано %d °C (похибка %+.1f °C).\nФаза: %s.\nПотужність у роботі: %s.\n\nPID відключено: нагрів лише вмикається або вимикається. Нижче заданої мінус %.1f °C духовка отримує %d %% від %d Вт, тобто в середньому %d Вт (модульоване реле); вище заданої плюс %.1f °C — 0 %%. Отримані коефіцієнти будуть для %d Вт. Тому температура коливається навколо заданої.\n\nКоли кілька коливань поспіль мають однаковий період Pu і амплітуду a, ESPHome обчислює критичний коефіцієнт Ku = 4 x %d %% / (pi x a). Далі коефіцієнти визначаються за правилом \"без перерегулювання\": Kp = 0,2 Ku, Ki = 0,4 Ku / Pu, Kd = 0,066 Ku x Pu, перераховуються на потужність у роботі, зберігаються, і PID знову керує.\n\nПід час тесту не відчиняйте дверцята й не змінюйте задану. Скасування чи вимкнення духовки не змінює коефіцієнти.") \
  X(S_AT_PHASE_ARMED, \
    "montée à pleine puissance (PID), l'essai démarre à la consigne - 5 °C", \
    "heating up at full power (PID), the test starts at target - 5 °C", \
    "Aufheizen mit voller Leistung (PID), der Test beginnt bei Sollwert - 5 °C", \
    "Ufheize mit voller Leischtung (PID), dr Tescht fàngt bim Sollwert - 5 °C à", \
    "subida a plena potencia (PID), la prueba empieza a consigna - 5 °C", \
    "subida à potência máxima (PID), o teste começa no objetivo - 5 °C", \
    "salita a piena potenza (PID), la prova parte a temperatura - 5 °C", \
    "zagrijavanje punom snagom (PID), test kreće na zadano - 5 °C", \
    "розігрів на повній потужності (PID), тест почнеться при заданій - 5 °C") \
  X(S_AT_PHASE_HEAT,  "chauffe (puissance d'essai)", "heating (test power)", \
    "Heizen (Testleistung)", \
    "Heize (Teschtleischtung)", \
    "calentamiento (potencia de prueba)", \
    "aquecimento (potência de teste)", \
    "riscaldamento (potenza di prova)", \
    "grijanje (snaga testa)", \
    "нагрів (потужність тесту)") \
  X(S_AT_PHASE_COOL,  "refroidissement (0 %)",       "cooling (0 %)", \
    "Abkühlen (0 %)", \
    "Abkiehle (0 %)", \
    "enfriamiento (0 %)", \
    "arrefecimento (0 %)", \
    "raffreddamento (0 %)", \
    "hlađenje (0 %)", \
    "охолодження (0 %)") \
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
    "%s\n%s\n\nRELAISMETHOD (Astrom-Hagglund)\nBim Stàrt wird dr PID uf d'Sitt gstellt un d'Heizung isch àn oder üss: Teschtleischtung unter em Sollwert, 0 %% driwwer, mit eme Rüschband, fer d'kleine Schwànkunge vun dr Sond nit z'bàchte. D'Temperatür schwingt noh reglmässig um dr Sollwert.\n\nNoh e pààr ruehige Zyklüs gänn d'Period Pu un d'Amplitüd a vun de Schwingunge d'kritischi Verstärkung Ku = 4 x Leischtung / (pi x a). Drüs wäre d'Verstärkunge àbgleitet (Regel \"ohne Iwwerschwinge\": Kp = 0,2 Ku, Ki = 0,4 Ku / Pu, Kd = 0,066 Ku x Pu), àn d'Leischtung im Betrieb àngepàsst un gspeichert.\n\nTeschtleischtung: meh heißt greßeri Schwingunge un e kürzerer Tescht. Rüschband: greßer mache, wenn d'Sond rüscht.\nNormàli Dür: 30 bis 60 min. Dier züe, Ofe leer oder mit dr gwohnte Làdung.", \
    "%s\n%s\n\nMÉTODO DEL RELÉ (Astrom-Hagglund)\nAl iniciar, el PID queda en pausa y el calor pasa a todo o nada: potencia de prueba por debajo de la consigna, 0 %% por encima, con una banda de ruido para ignorar las pequeñas fluctuaciones de la sonda. La temperatura oscila entonces con regularidad alrededor de la consigna.\n\nTras varios ciclos estables, el periodo Pu y la amplitud a de las oscilaciones dan la ganancia crítica Ku = 4 x potencia / (pi x a). Las ganancias se deducen de ella (regla \"sin sobreimpulso\": Kp = 0,2 Ku, Ki = 0,4 Ku / Pu, Kd = 0,066 Ku x Pu), adaptadas a la potencia en servicio y guardadas.\n\nPotencia de prueba: más alta, oscilaciones más amplias y prueba más corta. Banda de ruido: aumentarla si la sonda tiene ruido.\nDuración típica: 30 a 60 min. Puerta cerrada, horno vacío o con la carga habitual.", \
    "%s\n%s\n\nMÉTODO DO RELÉ (Astrom-Hagglund)\nAo iniciar, o PID fica em pausa e o aquecimento passa a ligado/desligado: potência de teste abaixo do objetivo, 0 %% acima, com uma banda de ruído para ignorar as pequenas flutuações da sonda. A temperatura oscila então regularmente em torno do objetivo.\n\nApós vários ciclos estáveis, o período Pu e a amplitude a das oscilações dão o ganho crítico Ku = 4 x potência / (pi x a). Os ganhos são deduzidos dele (regra \"sem ultrapassagem\": Kp = 0,2 Ku, Ki = 0,4 Ku / Pu, Kd = 0,066 Ku x Pu), adaptados à potência em serviço e guardados.\n\nPotência de teste: mais alta, oscilações maiores e teste mais curto. Banda de ruído: aumentar se a sonda tiver ruído.\nDuração típica: 30 a 60 min. Porta fechada, forno vazio ou com a carga habitual.", \
    "%s\n%s\n\nMETODO DEL RELÈ (Astrom-Hagglund)\nAll’avvio, il PID è messo da parte e il riscaldamento diventa acceso/spento: potenza di prova sotto l’impostazione, 0 %% sopra, con una banda di rumore per ignorare le piccole fluttuazioni della sonda. La temperatura oscilla allora regolarmente attorno all’impostazione.\n\nDopo diversi cicli stabili, il periodo Pu e l’ampiezza a delle oscillazioni danno il guadagno critico Ku = 4 x potenza / (pi x a). I guadagni ne sono dedotti (regola \"senza sovraelongazione\": Kp = 0,2 Ku, Ki = 0,4 Ku / Pu, Kd = 0,066 Ku x Pu), adattati alla potenza in uso e salvati.\n\nPotenza di prova: più alta, oscillazioni più ampie e prova più breve. Banda di rumore: aumentarla se la sonda è rumorosa.\nDurata tipica: da 30 a 60 min. Porta chiusa, forno vuoto o con il carico abituale.", \
    "%s\n%s\n\nRELEJNA METODA (Astrom-Hagglund)\nNa početku se PID isključuje, a grijanje radi samo uključeno/isključeno: snaga testa ispod zadanog, 0 %% iznad, s pojasom šuma kako bi se zanemarile male oscilacije sonde. Temperatura tada pravilno oscilira oko zadane.\n\nNakon nekoliko stabilnih ciklusa, period Pu i amplituda a oscilacija daju kritično pojačanje Ku = 4 x snaga / (pi x a). Iz njega se izvode pojačanja (pravilo \"bez prebačaja\": Kp = 0,2 Ku, Ki = 0,4 Ku / Pu, Kd = 0,066 Ku x Pu), prilagođena snazi u radu i spremljena.\n\nSnaga testa: veća daje šire oscilacije i kraći test. Pojas šuma: povećajte ga ako je sonda šumovita.\nUobičajeno trajanje: 30 do 60 min. Vrata zatvorena, pećnica prazna ili s uobičajenim teretom.", \
    "%s\n%s\n\nРЕЛЕЙНИЙ МЕТОД (Astrom-Hagglund)\nНа старті PID відключається, а нагрів лише вмикається й вимикається: потужність тесту нижче заданої, 0 %% вище, зі смугою шуму, щоб ігнорувати дрібні коливання датчика. Температура тоді рівномірно коливається навколо заданої.\n\nПісля кількох стабільних циклів період Pu і амплітуда a коливань дають критичний коефіцієнт Ku = 4 x потужність / (pi x a). З нього виводяться коефіцієнти (правило \"без перерегулювання\": Kp = 0,2 Ku, Ki = 0,4 Ku / Pu, Kd = 0,066 Ku x Pu), пристосовані до потужності в роботі та збережені.\n\nПотужність тесту: вища — ширші коливання й коротший тест. Смуга шуму: збільште, якщо датчик шумить.\nТипова тривалість: 30–60 хв. Дверцята зачинені, духовка порожня або зі звичним завантаженням.") \
  X(S_AT_IDLE_READY, \
    "Prêt : le four est à la consigne, l'essai peut être lancé.", \
    "Ready: the oven is at the target, the test can be started.", \
    "Bereit: Der Ofen hat den Sollwert erreicht, der Test kann gestartet werden.", \
    "Pàrat: dr Ofe isch àm Sollwert, dr Tescht kànn gstàrtet were.", \
    "Listo: el horno está a la consigna, se puede iniciar la prueba.", \
    "Pronto: o forno está no objetivo, o teste pode ser iniciado.", \
    "Pronto: il forno è in temperatura, si può avviare la prova.", \
    "Spremno: pećnica je na zadanoj temperaturi, test se može pokrenuti.", \
    "Готово: духовка має задану температуру, тест можна почати.") \
  X(S_AT_IDLE_PREHEAT, \
    "Préchauffage en cours : l'essai peut être lancé maintenant, il " \
    "commence par la montée en température.", \
    "Preheating: the test can be started now, it " \
    "begins with the heat-up.", \
    "Vorheizen läuft: Der Test kann jetzt gestartet werden, er beginnt mit dem Aufheizen.", \
    "Vorheize lauft: dr Tescht kànn jetz gstàrtet were, er fàngt mit em Ufheize à.", \
    "Precalentamiento en curso: la prueba puede iniciarse ya, empieza por la subida de temperatura.", \
    "Pré-aquecimento em curso: o teste pode ser iniciado já, começa pela subida de temperatura.", \
    "Preriscaldamento in corso: la prova può essere avviata ora, inizia con la salita di temperatura.", \
    "Predgrijavanje u tijeku: test se može pokrenuti odmah, počinje zagrijavanjem.", \
    "Триває розігрів: тест можна почати зараз, він почнеться з нагрівання.") \
  X(S_AT_IDLE_OFF, \
    "Four arrêté : LANCER L'ESSAI démarre le four à la consigne " \
    "actuelle, et l'essai commence par le préchauffage.", \
    "Oven off: START TEST starts the oven at the current " \
    "target, and the test begins with preheating.", \
    "Ofen aus: TEST STARTEN schaltet den Ofen mit dem aktuellen Sollwert ein, und der Test beginnt mit dem Vorheizen.", \
    "Ofe üss: TESCHT STARTE schàltet dr Ofe mit em jetzige Sollwert in, un dr Tescht fàngt mit em Vorheize à.", \
    "Horno apagado: INICIAR PRUEBA enciende el horno a la consigna actual, y la prueba empieza por el precalentamiento.", \
    "Forno desligado: INICIAR TESTE liga o forno no objetivo atual, e o teste começa pelo pré-aquecimento.", \
    "Forno spento: AVVIA PROVA accende il forno all’impostazione attuale, e la prova inizia con il preriscaldamento.", \
    "Pećnica isključena: POKRENI TEST uključuje pećnicu na trenutno zadano, a test počinje predgrijavanjem.", \
    "Духовку вимкнено: ПОЧАТИ ТЕСТ вмикає духовку із заданою температурою, і тест починається з розігріву.") \
  \
  /* ---- Settings: menu, page titles and common notes ---- */ \
  X(S_SET_TITLE,        "Réglages", "Settings", \
    "Einstellungen", \
    "Istellunge", \
    "Ajustes", \
    "Definições", \
    "Impostazioni", \
    "Postavke", \
    "Налаштування") \
  X(S_SET_TAB_OVEN,     "Four",     "Oven", \
    "Ofen", \
    "Ofe", \
    "Horno", \
    "Forno", \
    "Forno", \
    "Pećnica", \
    "Духовка") \
  X(S_SET_TAB_INFO,     "Infos",    "Info", \
    "Info", \
    "Infos", \
    "Info", \
    "Info", \
    "Info", \
    "Info", \
    "Інфо") \
  X(S_SET_TAB_SCREEN,   "Écran",    "Display", \
    "Anzeige", \
    "Bildschirm", \
    "Pantalla", \
    "Ecrã", \
    "Schermo", \
    "Zaslon", \
    "Екран") \
  X(S_SET_TAB_THEME,    "Thème",    "Theme", \
    "Design", \
    "Àusseh", \
    "Tema", \
    "Tema", \
    "Tema", \
    "Tema", \
    "Тема") \
  X(S_SET_TAB_SOUND,    "Son",      "Sound", \
    "Ton", \
    "Tön", \
    "Sonido", \
    "Som", \
    "Suono", \
    "Zvuk", \
    "Звук") \
  X(S_MENU_WIFI,        "Wi-Fi",    "Wi-Fi", \
    "Wi-Fi", \
    "Wi-Fi", \
    "Wi-Fi", \
    "Wi-Fi", \
    "Wi-Fi", \
    "Wi-Fi", \
    "Wi-Fi") \
  X(S_MENU_BT,          "Sonde BT", "BT probe", \
    "BT-Sonde", \
    "BT-Sond", \
    "Sonda BT", \
    "Sonda BT", \
    "Sonda BT", \
    "BT sonda", \
    "BT-зонд") \
  X(S_SET_SAVED_NOTE,   "Réglages enregistrés automatiquement", "Settings saved automatically", \
    "Einstellungen werden automatisch gespeichert", \
    "Istellunge wäre automàtisch gspeichert", \
    "Ajustes guardados automáticamente", \
    "Definições guardadas automaticamente", \
    "Impostazioni salvate automaticamente", \
    "Postavke se spremaju automatski", \
    "Налаштування зберігаються автоматично") \
  \
  /* ---- Settings > Display ---- */ \
  X(S_SET_BRIGHTNESS,   "Luminosité",          "Brightness", \
    "Helligkeit", \
    "Hellichkeit", \
    "Brillo", \
    "Brilho", \
    "Luminosità", \
    "Svjetlina", \
    "Яскравість") \
  X(S_SET_TOUCH,        "Sensibilité tactile", "Touch sensitivity", \
    "Touch-Empfindlichkeit", \
    "Empfindlichkeit vum Bildschirm", \
    "Sensibilidad táctil", \
    "Sensibilidade tátil", \
    "Sensibilità tattile", \
    "Osjetljivost dodira", \
    "Чутливість дотику") \
  X(S_SET_LANGUAGE,     "Langue",              "Language", \
    "Sprache", \
    "Sproch", \
    "Idioma", \
    "Idioma", \
    "Lingua", \
    "Jezik", \
    "Мова") \
  X(S_SET_BRIGHTNESS_NOTE, "Luminosité remise au maximum à chaque démarrage", "Brightness reset to maximum at every start", \
    "Helligkeit bei jedem Start auf Maximum zurückgesetzt", \
    "Hellichkeit bi jedem Stàrt widder uf Maximum", \
    "Brillo al máximo en cada arranque", \
    "Brilho no máximo em cada arranque", \
    "Luminosità al massimo a ogni avvio", \
    "Svjetlina na maksimumu pri svakom pokretanju", \
    "Яскравість максимальна при кожному запуску") \
  \
  /* ---- Settings > Sound ---- */ \
  X(S_SND_PREHEAT,      "Préchauffage",   "Preheat done", \
    "Vorheizen fertig", \
    "Vorheize fertig", \
    "Precalentado", \
    "Pré-aquecido", \
    "Preriscaldato", \
    "Predgrijano", \
    "Розігріто") \
  X(S_SND_DONE,         "Fin de cuisson", "Cooking done", \
    "Garen fertig", \
    "Koche fertig", \
    "Fin de cocción", \
    "Fim da cozedura", \
    "Fine cottura", \
    "Kraj pečenja", \
    "Кінець готування") \
  X(S_SND_KEYS,         "Touches",        "Keys", \
    "Tasten", \
    "Taschte", \
    "Teclas", \
    "Teclas", \
    "Tasti", \
    "Tipke", \
    "Клавіші") \
  X(S_SND_SPLASH,       "Démarrage",      "Startup", \
    "Start", \
    "Ànfàng", \
    "Arranque", \
    "Arranque", \
    "Avvio", \
    "Pokretanje", \
    "Запуск") \
  X(S_SND_SAVED_NOTE,   "Volumes enregistrés automatiquement", "Volumes saved automatically", \
    "Lautstärken werden automatisch gespeichert", \
    "Lütstärke wäre automàtisch gspeichert", \
    "Volúmenes guardados automáticamente", \
    "Volumes guardados automaticamente", \
    "Volumi salvati automaticamente", \
    "Glasnoća se sprema automatski", \
    "Гучність зберігається автоматично") \
  \
  /* ---- Settings > Theme (color names are the same in both languages) ---- */ \
  X(S_THEME_ACCENT,     "Couleur d'accent", "Accent color", \
    "Akzentfarbe", \
    "Akzentfàrb", \
    "Color de acento", \
    "Cor de destaque", \
    "Colore d’accento", \
    "Boja naglaska", \
    "Колір акценту") \
  X(S_THEME_ACCENT_HINT, "Jauge, consigne, boutons et curseurs", "Gauge, target, buttons and sliders", \
    "Skala, Sollwert, Tasten und Regler", \
    "Skàla, Sollwert, Knepf un Schieber", \
    "Indicador, consigna, botones y cursores", \
    "Indicador, objetivo, botões e cursores", \
    "Indicatore, temperatura, pulsanti e cursori", \
    "Mjerač, zadano, tipke i klizači", \
    "Шкала, задане значення, кнопки й повзунки") \
  X(S_THEME_SNOW,       "Neige de Noël",    "Christmas snow", \
    "Weihnachtsschnee", \
    "Wihnàchtsschnee", \
    "Nieve de Navidad", \
    "Neve de Natal", \
    "Neve di Natale", \
    "Božićni snijeg", \
    "Різдвяний сніг") \
  X(S_THEME_COPPER,     "Copper",   "Copper", \
    "Kupfer", \
    "Kupfer", \
    "Copper", \
    "Copper", \
    "Copper", \
    "Copper", \
    "Copper") \
  X(S_THEME_RUBY,       "Ruby",     "Ruby", \
    "Rubin", \
    "Rubin", \
    "Ruby", \
    "Ruby", \
    "Ruby", \
    "Ruby", \
    "Ruby") \
  X(S_THEME_GLACIER,    "Glacier",  "Glacier", \
    "Gletscher", \
    "Gletscher", \
    "Glacier", \
    "Glacier", \
    "Glacier", \
    "Glacier", \
    "Glacier") \
  X(S_THEME_EMERALD,    "Emerald",  "Emerald", \
    "Smaragd", \
    "Smaragd", \
    "Emerald", \
    "Emerald", \
    "Emerald", \
    "Emerald", \
    "Emerald") \
  X(S_THEME_AMETHYST,   "Amethyst", "Amethyst", \
    "Amethyst", \
    "Amethyst", \
    "Amethyst", \
    "Amethyst", \
    "Amethyst", \
    "Amethyst", \
    "Amethyst") \
  X(S_THEME_GOLD,       "Gold",     "Gold", \
    "Gold", \
    "Gold", \
    "Gold", \
    "Gold", \
    "Gold", \
    "Gold", \
    "Gold") \
  X(S_THEME_CUSTOM,     "Couleur libre", "Custom color", \
    "Freie Farbe", \
    "Freiji Fàrb", \
    "Color libre", \
    "Cor livre", \
    "Colore libero", \
    "Vlastita boja", \
    "Свій колір") \
  \
  /* ---- Settings > Oven ---- */ \
  X(S_OVEN_CONVECTION,  "Chaleur pulsée", "Convection", \
    "Umluft", \
    "Umluft", \
    "Convección", \
    "Convecção", \
    "Ventilato", \
    "Vrući zrak", \
    "Конвекція") \
  X(S_OVEN_GRILL,       "Grill",          "Grill", \
    "Grill", \
    "Grill", \
    "Grill", \
    "Grelhador", \
    "Grill", \
    "Grill", \
    "Гриль") \
  X(S_OVEN_BOTTOM,      "Sole",           "Bottom heat", \
    "Unterhitze", \
    "Unterhitz", \
    "Calor inferior", \
    "Calor inferior", \
    "Calore inferiore", \
    "Donji grijač", \
    "Нижній нагрів") \
  X(S_OVEN_RELAY_MIN,   "Durée minimale des relais", "Minimum relay time", \
    "Minimale Relaiszeit", \
    "Kürzeschti Relaiszitt", \
    "Tiempo mínimo de relé", \
    "Tempo mínimo dos relés", \
    "Tempo minimo dei relè", \
    "Minimalno vrijeme releja", \
    "Мінімальний час реле") \
  X(S_POWER_UNPLUGGED,  "Débranchée",     "Disconnected", \
    "Getrennt", \
    "Àbgsteckt", \
    "Desconectada", \
    "Desligada", \
    "Scollegata", \
    "Isključeno", \
    "Відключено") \
  \
  /* ---- Settings > Info: oven name, system, network ---- */ \
  X(S_OVEN_NAME,        "Nom du four",            "Oven name", \
    "Ofenname", \
    "Nàme vum Ofe", \
    "Nombre del horno", \
    "Nome do forno", \
    "Nome del forno", \
    "Naziv pećnice", \
    "Назва духовки") \
  X(S_OVEN_NAME_NONE,   "(sans nom)",             "(no name)", \
    "(ohne Namen)", \
    "(ohne Nàme)", \
    "(sin nombre)", \
    "(sem nome)", \
    "(senza nome)", \
    "(bez naziva)", \
    "(без назви)") \
  X(S_BTN_EDIT,         "MODIFIER",               "EDIT", \
    "ÄNDERN", \
    "ÄNDERE", \
    "MODIFICAR", \
    "ALTERAR", \
    "MODIFICA", \
    "UREDI", \
    "ЗМІНИТИ") \
  X(S_INFO_SYSTEM,      "SYSTÈME",        "SYSTEM", \
    "SYSTEM", \
    "SYSCHTEM", \
    "SISTEMA", \
    "SISTEMA", \
    "SISTEMA", \
    "SUSTAV", \
    "СИСТЕМА") \
  X(S_INFO_NETWORK,     "RÉSEAU ET ÉTAT", "NETWORK AND STATUS", \
    "NETZWERK UND STATUS", \
    "NETZ UN ZÜESTÀND", \
    "RED Y ESTADO", \
    "REDE E ESTADO", \
    "RETE E STATO", \
    "MREŽA I STANJE", \
    "МЕРЕЖА І СТАН") \
  X(S_INFO_SYSTEM_LABELS, \
    "Appareil\nESPHome\nVersion\nPuce\nProcesseur\nFlash\nPSRAM\nRAM\nLVGL", \
    "Device\nESPHome\nVersion\nChip\nProcessor\nFlash\nPSRAM\nRAM\nLVGL", \
    "Gerät\nESPHome\nVersion\nChip\nProzessor\nFlash\nPSRAM\nRAM\nLVGL", \
    "Gerät\nESPHome\nVersion\nChip\nProzessor\nFlash\nPSRAM\nRAM \nLVGL", \
    "Equipo\nESPHome\nVersión\nChip\nProcesador\nFlash\nPSRAM\nRAM\nLVGL", \
    "Aparelho\nESPHome\nVersão\nChip\nProcessador\nFlash\nPSRAM\nRAM\nLVGL", \
    "Dispositivo\nESPHome\nVersione\nChip\nProcessore\nFlash\nPSRAM\nRAM\nLVGL", \
    "Uređaj\nESPHome\nVerzija\nČip\nProcesor\nFlash\nPSRAM\nRAM\nLVGL", \
    "Пристрій\nESPHome\nВерсія\nЧип\nПроцесор\nFlash\nPSRAM\nRAM\nLVGL") \
  X(S_INFO_NETWORK_LABELS, \
    "Wi-Fi\nSignal\nAdresse IP\nMAC\nHome Assist.\nEn marche\nRedémarrage\nSonde\nÉcran", \
    "Wi-Fi\nSignal\nIP address\nMAC\nHome Assist.\nUptime\nLast reboot\nProbe\nDisplay", \
    "Wi-Fi\nSignal\nIP-Adresse\nMAC\nHome Assist.\nLaufzeit\nNeustart\nSonde\nAnzeige", \
    "Wi-Fi\nSignal\nIP-Àdress\nMAC\nHome Assist.\nLaufzitt\nNeijstàrt\nSond\nBildschirm", \
    "Wi-Fi\nSeñal\nDirección IP\nMAC\nHome Assist.\nEncendido\nReinicio\nSonda\nPantalla", \
    "Wi-Fi\nSinal\nEndereço IP\nMAC\nHome Assist.\nLigado há\nReinício\nSonda\nEcrã", \
    "Wi-Fi\nSegnale\nIndirizzo IP\nMAC\nHome Assist.\nAcceso da\nRiavvio\nSonda\nSchermo", \
    "Wi-Fi\nSignal\nIP adresa\nMAC\nHome Assist.\nRadi\nPonovno pokr.\nSonda\nZaslon", \
    "Wi-Fi\nСигнал\nIP-адреса\nMAC\nHome Assist.\nПрацює\nПерезапуск\nЗонд\nЕкран") \
  X(S_FMT_INFO_SYSTEM, \
    "%s\n%s\nv%s, %s\nESP32-S3 v%d.%d, %d cœurs\n%d MHz : %s\n%u Mo (QIO)\n%s\n%s\n%d.%d.%d", \
    "%s\n%s\nv%s, %s\nESP32-S3 v%d.%d, %d cores\n%d MHz: %s\n%u MB (QIO)\n%s\n%s\n%d.%d.%d", \
    "%s\n%s\nv%s, %s\nESP32-S3 v%d.%d, %d Kerne\n%d MHz: %s\n%u MB (QIO)\n%s\n%s\n%d.%d.%d", \
    "%s\n%s\nv%s, %s\nESP32-S3 v%d.%d, %d Kärn\n%d MHz: %s\n%u MB (QIO)\n%s\n%s\n%d.%d.%d", \
    "%s\n%s\nv%s, %s\nESP32-S3 v%d.%d, %d núcleos\n%d MHz: %s\n%u MB (QIO)\n%s\n%s\n%d.%d.%d", \
    "%s\n%s\nv%s, %s\nESP32-S3 v%d.%d, %d núcleos\n%d MHz: %s\n%u MB (QIO)\n%s\n%s\n%d.%d.%d", \
    "%s\n%s\nv%s, %s\nESP32-S3 v%d.%d, %d core\n%d MHz: %s\n%u MB (QIO)\n%s\n%s\n%d.%d.%d", \
    "%s\n%s\nv%s, %s\nESP32-S3 v%d.%d, %d jezgre\n%d MHz: %s\n%u MB (QIO)\n%s\n%s\n%d.%d.%d", \
    "%s\n%s\nv%s, %s\nESP32-S3 v%d.%d, %d ядра\n%d МГц: %s\n%u МБ (QIO)\n%s\n%s\n%d.%d.%d") \
  X(S_FMT_MEM_USED,     "%s / %s (%d %%)",   "%s / %s (%d %%)", \
    "%s / %s (%d %%)", \
    "%s / %s (%d %%)", \
    "%s / %s (%d %%)", \
    "%s / %s (%d %%)", \
    "%s / %s (%d %%)", \
    "%s / %s (%d %%)", \
    "%s / %s (%d %%)") \
  X(S_FMT_UPTIME_DAYS,  "%u j %02u:%02u", "%u d %02u:%02u", \
    "%u T %02u:%02u", \
    "%u Dàà %02u:%02u", \
    "%u d %02u:%02u", \
    "%u d %02u:%02u", \
    "%u g %02u:%02u", \
    "%u d %02u:%02u", \
    "%u д %02u:%02u") \
  X(S_FMT_SIZE_MB,      "%.1f Mo",        "%.1f MB", \
    "%.1f MB", \
    "%.1f MB", \
    "%.1f MB", \
    "%.1f MB", \
    "%.1f MB", \
    "%.1f MB", \
    "%.1f МБ") \
  X(S_FMT_SIZE_KB,      "%u Ko",          "%u KB", \
    "%u KB", \
    "%u KB", \
    "%u KB", \
    "%u KB", \
    "%u KB", \
    "%u KB", \
    "%u КБ") \
  X(S_INFO_HA_CONNECTED,    "Connecté",     "Connected", \
    "Verbunden", \
    "Verbunde", \
    "Conectado", \
    "Ligado", \
    "Connesso", \
    "Povezano", \
    "Підключено") \
  X(S_INFO_HA_DISCONNECTED, "Non connecté", "Not connected", \
    "Nicht verbunden", \
    "Nit verbunde", \
    "No conectado", \
    "Não ligado", \
    "Non connesso", \
    "Nije povezano", \
    "Не підключено") \
  X(S_INFO_PROBE_EMULATED,  "Émulée",       "Emulated", \
    "Emuliert", \
    "Emuliert", \
    "Emulada", \
    "Emulada", \
    "Emulata", \
    "Emulirana", \
    "Емульований") \
  X(S_INFO_PROBE_FAULT,     "Réelle, en défaut", "Real, faulty", \
    "Echt, fehlerhaft", \
    "Echt, kàputt", \
    "Real, con fallo", \
    "Real, com falha", \
    "Reale, guasta", \
    "Stvarna, u kvaru", \
    "Справжній, несправний") \
  X(S_INFO_PROBE_REAL_RELAYS_ON,  "Réelle, relais actifs", "Real, relays active", \
    "Echt, Relais aktiv", \
    "Echt, Relais àktiv", \
    "Real, relés activos", \
    "Real, relés ativos", \
    "Reale, relè attivi", \
    "Stvarna, releji aktivni", \
    "Справжній, реле активні") \
  X(S_INFO_PROBE_REAL_RELAYS_EMU, "Réelle, relais émulés", "Real, relays emulated", \
    "Echt, Relais emuliert", \
    "Echt, Relais emuliert", \
    "Real, relés emulados", \
    "Real, relés emulados", \
    "Reale, relè emulati", \
    "Stvarna, releji emulirani", \
    "Справжній, реле емульовані") \
  X(S_RST_POWERON,      "Mise sous tension",     "Power on", \
    "Einschalten", \
    "Iischàlte", \
    "Encendido", \
    "Alimentação ligada", \
    "Accensione", \
    "Uključivanje", \
    "Увімкнення живлення") \
  X(S_RST_SW,           "Logiciel (OTA, reset)", "Software (OTA, reset)", \
    "Software (OTA, Reset)", \
    "Software (OTA, Reset)", \
    "Software (OTA, reset)", \
    "Software (OTA, reset)", \
    "Software (OTA, reset)", \
    "Softver (OTA, reset)", \
    "Програмний (OTA, reset)") \
  X(S_RST_PANIC,        "Erreur (panique)",      "Error (panic)", \
    "Fehler (Panik)", \
    "Fehler (Pànik)", \
    "Error (pánico)", \
    "Erro (pânico)", \
    "Errore (panico)", \
    "Greška (panika)", \
    "Помилка (panic)") \
  X(S_RST_WDT,          "Chien de garde",        "Watchdog", \
    "Watchdog", \
    "Watchdog", \
    "Watchdog", \
    "Watchdog", \
    "Watchdog", \
    "Watchdog", \
    "Сторожовий таймер") \
  X(S_RST_BROWNOUT,     "Baisse de tension",     "Brownout", \
    "Spannungsabfall", \
    "Spànnung z'nidrig", \
    "Caída de tensión", \
    "Queda de tensão", \
    "Calo di tensione", \
    "Pad napona", \
    "Просідання напруги") \
  X(S_RST_DEEPSLEEP,    "Sortie de veille",      "Wake from sleep", \
    "Aufwachen aus dem Schlaf", \
    "Ufwàche", \
    "Salida de reposo", \
    "Saída de suspensão", \
    "Uscita dalla sospensione", \
    "Buđenje iz mirovanja", \
    "Вихід зі сну") \
  X(S_RST_EXT,          "Bouton reset",          "Reset button", \
    "Reset-Taste", \
    "Reset-Knopf", \
    "Botón reset", \
    "Botão reset", \
    "Pulsante reset", \
    "Tipka reset", \
    "Кнопка reset") \
  X(S_RST_UNKNOWN,      "Inconnue",              "Unknown", \
    "Unbekannt", \
    "Unbekànnt", \
    "Desconocida", \
    "Desconhecida", \
    "Sconosciuta", \
    "Nepoznato", \
    "Невідомо") \
  \
  /* ---- Settings > Info: probe and relays, Bluetooth timeout, CPU / RAM monitor ---- */ \
  X(S_INFO_HW,          "SONDE ET RELAIS",       "PROBE AND RELAYS", \
    "SONDE UND RELAIS", \
    "SOND UN RELAIS", \
    "SONDA Y RELÉS", \
    "SONDA E RELÉS", \
    "SONDA E RELÈ", \
    "SONDA I RELEJI", \
    "ЗОНД І РЕЛЕ") \
  X(S_INFO_HW_PROBE,    "Sonde de température réelle", "Real temperature probe", \
    "Echte Temperatursonde", \
    "Echti Temperatürsond", \
    "Sonda de temperatura real", \
    "Sonda de temperatura real", \
    "Sonda di temperatura reale", \
    "Stvarna temperaturna sonda", \
    "Справжній датчик температури") \
  X(S_INFO_HW_RELAYS,   "Relais réels (résistances)",  "Real relays (heating elements)", \
    "Echte Relais (Heizelemente)", \
    "Echti Relais (Heizwiderständ)", \
    "Relés reales (resistencias)", \
    "Relés reais (resistências)", \
    "Relè reali (resistenze)", \
    "Stvarni releji (grijači)", \
    "Справжні реле (нагрівачі)") \
  X(S_HW_PROBE_EMULATED_SIM, "Émulée (simulation)", "Emulated (simulation)", \
    "Emuliert (Simulation)", \
    "Emuliert (Simulation)", \
    "Emulada (simulación)", \
    "Emulada (simulação)", \
    "Emulata (simulazione)", \
    "Emulirana (simulacija)", \
    "Емульований (симуляція)") \
  X(S_HW_PROBE_NONE,    "Émulée : aucune sonde réelle installée", "Emulated: no real probe installed", \
    "Emuliert: keine echte Sonde installiert", \
    "Emuliert: kenni echti Sond installiert", \
    "Emulada: ninguna sonda real instalada", \
    "Emulada: nenhuma sonda real instalada", \
    "Emulata: nessuna sonda reale installata", \
    "Emulirana: nije ugrađena stvarna sonda", \
    "Емульований: справжній датчик не встановлено") \
  X(S_HW_PROBE_OK,      "Réelle : mesure valide", "Real: valid reading", \
    "Echt: gültige Messung", \
    "Echt: Messung isch güet", \
    "Real: medida válida", \
    "Real: medida válida", \
    "Reale: misura valida", \
    "Stvarna: ispravno mjerenje", \
    "Справжній: вимірювання коректне") \
  X(S_HW_PROBE_FAULT,   "Réelle, EN DÉFAUT : chauffe interdite", "Real, FAULTY: heating blocked", \
    "Echt, FEHLERHAFT: Heizen gesperrt", \
    "Echt, KÀPUTT: Heize gsperrt", \
    "Real, CON FALLO: calor prohibido", \
    "Real, COM FALHA: aquecimento proibido", \
    "Reale, GUASTA: riscaldamento vietato", \
    "Stvarna, U KVARU: grijanje zabranjeno", \
    "Справжній, НЕСПРАВНИЙ: нагрів заборонено") \
  X(S_HW_RELAYS_REAL,   "Réels : les résistances chauffent vraiment", "Real: the elements really heat", \
    "Echt: Die Heizelemente heizen wirklich", \
    "Echt: d'Heizwiderständ heize wirkli", \
    "Reales: las resistencias calientan de verdad", \
    "Reais: as resistências aquecem mesmo", \
    "Reali: le resistenze scaldano davvero", \
    "Stvarni: grijači stvarno griju", \
    "Справжні: нагрівачі дійсно гріють") \
  X(S_HW_RELAYS_REAL_EMU_PROBE, "Réels, sonde émulée : thermostat du four maître", "Real, emulated probe: oven thermostat in charge", \
    "Echt, emulierte Sonde: Ofenthermostat hat Vorrang", \
    "Echt, emulierti Sond: dr Thermostat vum Ofe het's Sàge", \
    "Reales, sonda emulada: manda el termostato del horno", \
    "Reais, sonda emulada: manda o termóstato do forno", \
    "Reali, sonda emulata: comanda il termostato del forno", \
    "Stvarni, emulirana sonda: upravlja termostat pećnice", \
    "Справжні, датчик емульований: керує термостат духовки") \
  X(S_HW_RELAYS_NOT_DETECTED,   "Émulés : relais non détectés (IO11 / IO21)", "Emulated: relays not detected (IO11 / IO21)", \
    "Emuliert: Relais nicht erkannt (IO11 / IO21)", \
    "Emuliert: Relais nit erkannt (IO11 / IO21)", \
    "Emulados: relés no detectados (IO11 / IO21)", \
    "Emulados: relés não detetados (IO11 / IO21)", \
    "Emulati: relè non rilevati (IO11 / IO21)", \
    "Emulirani: releji nisu otkriveni (IO11 / IO21)", \
    "Емульовані: реле не виявлено (IO11 / IO21)") \
  X(S_HW_RELAYS_EMULATED,       "Émulés : aucune résistance alimentée", "Emulated: no element powered", \
    "Emuliert: kein Heizelement versorgt", \
    "Emuliert: kenner Heizwiderstànd versorgt", \
    "Emulados: ninguna resistencia alimentada", \
    "Emulados: nenhuma resistência alimentada", \
    "Emulati: nessuna resistenza alimentata", \
    "Emulirani: nijedan grijač nije napajan", \
    "Емульовані: жоден нагрівач не живиться") \
  X(S_HW_RELAYS_PROBE_FAULT,    "Émulés : sonde réelle en défaut", "Emulated: real probe faulty", \
    "Emuliert: echte Sonde fehlerhaft", \
    "Emuliert: echti Sond kàputt", \
    "Emulados: sonda real con fallo", \
    "Emulados: sonda real com falha", \
    "Emulati: sonda reale guasta", \
    "Emulirani: stvarna sonda u kvaru", \
    "Емульовані: справжній датчик несправний") \
  X(S_INFO_PROBE_TIMEOUT, "Sondes BT hors ligne après", "BT probes offline after", \
    "BT-Sonden offline nach", \
    "BT-Sonde offline noh", \
    "Sondas BT fuera de línea tras", \
    "Sondas BT offline após", \
    "Sonde BT offline dopo", \
    "BT sonde izvan mreže nakon", \
    "BT-зонди офлайн через") \
  X(S_INFO_PERF,        "Moniteur CPU et RAM à l'écran", "On-screen CPU and RAM monitor", \
    "CPU- und RAM-Monitor am Bildschirm", \
    "CPU- un RAM-Àzeig uf em Bildschirm", \
    "Monitor de CPU y RAM en pantalla", \
    "Monitor de CPU e RAM no ecrã", \
    "Monitor CPU e RAM sullo schermo", \
    "Prikaz CPU-a i RAM-a na zaslonu", \
    "Монітор CPU і RAM на екрані") \
  X(S_INFO_PERF_DESC,   "En bas à gauche, sur toutes les pages", "Bottom left, on every page", \
    "Unten links, auf jeder Seite", \
    "Unte links, uf jeder Sitt", \
    "Abajo a la izquierda, en todas las páginas", \
    "Em baixo à esquerda, em todas as páginas", \
    "In basso a sinistra, su tutte le pagine", \
    "Dolje lijevo, na svim stranicama", \
    "Внизу ліворуч, на всіх сторінках") \
  X(S_FMT_PERF_OVERLAY, "CPU %d %% / %d %%   SRAM libre %s", "CPU %d%% / %d%%   free SRAM %s", \
    "CPU %d %% / %d %%   SRAM frei %s", \
    "CPU %d %% / %d %%   SRAM frej %s", \
    "CPU %d %% / %d %%   SRAM libre %s", \
    "CPU %d %% / %d %%   SRAM livre %s", \
    "CPU %d %% / %d %%   SRAM libera %s", \
    "CPU %d %% / %d %%   slobodni SRAM %s", \
    "CPU %d %% / %d %%   вільна SRAM %s") \
  \
  /* ---- Settings > Info: CPU per task (diagnostic instrumentation only) ---- */ \
  X(S_INFO_TASKS_TITLE, "CPU PAR TÂCHE, EN % D'UN CŒUR (2 S)", "CPU PER TASK, IN % OF ONE CORE (2 S)", \
    "CPU PRO TASK, IN % EINES KERNS (2 S)", \
    "CPU PRO TASK, IN % VUN EIM KÄRN (2 S)", \
    "CPU POR TAREA, EN % DE UN NÚCLEO (2 S)", \
    "CPU POR TAREFA, EM % DE UM NÚCLEO (2 S)", \
    "CPU PER TASK, IN % DI UN CORE (2 S)", \
    "CPU PO ZADATKU, U % JEDNE JEZGRE (2 S)", \
    "CPU ЗА ЗАВДАННЯМИ, % ОДНОГО ЯДРА (2 С)") \
  X(S_INFO_TASK_COL_NAME, "Tâche", "Task", \
    "Task", \
    "Task", \
    "Tarea", \
    "Tarefa", \
    "Task", \
    "Zadatak", \
    "Завдання") \
  X(S_INFO_TASK_COL_CORE, "Cœur", "Core", \
    "Kern", \
    "Kärn", \
    "Núcleo", \
    "Núcleo", \
    "Core", \
    "Jezgra", \
    "Ядро") \
  X(S_INFO_TASK_COL_CPU,  "Charge", "Load", \
    "Last", \
    "Làscht", \
    "Carga", \
    "Carga", \
    "Carico", \
    "Opterećenje", \
    "Навантаження") \
  X(S_INFO_TASK_LVGL,   "dont affichage LVGL", "of which LVGL display", \
    "davon LVGL-Anzeige", \
    "drvun LVGL-Àzeig", \
    "de ello pantalla LVGL", \
    "dos quais ecrã LVGL", \
    "di cui display LVGL", \
    "od toga prikaz LVGL", \
    "з них екран LVGL") \
  X(S_INFO_TASK_REST,   "dont reste d'ESPHome", "of which rest of ESPHome", \
    "davon übriges ESPHome", \
    "drvun dr Rescht vun ESPHome", \
    "de ello resto de ESPHome", \
    "dos quais resto do ESPHome", \
    "di cui resto di ESPHome", \
    "od toga ostatak ESPHomea", \
    "з них решта ESPHome") \
  \
  /* ---- Settings > Info: charts, energy, PID, errors, release notes ---- */ \
  X(S_INFO_CHART_TEMP,  "TEMPÉRATURE ET CONSIGNE (10 MIN)", "TEMPERATURE AND TARGET (10 MIN)", \
    "TEMPERATUR UND SOLLWERT (10 MIN)", \
    "TEMPERATÜR UN SOLLWERT (10 MIN)", \
    "TEMPERATURA Y CONSIGNA (10 MIN)", \
    "TEMPERATURA E OBJETIVO (10 MIN)", \
    "TEMPERATURA E IMPOSTAZIONE (10 MIN)", \
    "TEMPERATURA I ZADANO (10 MIN)", \
    "ТЕМПЕРАТУРА І ЗАДАНЕ (10 ХВ)") \
  X(S_INFO_CHART_RELAYS, "Relais",      "Relays", \
    "Relais", \
    "Relais", \
    "Relés", \
    "Relés", \
    "Relè", \
    "Releji", \
    "Реле") \
  X(S_INFO_CHART_PID,    "Demande PID", "PID demand", \
    "PID-Anforderung", \
    "PID-Àforderung", \
    "Demanda PID", \
    "Pedido PID", \
    "Richiesta PID", \
    "Zahtjev PID", \
    "Запит PID") \
  X(S_INFO_CHART_HEATING, "Chauffe", "Heating", \
    "Heizen", \
    "Heize", \
    "Calentamiento", \
    "Aquecimento", \
    "Riscaldamento", \
    "Grijanje", \
    "Нагрів") \
  X(S_FMT_CHART_SETPOINT, "Consigne %d°", "Target %d°", \
    "Sollwert %d°", \
    "Sollwert %d°", \
    "Consigna %d°", \
    "Objetivo %d°", \
    "Impostata %d°", \
    "Zadano %d°", \
    "Задано %d°") \
  X(S_INFO_CHART_POWER, "PUISSANCE DES RÉSISTANCES, EN W (10 MIN)", "HEATING ELEMENT POWER, IN W (10 MIN)", \
    "LEISTUNG DER HEIZELEMENTE, IN W (10 MIN)", \
    "LEISCHTUNG VUN DE HEIZWIDERSTÄND, IN W (10 MIN)", \
    "POTENCIA DE LAS RESISTENCIAS, EN W (10 MIN)", \
    "POTÊNCIA DAS RESISTÊNCIAS, EM W (10 MIN)", \
    "POTENZA DELLE RESISTENZE, IN W (10 MIN)", \
    "SNAGA GRIJAČA, U W (10 MIN)", \
    "ПОТУЖНІСТЬ НАГРІВАЧІВ, ВТ (10 ХВ)") \
  X(S_INFO_ENERGY,      "CONSOMMATION",     "ENERGY USE", \
    "ENERGIEVERBRAUCH", \
    "STROMVERBRÜCH", \
    "CONSUMO", \
    "CONSUMO", \
    "CONSUMO", \
    "POTROŠNJA", \
    "СПОЖИВАННЯ") \
  X(S_ENERGY_RESET,     "REMETTRE À ZÉRO",  "RESET TO ZERO", \
    "AUF NULL SETZEN", \
    "UF NÜLL SETZE", \
    "PONER A CERO", \
    "REPOR A ZERO", \
    "AZZERA", \
    "PONIŠTI", \
    "СКИНУТИ") \
  X(S_ENERGY_RESET_CONFIRM, "CONFIRMER ?",  "CONFIRM?", \
    "BESTÄTIGEN?", \
    "BSTÄTIGE?", \
    "¿CONFIRMAR?", \
    "CONFIRMAR?", \
    "CONFERMARE?", \
    "POTVRDITI?", \
    "ПІДТВЕРДИТИ?") \
  X(S_ENERGY_LAST_NONE, "Dernier cycle : aucun", "Last cycle: none", \
    "Letzter Zyklus: keiner", \
    "Letschter Zyklüs: kenner", \
    "Último ciclo: ninguno", \
    "Último ciclo: nenhum", \
    "Ultimo ciclo: nessuno", \
    "Zadnji ciklus: nema", \
    "Останній цикл: немає") \
  X(S_FMT_ENERGY_ENDED, ", fini à %s", ", ended at %s", \
    ", beendet um %s", \
    ", fertig um %s", \
    ", terminado a las %s", \
    ", terminado às %s", \
    ", finito alle %s", \
    ", završeno u %s", \
    ", завершено о %s") \
  X(S_FMT_ENERGY_LAST,  "Dernier cycle : %.1f kWh (%dh%02d%s)", "Last cycle: %.1f kWh (%dh%02d%s)", \
    "Letzter Zyklus: %.1f kWh (%dh%02d%s)", \
    "Letschter Zyklüs: %.1f kWh (%dh%02d%s)", \
    "Último ciclo: %.1f kWh (%dh%02d%s)", \
    "Último ciclo: %.1f kWh (%dh%02d%s)", \
    "Ultimo ciclo: %.1f kWh (%dh%02d%s)", \
    "Zadnji ciklus: %.1f kWh (%dh%02d%s)", \
    "Останній цикл: %.1f кВт·год (%dг%02d%s)") \
  X(S_FMT_ENERGY_RUNNING, "\nCycle en cours : %.1f kWh", "\nCurrent cycle: %.1f kWh", \
    "\nAktueller Zyklus: %.1f kWh", \
    "\nJetziger Zyklüs: %.1f kWh", \
    "\nCiclo en curso: %.1f kWh", \
    "\nCiclo em curso: %.1f kWh", \
    "\nCiclo in corso: %.1f kWh", \
    "\nTrenutni ciklus: %.1f kWh", \
    "\nПоточний цикл: %.1f кВт·год") \
  X(S_FMT_ENERGY_TOTAL_SINCE, "\nTotal : %.1f kWh depuis le %02d/%02d/%04d", "\nTotal: %.1f kWh since %02d/%02d/%04d", \
    "\nGesamt: %.1f kWh seit %02d.%02d.%04d", \
    "\nZämme: %.1f kWh sitt em %02d.%02d.%04d", \
    "\nTotal: %.1f kWh desde el %02d/%02d/%04d", \
    "\nTotal: %.1f kWh desde %02d/%02d/%04d", \
    "\nTotale: %.1f kWh dal %02d/%02d/%04d", \
    "\nUkupno: %.1f kWh od %02d.%02d.%04d.", \
    "\nУсього: %.1f кВт·год з %02d.%02d.%04d") \
  X(S_FMT_ENERGY_TOTAL, "\nTotal : %.1f kWh", "\nTotal: %.1f kWh", \
    "\nGesamt: %.1f kWh", \
    "\nZämme: %.1f kWh", \
    "\nTotal: %.1f kWh", \
    "\nTotal: %.1f kWh", \
    "\nTotale: %.1f kWh", \
    "\nUkupno: %.1f kWh", \
    "\nУсього: %.1f кВт·год") \
  X(S_INFO_PID,         "RÉGULATION PID",   "PID CONTROL", \
    "PID-REGELUNG", \
    "PID-REGELUNG", \
    "REGULACIÓN PID", \
    "REGULAÇÃO PID", \
    "REGOLAZIONE PID", \
    "PID REGULACIJA", \
    "PID-РЕГУЛЮВАННЯ") \
  X(S_INFO_PID_LABELS_L, \
    "Kp\nKi\nKd\nIntégrale max\nPuissance\nÉcart", \
    "Kp\nKi\nKd\nIntegral max\nPower\nError", \
    "Kp\nKi\nKd\nIntegral max\nLeistung\nAbweichung", \
    "Kp\nKi\nKd\nIntegràl max\nLeischtung\nÀbwichung", \
    "Kp\nKi\nKd\nIntegral máx.\nPotencia\nError", \
    "Kp\nKi\nKd\nIntegral máx.\nPotência\nErro", \
    "Kp\nKi\nKd\nIntegrale max\nPotenza\nErrore", \
    "Kp\nKi\nKd\nMaks. integral\nSnaga\nOdstupanje", \
    "Kp\nKi\nKd\nМакс. інтеграл\nПотужність\nПохибка") \
  X(S_INFO_PID_LABELS_R, \
    "Régulation\nDemande\nTerme P\nTerme I\nTerme D\nRelais mini", \
    "Control\nDemand\nP term\nI term\nD term\nRelay min", \
    "Regelung\nAnforderung\nP-Anteil\nI-Anteil\nD-Anteil\nRelais min", \
    "Regelung\nÀforderung\nP-Teil\nI-Teil\nD-Teil\nRelais min", \
    "Regulación\nDemanda\nTérmino P\nTérmino I\nTérmino D\nRelé mín.", \
    "Regulação\nPedido\nTermo P\nTermo I\nTermo D\nRelé mín.", \
    "Regolazione\nRichiesta\nTermine P\nTermine I\nTermine D\nRelè min.", \
    "Regulacija\nZahtjev\nČlan P\nČlan I\nČlan D\nMin. relej", \
    "Регулювання\nЗапит\nЧлен P\nЧлен I\nЧлен D\nМін. реле") \
  X(S_FMT_PID_GAINS, \
    "%.3f%s\n%.5f\n%.2f\n%.0f %% (pertes x%.2f)\n%d W\n%+.1f °C", \
    "%.3f%s\n%.5f\n%.2f\n%.0f %% (losses x%.2f)\n%d W\n%+.1f °C", \
    "%.3f%s\n%.5f\n%.2f\n%.0f %% (Verluste x%.2f)\n%d W\n%+.1f °C", \
    "%.3f%s\n%.5f\n%.2f\n%.0f %% (Verlüscht x%.2f)\n%d W\n%+.1f °C", \
    "%.3f%s\n%.5f\n%.2f\n%.0f %% (pérdidas x%.2f)\n%d W\n%+.1f °C", \
    "%.3f%s\n%.5f\n%.2f\n%.0f %% (perdas x%.2f)\n%d W\n%+.1f °C", \
    "%.3f%s\n%.5f\n%.2f\n%.0f %% (perdite x%.2f)\n%d W\n%+.1f °C", \
    "%.3f%s\n%.5f\n%.2f\n%.0f %% (gubici x%.2f)\n%d W\n%+.1f °C", \
    "%.3f%s\n%.5f\n%.2f\n%.0f %% (втрати x%.2f)\n%d Вт\n%+.1f °C") \
  X(S_PID_AUTOTUNING,   "Auto-réglage", "Autotuning", \
    "Selbstabstimmung läuft", \
    "Selbschtiistellung lauft", \
    "Autoajustando", \
    "Em autoajuste", \
    "Autotuning in corso", \
    "Podešavanje", \
    "Автоналаштування...") \
  X(S_PID_ACTIVE,       "Active",       "Active", \
    "Aktiv", \
    "Àktiv", \
    "Activa", \
    "Ativa", \
    "Attiva", \
    "Aktivna", \
    "Активне") \
  X(S_PID_STOPPED,      "Arrêtée",      "Stopped", \
    "Gestoppt", \
    "Àghalte", \
    "Detenida", \
    "Parada", \
    "Ferma", \
    "Zaustavljena", \
    "Зупинене") \
  X(S_INFO_ERRORS,      "DERNIÈRES ERREURS", "LATEST ERRORS", \
    "LETZTE FEHLER", \
    "LETSCHTI FEHLER", \
    "ÚLTIMOS ERRORES", \
    "ÚLTIMOS ERROS", \
    "ULTIMI ERRORI", \
    "ZADNJE GREŠKE", \
    "ОСТАННІ ПОМИЛКИ") \
  X(S_INFO_NO_ERRORS,   "Aucune erreur depuis le démarrage", "No error since startup", \
    "Kein Fehler seit dem Start", \
    "Kenner Fehler sitt em Stàrt", \
    "Ningún error desde el arranque", \
    "Nenhum erro desde o arranque", \
    "Nessun errore dall’avvio", \
    "Nema grešaka od pokretanja", \
    "Немає помилок від запуску") \
  /* error list line prefixes (Info page): error / warning */ \
  X(S_ERR_TAG_ERROR,    "ERR",          "ERR", \
    "ERR", \
    "ERR", \
    "ERR", \
    "ERR", \
    "ERR", \
    "GRŠ", \
    "ПОМ") \
  X(S_ERR_TAG_WARN,     "ALR",          "WRN", \
    "WRN", \
    "WRN", \
    "AVS", \
    "AVS", \
    "AVV", \
    "UPZ", \
    "ПОП") \
  X(S_INFO_CHANGES,     "NOUVEAUTÉS DE CETTE VERSION", "WHAT'S NEW IN THIS VERSION", \
    "NEU IN DIESER VERSION", \
    "NEJ IN DÄRE VERSION", \
    "NOVEDADES DE ESTA VERSIÓN", \
    "NOVIDADES DESTA VERSÃO", \
    "NOVITÀ DI QUESTA VERSIONE", \
    "NOVOSTI U OVOJ VERZIJI", \
    "НОВЕ В ЦІЙ ВЕРСІЇ") \
  \
  /* ---- Settings > Info: reset and restart buttons ---- */ \
  X(S_RESET_ALL,        "TOUT RÉINITIALISER",     "RESET EVERYTHING", \
    "ALLES ZURÜCKSETZEN", \
    "ÀLLES ZRUCKSETZE", \
    "RESTABLECER TODO", \
    "REPOR TUDO", \
    "RIPRISTINA TUTTO", \
    "RESETIRAJ SVE", \
    "СКИНУТИ ВСЕ") \
  X(S_RESET_CONFIRM,    "APPUYER POUR CONFIRMER", "PRESS TO CONFIRM", \
    "ZUM BESTÄTIGEN DRÜCKEN", \
    "DRUCKE ZUEM BSTÄTIGE", \
    "PULSAR PARA CONFIRMAR", \
    "TOCAR PARA CONFIRMAR", \
    "PREMI PER CONFERMARE", \
    "PRITISNI ZA POTVRDU", \
    "НАТИСНІТЬ ДЛЯ ПІДТВЕРДЖЕННЯ") \
  X(S_RESET_RUNNING,    "RÉINITIALISATION",       "RESETTING", \
    "ZURÜCKSETZEN", \
    "ZRUCKSETZE", \
    "RESTABLECIENDO", \
    "A REPOR", \
    "RIPRISTINO", \
    "RESETIRANJE", \
    "СКИДАННЯ") \
  X(S_REBOOT,           "REDÉMARRER",             "RESTART", \
    "NEU STARTEN", \
    "NEJ STÀRTE", \
    "REINICIAR", \
    "REINICIAR", \
    "RIAVVIA", \
    "PONOVNO POKRENI", \
    "ПЕРЕЗАПУСТИТИ") \
  X(S_REBOOT_CONFIRM,   "APPUYER POUR REDÉMARRER", "PRESS TO RESTART", \
    "ZUM NEUSTART DRÜCKEN", \
    "DRUCKE ZUEM NEJ STÀRTE", \
    "PULSAR PARA REINICIAR", \
    "TOCAR PARA REINICIAR", \
    "PREMI PER RIAVVIARE", \
    "PRITISNI ZA PONOVNO POKRETANJE", \
    "НАТИСНІТЬ ДЛЯ ПЕРЕЗАПУСКУ") \
  X(S_REBOOT_RUNNING,   "REDÉMARRAGE",            "RESTARTING", \
    "NEUSTART", \
    "NEJSTÀRT", \
    "REINICIANDO", \
    "A REINICIAR", \
    "RIAVVIO IN CORSO", \
    "PONOVNO POKRETANJE", \
    "ПЕРЕЗАПУСК") \
  \
  /* ---- Wi-Fi pages (networks, password) ---- */ \
  X(S_WIFI_TITLE,     "Réseau Wi-Fi", "Wi-Fi network", \
    "WLAN-Netzwerk", \
    "Wi-Fi-Netz", \
    "Red Wi-Fi", \
    "Rede Wi-Fi", \
    "Rete Wi-Fi", \
    "Wi-Fi mreža", \
    "Мережа Wi-Fi") \
  X(S_WIFI_NEARBY,    "RÉSEAUX À PROXIMITÉ", "NETWORKS NEARBY", \
    "NETZWERKE IN DER NÄHE", \
    "NETZ IN DR NÄCHI", \
    "REDES CERCANAS", \
    "REDES PRÓXIMAS", \
    "RETI VICINE", \
    "MREŽE U BLIZINI", \
    "МЕРЕЖІ ПОРУЧ") \
  X(S_WIFI_REFRESH,   "ACTUALISER", "REFRESH", \
    "AKTUALISIEREN", \
    "NEJ LÀDE", \
    "ACTUALIZAR", \
    "ATUALIZAR", \
    "AGGIORNA", \
    "OSVJEŽI", \
    "ОНОВИТИ") \
  X(S_WIFI_DISCONNECT, "SE DÉCONNECTER", "DISCONNECT", \
    "TRENNEN", \
    "TRENNE", \
    "DESCONECTAR", \
    "DESLIGAR", \
    "DISCONNETTI", \
    "PREKINI VEZU", \
    "ВІДКЛЮЧИТИСЯ") \
  X(S_WIFI_TURN_ON,   "ACTIVER", "TURN ON", \
    "EINSCHALTEN", \
    "IISCHÀLTE", \
    "ACTIVAR", \
    "ATIVAR", \
    "ATTIVA", \
    "UKLJUČI", \
    "УВІМКНУТИ") \
  X(S_FMT_WIFI_CONNECTED, "Connecté à %s", "Connected to %s", \
    "Verbunden mit %s", \
    "Verbunde mit %s", \
    "Conectado a %s", \
    "Ligado a %s", \
    "Connesso a %s", \
    "Povezano s %s", \
    "Підключено до %s") \
  X(S_FMT_WIFI_DETAIL, "IP %s   signal %d dBm", "IP %s   signal %d dBm", \
    "IP %s   Signal %d dBm", \
    "IP %s   Signal %d dBm", \
    "IP %s   señal %d dBm", \
    "IP %s   sinal %d dBm", \
    "IP %s   segnale %d dBm", \
    "IP %s   signal %d dBm", \
    "IP %s   сигнал %d дБм") \
  X(S_FMT_WIFI_CONNECTING, "Connexion à %s...", "Connecting to %s...", \
    "Verbinde mit %s...", \
    "Verbind mit %s...", \
    "Conectando a %s...", \
    "A ligar a %s...", \
    "Connessione a %s...", \
    "Povezivanje s %s...", \
    "Підключення до %s...") \
  X(S_FMT_WIFI_FAILED, "Échec de connexion à %s", "Could not connect to %s", \
    "Verbindung mit %s fehlgeschlagen", \
    "Verbindung mit %s isch schief gànge", \
    "No se pudo conectar a %s", \
    "Falha ao ligar a %s", \
    "Connessione a %s non riuscita", \
    "Povezivanje s %s nije uspjelo", \
    "Не вдалося підключитися до %s") \
  X(S_WIFI_OFF,       "Wi-Fi coupé", "Wi-Fi off", \
    "WLAN aus", \
    "Wi-Fi üss", \
    "Wi-Fi apagado", \
    "Wi-Fi desligado", \
    "Wi-Fi spento", \
    "Wi-Fi isključen", \
    "Wi-Fi вимкнено") \
  X(S_WIFI_OFF_NOTE,  "Aucun réseau, même après un redémarrage", "No network, even after a restart", \
    "Kein Netzwerk, auch nach einem Neustart", \
    "Kenn Netz, au noh eme Neijstàrt", \
    "Sin red, incluso tras reiniciar", \
    "Sem rede, mesmo após reiniciar", \
    "Nessuna rete, anche dopo un riavvio", \
    "Bez mreže, i nakon ponovnog pokretanja", \
    "Без мережі, навіть після перезапуску") \
  X(S_WIFI_SEARCHING, "Recherche des réseaux...", "Searching for networks...", \
    "Suche nach Netzwerken...", \
    "Suech noh Netz...", \
    "Buscando redes...", \
    "A procurar redes...", \
    "Ricerca delle reti...", \
    "Traženje mreža...", \
    "Пошук мереж...") \
  X(S_WIFI_SAVED,     "mémorisé", "saved", \
    "gespeichert", \
    "gspeichert", \
    "guardada", \
    "guardada", \
    "salvata", \
    "spremljena", \
    "збережена") \
  X(S_WIFI_OPEN,      "ouvert", "open", \
    "offen", \
    "offe", \
    "abierta", \
    "aberta", \
    "aperta", \
    "otvorena", \
    "відкрита") \
  X(S_WIFI_SAVED_OUT, "mémorisé, hors de portée", "saved, out of range", \
    "gespeichert, außer Reichweite", \
    "gspeichert, z'wit ewäg", \
    "guardada, fuera de alcance", \
    "guardada, fora de alcance", \
    "salvata, fuori portata", \
    "spremljena, izvan dometa", \
    "збережена, поза зоною") \
  X(S_WIFI_HOME_OUT,  "réseau du firmware, hors de portée", "firmware network, out of range", \
    "Firmware-Netzwerk, außer Reichweite", \
    "Netz vun dr Firmware, z'wit ewäg", \
    "red del firmware, fuera de alcance", \
    "rede do firmware, fora de alcance", \
    "rete del firmware, fuori portata", \
    "mreža firmvera, izvan dometa", \
    "мережа прошивки, поза зоною") \
  X(S_FMT_WIFI_NETWORK, "Réseau : %s", "Network: %s", \
    "Netzwerk: %s", \
    "Netz: %s", \
    "Red: %s", \
    "Rede: %s", \
    "Rete: %s", \
    "Mreža: %s", \
    "Мережа: %s") \
  X(S_WIFI_PASSWORD,  "Mot de passe", "Password", \
    "Passwort", \
    "Pàsswort", \
    "Contraseña", \
    "Palavra-passe", \
    "Password", \
    "Lozinka", \
    "Пароль") \
  X(S_WIFI_CONNECT,   "SE CONNECTER", "CONNECT", \
    "VERBINDEN", \
    "VERBINDE", \
    "CONECTAR", \
    "LIGAR", \
    "CONNETTI", \
    "POVEŽI", \
    "ПІДКЛЮЧИТИ") \
  \
  /* ---- Manual time page and boot splash ---- */ \
  X(S_SETTIME_TITLE,  "DATE ET HEURE", "DATE AND TIME", \
    "DATUM UND UHRZEIT", \
    "DÀTUM UN ZITT", \
    "FECHA Y HORA", \
    "DATA E HORA", \
    "DATA E ORA", \
    "DATUM I VRIJEME", \
    "ДАТА І ЧАС") \
  X(S_SETTIME_NOTE,   "Heure non reçue du réseau", "No time received from the network", \
    "Keine Uhrzeit vom Netzwerk erhalten", \
    "Kenni Zitt vum Netz bikumme", \
    "Hora no recibida de la red", \
    "Hora não recebida da rede", \
    "Ora non ricevuta dalla rete", \
    "Vrijeme nije primljeno s mreže", \
    "Час не отримано з мережі") \
  X(S_SETTIME_LATER,  "PLUS TARD", "LATER", \
    "SPÄTER", \
    "SPÄTER", \
    "MÁS TARDE", \
    "MAIS TARDE", \
    "PIÙ TARDI", \
    "KASNIJE", \
    "ПІЗНІШЕ") \
  X(S_SETTIME_NOTE_NTP, "Heure du réseau : un réglage manuel est remplacé à la synchro suivante", \
    "Network time: a manual setting is replaced at the next synchronization", \
    "Netzwerkzeit: eine manuelle Einstellung wird beim nächsten Abgleich ersetzt", \
    "Zitt vum Netz: e Istellung vun Hànd wird bim nächschte Àbglich ersetzt", \
    "Hora de la red: un ajuste manual se sustituye en la próxima sincro", \
    "Hora da rede: um acerto manual é substituído na sincro seguinte", \
    "Ora di rete: un’impostazione manuale è sostituita alla prossima sincro", \
    "Mrežno vrijeme: ručna postavka zamijenit će se pri sljedećoj sinkr.", \
    "Час мережі: ручне налаштування заміниться при наступній синхр.") \
  X(S_MENU_TIME,      "Date et heure", "Date & time", \
    "Datum & Uhrzeit", \
    "Dàtum un Zitt", \
    "Fecha y hora", \
    "Data e hora", \
    "Data e ora", \
    "Datum i vrijeme", \
    "Дата і час") \
  X(S_ST_DAY,         "Jour", "Day", \
    "Tag", \
    "Dàà", \
    "Día", \
    "Dia", \
    "Giorno", \
    "Dan", \
    "День") \
  X(S_ST_MONTH,       "Mois", "Month", \
    "Monat", \
    "Monet", \
    "Mes", \
    "Mês", \
    "Mese", \
    "Mjesec", \
    "Місяць") \
  X(S_ST_YEAR,        "Année", "Year", \
    "Jahr", \
    "Johr", \
    "Año", \
    "Ano", \
    "Anno", \
    "Godina", \
    "Рік") \
  X(S_ST_HOUR,        "Heure", "Hour", \
    "Stunde", \
    "Stund", \
    "Hora", \
    "Hora", \
    "Ora", \
    "Sat", \
    "Година") \
  X(S_ST_MINUTE,      "Minute", "Minute", \
    "Minute", \
    "Minüt", \
    "Minuto", \
    "Minuto", \
    "Minuto", \
    "Minuta", \
    "Хвилина") \
  X(S_SPLASH_TAGLINE,   "DEPUIS 1683", "SINCE 1683", \
    "SEIT 1683", \
    "SITT 1683", \
    "DESDE 1683", \
    "DESDE 1683", \
    "DAL 1683", \
    "OD 1683.", \
    "З 1683 РОКУ") \
  X(S_SPLASH_NO_TIME,   "Heure non définie  -  toucher l'écran pour la régler", "Time not set  -  tap the screen to set it", \
    "Uhrzeit nicht eingestellt  -  zum Einstellen Bildschirm berühren", \
    "Zitt nit iigstellt  -  Bildschirm àlànge fer sie z'stelle", \
    "Hora no definida  -  toque la pantalla para ajustarla", \
    "Hora não definida  -  toque no ecrã para a acertar", \
    "Ora non impostata  -  tocca lo schermo per impostarla", \
    "Vrijeme nije postavljeno  -  dodirnite zaslon za postavljanje", \
    "Час не встановлено  -  торкніться екрана, щоб налаштувати") \
  X(S_BOOT_WIFI_SEARCH, "Recherche des réseaux Wi-Fi...", "Looking for Wi-Fi networks...", \
    "Suche nach WLAN-Netzwerken...", \
    "Suech noh Wi-Fi-Netz...", \
    "Buscando redes Wi-Fi...", \
    "A procurar redes Wi-Fi...", \
    "Ricerca delle reti Wi-Fi...", \
    "Traženje Wi-Fi mreža...", \
    "Пошук мереж Wi-Fi...") \
  X(S_FMT_BOOT_WIFI,    "Connexion au Wi-Fi « %s »...", "Connecting to Wi-Fi \"%s\"...", \
    "Verbinde mit WLAN \"%s\"...", \
    "Verbind mit Wi-Fi \"%s\"...", \
    "Conectando al Wi-Fi «%s»...", \
    "A ligar ao Wi-Fi «%s»...", \
    "Connessione al Wi-Fi «%s»...", \
    "Povezivanje na Wi-Fi „%s”...", \
    "Підключення до Wi-Fi «%s»...") \
  X(S_FMT_BOOT_NTP,     "Attente de la synchronisation de l'heure...  %d s", "Waiting for time synchronization...  %d s", \
    "Warte auf Zeitsynchronisierung...  %d s", \
    "Wàrt uf d'Zitt vum Netz...  %d s", \
    "Esperando la sincronización de la hora...  %d s", \
    "A aguardar a sincronização da hora...  %d s", \
    "Attesa della sincronizzazione dell’ora...  %d s", \
    "Čekanje sinkronizacije vremena...  %d s", \
    "Очікування синхронізації часу...  %d с") \
  \
  /* ---- Bluetooth probe page: state, values, battery ---- */ \
  X(S_PROBE_TITLE,      "Sonde Bluetooth",       "Bluetooth probe", \
    "Bluetooth-Sonde", \
    "Bluetooth-Sond", \
    "Sonda Bluetooth", \
    "Sonda Bluetooth", \
    "Sonda Bluetooth", \
    "Bluetooth sonda", \
    "Bluetooth-зонд") \
  X(S_PROBE_NONE,       "Aucune sonde associée", "No probe paired", \
    "Keine Sonde gekoppelt", \
    "Kenni Sond verbunde", \
    "Ninguna sonda asociada", \
    "Nenhuma sonda associada", \
    "Nessuna sonda associata", \
    "Nema uparene sonde", \
    "Зонд не під’єднано") \
  X(S_PROBE_SEARCHING,  "Recherche de la sonde", "Looking for the probe", \
    "Suche nach der Sonde", \
    "Suech noh dr Sond", \
    "Buscando la sonda", \
    "A procurar a sonda", \
    "Ricerca della sonda", \
    "Traženje sonde", \
    "Пошук зонда") \
  X(S_PROBE_CONNECTED,  "Sonde connectée",       "Probe connected", \
    "Sonde verbunden", \
    "Sond verbunde", \
    "Sonda conectada", \
    "Sonda ligada", \
    "Sonda connessa", \
    "Sonda povezana", \
    "Зонд підключено") \
  X(S_PROBE_LOST,       "Sonde déconnectée",     "Probe disconnected", \
    "Sonde getrennt", \
    "Sond getrennt", \
    "Sonda desconectada", \
    "Sonda desligada", \
    "Sonda disconnessa", \
    "Sonda nije povezana", \
    "Зонд відключено") \
  X(S_PROBE_BLE_FAILED, \
    "Bluetooth en échec au démarrage précédent : écoute suspendue jusqu'au prochain scan.", \
    "Bluetooth failed at the previous start: listening paused until the next scan.", \
    "Bluetooth beim letzten Start fehlgeschlagen: Empfang bis zum nächsten Scan pausiert.", \
    "Bluetooth isch bim letschte Stàrt schief gànge: Empfàng bis zuem nächschte Scan àghalte.", \
    "Bluetooth falló en el arranque anterior: escucha suspendida hasta el próximo escaneo.", \
    "O Bluetooth falhou no arranque anterior: escuta suspensa até à próxima pesquisa.", \
    "Bluetooth non riuscito all’avvio precedente: ascolto sospeso fino alla prossima scansione.", \
    "Bluetooth nije uspio pri prošlom pokretanju: slušanje pauzirano do sljedećeg skeniranja.", \
    "Bluetooth не запустився минулого разу: прослуховування призупинено до наступного сканування.") \
  X(S_PROBE_HINT, \
    "Lancer un scan, puis toucher la sonde dans la liste pour l'associer.", \
    "Run a scan, then tap the probe in the list to pair it.", \
    "Scan starten, dann die Sonde in der Liste antippen, um sie zu koppeln.", \
    "E Scan stàrte, noh d'Sond in dr Lischt àlànge fer sie z'verbinde.", \
    "Inicie un escaneo y toque la sonda en la lista para asociarla.", \
    "Inicie uma pesquisa e toque na sonda na lista para a associar.", \
    "Avvia una scansione, poi tocca la sonda nell’elenco per associarla.", \
    "Pokrenite skeniranje, zatim dodirnite sondu na popisu da je uparite.", \
    "Запустіть сканування, потім торкніться зонда у списку, щоб під’єднати його.") \
  X(S_FMT_PROBE_SEEN,   "signal %d dBm, vue il y a %u s", "signal %d dBm, seen %u s ago", \
    "Signal %d dBm, gesehen vor %u s", \
    "Signal %d dBm, gsehn vor %u s", \
    "señal %d dBm, vista hace %u s", \
    "sinal %d dBm, vista há %u s", \
    "segnale %d dBm, vista %u s fa", \
    "signal %d dBm, viđena prije %u s", \
    "сигнал %d дБм, бачено %u с тому") \
  X(S_PROBE_NOT_SEEN,   "pas encore vue depuis le démarrage", "not seen since startup", \
    "seit dem Start noch nicht gesehen", \
    "sitt em Stàrt noch nit gsehn", \
    "no vista desde el arranque", \
    "não vista desde o arranque", \
    "non ancora vista dall’avvio", \
    "nije viđena od pokretanja", \
    "не бачено від запуску") \
  X(S_FMT_PROBE_DATA_AGE, "Vu il y a %u s", "Seen %u s ago", \
    "Gesehen vor %u s", \
    "Gsehn vor %u s", \
    "Visto hace %u s", \
    "Visto há %u s", \
    "Visto %u s fa", \
    "Viđeno prije %u s", \
    "Отримано %u с тому") \
  X(S_PROBE_DATA_NOW,   "Vu maintenant",  "Seen now", \
    "Gerade gesehen", \
    "Grad gsehn", \
    "Visto ahora", \
    "Visto agora", \
    "Visto ora", \
    "Viđeno sada", \
    "Отримано щойно") \
  X(S_PROBE_TEMPS,      "TEMPÉRATURES DE LA SONDE", "PROBE TEMPERATURES", \
    "SONDENTEMPERATUREN", \
    "TEMPERATÜRE VUN DR SOND", \
    "TEMPERATURAS DE LA SONDA", \
    "TEMPERATURAS DA SONDA", \
    "TEMPERATURE DELLA SONDA", \
    "TEMPERATURE SONDE", \
    "ТЕМПЕРАТУРИ ЗОНДА") \
  X(S_PROBE_SENSOR_VALS, "MESURES DU CAPTEUR", "SENSOR READINGS", \
    "SENSORMESSWERTE", \
    "MESSWERT VUM SENSOR", \
    "MEDIDAS DEL SENSOR", \
    "MEDIÇÕES DO SENSOR", \
    "MISURE DEL SENSORE", \
    "MJERENJA SENZORA", \
    "ПОКАЗИ ДАТЧИКА") \
  X(S_PROBE_TIP,        "Pointe (à cœur)", "Tip (core)", \
    "Spitze (Kern)", \
    "Spitz (Kärn)", \
    "Punta (centro)", \
    "Ponta (centro)", \
    "Punta (al cuore)", \
    "Vrh (sredina)", \
    "Кінчик (серцевина)") \
  X(S_PROBE_AMBIENT,    "Ambiance",         "Ambient", \
    "Umgebung", \
    "Umgebung", \
    "Ambiente", \
    "Ambiente", \
    "Ambiente", \
    "Okolina", \
    "Середовище") \
  X(S_PROBE_TEMP,       "Température", "Temperature", \
    "Temperatur", \
    "Temperatür", \
    "Temperatura", \
    "Temperatura", \
    "Temperatura", \
    "Temperatura", \
    "Температура") \
  X(S_PROBE_HUM,        "Humidité (%)", "Humidity (%)", \
    "Feuchte (%)", \
    "Fiechtigkeit (%)", \
    "Humedad (%)", \
    "Humidade (%)", \
    "Umidità (%)", \
    "Vlažnost (%)", \
    "Вологість (%)") \
  X(S_PROBE_SOIL,       "Humidité du sol (%)", "Soil moisture (%)", \
    "Bodenfeuchte (%)", \
    "Bodefiechtigkeit (%)", \
    "Humedad del suelo (%)", \
    "Humidade do solo (%)", \
    "Umidità del suolo (%)", \
    "Vlažnost tla (%)", \
    "Вологість ґрунту (%)") \
  X(S_PROBE_CH1,        "Voie 1",      "Channel 1", \
    "Kanal 1", \
    "Kànàl 1", \
    "Canal 1", \
    "Canal 1", \
    "Canale 1", \
    "Kanal 1", \
    "Канал 1") \
  X(S_PROBE_CH2,        "Voie 2",      "Channel 2", \
    "Kanal 2", \
    "Kànàl 2", \
    "Canal 2", \
    "Canal 2", \
    "Canale 2", \
    "Kanal 2", \
    "Канал 2") \
  X(S_FMT_MAIN_PROBE_TIP, "Pointe %s",   "Tip %s", \
    "Spitze %s", \
    "Spitz %s", \
    "Punta %s", \
    "Ponta %s", \
    "Punta %s", \
    "Vrh %s", \
    "Кінчик %s") \
  X(S_PROBE_LIFE_WAIT,  "Estimation...", "Estimating...", \
    "Schätzung...", \
    "Schätzung...", \
    "Estimando...", \
    "A estimar...", \
    "Stima...", \
    "Procjena...", \
    "Оцінка...") \
  X(S_FMT_PROBE_LIFE,   "~%d h %02d",   "~%dh %02dm", \
    "~%d Std %02d", \
    "~%d Std. %02d", \
    "~%d h %02d", \
    "~%d h %02d", \
    "~%d h %02d", \
    "~%d h %02d", \
    "~%d год %02d") \
  X(S_PROBE_LIFE_LONG,  "> 24 h",       "> 24h", \
    "> 24 Std", \
    "> 24 Std.", \
    "> 24 h", \
    "> 24 h", \
    "> 24 h", \
    "> 24 h", \
    "> 24 год") \
  X(S_PROBE_BATTERY,    "Batterie",         "Battery", \
    "Akku", \
    "Bàtterie", \
    "Batería", \
    "Bateria", \
    "Batteria", \
    "Baterija", \
    "Батарея") \
  X(S_PROBE_FRAMES_TITLE, "DONNÉES REÇUES",     "RECEIVED DATA", \
    "EMPFANGENE DATEN", \
    "BIKUMMENI DÀTE", \
    "DATOS RECIBIDOS", \
    "DADOS RECEBIDOS", \
    "DATI RICEVUTI", \
    "PRIMLJENI PODACI", \
    "ОТРИМАНІ ДАНІ") \
  X(S_PROBE_NO_DATA,    "Aucune donnée reçue pour l'instant", "No data received yet", \
    "Noch keine Daten empfangen", \
    "Noch kenni Dàte bikumme", \
    "Aún no se han recibido datos", \
    "Ainda não foram recebidos dados", \
    "Nessun dato ricevuto finora", \
    "Još nema primljenih podataka", \
    "Даних ще не отримано") \
  X(S_PROBE_BTN_FORGET, "OUBLIER", "FORGET", \
    "VERGESSEN", \
    "VERGESSE", \
    "OLVIDAR", \
    "ESQUECER", \
    "DIMENTICA", \
    "ZABORAVI", \
    "ЗАБУТИ") \
  \
  /* ---- Bluetooth probe page: scan, new device found ---- */ \
  X(S_BLE_TITLE,        "BLUETOOTH À PROXIMITÉ", "NEARBY BLUETOOTH", \
    "BLUETOOTH IN DER NÄHE", \
    "BLUETOOTH IN DR NÄCHI", \
    "BLUETOOTH CERCANO", \
    "BLUETOOTH PRÓXIMO", \
    "BLUETOOTH VICINI", \
    "BLUETOOTH U BLIZINI", \
    "BLUETOOTH ПОРУЧ") \
  X(S_BLE_BTN_SCAN,     "SCANNER",   "SCAN", \
    "SUCHEN", \
    "SUECHE", \
    "ESCANEAR", \
    "PESQUISAR", \
    "SCANSIONA", \
    "SKENIRAJ", \
    "СКАНУВАТИ") \
  X(S_BLE_BTN_SCANNING, "RECHERCHE", "SEARCHING", \
    "SUCHE LÄUFT", \
    "SUECHT...", \
    "BUSCANDO", \
    "A PROCURAR", \
    "RICERCA", \
    "TRAŽENJE", \
    "ПОШУК") \
  X(S_BLE_IDLE, \
    "Appuyer sur SCANNER pour lister les appareils proches.", \
    "Press SCAN to list nearby devices.", \
    "SUCHEN drücken, um Geräte in der Nähe aufzulisten.", \
    "SUECHE drucke fer d'Geräte in dr Nächi z'sehn.", \
    "Pulse ESCANEAR para listar los dispositivos cercanos.", \
    "Toque em PESQUISAR para listar os dispositivos próximos.", \
    "Premi SCANSIONA per elencare i dispositivi vicini.", \
    "Pritisnite SKENIRAJ za popis uređaja u blizini.", \
    "Натисніть СКАНУВАТИ, щоб побачити пристрої поруч.") \
  X(S_FMT_BLE_RUNNING,  "Recherche en cours : %d s, %d appareils vus", "Searching: %d s, %d devices seen", \
    "Suche läuft: %d s, %d Geräte gesehen", \
    "Suech lauft: %d s, %d Geräte gsehn", \
    "Buscando: %d s, %d dispositivos vistos", \
    "A procurar: %d s, %d dispositivos vistos", \
    "Ricerca in corso: %d s, %d dispositivi visti", \
    "Traženje: %d s, viđeno %d uređaja", \
    "Пошук: %d с, знайдено пристроїв: %d") \
  X(S_FMT_BLE_DONE,     "%d appareils trouvés : %d avec un nom, %d sans nom", "%d devices found: %d named, %d unnamed", \
    "%d Geräte gefunden: %d mit Namen, %d ohne Namen", \
    "%d Geräte gfunde: %d mit Nàme, %d ohne Nàme", \
    "%d dispositivos encontrados: %d con nombre, %d sin nombre", \
    "%d dispositivos encontrados: %d com nome, %d sem nome", \
    "%d dispositivi trovati: %d con nome, %d senza nome", \
    "Pronađeno uređaja: %d (%d s imenom, %d bez imena)", \
    "Знайдено пристроїв: %d (з назвою: %d, без назви: %d)") \
  X(S_BLE_NONE,         "Aucun appareil nommé", "No named device", \
    "Kein Gerät mit Namen", \
    "Kenn Gerät mit Nàme", \
    "Ningún dispositivo con nombre", \
    "Nenhum dispositivo com nome", \
    "Nessun dispositivo con nome", \
    "Nema uređaja s imenom", \
    "Немає пристроїв із назвою") \
  X(S_BLE_UNNAMED,      "(sans nom)", "(no name)", \
    "(ohne Namen)", \
    "(ohne Nàme)", \
    "(sin nombre)", \
    "(sem nome)", \
    "(senza nome)", \
    "(bez naziva)", \
    "(без назви)") \
  X(S_FMT_BLE_IN_SLOT,  "Sonde %d",   "Probe %d", \
    "Sonde %d", \
    "Sond %d", \
    "Sonda %d", \
    "Sonda %d", \
    "Sonda %d", \
    "Sonda %d", \
    "Зонд %d") \
  X(S_BLE_LATER,        "Proposé",    "Suggested", \
    "Vorgeschlagen", \
    "Vorgschlàge", \
    "Propuesto", \
    "Sugerido", \
    "Proposto", \
    "Predloženo", \
    "Запропоновано") \
  X(S_DISC_TITLE,       "Nouvelle sonde détectée", "New probe found", \
    "Neue Sonde gefunden", \
    "Neiji Sond gfunde", \
    "Nueva sonda detectada", \
    "Nova sonda detetada", \
    "Nuova sonda rilevata", \
    "Otkrivena nova sonda", \
    "Знайдено новий зонд") \
  X(S_DISC_ADD,         "AJOUTER",                "ADD", \
    "HINZUFÜGEN", \
    "DRZÜEDÜEN", \
    "AÑADIR", \
    "ADICIONAR", \
    "AGGIUNGI", \
    "DODAJ", \
    "ДОДАТИ") \
  X(S_DISC_IGNORE,      "IGNORER",                "IGNORE", \
    "IGNORIEREN", \
    "IGNORIERE", \
    "IGNORAR", \
    "IGNORAR", \
    "IGNORA", \
    "ZANEMARI", \
    "ІГНОРУВАТИ") \
  X(S_FMT_DISC_PROTO,   "Protocole : %s",         "Protocol: %s", \
    "Protokoll: %s", \
    "Protokoll: %s", \
    "Protocolo: %s", \
    "Protocolo: %s", \
    "Protocollo: %s", \
    "Protokol: %s", \
    "Протокол: %s") \
  X(S_FMT_DISC_FRAME,   "Dernière trame : %s",    "Last frame: %s", \
    "Letzter Frame: %s", \
    "Letschter Frame: %s", \
    "Última trama: %s", \
    "Última trama: %s", \
    "Ultimo frame: %s", \
    "Zadnji okvir: %s", \
    "Останній кадр: %s") \
  X(S_DISC_NO_FRAME,    "Dernière trame : aucune (rien dans ses annonces)", "Last frame: none (nothing in its advertisements)", \
    "Letzter Frame: keiner (nichts in den Advertisements)", \
    "Letschter Frame: kenner (nix in sine Àküendigunge)", \
    "Última trama: ninguna (nada en sus anuncios)", \
    "Última trama: nenhuma (nada nos seus anúncios)", \
    "Ultimo frame: nessuno (niente nei suoi annunci)", \
    "Zadnji okvir: nema (ništa u oglasima)", \
    "Останній кадр: немає (нічого в оголошеннях)") \
  \
  /* ---- Bluetooth probe page: tip alarm (panel and alarm message) ---- */ \
  X(S_PROBE_ALARM_TITLE, "ALARME DE LA POINTE", "TIP ALARM", \
    "SPITZENALARM", \
    "ÀLÀRM VUN DR SPITZ", \
    "ALARMA DE LA PUNTA", \
    "ALARME DA PONTA", \
    "ALLARME DELLA PUNTA", \
    "ALARM VRHA", \
    "СИГНАЛ КІНЧИКА") \
  X(S_FMT_PROBE_ALARM_NOW, "Actuellement %s", "Now %s", \
    "Aktuell %s", \
    "Jetz %s", \
    "Ahora %s", \
    "Agora %s", \
    "Ora %s", \
    "Sada %s", \
    "Зараз %s") \
  X(S_FMT_PROBE_ALARM_CAP, "Alarme de la pointe : %s", "Tip alarm: %s", \
    "Spitzenalarm: %s", \
    "Àlàrm vun dr Spitz: %s", \
    "Alarma de la punta: %s", \
    "Alarme da ponta: %s", \
    "Allarme della punta: %s", \
    "Alarm vrha: %s", \
    "Сигнал кінчика: %s") \
  X(S_ALARM_LO,         "PAS EN DESSOUS DE", "NOT BELOW", \
    "NICHT UNTER", \
    "NIT UNTER", \
    "NO POR DEBAJO DE", \
    "NÃO ABAIXO DE", \
    "NON SOTTO", \
    "NE ISPOD", \
    "НЕ НИЖЧЕ") \
  X(S_ALARM_HI,         "PAS AU-DESSUS DE",  "NOT ABOVE", \
    "NICHT ÜBER", \
    "NIT IWWER", \
    "NO POR ENCIMA DE", \
    "NÃO ACIMA DE", \
    "NON SOPRA", \
    "NE IZNAD", \
    "НЕ ВИЩЕ") \
  X(S_FMT_ALARM_MIN,    "min %d°",     "min. %d°", \
    "min %d°", \
    "min. %d°", \
    "mín. %d°", \
    "mín. %d°", \
    "min %d°", \
    "min. %d°", \
    "мін. %d°") \
  X(S_FMT_ALARM_MAX,    "max %d°",     "max. %d°", \
    "max %d°", \
    "max. %d°", \
    "máx. %d°", \
    "máx. %d°", \
    "max %d°", \
    "maks. %d°", \
    "макс. %d°") \
  X(S_FMT_ALARM_ETA_M,  "%s (~%d min)", "%s (~%d min.)", \
    "%s (~%d min)", \
    "%s (~%d min.)", \
    "%s (~%d min)", \
    "%s (~%d min)", \
    "%s (~%d min)", \
    "%s (~%d min)", \
    "%s (~%d хв)") \
  X(S_FMT_ALARM_ETA_H,  "%s (~%d h %02d)", "%s (~%dh%02d)", \
    "%s (~%d Std %02d)", \
    "%s (~%d Std. %02d)", \
    "%s (~%d h %02d)", \
    "%s (~%d h %02d)", \
    "%s (~%d h %02d)", \
    "%s (~%d h %02d)", \
    "%s (~%d год %02d)") \
  X(S_FMT_PROBE_ALARM_MSG, "Sonde %d : %s", "Probe %d: %s", \
    "Sonde %d: %s", \
    "Sond %d: %s", \
    "Sonda %d: %s", \
    "Sonda %d: %s", \
    "Sonda %d: %s", \
    "Sonda %d: %s", \
    "Зонд %d: %s") \
  X(S_FMT_ALARM_SUB_LO, "En dessous de %d° !", "Below %d°!", \
    "Unter %d°!", \
    "Unter %d° !", \
    "¡Por debajo de %d°!", \
    "Abaixo de %d°!", \
    "Sotto %d°!", \
    "Ispod %d°!", \
    "Нижче %d°!") \
  X(S_FMT_ALARM_SUB_HI, "Au-dessus de %d° !", "Above %d°!", \
    "Über %d°!", \
    "Iwwer %d° !", \
    "¡Por encima de %d°!", \
    "Acima de %d°!", \
    "Sopra %d°!", \
    "Iznad %d°!", \
    "Вище %d°!") \
  X(S_ALARM_TOUCH,      "Toucher l'écran pour arrêter", "Touch the screen to stop", \
    "Bildschirm berühren zum Stoppen", \
    "Bildschirm àlànge fer àbzstelle", \
    "Toque la pantalla para detener", \
    "Toque no ecrã para parar", \
    "Tocca lo schermo per fermare", \
    "Dodirnite zaslon za zaustavljanje", \
    "Торкніться екрана, щоб зупинити") \
  \
  /* ---- Remote order window (order_toast.h) ---- */ \
  X(S_ORDER_TITLE,       "COMMANDE À DISTANCE", "REMOTE CONTROL", \
    "FERNSTEUERUNG", \
    "FERNSTEIERUNG", \
    "CONTROL REMOTO", \
    "CONTROLO REMOTO", \
    "COMANDO REMOTO", \
    "DALJINSKO UPRAVLJANJE", \
    "ДИСТАНЦІЙНЕ КЕРУВАННЯ") \
  X(S_ORDER_START,       "Four démarré", "Oven started", \
    "Ofen gestartet", \
    "Ofe gstàrtet", \
    "Horno encendido", \
    "Forno ligado", \
    "Forno acceso", \
    "Pećnica uključena", \
    "Духовку увімкнено") \
  X(S_ORDER_STOP,        "Four arrêté", "Oven stopped", \
    "Ofen gestoppt", \
    "Ofe àbgstellt", \
    "Horno apagado", \
    "Forno desligado", \
    "Forno spento", \
    "Pećnica isključena", \
    "Духовку вимкнено") \
  X(S_FMT_ORDER_SETPOINT, "Consigne : %d °C", "Target: %d °C", \
    "Solltemperatur: %d °C", \
    "Sollwert: %d °C", \
    "Consigna: %d °C", \
    "Objetivo: %d °C", \
    "Impostazione: %d °C", \
    "Zadano: %d °C", \
    "Задано: %d °C") \
  X(S_FMT_ORDER_TIMER,   "Minuteur : %d min", "Timer: %d min", \
    "Timer: %d min", \
    "Wecker: %d min", \
    "Temporizador: %d min", \
    "Temporizador: %d min", \
    "Timer: %d min", \
    "Timer: %d min", \
    "Таймер: %d хв") \
  X(S_ORDER_BOTTOM_ON,   "Sole activée", "Bottom heat on", \
    "Unterhitze an", \
    "Unterhitz àn", \
    "Calor inferior activado", \
    "Calor inferior ligado", \
    "Calore inferiore attivato", \
    "Donji grijač uključen", \
    "Нижній нагрів увімкнено") \
  X(S_ORDER_BOTTOM_OFF,  "Sole désactivée", "Bottom heat off", \
    "Unterhitze aus", \
    "Unterhitz üs", \
    "Calor inferior desactivado", \
    "Calor inferior desligado", \
    "Calore inferiore disattivato", \
    "Donji grijač isključen", \
    "Нижній нагрів вимкнено") \
  X(S_ORDER_GRILL_ON,    "Grill activé", "Grill on", \
    "Grill an", \
    "Grill àn", \
    "Grill activado", \
    "Grelhador ligado", \
    "Grill attivato", \
    "Grill uključen", \
    "Гриль увімкнено") \
  X(S_ORDER_GRILL_OFF,   "Grill désactivé", "Grill off", \
    "Grill aus", \
    "Grill üs", \
    "Grill desactivado", \
    "Grelhador desligado", \
    "Grill disattivato", \
    "Grill isključen", \
    "Гриль вимкнено") \
  /* Reminders sent through the API (reminders.h): scheduled, then due */ \
  X(S_FMT_REMINDER_IN,   "Rappel dans %d min : %s", "Reminder in %d min: %s", \
    "Erinnerung in %d Min.: %s", \
    "Erinnerung in %d Min.: %s", \
    "Recordatorio en %d min: %s", \
    "Lembrete daqui a %d min: %s", \
    "Promemoria tra %d min: %s", \
    "Podsjetnik za %d min: %s", \
    "Нагадування через %d хв: %s") \
  X(S_FMT_REMINDER_SUB,  "Rappel · %s", "Reminder · %s", \
    "Erinnerung · %s", \
    "Erinnerung · %s", \
    "Recordatorio · %s", \
    "Lembrete · %s", \
    "Promemoria · %s", \
    "Podsjetnik · %s", \
    "Нагадування · %s") \
  \
  /* ---- Diagnostic test pill (validate.py runs, instrumentation only) ---- */ \
  X(S_FMT_DIAG_ARM,    "TOUCHER POUR LANCER LES TESTS (AUTO DANS %d S)", "TAP TO START THE TESTS (AUTO IN %d S)", \
    "TIPPEN, UM DIE TESTS ZU STARTEN (AUTO IN %d S)", \
    "ÀLÀNGE FER D'TESCHT Z'STÀRTE (AUTO IN %d S)", \
    "TOCAR PARA INICIAR LAS PRUEBAS (AUTO EN %d S)", \
    "TOCAR PARA INICIAR OS TESTES (AUTO EM %d S)", \
    "TOCCA PER AVVIARE I TEST (AUTO TRA %d S)", \
    "DODIRNI ZA POKRETANJE TESTOVA (AUTO ZA %d S)", \
    "ТОРКНІТЬСЯ ДЛЯ ТЕСТІВ (АВТО ЧЕРЕЗ %d С)") \
  X(S_FMT_DIAG_TEST,   "TEST : %s - TOUCHER POUR ANNULER", "TEST: %s - TAP TO CANCEL", \
    "TEST: %s - TIPPEN ZUM ABBRECHEN", \
    "TESCHT: %s - ÀLÀNGE ZUEM ÀBBRECHE", \
    "PRUEBA: %s - TOCAR PARA CANCELAR", \
    "TESTE: %s - TOCAR PARA CANCELAR", \
    "TEST: %s - TOCCA PER ANNULLARE", \
    "TEST: %s - DODIRNI ZA PREKID", \
    "ТЕСТ: %s - ТОРКНІТЬСЯ ДЛЯ СКАСУВАННЯ") \
  X(S_DIAG_TEST_RUNNING, "TEST EN COURS - TOUCHER POUR ANNULER", "TEST RUNNING - TAP TO CANCEL", \
    "TEST LÄUFT - TIPPEN ZUM ABBRECHEN", \
    "TESCHT LAUFT - ÀLÀNGE ZUEM ÀBBRECHE", \
    "PRUEBA EN CURSO - TOCAR PARA CANCELAR", \
    "TESTE EM CURSO - TOCAR PARA CANCELAR", \
    "TEST IN CORSO - TOCCA PER ANNULLARE", \
    "TEST U TIJEKU - DODIRNI ZA PREKID", \
    "ТЕСТ ТРИВАЄ - ТОРКНІТЬСЯ ДЛЯ СКАСУВАННЯ") \
  X(S_DIAG_TEST_PASS,  "TEST TERMINÉ : OK - TOUCHER POUR FERMER", "TEST DONE: OK - TAP TO CLOSE", \
    "TEST FERTIG: OK - TIPPEN ZUM SCHLIESSEN", \
    "TESCHT FERTI: OK - ÀLÀNGE ZUEM ZÜEMACHE", \
    "PRUEBA TERMINADA: OK - TOCAR PARA CERRAR", \
    "TESTE CONCLUÍDO: OK - TOCAR PARA FECHAR", \
    "TEST FINITO: OK - TOCCA PER CHIUDERE", \
    "TEST GOTOV: OK - DODIRNI ZA ZATVARANJE", \
    "ТЕСТ ЗАВЕРШЕНО: OK - ТОРКНІТЬСЯ, ЩОБ ЗАКРИТИ") \
  X(S_DIAG_TEST_WARN,  "TEST TERMINÉ : AVERTISSEMENTS - TOUCHER POUR FERMER", "TEST DONE: WARNINGS - TAP TO CLOSE", \
    "TEST FERTIG: WARNUNGEN - TIPPEN ZUM SCHLIESSEN", \
    "TESCHT FERTI: WÀRNUNGE - ÀLÀNGE ZUEM ZÜEMACHE", \
    "PRUEBA TERMINADA: AVISOS - TOCAR PARA CERRAR", \
    "TESTE CONCLUÍDO: AVISOS - TOCAR PARA FECHAR", \
    "TEST FINITO: AVVISI - TOCCA PER CHIUDERE", \
    "TEST GOTOV: UPOZORENJA - DODIRNI ZA ZATVARANJE", \
    "ТЕСТ ЗАВЕРШЕНО: ПОПЕРЕДЖЕННЯ - ТОРКНІТЬСЯ, ЩОБ ЗАКРИТИ") \
  X(S_DIAG_TEST_FAIL,  "TEST TERMINÉ : ÉCHEC - TOUCHER POUR FERMER", "TEST DONE: FAILED - TAP TO CLOSE", \
    "TEST FERTIG: FEHLGESCHLAGEN - TIPPEN ZUM SCHLIESSEN", \
    "TESCHT FERTI: SCHIEF GÀNGE - ÀLÀNGE ZUEM ZÜEMACHE", \
    "PRUEBA TERMINADA: ERROR - TOCAR PARA CERRAR", \
    "TESTE CONCLUÍDO: FALHA - TOCAR PARA FECHAR", \
    "TEST FINITO: ERRORE - TOCCA PER CHIUDERE", \
    "TEST GOTOV: GREŠKA - DODIRNI ZA ZATVARANJE", \
    "ТЕСТ ЗАВЕРШЕНО: ПОМИЛКА - ТОРКНІТЬСЯ, ЩОБ ЗАКРИТИ")
// clang-format on

// Keys: S_BTN_START, S_STATE_OFF...
enum StrId : uint16_t {
#define I18N_KEY(key, fr, en, de, als, es, pt, it, hr, uk) key,
  I18N_STRINGS(I18N_KEY)
#undef I18N_KEY
  S_COUNT
};

// Languages, in the order of the columns above
enum Lang : uint8_t {
  LANG_FR = 0, LANG_EN = 1, LANG_DE = 2, LANG_ALS = 3, LANG_ES = 4,
  LANG_PT = 5, LANG_IT = 6, LANG_HR = 7, LANG_UK = 8, LANG_COUNT
};

static const char *const I18N_FR[S_COUNT] = {
#define I18N_FR_TEXT(key, fr, en, de, als, es, pt, it, hr, uk) fr,
    I18N_STRINGS(I18N_FR_TEXT)
#undef I18N_FR_TEXT
};
static const char *const I18N_EN[S_COUNT] = {
#define I18N_EN_TEXT(key, fr, en, de, als, es, pt, it, hr, uk) en,
    I18N_STRINGS(I18N_EN_TEXT)
#undef I18N_EN_TEXT
};
static const char *const I18N_DE[S_COUNT] = {
#define I18N_DE_TEXT(key, fr, en, de, als, es, pt, it, hr, uk) de,
    I18N_STRINGS(I18N_DE_TEXT)
#undef I18N_DE_TEXT
};
static const char *const I18N_ALS[S_COUNT] = {
#define I18N_ALS_TEXT(key, fr, en, de, als, es, pt, it, hr, uk) als,
    I18N_STRINGS(I18N_ALS_TEXT)
#undef I18N_ALS_TEXT
};
static const char *const I18N_ES[S_COUNT] = {
#define I18N_ES_TEXT(key, fr, en, de, als, es, pt, it, hr, uk) es,
    I18N_STRINGS(I18N_ES_TEXT)
#undef I18N_ES_TEXT
};
static const char *const I18N_PT[S_COUNT] = {
#define I18N_PT_TEXT(key, fr, en, de, als, es, pt, it, hr, uk) pt,
    I18N_STRINGS(I18N_PT_TEXT)
#undef I18N_PT_TEXT
};
static const char *const I18N_IT[S_COUNT] = {
#define I18N_IT_TEXT(key, fr, en, de, als, es, pt, it, hr, uk) it,
    I18N_STRINGS(I18N_IT_TEXT)
#undef I18N_IT_TEXT
};
static const char *const I18N_HR[S_COUNT] = {
#define I18N_HR_TEXT(key, fr, en, de, als, es, pt, it, hr, uk) hr,
    I18N_STRINGS(I18N_HR_TEXT)
#undef I18N_HR_TEXT
};
static const char *const I18N_UK[S_COUNT] = {
#define I18N_UK_TEXT(key, fr, en, de, als, es, pt, it, hr, uk) uk,
    I18N_STRINGS(I18N_UK_TEXT)
#undef I18N_UK_TEXT
};

static const char *const *const I18N_TABLES[LANG_COUNT] = {I18N_FR, I18N_EN, I18N_DE, I18N_ALS,
                                                          I18N_ES, I18N_PT, I18N_IT, I18N_HR, I18N_UK};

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

// Language names, each in its own language (buttons, Home Assistant select),
// and short codes, in the order of `Lang`
static const char *const LANG_NAMES[LANG_COUNT] = {"Français", "English", "Deutsch", "Elsässisch", "Español",
                                                   "Português", "Italiano", "Hrvatski", "Українська"};
static const char *const LANG_CODES[LANG_COUNT] = {"FR", "EN", "DE", "ALS", "ES", "PT", "IT", "HR", "UK"};

// Date in words, in the order of the language: "Lundi 12 décembre",
// "Montag, 12. Dezember", "Lunes 12 de diciembre", "Понеділок, 12 грудня".
// year < 0: without the year.
static inline void fmt_date(char *b, size_t n, const char *day, int d, const char *month, int year = -1) {
  const char *f, *fy;
  switch (i18n_lang) {
    case LANG_DE: case LANG_ALS: f = "%s, %d. %s";   fy = " %d";    break;
    case LANG_ES:                f = "%s %d de %s";  fy = " de %d"; break;
    case LANG_PT:                f = "%s, %d de %s"; fy = " de %d"; break;
    case LANG_HR:                f = "%s, %d. %s";   fy = " %d.";   break;
    case LANG_UK:                f = "%s, %d %s";    fy = " %d р."; break;
    default:                     f = "%s %d %s";     fy = " %d";    break;   // FR, EN, IT
  }
  int l = snprintf(b, n, f, day, d, month);
  if (year >= 0 && l > 0 && (size_t) l < n) snprintf(b + l, n - l, fy, year);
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
