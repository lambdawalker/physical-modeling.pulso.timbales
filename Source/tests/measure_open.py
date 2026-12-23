#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12,<3.13"
# dependencies = ["mido>=1.3,<2", "numpy>=1.26,<3", "pedalboard>=0.9.26,<1"]
# ///
"""Compare Chispa's open strokes with a local export of the three recording sets."""
import argparse
from pathlib import Path
import wave

import mido
import numpy as np
from pedalboard import VST3Plugin

RATE = 48000
VELOCITIES = range(1, 128, 14)


def recording(path):
    with wave.open(str(path), "rb") as f:
        if (f.getnchannels(), f.getsampwidth(), f.getframerate()) != (2, 3, RATE):
            raise ValueError(f"Expected 48 kHz stereo 24-bit PCM in {path}")
        f.setpos(RATE // 10)
        raw = np.frombuffer(f.readframes(RATE), dtype=np.uint8).reshape(-1, 3)
    pcm = raw.astype(np.int32) @ np.array([1, 256, 65536], dtype=np.int32)
    return ((pcm ^ 8388608) - 8388608).reshape(-1, 2).mean(axis=1)


def features(samples, low):
    peak = np.max(np.abs(samples))
    if not np.isfinite(peak) or peak == 0:
        raise ValueError("Invalid or silent hit")
    x = samples[np.argmax(np.abs(samples) > .01 * peak):]
    if len(x) < 11520:
        raise ValueError("Need at least 240 ms after the attack")

    def pitch(start, end):
        segment = x[start * 48:end * 48]
        spectrum = abs(np.fft.rfft(segment * np.hanning(len(segment)), RATE))
        lo, hi = (90, 160) if low else (170, 260)
        return lo + np.argmax(spectrum[lo:hi])

    attack = x[:1200]
    energy = np.mean(attack**2)
    spectrum = abs(np.fft.rfft(attack))**2
    band = spectrum[25:150].sum() / spectrum.sum()
    tail = np.mean(x[9600:10800]**2) / energy
    bend = 100 * (pitch(0, 26) / pitch(140, 240) - 1)
    return [10*np.log10(energy), 10*np.log10(band), 10*np.log10(tail), bend]


def profile(read, low):
    values = np.array([features(read(v), low) for v in VELOCITIES])
    values[:, 0] -= values[-1, 0]
    return values


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bundle", type=Path)
    parser.add_argument("directory", type=Path, help="Folder with s{set}-{note}-{velocity}-{take}.wav")
    parser.add_argument("--take", type=int, default=3)
    args = parser.parse_args()
    vst = VST3Plugin(str(args.bundle.resolve()), initialization_timeout=0)
    print("Mean absolute errors     level dB   band dB   tail dB   bend points")
    for part, note, key in [("Hembra", 48, 36), ("Macho", 60, 44)]:
        def synth(velocity):
            hit = mido.Message("note_on", note=key, velocity=velocity, time=.01)
            stereo = vst([hit], 1.01, RATE, num_channels=2, buffer_size=256, reset=True)
            return stereo[:, 480:].astype(float).mean(axis=0)

        model = profile(synth, note == 48)
        errors = []
        for kit in (1, 2, 3):
            def read(velocity):
                return recording(args.directory / f"s{kit}-{note}-{velocity}-{args.take}.wav")

            errors.append(abs(profile(read, note == 48) - model))
        print(f"{part:20}", *(f"{v:9.2f}" for v in np.mean(errors, axis=(0, 1))))


if __name__ == "__main__":
    main()
