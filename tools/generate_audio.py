#!/usr/bin/env python3
"""Generate original, loopable Sete Fragmentos audio prototypes.

Dependency: numpy. All synthesis is procedural and deterministic; no samples
from commercial games or third-party recordings are used.
"""
from __future__ import annotations
import argparse
import math
import wave
from pathlib import Path
import numpy as np

SR = 22050
OUT = Path(__file__).resolve().parents[1] / "assets" / "audio"


def lowpass(x: np.ndarray, cutoff: float) -> np.ndarray:
    a = math.exp(-2.0 * math.pi * cutoff / SR)
    y = np.empty_like(x, dtype=np.float64)
    z = 0.0
    for i, v in enumerate(x):
        z = (1.0 - a) * float(v) + a * z
        y[i] = z
    return y


def highpass(x: np.ndarray, cutoff: float) -> np.ndarray:
    return x - lowpass(x, cutoff)


def smooth_loop(x: np.ndarray, crossfade_seconds: float = 1.25) -> np.ndarray:
    n = min(int(SR * crossfade_seconds), len(x) // 4)
    if n <= 1:
        return x
    t = np.linspace(0.0, 1.0, n, endpoint=True)
    fade_in = 0.5 - 0.5 * np.cos(np.pi * t)
    blend = x[-n:] * (1.0 - fade_in) + x[:n] * fade_in
    return np.concatenate((x[n:-n], blend))


def tone(seconds: float, freq: float, amp: float, phase: float = 0.0) -> np.ndarray:
    n = int(seconds * SR)
    t = np.arange(n, dtype=np.float64) / SR
    return amp * np.sin(2.0 * np.pi * freq * t + phase)


def noise(seconds: float, seed: int) -> np.ndarray:
    rng = np.random.default_rng(seed)
    return rng.normal(0.0, 1.0, int(seconds * SR)).astype(np.float64)


def write_wav(path: Path, data: np.ndarray, loop: bool = True) -> None:
    if loop:
        data = smooth_loop(data)
    peak = float(np.max(np.abs(data))) if len(data) else 1.0
    if peak > 0.92:
        data = data * (0.92 / peak)
    pcm = np.clip(data, -1.0, 1.0)
    pcm16 = (pcm * 32767.0).astype("<i2")
    path.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(path), "wb") as f:
        f.setnchannels(1)
        f.setsampwidth(2)
        f.setframerate(SR)
        f.writeframes(pcm16.tobytes())


def make_tower() -> np.ndarray:
    sec = 52.0
    t = np.arange(int(sec * SR), dtype=np.float64) / SR
    air = lowpass(noise(sec, 1401), 240) * 0.045
    far_wind = lowpass(noise(sec, 1402), 900) * (0.018 + 0.012 * (0.5 + 0.5*np.sin(2*np.pi*0.018*t)))
    hum = 0.10*np.sin(2*np.pi*41.2*t) + 0.045*np.sin(2*np.pi*61.7*t+0.7)
    harmonics = 0.025*np.sin(2*np.pi*82.4*t+1.1) + 0.012*np.sin(2*np.pi*123.5*t+0.3)
    clock = np.zeros_like(t)
    # Faint irregular mechanical ticks; deliberately not a regular clock loop.
    for at in (5.8, 17.3, 29.1, 42.6):
        i = int(at*SR); n = min(int(0.08*SR), len(t)-i)
        if n > 0:
            q = np.arange(n)/SR
            clock[i:i+n] += 0.022*np.sin(2*np.pi*920*q)*np.exp(-q*46)
    return hum + harmonics + air + far_wind + clock


def make_forest() -> np.ndarray:
    sec = 62.0
    t = np.arange(int(sec * SR), dtype=np.float64) / SR
    raw = noise(sec, 2718)
    wind = lowpass(raw, 480) * (0.10 + 0.06*(0.5+0.5*np.sin(2*np.pi*0.012*t)))
    leaf = highpass(lowpass(noise(sec, 2719), 4200), 800) * 0.022
    drone = 0.055*np.sin(2*np.pi*36.7*t) + 0.035*np.sin(2*np.pi*55.0*t+0.8)
    distant = 0.012*np.sin(2*np.pi*(220.0 + 1.8*np.sin(2*np.pi*0.025*t))*t)
    accents = np.zeros_like(t)
    # Sparse, soft branch/wood creaks.
    for at, f in ((8.3, 390), (22.7, 270), (38.4, 510), (54.2, 330)):
        i = int(at*SR); n = min(int(0.55*SR), len(t)-i)
        if n > 0:
            q = np.arange(n)/SR
            env = np.sin(np.pi*np.minimum(q/0.55,1.0))**2 * np.exp(-q*2.4)
            accents[i:i+n] += 0.035*env*(np.sin(2*np.pi*f*q)+0.2*np.sin(2*np.pi*(f*1.47)*q))
    return wind + leaf + drone + distant + accents


