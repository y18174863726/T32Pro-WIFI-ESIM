
#!/bin/sh

CONFIG_FILE="/config/webrtc_serno_file.ini"
FORCE_ENABLE_SUB_RECORD=true

[ ! -f "$CONFIG_FILE" ] && exit 0

KEY="enable_sub_record"
TARGET="$FORCE_ENABLE_SUB_RECORD"
TMP="$CONFIG_FILE.tmp.$$"
changed=0
found=0

while read -r line; do
    case $line in
        ${KEY}=*)
            found=1
            val=${line#*=}
            if [ "$val" != "$TARGET" ]; then
                echo "${KEY}=$TARGET" >> "$TMP"
                changed=1
            else
                echo "$line" >> "$TMP"
            fi
            ;;
        *)
            echo "$line" >> "$TMP"
            ;;
    esac
done < "$CONFIG_FILE"

if [ "$found" -eq 0 ]; then
    echo "${KEY}=$TARGET" >> "$TMP"
    changed=1
fi

if [ "$changed" -eq 0 ]; then
    rm -f "$TMP"
else
    mv "$TMP" "$CONFIG_FILE"
    chmod 777 "$CONFIG_FILE"
fi
