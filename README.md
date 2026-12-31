# nErosion 1.0 · by ny1u

[Download 1.0](https://github.com/ny1u/nErosion/releases/tag/v1.0.0) · [nBundle](https://github.com/ny1u/nBundle) · [Русский](README.ru.md) · [Changes](CHANGELOG.md)

![nErosion interface](docs/interface.png)

Add grain to a sound, from a soft rustle to a digital rasp.

A modulated short delay changes the texture of the input. Drag horizontally on the XY pad for frequency and vertically for Amount. Noise Blend moves from a sine wave to noise. Stereo varies the modulation between channels.

### Try it

- Add a little noise to hi-hats and sweep the frequency.
- Keep Stereo at zero for bite on a mono bass line.
- Automate Amount over the last bar of a synth loop.

An independent project inspired by Ableton Erosion. No affiliation with or endorsement by Ableton or Softube. Sound and behaviour may differ.

## Install

Windows 10 or 11 x64 with a 64-bit VST3 host. Apple Silicon with a native host and macOS 12+. No Intel Mac build.

1. Quit your DAW. Back up projects and previous versions outside scan folders.
2. Choose one method. Run the EXE or PKG, or extract the manual ZIP and copy the whole .vst3 folder to C:\Program Files\Common Files\VST3 on Windows or ~/Library/Audio/Plug-Ins/VST3 on Mac.
3. For Logic use the AU from the PKG. Manual archives include AU where provided. Copy .component to ~/Library/Audio/Plug-Ins/Components. Restart the host and rescan.

Windows installers are unsigned. Mac plug-ins use ad hoc signing. Packages are unsigned and not notarized. Gatekeeper may block installation. Verify the SHA-256 checksum and keep system protections enabled.

## Known limits

Width has no effect with Noise Blend at zero. High Amount settings can sound harsh. Keep the Mac notices beside the original signed bundles.

## Build from source

Use Git, CMake 3.22+ and Visual Studio 2022 with Desktop C++ on Windows. Use JUCE 9.0.7. CMake can fetch it by tag. On Apple Silicon install Xcode and use the Mac commands below. Run all commands from Grain. For the exact Mac source overlay see [BUILD.txt](BUILD.txt).

~~~sh
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target Grain_VST3 --parallel 3
~~~

~~~sh
cmake -S . -B build-mac -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build build-mac --target Grain_VST3 Grain_AU --parallel 3
~~~

Original code © ny1u · [AGPL-3.0-only](LICENSE) · [Third-party notices](THIRD_PARTY_NOTICES.md)

[Telegram](https://t.me/ny1u2007) · [GitHub](https://github.com/ny1u) · [YouTube](https://youtube.com/@ny1u) · [SoundCloud](https://soundcloud.com/ny1u)
