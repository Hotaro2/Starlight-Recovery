"""Render the opening cue as stereo PCM and import it into the Starlight content folder."""
from array import array
from math import exp, sin, tau, tanh
from pathlib import Path
import random
import wave
import unreal

rate = 44100
length = 5.2
output = Path(unreal.Paths.project_saved_dir()) / "StarlightSource" / "SW_OrbitalArrival.wav"
output.parent.mkdir(exist_ok=True, parents=True)
samples = int(rate * length)
left = [0.0] * samples
right = [0.0] * samples

# Glass partials ascending into the reveal, followed by a slower resolving motif.
for start, midi, level, pan in [
        (0, 74, .15, -.3), (.15, 81, .1, .34), (.31, 86, .09, -.25), (.48, 88, .07, .25),
        (.75, 90, .075, 0), (1.72, 81, .095, -.28), (2.28, 78, .09, .25),
        (2.82, 76, .08, -.2), (3.47, 74, .11, .16), (3.49, 81, .055, -.25), (3.52, 86, .046, .35)]:
    freq = 440.0 * 2**((midi-69)/12)
    offset = int(start*rate)
    for i in range(min(samples-offset,rate*3)):
        t = i/rate
        p = tau*freq*t
        value = (1-exp(-140*t))*level*exp(-2.1*t) * (
            sin(p) + .26*sin(2.003*p) + .17*sin(3.94*p)*exp(-6*t))
        left[i+offset] += value*(1-pan)
        right[i+offset] += value*(1+pan)

rng = random.Random(115)
wind = 0.0
pcm = array("h")
for i in range(samples):
    t = i/rate
    wind = .962*wind+.038*rng.uniform(-1,1)
    air = wind*(.42*exp(-((t-.69)/.32)**2)+.07*exp(-((t-2.7)/1.6)**2))
    env = (1-exp(-2.5*t))*exp(-.32*t)
    pad = .07*env*(sin(146.832*tau*t)+.64*sin(220*tau*t)+.47*sin(369.994*tau*t))
    if i >= 15179:
        left[i] += right[i-15179]*.26
        right[i] += left[i-12259]*.24
    gain = min(1.0,(length-t)/1.1)**2 * min(1.0,t*100)
    for channel, hz in ((left, 293.37),(right, 294.03)):
        v = channel[i]+air+pad+.038*env*sin(tau*t*hz)
        pcm.append(round(32760*gain*tanh(v*1.45)))

with wave.open(str(output), "wb") as stream:
    stream.setparams((2, 2, rate, samples, "NONE", "not compressed"))
    stream.writeframes(pcm.tobytes())

task = unreal.AssetImportTask()
task.filename = str(output.resolve())
task.destination_path = "/Game/Starlight/Audio"
task.automated = True
task.replace_existing = True
task.save = True
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
if not unreal.EditorAssetLibrary.does_asset_exist("/Game/Starlight/Audio/SW_OrbitalArrival"):
    raise RuntimeError("Opening cue failed to import")
unreal.log("STARLIGHT_ARRIVAL_AUDIO_OK")
