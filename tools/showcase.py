"""Render a dry comparison in the actual VST3. The output never uses an audio device."""
import sys
import subprocess
from pathlib import Path
import numpy as np
import pedalboard as pd

bundle, dest = map(Path, sys.argv[1:])
dest.mkdir(exist_ok=True,parents=True)
plugin = pd.load_plugin(str(bundle))
programs = plugin.parameters['program'].valid_values
rate=48000
out=np.empty((2,0), dtype=np.float32)
cues=[]
def perform(index, length, notes, voice=None):
    global out
    plugin.program = programs[index-1]
    plugin.raw_state=plugin.raw_state
    if voice is not None:
        plugin.voice=voice
    events=[]
    for key, time, sustain in notes:
        events.extend([(bytes([144,key,104]),time),(bytes([128,key,0]),time+sustain)])
    x=plugin(sorted(events,key=lambda x:x[1]),duration=length, sample_rate=rate,buffer_size=256)
    assert .001 < abs(x).max() < .941 and np.isfinite(x).all()
    x*=min(.81/abs(x).max(),.084/np.mean(x*x)**.5)
    x[:,-9600:]*=np.linspace(1,0,9600)
    t=round(out.shape[1]/rate)
    title=programs[index-1] if not voice else f'{voice}  /  Follow the moon  (083, profile changed)'
    cues.append(f'{t//60}:{t%60:02}   {title}')
    out=np.concatenate((out,x),axis=1)

perform(1,5,[(60,0,4.53)])
melody=[(57,.04,1.19),(60,1.21,.69),(64,1.96,1.15),(62,3.04,1.38)]
perform(42,5,melody)
for voice in ['Human','Timber Wolf','Raven','House Cat','Humpback']:
    perform(83,3,[(56,.08,2.5)],voice)
perform(26,4,[(60,.04,3.39)])
perform(64,5,melody)
perform(124,5,melody)
perform(175,5,[(55,.04,4.08)])
perform(228,4,[(58,.06,1.12),(63,1.63,1.11),(60,2.76,.82)])
perform(288,5,[(55,.07,.61),(57,.89,.74),(60,1.82,.75),(62,2.74,1.45)])
perform(164,5,melody)
subprocess.run(['ffmpeg','-y','-loglevel','error','-f','f32le','-ar','48000','-ac','2','-i','-',
                '-c:a','flac','-sample_fmt','s32','-metadata','artist=Umwelt Technologies',
                '-metadata','title=Fauna / One voice, many bodies',str(dest/'Voices.flac')],
               input=out.T.astype('<f4').tobytes(),check=True)
(dest/'Tracklist.txt').write_text('\n'.join(cues)+'\n',encoding='utf-8')
print(out.shape[1]/rate, 'seconds',max(abs(out[0])))
