"""Подготовить 8-битную речь из двух моно WAV с помощью FFmpeg и Python 3."""
import math
import struct
import subprocess
import wave
from pathlib import Path

folder = Path(__file__).resolve().parents[1] / "audio"
for name, target in [("da", "da"), ("double-u", "doubleu")]:
    path = folder / (name + ".wav")
    with wave.open(str(path), "rb") as wav:
        assert (wav.getnchannels(), wav.getsampwidth(), wav.getframerate()) == (1, 2, 16000)

    # Удаляем гул, выделяем середину и выравниваем громкость слогов.
    filters = ("highpass=f=240,equalizer=f=1450:t=q:w=1:g=4,"
               "acompressor=threshold=0.065:ratio=3:attack=4:release=65,"
               "atempo=0.89,lowpass=f=4200,lowpass=f=4200")
    raw = subprocess.check_output(["ffmpeg", "-v", "error", "-i", str(path),
                                   "-af", filters, "-f", "f32le", "-"])
    samples = [s[0] for s in struct.iter_unpack("<f", raw)]
    scale = 1.55 / max(0.001, max(map(abs, samples)))
    pcm = bytearray()
    for i, value in enumerate(samples):
        ramp = min(1, i / 160, (len(samples) - i) / 160)
        pcm.append(round(ramp * (128 + 126 * math.tanh(value * scale))))
    assert 0 < len(pcm) <= 16000
    (folder / (target + ".pcm")).write_bytes(pcm)
