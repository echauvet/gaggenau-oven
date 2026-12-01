# Four Gaggenau — contrôleur ESPHome + LVGL

Écran tactile de pilotage d'un four **Gaggenau EB 838-120**, sur carte **WT32-SC01 Plus**
(ESP32-S3, écran 3.5" 480×320 ST7796, tactile FT63x6, PSRAM **quad**, haut-parleur, SD, RS-485).
Appareil réseau : `four-g` (`four-g.local`), friendly name « Gaggenau Oven ».

## Façon de travailler (consignes de l'utilisateur)

- **Répondre en français.** Code, ids, variables et commentaires en **anglais US** (depuis le 2026-11-30).
  Textes affichés à l'écran en **français**, noms d'entités Home Assistant en **anglais**.
- Commentaires du YAML soignés et explicites (« c'est pour vous »).
- **Après chaque modification : compiler puis flasher en OTA**, sans attendre qu'on le demande.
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
  PSRAM = 2 Mo (module N16R2).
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
- Headers inclus : `chime.h` (carillon synthétisé en direct, pas d'échantillons), `click.h` (clic clavier
  haptique), `energy.h` (kWh par cycle + total), `errors.h`,
  `gestures.h` (swipes), `charts.h` (courbe temp/consigne), `sysinfo.h`, `snow.h` (flocons en
  refroidissement), `pid_autotune.h`, `resume.h` (reprise après coupure), `ota_view.h` (tâche FreeRTOS
  de dessin de la progression OTA — **pile 16 Ko**, 4 Ko faisait planter).
- `components/lvgl_simd_esp32s3` : routines de dessin SIMD d'Espressif branchées dans LVGL.
- `gen_icons.py` → `icons/` ; `gen_chime.py` → carillon.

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
- **Sonde Bluetooth K1-BTS** (Shenzhen Kuki, adresse 20:22:07:22:05:E1) : rien dans ses annonces,
  il faut s'y **connecter** (`ble_client` `probe_client`), service 0xFFF0, caractéristique 0xFFF1
  (read + notify, 20 octets). Trame : octets 0–1 pointe (cœur) et 2–3 ambiance (côté manche),
  int16 LE en 1/10 °C ; octets 4–5 = tension du supercondensateur, uint16 LE en 1/100 V
  (1,79–2,56 V ; charge % = (V − 1,75) / 0,81, bornée 0–100) ; octets 6–19 = bourrage 0x00
  (masqué dans « Données reçues »). Pointe = 995 (E3 03) : code « hors plage » du firmware de la
  sonde (sous ~0 °C **ou** au-dessus de ~99 °C) → affiché « <0° » / « >99° » selon la dernière
  mesure valide ; ambiance ≤ 16,0 °C = plancher, « <16° ». Autonomie estimée par les **paliers** de
  tension : chaque nouveau minimum (0,01 V) horodaté NTP, débit = ΔV / Δt entre paliers, revu
  à la baisse si un palier dure plus que la moyenne ; remontée ≥ 0,04 V = recharge (remise à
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
  `"\x01FOURG-VERSION:x.y.z\x02"` (`ota_view.h`, ~390 Ko dans l'image) relue dans la partition
  cible à 35 % (le champ version de `esp_app_desc` = version ESPHome, réécrit à chaque compile).
- Icône autotune : jaune + pastille = rapport non lu ; coche grise = rapport lu.
- Valeurs par défaut sans sauvegarde : 20 °C, pulsée 2200 W, sole 1200 W, grill 0 W.

## En cours / à faire

- Câbler IO21 (CH2) puis valider ; câbler le MAX31865 puis passer « Sonde réelle » dans Infos (~20 °C attendus).
