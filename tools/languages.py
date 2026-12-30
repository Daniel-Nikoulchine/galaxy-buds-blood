"""Build assets/languages.tsv from GalaxyBudsClient's i18n directory.

Usage: python3 -I tools/languages.py PATH/i18n
The German texts of this app are matched to the original keys, first through
the table below and then through identical English wording.
"""
import glob, html, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KEYS = """
Benutzerdefinierte Aktionen sind nur verfügbar, wenn diese App im Hintergrund aktiv ist. Auf Android und anderen Geräten haben sie keine Wirkung.=cact_notice_content_p1
Alle Daten und Einstellungen der Ohrhörer werden gelöscht. Danach musst du sie neu koppeln. Beide Ohrhörer müssen eingeschaltet sein.=factory_confirmation
Schaltet die Versionsprüfung ab und zeigt ältere Versionen in der Liste. Nur für erfahrene Nutzer, da unerwartete Probleme auftreten können=fw_select_downgrade_desc
Schaltet zur Fehlersuche vorübergehend den physischen UART-Port auf der Platine ein=hidden_mode_uart_desc
Den aktuellen Ohrhörer ausschalten, neu starten oder in den Ruhezustand versetzen=hidden_mode_power_desc
Einige Änderungen auf dieser Seite lassen sich auch durch Zurücksetzen nicht rückgängig machen. Notiere die alten Werte, bevor du etwas schreibst.=hidden_mode_warning_desc
Sage „Hey Bixby!“ zum Aktivieren. Je nach Sprache kann das Aktivierungswort abweichen. Die Belegung gilt nur auf diesem Gerät. Verbindest du die Ohrhörer mit einem Samsung-Gerät, startet dort wie gewohnt Bixby.=bixby_remap_note
Verwende auf einem Gerät mit Samsung OneUI den offiziellen Weg in den Systemeinstellungen. Sonst kommt es beim Setzen des Namens zu Verbindungsproblemen.=rename_warn_oneui
Dieser Galaxy Buds Manager ist inoffiziell und steht in keiner Verbindung zu Samsung. Einige Funktionen wie der Spielmodus wirken nur mit Samsung-Handys.=welcome_textblock_p1
Credits=credits_header
Geräuschverhalten=nc_header
Meine Buds finden=mainpage_find_my_earbuds
Gekoppelte Geräte=devices_header
Willkommen!=welcome_textblock_header
Hinweis=hint
Hilfe=help
Wichtig=important
Aus=off
Ein=on
Beide=both
Getrennt=placement_disconnected
Links: {0}, Rechts: {1}=value_left_right_inline
Keine Daten gespeichert=no_data_stored
Nicht verfügbar=not_available
Umgebungsgeräusche einschalten=as_enable
Deine Umgebung hören=as_header_description
Einstellungen für Umgebungsgeräusche=nc_as_header
Erweiterte Anpassung=nc_as_custom
Umgebungsgeräusche individuell einstellen=nc_as_custom_description
Aktive Geräuschunterdrückung=anc
Hintergrundgeräusche verringern=nc_as_anc_description
Adaptiv=adaptive
Mischt ANC und Umgebungsgeräusche automatisch passend zu deiner Umgebung=nc_adaptive_description
Hohe Empfindlichkeit=nc_anc_level
Stärkerer Geräuschunterdrückungseffekt=nc_anc_level_description
Stärke der Geräuschunterdrückung=nc_anc_strength
Normalerweise sind dafür beide Ohrhörer nötig, um ein unangenehmes Gefühl zu vermeiden. Hiermit genügt einer=nc_one_earbud_description
Automatisch pausieren und fortsetzen=nc_auto_pause
Pausiert die Wiedergabe beim Herausnehmen eines Ohrhörers und setzt sie beim Einsetzen fort=nc_auto_pause_description
Konversationserkennung=nc_voicedetect
Wenn deine Stimme erkannt wird, wird die Lautstärke gesenkt und Umgebungsgeräusche werden eingeschaltet, um Konversationen zu erleichtern=nc_voicedetect_description
Abklingzeit nach Ende der Konversation=nc_voicedetect_timeout
Setzt die Einstellungen zurück, wenn deine Stimme eine Weile nicht erkannt wird=nc_voicedetect_timeout_description
{0} Sekunden=nc_voicedetect_timeout_item
Adaptive Lautstärke=nc_adaptive_volume
Passt die Medienlautstärke automatisch an deine Umgebung an=nc_adaptive_volume_description
Sirenen erkennen=nc_siren_detect
Senkt die Medienlautstärke automatisch, wenn in der Nähe eine Sirene erkannt wird=nc_siren_detect_description
Verringert laute Geräusche bei aktiven Umgebungsgeräuschen=nc_loud_sound_reduction_description
Lautstärke für Umgebungsgeräusche=as_volume
Extrahohe Lautstärke der Umgebungsgeräusche=as_extrahigh
Fügt eine weitere Stufe hinzu, mit der Umgebungsgeräusche lauter als normal wiedergegeben werden=as_extrahigh_description
Stimmenfokus=as_voicefocus
Stimmen stärker hervorheben=as_voicefocus_description
Sehr niedrig=as_scale_very_low
Niedrig=as_scale_low
Moderat=as_scale_moderate
Hoch=as_scale_high
Sehr hoch=as_scale_extraloud
Lautstärke der Umgebungsgeräusche (links)=nc_as_custom_volume_l
Lautstärke der Umgebungsgeräusche (rechts)=nc_as_custom_volume_r
Klangfarbe der Umgebungsgeräusche=nc_as_custom_tone
Neutral=nc_as_custom_tone_neutral
Stimmen vor dir verstärken=nc_as_voice_boost
Trage mindestens einen Ohrhörer und beende Anrufe, bevor du dies änderst=nc_as_voice_boost_description
Equalizer-Filter auf den Ton anwenden=eq_enable_description
Bass Verstärkung=eq_bass
Weich=eq_soft
Dynamisch=eq_dynamic
Klar=eq_clear
Höhen Verstärkung=eq_treble
Optimiert den Klang automatisch anhand des Sitzes der Ohrhörer=eq_adaptive_description
Balance zwischen links und rechts=eq_stereo_balance
{0} % links; {1} % rechts=eq_stereo_balance_value
Touchpad sperren=touchpad_lock
Langes Drücken links=touchpad_left_action
Langes Drücken rechts=touchpad_right_action
Integrierte Touch-Aktion=touchpad_default_action
Sprachassistent=touchoption_voice
Schnelle Umgebungsgeräusche=touchoption_quickambientsound
Umgebungsgeräusche=touchoption_ambientsound
Lautstärke=touchoption_volume
Geräuschverhalten wechseln=touchoption_switch_noisecontrols
Spotify (nur Android)=touchoption_spotify
Benutzerdefinierte Aktion …=touchoption_custom
Benutzerdefinierte Aktion=cact_action
Benutzerdefinierte Aktion definieren=cact_header
Umschalten der Geräuschsteuerung (links)=touchpad_noise_control_mode_l
Umschalten der Geräuschsteuerung (rechts)=touchpad_noise_control_mode_r
Modi wählen, zwischen denen gewechselt wird=touchpad_noise_control_mode_desc
ANC ↔ Umgebungsgeräusche=touchpad_noise_control_mode_anc_amb
ANC ↔ Aus=touchpad_noise_control_mode_anc_off
Umgebungsgeräusche ↔ Aus=touchpad_noise_control_mode_amb_off
ANC ↔ Adaptiv=touchpad_noise_control_mode_anc_adaptive
Umgebungsgeräusche ↔ Adaptiv=touchpad_noise_control_mode_amb_adaptive
Adaptiv ↔ Aus=touchpad_noise_control_mode_adaptive_off
ANC ↔ Umgebungsgeräusche ↔ Aus=touchpad_noise_control_mode_anc_amb_off
ANC ↔ Adaptiv ↔ Umgebungsgeräusche=touchpad_noise_control_mode_anc_adaptive_amb
ANC ↔ Adaptiv ↔ Aus=touchpad_noise_control_mode_anc_adaptive_off
Umgebungsgeräusche ↔ Adaptiv ↔ Aus=touchpad_noise_control_mode_amb_adaptive_off
Alle Modi=touchpad_noise_control_mode_all
Einmal tippen=touchpad_gesture_single
Wiedergabe starten oder pausieren=touchpad_gesture_single_desc
Doppelt tippen=touchpad_gesture_double
Nächster Titel=touchpad_gesture_double_desc
Dreimal tippen=touchpad_gesture_triple
Vorheriger Titel=touchpad_gesture_triple_desc
Gedrückt halten=touchpad_gesture_hold
Aktion für langes Drücken ausführen=touchpad_gesture_hold_desc
Wischen=touchpad_gesture_swipe
Nach oben oder unten wischen, um die Lautstärke zu ändern=touchpad_gesture_swipe_desc
Doppelt tippen bei Anrufen=touchpad_gesture_double_for_call
Gedrückt halten bei Anrufen=touchpad_gesture_hold_for_call
Zweimaliges Tippen auf den Ohrhörerrand=touchpad_double_tap_volume
Tippe auf den Rand des linken Ohrhörers, um die Lautstärke zu verringern, oder auf den Rand des rechten Ohrhörers, um sie zu erhöhen=touchpad_double_tap_volume_description
Setze die Wiedergabe fort, wenn die Buds getragen werden=adv_resume_playback
Sendet ein Wiedergabesignal, wenn mindestens einer der Näherungssensoren bedeckt ist=adv_resume_playback_desc
Pausiere die Wiedergabe, wenn die Buds abgenommen werden=adv_pause_playback
Sendet ein Pausesignal, wenn beide Näherungssensoren frei sind=adv_pause_playback_desc
Sprachbefehle=adv_voice_commands
Links und rechts automatisch tauschen=adv_automatic_ear_detection
Ordnet die Audiokanäle danach zu, in welchem Ohr sich der jeweilige Ohrhörer befindet=adv_automatic_ear_detection_desc
Nahtlose Verbindung=adv_seamless
Wechselt schnell zu Geräten in der Nähe, ohne die Ohrhörer zu trennen oder den Kopplungsmodus zu aktivieren=adv_seamless_desc
Druckentlastung durch Umgebungssound=adv_passthrough
Dadurch kann ein dumpfes Gefühl oder ein Gefühl von Druck vermieden werden, wenn die aktive Geräuschunterdrückung aus ist=adv_passthrough_desc
Bei Anrufen Umgebungston verwenden=adv_sidetone
Höre deine eigene Stimme beim Telefonieren klarer=adv_sidetone_desc
Trageerkennung für Anrufe=adv_callpath
Anrufe laufen über die Ohrhörer, solange du sie trägst, sonst über den Lautsprecher=adv_callpath_desc
Anrufe klarer wiedergeben=adv_extra_clear_call
Verbessert die Verständlichkeit von Anrufen, vor allem in lauter Umgebung. Verbraucht mehr Akku=adv_extra_clear_call_desc
Spielmodus=adv_adjust_sound_sync
Verringert die Audioverzögerung (nur mit dem Bluetooth-Codec SSC)=adv_adjust_sound_sync_desc
Tastaturabkürzungen=adv_hotkey
Definiere Hotkeys, um die Ohrhörer mit der Tastatur zu steuern=adv_hotkey_desc
Bixby-Aktivierung neu belegen=adv_bixby_remap
Lege fest, was bei „Hey Bixby!“ passieren soll=adv_bixby_remap_desc
Bixby-Aktivierung einschalten=bixby_remap_enable
Startet Bixby auf deinem Samsung-Handy oder führt auf diesem Gerät eine eigene Aktion aus=bixby_remap_enable_desc
Sprache der Bixby-Aktivierung=bixby_remap_lang
Ändert die Sprache des Aktivierungsworts=bixby_remap_lang_desc
Eigene Aktivierungsaktion=bixby_remap_action
Lege fest, was bei der Bixby-Aktivierung auf diesem Gerät passiert=bixby_remap_action_desc
Passtest für Ohrhörer=mainpage_fit_test
Prüfe, ob deine Ohrhörer richtig sitzen=gft_desc
Bitte trage beide Ohrhörer.=gft_warning
Guter Sitz=gft_good
Schlechter Sitz=gft_bad
Test fehlgeschlagen=gft_fail
Ohrhörer umbenennen=rename
Ändert den Namen der Ohrhörer für alle Geräte=rename_desc
Neuer Gerätename=rename_label
Neuen Namen eingeben …=rename_hint
Wichtige Informationen für OneUI-Nutzer=rename_warn_oneui_title
Bitte entferne beide Ohrhörer aus deinen Ohren.=fmg_warning_both
Bitte entferne den linken Ohrhörer aus deinem Ohr.=fmg_warning_left
Bitte entferne den rechten Ohrhörer aus deinem Ohr.=fmg_warning_right
Suchen=fmg_header
Suche beenden=event_stop_find
SmartThings-Find-Daten verwalten=fmg_smart_things_find_manage
Zeigt und verwaltet die auf den Ohrhörern gespeicherten Daten für SmartThings Find=fmg_smart_things_find_manage_desc
Website von SmartThings Find öffnen=fmg_smart_things_find_open
Ortet deine Ohrhörer online. Benötigt ein Samsung-Konto und die eingerichtete App SmartThings Find=fmg_smart_things_find_open_desc
Deine Ohrhörer sind nicht mit dem Netzwerk von Samsung SmartThings Find verknüpft.=smart_things_find_no_link
Initialisierungsvektor (IV)=smart_things_find_iv
Geheimer Schlüssel=smart_things_find_secret_key
SmartThings-Find-Token=smart_things_find_fmm_token
Region=smart_things_find_region
Konfiguration von SmartThings Find löschen=smart_things_find_clear
Entfernt die Daten des Samsung-Kontos von deinen Ohrhörern=smart_things_find_clear_desc
Verifiziere, ob alle Module der Ohrhörer ordnungsgemäß funktionieren=system_selftest_desc
Keine Probleme erkannt=selftest_pass_long
Zurücksetzen=system_factory_reset
Setze die Ohrhörer auf ihre Werkseinstellungen zurück=system_factory_reset_desc
Trennt die Ohrhörer von diesem Gerät und macht sie für andere Geräte sichtbar=system_pairing_mode_desc
Test des Raumsensors=system_spatial
Liest die Kopfbewegungsdaten für 3D-Audio=system_spatial_desc
Trace- und Coredumps downloaden=system_trace_core_dump
Erhalte rohe Entwicklungsdaten von den Ohrhörern=system_trace_core_dump_desc
Nutzungsberichte=system_usage_reports
Zeigt die von den Ohrhörern erfassten Berichte=system_usage_reports_desc
Messbericht=usage_reports_metering
Akkukapazität insgesamt=metering_total_batt_capacity
Dauer der Musikwiedergabe (A2DP)=metering_a2dp_time
Dauer der Anrufe (eSCO)=metering_esco_time
Akkustatistik=system_battery_statistics
Sammelt und zeigt den Akkuverbrauch=system_battery_statistics_desc
Versteckte Systemeinstellungen=system_hidden_at_mode
Bearbeitet versteckte Einstellungen wie Seriennummern und den UART-Status=system_hidden_at_mode_desc
Firmware-Updates installieren=system_flasher
Aktualisiert die Firmware, stuft sie zurück oder installiert eine eigene Datei=system_flasher_desc
Systeminformationen anzeigen=system_info
Zeigt detaillierte Informationen über deine Ohrhörer an=system_info_desc
Systeminformation=system_header
Hardwareversion=system_hwver
Softwareversion=system_swver
Touchfirmwareversion=system_touchver
Protokollrevision=system_protover
Softwareversion des Ladeetuis=system_cradle_swver
Seriennummer des Ladeetuis=system_cradle_serial
Bluetoothadressen=system_btaddr
Lokale Adresse: {0}, Partneradresse: {1}=system_btaddr_template
Buildinfo=system_build_info
SKU der Ohrhörer=system_sku
Batterietyp=system_battery_type
Warte auf Antwort …=system_waiting_for_device
Head-Tracking einschalten=spatial_enable
Aktiviert die Bewegungssensoren, um die Kopfhaltung zu erfassen=spatial_enable_desc
Ausrichtung zentrieren=spatial_recenter
360°-Demo stoppen=spatial_demo_stop
360-Audio=page_spatial_audio
Die Demo spielt einen räumlichen Klang, der sich um dich bewegt, wenn du den Kopf drehst.=spatial_demo_desc
Tracking aktiv=spatial_tracking_active
Tracking angehalten=spatial_tracking_inactive
Rohes Quaternion:=spatial_dump_quaternion
Breite der virtuellen Bühne=spatial_speaker_angle
Winkel der virtuellen vorderen Lautsprecher in Grad=spatial_speaker_angle_desc
Raumklang=spatial_ambience
Simuliert Reflexionen eines Studios, damit der Klang außerhalb des Kopfes entsteht=spatial_ambience_desc
Über OSC senden (DAWs / Plugins)=spatial_broadcast_osc
Sendet Gier-, Nick- und Rollwinkel sowie das Quaternion an localhost:9000=spatial_broadcast_osc_desc
An Spiele senden (OpenTrack)=spatial_broadcast_opentrack
Sendet FreeTrack- und OpenTrack-UDP-Pakete an localhost:4242=spatial_broadcast_opentrack_desc
Systemweites 360-Audio=spatial_system_audio
Wendet das Head-Tracking auf die laufende Wiedergabe an (Musik, Filme, Spiele)=spatial_system_audio_desc
Gekoppelte Geräte verwalten=devices_settings_link
Geräte hinzufügen, entfernen oder auswählen=devices_settings_link_desc
Neu=devices_new
Auswählen=devices_select_inactive
Ausgewählt=devices_select_active
Löschen=devices_delete
Keine unterstützten Geräte gefunden=devsel_nodevices_title
Dark-Mode=settings_darkmode
Verwende ein dunkleres Farbschema=settings_darkmode_description
An=darkmode_enabled
An, mit Blur-Effekt=darkmode_blur_enabled
Systemeinstellung verwenden=darkmode_system
Stärke der Fensterunschärfe=settings_blurstrength
Akzentfarbe=settings_accent
Eine eigene Akzentfarbe wählen=settings_accent_description
Die Sprache der App ändern=settings_localization_description
Farbe der Ohrhörer überschreiben=settings_color_override
Die angezeigte Farbe der Ohrhörer in der App ändern=settings_color_override_description
Realistische Bilder der Ohrhörer verwenden=settings_realistic_earbud_icons
Zeigt realistische Bilder in der Farbe deiner Ohrhörer, sofern unterstützt=settings_realistic_earbud_icons_description
Navigationsleiste=settings_nav_sidebar
Die Navigation am linken Rand ein- oder ausblenden=settings_nav_sidebar_description
Tray-Symbol und Start=settings_tray_settings
In Taskleiste minimieren=settings_minimize_tray
In den Hintergrund versetzen statt die App zu beenden=settings_minimize_tray_description
Dynamisches Tray-Symbol=settings_dyn_tray_mode
Den Akkustand im Tray-Symbol anzeigen=settings_dyn_tray_mode_description
Niedrigsten Akkustand anzeigen=settings_dyn_tray_mode_battery_min
Durchschnittlichen Akkustand anzeigen=settings_dyn_tray_mode_battery_avg
Mit Systemstart starten=settings_autostart
Startet die Anwendung minimiert mit dem Systemstart=settings_autostart_description
Verbindungspopup=settings_connpopup
Popup bei Verbindung anzeigen=settings_cpopup_enable
Popupbenachrichtigung mit Batteriestand anzeigen, wenn die Ohrhörer verbunden werden=settings_cpopup_enable_description
Kompakter Modus=settings_cpopup_compact
Titel des Popups verstecken, um Platz zu sparen=settings_cpopup_compact_description
Position=settings_cpopup_position
Die Position des Verbindungspopups wählen=settings_cpopup_position_description
Demo-Popup anzeigen=settings_cpopup_demo
Multipoint ohne Samsung-Konto freischalten=settings_multipoint_auto
Normalerweise trennen die Ohrhörer das Handy, sobald sich ein fremdes Gerät verbindet. Diese Option schreibt bei jeder Verbindung die fehlende Versionskennung, damit beide Geräte verbunden bleiben. Im Ladeetui geht die Kennung verloren.=settings_multipoint_auto_description
Jetzt anwenden=settings_multipoint_apply
Schreibt die Kennung erneut. Die Ohrhörer trennen sich kurz und verbinden sich wieder=settings_multipoint_apply_description
Entwickleroptionen=settings_devmode
Bluetooth-Paketmonitor und weitere Werkzeuge=settings_devmode_description
Dieses Projekt auf GitHub besuchen=credits_github
Entwickler=credits_developer
Mitwirkende=credits_contributor
Übersetzer=credits_translator
Unterstütze dieses Projekt=credits_sponsor
Besuche die Ko-fi-Seite des Entwicklers=credits_kofi
Ohrhörer einrichten=welcome_register
Wähle deine gekoppelten Galaxy Buds aus und registriere sie=welcome_register_desc
Verbindung wird hergestellt …=connlost_connecting
Verbindungsprobleme beheben=connlost_troubleshoot_title
Firmware-Updates=fw_select_header
Installieren=fw_select_install_short
Aktualisieren=fw_select_refresh
Öffnen …=fw_select_from_disk_short
Keine Updates gefunden=fw_select_no_results_short
Firmware-Downgrade erlauben=fw_select_downgrade
Neue Tastenkombination zuweisen=hotkey_add
Tastenkombination bearbeiten=hotkey_edit_long
Keine Tastenkombinationen zugewiesen=hotkey_empty
Bearbeiten=hotkey_edit
Aktion=hotkey_edit_action
Tasten=hotkey_edit_keys
Maussteuerung=batt_hist_control_tip_title
Werkzeuge=batt_hist_tools_tip_title
Einblendungen=batt_hist_overlay_tip_title
Geräuschsteuerung=batt_hist_overlay_noise_controls
Vorsicht=hidden_mode_warning
UART-Port=hidden_mode_uart
Energiemenü=hidden_mode_power
Seriennummer ändern=hidden_mode_serial_change
DID-Nummer und Farbe ändern=hidden_mode_did_change
SKU-Code ändern=hidden_mode_sku_change
Bluetooth-Adresse des Partners ändern=hidden_mode_bt_peer_addr_change
Eigene Bluetooth-Adresse ändern=hidden_mode_bt_local_addr_change
Terminal für versteckte Befehle=hidden_mode_terminal
Sendet eigene AT-Befehle an den aktuellen Ohrhörer=hidden_mode_terminal_desc
Startseite=mainpage_header
Geräte=devices_header
Erweiterte Einstellungen=adv_header
Klang=eq_header
Im Ohr=placement_wearing
Abgelegt=placement_not_wearing
Im Etui=placement_in_case
Etui=case
Ladeetui=case
Akkuverlauf=system_battery_statistics
Geräuschmodus=nc_header
Umgebung=touchoption_ambientsound
ANC-Stärke=nc_anc_strength
Höhen=eq_treble
Klangfarbe=nc_as_custom_tone
Berührungen=touchpad_header
Anruf ablehnen=touchpad_gesture_hold_for_call_desc
Anruf annehmen oder beenden=touchpad_gesture_double_for_call_desc
Touchsperre=touchpad_lock
Geräuschsteuerung mit einem Ohrhörer=nc_one_earbud
ANC mit einem Ohrhörer=nc_one_earbud
Bixby-Sprachaktivierung=adv_bixby_remap
Adaptiver Equalizer=eq_adaptive
Laute Geräusche reduzieren=nc_loud_sound_reduction
360°-Demo abspielen=spatial_demo_play
Suchton=event_start_stop_find
Suchton starten=event_start_find
Suchton stoppen=event_stop_find
Suchdaten gelöscht.=smart_things_find_write_ok
Seriennummern=system_serial
Selbsttest=selftest_header
Selbsttest starten=system_selftest
Passtest=mainpage_fit_test
Passtest starten=mainpage_fit_test
Gut=gft_good
Kopplungsmodus=event_paring_mode
Nutzungsbericht=usage_reports_usage
Keine Antwort=system_no_response
Warte auf Gerätestatus …=system_waiting_for_device
Bluetooth-Verbindung getrennt.=connlost
Keine gekoppelten Geräte gefunden.=devsel_nodevices_title
Gerät von Hand zuordnen=manualpair_title
Darstellung=settings_appearance
Sprache=settings_localization_disable
Akkustand im Tray=settings_dyn_tray_mode
Durchschnitt=settings_dyn_tray_mode_battery_avg
Farbe der Ohrhörer=settings_color_override
Tastenkürzel=hotkey_header
Keine=event_none
Wiedergabe oder Pause=event_media_play_pause
Wiedergabe=event_media_play
Umgebung umschalten=event_ambient_toggle
Umgebung lauter=event_ambient_volume_up
Umgebung leiser=event_ambient_volume_down
Rand-Doppeltipp=event_double_edge_touch_toggle
Gesprächserkennung=nc_voicedetect
Akkuanzeige=event_display_battery_popup
Fenster=event_manager_visible
Nächstes EQ-Profil=event_eq_switch
Programm starten=touchoption_custom_external_app
Programm=touchoption_custom_external_app
Tastenkombination auslösen=touchoption_custom_trigger_hotkey
Taste drücken …=hotrec_content
Verbundener Ohrhörer=batt_hist_overlay_host_device
Ladung messen=batt_hist_tools_measure_battery
Zeit messen=batt_hist_tools_measure_time
Zeitspanne=batt_hist_time_span_tip_title
Legende anzeigen=batt_hist_show_legend
Keine Einblendung=batt_hist_overlay_none
Tragestatus=batt_hist_overlay_wearing
Verschieben und zoomen=batt_hist_tools_pan_and_zoom
Energie=hidden_mode_power
Neu starten=power_menu_reboot
Ausschalten=power_menu_shutdown
Ruhezustand=power_menu_sleep
Kommando=at_terminal_cmd_id
Nutzdaten=at_terminal_cmd_param
Seriennummer=system_serial
Eigene Bluetooth-Adresse=hidden_mode_bt_local_addr_change
Bluetooth-Adresse des Partners=hidden_mode_bt_peer_addr_change
Umbenennen=rename
Neuer Bluetooth-Name=rename_label
Gerätename bestätigt.=rename_ok_title
Firmware-Katalog=fw_select_header
Firmware installieren=fw_select_install
Download läuft …=fw_select_downloading
Bitte warten …=please_wait
Protokoll wird gelesen …=coredump_header
Einstellungen=settings_header
Speichern=apply
Senden=at_terminal_send
Schließen=window_close
Equalizer=eq_header
Bass=eq_bass
Normal=nc_as_custom_vol_normal
Touchpad=touchpad_header
System=mainpage_system
"""


