# nErosion 1.0.0 by ny1u

For Apple Silicon, macOS 12 or later. Run the DAW natively. Choose VST3 for Live, FL Studio or REAPER, or Audio Unit for Logic Pro. Use one installation method and avoid duplicate copies.

This test build uses ad-hoc code signatures. The installer is unsigned and the packages have not been notarized by Apple. Only use files from the trusted private build. Check the SHA256SUMS file before installing. macOS can block downloaded plugins or the installer. If blocked, leave system security settings enabled and request a Developer ID signed and notarized release.

Quit your audio applications. For a single user, extract the Manual ZIP or the required format ZIP with Archive Utility and use Finder → Go → Go to Folder to copy the intact bundle to the corresponding directory.

- nErosion.vst3 goes in `~/Library/Audio/Plug-Ins/VST3/`
- nErosion.component goes in `~/Library/Audio/Plug-Ins/Components/`

For all users, use the same paths without the leading tilde, or open the PKG. On the Installation Type screen, choose the formats and folders. Keep the default Audio Unit folder for discovery by macOS. If you choose a custom VST3 folder, add it to your DAW scan paths. This may require administrator privileges. Restart the host and rescan plugins. If the AU is missing, log out and back in. To uninstall, quit your hosts and remove only the installed nErosion bundles.
