#!/bin/bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
for view in mansion bedroom; do
 if [ "$view" = mansion ]; then
  base='dist/Взаперти — 320 персонажи Mana.app';app='dist/Взаперти — особняк плавная камера.app';win='dist/Locked-Camera-Mansion-Windows';opt=--compare-640-pixel320-mana
 else
  base='dist/Взаперти — комната Essentials 320.app';app='dist/Взаперти — спальня плавная камера.app';win='dist/Locked-Camera-Bedroom-Windows';opt=--essentials-room
 fi
 ditto "$base" "$app"
 cp build/locked "$app/Contents/MacOS/locked-bin"
 install_name_tool -change /opt/homebrew/opt/sdl3/lib/libSDL3.0.dylib @executable_path/../Frameworks/libSDL3.0.dylib "$app/Contents/MacOS/locked-bin"
 install_name_tool -change /opt/homebrew/opt/sdl3_ttf/lib/libSDL3_ttf.0.dylib @executable_path/../Frameworks/libSDL3_ttf.0.dylib "$app/Contents/MacOS/locked-bin"
 printf '%s\n' '#!/bin/sh' 'HERE="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"' "exec \"\$HERE/locked-bin\" $opt \"\$@\"" > "$app/Contents/MacOS/locked"
 chmod +x "$app/Contents/MacOS/locked"
 /usr/libexec/PlistBuddy -c "Set :CFBundleIdentifier com.lockedvn.camera.${view}" "$app/Contents/Info.plist"
 /usr/libexec/PlistBuddy -c "Set :CFBundleName Locked Camera ${view}" "$app/Contents/Info.plist"
 rsync -a --delete --exclude '/exploration/characters/pose-sheet-movement.png' --exclude '/exploration/characters/pose-sheet-reactions.png' assets/ "$app/Contents/Resources/assets/"
 codesign --force --deep --sign - "$app"
 codesign --verify --deep --strict "$app"
 mkdir -p "$win"
 cp build/windows-cross/locked.exe "$win/locked.exe"
 rsync -a --exclude '/exploration/characters/pose-sheet-movement.png' --exclude '/exploration/characters/pose-sheet-reactions.png' assets/ "$win/assets/"
 printf '@echo off\r\ncd /d "%%~dp0"\r\nstart "" "locked.exe" %s\r\n' "$opt" > "$win/start.bat"
 ditto -c -k --keepParent "$win" "${win}-new.zip"
 mv "${win}-new.zip" "$win.zip"
done
