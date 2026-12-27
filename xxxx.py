import os, sys, shutil, subprocess
from pathlib import Path
import numpy as np, librosa, soundfile as sf, pretty_midi
from scipy.signal import butter, sosfiltfilt

SR = 44100
src, out = Path(sys.argv[1]), Path(sys.argv[2])
out.mkdir(parents=True, exist_ok=True)
sys.stdout = sys.stderr = open(out / "log.txt", "w", encoding="utf-8", buffering=1)
subprocess.run([sys.executable, "-m", "demucs", "-n", "htdemucs_6s", "-o", str(out / "_tmp"), str(src)], check=True,
               stdout=sys.stdout, stderr=sys.stderr, env={**os.environ, "PYTHONUTF8": "1"})
stems = out / "_tmp" / "htdemucs_6s" / src.stem

for a, b in [("bass", "bass_full"), ("piano", "piano"), ("guitar", "guitar"),
             ("other", "synth_melody"), ("vocals", "vocals"), ("drums", "drumkit_full")]:
    shutil.copy(stems / f"{a}.wav", out / f"{b}.wav")

bpm = float(np.atleast_1d(librosa.beat.beat_track(y=librosa.load(src, sr=SR)[0], sr=SR)[0])[0])

def midi(name, notes):
    m = pretty_midi.PrettyMIDI(initial_tempo=bpm)
    inst = pretty_midi.Instrument(0)
    inst.notes = [pretty_midi.Note(100, p, s, e) for s, e, p in notes]
    m.instruments.append(inst)
    m.write(str(out / f"{name}.mid"))

def oneshot(name, y):
    y = y.copy()
    n = min(len(y), 441)
    y[-n:] *= np.linspace(1, 0, n)
    sf.write(out / f"{name}.wav", y, SR)

# drums: kick / snare / hi-hat by frequency band
drums = librosa.load(stems / "drums.wav", sr=SR)[0]
for name, kind, freq, length in [("kick", "low", 150, .5), ("snare", "band", [200, 5000], .35), ("hihat", "high", 7000, .2)]:
    y = sosfiltfilt(butter(4, freq, kind, fs=SR, output="sos"), drums)
    on = librosa.onset.onset_detect(y=y, sr=SR, units="samples", backtrack=True)
    peaks = np.array([np.abs(y[i:i + 2205]).max() for i in on])
    if not len(on) or peaks.max() < .02:
        continue
    hits = on[peaks > .35 * peaks.max()]
    gaps = np.diff(np.append(hits, len(y)))
    strong = np.array([np.abs(y[i:i + 2205]).max() for i in hits]) > .7 * peaks.max()
    best = int(np.argmax(np.where(strong, np.minimum(gaps, SR), 0)))
    oneshot(name, y[hits[best]:hits[best] + min(int(length * SR), gaps[best])])
    midi(name, [(i / SR, i / SR + .1, 60) for i in hits])

# 808 / bass: notes + sample
bass = librosa.load(stems / "bass.wav", sr=SR)[0]
f0, voiced, _ = librosa.pyin(bass, fmin=30, fmax=300, sr=SR, frame_length=4096, hop_length=512)
loud = librosa.feature.rms(y=bass, frame_length=4096, hop_length=512)[0]
pitch = [int(round(librosa.hz_to_midi(f))) if v and l > .1 * loud.max() else None for f, v, l in zip(f0, voiced, loud)]
notes, start = [], 0
for i in range(1, len(pitch) + 1):
    if i == len(pitch) or pitch[i] != pitch[start]:
        if pitch[start] is not None and (i - start) * 512 / SR >= .08:
            notes.append((start * 512 / SR, i * 512 / SR, pitch[start]))
        start = i
if notes:
    s, e, root = max(notes, key=lambda n: n[1] - n[0])
    oneshot("808", bass[int(s * SR):int(e * SR)])
    # FL sampler plays the original pitch at note 60
    midi("808", [(a, b, int(np.clip(60 + p - root, 0, 127))) for a, b, p in notes])

(out / "done.txt").write_text(f"BPM {bpm:.0f}")
