#!/usr/bin/env python3
"""Makes the video tutorial from the running app (Linux).

  tutorial.py voice            narration for every say() line in film_script.h
  tutorial.py film [scene...]  records scenes (two at a time)
  tutorial.py mix              joins everything into Circuit-Tutorial.mp4 with chapters and captions

Needs ffmpeg, xvfb, a build with -DGCL_FILM=ON, and the Kokoro voice (kokoro-onnx; model files in $TTS)."""
import os, re, sys, json, hashlib, subprocess, concurrent.futures as cf
import numpy as np
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); W = os.environ.get('FILM', '/home/claude/film'); TTS = os.environ.get('TTS', '/home/claude/tts')
EXE = ROOT + '/build/gcl_film_artefacts/Release/gcl_film'; SR = 48000; os.makedirs(W + '/voice', exist_ok=True)
src = open(ROOT + '/tools/film_script.h').read(); scenes = sorted(set(re.findall(r'\{ "(s\d\d)"', src)))
SAY = [('CPU', 'C P U'), ('F1', 'F one'), ('NAM', 'nam'), ('R rotates', 'The R key rotates'), ('and F fits', 'and the F key fits')]
def lines(): return list(dict.fromkeys(json.loads('"' + t + '"') for t in re.findall(r'f\.say\("((?:[^"\\]|\\.)*)"', src)))
def voice():
    import soundfile as sf; from kokoro_onnx import Kokoro
    k = None; tsv = []
    for t in lines():
        spoken = t
        for a, b in SAY: spoken = spoken.replace(a, b)
        f = f"{W}/voice/{hashlib.md5(spoken.encode()).hexdigest()[:12]}.wav"
        if not os.path.exists(f):
            k = k or Kokoro(TTS + '/kokoro-v1.0.onnx' if os.path.exists(TTS + '/kokoro-v1.0.onnx') else TTS + '/m.onnx', TTS + '/v.bin'); x, sr = k.create(spoken, voice='am_michael', speed=1.0, lang='en-us')
            on = np.nonzero(np.abs(x) > .01)[0]; x = x[max(0, on[0] - 600):on[-1] + 2400]; sf.write(f, x * .1 / np.sqrt(np.mean(x[np.abs(x) > .02] ** 2)), sr)
        tsv.append(f"{t}\t{sf.info(f).duration:.3f}\t{f}")
    open(W + '/voice.tsv', 'w').write('\n'.join(tsv)); print(len(tsv), 'lines,', round(sum(float(l.split(chr(9))[1]) for l in tsv)), 's')
def film(which):
    def one(s): r = subprocess.run(['xvfb-run', '-a', '-s', '-screen 0 1920x960x24', EXE, s, W, W + '/voice.tsv'], capture_output=True, text=True, env={**os.environ, 'HOME': f'{W}/home-{s}'}); return s, r.returncode, (r.stdout + r.stderr).strip()
    with cf.ThreadPoolExecutor(2) as p:
        for s, rc, o in p.map(one, which or scenes): print(s, rc, o, flush=True)
def mix():
    import soundfile as sf, soxr
    parts, t, marks, caps = [], 0., [], []
    for s in scenes:
        x = np.fromfile(f'{W}/{s}.f32', np.float32).reshape(-1, 2).copy(); gain = np.ones(len(x), np.float32); v = np.zeros(len(x), np.float32)
        for l in filter(None, open(f'{W}/{s}.voice').read().split('\n')):
            at, f, d, text = l.split('\t'); at = float(at); y, sr = sf.read(f, dtype='float32'); y = soxr.resample(y, sr, SR); i = int(at * SR); y = y[:len(v) - i]; v[i:i + len(y)] += y; gain[max(0, i - 4000):i + len(y) + 4000] = .30; caps.append((t + at, t + at + float(d), text))
        n = 4800; c = np.cumsum(np.insert(np.pad(gain, (n // 2, n - n // 2), mode='edge'), 0, 0., axis=0), dtype=np.float64); gain = ((c[n:] - c[:-n]) / n)[:len(x)]
        name = re.search(r'"' + s + r'".*?chapterCard\(\d+, "([^"]+)"', src, re.S); marks.append((t, {'s00': 'Welcome', 's01': 'Set up your sound'}.get(s) or name.group(1))); parts.append(x * gain[:, None] + v[:, None]); t += len(x) / SR
    a = np.concatenate(parts); pk = np.abs(a).max(); print('peak', pk, 'length', t); a *= min(1, .9 / pk); sf.write(W + '/mix.wav', a, SR, subtype='PCM_24')
    ts = lambda q: f"{int(q // 3600):02d}:{int(q // 60 % 60):02d}:{int(q % 60):02d},{int(q % 1 * 1000):03d}"
    open(W + '/captions.srt', 'w').write('\n'.join(f"{i + 1}\n{ts(b)} --> {ts(e)}\n{x}\n" for i, (b, e, x) in enumerate(caps))); open(W + '/meta.txt', 'w').write(';FFMETADATA1\ntitle=Circuit video tutorial\n' + ''.join(f"[CHAPTER]\nTIMEBASE=1/1000\nSTART={int(b * 1000)}\nEND={int((marks[i + 1][0] if i + 1 < len(marks) else t) * 1000)}\ntitle={n}\n" for i, (b, n) in enumerate(marks)))
    open(W + '/list.txt', 'w').write(''.join(f"file '{W}/{s}.mp4'\n" for s in scenes)); out = W + '/Circuit-Tutorial.mp4'
    subprocess.run(['ffmpeg', '-loglevel', 'error', '-y', '-f', 'concat', '-safe', '0', '-i', W + '/list.txt', '-i', W + '/mix.wav', '-i', W + '/meta.txt', '-map', '0:v', '-map', '1:a', '-map_metadata', '2', '-c:v', 'copy', '-af', 'loudnorm=I=-16:TP=-1.5:LRA=11', '-ar', '48000', '-c:a', 'aac', '-b:a', '192k', '-movflags', '+faststart', out], check=True)
    for b, n in marks: print(f"{int(b // 60)}:{int(b % 60):02d} {n}")
{'voice': voice, 'film': lambda: film(sys.argv[2:]), 'mix': mix}[sys.argv[1]]()
