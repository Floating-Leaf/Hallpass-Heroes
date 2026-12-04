#!/usr/bin/env python3
"""Generates every sound effect and the music loop in assets/ from scratch.

All audio in Hallpass Heroes is original and synthesized here with plain math
(no samples, no downloads). Run it again after tweaking to rebuild the files:

    python3 tools/gen_audio.py

Only the Python standard library is used. Output is 16-bit mono WAV.
"""

import math
import os
import random
import struct
import wave

RATE = 22050
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets")

rng = random.Random(1234)  # fixed seed: same files every run


# ---------------------------------------------------------------------------
# Helpers
# ---------------------------------------------------------------------------

def write_wav(path, samples):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    peak = max(1e-9, max(abs(s) for s in samples))
    scale = 0.9 / peak if peak > 0.9 else 1.0
    data = bytearray()
    for s in samples:
        v = int(max(-1.0, min(1.0, s * scale)) * 32767)
        data += struct.pack("<h", v)
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(bytes(data))
    print(f"wrote {os.path.relpath(path, ROOT)} ({len(samples) / RATE:.2f}s)")


def midi_hz(note):
    return 440.0 * 2 ** ((note - 69) / 12)


def square(phase, duty=0.5):
    return 1.0 if (phase % 1.0) < duty else -1.0


def triangle(phase):
    p = phase % 1.0
    return 4 * p - 1 if p < 0.5 else 3 - 4 * p


def env_adsr(t, length, a=0.005, d=0.05, s=0.6, r=0.05):
    """Simple ADSR; `length` is the note-on time, release follows it."""
    if t < a:
        return t / a
    if t < a + d:
        return 1.0 - (1.0 - s) * (t - a) / d
    if t < length:
        return s
    if t < length + r:
        return s * (1.0 - (t - length) / r)
    return 0.0


def lowpass(samples, alpha):
    out, y = [], 0.0
    for s in samples:
        y += alpha * (s - y)
        out.append(y)
    return out


def sweep_tone(dur, f0, f1, wave_fn, vol=1.0, decay=None):
    n = int(dur * RATE)
    out, phase = [], 0.0
    for i in range(n):
        t = i / RATE
        f = f0 * (f1 / f0) ** (t / dur)
        phase += f / RATE
        e = math.exp(-t * decay) if decay else 1.0 - t / dur
        out.append(wave_fn(phase) * e * vol)
    return out


def noise(dur, vol=1.0, decay=30.0):
    n = int(dur * RATE)
    return [rng.uniform(-1, 1) * math.exp(-(i / RATE) * decay) * vol for i in range(n)]


def mix(*tracks):
    n = max(len(t) for t in tracks)
    out = [0.0] * n
    for t in tracks:
        for i, s in enumerate(t):
            out[i] += s
    return out


def delay(samples, seconds):
    return [0.0] * int(seconds * RATE) + samples


def fade_edges(samples, ms=3):
    n = int(RATE * ms / 1000)
    for i in range(min(n, len(samples))):
        samples[i] *= i / n
        samples[-1 - i] *= i / n
    return samples


# ---------------------------------------------------------------------------
# Sound effects
# ---------------------------------------------------------------------------

def sfx_shoot():
    # Short papery "fwip": falling pulse blip plus a breath of noise.
    tone = sweep_tone(0.07, 1300, 520, lambda p: square(p, 0.25), vol=0.35, decay=45)
    air = lowpass(noise(0.05, vol=0.3, decay=70), 0.5)
    return fade_edges(mix(tone, air))


def sfx_hit():
    # Dull thwack: low sine thump plus filtered noise.
    thump = sweep_tone(0.06, 220, 90, lambda p: math.sin(2 * math.pi * p), vol=0.8, decay=50)
    slap = lowpass(noise(0.04, vol=0.6, decay=90), 0.35)
    return fade_edges(mix(thump, slap))


