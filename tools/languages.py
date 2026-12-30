"""Build assets/languages.tsv from GalaxyBudsClient's i18n directory.

Usage: python3 -I tools/languages.py PATH/i18n
English labels are the lookup keys. Keep local German translations.
"""
import glob, html, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KEYS = """
Custom actions are only available while this app is active in the background.=cact_notice_content_p1
Are you sure you want to reset your earbuds to factory settings? This will remove all data and settings from your earbuds. Make sure both earbuds are turned on before continuing.=factory_confirmation
Disable version checks and show older firmwares in list (may cause unexpected issues; advanced users only)=fw_select_downgrade_desc
Temporarily enables the physical UART port on the PCB of the current target device for debugging purposes=hidden_mode_uart_desc
Shutdown, reboot or put the current target device to sleep=hidden_mode_power_desc
Some changes made on this page cannot be restored by a factory reset. Not all models support these settings.=hidden_mode_warning_desc
Say 'Hey Bixby!' to activate. The activation phrase may be different with some language settings. The remap configuration is only active on this device. If you connect your earbuds to a Samsung device, voice wakeup will activate Bixby normally. On other devices than this device and non-Samsung phones, this feature won't trigger any action.=bixby_remap_note
If your device is running Samsung OneUI, you should use Samsung's official method to rename your earbuds in the system settings. Otherwise, there will be connection issues while setting a new name.=rename_warn_oneui
This Galaxy Buds Manager is unofficial and not affiliated with Samsung in any way. This program is designed to provide much more functionality over the official Samsung Wearable app. Some features such as 'Game Mode' only work on Samsung phones and cannot be enabled on PCs.=welcome_textblock_p1
Credits=credits_header
Noise control=nc_header
Find my earbuds=fmg_header
Paired devices=devices_header
Welcome!=welcome_textblock_header
Hint=hint
Help=help
Important=important
Off=off
On=darkmode_enabled
Both=both
Disconnected=placement_disconnected
Left: {0}, Right: {1}=value_left_right_inline
No data stored=no_data_stored
Not available=not_available
Enable ambient sound=as_enable
Hear your surroundings=as_header_description
Ambient sound settings=nc_as_header
Advanced customization=nc_as_custom
Customize ambient sound settings=nc_as_custom_description
Active noise cancelling=anc
Reduce background noises=nc_as_anc_description
Adaptive=adaptive
Automatically blend ANC and ambient sound based on your surroundings=nc_adaptive_description
High sensitivity=nc_anc_level
Stronger noise cancelling effect=nc_anc_level_description
Noise cancelling strength=nc_anc_strength
Noise controls normally require two earbuds to prevent discomfort, enable this to allow it with only one earbud=nc_one_earbud_description
Auto pause and resume=nc_auto_pause
Pause media playback when removing an earbud and resume when worn again=nc_auto_pause_description
Conversation detection=nc_voicedetect
When your voice is detected, automatically turn on Ambient sound and lower media volume to make conversation easier=nc_voicedetect_description
Conversation timeout=nc_voicedetect_timeout
Revert settings when your voice is not detected for a certain amount of time=nc_voicedetect_timeout_description
{0} seconds=nc_voicedetect_timeout_item
Adaptive volume=nc_adaptive_volume
Automatically adjust the media volume based on your environment=nc_adaptive_volume_description
Siren detection=nc_siren_detect
Lower the media volume automatically when a siren is detected nearby=nc_siren_detect_description
Reduce the volume of loud noises in ambient sound mode=nc_loud_sound_reduction_description
Ambient sound volume=as_volume
Extra-high ambient volume=as_extrahigh
Adds an extra volume level to the Ambient Volume slider=as_extrahigh_description
Voice focus=as_voicefocus
Make voices stand out more=as_voicefocus_description
Very low=as_scale_very_low
Low=as_scale_low
Moderate=as_scale_moderate
High=as_scale_high
Extra loud=as_scale_extraloud
Ambient sound volume (left)=nc_as_custom_volume_l
Ambient sound volume (right)=nc_as_custom_volume_r
Ambient sound tone=nc_as_custom_tone
Neutral=nc_as_custom_tone_neutral
Boost voices in front of you=nc_as_voice_boost
Wear at least one earbud and end any calls before adjusting this setting.=nc_as_voice_boost_description
Apply EQ audio filters=eq_enable_description
Bass Boost=eq_bass
Soft=eq_soft
Dynamic=eq_dynamic
Clear=eq_clear
Treble Boost=eq_treble
Optimize the sound automatically based on the fit of the earbuds=eq_adaptive_description
Left/right sound balance=eq_stereo_balance
{0}% left; {1}% right=eq_stereo_balance_value
Lock touchpad=touchpad_lock
Left long-press action=touchpad_left_action
Right long-press action=touchpad_right_action
Built-in touch action=touchpad_default_action
Voice assistant=touchoption_voice
Quick ambient sound=touchoption_quickambientsound
Ambient sound=touchoption_ambientsound
Volume=touchoption_volume
Switch noise controls=touchoption_switch_noisecontrols
Spotify (Android only)=touchoption_spotify
Custom action …=touchoption_custom
Custom action=cact_action
Define a custom long-press action=cact_header
Noise control switching mode (Left)=touchpad_noise_control_mode_l
Noise control switching mode (Right)=touchpad_noise_control_mode_r
Choose modes to cycle through=touchpad_noise_control_mode_desc
ANC ↔ Ambient sound=touchpad_noise_control_mode_anc_amb
ANC ↔ Off=touchpad_noise_control_mode_anc_off
Ambient sound ↔ Off=touchpad_noise_control_mode_amb_off
ANC ↔ Adaptive=touchpad_noise_control_mode_anc_adaptive
Ambient sound ↔ Adaptive=touchpad_noise_control_mode_amb_adaptive
Adaptive ↔ Off=touchpad_noise_control_mode_adaptive_off
ANC ↔ Ambient sound ↔ Off=touchpad_noise_control_mode_anc_amb_off
ANC ↔ Adaptive ↔ Ambient sound=touchpad_noise_control_mode_anc_adaptive_amb
ANC ↔ Adaptive ↔ Off=touchpad_noise_control_mode_anc_adaptive_off
Ambient sound ↔ Adaptive ↔ Off=touchpad_noise_control_mode_amb_adaptive_off
All modes=touchpad_noise_control_mode_all
Single tap=touchpad_gesture_single
Play or pause track=touchpad_gesture_single_desc
Double tap=touchpad_gesture_double
Play next track=touchpad_gesture_double_desc
Triple tap=touchpad_gesture_triple
Play previous track=touchpad_gesture_triple_desc
Touch and hold=touchpad_gesture_hold
Execute custom action=touchpad_gesture_hold_desc
Swipe=touchpad_gesture_swipe
Swipe up or down to adjust the volume=touchpad_gesture_swipe_desc
Double tap during call=touchpad_gesture_double_for_call
Touch and hold during call=touchpad_gesture_hold_for_call
Double-tap earbud edge=touchpad_double_tap_volume
Double-tap the edge of the left or right earbud to turn the volume down or up=touchpad_double_tap_volume_description
Resume playback if the earbuds are worn=adv_resume_playback
Sends a global play/pause state change event when at least one of the proximity sensors is covered (Desktop only)=adv_resume_playback_desc
Pause playback if earbuds are taken off=adv_pause_playback
Sends a global play/pause state change event when both of the proximity sensors are uncovered (Desktop only)=adv_pause_playback_desc
Voice commands=adv_voice_commands
Auto switch left and right=adv_automatic_ear_detection
Assign left and right audio channels based on which ear each earbud is in.=adv_automatic_ear_detection_desc
Seamless earbud connection=adv_seamless
Switch quickly to nearby devices without disconnecting your earbuds or turning on pairing mode=adv_seamless_desc
Relieve pressure with ambient sound=adv_passthrough
This can prevent a feeling of stuffiness or compression when you're not using active noise canceling=adv_passthrough_desc
Use ambient sound during calls=adv_sidetone
Hear your own voice more clearly while on the phone=adv_sidetone_desc
In-ear detection for calls=adv_callpath
Play calls through your earbuds when they're in your ears and through your computer speaker when they're not=adv_callpath_desc
Sharpen call sound=adv_extra_clear_call
Boost call clarity. Most useful when you're somewhere noisy and using earbuds. Uses more battery.=adv_extra_clear_call_desc
Game mode=adv_adjust_sound_sync
Minimize audio latency (only works when using SSC bluetooth codec)=adv_adjust_sound_sync_desc
Keyboard hotkeys=hotkey_header
Define custom keyboard hotkeys to remote-control your earbuds=adv_hotkey_desc
Remap Bixby wakeup=adv_bixby_remap
Define what should happen when you say 'Hey Bixby!'=adv_bixby_remap_desc
Enable Bixby wakeup=bixby_remap_enable
Launch Bixby on your Samsung phone or execute a custom action on this PC when woken up=bixby_remap_enable_desc
Bixby wakeup language=bixby_remap_lang
Change the language used for the activation phrase=bixby_remap_lang_desc
Custom wakeup action=bixby_remap_action
Define what should happen when you activate Bixby on this device=bixby_remap_action_desc
Earbud fit test=mainpage_fit_test
Check whether your earbuds are seated correctly=gft_desc
Please wear both earbuds.=gft_warning
Good fit=gft_good
Bad fit=gft_bad
Test failed=gft_fail
Rename earbuds=rename
This will rename earbuds for all devices.=rename_desc
New device name=rename_label
Enter new name …=rename_hint
Important information for OneUI users=rename_warn_oneui_title
Please remove both earbuds from your ears.=fmg_warning_both
Please remove the left earbud from your ear.=fmg_warning_left
Please remove the right earbud from your ear.=fmg_warning_right
Stop find my earbuds=event_stop_find
Manage SmartThings Find data=fmg_smart_things_find_manage
View and manage your SmartThings Find data stored on your earbuds=fmg_smart_things_find_manage_desc
Open SmartThings Find website=fmg_smart_things_find_open
Track your earbuds online. Requires a Samsung account and the official SmartThings Find app to be set-up.=fmg_smart_things_find_open_desc
Your earbuds are not linked to the Samsung SmartThings Find network.=smart_things_find_no_link
Initialization vector (IV)=smart_things_find_iv
Secret key=smart_things_find_secret_key
SmartThings Find token=smart_things_find_fmm_token
Region=smart_things_find_region
Delete SmartThings Find configuration=smart_things_find_clear
Remove Samsung Account related data from your earbuds=smart_things_find_clear_desc
Verify if all modules of your earbuds are functioning properly=system_selftest_desc
All checks have passed=selftest_pass_long
Factory reset=system_factory_reset
Restore your earbuds to their factory settings and disconnect=system_factory_reset_desc
Disconnect your earbuds from this PC and make it visible to other devices=system_pairing_mode_desc
Spatial sensor test=system_spatial
Read spatial head-tracking data used for 3D audio=system_spatial_desc
Download trace and coredumps=system_trace_core_dump
Retrieve raw debugging data from your earbuds=system_trace_core_dump_desc
Usage & metering reports=system_usage_reports
View usage reports provided by the earbuds=system_usage_reports_desc
Metering report=usage_reports_metering
Total battery capacity=metering_total_batt_capacity
Music playback usage time (A2DP)=metering_a2dp_time
Call usage time (eSCO)=metering_esco_time
Battery statistics=system_battery_statistics
Collect & view battery usage statistics=system_battery_statistics_desc
Hidden system settings=system_hidden_at_mode
Edit hidden settings such as serial numbers and UART state=system_hidden_at_mode_desc
Install firmware updates=system_flasher
Upgrade, downgrade, or flash custom firmware binaries=system_flasher_desc
View system information=system_info
Display detailed information about your earbuds=system_info_desc
System information=system_header
Hardware version=system_hwver
Software version=system_swver
Touch firmware version=system_touchver
Protocol revision=system_protover
Case software version=system_cradle_swver
Case serial number=system_cradle_serial
Bluetooth addresses=system_btaddr
Local address: {0}, Peer address: {1}=system_btaddr_template
Build string=system_build_info
Device SKUs=system_sku
Battery type=system_battery_type
Waiting for response …=system_waiting_for_device
Enable Head Tracking=spatial_enable
Activates internal motion sensors to track head orientation=spatial_enable_desc
Recenter Heading=spatial_recenter
Stop 360 Audio Demo=spatial_demo_stop
360 Audio=page_spatial_audio
Plays an interactive spatial chime that moves in 3D around you as you turn your head=spatial_demo_desc
Tracking active=spatial_tracking_active
Tracking stopped=spatial_tracking_inactive
Raw quaternion vector=spatial_dump_quaternion
Virtual Soundstage Width=spatial_speaker_angle
Adjusts the stereo angle of the virtual front speakers=spatial_speaker_angle_desc
Room Ambience=spatial_ambience
Simulates studio acoustic reflections to externalize sound=spatial_ambience_desc
Broadcast via OSC (DAWs / Plugins)=spatial_broadcast_osc
Sends real-time yaw, pitch, roll and quaternion to localhost:9000=spatial_broadcast_osc_desc
Broadcast to Games (OpenTrack)=spatial_broadcast_opentrack
Sends FreeTrack / OpenTrack UDP packets to localhost:4242 for flight/driving sims=spatial_broadcast_opentrack_desc
System-Wide 360 Audio=spatial_system_audio
Applies 360 head tracking to all system sound (Spotify, YouTube, movies, games)=spatial_system_audio_desc
Manage paired devices=devices_settings_link
Add, remove, or select a primary device=devices_settings_link_desc
New=devices_new
Select=devices_select_inactive
Selected=devices_select_active
Delete=devices_delete
No paired devices found=devsel_nodevices_title
Dark mode=settings_darkmode
Use a darker color scheme=settings_darkmode_description
On, with blur effect=darkmode_blur_enabled
Use system setting=darkmode_system
Window blur strength=settings_blurstrength
Accent color=settings_accent
Choose a custom accent color=settings_accent_description
Change the app language=settings_localization_description
Earbud color override=settings_color_override
Change the displayed color of your earbuds in the app=settings_color_override_description
Use realistic earbud images=settings_realistic_earbud_icons
Display realistic & color-aware images of your earbuds, if they support it=settings_realistic_earbud_icons_description
Navigation sidebar=settings_nav_sidebar
Show or collapse the navigation buttons on the left hand side=settings_nav_sidebar_description
Tray icon & startup=settings_tray_settings
Minimize to tray=settings_minimize_tray
Keep in background instead of terminating the app=settings_minimize_tray_description
Dynamic tray icon=settings_dyn_tray_mode
Display the battery status in the tray icon=settings_dyn_tray_mode_description
Show lowest battery level=settings_dyn_tray_mode_battery_min
Show average battery level=settings_dyn_tray_mode_battery_avg
Launch on boot=settings_autostart
Start minimized on system boot=settings_autostart_description
Connection popup=settings_connpopup
Enable popup on connection=settings_cpopup_enable
Display a small notification popup informing about battery levels when the Buds are connected=settings_cpopup_enable_description
Compact mode=settings_cpopup_compact
Hide the header of the popup to save space=settings_cpopup_compact_description
Position=settings_cpopup_position
Select the position of the connection popup=settings_cpopup_position_description
Show demo popup=settings_cpopup_demo
Unlock multipoint without a Samsung account=settings_multipoint_auto
Your earbuds normally drop your phone as soon as a non-Samsung device connects, unless the Galaxy Wearable app is signed in. Enabling this writes the missing version marker to your earbuds every time they connect, which lets both devices stay connected. The earbuds keep the marker only until they power down, so putting them back in the case clears it.=settings_multipoint_auto_description
Apply now=settings_multipoint_apply
Write the marker again. Your earbuds will briefly disconnect and reconnect.=settings_multipoint_apply_description
Developer options=settings_devmode
Bluetooth traffic inspector and other developer tools=settings_devmode_description
Visit this project on GitHub=credits_github
Developer=credits_developer
Contributors=credits_contributor
Translators=credits_translator
Sponsor this project=credits_sponsor
Visit my Ko-fi page to support me!=credits_kofi
Set-up your earbuds=welcome_register
Choose and register your pair of Galaxy Buds=welcome_register_desc
Connecting …=connlost_connecting
How to troubleshoot connection issues=connlost_troubleshoot_title
Firmware updates=fw_select_header
Install=fw_select_install_short
Refresh=fw_select_refresh
Open …=fw_select_from_disk_short
No updates found=fw_select_no_results_short
Allow firmware downgrading=fw_select_downgrade
Assign new hotkey=hotkey_add
Edit existing hotkey=hotkey_edit_long
No hotkeys assigned=hotkey_empty
Edit=hotkey_edit
Action=hotkey_edit_action
Keys=hotkey_edit_keys
Mouse controls=batt_hist_control_tip_title
Tools=batt_hist_tools_tip_title
Overlays=batt_hist_overlay_tip_title
Noise controls=batt_hist_overlay_noise_controls
Proceed with caution=hidden_mode_warning
Enable UART port=hidden_mode_uart
Power menu=hidden_mode_power
Change serial number=hidden_mode_serial_change
Change DID number & color=hidden_mode_did_change
Change SKU code=hidden_mode_sku_change
Change peer Bluetooth address=hidden_mode_bt_peer_addr_change
Change local Bluetooth address=hidden_mode_bt_local_addr_change
Hidden command terminal=hidden_mode_terminal
Send custom AT commands to the current target device=hidden_mode_terminal_desc
Home=mainpage_header
Advanced settings=adv_header
Equalizer=eq_header
Wearing=placement_wearing
Idle=placement_not_wearing
Case=case
Touchpad=touchpad_header
Decline call=touchpad_gesture_hold_for_call_desc
Answer call or end call=touchpad_gesture_double_for_call_desc
Noise controls with one earbud=nc_one_earbud
Adaptive EQ=eq_adaptive
Loud sound reduction=nc_loud_sound_reduction
Play 360 Audio Demo=spatial_demo_play
Start/stop find my earbuds=event_start_stop_find
Start find my earbuds=event_start_find
Configuration overwritten=smart_things_find_write_ok
Serial numbers=system_serial
Self test=selftest_header
Run self test=system_selftest
Pairing mode=event_paring_mode
Usage report=usage_reports_usage
No response from earbuds=system_no_response
Connection lost=connlost
Manual device selection=manualpair_title
Appearance=settings_appearance
Language=settings_localization_disable
None=event_none
Play/pause media=event_media_play_pause
Play media=event_media_play
Toggle ambient sound=event_ambient_toggle
Ambient volume up=event_ambient_volume_up
Ambient volume down=event_ambient_volume_down
Toggle double-edge touch feature=event_double_edge_touch_toggle
Display battery popup=event_display_battery_popup
Show/hide manager window=event_manager_visible
Iterate equalizer presets=event_eq_switch
Run external program=touchoption_custom_external_app
Press hotkey=touchoption_custom_trigger_hotkey
Please enter a key-combination (hold down) …=hotrec_content
Host device=batt_hist_overlay_host_device
Measure level=batt_hist_tools_measure_battery
Measure time=batt_hist_tools_measure_time
Time span=batt_hist_time_span_tip_title
Show legend=batt_hist_show_legend
No overlay=batt_hist_overlay_none
Wear state=batt_hist_overlay_wearing
Pan & zoom=batt_hist_tools_pan_and_zoom
Reboot=power_menu_reboot
Shutdown=power_menu_shutdown
Factory sleep mode=power_menu_sleep
Command id=at_terminal_cmd_id
Command parameter (optional)=at_terminal_cmd_param
Earbuds renamed=rename_ok_title
Install firmware=fw_select_install
Downloading …=fw_select_downloading
Please wait …=please_wait
Dumping data …=coredump_header
Settings=settings_header
Apply=apply
Send=at_terminal_send
Close=window_close
Normal=nc_as_custom_vol_normal
System=mainpage_system
"""


