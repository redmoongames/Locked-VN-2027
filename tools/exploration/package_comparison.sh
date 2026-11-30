#!/bin/bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
BASE="dist/Взаперти — исследование v4.app"
for size in 320 480 640; do
  app="dist/Взаперти — сравнение ${size}.app"
  win="dist/Locked-Compare-${size}-Windows"
  rm -rf "$app" "$win"
  ditto "$BASE" "$app"
  cp build/locked "$app/Contents/MacOS/locked-bin"
  install_name_tool -change /opt/homebrew/opt/sdl3/lib/libSDL3.0.dylib @executable_path/../Frameworks/libSDL3.0.dylib "$app/Contents/MacOS/locked-bin"
  install_name_tool -change /opt/homebrew/opt/sdl3_ttf/lib/libSDL3_ttf.0.dylib @executable_path/../Frameworks/libSDL3_ttf.0.dylib "$app/Contents/MacOS/locked-bin"
  cat > "$app/Contents/MacOS/locked" <<EOF
#!/bin/sh
HERE="\$(CDPATH= cd -- "\$(dirname -- "\$0")" && pwd)"
exec "\$HERE/locked-bin" --compare-${size} "\$@"
EOF
  chmod +x "$app/Contents/MacOS/locked"
  /usr/libexec/PlistBuddy -c "Set :CFBundleIdentifier com.lockedvn.comparison${size}" "$app/Contents/Info.plist"
  /usr/libexec/PlistBuddy -c "Set :CFBundleName Locked Comparison ${size}" "$app/Contents/Info.plist"
  rsync -a --delete assets/ "$app/Contents/Resources/assets/"
  codesign --force --deep --sign - "$app" >/dev/null
  codesign --verify --deep --strict "$app"
  mkdir -p "$win"
  cp build/windows-cross/locked.exe "$win/locked.exe"
  rsync -a assets/ "$win/assets/"
  printf '@echo off\r\ncd /d "%%~dp0"\r\nstart "" "locked.exe" --compare-%s\r\n' "$size" > "$win/start.bat"
  ditto -c -k --keepParent "$win" "$win.zip"
done
