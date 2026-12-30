#!/system/bin/sh
LOG=/data/local/tmp/agate_postboot.log
if ! ( : >> "$LOG" ) 2>/dev/null; then LOG=/dev/null; fi
echo "=== postboot start $(date) uid=$(id) ctx=$(id -Z) ===" > "$LOG"
chmod 0644 "$LOG" 2>/dev/null || true

neutralize_theme() {
    CUR_THEME=$(/system/bin/settings get secure theme_customization_overlay_packages 2>/dev/null)
    NEED_FIX=0
    case "$CUR_THEME" in
        ""|"null"|"{}"|*"preset_brand"*|*"0A69FE"*|*"0a69fe"*)
            NEED_FIX=1
            ;;
        *"home_wallpaper"*)
            case "$CUR_THEME" in
                *"system_palette"*) ;;
                *"TONAL_SPOT"*) NEED_FIX=1 ;;
            esac
            ;;
    esac
    if [ "$NEED_FIX" -eq 1 ]; then
        SHAPE=$(echo "$CUR_THEME" | /system/bin/sed -n 's/.*"android\.theme\.customization\.adaptive_icon_shape":"\([^"]*\)".*/\1/p')
        if [ -n "$SHAPE" ]; then
            NEW_THEME="{\"android.theme.customization.adaptive_icon_shape\":\"$SHAPE\",\"android.theme.customization.system_palette\":\"757575\",\"android.theme.customization.accent_color\":\"757575\",\"_applied_timestamp\":1798598000000,\"android.theme.customization.color_source\":\"preset\",\"android.theme.customization.color_index\":\"0\",\"android.theme.customization.theme_style\":\"MONOCHROMATIC\",\"android.theme.customization.trans_color_type\":\"PRESET_COLOR\",\"android.theme.customization.preset_name\":\"preset_neutral\"}"
        else
            NEW_THEME='{"android.theme.customization.system_palette":"757575","android.theme.customization.accent_color":"757575","_applied_timestamp":1798598000000,"android.theme.customization.color_source":"preset","android.theme.customization.color_index":"0","android.theme.customization.theme_style":"MONOCHROMATIC","android.theme.customization.trans_color_type":"PRESET_COLOR","android.theme.customization.preset_name":"preset_neutral"}'
        fi
        /system/bin/settings put secure theme_customization_overlay_packages "$NEW_THEME" >> "$LOG" 2>&1
        echo "neutralize_theme pass=$1 rc=$? shape=${SHAPE:-none}" >> "$LOG"
        /system/bin/am force-stop com.android.vending >/dev/null 2>&1 || true
        /system/bin/am force-stop com.android.chrome >/dev/null 2>&1 || true
        /system/bin/am force-stop com.google.android.apps.photos >/dev/null 2>&1 || true
    else
        echo "neutralize_theme pass=$1 kept existing theme" >> "$LOG"
    fi
}

sleep 5
for cmd in \
    "settings put system deviceLevelList v:1,c:3,g:3" \
    "settings delete system delete_system_dialer_package" \
    "cmd package install-existing --user 0 com.android.contacts" \
    "cmd package install-existing --user 0 com.android.incallui" \
    "pm grant com.android.incallui android.permission.READ_PHONE_STATE" \
    "cmd role add-role-holder --user 0 android.app.role.DIALER com.android.contacts" \
    "cmd role add-role-holder --user 0 android.app.role.SMS com.android.mms"
do
    echo "+ $cmd" >> "$LOG"
    /system/bin/$cmd >> "$LOG" 2>&1
    echo "  rc=$?" >> "$LOG"
done

neutralize_theme 1
sleep 10
neutralize_theme 2

echo "=== readback ===" >> "$LOG"
echo "secure.material_style=$(/system/bin/settings get secure material_style)" >> "$LOG"
echo "secure.material_style_selected=$(/system/bin/settings get secure material_style_selected)" >> "$LOG"
echo "secure.background_blur_enable=$(/system/bin/settings get secure background_blur_enable)" >> "$LOG"
echo "system.deviceLevelList=$(/system/bin/settings get system deviceLevelList)" >> "$LOG"
echo "DIALER=$(/system/bin/cmd role get-role-holders android.app.role.DIALER)" >> "$LOG"
echo "SMS=$(/system/bin/cmd role get-role-holders android.app.role.SMS)" >> "$LOG"
echo "THEME=$(/system/bin/settings get secure theme_customization_overlay_packages)" >> "$LOG"
chmod 0644 "$LOG" 2>/dev/null || true
