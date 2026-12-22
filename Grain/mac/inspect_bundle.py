from pathlib import Path
import plistlib
import re
import subprocess
import sys

bundle = Path(sys.argv[1])
contents = bundle / "Contents"
info = plistlib.loads((contents/"Info.plist").read_bytes())
exe = contents/"MacOS"/info["CFBundleExecutable"]
assets = Path(__file__).resolve().parents[1] / "assets"
assert (assets/"Interface.ttf").read_bytes() in exe.read_bytes(), "Embedded font missing"
assert (contents/"Resources/OFL.txt").read_bytes() == (assets/"OFL.txt").read_bytes()
assert exe.name == "nErosion" and info["CFBundleName"] == "nErosion", info
assert info["CFBundleIdentifier"] == "audio.ny1u.nerosion"
assert info["CFBundleShortVersionString"] == "1.0.0" and info["CFBundleVersion"] == "1.0.0"
assert info["CFBundlePackageType"] == "BNDL"
if bundle.suffix == ".component":
    unit, = info["AudioComponents"]
    assert (unit["type"],unit["subtype"],unit["manufacturer"]) == ("aufx","NeR1","Ny1u")
    assert unit["name"] == "ny1u: nErosion" and unit["version"] == 65536 and unit["factoryFunction"]
else:
    # The Steinberg manifest permits trailing commas.
    manifest = (contents/"Resources/moduleinfo.json").read_text()
    assert re.findall(r'"CID"\s*:\s*"([A-F0-9]+)"', manifest) == [
        "ABCDEF019182FAEB4E7931754E655231","ABCDEF011234ABCD4E7931754E655231"]
    assert re.search(r'"Vendor"\s*:\s*"ny1u"', manifest)
def tool(*args):
    return subprocess.check_output([*args, exe],text=True).strip()
assert tool("lipo", "-archs") == "arm64"
version = tool("xcrun","vtool","-show-build")
assert re.search(r"platform MACOS\s+minos 12\.0(?:\.0)?\s",version),version
for line in tool("otool","-L").splitlines()[1:]:
    assert line.strip().startswith(("/System/Library/","/usr/lib/")), line
assert not any(f.suffix.lower() in {".dll",".dylib",".pdb",".dsym",".cpp",".h",".wav"} for f in contents.rglob("*"))
print(bundle, info["CFBundleIdentifier"], info["CFBundleShortVersionString"], exe.stat().st_size, "bytes", version)
