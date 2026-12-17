#!/bin/sh
set -eu
root=$(CDPATH='' cd -P "$(dirname "$0")" && pwd)
printf '%s\n' 'OpenComanche   /   Choose a player' '' \
    '  1   Enhanced   Voxel HD desktop' \
    '  2   Faithful   Indexed DOS presentation' \
    '  3   OpenXR     Experimental headset cockpit' ''
printf 'Player [1]: '
IFS= read -r mode
case "$mode" in
    1|'') player=enhanced ;;
    2) player=faithful ;;
    3) player=openxr ;;
    *) echo 'Enter 1, 2 or 3.' >&2; exit 1 ;;
esac
if [ -z "${COMANCHE_INSTALL:-}" ]; then
    printf 'Installed game folder containing COMANCHE.EXE: '
    IFS= read -r COMANCHE_INSTALL
fi
if [ -z "${COMANCHE_CD:-}" ]; then
    printf 'CD payload folder containing C1.DTA: '
    IFS= read -r COMANCHE_CD
fi
if [ -z "$COMANCHE_INSTALL" ] || [ -z "$COMANCHE_CD" ] ||
   [ ! -f "$COMANCHE_INSTALL/COMANCHE.EXE" ] || [ ! -f "$COMANCHE_INSTALL/COMANCHE.NAM" ] ||
   [ ! -f "$COMANCHE_CD/C1.DTA" ]; then
    echo 'Check the installation and CD folders. Original game data is required.' >&2
    exit 1
fi
profile="${XDG_DATA_HOME:-$HOME/.local/share}/OpenComanche/$player"
printf 'Profile: %s\n' "$profile"
exec "$root/comanche_$player" "$COMANCHE_INSTALL" "$COMANCHE_CD" "$profile"
