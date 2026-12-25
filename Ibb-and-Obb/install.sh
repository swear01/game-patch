#!/bin/bash
# Usage: install.sh install|restore GAME_DIR [BOTTLE]
set -euo pipefail
usage() { echo "usage: install.sh install|restore GAME_DIR [BOTTLE]" >&2; exit 1; }
[ $# -ge 2 ] && [ -f "$2/ibbobb.exe" ] || usage
action="$1" game=$(cd "$2" && pwd) bottle="${3:-Steam}"
cd "$(dirname "$0")"
wine=/Applications/CrossOver.app/Contents/SharedSupport/CrossOver/bin/wine
key='HKCU\Software\Wine\AppDefaults\ibbobb.exe\DllOverrides'
dll="$game/opengl32.dll"
ours() { grep -aq 'ibb-and-obb proxy' "$1"; }
unset_override() {
  if "$wine" --bottle "$bottle" reg query "$key" /v "$1" >/dev/null 2>&1; then
    "$wine" --bottle "$bottle" reg delete "$key" /v "$1" /f
  fi
}
if pgrep -f 'ibbandobb.ibbobb\.exe' >/dev/null; then echo "Close the game first." >&2; exit 1; fi
"$wine" --bottle "$bottle" reg query 'HKCU\Software\Wine' >/dev/null || { echo "Cannot use bottle $bottle" >&2; exit 1; }
case "$action" in
  install)
    ours build/opengl32.dll || { echo "Run build.sh first." >&2; exit 1; }
    if [ -e "$dll" ] && ! ours "$dll"; then echo "$dll is not from this patch; leaving it alone." >&2; exit 1; fi
    cp build/opengl32.dll "$dll.new"
    mv -f "$dll.new" "$dll"
    "$wine" --bottle "$bottle" reg add "$key" /v opengl32 /d native,builtin /f
    "$wine" --bottle "$bottle" reg add "$key" /v gameoverlayrenderer /d "" /f
    ;;
  restore)
    unset_override opengl32
    unset_override gameoverlayrenderer
    if [ -e "$dll" ] && ! ours "$dll"; then echo "$dll is not from this patch; kept." >&2; else rm -f "$dll"; fi
    rm -f "$game/ibbfix.log"
    ;;
  *) usage ;;
esac
