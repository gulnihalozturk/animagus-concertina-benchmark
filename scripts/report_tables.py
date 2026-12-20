#!/usr/bin/env python3
"""Regenerate the tables of REPORT.md from the raw data in results/reference-run.

usage: report_tables.py DIR                      print every table with its name
       report_tables.py DIR --check REPORT.md    compare every <!-- table:NAME --> block of REPORT.md with the data
       report_tables.py DIR --fill TEMPLATE OUT  write OUT from TEMPLATE, replacing each <!-- table:NAME --> block

A block <!-- table:NAME@SUB --> takes its data from DIR/SUB, for reports that cover more than one series.

A block <!-- table:NAME@SUB --> takes its data from DIR/SUB, for reports that cover more than one series.

DIR is the directory with the aes256_run*_*.jsonl and aes128_run*_*.jsonl files. The statistics are the ones of
scripts/analyze.py (see its header); this script only selects and formats them. Cycles are TSC reference cycles on
x86-64 and core cycles on AArch64.
"""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import analyze as A

LENS = A.LENS


def load(d, prefix, n, kb):
    runs, bad, notes = A.load_runs(d, prefix, n, None, kb, False)
    if bad or notes or len(runs) != n:
        raise SystemExit(f"incomplete data for {prefix}: " + "; ".join(notes))
    return runs


def table(head, align, rows):
    return "\n".join(["| " + " | ".join(head) + " |", "|" + "|".join({'l': '---', 'r': '---:'}[a] for a in align) + "|"] +
                     ["| " + " | ".join(str(c) for c in r) + " |" for r in rows])


def fr(t, nd=0):
    return A.fr(t, nd)


