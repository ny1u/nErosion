import AppKit
let apps = NSWorkspace.shared.runningApplications.filter { $0.bundleIdentifier == "com.apple.installer" || $0.localizedName == "Installer" }
let windows = CGWindowListCopyWindowInfo([.optionOnScreenOnly,.excludeDesktopElements], kCGNullWindowID) as? [[String:Any]] ?? []
for window in windows {
    guard let pid=window["kCGWindowOwnerPID"] as? Int32, apps.contains(where:{$0.processIdentifier == pid}),
          let bounds=window["kCGWindowBounds"] as? [String:Any], let width=bounds["Width"] as? Double, width>400,
          let id=window["kCGWindowNumber"] as? Int else { continue }
    print(id)
    break
}
