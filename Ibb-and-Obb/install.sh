#!/bin/bash
# Usage: install.sh install|restore GAME_DIR [BOTTLE]
set -euo pipefail
cd "$(dirname "$0")"
action="${1:-}" game="${2:-}" bottle="${3:-Steam}"
wine=/Applications/CrossOver.app/Contents/SharedSupport/CrossOver/bin/wine
key='HKCU\Software\Wine\AppDefaults\ibbobb.exe\DllOverrides'
[ -f "$game/ibbobb.exe" ] || { echo "usage: install.sh install|restore GAME_DIR [BOTTLE]" >&2; exit 1; }
if pgrep -f 'ibbandobb.ibbobb\.exe' >/dev/null; then echo "Close the game first." >&2; exit 1; fi
dll="$game/opengl32.dll"
if [ -e "$dll" ] && ! grep -aq 'ibbfix\.log' "$dll"; then
  echo "$dll is not from this patch; leaving it alone." >&2; exit 1
fi
case "$action" in
  install)
    cp build/opengl32.dll "$dll"
    "$wine" --bottle "$bottle" reg add "$key" /v opengl32 /d native,builtin /f
    "$wine" --bottle "$bottle" reg add "$key" /v gameoverlayrenderer /d "" /f
    ;;
  restore)
    rm -f "$dll" "$game/ibbfix.log"
    "$wine" --bottle "$bottle" reg delete "$key" /v opengl32 /f || true
    "$wine" --bottle "$bottle" reg delete "$key" /v gameoverlayrenderer /f || true
    ;;
  *) echo "usage: install.sh install|restore GAME_DIR [BOTTLE]" >&2; exit 1 ;;
esac
