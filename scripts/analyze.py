#!/usr/bin/env python3
"""Aggregate independent wbbench processes into the tables of REPORT.md.

usage: analyze.py DIR PREFIX LABEL OUT.md [--runs N] [--rounds N] [--allow-incomplete] [--allow-unpinned]
       analyze.py results/reference-run aes256 AES-256 results/reference-run/report_aes256.md

Input: DIR/PREFIX_run<i>_{micro,setup,rec}.jsonl, written by scripts/run_all.sh (one process each).

Estimators
  typical  per round: median of the 60 repetitions; per process: median over the rounds
  fastest  per round: minimum of the 60 repetitions; per process: median over the rounds
  best     per process: the minimum over all rounds of the per-round minimum, i.e. the best timing observed in the
           process. The VM switches scalar Keccak code between a fast state and a state about 21 percent slower
           (and occasionally 75 percent slower) for stretches of milliseconds to minutes, so typical values can be
           dominated by the slow state in a whole process. Disturbances only add time, so the best observation is
           the cost in the undisturbed state; across processes we take the median and [min, max] of the per-process
           best values.
  paired   a difference or a percentage is formed inside every round from the variants that were timed back to
           back in that round on identical inputs; per process we take the median over the rounds, across
           processes the median and [min, max] of those per-process medians.
Percentages are relative to the first operand of the same round (Concertina for conc - anim_sched, the repository
order for anim_repo - anim_sched). Cycles are TSC reference cycles on
x86-64 and core cycles on AArch64.

The script reports missing processes, missing sections and missing samples and exits with status 2 unless
--allow-incomplete is given (incomplete processes are then left out and listed in the report).
"""
import glob, json, math, os, re, statistics as S, sys

MODES = ['anim_lib', 'anim_repo', 'anim_sched', 'conc', 'hctr2_tuned', 'hctr2_tuned_ct', 'hctr2_ref', 'hctr2_ref_gen', 'hctr2_ref_asis']
TRIO = ('anim_repo', 'anim_sched', 'conc')
OPS = ('enc', 'dec')
LENS = (32, 48, 64, 128, 256, 512, 1024, 4096, 16384)
SWEEP = (32, 48, 64, 256)
PROBES = (1, 2)
MICRO = ['e', 'd', 'e_pair_parallel', 'd_pair_parallel', 'keccak_f',
         'h_anim_t0', 'h_anim_t16', 'h_anim_t64', 'h_anim_t1024', 'h_conc_t0', 'h_conc_t16', 'h_conc_t64', 'h_conc_t1024',
         'h_repo_t0', 'h_repo_t16', 'h_repo_t1024']
SETUP = ['setup_anim', 'setup_conc', 'setup_hctr2', 'setup_anim_lib', 'setup_hctr2_ref', 'setup_hctr2_ref_asis']
BATCH = 60


def med(x):
    return S.median(x)


def summ(v):
    return med(v), min(v), max(v)


def fr(t, nd=0):
    return f"{t[0]:.{nd}f} [{t[1]:.{nd}f}, {t[2]:.{nd}f}]"


def f0(t):
    return f"{t[0]:.0f}"


def expected_rec_keys():
    k = set()
    for m in MODES:
        for op in OPS:
            for L in LENS:
                k.add(('lat', m, op, L, 0)); k.add(('thr', m, op, L, 0))
    for m in TRIO:
        for op in OPS:
            for L in SWEEP:
                for p in PROBES:
                    k.add(('lat', m, op, L, p))
    return k


def finite_pos(v):
    return all(isinstance(x, (int, float)) and math.isfinite(x) and x > 0 for x in v)