def sfx_enemy_death():
    # Paper crumple: bursts of crackly noise, then a little downward pop.
    out = []
    for k in range(5):
        burst = lowpass(noise(0.025, vol=0.7 - k * 0.1, decay=120), 0.6)
        out = mix(out, delay(burst, k * 0.022 + rng.uniform(0, 0.006)))
    pop = sweep_tone(0.09, 700, 180, triangle, vol=0.5, decay=30)
    return fade_edges(mix(out, delay(pop, 0.02)))


def note_seq(notes, step, length, wave_fn, vol=0.5, release=0.08):
    """Plays `notes` (midi) one after another, `step` seconds apart."""
    out = []
    for k, n in enumerate(notes):
        if n is None:
            continue
        f = midi_hz(n)
        samples = []
        for i in range(int((length + release) * RATE)):
            t = i / RATE
            samples.append(wave_fn(f * t) * env_adsr(t, length, s=0.7, r=release) * vol)
        out = mix(out, delay(samples, k * step))
    return out


def sfx_level_up():
    # Rising major arpeggio with a sparkle on top.
    arp = note_seq([72, 76, 79, 84], 0.07, 0.12, lambda p: square(p, 0.25), vol=0.35)
    bell = note_seq([96], 0.0, 0.25, lambda p: math.sin(2 * math.pi * p), vol=0.25, release=0.3)
    return fade_edges(mix(arp, delay(bell, 0.28)))


def sfx_combo():
    # Fanfare: quick pickup into a held major chord with vibrato.
    pickup = note_seq([67, 67, 67], 0.09, 0.06, lambda p: square(p, 0.5), vol=0.3)
    chord = []
    dur = 0.9
    for n in (72, 76, 79, 84):
        f = midi_hz(n)
        s, phase = [], 0.0
        for i in range(int((dur + 0.4) * RATE)):
            t = i / RATE
            phase += f * (1 + 0.006 * math.sin(2 * math.pi * 6 * t)) / RATE
            s.append(square(phase, 0.3) * env_adsr(t, dur, a=0.01, d=0.2, s=0.5, r=0.4) * 0.18)
        chord = mix(chord, s)
    boom = sweep_tone(0.3, 120, 40, lambda p: math.sin(2 * math.pi * p), vol=0.6, decay=10)
    return fade_edges(mix(pickup, delay(mix(chord, boom), 0.27)))


def sfx_player_hurt():
    # Buzzy "oof": descending square with a growl.
    n = int(0.2 * RATE)
    out, phase = [], 0.0
    for i in range(n):
        t = i / RATE
        f = 260 * (0.4 ** (t / 0.2)) * (1 + 0.15 * math.sin(2 * math.pi * 35 * t))
        phase += f / RATE
        out.append(square(phase, 0.4) * (1 - t / 0.2) * 0.4)
    return fade_edges(lowpass(out, 0.4))


def sfx_achievement():
    # Two-note school bell chime.
    bell = lambda p: math.sin(2 * math.pi * p) + 0.3 * math.sin(2 * math.pi * p * 2.76)
    return fade_edges(note_seq([88, 84], 0.16, 0.2, bell, vol=0.3, release=0.5))


def sfx_menu_select():
    return fade_edges(note_seq([79, 86], 0.045, 0.04, lambda p: square(p, 0.25), vol=0.3, release=0.03))


# ---------------------------------------------------------------------------
# Music: "Hallway Hustle", an original 32-second chiptune loop (120 BPM, C major)
# ---------------------------------------------------------------------------

BPM = 120
BEAT = 60.0 / BPM
BARS = 16
LOOP_LEN = int(BARS * 4 * BEAT * RATE)

# Chord roots per bar (midi) and quality.
CHORDS = [
    (48, "maj"), (45, "min"), (41, "maj"), (43, "maj"),
    (48, "maj"), (45, "min"), (41, "maj"), (43, "maj"),
    (41, "maj"), (43, "maj"), (40, "min"), (45, "min"),
    (41, "maj"), (43, "maj"), (48, "maj"), (43, "maj"),
]

