#!/bin/bash
set -euo pipefail
out="$PWD/build/Grain_artefacts/Release"
stage=$(mktemp -d)
root="$stage/root"
prefix="$PWD/dist/nErosion-macOS-arm64"
mkdir -p dist "$root/Library/Audio/Plug-Ins/"{Components,VST3}
for spec in VST3:vst3:VST3 AU:component:Components; do
  IFS=: read -r format extension dest <<< "$spec"
  name="nErosion.$extension"
  bundle="$out/$format/$name"
  archive="$prefix-$format.zip"
  ditto "$bundle" "$root/Library/Audio/Plug-Ins/$dest/$name"
  ditto -c -k --keepParent --sequesterRsrc "$bundle" "$archive"
  ditto -x -k "$archive" "$stage/check"
  codesign --verify --strict "$stage/check/$name"
  cmp "$bundle/Contents/MacOS/nErosion" "$stage/check/$name/Contents/MacOS/nErosion"
done
pkgbuild --analyze --root "$root" "$stage/components.plist"
python - "$stage/components.plist" <<'PY'
import plistlib,sys
from pathlib import Path
path=Path(sys.argv[1])
entries=plistlib.loads(path.read_bytes())
assert len(entries)==2, entries
for item in entries:
    item["BundleIsRelocatable"]=False
    item["BundleOverwriteAction"]="upgrade"
path.write_bytes(plistlib.dumps(entries))
PY
sign=()
if [[ -n "${INSTALL_SIGN_ID:-}" ]]; then sign=(--sign "$INSTALL_SIGN_ID" --timestamp); fi
pkgbuild --root "$root" --install-location / --ownership recommended --identifier audio.ny1u.nerosion.pkg \
    --version 1.0.0 --component-plist "$stage/components.plist" "$stage/nErosion.pkg"
mkdir "$stage/resources"
xcrun swift mac/installer/art.swift "$stage/resources"
python3 mac/installer/pages.py "$stage/resources"
productbuild --distribution mac/installer/distribution.xml --resources "$stage/resources" \
    --package-path "$stage" ${sign[@]+"${sign[@]}"} "$prefix.pkg"
if [[ -n "${NOTARY_PROFILE:-}" ]]; then
  : "${APP_SIGN_ID:?}" "${INSTALL_SIGN_ID:?}"
  xcrun notarytool submit "$prefix.pkg" --keychain-profile "$NOTARY_PROFILE" --wait
  xcrun stapler staple "$prefix.pkg"
  spctl --assess --type install -v "$prefix.pkg"
fi
pkgutil --expand-full "$prefix.pkg" "$stage/expanded"
for rel in VST3/nErosion.vst3 Components/nErosion.component; do
  check="$stage/expanded/nErosion.pkg/Payload/Library/Audio/Plug-Ins/$rel"
  codesign --verify --strict "$check"
  cmp "$check/Contents/MacOS/nErosion" "$root/Library/Audio/Plug-Ins/$rel/Contents/MacOS/nErosion"
done
pkgutil --payload-files "$stage/nErosion.pkg" > report/payload.txt
cp mac/INSTALL.md dist/
(cd dist && shasum -a 256 *.zip *.pkg > SHA256SUMS && wc -c *.zip *.pkg && cat SHA256SUMS) | tee report/packages.txt
