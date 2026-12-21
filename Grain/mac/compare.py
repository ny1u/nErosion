"""Generate once on Windows with --record, compare on native Apple Silicon."""
import argparse
from pathlib import Path
import platform
import subprocess
import tempfile
import numpy as np
from PIL import Image

REF = Path(__file__).parent / "reference"
CASES = [(48000, 500, 1, .2, .5, .25), (44100, 20, .1, 0, 1, 1),
         (48000, 18000, 2.5, 1, 1, 1), (96000, 1000, 1.3, 1, 0, .5),
         (192000, 20, .1, 1, 1, 0), (44100, 1560, .87, .92, .74, .98)]
SEED = 0x76254f83
args = argparse.ArgumentParser()
args.add_argument("bench", type=Path)
args.add_argument("--record", action="store_true")
a = args.parse_args()
archive = REF / "windows.npz"
if a.record:
    assert platform.system() == "Windows" and platform.machine().lower() == "amd64"
    i = np.arange(24576)
    x = np.random.default_rng(202612).uniform(-.12, .12, (len(i), 2))
    x[:, 0] += .35 * np.sin(.00002*i*i)
    x[:, 1] += .3 * np.sin(.13*i)
    x[:512] = 0
    x[0] = [.5, -.5]
    x[-512:] = 0
    x = x.astype("<f4")
else:
    ref = np.load(archive, allow_pickle=False)
    x = ref["input"]
outputs = []
with tempfile.TemporaryDirectory() as tmp:
    inp, out = Path(tmp)/"signal.raw", Path(tmp)/"result.raw"
    x.tofile(inp)
    for k, case in enumerate(CASES):
        subprocess.run([a.bench.resolve(), inp, out, *map(str, case), str(SEED)], check=True)
        y = np.fromfile(out, dtype="<f4").reshape(x.shape)
        assert np.isfinite(y).all() and np.max(np.abs(y)) < 1
        outputs.append(y)
        if a.record:
            continue
        r = ref["outputs"][k].astype(float)
        d = y.astype(float) - r
        peak = np.max(np.abs(d))
        residual = 20*np.log10(max(1e-15, np.linalg.norm(d)/np.linalg.norm(r)))
        corr = min(np.corrcoef(u,v)[0,1] for u,v in zip(y.T,r.T))
        z, w = [np.fft.rfft(t.astype(float), axis=0) for t in (y,r)]
        spectral = np.linalg.norm(abs(z)-abs(w))/np.linalg.norm(w)
        phase = np.angle(z*np.conj(w))
        phase_rms = np.sqrt(np.average(phase**2, weights=abs(w)**2))
        print(f"{case[0]} Hz case {k}: peak {peak:.3g}, residual {residual:.2f} dB, "
              f"corr {corr:.10f}, FFT magnitude error {spectral:.3g}, phase RMS {phase_rms:.3g} rad")
        assert peak < 1e-4 and residual < -90 and corr > .999999 and spectral < 5e-5 and phase_rms < 1e-4
if a.record:
    np.savez_compressed(archive, input=x, outputs=outputs)
else:
    win = np.asarray(Image.open(REF/"windows.png").convert("RGB"), dtype=float)
    for suffix in ("", "@2x"):
        image = Image.open(Path("build")/f"305{suffix}.png").convert("RGB")
        assert image.size == ((610,558) if suffix else (305,279))
        mac = np.asarray(image.resize((305,279)), dtype=float)
        mae = np.mean(abs(mac-win))
        accent = (np.max(abs(mac-[196,59,135]),axis=2)<30).sum()
        print(f"UI {suffix or '1x'}: RGB mean absolute error {mae:.3f}/255, accent pixels {accent}")
        assert mae < 10 and accent > 50