# Melody, one entry per eighth note (8 per bar). None = rest, "-" = hold.
_ = None
H = "-"
MELODY = [
    # A section
    72, H, 76, 79, H, 76, 72, H,      74, H, 72, 69, H, _, 69, 72,
    77, H, 76, 74, H, 72, 74, H,      79, H, H, H, _, 74, 76, 77,
    79, H, 76, 72, H, 76, 79, 81,     84, H, 81, 79, H, 76, 72, H,
    77, 76, 74, 72, H, 74, 77, H,     79, H, 77, 76, 74, H, _, _,
    # B section
    81, H, 79, 77, H, 72, 77, H,      83, H, 81, 79, H, 74, 79, H,
    79, H, 76, 71, H, 76, 79, H,      81, H, H, 76, H, _, 72, 74,
    77, H, 81, 84, H, 81, 77, 81,     79, H, 83, 86, H, 83, 79, 77,
    76, 77, 79, H, 84, H, 79, 76,     74, H, 71, H, 67, H, _, _,
]
assert len(MELODY) == BARS * 8


def music():
    out = [0.0] * LOOP_LEN
    eighth = BEAT / 2

    def add(samples, start_sec):
        start = int(start_sec * RATE)
        for i, s in enumerate(samples):
            out[(start + i) % LOOP_LEN] += s  # wrap so tails loop seamlessly

    # Lead: 25% pulse with light vibrato.
    i = 0
    while i < len(MELODY):
        n = MELODY[i]
        if n is None or n == H:
            i += 1
            continue
        length = 1
        while i + length < len(MELODY) and MELODY[i + length] == H:
            length += 1
        dur = length * eighth * 0.92
        f = midi_hz(n)
        s, phase = [], 0.0
        for k in range(int((dur + 0.06) * RATE)):
            t = k / RATE
            vib = 1 + (0.005 * math.sin(2 * math.pi * 5.5 * t) if t > 0.15 else 0)
            phase += f * vib / RATE
            s.append(square(phase, 0.25) * env_adsr(t, dur, a=0.004, d=0.08, s=0.55, r=0.06) * 0.16)
        add(s, i * eighth)
        i += length

    # Bass: triangle, root-fifth-octave bounce on eighths.
    for bar, (root, _q) in enumerate(CHORDS):
        pattern = [0, 12, 7, 12, 0, 12, 7, 12] if bar % 4 != 3 else [0, 12, 7, 12, 0, 7, 10, 11]
        for k, iv in enumerate(pattern):
            f = midi_hz(root - 12 + iv)
            dur = eighth * 0.8
            s = [triangle(f * (j / RATE)) * env_adsr(j / RATE, dur, a=0.003, d=0.05, s=0.8, r=0.03) * 0.32
                 for j in range(int((dur + 0.03) * RATE))]
            add(s, (bar * 8 + k) * eighth)

    # Chord stabs on the off-beats: soft 50% squares.
    for bar, (root, q) in enumerate(CHORDS):
        third = 3 if q == "min" else 4
        notes = [root + 12, root + 12 + third, root + 19]
        for beat in (1, 3):
            dur = eighth * 0.5
            s = [0.0] * int((dur + 0.04) * RATE)
            for n in notes:
                f = midi_hz(n)
                for j in range(len(s)):
                    t = j / RATE
                    s[j] += square(f * t, 0.5) * env_adsr(t, dur, a=0.002, d=0.04, s=0.5, r=0.04) * 0.045
            add(s, (bar * 4 + beat + 0.5) * BEAT)

    # Drums: kick on 1 and 3, snare on 2 and 4, hats on eighths.
    kick = sweep_tone(0.12, 150, 45, lambda p: math.sin(2 * math.pi * p), vol=0.55, decay=25)
    snare = mix(lowpass(noise(0.12, vol=0.35, decay=28), 0.7),
                sweep_tone(0.06, 260, 180, triangle, vol=0.2, decay=40))
    for bar in range(BARS):
        for beat in range(4):
            t0 = (bar * 4 + beat) * BEAT
            if beat in (0, 2):
                add(kick, t0)
            else:
                add(snare, t0)
            if bar % 4 == 3 and beat == 3:  # little fill at phrase ends
                add(snare, t0 + BEAT * 0.5)
                add(snare, t0 + BEAT * 0.75)
        for e in range(8):
            hat = [x for x in noise(0.03, vol=0.09 if e % 2 else 0.13, decay=150)]
            hat = [h - l for h, l in zip(hat, lowpass(hat, 0.3))]  # crude high-pass
            add(hat, (bar * 8 + e) * eighth)

    return out