def german():
    source = open(f'{ROOT}/native/i18n.c').read()
    block = source[source.index('dict[][2] = {'):]
    block = block[:block.index('for (guint i')]
    text = r'((?:"(?:[^"\\]|\\.)*"\s*)+)'
    join = lambda s: ''.join(re.findall(r'"((?:[^"\\]|\\.)*)"', s))
    return {join(a): join(b)
            for a, b in re.findall(r'\{' + text + r',\s*' + text + r'\}', block)}


def load(path):
    entries = re.findall(r'x:Key="([^"]+)"[^>]*>(.*?)</', open(path, encoding='utf-8-sig').read(), re.S)
    return {k: ' '.join(html.unescape(v).split()) for k, v in entries}


def plain(text):
    return re.sub(r'[\s.…:]+$', '', text).casefold()


def main():
    folder = sys.argv[1]
    base = load(f'{folder}/en.axaml')
    own = german()
    table = dict(line.split('=', 1) for line in KEYS.strip().split('\n'))
    english = {}
    for key, value in base.items():
        english.setdefault(plain(value), key)
    for text, value in own.items():
        if text not in table and plain(value) in english:
            table[text] = english[plain(value)]
    missing = [k for k in table.values() if k and k not in base]
    if missing:
        sys.exit(f'unknown keys: {missing}')
    rows, count = [], {}
    for path in sorted(glob.glob(f'{folder}/*.axaml')):
        code = os.path.basename(path)[:-6]
        if code == 'de':
            continue
        words = load(path)
        for text, key in table.items():
            value = words.get(key, '') if key else ''
            # Placeholders have to match, English only fills what i18n.c lacks.
            holes = lambda t: sorted(re.findall(r'\{\d\}', t))
            if not value or holes(value) != holes(text) or (code != 'en' and value == base[key]):
                continue
            if code == 'ja' and re.search('[\uac00-\ud7a3]', value):
                continue  # The source has a few Korean leftovers here.
            value = re.sub(r'\s*(\.\.\.|…|:)$', '', value)
            if text.endswith('…'):
                value += ' …'
            if text.startswith('‹'):
                value = '‹  ' + value
            rows.append(f'{code}\t{text}\t{value}\n')
            count[code] = count.get(code, 0) + 1
    with open(f'{ROOT}/assets/languages.tsv', 'w', encoding='utf-8') as out:
        out.writelines(rows)
    print(len(own), 'texts,', len(table), 'mapped;', count)


main()
