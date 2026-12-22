"""Measures the converter model and checks it against its own targets.

Usage: python measure.py path/to/bench
Needs numpy. Exits non-zero if a check fails.
"""
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np

BENCH = sys.argv[1]
OUT = Path(tempfile.mkdtemp()) / "out.bin"
RATES = [44100, 48000, 88200, 96000, 176400, 192000]
failures = []


def run(host=48000, rate=1, sens=1, ext=0, line=18, depth=1, noise=1,
        signal="sine", db=-1.0, f1=1000.0, f2=0.0, n=None):
    n = n or int(host * 6)
    args = [host, rate, sens, ext, line, depth, noise, signal, db, f1, f2, n, OUT]
    text = subprocess.run([BENCH, *map(str, args)], capture_output=True, text=True, check=True).stdout
    latency, overs, prep, cpu = text.split()
    data = np.fromfile(OUT).reshape(2, -1)
    return data, int(latency), int(overs), float(prep), float(cpu)


def tone(x, host, f):
    """Amplitude of a tone, using a flat-sidelobe window."""
    n = len(x)
    t = np.arange(n)
    a = [0.35875, 0.48829, 0.14128, 0.01168]
    w = sum((-1) ** i * c * np.cos(2 * np.pi * i * t / n) for i, c in enumerate(a))
    return 2 * abs(np.sum(x * w * np.exp(-2j * np.pi * f * t / host))) / w.sum()


def db(x):
    return 20 * np.log10(max(x, 1e-12))


def check(name, value, low, high, unit="dB"):
    ok = low <= value <= high
    print(f"{'PASS' if ok else 'FAIL'}  {name}: {value:.3f} {unit}  (allowed {low} to {high})")
    if not ok:
        failures.append(name)


def band_rms(x, host, lo=20, hi=20000):
    n = len(x)
    w = np.hanning(n)
    p = np.abs(np.fft.rfft(x * w)) ** 2
    f = np.fft.rfftfreq(n, 1 / host)
    sel = (f >= lo) & (f <= hi)
    return np.sqrt(2 * p[sel].sum() / n / (w ** 2).sum())


# Gain at the three sensitivities, line-up +18 dBu
for i, want in enumerate([2.0, 0.0, -2.0]):
    d, *_ = run(sens=i, db=-12)
    check(f"gain at +{16 + 2 * i} dBu", db(tone(d[0][48000:], 48000, 1000)) + 12, want - 0.02, want + 0.02)

# Over detection
check("overs, 0 dBFS in at +16 dBu", run(sens=0, db=0)[2], 1, 1e9, "words")
check("overs, -1 dBFS in at +18 dBu", run(sens=1, db=-1)[2], 0, 0, "words")

# Every host rate against every converter rate: latency, level, residue
for host in RATES:
    worst, cpu, prep = -400.0, 0.0, 0.0
    lat_errors = 0
    for r in range(6):
        d, lat, _, p, c = run(host=host, rate=r, noise=0, depth=0, signal="impulse", db=-6, n=host // 2)
        lat_errors += int(np.argmax(np.abs(d[0]))) != lat
        d, _, _, p, c = run(host=host, rate=r, noise=0, depth=0, db=-6, f1=997.0, n=host * 3)
        x = d[0][host:]
        t = np.arange(len(x)) / host
        basis = np.stack([np.sin(2 * np.pi * 997 * t), np.cos(2 * np.pi * 997 * t), np.ones_like(t)], 1)
        res = x - basis @ np.linalg.lstsq(basis, x, rcond=None)[0]
        worst = max(worst, db(band_rms(res, host) * np.sqrt(2)))
        cpu, prep = max(cpu, c), max(prep, p)
    check(f"host {host}: rates with a latency error", lat_errors, 0, 0, "")
    check(f"host {host}: worst resampling residue", worst, -400, -128, "dBFS")
    print(f"      latency {lat} samples, worst CPU {cpu:.1f}% of one core, prepare {prep:.0f} ms")

# Frequency response at 48k
d, lat, *_ = run(signal="impulse", noise=0, depth=0, db=-1, n=96000)
h = np.abs(np.fft.rfft(d[0]))
f = np.fft.rfftfreq(96000, 1 / 48000)
ref = h[2000]
for hz, lo, hi in [(20, -0.05, 0.05), (10000, -0.05, 0.05), (20000, -0.2, 0.05)]:
    check(f"response at {hz} Hz", db(h[int(hz * 2)] / ref), lo, hi)

# Alias rejection: 30 kHz tone in a 96k session, converter at 48k
d, *_ = run(host=96000, rate=1, signal="sine", f1=30000, db=-1, noise=0, depth=0)
check("alias of 30 kHz at 18 kHz", db(tone(d[0][96000:], 96000, 18000)), -400, -115, "dBFS")

# Noise
d, *_ = run(signal="silence", n=48000 * 10)
check("noise, 20 Hz to 20 kHz", db(band_rms(d[0][48000:], 48000) * np.sqrt(2)), -121.0, -118.5, "dBFS")

# Distortion
for f1, dbfs in [(1000, -1), (1000, -20), (6000, -1)]:
    d, *_ = run(f1=f1, db=dbfs, noise=0, n=48000 * 10)
    x = d[0][48000:]
    base = tone(x, 48000, f1)
    print(f"      {f1} Hz at {dbfs} dBFS: H2 {db(tone(x, 48000, 2 * f1) / base):.1f} dB, "
          f"H3 {db(tone(x, 48000, 3 * f1) / base):.1f} dB")
    if (f1, dbfs) == (1000, -1):
        total = np.sqrt(sum(tone(x, 48000, k * f1) ** 2 for k in range(2, 10)))
        check("THD, 1 kHz at -1 dBFS", db(total / base), -116, -106)

# Depth control scales distortion by the same factor
a = tone(run(noise=0, depth=1)[0][0][48000:], 48000, 2000)
b = tone(run(noise=0, depth=10)[0][0][48000:], 48000, 2000)
check("H2 change from 1x to 10x depth", db(b / a), 19, 21)

# Crosstalk
for f1 in (1000, 10000):
    d, *_ = run(signal="leftonly", f1=f1, noise=0, n=48000 * 6)
    print(f"      crosstalk at {f1} Hz: {db(tone(d[1][48000:], 48000, f1)) + 1:.1f} dB")

# Clock: jitter sidebands on 10 kHz, exaggerated so they clear the 24-bit floor
def skirt(ext):
    d, *_ = run(f1=10000, db=-1, noise=0, depth=1000, ext=ext, n=48000 * 10)
    x = d[0][48000:]
    return db(band_rms(x, 48000, 10020, 10400) / band_rms(x, 48000, 9990, 10010))

print(f"      clock noise near 10 kHz at 1000x: INT {skirt(0):.1f} dB, EXT {skirt(1):.1f} dB")

print("\nAll checks passed." if not failures else f"\n{len(failures)} failed: {failures}")
sys.exit(bool(failures))