# ---------------------------------------------------------------------------
# Music: "Swamp Stomp", an original 30-second swampy rock loop for the secret
# stage. A slow 12-bar shuffle in E (96 BPM) in the spirit of late-60s
# swamp rock: fuzzy riff guitar, tremolo organ, thumping bass and stomping
# drums. Composed here note by note; it quotes no existing song.
# ---------------------------------------------------------------------------

SWAMP_BPM = 96
SWAMP_BEAT = 60.0 / SWAMP_BPM
SWAMP_BARS = 12
SWAMP_LEN = int(SWAMP_BARS * 4 * SWAMP_BEAT * RATE)

# 12-bar progression, as semitone offsets from E.
SWAMP_ROOTS = [0, 0, 0, 0, 5, 5, 0, 0, 7, 5, 0, 7]

# Riff per bar on swung eighths, in semitones above the bar's root (None = rest).
SWAMP_RIFFS = [
    [0, None, 0, 3, 5, None, 3, 0],
    [0, None, 0, 3, 6, 5, 3, None],
]

# Little pentatonic licks that answer the riff at the end of each 4-bar line.
SWAMP_LICKS = {
    3: [(12, 0.0, 0.5), (15, 0.5, 0.5), (12, 1.0, 0.5), (10, 1.5, 1.0)],
    7: [(15, 0.0, 0.5), (17, 0.5, 0.5), (15, 1.0, 0.5), (12, 1.5, 1.0)],
    11: [(19, 0.0, 0.5), (17, 0.5, 0.5), (15, 1.0, 0.5), (14, 1.5, 0.5), (12, 2.0, 1.0)],
}


def swing_time(bar, eighth):
    """Start time of eighth note `eighth` (0..7) in `bar`, with a shuffle feel."""
    beat, off = divmod(eighth, 2)
    return (bar * 4 + beat + (2.0 / 3.0 if off else 0.0)) * SWAMP_BEAT


def fuzz(x, drive=3.0):
    return math.tanh(x * drive) / math.tanh(drive)


def saw(phase):
    return 2.0 * (phase % 1.0) - 1.0


