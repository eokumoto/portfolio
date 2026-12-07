"""Original cozy loop for the Home page. Everything is synthesized here, no samples."""
"""Run: python3 scripts/home-theme.py out.raw, then
ffmpeg -f s16le -ar 44100 -ac 1 -i out.raw -b:a 80k public/audio/home-theme.mp3"""
import numpy as np, sys
SR = 44100
BPM = 76
BEAT = 60 / BPM
BARS = 16
rng = np.random.default_rng(7)

def midi(n): return 440 * 2 ** ((n - 69) / 12)

def env(n, a, d):
    t = np.arange(n) / SR
    e = np.minimum(1, t / max(a, 1e-4)) * np.exp(-t / d)
    return e

def pluck(freq, dur, amp):  # music-box like bell
    n = int(dur * SR); t = np.arange(n) / SR
    s = (np.sin(2*np.pi*freq*t) + 0.35*np.sin(2*np.pi*2*freq*t)*np.exp(-t/0.25)
         + 0.12*np.sin(2*np.pi*3.01*freq*t)*np.exp(-t/0.12))
    return amp * s * env(n, 0.004, 0.9)

def pad(freqs, dur, amp):
    n = int(dur * SR); t = np.arange(n) / SR
    s = sum(np.sin(2*np.pi*f*t) + 0.6*np.sin(2*np.pi*f*1.003*t) for f in freqs)
    a = np.minimum(1, t/1.2) * np.minimum(1, (dur - t)/1.0).clip(0)
    return amp * s * a / len(freqs)

def bass(freq, dur, amp):
    n = int(dur * SR); t = np.arange(n) / SR
    s = np.sin(2*np.pi*freq*t) + 0.2*np.sin(2*np.pi*2*freq*t)
    return amp * s * env(n, 0.02, 1.2)

# F major: Fmaj7, Dm7, Bbmaj7, C6 ; second half Fmaj7, Am7, Bbmaj7, Csus-C
prog = [
  [53,57,60,64],[50,53,57,60],[46,50,53,57],[48,52,55,57],
  [53,57,60,64],[45,48,52,55],[46,50,53,57],[48,53,55,60],
]
scale = [65,67,69,72,74,76,77,79,81,84]  # F pentatonic-ish upper register
total = BARS * 4 * BEAT
tail = 3.0
out = np.zeros(int((total + tail) * SR) + SR)

def add(sig, at):
    i = int(at * SR); out[i:i+len(sig)] += sig

for bar in range(BARS):
    ch = prog[bar % 8]
    t0 = bar * 4 * BEAT
    add(pad([midi(n) for n in ch], 4*BEAT + 0.8, 0.16), t0)
    add(bass(midi(ch[0]-12), 2*BEAT, 0.22), t0)
    add(bass(midi(ch[0]-12+7 if bar % 2 else ch[0]-12), 2*BEAT, 0.16), t0 + 2*BEAT)
    # melody: eighth-note grid, sparse, favour chord tones
    tones = [n for n in scale if (n % 12) in {c % 12 for c in ch}] or scale
    prev = tones[len(tones)//2]
    phrase_rest = (bar % 4 == 3)
    for step in range(8):
        p = 0.55 if step % 2 == 0 else 0.25
        if phrase_rest and step >= 4: p = 0.0
        if rng.random() < p:
            cand = tones if step % 2 == 0 else scale
            cand = sorted(cand, key=lambda n: abs(n - prev) + rng.random()*4)
            note = cand[0] if rng.random() < 0.6 else cand[min(1, len(cand)-1)]
            prev = note
            add(pluck(midi(note), 2.5, 0.20), t0 + step*BEAT/2)
    # little arpeggio sparkle every other bar
    if bar % 2 == 1:
        for k, n in enumerate(ch[1:]):
            add(pluck(midi(n+12), 1.5, 0.06), t0 + 3*BEAT + k*BEAT/3)

# reverb: convolve with decaying noise
ir_n = int(2.2 * SR)
ir = rng.standard_normal(ir_n) * np.exp(-np.arange(ir_n)/SR/0.55)
ir[0] = 0; ir /= np.sqrt((ir**2).sum()) * 2.2
L = len(out) + ir_n
nfft = 1 << (L-1).bit_length()
wet = np.fft.irfft(np.fft.rfft(out, nfft) * np.fft.rfft(ir, nfft), nfft)[:L]
mix = np.zeros(L); mix[:len(out)] += out; mix += 0.45*wet
# fold tail into start for a seamless loop
N = int(total * SR)
loop = mix[:N].copy(); loop[:L-N] += mix[N:N+(L-N)][:N]
loop /= np.abs(loop).max() / 0.6
# gentle low-pass (one-pole)
y = np.empty_like(loop); acc = 0.0; a = 0.35
for i, v in enumerate(loop): acc += a*(v-acc); y[i] = acc
y /= np.abs(y).max() / 0.6
(y * 32767).astype('<i2').tofile(sys.argv[1])
print(f"{total:.1f}s")
