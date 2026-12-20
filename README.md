# Animagus, Concertina and HCTR2: benchmark on one platform

Benchmark harness and report comparing the wide-block modes Animagus, Concertina and HCTR2 on one
platform: e, d and h, a latency model checked against measurement, single-record latency in both
directions, throughput, the effect of the keyed-hash cost, and an HCTR2 baseline, with every shared
component taken from one piece of code.

The report is in [REPORT.md](REPORT.md). The data behind it are in `results/reference-run/`.

Results for an Intel Core i7-10750H laptop are in [reports/i7-10750h.md](reports/i7-10750h.md), with the data in `results/i7-10750h/`.
Results for an Apple M5 Max, with and without SHA-3 instructions, are in [reports/apple-m5-max.md](reports/apple-m5-max.md), with the data in `results/apple-m5-max/`.
Results for an Apple M5 Max, with and without SHA-3 instructions, are in [reports/apple-m5-max.md](reports/apple-m5-max.md), with the data in `results/apple-m5-max/`.

## Requirements

- Linux x86-64 with AES-NI and PCLMULQDQ, gcc, make, git, python3, or
- macOS on Apple silicon with the Xcode command line tools, which include all of these.

Nothing else; no network access is needed after `make deps`. The processor is detected, so the commands below are the same on both.
AArch64 Linux also builds and passes the self-tests, in emulation only. On Windows use WSL2.

## Run

    make deps      # clones animagus, concertina and google/hctr2 at the commits pinned in deps.lock
    make           # builds build/wbbench
    make check     # self-tests: 11655 checks, must print SELFTEST PASSED, and round-count validation
    make sanitize  # AddressSanitizer + UndefinedBehaviorSanitizer build, self-tests, 100-round micro, setup and 48-byte record runs
    make bench     # 5 x AES-256 and 3 x AES-128 independent processes, 100 rounds each, about 10 minutes, writes results/local/
    make report    # summarises results/local into report_aes256.md and report_aes128.md
    make check-report   # recomputes the tables of REPORT.md from results/reference-run and compares them with the text

Use an otherwise idle machine. The program pins itself to one vCPU and `make bench` refuses to run if it cannot (`PIN= make bench` allows unpinned runs). Results on a shared host depend on the host's state; read REPORT.md, section Limits. To try newer upstream code, for example
`ANIMAGUS_REF=main make deps`, then `make clean && make check`.

## Differences on Apple silicon

The x86-64 code is untouched: it compiles to the same program as before AArch64 was added. On AArch64:

- AES and POLYVAL use the AES and PMULL instructions. The two head calls are interleaved round by round and CTR keeps 8 blocks in flight, as on x86-64.
- `make KECCAK=sha3 check`, and the same with `bench`, `report` and `sanitize`, measures with the SHA-3 instructions of the processor; results go to `results/local-sha3/`. Without it Keccak is the same scalar C code as on x86-64. In both cases Animagus and Concertina share one Keccak-f[1600], and both kinds come from the same generated file.
- macOS gives programs no cycle counter, so times come from the system counter and are converted to core cycles. The core clock is measured at the start of each process and checked at the end. Cycles on x86-64 are TSC cycles, so cycle counts of the two machines are not in the same unit.
- The system counter can be as coarse as 42 ns. Each timing therefore covers four times as much work, and a process runs 50 rounds instead of 100. `make bench` takes about 20 minutes.
- macOS cannot pin a program to a CPU. The program asks for the highest scheduling class instead, and the output records that it was not pinned.
- `make deps` takes a later commit of Animagus, which builds on macOS. The assembly of the HCTR2 reference is called through `src/hctr2_ref_arm64.c`, because it changes registers that belong to the caller.

## Layout

    src/wbbench.c           harness: Animagus and Concertina cores, shared Keccak/HMAC, HCTR2 own versions, self-tests, timing
    src/prims.h             the one AES-NI / CTR implementation used by every mode
    src/prims_arm64.h       the same for AArch64
    src/keccak_arm64.h      Keccak with the SHA-3 instructions of AArch64
    src/platform_arm64.h    clock and CPU name for AArch64
    src/hctr2_ref_arm64.c   saves the registers that the HCTR2 reference assembly changes on AArch64
    src/hctr2_ref_shared.c  google/hctr2 reference with its block-cipher calls routed to prims.h
    src/hctr2_ref_asis.c    the same reference exactly as published (its own AES-NI and XCTR assembly)
    src/ref_wrap.inc        entry points around the reference
    src/ref_support.c       two symbols the reference expects from its benchmark driver
    scripts/                fetch_deps.sh, prepare_ref.sh, run_all.sh, analyze.py, report_tables.py
    deps.lock               pinned upstream commits
    results/reference-run/  raw JSONL of every process (including the 48-byte repetitions), environment.txt and the generated tables used in REPORT.md
    results/earlier-run/    micro files and environment of a series made shortly before the reference run (see Limits in REPORT.md)
    reports/i7-10750h.md    report for an Intel Core i7-10750H
    results/i7-10750h/      raw data and generated tables behind that report
    reports/apple-m5-max.md report for an Apple M5 Max
    results/apple-m5-max/   raw data and generated tables behind that report, sha3/ with and software/ without SHA-3 instructions
    reports/apple-m5-max.md report for an Apple M5 Max
    results/apple-m5-max/   raw data and generated tables behind that report, sha3/ with and software/ without SHA-3 instructions

No third-party source is copied into this repository. `scripts/prepare_ref.sh` derives the HCTR2 reference inputs
into `build/ref` from the pinned clone: it deletes only the unit-test and benchmark-template tails of
`hctr2.c`, `polyval.c` and `xctr.c`, and changes one relative include in `gf128.h`. It stops if anything else
differs, or if `aes_linux.h` is not the same file in the Animagus and HCTR2 trees (the shared AES key
schedule depends on that).

## Modes in the output

    anim_lib          Animagus library public API as shipped
    anim_repo         Animagus in the repository's code order
    anim_sched        Animagus with the final head calls issued before CTR and the output HMAC
    conc              Concertina (x86-64 port of src/scheme.c)
    hctr2_ref         HCTR2 reference, shared AES, CLMUL POLYVAL
    hctr2_ref_gen     HCTR2 reference, shared AES, reference generic POLYVAL
    hctr2_ref_asis    HCTR2 reference as published
    hctr2_tuned       HCTR2, own CLMUL POLYVAL
    hctr2_tuned_ct    HCTR2, constant-time 64-bit-multiplication POLYVAL (from the Concertina repository)

`--only=selftest|micro|rec|setup|all`, `--key=16|24|32`, `--rounds=N`, `--len=BYTES`, `--seed=N`, `--require-pin`, `--out=FILE` are accepted by `build/wbbench`.
The `hash_probe` entries in the data are timing probes with one or zero Keccak-f per hash; their outputs are not conformant.

## Licence

The code in this repository is available under the MIT licence, see [LICENSE](LICENSE). The upstream repositories keep their own licences and are not redistributed here.
