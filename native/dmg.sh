#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
app="release/Cry of Fear.app"
output="release/Cry-of-Fear-Apple-Silicon.dmg"
python3 verify-app.py --runtime-only "$app"
if [[ -e "$output" || -e "$output.sha256" ]]; then
    echo "Move the previous DMG and checksum before rebuilding." >&2
    exit 1
fi
stage="$(mktemp -d "$PWD/release/.dmg.XXXXXX")"
trap 'rm -rf "$stage"' EXIT
mkdir "$stage/image"
ditto --noextattr --noacl --norsrc "$app" "$stage/image/Cry of Fear.app"
python3 verify-app.py --runtime-only "$stage/image/Cry of Fear.app"
ln -s /Applications "$stage/image/Applications"
hdiutil create -quiet -fs HFS+ -format UDZO -volname "Cry of Fear" \
    -srcfolder "$stage/image" "$stage/runtime.dmg"
hdiutil verify -quiet "$stage/runtime.dmg"
mv "$stage/runtime.dmg" "$output"
(cd release && shasum -a 256 "${output##*/}" > "${output##*/}.sha256")
cat "$output.sha256"
