#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
APP="${APP:-$PWD/release/Cry of Fear.app}"
C="$APP/Contents"
F="$C/Frameworks"
R="$C/Resources"
if [ -e "$R/cryoffear" ] || [ -L "$R/cryoffear" ]; then
  echo "This app contains local game data. Choose a separate APP path for the runtime build." >&2
  exit 1
fi
mkdir -p "$C/MacOS" "$F" "$R/Notices"
clang -arch arm64 -O2 -fobjc-arc -Wall -framework Cocoa -Wl,-rpath,@executable_path/../Frameworks native/main.m -o "$C/MacOS/Cry of Fear"
if [ ! -e "$F/SDL2.framework/SDL2" ]; then
  cp -R SDL2.framework "$F/"
  lipo SDL2.framework/Versions/A/SDL2 -thin arm64 -output "$F/SDL2.framework/Versions/A/SDL2"
  codesign --force -s - "$F/SDL2.framework"
fi
for file in engine/build/{engine/libxash,filesystem/filesystem_stdio,ref/gl/libref_gl,3rdparty/mainui/libmenu}.dylib client/build/{cl_dll/client_arm64,dlls/hl_arm64}.dylib; do
  t="$F/$(basename "$file")"
  cp "$file" "$t"
  install_name_tool -id "@rpath/$(basename "$file")" "$t"
  strip -S -x "$t"
  codesign --force -s - "$t"
done
cp engine/build/3rdparty/extras/extras.pk3 "$R/"
cp client/LICENSE "$R/Notices/HLSDK.txt"
cp port/LICENSE "$R/Notices/GPL-3.txt"
cp client/freevgui/LICENSE "$R/Notices/FreeVGUI.txt"
cp SDL2.framework/Resources/License.txt "$R/Notices/SDL2.txt"
for file in libbacktrace/libbacktrace/LICENSE vorbis/vorbis-src/COPYING mainui/miniutl/LICENSE opus/opus/COPYING mpg123/mpg123/COPYING libogg/libogg/COPYING mbedtls/mbedtls/LICENSE opusfile/opusfile/COPYING; do
  cp "engine/3rdparty/$file" "$R/Notices/${file%%/*}.txt"
done
if [ -e ffmpeg-src/COPYING.LGPLv2.1 ]; then cp ffmpeg-src/COPYING.LGPLv2.1 "$R/Notices/FFmpeg.txt"; fi
if [ -e native/Game.icns ]; then cp native/Game.icns "$R/"; fi
python3 - "$C/Info.plist" <<'PY'
import plistlib, sys
info=dict(CFBundleName='Cry of Fear', CFBundleDisplayName='Cry of Fear', CFBundleExecutable='Cry of Fear',
 CFBundleIdentifier='local.cof.native.arm64', CFBundlePackageType='APPL',CFBundleShortVersionString='0.1.3',
 CFBundleVersion='4',CFBundleInfoDictionaryVersion='6.0',CFBundleIconFile='Game.icns',
 LSApplicationCategoryType='public.app-category.games',LSMultipleInstancesProhibited=True,NSHighResolutionCapable=True,
 LSMinimumSystemVersion='27.2',NSPrincipalClass='NSApplication',
 NSHumanReadableCopyright='Game © Team Psykskallar. Unofficial ARM64 preview. Engine by Xash3D FWGS and SiemON-SMX. macOS patches by dolyq-sq.')
with open(sys.argv[1],'wb') as f: plistlib.dump(info,f)
PY
codesign --force -s - "$APP"
python3 verify-app.py --runtime-only "$APP"