def swamp_music():
    out = [0.0] * SWAMP_LEN

    def add(samples, start_sec):
        start = int(start_sec * RATE)
        for i, v in enumerate(samples):
            out[(start + i) % SWAMP_LEN] += v  # wrap so tails loop seamlessly

    base = 40  # E2

    # Riff guitar: two slightly detuned saws through a fuzz, then softened.
    for bar, root in enumerate(SWAMP_ROOTS):
        riff = SWAMP_RIFFS[1 if bar % 4 == 1 else 0]
        for k, iv in enumerate(riff):
            if iv is None:
                continue
            f = midi_hz(base + root + iv)
            dur = SWAMP_BEAT * 0.42
            s = []
            for j in range(int((dur + 0.05) * RATE)):
                t = j / RATE
                raw = saw(f * t) + saw(f * 1.006 * t) * 0.8 + square(f * 0.5 * t) * 0.3
                s.append(fuzz(raw * 0.6) * env_adsr(t, dur, a=0.004, d=0.06, s=0.7, r=0.05) * 0.12)
            add(lowpass(s, 0.35), swing_time(bar, k))

    # Licks: brighter lead with a little bend up into each note.
    for bar, lick in SWAMP_LICKS.items():
        root = SWAMP_ROOTS[bar]
        for iv, beat_off, beats in lick:
            f = midi_hz(base + 24 + root + iv)
            dur = beats * SWAMP_BEAT * 0.9
            s, phase = [], 0.0
            for j in range(int((dur + 0.08) * RATE)):
                t = j / RATE
                bend = 2 ** (-0.6 / 12 * max(0.0, 1.0 - t / 0.06))  # slide up a quarter step
                vib = 1 + 0.008 * math.sin(2 * math.pi * 5.0 * t) * min(1.0, t / 0.2)
                phase += f * bend * vib / RATE
                s.append(fuzz(saw(phase) * 0.8, 2.0) * env_adsr(t, dur, a=0.01, d=0.1, s=0.75, r=0.08) * 0.09)
            add(lowpass(s, 0.45), (bar * 4 + 2 + beat_off) * SWAMP_BEAT)

    # Organ: sustained power chords with a slow tremolo, very soft underneath.
    for bar, root in enumerate(SWAMP_ROOTS):
        notes = [base + 12 + root, base + 19 + root, base + 24 + root]
        dur = 4 * SWAMP_BEAT * 0.98
        s = [0.0] * int((dur + 0.1) * RATE)
        for n in notes:
            f = midi_hz(n)
            for j in range(len(s)):
                t = j / RATE
                s[j] += (math.sin(2 * math.pi * f * t) + 0.4 * math.sin(2 * math.pi * 2 * f * t)) * 0.022
        for j in range(len(s)):
            t = j / RATE
            trem = 0.65 + 0.35 * math.sin(2 * math.pi * 5.5 * t)
            s[j] *= trem * env_adsr(t, dur, a=0.05, d=0.2, s=0.9, r=0.1)
        add(s, bar * 4 * SWAMP_BEAT)

    # Bass: root and fifth on a shuffled pulse.
    for bar, root in enumerate(SWAMP_ROOTS):
        for k, iv in enumerate([0, None, 0, 7, 0, None, 10, 7]):
            if iv is None:
                continue
            f = midi_hz(base - 12 + root + iv)
            dur = SWAMP_BEAT * 0.38
            s = [(triangle(f * (j / RATE)) * 0.8 + math.sin(2 * math.pi * f * j / RATE) * 0.4)
                 * env_adsr(j / RATE, dur, a=0.003, d=0.05, s=0.8, r=0.04) * 0.3
                 for j in range(int((dur + 0.04) * RATE))]
            add(s, swing_time(bar, k))

    # Drums: stomping kick (1, 3 and the shuffle before 3), fat snare on 2 and 4,
    # tambourine on the swung eighths.
    kick = sweep_tone(0.16, 120, 40, lambda p: math.sin(2 * math.pi * p), vol=0.6, decay=18)
    snare = mix(lowpass(noise(0.2, vol=0.33, decay=16), 0.55),
                sweep_tone(0.08, 220, 160, triangle, vol=0.22, decay=30))
    for bar in range(SWAMP_BARS):
        add(kick, swing_time(bar, 0))
        add(kick, swing_time(bar, 3))
        add(kick, swing_time(bar, 4))
        add(snare, swing_time(bar, 2))
        add(snare, swing_time(bar, 6))
        if bar % 4 == 3:  # turnaround fill
            add(snare, swing_time(bar, 7))
        for e in range(8):
            tam = noise(0.06, vol=0.07 if e % 2 else 0.1, decay=60)
            tam = [h - l for h, l in zip(tam, lowpass(tam, 0.25))]  # crude high-pass: jingly
            add(tam, swing_time(bar, e))

    return out


def main():
    sfx = {
        "shoot": sfx_shoot,
        "hit": sfx_hit,
        "enemy_death": sfx_enemy_death,
        "level_up": sfx_level_up,
        "combo": sfx_combo,
        "player_hurt": sfx_player_hurt,
        "achievement": sfx_achievement,
        "menu_select": sfx_menu_select,
    }
    for name, fn in sfx.items():
        write_wav(os.path.join(ROOT, "sfx", name + ".wav"), fn())
    write_wav(os.path.join(ROOT, "music", "hallway_hustle.wav"), music())
    write_wav(os.path.join(ROOT, "music", "swamp_stomp.wav"), swamp_music())


if __name__ == "__main__":
    main()
