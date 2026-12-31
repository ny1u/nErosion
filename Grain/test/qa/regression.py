from pathlib import Path
import numpy as np
import soundfile as sf
import subprocess,sys,json,runpy
root=Path(__file__).resolve().parents[2]
tmp=root/'build/qa'
b=root/sys.argv[1]
vst=Path('nErosion.vst3/Contents/x86_64-win/nErosion.vst3')
old=b/vst
new=root/'build/final/Grain_artefacts/Release/VST3'/vst
assert (old.parents[1]/'Resources/moduleinfo.json').read_bytes()==(new.parents[1]/'Resources/moduleinfo.json').read_bytes()
for p in ['Engine.h','Processor.h']:
    assert (b/'src'/p).read_bytes()==(root/'src'/p).read_bytes()
# The presentation lambda lives in Processor.cpp. Check the entire audio callback independently.
def callback(src):
    return (src/'Processor.cpp').read_text().split("void GrainProcessor::processBlock",1)[1].split("void GrainProcessor::getStateInformation",1)[0]
assert callback(b/'src')==callback(root/'src')
a=runpy.run_path(str(root/'lab/analyze_wavs.py'))
assert a['report']['pairs']==json.loads((b/'pcm_analysis.json').read_text())['pairs']
def render(plugin,sr,p):
    subprocess.run([root/'build/final/Release/offline_host.exe',plugin,tmp/'input.raw',tmp/'output.raw',*map(str,p),str(sr)],stdout=subprocess.DEVNULL,check=True)
    return np.fromfile(tmp/'output.raw','f').reshape(-1,2)[int(sr*.002):]
for sr,path in [(48000,root.parent/'tests/audio/Dry.wav'),(44100,root/'lab/data/probe44100.wav')]:
    x,rate=sf.read(path,dtype='float32')
    assert sr==rate
    np.pad(x,((0,int(.002*sr)),(0,0))).tofile(tmp/'input.raw')
    for p in [[500,1,.2,.5,.25],[20,.1,0,1,1],[18000,2.5,1,1,1],[1000,1.3,1,0,.5]]:
        u=render(old,sr,p);v=render(new,sr,p)
        assert np.isfinite(v).all() and np.array_equal(u,v)
        if p[2]==0 and sr==48000: assert np.max(abs(v-x))<1e-5
        if p[0]==500 and sr==48000:
            o=a['o']
            print("48k new-original",a["compare"](v,o),a["pcm"](v-o),a["spectral"](v,o)["band_mae_db"])
    print(sr,"4 identical, peak",abs(v).max())

