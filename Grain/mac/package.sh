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
# Distribute the two intact bundles together, without installer resources.
manual="$stage/nErosion"
mkdir "$manual"
for name in nErosion.vst3 nErosion.component; do
  ditto "$stage/check/$name" "$manual/$name"
done
ditto -c -k --keepParent --sequesterRsrc "$manual" "$prefix-Manual.zip"
ditto -x -k "$prefix-Manual.zip" "$stage/manual-check"
for name in nErosion.vst3 nErosion.component; do
  codesign --verify --strict "$stage/manual-check/nErosion/$name"
  diff -r "$stage/check/$name" "$stage/manual-check/nErosion/$name"
done

# One payload per format so Installer can change the two destinations independently.
for dest in VST3 Components; do
  location="/Library/Audio/Plug-Ins/$dest"
  plist="$stage/$dest.plist"
  pkgbuild --analyze --root "$root$location" "$plist"
  python3 - "$plist" <<'PY'
from pathlib import Path
import plistlib,sys
path=Path(sys.argv[1])
entry, = plistlib.loads(path.read_bytes())
entry["BundleIsRelocatable"]=False
entry["BundleOverwriteAction"]="upgrade"
path.write_bytes(plistlib.dumps([entry]))
PY
  pkgbuild --root "$root$location" --install-location "$location" --ownership recommended \
      --identifier "audio.ny1u.nerosion.pkg.$dest" --version 1.0.0 \
      --component-plist "$plist" "$stage/$dest.pkg"
done
sign=()
if [[ -n "${INSTALL_SIGN_ID:-}" ]]; then sign=(--sign "$INSTALL_SIGN_ID" --timestamp); fi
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
  check="$stage/expanded/${rel%%/*}.pkg/Payload/${rel#*/}"
  codesign --verify --strict "$check"
  cmp "$check/Contents/MacOS/nErosion" "$root/Library/Audio/Plug-Ins/$rel/Contents/MacOS/nErosion"
done
for dest in VST3 Components; do
  echo "/Library/Audio/Plug-Ins/$dest"
  pkgutil --payload-files "$stage/$dest.pkg"
done > report/payload.txt
cp mac/INSTALL.md dist/
(cd dist && shasum -a 256 *.zip *.pkg > SHA256SUMS && wc -c *.zip *.pkg && cat SHA256SUMS) | tee report/packages.txt
