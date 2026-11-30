#!/bin/bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
app='dist/Взаперти — комнаты разных размеров.app'
win='dist/Locked-Varied-Mansion-Windows'
test -d "$app/Contents/Frameworks"
test -d "$win"
cp build/locked "$app/Contents/MacOS/locked-bin"
install_name_tool -change /opt/homebrew/opt/sdl3/lib/libSDL3.0.dylib @executable_path/../Frameworks/libSDL3.0.dylib "$app/Contents/MacOS/locked-bin"
install_name_tool -change /opt/homebrew/opt/sdl3_ttf/lib/libSDL3_ttf.0.dylib @executable_path/../Frameworks/libSDL3_ttf.0.dylib "$app/Contents/MacOS/locked-bin"
printf '%s\n' '#!/bin/sh' 'HERE="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"' 'exec "$HERE/locked-bin" --furniture-mansion "$@"' > "$app/Contents/MacOS/locked"
chmod +x "$app/Contents/MacOS/locked"
rsync -a --delete --exclude '/exploration/characters/pose-sheet-movement.png' --exclude '/exploration/characters/pose-sheet-reactions.png' assets/ "$app/Contents/Resources/assets/"
codesign --force --deep --sign - "$app"
codesign --verify --deep --strict "$app"
cp build/windows-cross/locked.exe "$win/locked.exe"
rsync -a --delete --exclude '/exploration/characters/pose-sheet-movement.png' --exclude '/exploration/characters/pose-sheet-reactions.png' assets/ "$win/assets/"
printf '@echo off\r\ncd /d "%%~dp0"\r\nstart "" "locked.exe" --furniture-mansion\r\n' > "$win/start.bat"
ditto -c -k --keepParent "$win" "${win}-new.zip"
mv "${win}-new.zip" "$win.zip"
