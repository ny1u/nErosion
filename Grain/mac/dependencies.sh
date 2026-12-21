#!/bin/bash
set -euo pipefail
python -m pip install --only-binary=:all: cmake==4.1.3 ninja==1.13.0 numpy==2.2.6 Pillow==12.1.1
python -c 'import platform; assert platform.machine()=="arm64"'
mkdir -p deps
git clone -q --depth 1 --branch 9.0.7 https://github.com/juce-framework/JUCE.git deps/JUCE
test "$(git -C deps/JUCE rev-parse HEAD)" = ae9ad0d7bc5f7a96d11c69b23c1560132aadb99a
git clone -q --depth 1 --branch v3.8.0_build_66 https://github.com/steinbergmedia/vst3sdk.git deps/sdk
test "$(git -C deps/sdk rev-parse HEAD)" = 9fad9770f2ae8542ab1a548a68c1ad1ac690abe0
git -C deps/sdk submodule update --init --depth 1 cmake base pluginterfaces public.sdk
curl -fsSL --retry 3 https://github.com/Tracktion/pluginval/releases/download/v1.0.4/pluginval_macOS.zip -o deps/pluginval.zip
echo "3c4c533bda0c5059eea3ddaea752d757ee2025041f0f47e6bcb0e87f6082b29f  deps/pluginval.zip" | shasum -a 256 -c -
ditto -x -k deps/pluginval.zip deps
lipo -verify_arch arm64 deps/pluginval.app/Contents/MacOS/pluginval
{ python --version; cmake --version; ninja --version; git -C deps/JUCE rev-parse HEAD; git -C deps/sdk submodule status; } >> report/environment.txt
