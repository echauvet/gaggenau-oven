# Four Gaggenau — contrôleur ESPHome + LVGL

Écran tactile de pilotage d'un four **Gaggenau EB 838-120**, sur carte **WT32-SC01 Plus**
(ESP32-S3, écran 3.5" 480×320 ST7796, tactile FT63x6, PSRAM **quad**, haut-parleur, SD, RS-485).
Appareil réseau : `four-g` (`four-g.local`), friendly name « Gaggenau Oven ».

## Façon de travailler (consignes de l'utilisateur)

- **Répondre en français.** Code, ids, variables et commentaires en **anglais US** (depuis le 2026-11-30).
  Textes affichés à l'écran en **français**, noms d'entités Home Assistant en **anglais**.
- Commentaires du YAML soignés et explicites (« c'est pour vous »).
- **Après chaque modification : compiler puis flasher en OTA**, sans attendre qu'on le demande,
  puis valider avec `tests/validate.py` (voir plus bas).
  Faire une sauvegarde de `four.yaml` dans le scratchpad avant une modif importante.
- Ne pas supprimer les venvs Python ni le cache ESPHome (`.esphome/`, `C:\esphb`).
- **Git (depuis le 2026-12-12)** : dépôt public https://github.com/echauvet/gaggenau-oven (licence MIT,
  README en anglais). Branches : **`main`** (par défaut, **protégée** : pas de push direct, pas de
  push forcé, pas de suppression, PR obligatoire, 0 approbation) et **`dev`** (travail).
  - Travailler **sur `dev` uniquement** : commiter les changements validés sur le four (compilés sans
    avertissement, flashés, `validate.py` OK), puis `git push` (origin/dev). Jamais de commit sur `main`.
  - Publication (depuis le 2026-12-13, « prends la main ») : **Claude ouvre et fusionne** la PR
    `dev` → `main` avec `tools/github_pr.py` (`open "Titre" corps.md`, puis `merge N` ; pas de `gh` sur
    le PC, jeton de Git Credential Manager). Seulement un **build de production validé** sur le four
    (le script refuse si `packages:` n'est pas `{}` sur origin/dev) ; corps de PR en anglais.
    Jamais de push direct ni forcé sur `main`, ne pas toucher à sa protection.
  - Identité du dépôt : `user.email` = adresse Gmail de l'utilisateur (config locale du dépôt, déjà
    réglée) ; ne jamais commiter avec l'adresse professionnelle.
  - Jamais de secrets (`secrets.yaml`, ignoré) ; fichiers générés hors suivi (`.gitignore` :
    `/.esphome/`, `flash*`, `__pycache__/`, `*.pyc`). Messages de commit en anglais.
  - Le firmware publié sur `main` est un **build de production** (ligne `instrumentation:` commentée).
- **Seul l'utilisateur décide des broches et du matériel.** Proposer, ne pas câbler/coder sans accord.
- Être économe en tokens quand il le demande.

## Build & flash

ESPHome 2026.12.1 (depuis le 2026-12-18, `pip install` dans le Python du Builder), ESP-IDF 6.1.1, LVGL 9.6 — on réutilise ceux d'ESPHome Builder (ne rien réinstaller) :

```bash
ESPHOME_DATA_DIR='C:\esphb\RjadVoik' ESPHOME_ESP_IDF_PREFIX='C:\esphb\idf' \
  /c/Users/Eric/AppData/Local/io.esphome.builder/python/python.exe -m esphome run four.yaml \
  --device four-g.local --no-logs
```

- **Compiler depuis PowerShell** (variables `$env:ESPHOME_DATA_DIR` / `$env:ESPHOME_ESP_IDF_PREFIX`) : l'installateur
  d'ESP-IDF refuse Git Bash (« MSys/Mingw is not supported ») quand une nouvelle version doit être installée.
  Avertissement connu, hors de notre code : `entity_base.h` `-Wmaybe-uninitialized` (cœur ESPHome 2026.12.1, GCC d'IDF 6).
- **Wi-Fi depuis 2026.12** : liste des réseaux d'ESPHome de taille fixe (`WIFI_NETWORK_COUNT`) ; les 5 places des
  réseaux mémorisés sont réservées par `esphome_ext/captive_portal/__init__.py` (`request_wifi_network_slots(5)`,
  à garder égal à `wifi_ui::MAX`, `static_assert` dans `wifi_ui.h`).
- **Compiler sur `ech-build`** dès qu'elle répond (consigne du 2026-12-30 ; alias SSH, 32 cœurs, 1 min 20 s de zéro) :
  sources envoyées dans `~/esphome-build/src`, `esphome -s repo_dir ~/esphome-build/src compile four.yaml`, puis
  `four-g.bin` rapatrié et flashé d'ici (`esphome upload four.yaml --device four-g.local --file …`). `validate.py` :
  variable `BUILD_INFO` = copie du `build_info_data.cpp` distant. Compilation locale en secours.
  Commande compacte : `bash /c/esphb/tools/oven.sh build|flash|check|ship` (`ship` = version + les trois) ; sur la
  machine, `~/esphome-build/bin/oven-build` compile et lance en parallèle `tests/i18n_check.py --fonts` (colonnes, `%`,
  doublons, largeur des textes dans les 9 langues ; tableau `ROOM` à compléter pour un texte serré).
  **Aperçu des pages sans le four** : `venv/bin/python bin/preview.py SORTIE.png fr,de page_main page_timer …` (dessin
  statique d'après `four.yaml` : mise en page et chevauchements, pas les états dynamiques).
- Par câble : `--device COM4` (UART CH343 sur le connecteur DEBUG). Nécessaire si l'OTA est cassé
  ou pour mettre à jour le bootloader (flash QIO / caches).
- Log de compilation dans `flash.log` ; lancer la compile en arrière-plan.
- Le logger est sur USB Serial JTAG ; UART0 est libre.
- Lecture de l'état en direct : scripts `aioesphomeapi` lancés avec le Python du Builder (`-I`).
- **Piège rollback** : un firmware OTA n'est validé qu'après ~1 min de fonctionnement. Tout redémarrage
  avant (test de coupure, reboot) revient à l'ancien firmware → attendre ~75 s avant de tester.
- **« OTA successful » ne prouve rien** : un firmware qui plante au démarrage est remplacé en
  silence par le précédent. Toujours vérifier après flash que `device_info().compilation_time`
  (API) = `ESPHOME_BUILD_TIME_STR` de `build/four-g/src/esphome/core/build_info_data.cpp`, et
  qu'il le reste ~90 s. Console de boot (panic, backtrace) : USB natif de la carte (COM5 quand
  branché), à capturer pendant l'OTA ; décoder avec `xtensa-esp-elf-addr2line` sur `build/four-g.elf`.
- **RAM interne saturée** (LVGL, Wi-Fi, audio) : `CONFIG_SPIRAM_USE_MALLOC` activé (ESPHome imposait
  CAPS_ALLOC) avec 32 Ko réservés en interne. Le Bluetooth (Bluedroid) plantait au démarrage faute
  de RAM interne → `esp32_ble: enable_on_boot: false`, démarré seulement pour un scan puis arrêté.
  PSRAM = 2 Mo (module N16R2). Depuis 1.1.19 : malloc > 1 Ko en PSRAM (`ALWAYSINTERNAL` 1024),
  tableaux statiques `EXT_RAM_BSS_ATTR` (courbes, erreurs, neige, tampon OTA), 4 tampons RX Wi-Fi
  fixes (`RX_BA_WIN` 8 imposé) → SRAM libre 16,7 → 33,3 Ko (plus grand bloc 8,5 → 19 Ko), sonde
  BLE active. 1.1.20 : `ESP_WIFI_IRAM_OPT` / `RX_IRAM_OPT` coupés, pile mDNS en PSRAM, carillon /
  clic / tampons des lambdas en PSRAM → **62 Ko libres**. Restent en SRAM : objets ESPHome
  (`*_pstorage`, 21,5 Ko, ISR → ne pas déplacer), pile loop 8 Ko, `lv_global`, et très
  le tampon de dessin LVGL (interne) : passé de 25 % (77 Ko) à **12,5 %** (38 Ko) en 1.1.23 →
  **100 Ko libres** ; fluidité validée par l'utilisateur le 2026-12-02, on garde 12,5 %. Contrôleur BT en
  flash déconseillé (BLE perturbé pendant les effacements flash). Toute donnée historisée → PSRAM.
  Capteurs HA diagnostic « Free internal RAM », « Largest internal RAM block », « Free PSRAM »
  (= instrumentation). **Interrupteur unique de toute l'instrumentation** : ligne
  `instrumentation: !include instrumentation.yaml` de `packages:` en tête de `four.yaml` (entités HA
  de diagnostic + `-DFW_INSTRUMENTED=1` ; défaut 0 dans `instrumentation.h`). Capteur HA
  « CPU per task » : `[page]`, % par tâche, LVGL, kpx/s, rectangles les plus redessinés.
  Mesures et pilotage de l'écran **sans entité HA** (l'utilisateur ne veut pas alourdir HA) : actions
  API `diag_stats` (JSON : page, CPU par tâche, profil LVGL via `lv_prof_hooks.h`, temps par objet,
  RAM, `draw` = temps des tâches de dessin par nature : remplissage, texte, retours à la ligne,
  glyphes, fusion…, via `-Wl,--wrap` et `draw_prof.h`) et `diag_ui` (`page` / `scroll`). **Après chaque flash : lancer `tests/validate.py`** (Python du
  Builder, `-I`) : firmware/rollback, santé, entités, toutes les pages ouvertes et défilées, actions
  réversibles sans toucher à la cuisson (langue, thème, neige, transitions), journal ; compare à
  `perf_baseline.json` (`--save-baseline` pour la mettre à jour, `--no-wait`, `--quick`).
  **Réglages de compilation regroupés en tête de `four.yaml`** (substitutions `boot_splash`,
  `lvgl_frame_ms`, `lvgl_buffer`, `log_level`, ligne `instrumentation`, `lvgl_dual_core`).
  **`esphome_ext/font`** = copie locale du composant font d'ESPHome 2026.11.1 sans le cache d'une
  lettre (`last_letter_`/`last_data_`), qui n'est pas sûr à 2 tâches de dessin (lettres tronquées,
  chiffres qui clignotent) : **à revérifier à chaque mise à jour d'ESPHome**.
  Glissements par photo (`fast_slide.h`, réglage `fast_slide`) : `-Wl,--wrap=lv_screen_load_anim`,
  2 snapshots 480×320 RGB565 en PSRAM puis écran temporaire ; ~150–200 ms de calcul au départ du
  glissement (2 rendus complets). Pages « affichées » : `screen_shown()` (et pas `lv_screen_active()`).
  Fondus = rétroéclairage (`bl_fade.h`, via le wrapper de `fast_slide.h` + fin du splash) ; veille
  et réveil en fondu (`exit_sleep` : `bl_fade::restore_to(bright_before)`).
  **Page `page_settime`** (« Date et heure » : cinq rouleaux jour, mois, année, heure, minute (`settime_rolled`, 1.3.0) + date en toutes lettres ;
  aussi par la tuile « Date et heure » du menu Réglages, `settime_open_menu`, bouton ANNULER, pas de fermeture à la synchro
  NTP) : ouverte `settime_delay_s` (45 s) après le boot si pas de NTP (`ntp_ok`), se ferme à la
  synchro NTP ; heure proposée = `last_epoch` (mémorisé toutes les 10 min + à l'arrêt) + uptime ;
  VALIDER → `settimeofday` (date de `last_epoch`, sinon date de compilation).
  **Démarrage** : le splash reste affiché (étape en cours : recherche / connexion Wi-Fi « réseau »,
  synchro de l'heure) jusqu'au NTP, Wi-Fi coupé ou `settime_delay_s` (45 s) ; sans heure, la page
  d'heure remplace l'écran principal (`splash::on_end_`, `fast_slide::redirect_` : **jamais
  l'écran principal tant que l'heure est inconnue**). PLUS TARD → splash figé « Heure non
  définie » (`splash::show_idle`), un appui → page d'heure ; NTP → tout se referme.
  Durées des fondus (`fade_ms`, `slide_ms`, `fade_sleep_in_ms`, `fade_sleep_out_ms`,
  `fade_settime_ms`) en tête de `four.yaml`. Ne jamais toucher `i18n_lang` avant `set_language`
  (sinon les pages ne sont pas traduites) ; les placeholders ne sont pas relabellisés.
  Capture d'écran : `diag_ui shot` (image compressée par plages de couleur, réponses API ≤ ~5 Ko ; noms Wi-Fi, IP et MAC
  remplacés par des exemples : dépôt public), `tests/screenshots.py`. Clavier LVGL aligné en bas par défaut → `align: TOP_LEFT`.
  Lancement des tests : `validate.py` affiche d'abord une pastille bleue « toucher pour lancer » (`diag_ui arm`),
  départ à l'appui ou seul après 60 s (`START_AFTER_S`).
  **Menu Réglages** (`page_settings_menu`, 1.1.80) : balayage depuis l'écran principal → grille de 8
  tuiles (Écran, Son, Thème, Date et heure, Sonde, Wi-Fi, Puissance, Infos), icônes Montserrat 28 couleur d'accent,
  ligne d'état sous chaque tuile (`menu_refresh`, 1/s), fondu `fade_ms` vers la page ; les pages
  gardent onglets et balayages, leur flèche retour (et balayage droite de Écran) revient au menu ;
  Wi-Fi / sonde ouverts depuis le menu y reviennent (`sub_return`, script `close_hub`).
  1.1.85+ : plus d'onglets en haut des pages (titre = nom de la page, bouton « page suivante › » à
  droite, largeur auto), ordre Écran → Son → Thème → Four → Wi-Fi → Sonde BT → Infos (balayage
  gauche = suivante, droite = retour au menu ; scripts `next_to_wifi/probe/info`). Icônes de la
  barre du haut (réglages, HA, BT, Wi-Fi, heure) → menu (`open_menu`). Menu sans toucher
  `menu_idle_s` (10 s) → écran principal en fondu `fade_menu_idle_ms`.
  **Batterie K1 lissée** (`ble_scan.h`, `level_filter_`) : lectures aberrantes écartées (médiane de 15),
  moyennes par minute, médiane de 10 minutes (`level_peak`), moyenne exponentielle 20 min (`level_smooth`) ;
  médiane ≥ +0,10 V sur 10 lectures = recharge. **Retour du chargeur** (trou ≥ 30 s, la sonde est
  déconnectée pendant la charge) : 10 min de détente (`RELAX_S`, tension gonflée +0,05 V retombée en
  ~3 min, mesuré le 2026-12-08) pendant lesquelles rien ne bouge, puis recharge jugée sur la tension
  reposée. **Rien publié avant 10 trames** (`READY_FRAMES`). % affiché/HA = `pct_update_()` : % de la
  tension lissée, jamais en hausse (sauf recharge), baisse ≤ 0,25 %/min. (% envoyé par un appareil :
  `level_filter_adv_`, max par minute → 3ᵉ plus haute des 10.)
  **Page Wi-Fi** (`wifi_ui.h`, `page_wifi` + `page_wifi_pass`, ouverte par l'icône Wi-Fi de la barre
  du haut) : scan, jusqu'à 5 réseaux mémorisés (`oven_wifi_v1`) + celui de `secrets.yaml` (non
  oubliable), liste ESPHome réallouée au boot (accès membre privé `sta_`), `fast_connect: false`.
  « SE DÉCONNECTER » = Wi-Fi coupé **mémorisé au redémarrage** (plus d'OTA ni d'API : réactiver
  à l'écran ou flasher par câble). Clavier AZERTY (`wifi_ui::azerty`).
  Son du splash synthétisé dans une tâche sur le cœur 0 (`splash_snd`), paramètres lents à 2 ms.
  Neige : rotations pré-calculées (12 images par cristal, `gen_icons.py`), déplacement seulement si
  le pixel change ; textes clignotants par fondu de couleur (`text_blink`, glyphes opaques).
  LVGL : dessin sur 2 cœurs (`esphome_ext/lvgl_dual_core`, retirer `lvgl_dual_core:` pour revenir),
  30 images/s (`LVGL_FRAME_MS` 33, `anim_step.h`), courbes d'Infos tracées directement (`chart_raster.h`, sans tâches LVGL : 118–531 ms de blocage → ≤ 15 ms) dans des canvas RGB565 opaques.
  Clignotements lissés (`anim_step.h`, `opa_step()`, `text_opa`, grille de 40 ms partagée) : un fondu continu redessine
  à chaque image (~70/s) — mesuré 40 % du cœur 1 sur l'écran principal. Infos : tableau « CPU par tâche »
  (`task_stats` dans `sysinfo.h`, compteurs FreeRTOS sur 2 s, loopTask scindé en temps de
  rafraîchissement LVGL — `LV_EVENT_REFR_START/READY` — et reste d'ESPHome) ; aussi instrumentation.
- **Gros doigts, doigts secs, utilisateurs non initiés** (2026-12-30) : `firmware/ui/touch_assist.h` (perte de
  signal < 50 ms ignorée, 20 px de glissement avant un défilement ; clic sonore aligné, `tap_up_ms`). Ordre des pages :
  Écran → Son → Thème → Sonde → Wi-Fi → Puissance → Infos (techniques en dernier ; remplace les ordres cités plus haut).
  Auto-réglage PID : ouvert depuis Puissance ; son icône n'apparaît sur l'écran principal que pendant un essai ou
  avec un rapport non lu. Écran principal (`mode_icons.h`) : jauge de 176 px à gauche (degrés en grand, dixième en petit), état dessous, icônes Wi-Fi / HA du haut seulement si la liaison est perdue ; ventilateur sans cadre (tourne toujours, non coupable sur ce modèle), puis Circulaire / Sole / Grill sélectionnables, circulaire choisie = tourne avec le ventilateur (orange seulement quand sa résistance chauffe), sole et grill animés quand ils chauffent (script `element_set`, toujours au moins un mode : `elements_sync` remet l'air pulsé). Réglages Écran / Son / Puissance : boutons − / + (`level_step`), pas de curseurs. Pas de jargon hors
  d'Infos, « Données reçues » et Puissance (dBm, IP, MAC, trames). Bouton d'Infos « JOURNAL », rouge
  « DERNIÈRES ERREURS » seulement s'il y a une vraie erreur (`errors_any()`).
- **Tout test automatique qui pilote l'écran se voit et s'annule** (consigne du 2026-12-30) : gros bouton
  « DO NOT DISTURB » (`diag_pill.h`) avant de commencer, puis 1 s avant chaque test avec sa nature ; **rien sur l'écran** pendant
  les glissements, mesures et captures (il fausse les mesures). Un toucher n'importe où annule, et un bouclier
  invisible empêche ce toucher d'atteindre le four. Scripts : `wait_start` + `announce` + `capture` de
  `tests/screenshots.py`. Test fou : **3 min** (consigne), `--stress N` pour plus long ;
  `validate.py --seed N` rejoue la même séquence.
- **`reboot_keep.h`** : courbes d'Infos + journal d'erreurs sauvés dans `on_shutdown` (OTA, REDÉMARRER) et toutes les `snapshot_period_s` en cuisson,
  horodatés NTP (`oven_rebootkeep_v1`) ; journal remis au boot, courbes à la synchro NTP avec le trou
  du redémarrage (abandonnées au-delà de 10 min). Coupure hors cuisson : courbes trop vieilles, abandonnées.
- Bouton HA diagnostic **« Simulate power loss »** (RTC_NOINIT, `resume.h`) pour tester la reprise.
- Heredocs Bash : ils abîment antislashs et guillemets → écrire les scripts de patch Python avec Write.

## Stabilité, mémoire, chaleur (1.2.53–1.2.63, 2026-12-15)

- **Priorité de l'utilisateur : stabilité sur des années > fluidité/réactivité > performance brute.** Le four
  peut monter à **60 °C ambiants**.
- **`firmware/core/mem_guard.h`** (aussi en production) : allocations facultatives (images des rappels, image
  des glissements) via `psram_room()` = 512 Ko de PSRAM gardés libres, refus journalisé ; `check()` toutes
  les 5 s : RAM interne basse < 12 Ko libres ou bloc < 6 Ko, PSRAM < 384 Ko → erreur dans le journal d'Infos ;
  critique (< 8 Ko ou bloc < 3 Ko) pendant `mem_restart_after_s` (300 s) four à l'arrêt → redémarrage propre.
  Repères mesurés : ~57 Ko libres en marche, **16–22 Ko au démarrage** (Wi-Fi + BLE + son du splash : pile
  et DMA I2S du haut-parleur ~14 Ko, internes par nature). Toute nouvelle allocation dynamique passe par mem_guard.
- Température de la puce : `chip_temp` (`internal_temperature`, interne, pas d'entité HA), erreur au-delà
  de `chip_hot_c` (85 °C). ~40 °C mesurés à 20 °C ambiants.
- `bl_fade::take_lit_level()` : la fin du splash ne revient jamais au noir d'un autre fondu (écran resté noir
  en 1.2.61) ; `take_level()` garde DARK pour le cas « déjà sombre » de `fast_slide.h` (démarrage).
- Fluidité : `lvgl_tiles: "1"` (1 tuile par bande, −20 à −30 % sur l'image la plus longue) ; SIMD : seule la
  variante PIE pour les masques de 32 px et plus (`lv_simd_mask.c`, bit-exacte ; 6 variantes mesurées, pas de gain
  réel sur les glyphes) ; page Sonde : en-tête fixe, contenu dans `pr_scroll` ; courbes d'Infos simplifiées
  (`g_simplify`, segments alignés fusionnés : la courbe de température bloquait la boucle ~100 ms).
- Instrumentation : `diag_stats` `blocks` (blocages > 50 ms par composant ; un intervalle = son adresse →
  `nm four-g.elf`, `interval__interval_intervaltrigger_id_N__pstorage`), `sram_min`/`psram_min`, `chip_c`,
  `charts` ; `diag_ui` `memwatch start|stop` (minimum local), `tiles N`, `frame N`, `blendprof`.
  `validate.py` : pastille masquée pendant toutes les mesures (consigne), splash mesuré sur sa partie animée
  (0,3–2,8 s), minimums de RAM vérifiés.

## Production (1.1.132, 2026-12-03)

- **Build de production** = ligne `instrumentation:` commentée sous `packages:` (`{}` à la place) en tête de
  `four.yaml` : plus de services API de test (diag_stats/diag_ui), ni profilage, ni capture BLE, ni bouton
  « Simulate power loss » (déplacé dans `instrumentation.yaml`), ni tableau CPU par tâche (`#if
  FW_INSTRUMENTED`). `validate.py` en production : santé + journal seulement (pas de pages ni d'actions).
  Pour une validation complète : réactiver la ligne, flasher, `validate.py`, puis la recommenter.
- **Réglages en tête de `four.yaml`** (substitutions) : consigne min/max, marge de préchauffe, armement de
  l'autotune, seuil « four chaud », modèle thermique (J/°C, W/°C), reprise après coupure (fenêtre,
  rattrapage), période du snapshot, veille, fermeture des pages alerte/autotune, délai d'écoute BLE,
  rotation des sondes.
- Revue de code complète (4 relectures) : Wi-Fi (liste mémorisée abîmée en choisissant le réseau du
  firmware), fin de glissement périmée (`fast_slide::gen_`), splash idle, neige (flottant), fuites
  (préférences BLE recréées, lignes de listes bornées : BLE 20, Wi-Fi 12), débordements 49 j, usure flash
  (« Heating energy » sans restore, snapshot 60 s en cuisson / 300 s à chaud), scripts relancés.

## Depuis 1.1.133 (2026-12-04/06)

- **Plus de réseau Wi-Fi dans `four.yaml`** : réseaux mémorisés (`wifi_ui.h`, `oven_wifi_v1`, 5 max), page
  Wi-Fi ou **portail captif** « GAGGENAU OVEN XXXX » (XXXX = 2 derniers octets de la MAC Wi-Fi, réglé dans
  le `on_boot` 370 ; point d'accès ouvert quand aucun réseau connu n'est à
  portée). Portail = copie locale `esphome_ext/captive_portal` (page `www/index.html` → `make_index.py` →
  `captive_index.h`, style du splash, FR/EN selon le téléphone) ; le réseau choisi passe par
  `captive_portal::on_save_` → `wifi_ui::connect`. À revérifier à chaque mise à jour d'ESPHome.
- **Langue proposée** au premier boot / après réinitialisation (`page_lang`, global `lang_ask` : 1 demander,
  0 choisi, 2 indécis → décidé au boot par `last_epoch`). Script `first_page` (page d'heure ou principale).
- **Bouton REDÉMARRER** dans Infos (2 appuis, `reboot_press`).
- **Splash** : icônes Wi-Fi / horloge animées pendant l'attente (`boot_step_`), pochoirs comme le logo
  (`gen_splash_icons.py` → `icons/wifi_stencil.png`, `clock_stencil.png`), **un seul reflet pour tout
  l'écran** (`sweep_cb_`, coordonnées écran), toutes les 4 s pendant l'attente ; apparition par voile noir
  (pas d'opacité d'objet : faisait apparaître la plaque en carré). Test : `diag_ui splash_step 1|2|0`.
- Écran principal : batterie < `bat_blink_pct` clignote en douceur ; police `probe_15` ; ambiance sans
  libellé ; zone tactile = toute la largeur sous jauge/minuteur (`main_probe_band`).
- **Correctif veille** : au boot `sleeping` restait vrai → plus jamais de veille avant une cuisson.
- **Flash sans vérifier l'état du four** (consigne du 2026-12-08, remplace « jamais pendant une
  cuisson ») : le firmware reprend la cuisson au redémarrage (instantané horodaté NTP, `resume.h`).
  Garder cet horodatage si on touche à la reprise.

## Organisation du projet (2026-12-12)

```
four.yaml               config ESPHome principale (réglages de compilation en tête)
instrumentation.yaml    package de diagnostic (ligne `instrumentation:` de `packages:`)
secrets.yaml            hors dépôt
firmware/               en-têtes C++ inclus par four.yaml (`includes:`), par domaine
  core/                 i18n.h (textes, 9 langues), changelog.h, instrumentation.h, early_boot.h,
                        oven_name.h, sysinfo.h, errors.h, mem_guard.h, lv_prof_hooks.h, draw_prof.h
  oven/                 resume.h, reboot_keep.h, pid_autotune.h, energy.h, charts.h, chart_raster.h
  bt/                   ble_scan.h (sondes, batterie, apprentissage), ble_link.h (connexions),
                        tip_filter.h (hausse de pointe ≥ 4 °C en moins de 60 s : lectures ignorées 4 min),
                        oui.h + oui_table.h (fabricant d'après la MAC)
  ui/                   fast_slide.h, anim_step.h (label_set, opa_step), bl_fade.h, gestures.h,
                        splash.h, ota_view.h, perf_overlay.h, snow.h, wifi_ui.h, diag_pill.h, order_toast.h,
                        reminders.h, touch_assist.h, mode_icons.h
  audio/                beep.h, click.h, chime.h (inutilisé)
esphome_ext/            copies locales de composants ESPHome (font, captive_portal, lvgl_dual_core)
components/             lvgl_simd_esp32s3 (dessin SIMD)
icons/                  images (générées par tools/gen_*.py)
tools/                  bump_version.py, github_pr.py, gen_icons / gen_logo / gen_menu_icons / gen_splash_icons,
                        gen_chime, gen_oui, gen_wiring (chemins relatifs à la racine du dépôt)
tests/                  validate.py (+ perf_baseline.json), screenshots.py (captures, toutes langues),
                        mcp_smoke.py (serveur MCP en lecture seule), i18n_check.py, ui_check.py (pages, tailles des boutons,
                        guide), ble_fuzz.py + host/ (décodeurs Bluetooth bombardés de trames abîmées ; sur ech-build :
                        `PYTHONPATH=~/hosttools/zig CXX="…/venv/bin/python -m ziglang c++"`)
                        test_mcp_safety.py, test_tip_filter.py (unittest, sans le four), portal_shots.py (captures du
                        portail captif pour le README et le guide, playwright, sans le four)
mcp/                    serveur MCP (pilotage par IA) ; déclaré à la racine pour Claude (.mcp.json), Gemini (.gemini/), Mistral (.vibe/) :
                        les trois à changer ensemble ; arguments des outils en types simples, sans null (`_optional`)
docs/                   images du README ; home-assistant/ (script d'arrêt et phrases vocales) ; user-guide/ = guide PDF 9 langues (textes `guide_text.py`,
                        `gen_user_guide.py` reportlab + pikepdf, captures `screenshots/`, voir son README)
```

- ESPHome copie les `includes:` **à plat** dans `src/` : les en-têtes s'incluent entre eux par leur seul
  nom (`#include "i18n.h"`), quel que soit leur dossier. Nouvel en-tête : le ranger dans le bon dossier
  et l'ajouter à `includes:` (l'ordre compte : `i18n.h` d'abord).
- Commandes depuis la racine : `python tools/bump_version.py`, Python du Builder `-I tests/validate.py`,
  `tests/screenshots.py OUT [fr en ...] [--pages probe,alarm]` (build instrumenté), `tests/mcp_smoke.py`.
  Guide : après de nouvelles captures dans `docs/user-guide/screenshots`, `gen_user_guide.py` avec
  `C:\esphb\tools\pdfvenv\Scripts\python.exe` (reportlab, pikepdf ; métadonnées
  ENENSYS imposées par l'organisation, réécriture qpdf ; sections typées, étapes / repères / dépannage et renvois cliquables : `SECTIONS`, `MARKS`, `LABEL_LINKS`,
  `TITLE_LINKS` ; environ 14 pages par langue ; ton serein et soutenu : consignes de sécurité obligatoires gardées, aucun autre avertissement (consigne du 2026-12-31) ; tableau de cuisson : valeurs `CHART` communes, noms des plats par langue ; coordonnées de l'éditeur : `PUBLISHER` de `guide_text.py`, vide = pointillés, dépôt public ;
  couverture : `gen_cover.py` → `cover.jpg` (photos du four de l'utilisateur redressées, sans logo ni horloge : `front.webp` fermé, `inside.webp` ouvert ; écran `en_main.png` derrière la vitre de 3 mm ; rôti `roast.webp` = photo du domaine public) ; vues éclatées seulement dans l'annexe finale, en anglais, français et allemand (`ORDER`), dans l'ordre du démontage : `appendix.py` (`VIEWS` = pages, `TILES` = visserie, `PARTS_LIST` = noms dans les 3 langues, `MARKS` = étiquettes, chacune liée à sa ligne de la liste des pièces, qui renvoie à la vue ; dessins vectoriels `exploded.py` ; images `exploded_*.jpg`, rendus du modèle 3D de l'utilisateur — artifact claude.ai « EB838 – vue éclatée surisolation » — sans copier les plans Gaggenau ; repères et liste des pièces) ;
  petit écran « touché avant » au-dessus des captures : `TOUCHED` / `MENU_TILES`, à revoir si un bouton bouge ; `ui_check.py` ensuite ; un même mot pour une même chose à l'écran et dans le guide ;
  « REFROIDISSEMENT jusqu'à moins de 50 °C » = `hot_c` de `four.yaml`, à changer ensemble dans les 9 langues). Fichiers du dépôt en **LF** : écrire les patchs avec
  `read_bytes`/`write_bytes` (`write_text` sous Windows passe en CRLF).

## Règles de code (consigne de l'utilisateur, 2026-12-12)

- **Propre, lisible et maintenable**, tout en visant **l'optimisation et la performance au maximum**
  (RAM interne, CPU des 2 cœurs, redessins LVGL, taille du firmware).
- Libellés LVGL : **`label_set(obj, txt)`** (anim_step.h) plutôt que `lv_label_set_text` : n'écrit que
  si le texte change (sinon remesure, redessin et remise en page inutiles à chaque rafraîchissement).
- Polices : n'ajouter que les **caractères réellement utilisés** (calculés depuis `i18n.h`), jamais
  d'alphabet complet.
- Pas de long libellé multiligne dans une zone qui défile : le découper (un libellé par paragraphe).
- Données historisées → PSRAM ; pas de gros tampon sur la pile de la boucle (cf. plantage 1.2.22).
- Commentaires en anglais US, explicites ; pas de code mort.

## Fichiers (détails)

- `four.yaml` (~12 000 lignes) : config principale.
- `firmware/core/i18n.h` : **tous les textes affichés** (table X-macro, une colonne par langue, accès `tr(S_KEY)`).
  Tout nouveau texte d'écran va dans cette table, jamais en dur. En YAML : `text: !lambda "return std::string(tr(S_KEY));"`.
  Hors table : logs, entités HA (anglais), nombres, icônes. **9 langues** (2026-12-12) : français, anglais,
  allemand, alsacien (Bas-Rhin, à relire par un locuteur), espagnol, portugais (Portugal), italien, croate,
  ukrainien. Mois croates et ukrainiens au génitif (dates seulement). Dates dans l'ordre de chaque langue :
  `fmt_date()` ; noms/codes des langues : `LANG_NAMES` / `LANG_CODES`. Choix : page `page_lang` (grille 3×3,
  au premier démarrage, ou par le bouton de langue de Réglages > Écran → retour aux réglages,
  `lang_from_settings`), select HA « Display language ». Changement à chaud par `set_language`
  (`i18n_relabel` sur toutes les pages + relance des scripts d'affichage). Tout nouveau texte : toutes les
  colonnes, mêmes `%` dans le même ordre, textes uniques par colonne ; vérifier à l'écran
  (`tests/screenshots.py`) : l'allemand, le croate et l'ukrainien sont les plus longs. Clavier AZERTY en
  français / alsacien, QWERTY sinon. Toute nouvelle page LVGL doit être ajoutée à `pages[]` de `set_language`.
- En-têtes : `beep.h` (son de fin de préchauffage « bip biiiiip » 2 kHz, synthétisé),
  `chime.h` (ancien carillon, gardé mais inutilisé), `click.h` (clic clavier
  haptique), `energy.h` (kWh par cycle + total), `errors.h`,
  `gestures.h` (swipes), `charts.h` (courbe temp/consigne), `sysinfo.h`, `snow.h` (flocons en
  refroidissement), `pid_autotune.h`, `resume.h` (reprise après coupure), `ota_view.h` (écran de
  progression OTA, redessiné à chaque rapport de progression ; plus de tâche dédiée).
- `early_boot.h` : constructeur global (avant `app_main`) qui force à 0 les lignes I2S (35/36/37,
  souffle de l'ampli) et le rétroéclairage (45). Rétroéclairage `ALWAYS_OFF`, allumé par le
  `on_boot` priorité 370 (juste après LVGL) une fois une image noire propre envoyée à l'écran.
  Heure au plus vite : `fast_connect`, `LWIP_SNTP_STARTUP_DELAY` coupé (attente aléatoire 0–5 s),
  `DHCP_RESTORE_LAST_IP`. Pas de RTC sur la carte : l'heure ne survit qu'aux redémarrages logiciels.
- `splash.h` : animation de démarrage 5 s (logo Gaggenau révélé, reflet acier sur les lettres,
  « DEPUIS 1683 », version en bas à droite) + son synthétisé (souffle, accord, scintillement,
  volume « carillon »), sur la couche top LVGL. **Désactivable : `BOOT_SPLASH_ENABLED 0`** en tête
  de `splash.h` (le « toc » de démarrage revient). Script `play_splash`, image `ic_logo_stencil`.
- `tools/gen_oui.py manuf company_identifiers.yaml` → `firmware/bt/oui_table.h` (fabricant d'après la MAC,
  registre IEEE via `manuf` de Wireshark ; blocs de 512 en deflate brut, 282 Ko) ; `oui.h` : recherche,
  bloc décompressé par le tinfl de la ROM en PSRAM, cache 8. Adresses BLE aléatoires : pas de fabricant.
- **MCP** (`mcp/oven_mcp.py`) : déclaré dans `.mcp.json` → outils `mcp__gaggenau-oven__*` directement
  dans Claude Code (dépendances : `pip install --user -r mcp/requirements.txt` pour le `python` système).
  Ne jamais démarrer le four ni changer un réglage pour un test : lecture seule (`tests/mcp_smoke.py`).

## Points techniques à connaître

- Ids clés : `heating`, `reached`, `setpoint`, `oven_temp`, `temp_sim`, `relay_convection`, `relay_grill`,
  `relay_bottom`, `p_convection`, `p_grill`, `p_bottom`, `p_total` ; scripts `update_relays`,
  `update_state`, `start_oven`, `stop_oven` ; pages `page_main`, `page_settings`, `page_autotune`,
  `page_alert`, `page_info`, `page_ota`.
- `clock` est un id réservé par ESPHome → l'heure SNTP est `sntp_time`.
- Persistance : globals `restore_value` + `flash_commit` (le `sync()` n'est effectif qu'après la boucle
  des globals, d'où un délai de 1 s). Préférences custom à clés explicites : `oven_resume_v1`,
  `oven_energy_v1`, `oven_autotune_v1`. Écriture flash toutes les 5 s.
- PID `regulator` : gains de base mis à l'échelle par `pid_p_ref / p_tot` ; intégrale max adaptative ;
  modulation à durée minimale de relais (réglable 2–10 s). Autotune ESPHome (méthode relais) via
  l'idiome d'accès au membre privé dans `pid_autotune.h`, gains ZN → règle « no overshoot » ; l'essai
  s'« arme » (pleine puissance) jusqu'à consigne − 5 °C ; gains mémorisés, autotune repris après reboot.
- Reprise de cuisson après coupure < 10 min, une fois le NTP acquis ; repasse en préchauffage si
  temp < consigne − 3 °C. Hausse de consigne en cuisson → retour en préchauffage, minuteur continue.
- Le thermostat d'origine du four reste **en série et maître** : détection « chauffe bloquée » avec icône
  d'alerte et page qui se ferme seule après 10 s.
- Polices Roboto, chiffres tabulaires, zéro non barré, bpp 8 ; températures au dixième avec un point.

## Matériel

- Connecteur EXT (brochage de la documentation, choisi par l'utilisateur) :
  `1 +5V | 2 GND | 3 IO10 | 4 IO11 | 5 IO12 | 6 IO13 | 7 IO14 | 8 IO21`.
- Résistances : chaleur pulsée 2200 W (CH1, sélectionnable depuis 1.2.102 : `convection`) ; résistance amovible 2500 W (pos. 139), en sole **ou** en grill ; circulaire + sole ou + grill sélectionnables ensemble et chauffant ensemble, **sans limite de puissance** (4700 W ; décision de l'utilisateur du 2026-12-31)
  (exclusifs, même relais CH2). Sole et grill : même résistance, même puissance. Ventilateur hors relais (pulse et refroidit les parois).
- Relais : module 2 voies, IN1 sur **IO11** (CH1) câblé ; **IN2/IO21 pas encore câblé** (8ᵉ fil manquant).
  `relays_installed = true`. Relais réels autorisés même avec sonde émulée (thermostat maître) ;
  seule une sonde *réelle* en défaut coupe la chauffe.
- Sonde : **PT100 3 fils** confirmée (108 Ω). MAX31865 (clone violet, Rref 430 Ω, 50 Hz) sur bus
  `probe_spi` : CS IO10, CLK IO12, SDI IO13, SDO IO14 ; plage valide −20…330 °C. Firmware prêt
  (`probe_installed = true`) mais **module pas encore relié** ; vérifier les ponts 3 fils
  (« 2/3 Wire » fermé, « 2-4 » coupé, « 3-4 » soudé). Revêtement du câble à vérifier (PTFE ok, pas PVC).
- `real_mode` et `probe_real_selected` (Infos) sont mémorisés.
- **N'importe quelle sonde BLE** (1.1.117+) : services standard (0x2A1C Health Thermometer, 0x2A6E/0x2A6F
  Environmental Sensing, 0x2A19 batterie) ; sinon **apprentissage** (`ble_learn`, ble_scan.h) : toutes les
  notifs / lectures / annonces de l'appareil, champs « température » trouvés seuls, figés après 30 trames
  et mémorisés par MAC (`oven_blelearn_v3_<mac>`, températures + batterie : octet % ou mV 16 bits). Simulation des cas : `learn_sim.py` (scratchpad).
  Limites : champs big-endian collés, chauffe parfaitement linéaire à l'appairage, appareils à
  authentification (iGrill) ou commande d'ouverture propriétaire (ThermoPro).
- **Alarme de pointe** (1.1.124+) par appareil, stockée par MAC (`oven_blealarm_v3_<mac>`) : deux bornes
  optionnelles « pas en dessous de » / « pas au-dessus de » ; **armée seulement une fois la pointe entrée
  dans la plage** (marge 2 °C, moins si plage étroite), déclenche à la sortie (message sur la couche top,
  toucher n'importe où = arrêt, sonnerie répétée, réveil de l'écran, pas de veille). **Ne touche jamais
  au four.** Réglage : appui sur la grande température de pointe (page sonde, panneau `pr_alarm_panel`).
  Tendance °C/min (régression 3 min, `Probe::rate`) → temps estimé jusqu'à la borne (ligne du bas de
  la carte). Test d'écran : `diag_ui alarm <slot>`.
- **Son du splash** : volume propre (global `volume_splash`, page Son « Démarrage », 1re valeur =
  substitution `splash_volume`) ; l'accord **résonne tant que le Wi-Fi n'est pas connecté**
  (`splash::sound_hold_`, mis à jour dans le wait_until de `play_splash`), fondu 1,5 s, 60 s max.
- **Appareils connectés : `ble_link.h`** (1.1.108) : un `ProbeLink` (BLEClientNode) par slot, protocole
  trouvé d'après les services : K1 (FFF0/FFF1), iBBQ (FFF4+FFF5 **et** nom iBBQ/IBT/Inkbird : login FFF2,
  temps réel, batterie), MEATER (service a75cc7fc). Plus de capteurs `ble_client` YAML. Annonces BBQ :
  iBBQ (données fabricant 0x0000 + MAC) et Combustion Inc (0x09C7). `Probe::caps` = sens des 2 valeurs
  (pointe/ambiance, temp/humidité, temp/sol, voie 1/2), `pct_direct` = batterie en %. Barre d'état :
  points sous l'icône BT (1 par appareil connecté, dès 2). Ligne sous la jauge : police `probe_16`.
- **3 appareils Bluetooth** (1.1.101+, N_PROBES 3, probe_client3, Probe 3 …). Résultats (historique,
  état, type, alarme, apprentissage) **stockés par MAC** (`mac_key_`), gardés quand l'appareil change
  de slot (1.2.10), effacés seulement par OUBLIER. Autonomie (1.2.10) : échantillon de tension lissée
  toutes les 5 min de temps connecté (`oven_blelife_v6`, 72 max), régression sur 6 h ; affichée tout de suite (pente de référence 41 h, la pente mesurée prend le relais en 2 h). **Capteurs passifs** (`ble_adv::decode` : BTHome v1/v2, pvvx, ATC1441,
  MiBeacon non chiffré) détectés seuls → slot ADV (pas de connexion, température/humidité).
  « Cellier » A4:C1:38:32:3A:CC = LYWSD03MMC pvvx en BTHome v1. Seuil hors ligne réglable (Info,
  `probe_timeout_s` 10 s–5 min). Ligne unique sous la jauge, défilement vertical toutes les 5 s
  (`main_probe_box`). Dernier % connu affiché dès le retour. Liste de scan : appareils nommés.
  **`changelog.h`** : nouveautés en anglais en bas d'Infos, **à mettre à jour à chaque version**, nouvelles entrées d'une ligne (~60 caractères), 10 affichées puis bouton TOUT VOIR ;
  une chaîne par entrée (`FW_CHANGES[]`), un libellé chacune (`changes_show`) : un seul long libellé
  faisait recalculer ses retours à la ligne depuis le début à chaque image (70 % d'un cœur au défilement).
- **2 sondes Bluetooth max** (1.1.94+) : `ble_probe::P[2]` (struct `Probe`, ble_scan.h), clients
  `probe_client` / `probe_client2`, `max_connections: 2`. Slot 1 garde les clés d'origine
  (`oven_bleprobe_v1`), slot 2 : `oven_bleprobe2_v1`. Page sonde : pastilles « BT 1 / BT 2 » en tête
  (`ble_probe::sel` = slot affiché et associé). Écran principal : 2 lignes empilées (y 190/216) si
  les 2 sont connectées. Entités HA « Probe 2 … ». **Identité = MAC** (noms non uniques).
  **Base de temps de la batterie = temps connecté** (`act_s()`, sauvegardé) : sonde inactive
  quand le four est coupé → ni % ni autonomie ne baissent. État (% / autonomie / niveau / temps
  connecté) sauvé toutes les 10 min + à l'arrêt (`oven_blestate_v2`), échantillons d'autonomie
  `oven_blelife_v6`. % publié après 10 trames ; autonomie affichée tout de suite (voir plus haut),
  lissée (τ 30 min). « Vu maintenant » si dernière trame < 5 s.
- **Sonde Bluetooth K1-BTS** (Shenzhen Kuki, adresse 20:22:07:22:05:E1) : on s'y **connecte** (`ble_client` `probe_client`), service 0xFFF0, caractéristique 0xFFF1
  (read + notify, 20 octets). Trame : octets 0–1 pointe (cœur) et 2–3 ambiance (côté manche),
  int16 LE en 1/10 °C ; octets 4–5 = **tension de l'accumulateur LTO** (lithium-titanate, 1,8–2,7 V ; charge complète > 5 h,
  1 h de charge ≈ 15 h d'autonomie) uint16 LE en 1/100 V (confirmé
  par l'utilisateur le 2026-12-07) ; % (`CHARGE_CURVE`, `ble_scan.h`)
  linéaire : 0x00B4 = 1,80 V = 0 %, 0x010E = 2,70 V = 100 %, réglé le 2026-12-08), tension lissée (lectures
  aberrantes écartées, moyennes par minute, médiane 10 min, moyenne 20 min) ; entité HA « Probe N voltage » (V) ; octets 6–19 = bourrage 0x00
  (masqué dans « Données reçues »). Pointe = 995 (E3 03) : code « hors plage » du firmware de la
  sonde (sous ~0 °C **ou** au-dessus de ~99 °C) → affiché « <0° » / « >99° » selon la dernière
  mesure valide ; ambiance ≤ 16,0 °C = plancher, « <16° ». Autonomie : échantillons de tension
  lissée toutes les 5 min de temps connecté, régression sur 6 h mêlée à la pente de référence (41 h).
  Ses annonces portent aussi les valeurs (MAC puis pointe, ambiance, tension : `ble_adv::k1_adv`).
  Écran principal : ligne sonde sous la jauge (icône BT + batterie verticale + 2 temp., clic →
  page sonde), visible seulement sonde connectée. Une seule connexion
  à la fois (l'appli du téléphone doit être fermée). Code : `ble_probe` dans `ble_scan.h`, page
  `page_probe` (icône Bluetooth de la barre du haut + petite batterie verticale colorée, visible
  seulement sonde connectée, clic → page sonde), association mémorisée (`oven_bleprobe_v1`).
- Moniteur CPU / SRAM libre en bas à gauche (couche top LVGL, non cliquable) : `perf_overlay.h`,
  interrupteur dans Infos, global `perf_overlay_on` mémorisé. Version firmware incrémentée à
  chaque compile par `tools/bump_version.py` (lancer avant la compile).
- Écran de mise à jour : « Version actuelle vers nouvelle ». La nouvelle est lue dans la marque
  `"\x01FOURG-VERSION:x.y.z|__DATE__ __TIME__|instrumentation\x02"` (`ota_view.h`, ~665 Ko
  dans l'image, cherchée dans les 800 premiers : `SCAN_BYTES`) relue dans la partition cible à 45 % (le champ version de `esp_app_desc` =
  version ESPHome, réécrit à chaque compile). Puis **pause de 5 s** : versions + dates de
  compilation, mention d'instrumentation, décompte, bouton ANNULER (abort du backend OTA par
  accès au membre privé `backend_` → on_error « annulée », pas de redémarrage). Pendant la pause,
  tactile (`touch_panel->loop()`) et `lv_timer_handler()` sont appelés à la main.
  **Prévenir l'utilisateur** quand un firmware contient de l'instrumentation (`FW_INSTRUMENTED`).
- **Commande à distance** (`order_toast.h`, script `wake_on_order`) : un ordre reçu par l'API (Home Assistant,
  Assist, MCP : four, consigne, minuteur, sole, grill) réveille l'écran et ouvre une fenêtre « Commande à
  distance » (état obtenu 50 ms après l'ordre + 2 ordres précédents, 8 s, toucher = fermer) avec le clic
  doux `play_click`, jamais de sonnerie. Le tactile ne passe pas par ces entités HA.
- **Rappels** (`reminders.h`, 1.2.44) : action API `notify` (message, `delay_s`, 0 = tout de suite, 24 h max) et
  `notify_cancel` ; outils MCP `notify` / `cancel_notifications`, service HA `esphome.four_g_notify`. 4 en attente
  max, en RAM (perdus au redémarrage). Programmé → fenêtre « Commande à distance » (`wake_on_order` 5) ; à
  l'heure → carte d'alarme (`ble_probe::alarm_show`, titre sur 2 lignes) + `play_done` répété jusqu'au toucher
  (script `reminder_fire`, intervalle 1 s). Un rappel ne quitte la liste qu'au toucher (`next_due` / `done(seq)`) : remplacé par une alarme de sonde, il revient ensuite. Ne touche jamais au four.
  **Image à droite du rappel** (1.2.49) : outil MCP `notify(..., image=)` = emoji (police couleur du PC), URL, data: URI ou fichier local (stdio seulement) → `mcp/oven_image.py` (Pillow) : ≤ 112 px, GIF ≤ 16 images, RGB565A8 ; envoi par l'action `notify_image` (morceaux base64 de 3000 octets) puis `notify_pic`. PSRAM : 192 Ko par image, 384 Ko en tout ; libérée au toucher ou à l'annulation (`alarm_closed_` → `off_screen`). Réponses `{ok, pending}` : l'outil signale un refus (4 rappels max). Sonnerie d'un rappel : à l'affichage puis toutes les `reminder_ring_gap_s` (30 s) ; alarmes de sonde : continue.
  Textes de test envoyés à l'écran : **anglais US seulement** ; pastille de test (`diag_pill.h`) en anglais fixe. Test sans sonnerie : programmer puis annuler.
- Icône autotune : jaune + pastille = rapport non lu ; coche grise = rapport lu.
- Valeurs par défaut sans sauvegarde : 20 °C, pulsée 2200 W, sole et grill 2500 W (même résistance).

## En cours / à faire

- « Tic » à la mise sous tension : **ampli NS4168**, au premier démarrage de l'I2S après sa mise
  sous tension (prouvé le 2026-12-02 : bip marqueur → tic au démarrage I2S, pas dans les données ;
  reset EN par COM4 sans coupure → pas de tic ; effacement RAM inutile). Pas de solution logicielle ;
  piste matérielle (à décider par l'utilisateur) : condensateur sur le +5 V de l'ampli.
- Neige sur l'écran principal : loop 55 % (> 50) mesuré en 1.1.69.
- Câbler IO21 (CH2) puis valider ; câbler le MAX31865 puis passer « Sonde réelle » dans Infos (~20 °C attendus).