def load(path):
    entries = re.findall(r'x:Key="([^"]+)"[^>]*>(.*?)</', open(path, encoding='utf-8-sig').read(), re.S)
    return {k: ' '.join(html.unescape(v).split()) for k, v in entries}


def plain(text):
    return re.sub(r'[\s.…:]+$', '', text).casefold()


def main():
    folder = sys.argv[1]
    base = load(f'{folder}/en.axaml')
    with open(f'{ROOT}/assets/languages.tsv', encoding='utf-8') as data:
        local = [line for line in data if line.startswith('de\t')]
    own = [line.split('\t')[1] for line in local]
    table = dict(line.rsplit('=', 1) for line in KEYS.strip().split('\n'))
    english = {}
    for key, value in base.items():
        english.setdefault(plain(value), key)
    for text in own:
        if text not in table and plain(text) in english:
            table[text] = english[plain(text)]
    missing = [k for k in table.values() if k and k not in base]
    if missing:
        sys.exit(f'unknown keys: {missing}')
    rows, count = local, {}
    for path in sorted(glob.glob(f'{folder}/*.axaml')):
        code = os.path.basename(path)[:-6]
        if code in ('de', 'en'):
            continue
        words = load(path)
        for text, key in table.items():
            value = words.get(key, '') if key else ''
            # Placeholders have to match.
            holes = lambda t: sorted(re.findall(r'\{\d\}', t))
            if not value or holes(value) != holes(text) or value == base[key]:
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
