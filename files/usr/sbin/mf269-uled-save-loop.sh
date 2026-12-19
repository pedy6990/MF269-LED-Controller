#!/bin/sh

SECTIONS="wifi_blue wifi_orange network_blue network_orange"

while true; do
    changed=0

    for section in $SECTIONS; do
        pending="/tmp/mf269-leds-$section.pending"
        work="$pending.work"

        [ -f "$pending" ] || continue
        mv "$pending" "$work" 2>/dev/null || continue

        value="$(cat "$work" 2>/dev/null)"

        case "$value" in
            ''|*[!0-9]*)
                rm -f "$work"
                continue
                ;;
        esac

        [ "$value" -le 255 ] 2>/dev/null || {
            rm -f "$work"
            continue
        }

        old="$(uci -q get "mf269-leds.$section.brightness" 2>/dev/null || true)"

        if [ "$old" != "$value" ]; then
            uci set "mf269-leds.$section.brightness=$value"
            changed=1
        fi

        rm -f "$work"
    done

    if [ "$changed" = "1" ]; then
        uci commit mf269-leds
    fi

    sleep 3
done