def build(d):
    R = {5: load(d, 'aes256', 5, 32), 3: load(d, 'aes128', 3, 16)}
    r256, r128 = R[5], R[3]
    A6, A1 = A.Agg(r256), A.Agg(r128)
    T = {}

    # ---- e, d, h
    rows = []
    for lab, k in (("e, one AES block forward", 'e'), ("d, one AES block inverse", 'd'), ("two independent blocks under two keys", 'e_pair_parallel'),
                   ("Keccak-f[1600]", 'keccak_f'), ("h, HMAC-SHA3-256, 16-byte tail", 'h_anim_t16'), ("h, 1024-byte tail", 'h_anim_t1024')):
        a = A6.micro(k, 'best')[0]; b = A1.micro(k, 'best')[0]
        rows.append((lab, f"{a:.1f}", f"{b:.1f}"))
    T['edh'] = table(("quantity", "AES-256, cycles", "AES-128, cycles"), "lrr", rows)

    # ---- model (typical against typical)
    def pred(r, L, design, op, f):
        e = r.m('e', f); dd = r.m('d', f)
        ha = r.m('h_anim_t0' if L == 32 else 'h_anim_t16', f); hc = r.m('h_conc_t0' if L == 32 else 'h_conc_t16', f)
        if design == 'conc':
            return ("2h + 4e", 2 * hc + 4 * e) if L == 32 else ("2h + 5e", 2 * hc + 5 * e)
        if design == 'sched':
            if L == 32:
                return ("2h + 3e", 2 * ha + 3 * e) if op == 'enc' else ("2h + 2d + e", 2 * ha + 2 * dd + e)
            return ("2h + 3e", 2 * ha + 3 * e) if op == 'enc' else ("2h + d + 2e", 2 * ha + dd + 2 * e)
        if L == 32:
            return ("2h + 3e", 2 * ha + 3 * e) if op == 'enc' else ("2h + 2d + e", 2 * ha + 2 * dd + e)
        return ("2h + 4e", 2 * ha + 4 * e) if op == 'enc' else ("2h + 2d + 2e", 2 * ha + 2 * dd + 2 * e)
    mode_of = {'conc': 'conc', 'sched': 'anim_sched', 'repo': 'anim_repo'}
    name_of = {'conc': 'Concertina', 'sched': 'Animagus, scheduled', 'repo': 'Animagus, repository order'}
    for key, f in (('model', 'med'), ('model_best', 'best')):
        rows = []
        for L in (32, 48):
            for des in ('conc', 'sched', 'repo'):
                for op in A.OPS:
                    pr, me, er = [], [], []
                    for r in r256:
                        form, p = pred(r, L, des, op, f); m = r.L(mode_of[des], op, L, 0, f)
                        pr.append(p); me.append(m); er.append((m - p) / p * 100)
                    rows.append((L, name_of[des], op, form, f"{A.med(pr):.0f}", f"{A.med(me):.0f}", f"{A.med(er):+.1f} %"))
        T[key] = table(("bytes", "design", "direction", "model", "predicted", "measured", "error"), "rlllrrr", rows)

    # ---- predicted and measured differences
    rows = []
    for L in (32, 48):
        for op in A.OPS:
            e = A6.micro('e', 'best')[0]; dd = A6.micro('d', 'best')[0]
            if L == 48:
                p_rs = e if op == 'enc' else dd
                p_cs = 2 * e if op == 'enc' else 3 * e - dd
            else:
                p_rs = 0.0
                p_cs = e if op == 'enc' else 3 * e - 2 * dd
            rows.append((L, op, "anim_repo - anim_sched", f"{p_rs:.0f}", fr(A6.dl('anim_repo', 'anim_sched', op, L)), fr(A6.dl('anim_repo', 'anim_sched', op, L, 0, 'min'))))
            rows.append((L, op, "conc - anim_sched", f"{p_cs:.0f}", fr(A6.dl('conc', 'anim_sched', op, L)), fr(A6.dl('conc', 'anim_sched', op, L, 0, 'min'))))
            rows.append((L, op, "conc - anim_repo", f"{p_cs - p_rs:.0f}", fr(A6.dl('conc', 'anim_repo', op, L)), fr(A6.dl('conc', 'anim_repo', op, L, 0, 'min'))))
    T['diff'] = table(("bytes", "op", "difference", "predicted", "measured, typical", "measured, fastest"), "rllrrr", rows)

    # ---- single-record latency
    for op, nm in (('enc', 'lat_enc'), ('dec', 'lat_dec')):
        rows = []
        for L in LENS:
            rows.append((L, A6.lat('conc', op, L)[0].__format__('.0f'), A6.lat('anim_sched', op, L)[0].__format__('.0f'),
                         fr(A6.dl('conc', 'anim_sched', op, L)), fr(A6.dl('conc', 'anim_sched', op, L, 0, 'med', True), 2),
                         A6.lat('hctr2_ref', op, L)[0].__format__('.0f'), A6.lat('hctr2_ref_gen', op, L)[0].__format__('.0f')))
        T[nm] = table(("bytes", "Concertina", "Animagus", "gain", "gain %", "HCTR2 CLMUL", "HCTR2 generic"), "rrrrrrr", rows)
    for op, nm in (('enc', 'lat128_enc'), ('dec', 'lat128_dec')):
        rows = []
        for L in LENS:
            rows.append((L, A1.lat('conc', op, L)[0].__format__('.0f'), A1.lat('anim_sched', op, L)[0].__format__('.0f'),
                         fr(A1.dl('conc', 'anim_sched', op, L)), fr(A1.dl('conc', 'anim_sched', op, L, 0, 'med', True), 2)))
        T[nm] = table(("bytes", "Concertina", "Animagus", "gain", "gain %"), "rrrrr", rows)

    # ---- how often positive
    rows = []
    for op in A.OPS:
        for L in LENS:
            cells = []
            for x in ('conc', 'anim_repo'):
                dv = []
                for r in r256:
                    dv += [p - q for p, q in zip(r.lat[(x, op, L, 0)]['med'], r.lat[('anim_sched', op, L, 0)]['med'])]
                dv.sort(); n = len(dv)
                cells += [f"{A.med(dv):.0f}", f"{dv[n // 4]:.0f}", f"{dv[n * 3 // 4]:.0f}", f"{sum(1 for v in dv if v > 0) / n * 100:.0f} %"]
            rows.append((op, L, *cells))
    T['share'] = table(("op", "bytes", "conc - sched median", "p25", "p75", "rounds > 0", "repo - sched median", "p25", "p75", "rounds > 0"), "lrrrrrrrrr", rows)

    # ---- the 48 byte experiment
    rows = []
    for op in A.OPS:
        for x, y in (('conc', 'anim_sched'), ('anim_repo', 'anim_sched'), ('conc', 'anim_repo')):
            allv = []; pm = []
            for r in r256:
                dv = [p - q for p, q in zip(r.lat[(x, op, 48, 0)]['raw'], r.lat[(y, op, 48, 0)]['raw'])]
                allv += dv; pm.append(A.med(dv))
            sv = sorted(allv); n = len(sv)
            rows.append((op, f"{x} - {y}", n, f"{A.med(sv):.0f}", f"{sv[n // 4]:.0f}", f"{sv[n * 3 // 4]:.0f}", f"{sum(1 for t in sv if t > 0) / n * 100:.0f} %", fr(A.summ(pm))))
    T['rec48'] = table(("op", "difference", "triples", "median", "p25", "p75", "share > 0", "per-process median [min, max]"), "llrrrrrr", rows)
    rows = []
    for op in A.OPS:
        for v in A.TRIO:
            raw = sorted(x for r in r256 for x in r.lat[(v, op, 48, 0)]['raw'])
            rows.append((op, v, len(raw), f"{A.med(raw):.0f}", f"{raw[len(raw) // 10]:.0f}", f"{raw[len(raw) * 9 // 10]:.0f}", f"{raw[0]:.0f}"))
    T['rec48_pooled'] = table(("op", "variant", "repetitions", "median", "p10", "p90", "minimum"), "llrrrrr", rows)

    # ---- probes
    rows = []
    for L in (32, 48):
        for op in A.OPS:
            nin = (L - 32 + 17) // 136 + 1
            lab = {0: f"{nin + 1} (HMAC)", 1: f"{nin} (probe 1)", 2: "0 (probe 2)"}
            for pr in (0, 1, 2):
                rows.append((L, op, lab[pr], A6.lat('conc', op, L, pr)[0].__format__('.0f'), A6.lat('anim_sched', op, L, pr)[0].__format__('.0f'),
                             fr(A6.dl('conc', 'anim_sched', op, L, pr)), fr(A6.dl('conc', 'anim_sched', op, L, pr, 'med', True), 1)))
    T['probe'] = table(("bytes", "direction", "Keccak-f per hash", "Concertina", "Animagus", "gain", "gain %"), "rlrrrrr", rows)

    # ---- HCTR2 ratios
    rows = []
    for L in LENS:
        rows.append((L, fr(A6.ratio('anim_sched', 'hctr2_ref', 'enc', L), 1), fr(A6.ratio('anim_sched', 'hctr2_ref_gen', 'enc', L), 2), fr(A6.ratio('anim_sched', 'hctr2_tuned_ct', 'enc', L), 2)))
    T['hctr2'] = table(("bytes", "HCTR2 reference, CLMUL", "HCTR2 reference, generic POLYVAL", "HCTR2, constant-time 64-bit multiplication POLYVAL"), "rrrr", rows)
    rows = []
    for r in r256:
        rows.append((r.idx, *[f"{r.L(m, 'enc', 16384):.0f}" for m in ('anim_sched', 'conc', 'hctr2_tuned_ct', 'hctr2_ref_gen', 'hctr2_ref')],
                     *[f"{r.L(m, 'enc', 16384, 0, 'best'):.0f}" for m in ('anim_sched', 'hctr2_tuned_ct')]))
    T['hctr2_16k'] = table(("process", "Animagus", "Concertina", "HCTR2 64-bit mult.", "HCTR2 generic", "HCTR2 CLMUL", "Animagus, best", "HCTR2 64-bit mult., best"), "rrrrrrrr", rows)

    # ---- throughput
    rows = []
    for L in LENS:
        rows.append((L, *[f"{A6.thr(m, 'enc', L)[0]:.2f}" for m in ('conc', 'anim_sched', 'hctr2_ref', 'hctr2_ref_gen', 'hctr2_tuned_ct')]))
    T['thr'] = table(("bytes", "Concertina", "Animagus", "HCTR2 CLMUL", "HCTR2 generic", "HCTR2 64-bit mult."), "rrrrrr", rows)
    return T


