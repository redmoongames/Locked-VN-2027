#!/bin/bash
set -euo pipefail

root="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$root"
mac_build="${1:-build/macos-release}"
win_executable="${2:-build/windows-cross/locked.exe}"
output="${3:-dist}"
app_name='Взаперти — новый особняк'
win_name='Locked-Mansion-Windows-x64'

test -x "$mac_build/locked"
test -f "$mac_build/Info.plist"
test -f "$mac_build/CMakeCache.txt"
test -f "$win_executable"
test -f assets/exploration/rooms/mansion_props_320.tmj
otool -arch all -L "$mac_build/locked" | awk '
  /^[[:space:]]/ && $1 !~ /^\/(System\/Library|usr\/lib)\// {
    print "Unexpected non-system macOS dependency: " $1 > "/dev/stderr"
    failed = 1
  }
  END { exit failed }
'
file -b "$win_executable" | grep -q '^PE32+ .*x86-64'

mkdir -p "$output"
stage="$(mktemp -d "$output/.mansion-package.XXXXXX")"
app="$stage/$app_name.app"
win="$stage/$win_name"
app_destination="$output/$app_name.app"
cleanup() {
  if [[ -e "$stage/previous.app" && ! -e "$app_destination" ]]; then
    mv "$stage/previous.app" "$app_destination" || return
  fi
  rm -rf -- "$stage"
}
trap cleanup EXIT
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources" "$win"
cp "$mac_build/locked" "$app/Contents/MacOS/locked"
cp "$mac_build/Info.plist" "$app/Contents/Info.plist"
cp packaging/macos/locked.icns "$app/Contents/Resources/locked.icns"

chmod +x "$app/Contents/MacOS/locked"
/usr/libexec/PlistBuddy -c 'Set :CFBundleIdentifier com.lockedvn.mansion.props' "$app/Contents/Info.plist"
/usr/libexec/PlistBuddy -c "Set :CFBundleName $app_name" "$app/Contents/Info.plist"
/usr/libexec/PlistBuddy -c "Set :CFBundleDisplayName $app_name" "$app/Contents/Info.plist"
minimum_macos="$(sed -n 's/^CMAKE_OSX_DEPLOYMENT_TARGET:[^=]*=//p' "$mac_build/CMakeCache.txt")"
if [[ -n "$minimum_macos" ]]; then
  /usr/libexec/PlistBuddy -c "Set :LSMinimumSystemVersion $minimum_macos" "$app/Contents/Info.plist"
fi
rsync -a --exclude '.DS_Store' assets/ "$app/Contents/Resources/assets/"

codesign --force --deep --sign - "$app"
codesign --verify --deep --strict "$app"
env -u VZ_ASSETS SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software \
  "$app/Contents/MacOS/locked" --mansion-walk-test

cp "$win_executable" "$win/locked.exe"
rsync -a "$app/Contents/Resources/assets/" "$win/assets/"
printf '@echo off\r\ncd /d "%%~dp0"\r\nstart "" "locked.exe" --mansion-props %%*\r\n' > "$win/start.bat"
# Mark non-ASCII asset names as UTF-8 so Windows extracts the names unchanged.
python3 - "$win" "$stage/$win_name.zip" <<'PY'
from pathlib import Path
from sys import argv
from zipfile import ZIP_DEFLATED, ZipFile

source = Path(argv[1])
with ZipFile(argv[2], "w", ZIP_DEFLATED) as archive:
    for path in sorted(source.rglob("*")):
        if path.is_file():
            archive.write(path, path.relative_to(source.parent).as_posix())
PY
unzip -tq "$stage/$win_name.zip"

if [[ -e "$app_destination" ]]; then
  mv "$app_destination" "$stage/previous.app"
fi
mv "$app" "$app_destination"
mv -f "$stage/$win_name.zip" "$output/$win_name.zip"
printf '%s\n' "$app_destination" "$output/$win_name.zip"
