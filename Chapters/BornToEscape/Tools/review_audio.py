"""Local stereo reference mix for one scripted portable run. No music."""
from pathlib import Path
import argparse
import json
import wave

import numpy as np
from scipy.signal import resample_poly
from foley import BEDS
import stage
import prepare

RATE = 48000


def pcm(p):
    with wave.open(str(p), "rb") as w:
        data = np.frombuffer(w.readframes(w.getnframes()), "<i2").reshape(-1, w.getnchannels())
        data = data.astype(np.float32) / 32768.
        if w.getframerate() == 32000:
            data = resample_poly(data, 3, 2, axis=0)
        else:
            stage.require(w.getframerate() == RATE, "Source rate")
        return data


def review(args):
    root, lib, media = args.run, args.library, args.media
    stage.require(not args.out.exists(), "Choose an unused review path")
    stage.check(lib, {"Freedom-Bridge.wav": stage.INTAKE["library"]["Freedom-Bridge.wav"]})
    speech = json.loads((stage.ROOT / "Assets/Dialogue.v1.json").read_text(encoding="utf8"))
    stage.check(media, speech["files"])
    prepare.audit_generated(media)
    report = pcm(lib / "Freedom-Bridge.wav")
    talk = pcm(media / "Arthur-Invitation-v1.wav")
    tape = pcm(media / "Night-Shift-v1.wav")
    sounds = {p.stem[2:]: pcm(p)[:, 0] for p in sorted((media/"Foley01").glob("A_*.wav"))}
    levels = np.atleast_2d(np.loadtxt(root / "Mix.tsv"))
    n = round((levels[-1, 0] + 1 / 30) * RATE)
    stereo = np.zeros((n, 2), dtype=np.float32)
    amps = np.zeros(len(BEDS), dtype=np.float32)
    previous = np.zeros(len(BEDS), dtype=np.float32)
    for i, row in enumerate(levels):
        t, speaking, local, *bed = row
        lo = round(t * RATE)
        hi = min(n, lo + RATE // 30)
        segment = stereo[lo:hi]
        previous[:] = amps
        amps += ((4.6 if speaking == 1 else 2.85) / 30) * (np.array(bed) - amps)
        samples = np.arange(lo, hi)
        for slot, name in enumerate(BEDS):
            if abs(amps[slot]) + abs(previous[slot]) < 1.e-5:
                continue
            curve = np.linspace(previous[slot], amps[slot], hi-lo, dtype=np.float32)
            sound = sounds[name]
            offset = 91 + slot * 73
            for ear in range(2):
                segment[:, ear] += .69 * curve * sound[(samples + ear * offset) % len(sound)]
        if speaking:
            line = talk if speaking == 2 else tape if speaking == 4 else report
            start = int(round(local * RATE))
            section = line[start:start+hi-lo]
            segment[:len(section)] += section * (.69 if speaking == 3 else 1.)
    count = 0
    for cue in (root / "Sounds.tsv").read_text(encoding="utf8").splitlines():
        stamp, name, weight, metres, pan = cue.split("\t")
        gain = float(weight) * .69 * (4.7 / max(float(metres), 4.7)) ** 1.4
        q = .75 * float(pan)
        start = round(float(stamp) * RATE)
        sound = sounds[name][:n-start]
        stereo[start:start+len(sound)] += sound[:, None] * gain * np.sqrt([1.-q, 1.+q])
        count += 1
    # Honour the recorded dialogue dynamics. Limit the occasional strong
    # effects crest without stretching or looping the reporter's voice.
    stereo *= .935
    np.tanh(stereo, out=stereo)
    fade = min(n // 4, 8160)
    stereo[-fade:] *= np.linspace(1., 0., fade)[:, None]
    with args.out.open("xb") as f, wave.open(f, "wb") as w:
        w.setparams((2, 2, RATE, n, "NONE", "not compressed"))
        w.writeframes((stereo * 32767.).astype("<i2").tobytes())
    print("Portable reference mix", count, "emissions", n / RATE, "s, peak", float(np.max(np.abs(stereo))))


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    for key in ("run", "library", "media", "out"):
        parser.add_argument(key, type=stage.clean)
    review(parser.parse_args())
