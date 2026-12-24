#!/usr/bin/env python3
"""Basic validation for Sete Fragmentos WAV prototypes (stdlib only)."""
from pathlib import Path
import wave

ROOT = Path(__file__).resolve().parents[1] / "assets" / "audio"
files = sorted(ROOT.rglob("*.wav"))
if not files:
    raise SystemExit("Nenhum WAV encontrado")
for path in files:
    with wave.open(str(path), "rb") as f:
        channels = f.getnchannels()
        width = f.getsampwidth()
        rate = f.getframerate()
        frames = f.getnframes()
        duration = frames / float(rate)
        assert channels == 1, (path, channels)
        assert width == 2, (path, width)
        assert rate == 22050, (path, rate)
        assert 0.1 < duration < 180.0, (path, duration)
        print(f"PASS {path.relative_to(ROOT)} | {duration:.2f}s | {rate} Hz | mono PCM16 | {frames} frames")
print(f"Total: {len(files)} WAV(s) validados")