class Run:
    def __init__(self, idx):
        self.idx = idx; self.meta = {}; self.micro = {}; self.setup = {}; self.lat = {}; self.thr = {}; self.errors = []

    def load(self, part, path, rounds, keybytes, allow_unpinned):
        err = self.errors.append
        if not os.path.exists(path):
            err(f"{os.path.basename(path)}: file missing"); return
        rows = []
        for n, l in enumerate(open(path), 1):
            try:
                rows.append(json.loads(l))
            except ValueError:
                err(f"{os.path.basename(path)}: line {n} is not valid JSON (truncated file?)"); return
        base = os.path.basename(path)
        if not rows or rows[0].get('sec') != 'meta':
            err(f"{base}: no meta line"); return
        meta = rows[0]; self.meta[part] = meta
        if rows[-1].get('sec') != 'end':
            err(f"{base}: no end marker, the process did not finish")
        ghz = rows[-1].get('core_ghz_end', meta.get('tsc_ghz'))
        if abs(ghz / meta['tsc_ghz'] - 1) > 0.02:
            err(f"{base}: the core clock changed from {meta['tsc_ghz']} to {ghz} GHz during the process")
        if meta.get('only') != part:
            err(f"{base}: expected section '{part}', file says '{meta.get('only')}'")
        if meta.get('key_bytes') != keybytes:
            err(f"{base}: key_bytes {meta.get('key_bytes')} instead of {keybytes}")
        if rounds is not None and meta.get('rounds') != rounds:
            err(f"{base}: {meta.get('rounds')} rounds instead of {rounds}")
        if not meta.get('pin_ok') and meta.get('pin_supported', 1) and not allow_unpinned:
            err(f"{base}: CPU pinning was not verified (pin_ok = {meta.get('pin_ok')})")
        R = meta.get('rounds', 0)
        for d in rows[1:]:
            s = d.get('sec')
            if s == 'micro':
                self.micro[d['name']] = d
            elif s == 'setup':
                self.setup[d['name']] = d
            elif s in ('lat', 'thr'):
                key = (s, d['mode'], d['op'], d['len'], d['hash_probe'])
                if key in (self.lat if s == 'lat' else self.thr):
                    err(f"{base}: duplicate configuration {key}")
                (self.lat if s == 'lat' else self.thr)[key[1:]] = d
        if part == 'micro':
            for n in MICRO:
                d = self.micro.get(n)
                if d is None: err(f"{base}: micro quantity {n} missing")
                else:
                    for f in ('min', 'med'):
                        if len(d.get(f, [])) != R or not finite_pos(d.get(f, [])): err(f"{base}: {n}.{f} has missing or invalid samples")
        elif part == 'setup':
            for n in SETUP:
                d = self.setup.get(n)
                if d is None: err(f"{base}: setup measurement {n} missing")
                elif len(d.get('samples', [])) != R or not finite_pos(d['samples']): err(f"{base}: {n} has missing or invalid samples")
        elif part == 'rec':
            have = {('lat',) + k for k in self.lat} | {('thr',) + k for k in self.thr}
            miss = sorted(expected_rec_keys() - have)
            if miss:
                err(f"{base}: {len(miss)} configurations missing, first: {miss[0]}")
            for dd, kind in ((self.lat, 'lat'), (self.thr, 'thr')):
                for k, d in dd.items():
                    for f in ('min', 'med'):
                        if len(d.get(f, [])) != R or not finite_pos(d.get(f, [])):
                            err(f"{base}: {kind} {k}.{f} has missing or invalid samples"); break
            for k, d in self.lat.items():
                if k[3] == 0 and k[2] == 48 and k[0] in TRIO:
                    raw = d.get('raw')
                    if raw is None or len(raw) != R * BATCH or not finite_pos(raw):
                        err(f"{base}: raw repetitions missing for {k}")
                    else:                       # the stored aggregates must follow from the raw repetitions
                        for r in range(R):
                            v = sorted(raw[r * BATCH:(r + 1) * BATCH])
                            if abs(v[0] - d["min"][r]) > 0.02 or abs(0.5 * (v[BATCH // 2 - 1] + v[BATCH // 2]) - d["med"][r]) > 0.02:
                                err(f"{base}: raw repetitions disagree with the stored per-round values for {k}"); break

    # ---- per-process statistics -------------------------------------------------------------------------------
    @staticmethod
    def stat(d, field):
        if field == 'best':
            return min(d['min'])
        return med(d[field])

    def m(self, name, field='med'):
        return self.stat(self.micro[name], field)

    def L(self, mode, op, ln, probe=0, field='med'):
        return self.stat(self.lat[(mode, op, ln, probe)], field)

    def T(self, mode, op, ln, field='med'):
        return self.stat(self.thr[(mode, op, ln, 0)], field)

    def dl(self, a, b, op, ln, probe=0, field='med', rel=False):
        xa = self.lat[(a, op, ln, probe)][field]; xb = self.lat[(b, op, ln, probe)][field]
        return med([(p - q) / p * 100 if rel else p - q for p, q in zip(xa, xb)])

    def dt(self, a, b, op, ln, field='med', rel=False):
        xa = self.thr[(a, op, ln, 0)][field]; xb = self.thr[(b, op, ln, 0)][field]
        return med([(p - q) / p * 100 if rel else p - q for p, q in zip(xa, xb)])


class Agg:
    def __init__(self, runs):
        self.runs = runs; self.n = len(runs)
        self.meta = runs[0].meta['rec']

    def a(self, f):
        return summ([f(r) for r in self.runs])

    def micro(self, n, field='med'): return self.a(lambda r: r.m(n, field))
    def lat(self, mode, op, ln, probe=0, field='med'): return self.a(lambda r: r.L(mode, op, ln, probe, field))
    def thr(self, mode, op, ln, field='med'): return self.a(lambda r: r.T(mode, op, ln, field))
    def setup(self, n): return self.a(lambda r: med(r.setup[n]['samples']))
    def dl(self, x, y, op, ln, probe=0, field='med', rel=False): return self.a(lambda r: r.dl(x, y, op, ln, probe, field, rel))
    def dt(self, x, y, op, ln, field='med', rel=False): return self.a(lambda r: r.dt(x, y, op, ln, field, rel))
    def ratio(self, x, y, op, ln): return self.a(lambda r: r.L(x, op, ln) / r.L(y, op, ln))


def load_runs(d, prefix, nruns, rounds, keybytes, allow_unpinned):
    good, bad, notes = [], [], []
    found = sorted({int(m.group(1)) for f in glob.glob(os.path.join(d, f"{prefix}_run*_*.jsonl"))
                    for m in [re.search(r"_run(\d+)_", os.path.basename(f))] if m})
    for i in range(1, nruns + 1):
        if i not in found:
            notes.append(f"run {i}: no files found"); continue
        r = Run(i)
        for part in ('micro', 'setup', 'rec'):
            r.load(part, os.path.join(d, f"{prefix}_run{i}_{part}.jsonl"), rounds, keybytes, allow_unpinned)
        (bad if r.errors else good).append(r)
        notes += [f"run {i}: {e}" for e in r.errors]
    for i in found:
        if i > nruns:
            notes.append(f"run {i}: not expected (--runs {nruns}), ignored")
    return good, bad, notes


def report(runs, label, notes):
    A = Agg(runs); P = []; w = P.append
    meta = A.meta; g = meta['tsc_ghz']
    mm = [r.meta[p] for r in runs for p in r.meta]
    pinned = all(x.get('pin_ok') for x in mm)
    w(f"## {label}\n")
    w(f"Machine: {meta['cpu']}, kernel {meta.get('kernel', '?')}, hypervisor flag {'set' if meta.get('hypervisor') else 'not set'}, {meta.get('cpus_online', '?')} CPUs online, "
      f"{'compiler' if meta.get('clock') == 'core' else 'gcc'} {meta['cc']}. {'Core clock' if meta.get('clock') == 'core' else 'TSC'} {g:.2f} GHz (1 cycle = {1 / g:.3f} ns). {'Keccak with the SHA-3 instructions. ' if meta.get('keccak') == 'sha3' else ''}"
      f"CPU pinning: {'verified in every process (affinity mask of one CPU, sched_getcpu equal to it at start)' if pinned else 'NOT verified in every process'}; "
      f"CPU {meta.get('pin_requested')}.\n")
    w(f"{A.n} processes x {meta['rounds']} rounds. In every round each configuration is timed {BATCH} times; per round we keep the minimum (fastest) and the median (typical) of the repetitions. "
      f"Variants of one group are timed back to back on identical start inputs, buffer address and chain length, in a rotating and reversing order. "
      f"Tables show the median over processes and, in brackets, the [min, max] over processes.\n")
    if notes:
        w("Data problems:\n")
        for n in notes: w(f"- {n}")
        w("")
    else:
        w("Completeness check: all expected processes, sections, configurations and samples are present.\n")

    # ---------------------------------------------------------------- primitives
    w("### 1. e, d and h\n")
    w("| quantity | typical | typical [min, max] over processes | best observed | best [min, max] over processes | per-round fastest |\n|---|---:|---:|---:|---:|---:|")
    names = {'e': 'e: AES forward, one block', 'd': 'd: AES inverse, one block', 'e_pair_parallel': 'two independent forward blocks under two keys',
             'd_pair_parallel': 'two independent inverse blocks under two keys', 'keccak_f': 'Keccak-f[1600]',
             'h_anim_t0': 'h: HMAC-SHA3-256, Animagus frame, empty tail', 'h_anim_t16': 'h: HMAC-SHA3-256, Animagus frame, 16-byte tail',
             'h_anim_t64': 'h: HMAC-SHA3-256, Animagus frame, 64-byte tail', 'h_anim_t1024': 'h: HMAC-SHA3-256, Animagus frame, 1024-byte tail',
             'h_conc_t0': 'h: HMAC-SHA3-256, Concertina frame, empty tail', 'h_conc_t16': 'h: HMAC-SHA3-256, Concertina frame, 16-byte tail',
             'h_conc_t64': 'h: HMAC-SHA3-256, Concertina frame, 64-byte tail', 'h_conc_t1024': 'h: HMAC-SHA3-256, Concertina frame, 1024-byte tail',
             'h_repo_t0': "h: Animagus repository's own hmac_sha3_256_core_v2, empty tail", 'h_repo_t16': "h: Animagus repository's own hmac_sha3_256_core_v2, 16-byte tail",
             'h_repo_t1024': "h: Animagus repository's own hmac_sha3_256_core_v2, 1024-byte tail"}
    for k in MICRO:
        t = A.micro(k); f = A.micro(k, 'min'); u = A.micro(k, 'best')
        w(f"| {names[k]} | {t[0]:.1f} | [{t[1]:.1f}, {t[2]:.1f}] | {u[0]:.1f} | [{u[1]:.1f}, {u[2]:.1f}] | {f[0]:.1f} |")
    e = A.micro('e', 'best')[0]; d = A.micro('d', 'best')[0]; h16 = A.micro('h_anim_t16', 'best')[0]
    ratio_de = A.a(lambda r: r.m('d', 'best') / r.m('e', 'best')); ratio_he = A.a(lambda r: r.m('h_anim_t16', 'best') / r.m('e', 'best'))
    w(f"\nbest-observed values: d/e = {ratio_de[0]:.3f} [{ratio_de[1]:.3f}, {ratio_de[2]:.3f}]; h(16-byte tail)/e = {ratio_he[0]:.0f} [{ratio_he[1]:.0f}, {ratio_he[2]:.0f}]; "
      f"2e/(2h+5e) = {2 * e / (2 * h16 + 5 * e) * 100:.2f} %.\n")
    w("Per-round spread of the micro measurements inside one process (typical value of the fastest 10 percent, the median and the slowest 10 percent of the rounds, median over processes):\n")
    w("| quantity | fastest decile of rounds | median round | slowest decile of rounds |\n|---|---:|---:|---:|")
    for k in ('keccak_f', 'h_anim_t0', 'h_anim_t16', 'h_conc_t16'):
        def q(r, p, k=k):
            x = sorted(r.micro[k]['med']); return x[min(len(x) - 1, int(p * len(x)))]
        lo = A.a(lambda r: q(r, 0.1)); md = A.a(lambda r: q(r, 0.5)); hi = A.a(lambda r: q(r, 0.9))
        w(f"| {names[k]} | {lo[0]:.1f} | {md[0]:.1f} | {hi[0]:.1f} |")
    w("")

    # ---------------------------------------------------------------- model
    def model_rows(field):
        out = []
        def mk(L, design, mode, op, form, fn):
            pred = [fn(r) for r in runs]
            meas = [r.L(mode, op, L, 0, field) for r in runs]
            err = [(m_ - p_) / p_ * 100 for m_, p_ in zip(meas, pred)]
            out.append((L, design, op, form, summ(pred), summ(meas), summ(err), summ([m_ - p_ for m_, p_ in zip(meas, pred)])))
        for L, ha, hc in ((32, 'h_anim_t0', 'h_conc_t0'), (48, 'h_anim_t16', 'h_conc_t16')):
            mf = lambda r, n: r.m(n, field)
            if L == 32:
                mk(L, 'Concertina', 'conc', 'enc', '2h + 4e', lambda r, ha=ha, hc=hc: 2 * mf(r, hc) + 4 * mf(r, 'e'))
                mk(L, 'Concertina', 'conc', 'dec', '2h + 4e', lambda r, ha=ha, hc=hc: 2 * mf(r, hc) + 4 * mf(r, 'e'))
                mk(L, 'Animagus', 'anim_sched', 'enc', '2h + 3e', lambda r, ha=ha, hc=hc: 2 * mf(r, ha) + 3 * mf(r, 'e'))
                mk(L, 'Animagus', 'anim_sched', 'dec', '2h + 2d + e', lambda r, ha=ha, hc=hc: 2 * mf(r, ha) + 2 * mf(r, 'd') + mf(r, 'e'))
                mk(L, 'Animagus, repository order', 'anim_repo', 'enc', '2h + 3e', lambda r, ha=ha, hc=hc: 2 * mf(r, ha) + 3 * mf(r, 'e'))
                mk(L, 'Animagus, repository order', 'anim_repo', 'dec', '2h + 2d + e', lambda r, ha=ha, hc=hc: 2 * mf(r, ha) + 2 * mf(r, 'd') + mf(r, 'e'))
            else:
                mk(L, 'Concertina', 'conc', 'enc', '2h + 5e', lambda r, ha=ha, hc=hc: 2 * mf(r, hc) + 5 * mf(r, 'e'))
                mk(L, 'Concertina', 'conc', 'dec', '2h + 5e', lambda r, ha=ha, hc=hc: 2 * mf(r, hc) + 5 * mf(r, 'e'))
                mk(L, 'Animagus', 'anim_sched', 'enc', '2h + 3e', lambda r, ha=ha, hc=hc: 2 * mf(r, ha) + 3 * mf(r, 'e'))
                mk(L, 'Animagus', 'anim_sched', 'dec', '2h + d + 2e', lambda r, ha=ha, hc=hc: 2 * mf(r, ha) + mf(r, 'd') + 2 * mf(r, 'e'))
                mk(L, 'Animagus, repository order', 'anim_repo', 'enc', '2h + 4e', lambda r, ha=ha, hc=hc: 2 * mf(r, ha) + 4 * mf(r, 'e'))
                mk(L, 'Animagus, repository order', 'anim_repo', 'dec', '2h + 2d + 2e', lambda r, ha=ha, hc=hc: 2 * mf(r, ha) + 2 * mf(r, 'd') + 2 * mf(r, 'e'))
        return out

    for field, title in (('med', 'typical'), ('best', 'best observed')):
        w(f"### 2{'' if field == 'med' else 'b'}. Latency model against measurement ({title}; h, e, d and the record latency with the same statistic)\n")
        w("Each process is compared with its own micro measurements (h, e, d from the same run number). Model terms: two complete HMACs in sequence, AES layers on the critical path, "
          "independent AES calls in one layer overlap, no overlap between AES and Keccak work. Layers on the critical path: Concertina 4 (32 bytes) and 5 (48 bytes, the CTR layer follows the four Feistel layers); "
          "Animagus scheduled 3 at both lengths (at 48 bytes the final head pair and the CTR layer are independent and issued together); Animagus in the repository order 3 at 32 bytes and 4 at 48 bytes "
          "(the final head pair follows the output hash, so the model leaves it exposed).\n")
        w("| bytes | design | direction | model | predicted | measured | measured - predicted | error |\n|---:|---|---|---|---:|---:|---:|---:|")
        for L, design, op, form, pr, me, er, df in model_rows(field):
            w(f"| {L} | {design} | {op} | {form} | {pr[0]:.0f} | {me[0]:.0f} | {fr(df)} | {er[0]:+.1f} % [{er[1]:+.1f}, {er[2]:+.1f}] |")
        w("")

    w("### 2c. Predicted and measured differences\n")
    w("Predicted from the best-observed micro values with the layer counts of table 2. conc - anim_sched: 2e (encryption) and 3e - d (decryption) at 48 bytes, e and 3e - 2d at 32 bytes. "
      "anim_repo - anim_sched: the model gives e (encryption) and d (decryption) at 48 bytes, where the scheduled order hides the final head pair behind the CTR layer, and 0 at 32 bytes, where there is no CTR layer. "
      "A measured value below the prediction means that the hardware hides part of the exposed layer without the reordering.\n")
    w("| bytes | op | difference | predicted | measured, typical | measured, fastest |\n|---:|---|---|---:|---:|---:|")
    E = lambda r: r.m('e', 'best'); D = lambda r: r.m('d', 'best')
    for L in (32, 48):
        for op in OPS:
            pr = A.a(lambda r: (0.0 if L == 32 else (E(r) if op == 'enc' else D(r))))
            w(f"| {L} | {op} | anim_repo - anim_sched | {pr[0]:.0f} | {fr(A.dl('anim_repo', 'anim_sched', op, L))} | {fr(A.dl('anim_repo', 'anim_sched', op, L, 0, 'min'))} |")
            pr = A.a(lambda r: (E(r) if op == 'enc' else 3 * E(r) - 2 * D(r)) if L == 32 else (2 * E(r) if op == 'enc' else 3 * E(r) - D(r)))
            w(f"| {L} | {op} | conc - anim_sched | {pr[0]:.0f} | {fr(A.dl('conc', 'anim_sched', op, L))} | {fr(A.dl('conc', 'anim_sched', op, L, 0, 'min'))} |")
    w("")

    # ---------------------------------------------------------------- latency
    lat_cols = ('conc', 'anim_repo', 'anim_sched', 'hctr2_ref', 'hctr2_ref_gen', 'anim_lib')
    w("### 3. Single-record latency (record i+1 takes record i's output as input and as tweak), typical cycles\n")
    for op, nm in (('enc', 'Encryption'), ('dec', 'Decryption')):
        w(f"{nm}:\n")
        w("| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |\n|---:|---:|---:|---:|---:|---:|---:|")
        for L in LENS:
            w(f"| {L} | " + " | ".join(f0(A.lat(m, op, L)) for m in lat_cols) + " |")
        w("")
    w("Best-observed latency (minimum over all rounds of the per-round fastest timing, cycles), same layout:\n")
    for op, nm in (('enc', 'Encryption'), ('dec', 'Decryption')):
        w(f"{nm}:\n")
        w("| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |\n|---:|---:|---:|---:|---:|---:|---:|")
        for L in LENS:
            w(f"| {L} | " + " | ".join(f0(A.lat(m, op, L, 0, 'best')) for m in lat_cols) + " |")
        w("")
    w("### 3a. Gains (positive = anim_sched faster), paired inside each round\n")
    w("conc - anim_sched is the end-to-end difference; anim_repo - anim_sched is the effect of issuing the last two head AES calls before CTR and the output hash. "
      "Percentages are relative to the first variant in the same round. Cycles and percent: median over processes [min, max over processes].\n")
    w("| op | bytes | conc - anim_sched | % of conc | anim_repo - anim_sched | % of anim_repo | conc - anim_repo | % of conc |\n|---|---:|---:|---:|---:|---:|---:|---:|")
    for op in OPS:
        for L in LENS:
            w(f"| {op} | {L} | {fr(A.dl('conc', 'anim_sched', op, L))} | {fr(A.dl('conc', 'anim_sched', op, L, 0, 'med', True), 2)} | "
              f"{fr(A.dl('anim_repo', 'anim_sched', op, L))} | {fr(A.dl('anim_repo', 'anim_sched', op, L, 0, 'med', True), 2)} | "
              f"{fr(A.dl('conc', 'anim_repo', op, L))} | {fr(A.dl('conc', 'anim_repo', op, L, 0, 'med', True), 2)} |")
    w("")
    w("### 3b. Typical against fastest trials\n")
    w("Same paired differences with the per-round minimum instead of the per-round median. The last column says whether the sign (which variant is ahead) is the same for both statistics in every process.\n")
    w("| op | bytes | difference | typical | fastest | same ordering |\n|---|---:|---|---:|---:|---|")
    for op in OPS:
        for L in LENS:
            for x, y in (('conc', 'anim_sched'), ('anim_repo', 'anim_sched')):
                ty = A.dl(x, y, op, L); fa = A.dl(x, y, op, L, 0, 'min')
                same = all((r.dl(x, y, op, L) > 0) == (r.dl(x, y, op, L, 0, 'min') > 0) for r in runs)
                w(f"| {op} | {L} | {x} - {y} | {fr(ty)} | {fr(fa)} | {'yes' if same else 'NO'} |")
    w("")
    w("### 3c. Is the HCTR2 comparison fair to HCTR2? (reference over shared AES against the reference as published)\n")
    w("Difference = shared minus published, paired inside each round (cycles, median over processes [min, max]).\n")
    w("| op | bytes | ref, shared AES | ref, as published | difference | % of shared | HCTR2 tuned (own POLYVAL) |\n|---|---:|---:|---:|---:|---:|---:|")
    for op in OPS:
        for L in LENS:
            w(f"| {op} | {L} | {f0(A.lat('hctr2_ref', op, L))} | {f0(A.lat('hctr2_ref_asis', op, L))} | {fr(A.dl('hctr2_ref', 'hctr2_ref_asis', op, L))} | "
              f"{fr(A.dl('hctr2_ref', 'hctr2_ref_asis', op, L, 0, 'med', True), 1)} | {f0(A.lat('hctr2_tuned', op, L))} |")
    w("")

    w("### 3d. How often is the paired difference positive?\n")
    w("Per round the difference of the per-round medians of two variants; all rounds of all processes pooled. "
      "share > 0 is the fraction of rounds in which the first variant is slower; p25 and p75 are the quartiles of the pooled differences. "
      "A difference is called resolved in the text when it has the same sign in at least 80 percent of the rounds (share > 0 of at least 0.80, or at most 0.20).\n")
    w("| op | bytes | conc - anim_sched: median | p25 | p75 | share > 0 | anim_repo - anim_sched: median | p25 | p75 | share > 0 |\n|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|")

    def pooled(x, y, op, L):
        d = []
        for r in runs:
            d += [p - q for p, q in zip(r.lat[(x, op, L, 0)]['med'], r.lat[(y, op, L, 0)]['med'])]
        d.sort()

        def qq(f):
            k = (len(d) - 1) * f; i = int(k); j = min(i + 1, len(d) - 1)
            return d[i] + (d[j] - d[i]) * (k - i)
        return med(d), qq(.25), qq(.75), sum(1 for v in d if v > 0) / len(d)
    for op in OPS:
        for L in LENS:
            u = pooled('conc', 'anim_sched', op, L); v = pooled('anim_repo', 'anim_sched', op, L)
            w(f"| {op} | {L} | {u[0]:.0f} | {u[1]:.0f} | {u[2]:.0f} | {u[3]:.2f} | {v[0]:.0f} | {v[1]:.0f} | {v[2]:.0f} | {v[3]:.2f} |")
    w("")

    # ---------------------------------------------------------------- probes
    w("### 4. Hash-cost probes (modified code paths, not conformant)\n")
    w("These are timing probes on modified code, not HMAC-SHA3-256 and not KMAC256. Probe 1 drops the outer permutation of the HMAC and keeps the inner one (one Keccak-f for tails up to 118 bytes, that is records up to 150 bytes, and two at 256 bytes); "
      "probe 2 drops every permutation but keeps the framing, the absorption and all other code, so the AES work and the remaining overhead are what is left. Gains are conc - anim_sched, paired inside each round.\n")
    w("| op | bytes | Keccak-f per hash | Concertina | Animagus scheduled | conc - anim_sched | % of conc | anim_repo - anim_sched |\n|---|---:|---|---:|---:|---:|---:|---:|")
    for op in OPS:
        for L in SWEEP:
            nin = (L - 32 + 17) // 136 + 1
            lab = {0: f"{nin + 1} (HMAC, as specified)", 1: f"{nin} (probe 1)", 2: "0 (probe 2)"}
            for pr in (0, 1, 2):
                w(f"| {op} | {L} | {lab[pr]} | {f0(A.lat('conc', op, L, pr))} | {f0(A.lat('anim_sched', op, L, pr))} | {fr(A.dl('conc', 'anim_sched', op, L, pr))} | "
                  f"{fr(A.dl('conc', 'anim_sched', op, L, pr, 'med', True), 1)} | {fr(A.dl('anim_repo', 'anim_sched', op, L, pr))} |")
    w("")

    # ---------------------------------------------------------------- hctr2 ratios
    w("### 5. Ratio of Animagus (scheduled) to HCTR2 variants, latency, typical, ratio of the per-process values\n")
    w("| op | bytes | anim_sched / HCTR2 ref (CLMUL) | anim_sched / HCTR2 ref (generic POLYVAL) | anim_sched / HCTR2 tuned (64-bit multiplication POLYVAL) | conc / HCTR2 ref (CLMUL) |\n|---|---:|---:|---:|---:|---:|")
    for op in OPS:
        for L in LENS:
            w(f"| {op} | {L} | {fr(A.ratio('anim_sched', 'hctr2_ref', op, L), 1)} | {fr(A.ratio('anim_sched', 'hctr2_ref_gen', op, L), 2)} | "
              f"{fr(A.ratio('anim_sched', 'hctr2_tuned_ct', op, L), 2)} | {fr(A.ratio('conc', 'hctr2_ref', op, L), 1)} |")
    w("")
    w("Latency at 16 KiB, typical cycles, per process (to see whether the order of the modes is stable):\n")
    w("| op | process | anim_sched | conc | HCTR2 ref generic | HCTR2 tuned 64-bit mult. | HCTR2 ref CLMUL |\n|---|---:|---:|---:|---:|---:|---:|")
    for op in OPS:
        for r in runs:
            w(f"| {op} | {r.idx} | " + " | ".join(f"{r.L(m, op, 16384):.0f}" for m in ('anim_sched', 'conc', 'hctr2_ref_gen', 'hctr2_tuned_ct', 'hctr2_ref')) + " |")
    w("")

    # ---------------------------------------------------------------- throughput
    w("### 6. Throughput, independent records (typical cycles per byte)\n")
    thr_cols = ('conc', 'anim_repo', 'anim_sched', 'hctr2_ref', 'hctr2_ref_gen', 'hctr2_tuned_ct', 'anim_lib')
    for op, nm in (('enc', 'Encryption'), ('dec', 'Decryption')):
        w(f"{nm}:\n")
        w("| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | HCTR2 64-bit mult. POLYVAL | Animagus library as published |\n|---:|---:|---:|---:|---:|---:|---:|---:|")
        for L in LENS:
            w(f"| {L} | " + " | ".join(f"{A.thr(m, op, L)[0]:.2f}" for m in thr_cols) + " |")
        w("")
    w("Paired throughput difference conc - anim_sched, cycles per byte and percent of conc (median over processes [min, max]):\n")
    w("| op | bytes | conc - anim_sched | % of conc | anim_repo - anim_sched | % of anim_repo |\n|---|---:|---:|---:|---:|---:|")
    for op in OPS:
        for L in LENS:
            w(f"| {op} | {L} | {fr(A.dt('conc', 'anim_sched', op, L), 3)} | {fr(A.dt('conc', 'anim_sched', op, L, 'med', True), 2)} | "
              f"{fr(A.dt('anim_repo', 'anim_sched', op, L), 3)} | {fr(A.dt('anim_repo', 'anim_sched', op, L, 'med', True), 2)} |")
    w("")
    w("Throughput at 16 KiB per process (typical cycles per byte):\n")
    w("| op | process | anim_sched | conc | HCTR2 ref generic | HCTR2 tuned 64-bit mult. | HCTR2 ref CLMUL |\n|---|---:|---:|---:|---:|---:|---:|")
    for op in OPS:
        for r in runs:
            w(f"| {op} | {r.idx} | " + " | ".join(f"{r.T(m, op, 16384):.3f}" for m in ('anim_sched', 'conc', 'hctr2_ref_gen', 'hctr2_tuned_ct', 'hctr2_ref')) + " |")
    w("")

    # ---------------------------------------------------------------- setup
    w("### 7. Key setup\n")
    w("| design | cycles | microseconds |\n|---|---:|---:|")
    for n, k in [("Animagus (harness, repository KDF)", 'setup_anim'), ("Concertina (x86 port)", 'setup_conc'), ("HCTR2 tuned (AES-NI key schedule)", 'setup_hctr2'),
                 ("HCTR2 reference over shared AES (its own key setup)", 'setup_hctr2_ref'), ("HCTR2 reference as published", 'setup_hctr2_ref_asis'),
                 ("Animagus library animagus_init", 'setup_anim_lib')]:
        t = A.setup(k); w(f"| {n} | {fr(t)} | {t[0] / g / 1000:.1f} |")
    w("")

    # ---------------------------------------------------------------- raw 48 byte experiment
    w("### 8. 48-byte experiment, raw repetitions (real HMAC, ready key, direct 16-byte tweak)\n")
    w("All 6000 timings per variant and process are kept in repetition order. Repetition b of one round was timed for the three variants one after the other (rotating and reversing order), "
      "on the same start inputs and buffer address, so the timings with the same b and round form a triple measured within about 100 microseconds.\n")
    w("Pooled timings of all rounds and processes (cycles per record):\n")
    w("| op | variant | repetitions | median | p10 | p90 | minimum |\n|---|---|---:|---:|---:|---:|---:|")
    for op in OPS:
        for v in TRIO:
            raw = sorted(x for r in runs for x in r.lat[(v, op, 48, 0)]['raw'])
            w(f"| {op} | {v} | {len(raw)} | {med(raw):.0f} | {raw[len(raw) // 10]:.0f} | {raw[len(raw) * 9 // 10]:.0f} | {raw[0]:.0f} |")
    w("")
    w("Differences within a triple (first minus second variant, positive = second variant faster), pooled over all triples: median, 25th and 75th percentile, share of triples with a positive difference; "
      "and the median of each process's triples, median [min, max] over processes.\n")
    w("| op | difference | triples | median | p25 | p75 | positive share | per-process median [min, max] |\n|---|---|---:|---:|---:|---:|---:|---:|")
    for op in OPS:
        for x, y in (('conc', 'anim_sched'), ('anim_repo', 'anim_sched'), ('conc', 'anim_repo')):
            allv = []; pm_ = []
            for r in runs:
                a_ = r.lat[(x, op, 48, 0)]['raw']; b_ = r.lat[(y, op, 48, 0)]['raw']
                dv = [p - q for p, q in zip(a_, b_)]; allv += dv; pm_.append(med(dv))
            sv = sorted(allv); n_ = len(sv)
            w(f"| {op} | {x} - {y} | {n_} | {med(sv):.0f} | {sv[n_ // 4]:.0f} | {sv[n_ * 3 // 4]:.0f} | {sum(1 for t in sv if t > 0) / n_ * 100:.0f} % | {fr(summ(pm_))} |")
    w("")
    return "\n".join(P), A


def main(argv):
    import argparse
    ap = argparse.ArgumentParser(description="Aggregate wbbench processes into report tables")
    ap.add_argument('dir'); ap.add_argument('prefix'); ap.add_argument('label'); ap.add_argument('out')
    ap.add_argument('--runs', type=int); ap.add_argument('--rounds', type=int)
    ap.add_argument('--allow-incomplete', action='store_true'); ap.add_argument('--allow-unpinned', action='store_true')
    o = ap.parse_args(argv)
    mk = re.match(r"aes(\d+)$", o.prefix)
    keybytes = int(mk.group(1)) // 8 if mk else 32
    nruns = o.runs or (5 if keybytes == 32 else 3)
    good, bad, notes = load_runs(o.dir, o.prefix, nruns, o.rounds, keybytes, o.allow_unpinned)
    if notes or len(good) != nruns:
        print(f"INCOMPLETE DATA for {o.prefix}: {len(good)} of {nruns} processes usable", file=sys.stderr)
        for n in notes: print("  " + n, file=sys.stderr)
        if not o.allow_incomplete or not good:
            return 2
    txt, _ = report(good, o.label, notes)
    open(o.out, 'w').write(txt + "\n")
    print(txt)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
