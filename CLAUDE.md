# Four Gaggenau — contrôleur ESPHome + LVGL

Écran tactile de pilotage d'un four **Gaggenau EB 838-120**, sur carte **WT32-SC01 Plus**
(ESP32-S3, écran 3.5" 480×320 ST7796, tactile FT63x6, PSRAM **quad**, haut-parleur, SD, RS-485).
Appareil réseau : `four-g` (`four-g.local`), friendly name « Gaggenau Oven ».

## Façon de travailler (consignes de l'utilisateur)

- **Répondre en français.** Code, ids, variables et commentaires en **anglais US** (depuis le 2026-11-30).
  Textes affichés à l'écran en **français**, noms d'entités Home Assistant en **anglais**.
- Commentaires du YAML soignés et explicites (« c'est pour vous »).
- **Après chaque modification : compiler puis flasher en OTA**, sans attendre qu'on le demande,
  puis valider avec `validate.py` (voir plus bas).
  Faire une sauvegarde de `four.yaml` dans le scratchpad avant une modif importante.
- **Pas de commit git.** Ne pas supprimer les venvs Python ni le cache ESPHome (`.esphome/`, `C:\esphb`).
- **Seul l'utilisateur décide des broches et du matériel.** Proposer, ne pas câbler/coder sans accord.
- Être économe en tokens quand il le demande.

## Build & flash

ESPHome 2026.11.1, ESP-IDF 5.5.6, LVGL 9.6 — on réutilise ceux d'ESPHome Builder (ne rien réinstaller) :

```bash
ESPHOME_DATA_DIR='C:\esphb\RjadVoik' ESPHOME_ESP_IDF_PREFIX='C:\esphb\idf' \
  /c/Users/Eric/AppData/Local/io.esphome.builder/python/python.exe -m esphome run four.yaml \
  --device four-g.local --no-logs
```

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
  RAM) et `diag_ui` (`page` / `scroll`). **Après chaque flash : lancer `validate.py`** (Python du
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
  **Page `page_settime`** : ouverte `settime_delay_s` (45 s) après le boot si pas de NTP (`ntp_ok`), se ferme à la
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
  Capture d'écran : `diag_ui shot` (2 lignes par appel, réponses API ≤ ~5 Ko), script
  `shot.py` du scratchpad. Clavier LVGL aligné en bas par défaut → `align: TOP_LEFT`.
  Lancement des tests : `validate.py` affiche d'abord une pastille bleue « toucher pour lancer » (`diag_ui arm`),
  départ à l'appui ou seul après 60 s (`START_AFTER_S`).
  **Menu Réglages** (`page_settings_menu`, 1.1.80) : balayage depuis l'écran principal → grille de 7
  tuiles (Écran, Son, Thème, Four, Wi-Fi, Sonde BT, Infos), icônes Montserrat 28 couleur d'accent,
  ligne d'état sous chaque tuile (`menu_refresh`, 1/s), fondu `fade_ms` vers la page ; les pages
  gardent onglets et balayages, leur flèche retour (et balayage droite de Écran) revient au menu ;
  Wi-Fi / sonde ouverts depuis le menu y reviennent (`sub_return`, script `close_hub`).
  1.1.85+ : plus d'onglets en haut des pages (titre = nom de la page, bouton « page suivante › » à
  droite, largeur auto), ordre Écran → Son → Thème → Four → Wi-Fi → Sonde BT → Infos (balayage
  gauche = suivante, droite = retour au menu ; scripts `next_to_wifi/probe/info`). Icônes de la
  barre du haut (réglages, HA, BT, Wi-Fi, heure) → menu (`open_menu`). Menu sans toucher
  `menu_idle_s` (10 s) → écran principal en fondu `fade_menu_idle_ms`.
  **Batterie sonde lissée** (`ble_scan.h`, `level_filter_`) : max par minute → 3ᵉ plus haute des
  10 dernières minutes (`level_peak`, paliers d'autonomie) → moyenne exponentielle 20 min
  (`level_smooth`) ; remontée ≥ 4 sur 10 lectures = recharge. **Rien publié avant 10 min de
  mesures** (`level_ready()`). % affiché/HA = `pct_update_()` : dans un palier, le % baisse avec
  le temps depuis l'arrivée sur le palier (historique horodaté, survit au reboot) à 100 %/41 h,
  borné au palier ; jamais en hausse (sauf recharge), baisse ≤ 0,25 %/min.
  **Page Wi-Fi** (`wifi_ui.h`, `page_wifi` + `page_wifi_pass`, ouverte par l'icône Wi-Fi de la barre
  du haut) : scan, jusqu'à 5 réseaux mémorisés (`oven_wifi_v1`) + celui de `secrets.yaml` (non
  oubliable), liste ESPHome réallouée au boot (accès membre privé `sta_`), `fast_connect: false`.
  « SE DÉCONNECTER » = Wi-Fi coupé **mémorisé au redémarrage** (plus d'OTA ni d'API : réactiver
  à l'écran ou flasher par câble). Clavier AZERTY (`wifi_ui::azerty`).
  Son du splash synthétisé dans une tâche sur le cœur 0 (`splash_snd`), paramètres lents à 2 ms.
  Neige : rotations pré-calculées (12 images par cristal, `gen_icons.py`), déplacement seulement si
  le pixel change ; textes clignotants par fondu de couleur (`text_blink`, glyphes opaques).
  LVGL : dessin sur 2 cœurs (`esphome_ext/lvgl_dual_core`, retirer `lvgl_dual_core:` pour revenir),
  30 images/s (`LVGL_FRAME_MS` 33, `anim_step.h`), courbes d'Infos dans des canvas (`charts.h`).
  Clignotements lissés (`anim_step.h`, `opa_step()`, `text_opa`, grille de 40 ms partagée) : un fondu continu redessine
  à chaque image (~70/s) — mesuré 40 % du cœur 1 sur l'écran principal. Infos : tableau « CPU par tâche »
  (`task_stats` dans `sysinfo.h`, compteurs FreeRTOS sur 2 s, loopTask scindé en temps de
  rafraîchissement LVGL — `LV_EVENT_REFR_START/READY` — et reste d'ESPHome) ; aussi instrumentation.
- Bouton HA diagnostic **« Simulate power loss »** (RTC_NOINIT, `resume.h`) pour tester la reprise.
- Heredocs Bash : ils abîment antislashs et guillemets → écrire les scripts de patch Python avec Write.

## Fichiers

- `four.yaml` (~7300 lignes) : config principale.
- `i18n.h` : **tous les textes affichés** (table X-macro, une colonne par langue, accès `tr(S_KEY)`).
  Tout nouveau texte d'écran va dans cette table, jamais en dur. En YAML : `text: !lambda "return std::string(tr(S_KEY));"`.
  Hors table : logs, entités HA (anglais), nombres, icônes. Langues : **français + anglais**, choix
  dans Réglages > Écran et select HA « Display language » (global `language`, mémorisé). Changement
  à chaud par le script `set_language` (`i18n_relabel` sur toutes les pages + relance des scripts
  d'affichage). Tout nouveau texte : les deux colonnes, mêmes `%` dans le même ordre, textes uniques
  par colonne, caractères présents dans les glyphes de la police (états en majuscules : A-Z seulement).
  Vérif : `i18n_check.py` (scratchpad de la session du 2026-11-30, à recréer si besoin).
  Toute nouvelle page LVGL doit être ajoutée à la liste `pages[]` de `set_language`.
- Headers inclus : `beep.h` (son de fin de préchauffage « bip biiiiip » 2 kHz, synthétisé),
  `chime.h` (ancien carillon, gardé mais inutilisé), `click.h` (clic clavier
  haptique), `energy.h` (kWh par cycle + total), `errors.h`,
  `gestures.h` (swipes), `charts.h` (courbe temp/consigne), `sysinfo.h`, `snow.h` (flocons en
  refroidissement), `pid_autotune.h`, `resume.h` (reprise après coupure), `ota_view.h` (tâche FreeRTOS
  de dessin de la progression OTA — **pile 16 Ko**, 4 Ko faisait planter).
- `early_boot.h` : constructeur global (avant `app_main`) qui force à 0 les lignes I2S (35/36/37,
  souffle de l'ampli) et le rétroéclairage (45). Rétroéclairage `ALWAYS_OFF`, allumé par le
  `on_boot` priorité 370 (juste après LVGL) une fois une image noire propre envoyée à l'écran.
  Heure au plus vite : `fast_connect`, `LWIP_SNTP_STARTUP_DELAY` coupé (attente aléatoire 0–5 s),
  `DHCP_RESTORE_LAST_IP`. Pas de RTC sur la carte : l'heure ne survit qu'aux redémarrages logiciels.
- `splash.h` : animation de démarrage 5 s (logo Gaggenau révélé, reflet acier sur les lettres,
  « DEPUIS 1683 », version en bas à droite) + son synthétisé (souffle, accord, scintillement,
  volume « carillon »), sur la couche top LVGL. **Désactivable : `BOOT_SPLASH_ENABLED 0`** en tête
  de `splash.h` (le « toc » de démarrage revient). Script `play_splash`, image `ic_logo_stencil`.
- `components/lvgl_simd_esp32s3` : routines de dessin SIMD d'Espressif branchées dans LVGL.
- `gen_icons.py` → `icons/` ; `gen_logo.py` → `icons/logo_stencil.png` (pochoir du logo) ;
  `gen_chime.py` → carillon.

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
- Résistances : chaleur pulsée 2200 W (CH1, toujours active en cuisson) ; sole 1200 W **ou** grill
  (exclusifs, même relais CH2). Grill à 0 W dans le firmware : piloté pour l'instant par le bouton
  physique du four. Ventilateur hors relais (pulse et refroidit les parois).
- Relais : module 2 voies, IN1 sur **IO11** (CH1) câblé ; **IN2/IO21 pas encore câblé** (8ᵉ fil manquant).
  `relays_installed = true`. Relais réels autorisés même avec sonde émulée (thermostat maître) ;
  seule une sonde *réelle* en défaut coupe la chauffe.
- Sonde : **PT100 3 fils** confirmée (108 Ω). MAX31865 (clone violet, Rref 430 Ω, 50 Hz) sur bus
  `probe_spi` : CS IO10, CLK IO12, SDI IO13, SDO IO14 ; plage valide −20…330 °C. Firmware prêt
  (`probe_installed = true`) mais **module pas encore relié** ; vérifier les ponts 3 fils
  (« 2/3 Wire » fermé, « 2-4 » coupé, « 3-4 » soudé). Revêtement du câble à vérifier (PTFE ok, pas PVC).
- `real_mode` et `probe_real_selected` (Infos) sont mémorisés.
- **3 appareils Bluetooth** (1.1.101+, N_PROBES 3, probe_client3, Probe 3 …). Résultats (historique,
  état, type) **stockés par MAC** (`mac_key_`, 1.1.105), effacés quand un autre appareil prend le
  slot ou à l'oubli. **Capteurs passifs** (`ble_adv::decode` : BTHome v1/v2, pvvx, ATC1441,
  MiBeacon non chiffré) détectés seuls → slot ADV (pas de connexion, température/humidité).
  « Cellier » A4:C1:38:32:3A:CC = LYWSD03MMC pvvx en BTHome v1. Seuil hors ligne réglable (Info,
  `probe_timeout_s` 10 s–5 min). Ligne unique sous la jauge, défilement vertical toutes les 5 s
  (`main_probe_box`). Dernier % connu affiché dès le retour. Liste de scan : appareils nommés.
  **`changelog.h`** : nouveautés en anglais en bas d'Infos, **à mettre à jour à chaque version**.
- **2 sondes Bluetooth max** (1.1.94+) : `ble_probe::P[2]` (struct `Probe`, ble_scan.h), clients
  `probe_client` / `probe_client2`, `max_connections: 2`. Slot 1 garde les clés d'origine
  (`oven_bleprobe_v1`), slot 2 : `oven_bleprobe2_v1`. Page sonde : pastilles « BT 1 / BT 2 » en tête
  (`ble_probe::sel` = slot affiché et associé). Écran principal : 2 lignes empilées (y 190/216) si
  les 2 sont connectées. Entités HA « Probe 2 … ». **Identité = MAC** (noms non uniques).
  **Base de temps de la batterie = temps connecté** (`act_s()`, sauvegardé) : sonde inactive
  quand le four est coupé → ni % ni autonomie ne baissent. État (% / autonomie / niveau / temps
  connecté) sauvé toutes les 10 min + à l'arrêt (`oven_blestate_v2`), historique des paliers
  `oven_blelife_v3`. % publié après 10 trames ; autonomie après 3 paliers (sinon « Estimation... »),
  lissée (τ 30 min). « Vu maintenant » si dernière trame < 5 s.
- **Sonde Bluetooth K1-BTS** (Shenzhen Kuki, adresse 20:22:07:22:05:E1) : rien dans ses annonces,
  il faut s'y **connecter** (`ble_client` `probe_client`), service 0xFFF0, caractéristique 0xFFF1
  (read + notify, 20 octets). Trame : octets 0–1 pointe (cœur) et 2–3 ambiance (côté manche),
  int16 LE en 1/10 °C ; octets 4–5 = **niveau de charge brut** uint16 LE 0x00–0xFF (unité inconnue,
  **ce n'est pas une tension**) ; % = courbe de décharge mesurée (`CHARGE_CURVE`, `ble_scan.h`,
  % du temps restant, 0xFC = 100 %, 0xC3 = 0 %), sur le niveau sans ses creux brefs (max sur
  1–2 min) ; entité HA « Probe charge raw » = valeur brute ; octets 6–19 = bourrage 0x00
  (masqué dans « Données reçues »). Pointe = 995 (E3 03) : code « hors plage » du firmware de la
  sonde (sous ~0 °C **ou** au-dessus de ~99 °C) → affiché « <0° » / « >99° » selon la dernière
  mesure valide ; ambiance ≤ 16,0 °C = plancher, « <16° ». Autonomie estimée par les **paliers** du
  niveau : chaque nouveau minimum horodaté NTP, débit en % de la courbe entre paliers, revu
  à la baisse si un palier dure plus que la moyenne ; remontée ≥ 4 = recharge (remise à
  zéro). 48 paliers / 6 h mémorisés (`oven_blelife_v2`).
  Écran principal : ligne sonde sous la jauge (icône BT + batterie verticale + 2 temp., clic →
  page sonde), visible seulement sonde connectée. Une seule connexion
  à la fois (l'appli du téléphone doit être fermée). Code : `ble_probe` dans `ble_scan.h`, page
  `page_probe` (icône Bluetooth de la barre du haut + petite batterie verticale colorée, visible
  seulement sonde connectée, clic → page sonde), association mémorisée (`oven_bleprobe_v1`).
- Moniteur CPU / SRAM libre en bas à gauche (couche top LVGL, non cliquable) : `perf_overlay.h`,
  interrupteur dans Infos, global `perf_overlay_on` mémorisé. Version firmware incrémentée à
  chaque compile par `bump_version.py` (lancer avant la compile).
- Écran de mise à jour : « Version actuelle vers nouvelle ». La nouvelle est lue dans la marque
  `"\x01FOURG-VERSION:x.y.z|__DATE__ __TIME__|instrumentation\x02"` (`ota_view.h`, ~390 Ko
  dans l'image) relue dans la partition cible à 35 % (le champ version de `esp_app_desc` =
  version ESPHome, réécrit à chaque compile). Puis **pause de 5 s** : versions + dates de
  compilation, mention d'instrumentation, décompte, bouton ANNULER (abort du backend OTA par
  accès au membre privé `backend_` → on_error « annulée », pas de redémarrage). Pendant la pause,
  tactile (`touch_panel->loop()`) et `lv_timer_handler()` sont appelés à la main.
  **Prévenir l'utilisateur** quand un firmware contient de l'instrumentation (`FW_INSTRUMENTED`).
- Icône autotune : jaune + pastille = rapport non lu ; coche grise = rapport lu.
- Valeurs par défaut sans sauvegarde : 20 °C, pulsée 2200 W, sole 1200 W, grill 0 W.

## En cours / à faire

- « Tic » à la mise sous tension : **ampli NS4168**, au premier démarrage de l'I2S après sa mise
  sous tension (prouvé le 2026-12-02 : bip marqueur → tic au démarrage I2S, pas dans les données ;
  reset EN par COM4 sans coupure → pas de tic ; effacement RAM inutile). Pas de solution logicielle ;
  piste matérielle (à décider par l'utilisateur) : condensateur sur le +5 V de l'ampli.
- Neige sur l'écran principal : loop 55 % (> 50) mesuré en 1.1.69.
- Câbler IO21 (CH2) puis valider ; câbler le MAX31865 puis passer « Sonde réelle » dans Infos (~20 °C attendus).
