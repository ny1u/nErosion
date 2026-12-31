#!/bin/bash
set -euo pipefail
out="$PWD/build/Grain_artefacts/Release"
vst="$out/VST3/nErosion.vst3"
au="$out/AU/nErosion.component"
for bundle in "$vst" "$au"; do
  mkdir -p "$bundle/Contents/Resources"
  cp assets/OFL.txt LICENSE COPYING.txt THIRD_PARTY_NOTICES.md JUCE-LICENSE.txt VST3-SDK-LICENSE.txt "$bundle/Contents/Resources/"
  binary="$bundle/Contents/MacOS/nErosion"
  if [[ -n "${APP_SIGN_ID:-}" ]]; then
    codesign --force --options runtime --timestamp --sign "$APP_SIGN_ID" "$bundle"
  else
    codesign --force --sign - "$bundle"
  fi
  {
    plutil -lint "$bundle/Contents/Info.plist"
    file "$binary"
    lipo -archs "$binary"
    otool -L "$binary"
    python mac/inspect_bundle.py "$bundle"
    codesign --verify --strict --verbose=2 "$bundle"
    codesign -dv --verbose=2 "$bundle"
  } 2>&1 | tee -a report/binaries.txt
done
# Only register in the disposable runner user's component directory.
components="$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$components"
ditto "$au" "$components/nErosion.component"
codesign --verify --strict "$components/nErosion.component"
for i in {1..15}; do
  auval -a > report/components.txt
  if grep -Eq 'aufx[[:space:]]+NeR1[[:space:]]+Ny1u' report/components.txt; then break; fi
  sleep 2
done
auval -v aufx NeR1 Ny1u 2>&1 | tee report/auval.txt
grep -q 'VALIDATION SUCCEEDED' report/auval.txt
validator=$(find build-sdk -type f -name validator -perm -111 -print -quit)
test -n "$validator"
lipo "$validator" -verify_arch arm64
"$validator" "$vst" 2>&1 | tee report/steinberg.txt
errors=0
for format in VST3 AU; do
  target="$vst"
  if [[ "$format" == AU ]]; then target="AudioUnit:Effects/aufx,NeR1,Ny1u"; fi
  mkdir -p "report/$format"
  deps/pluginval.app/Contents/MacOS/pluginval --strictness-level 10 --timeout-ms 90000 \
      --output-dir "$PWD/report/$format" --validate "$target" > "report/pluginval-$format.txt" 2>&1 || errors=1
  tail -n 10 "report/pluginval-$format.txt"
  grep -q SUCCESS "report/pluginval-$format.txt" || errors=1
done
test "$errors" = 0
