#!/usr/bin/env bash
# Lays out a release folder (see BUILDING.md, step 7) and zips it.
#
# usage: make_release.sh <version> <GameAssembly.dll> <overlay.7z> <gosr_patch.exe> <7-Zip dir> <out dir>
#   7-Zip dir: holds 7z.exe, 7z.dll and License.txt (7-Zip 24 or newer)
#   UNITY_WIN64: the Windows player files (WindowsPlayer.exe, UnityPlayer.dll, ...)
# Writes <out dir>/GoSRecomp-<version>/ and <out dir>/GoSRecomp-<version>.zip.
set -euo pipefail
VERSION="${1:?usage: make_release.sh <version> <GameAssembly.dll> <overlay.7z> <gosr_patch.exe> <7-Zip dir> <out dir>}"
GAME_ASSEMBLY="$2" OVERLAY="$3" PATCHER="$4" SEVENZIP="$5" OUT="$6"
P="${UNITY_WIN64:?set UNITY_WIN64 to the Windows player files}"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
DIR="$OUT/GoSRecomp-$VERSION"

rm -rf "$DIR" "$OUT/GoSRecomp-$VERSION.zip"
mkdir -p "$DIR/_tools"
cp "$P/WindowsPlayer.exe" "$DIR/GoS.exe"
cp "$P/UnityPlayer.dll" "$P/baselib.dll" "$P/UnityCrashHandler64.exe" "$DIR/"
cp "$GAME_ASSEMBLY" "$DIR/GameAssembly.dll"
cp "$ROOT/packaging/windows/Setup.bat" "$ROOT/packaging/windows/Play.bat" "$ROOT/packaging/windows/Play with crash log.bat" \
   "$ROOT/packaging/windows/gosr.ini" "$ROOT/packaging/windows/README.txt" "$DIR/"
cp "$ROOT/LICENSE" "$ROOT/THIRD_PARTY_NOTICES.md" "$DIR/"
cp "$SEVENZIP/7z.exe" "$SEVENZIP/7z.dll" "$SEVENZIP/License.txt" "$DIR/_tools/"
cp "$PATCHER" "$DIR/_tools/gosr_patch.exe"
cp "$OVERLAY" "$DIR/_tools/overlay.7z"
(cd "$OUT" && "$SEVENZIP/7z.exe" a -tzip -mx=9 "GoSRecomp-$VERSION.zip" "GoSRecomp-$VERSION" > /dev/null)
echo "$OUT/GoSRecomp-$VERSION.zip"
