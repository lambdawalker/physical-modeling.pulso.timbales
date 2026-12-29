#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12,<3.13"
# dependencies = ["mido>=1.3,<2", "numpy>=1.26,<3", "pedalboard>=0.9.26,<1"]
# ///
"""Render and recall the Linux VST3 in Pedalboard. Add --demo to regenerate examples."""
import argparse
from pathlib import Path
import wave
import mido
import numpy as np
from pedalboard import VST3Plugin

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("bundle", type=Path)
parser.add_argument("--demo", action="store_true")
args = parser.parse_args()
vst = VST3Plugin(str(args.bundle.resolve()), initialization_timeout=0)
assert vst.is_instrument


def hit(note, velocity=108, t=.01):
    return mido.Message("note_on", note=note, velocity=velocity, time=t)


def render(events, seconds=.5, rate=48000, size=256, reset=True):
    a = vst(events, seconds, rate, num_channels=2, buffer_size=size, reset=reset)
    assert np.isfinite(a).all() and abs(a).max() < 1
    return a


def dominant(audio, rate=48000, start=.17, end=.32):
    # The pitch knob sets the relaxed head. A whole-hit FFT also measures
    # the rise in tension immediately after the stick makes contact.
    segment = audio.mean(axis=0)[round(start*rate):round(end*rate)]
    return np.argmax(abs(np.fft.rfft(segment*np.hanning(len(segment)), rate)))


def check_shell_ring(audio, rate):
    # 60–160 ms after note-on, the steel should still be audible without
    # a single whistle dominating the 1.1–6 kHz band (10 Hz per bin).
    tail = audio.mean(axis=0)[round(.07*rate):round(.17*rate)]
    power = abs(np.fft.rfft(tail*np.hanning(len(tail))))**2
    steel = power[110:600]
    assert steel.sum() > .001*power.sum()
    assert steel.max() < .16*steel.sum()


def demo():
    # Original four bars. Grid in sixteenth notes with a short final roll.
    score = []
    for bar in range(3):
        for tick, vel in [(0,113),(3,81),(5,101),(6,74),(8,110),(10,79),(12,100),(15,82)]:
            score.append((bar*16+tick, 48 if bar != 1 else 40, vel))
        for tick, note, vel in [(2,42,79),(4,36,111),(9,42,72),(11,36,97),(14,44,99)]:
            score.append((bar*16+tick,note,vel))
    for tick, note, vel in [(0,47,119),(2,36,112),(3,37,82),(4,44,105),(6,46,80),
                             (7,44,89),(8,39,114),(10,36,104),(11,44,86),(12,44,72),
                             (12.5,44,74),(13,44,87),(13.5,44,93),(14,44,108),(15,36,116),
                             (16,47,125)]:
        score.append((48+tick,note,vel))
    folder = Path(__file__).resolve().parents[2] / "Demos"
    folder.mkdir(exist_ok=True)
    midi = mido.MidiFile(type=0, ticks_per_beat=480)
    track = midi.add_track()
    track.append(mido.MetaMessage("set_tempo", tempo=500000))
    messages = []
    for tick,note,vel in score:
        start = round(tick*120)
        messages.append((start,hit(note,vel)))
        messages.append((start+36,mido.Message("note_off", note=note,velocity=0)))
    last = 0
    for tick,msg in sorted(messages, key=lambda pair:pair[0]):
        track.append(msg.copy(time=tick-last))
        last = tick
    path = folder / "Cascara.mid"
    midi.save(path)
    events = []
    t = 0
    for msg in mido.MidiFile(path):
        t += msg.time
        if not msg.is_meta:
            events.append(msg.copy(time=t))
    samples = render(events, 9.25)
    assert np.max(abs(samples[:,384000:])) > .1
    with wave.open(str(folder / "Cascara.wav"),"wb") as f:
        f.setparams((2,2,48000,0,"NONE","NONE"))
        f.writeframes(np.rint(samples.T*32767).astype("<i2").tobytes())
    print("Demo peak", abs(samples).max(), "RMS", np.mean(samples**2)**.5)


if args.demo:
    demo()
for rate in (44100,48000,96000):
    # The default 3D mic adds propagation time. Measure MIDI timing relative
    # to the same hit at frame zero so the acoustic delay cancels.
    immediate = render([hit(36,t=0)],rate=rate,size=113)
    a = render([hit(36)],rate=rate,size=113)
    assert np.flatnonzero(a[0])[0] - np.flatnonzero(immediate[0])[0] == rate//100
    settled = dominant(a, rate)
    assert abs(settled-114) <= 1
    assert 8 <= dominant(a, rate, .01, .05)-settled <= 16
    check_shell_ring(a, rate)
    assert np.array_equal(a,render([hit(36)],rate=rate,size=1024))
    high = render([hit(44)], rate=rate)
    settled = dominant(high, rate)
    assert abs(settled-200) <= 1
    assert abs(dominant(high, rate, .01, .05)-settled) <= 4
    check_shell_ring(high, rate)
    print("Timing, tuning and block comparison passed at",rate)
normal = render([hit(36)])
pressure = mido.Message("control_change",control=1,value=127,time=.08)
short = render([hit(36),pressure])
assert np.array_equal(normal[:,:3800],short[:,:3800])
assert np.linalg.norm(short[:,9500:]) < .2*np.linalg.norm(normal[:,9500:])
assert not np.any(render([hit(36),hit(35,t=.12)])[:,5760:])


def tuning():
    return vst._get_parameter("Hembra tuning")


tuning().raw_value = .57
b = render([hit(36)], reset=False)
state = vst.raw_state
tuning().raw_value = .31
c = render([hit(36)], reset=False)
vst.raw_state = state
assert abs(tuning().raw_value-.57)<1e-5
d = render([hit(36)], reset=False)
assert abs(dominant(b)-221)<=2 and abs(dominant(c)-161)<=2 and abs(dominant(d)-221)<=2
print("Live CC, stop, automation and state recall passed")