def make_radio() -> np.ndarray:
    sec = 38.0
    t = np.arange(int(sec * SR), dtype=np.float64) / SR
    static = highpass(noise(sec, 5521), 1100) * 0.055
    low = lowpass(noise(sec, 5522), 320) * 0.028
    carrier = 0.035*np.sin(2*np.pi*997*t) + 0.018*np.sin(2*np.pi*1495*t)
    out = static + low + carrier
    # Short, band-limited bursts emulate radio squelch/failed transmissions.
    for at, dur, gain in ((3.5,0.55,0.8),(13.8,0.8,1.0),(25.1,0.45,0.7),(31.4,0.95,0.9)):
        i = int(at*SR); n = min(int(dur*SR), len(t)-i)
        if n > 0:
            q = np.arange(n)/SR
            burst = highpass(noise(dur, int(at*1000)+55), 700)
            env = np.sin(np.pi*np.arange(n)/max(n-1,1))**1.2
            out[i:i+n] += burst[:n]*env*0.13*gain
    return out


def make_chase() -> np.ndarray:
    sec = 48.0
    t = np.arange(int(sec * SR), dtype=np.float64) / SR
    pulse_hz = 1.42
    phase = (t*pulse_hz) % 1.0
    pulse_env = np.exp(-phase*9.0) * (phase < 0.6)
    bass = 0.16*np.sin(2*np.pi*(48.0 + 2.8*np.sin(2*np.pi*0.03*t))*t)
    heartbeat = 0.15*np.sin(2*np.pi*(54 + 7*np.exp(-phase*11))*t) * pulse_env
    strings = 0.045*np.sin(2*np.pi*73.4*t) + 0.03*np.sin(2*np.pi*77.8*t+1.5) + 0.018*np.sin(2*np.pi*110*t)
    rising = 0.035*np.sin(2*np.pi*(180 + 55*(t/sec))*t)
    rush = highpass(lowpass(noise(sec, 7077), 3800), 150) * (0.012 + 0.025*(t/sec))
    # Three soft impacts, spaced to suggest footsteps without becoming a drum beat.
    impacts = np.zeros_like(t)
    for at in (9.0, 20.7, 32.8, 44.1):
        i = int(at*SR); n = min(int(0.24*SR), len(t)-i)
        if n > 0:
            q = np.arange(n)/SR
            impacts[i:i+n] += 0.055*np.sin(2*np.pi*42*q)*np.exp(-q*16)
    return bass + heartbeat + strings + rising + rush + impacts


def make_wind_sfx() -> np.ndarray:
    sec = 12.0
    t = np.arange(int(sec*SR), dtype=np.float64)/SR
    n = lowpass(noise(sec, 8181), 600) * (0.18 + 0.10*(0.5+0.5*np.sin(2*np.pi*0.09*t)))
    n += highpass(lowpass(noise(sec,8182), 3200), 500)*0.025
    return n


def make_static_sfx() -> np.ndarray:
    sec = 2.6
    x = highpass(noise(sec, 9191), 1200)
    t = np.arange(len(x))/SR
    env = np.ones_like(t)
    env[:int(0.12*SR)] = np.linspace(0,1,int(0.12*SR))
    env[-int(0.22*SR):] = np.linspace(1,0,int(0.22*SR))
    return x*env*0.34


def make_branch_sfx() -> np.ndarray:
    sec = 1.7
    n = int(sec*SR)
    t = np.arange(n)/SR
    x = (0.32*np.sin(2*np.pi*115*t + 2.3*np.sin(2*np.pi*4*t)) + 0.16*np.sin(2*np.pi*247*t)) * np.exp(-t*4.8)
    x += highpass(noise(sec, 10101), 900)*np.exp(-t*10)*0.10
    return x


def generate() -> None:
    music = OUT / "music"
    sfx = OUT / "sfx"
    tracks = {
        "01_torre_rotina.wav": make_tower(),
        "02_floresta_suspeita.wav": make_forest(),
        "03_radio_fragmentado.wav": make_radio(),
        "04_perseguicao_final.wav": make_chase(),
    }
    for name, audio in tracks.items():
        write_wav(music/name, audio, loop=True)
    write_wav(sfx/"vento_torre_loop.wav", make_wind_sfx(), loop=True)
    write_wav(sfx/"interferencia_radio.wav", make_static_sfx(), loop=False)
    write_wav(sfx/"galho_quebrando.wav", make_branch_sfx(), loop=False)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--output", type=Path, default=OUT)
    args = parser.parse_args()
    OUT = args.output
    generate()
    print(f"Audio original gerado em: {OUT}")