BLOCK = re.compile(r"<!-- table:(\w+(?:@\w+)?) -->\n(.*?)\n?<!-- /table -->", re.S)


def main(argv):
    if not argv:
        print(__doc__); return 2
    if len(argv) == 1:
        for k, v in build(argv[0]).items():
            print(f"<!-- table:{k} -->\n{v}\n<!-- /table -->\n")
        return 0
    T = {}
    for sub in {k.partition('@')[2] for k, _ in BLOCK.findall(open(argv[2]).read())}:
        T.update({k + (sub and '@' + sub): v for k, v in build(os.path.join(argv[0], sub)).items()})
    T = {}
    for sub in {k.partition('@')[2] for k, _ in BLOCK.findall(open(argv[2]).read())}:
        T.update({k + (sub and '@' + sub): v for k, v in build(os.path.join(argv[0], sub)).items()})
    if argv[1] == '--check':
        txt = open(argv[2]).read(); bad = 0; seen = set()
        for m in BLOCK.finditer(txt):
            k = m.group(1); seen.add(k)
            if k not in T:
                print(f"unknown table {k}"); bad += 1
            elif T[k].strip() != m.group(2).strip():
                print(f"table {k} differs from the data"); bad += 1
        print(f"{len(seen)} tables checked, {bad} differ")
        return 1 if bad else 0
    if argv[1] == '--fill':
        txt = open(argv[2]).read()
        out = BLOCK.sub(lambda m: f"<!-- table:{m.group(1)} -->\n{T[m.group(1)]}\n<!-- /table -->", txt)
        open(argv[3], 'w').write(out); return 0
    print(__doc__); return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
