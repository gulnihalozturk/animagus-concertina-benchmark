# Animagus, Concertina and HCTR2: Apple M5 Max

Date: 2026-12-20. The dependencies are pinned in `deps.lock` (Animagus `376602d`,
Concertina `696b9f7`, google/hctr2 `0b0b537`).

This report measures Animagus with its two head branches computed in parallel
and compares it with Concertina and HCTR2 on an Apple M5 Max. AES uses the AES
instructions of the CPU in every mode. The hash of Animagus and Concertina was
measured twice, once with the SHA-3 instructions of the CPU and once in portable
C.

With AES-256 and the SHA-3 instructions, Animagus takes 22 to 23 cycles less per
record than Concertina at 32 bytes and 63 to 68 less at 48 to 128 bytes, which is
1.0 and 2.7 to 3.0 percent. At 256 bytes to 1 KiB the gap is 13 to 45 cycles or 0.2
to 0.6 percent, and at 4 KiB 0.1 percent. With the hash in portable C the gap is 38
to 66 cycles at 32 to 128 bytes, or 1.3 to 2.2 percent. Two HMAC computations take
94 to 95 percent of a 48-byte record, so a shorter AES chain can change little.

HCTR2 with PMULL is 8 to 11 times faster than Animagus with the SHA-3 instructions.
When HCTR2 computes POLYVAL with constant-time 64-bit multiplications, it is still
faster at every length, by 12 percent at 16 KiB. Against the generic POLYVAL of the
HCTR2 reference, Animagus is faster from 128 bytes.

## Test machine

| Item | Value |
|---|---|
| CPU | Apple M5 Max, 18 cores: 6 "Super" and 12 "Performance" |
| Model | Mac Studio (Mac17,14), 64 GB memory |
| System | macOS 27.0.1 (26A434) |
| Compiler | Apple clang 21.0.0 (clang-2100.4.1.1), `-O3 -march=armv8-a+crypto` |
| Power | Mains power, low power mode off |

All cycles are core cycles at 4.61 GHz, 0.217 ns each. macOS gives programs no
cycle counter, so times come from the system counter and are converted with the
core clock measured at the start of each process. The report for the Intel Core
i7-10750H uses TSC cycles. Cycle counts of the two reports cannot be compared
directly, but percentages and ratios can.

## Validation

| Check | SHA-3 instructions | Portable C |
|---|---|---|
| `make check` | 11655 checks, 0 failures | 11655 checks, 0 failures |
| `make sanitize` (AddressSanitizer and UndefinedBehaviorSanitizer) | Passed, no reports | Passed, no reports |
| Core clock at the end of a process against the start | within 0.1 percent in all 24 processes | within 0.1 percent in all 24 processes |
| CPU pinning | Not possible on macOS | Not possible on macOS |

The checks compare both Animagus code orders with the Animagus library, the
Concertina port with 45 known-answer vectors, and every HCTR2 build with the
official vectors.

## What was measured

| Name | Meaning |
|---|---|
| Animagus, scheduled (`anim_sched`) | Parallel heads, the final head pair is issued before CTR and the second hash |
| Animagus, repository order (`anim_repo`) | Parallel heads, the final head pair is issued after the second hash |
| Concertina (`conc`) | Port, four Feistel rounds in sequence, one AES call each |
| HCTR2 CLMUL (`hctr2_ref`) | google/hctr2 reference, POLYVAL with PMULL, the carry-less multiplication of this CPU |
| HCTR2 generic (`hctr2_ref_gen`) | The same with the reference's portable POLYVAL |
| HCTR2 64-bit mult. (`hctr2_tuned_ct`) | POLYVAL with constant-time 64-bit multiplications |

In the tables "Animagus" means the scheduled order. All modes share one AES and
CTR implementation. Animagus and Concertina also share one Keccak-f and one HMAC
routine, with the SHA-3 instructions as well as in portable C. The hash setting
does not affect HCTR2. Its latencies in the two series differ by 0.03 percent in
the median.

Each series is `make bench`: five processes with AES-256 and three with AES-128,
50 rounds each. In the latency runs each record takes the output of the one
before as its input and tweak. Typical values are medians over rounds, then over
processes. Gains are formed inside each round between variants that were timed
back to back, and the brackets give the minimum and maximum over processes.

The series in portable C was measured twice. In one process of the first series
the core clock rose by 7.6 percent, and the script did not repeat that process
because it misread decimal numbers in a locale with a decimal comma. The script
was corrected and the whole series measured again. This report uses the second
series. Without the affected process, the AES-256 latencies of the two differ by
0.03 percent in the median.

## AES and the hash

With the SHA-3 instructions:

<!-- table:edh@sha3 -->
| quantity | AES-256, cycles | AES-128, cycles |
|---|---:|---:|
| e, one AES block forward | 31.8 | 22.8 |
| d, one AES block inverse | 33.6 | 22.2 |
| two independent blocks under two keys | 38.8 | 24.9 |
| Keccak-f[1600] | 510.0 | 511.0 |
| h, HMAC-SHA3-256, 16-byte tail | 1036.4 | 1036.7 |
| h, 1024-byte tail | 4673.8 | 4665.8 |
<!-- /table -->

In portable C:

<!-- table:edh@software -->
| quantity | AES-256, cycles | AES-128, cycles |
|---|---:|---:|
| e, one AES block forward | 31.9 | 22.8 |
| d, one AES block inverse | 33.6 | 22.3 |
| two independent blocks under two keys | 38.9 | 26.3 |
| Keccak-f[1600] | 652.0 | 651.3 |
| h, HMAC-SHA3-256, 16-byte tail | 1332.8 | 1330.7 |
| h, 1024-byte tail | 6042.2 | 6035.7 |
<!-- /table -->

These are the best observed values. Here e and d are one AES call in the forward
and inverse direction, and h is one HMAC. Two AES calls under two keys take 39
cycles where one takes 32, so the second head branch costs 7 cycles more. One HMAC
of a short input costs as much as 33 AES-256 calls with the SHA-3 instructions and
42 in portable C. The instructions make Keccak-f 1.28 times faster.

## Latency of one record

AES-256, cycles per record. A positive gain means that Animagus is faster.

Encryption, SHA-3 instructions:

<!-- table:lat_enc@sha3 -->
| bytes | Concertina | Animagus | gain | gain % | HCTR2 CLMUL | HCTR2 generic |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2173 | 2150 | 23 [22, 23] | 1.05 [1.01, 1.08] | 241 | 752 |
| 48 | 2310 | 2242 | 68 [68, 69] | 2.96 [2.93, 2.97] | 242 | 1162 |
| 64 | 2313 | 2247 | 66 [66, 66] | 2.85 [2.84, 2.86] | 243 | 1578 |
| 128 | 2322 | 2258 | 64 [64, 65] | 2.76 [2.74, 2.79] | 268 | 3214 |
| 256 | 3373 | 3353 | 20 [18, 21] | 0.59 [0.54, 0.62] | 367 | 6493 |
| 512 | 5623 | 5604 | 20 [16, 23] | 0.36 [0.28, 0.40] | 620 | 13146 |
| 1024 | 10027 | 9984 | 45 [42, 47] | 0.45 [0.42, 0.46] | 1031 | 26347 |
| 4096 | 35350 | 35312 | 43 [36, 46] | 0.12 [0.10, 0.13] | 3406 | 105486 |
| 16384 | 134501 | 134500 | 42 [8, 60] | 0.03 [0.01, 0.04] | 12854 | 421948 |
<!-- /table -->

Decryption, SHA-3 instructions:

<!-- table:lat_dec@sha3 -->
| bytes | Concertina | Animagus | gain | gain % | HCTR2 CLMUL | HCTR2 generic |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2173 | 2151 | 22 [22, 23] | 1.03 [1.01, 1.05] | 236 | 755 |
| 48 | 2310 | 2241 | 68 [68, 68] | 2.94 [2.93, 2.95] | 241 | 1162 |
| 64 | 2312 | 2246 | 66 [66, 67] | 2.86 [2.84, 2.88] | 246 | 1578 |
| 128 | 2322 | 2259 | 63 [62, 63] | 2.69 [2.68, 2.69] | 269 | 3210 |
| 256 | 3373 | 3357 | 16 [15, 16] | 0.48 [0.46, 0.48] | 369 | 6491 |
| 512 | 5621 | 5611 | 13 [9, 13] | 0.23 [0.16, 0.24] | 620 | 13146 |
| 1024 | 10027 | 9992 | 36 [35, 39] | 0.36 [0.35, 0.39] | 1029 | 26345 |
| 4096 | 35354 | 35318 | 33 [24, 38] | 0.09 [0.07, 0.11] | 3406 | 105486 |
| 16384 | 134501 | 134466 | 41 [32, 56] | 0.03 [0.02, 0.04] | 12855 | 421946 |
<!-- /table -->

Encryption, portable C:

<!-- table:lat_enc@software -->
| bytes | Concertina | Animagus | gain | gain % | HCTR2 CLMUL | HCTR2 generic |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2896 | 2858 | 38 [37, 39] | 1.30 [1.26, 1.36] | 239 | 753 |
| 48 | 2931 | 2881 | 50 [50, 51] | 1.71 [1.69, 1.73] | 241 | 1160 |
| 64 | 2943 | 2890 | 53 [53, 54] | 1.81 [1.80, 1.82] | 244 | 1578 |
| 128 | 2963 | 2909 | 54 [54, 55] | 1.83 [1.81, 1.85] | 264 | 3213 |
| 256 | 4341 | 4321 | 21 [19, 22] | 0.48 [0.43, 0.50] | 366 | 6493 |
| 512 | 7188 | 7169 | 18 [16, 22] | 0.25 [0.23, 0.31] | 621 | 13149 |
| 1024 | 12844 | 12791 | 54 [51, 60] | 0.42 [0.40, 0.47] | 1031 | 26344 |
| 4096 | 45065 | 45010 | 43 [39, 58] | 0.10 [0.09, 0.13] | 3407 | 105468 |
| 16384 | 171229 | 171141 | 57 [35, 64] | 0.03 [0.02, 0.04] | 12855 | 421898 |
<!-- /table -->

Decryption, portable C:

<!-- table:lat_dec@software -->
| bytes | Concertina | Animagus | gain | gain % | HCTR2 CLMUL | HCTR2 generic |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2907 | 2859 | 49 [48, 50] | 1.68 [1.67, 1.70] | 240 | 753 |
| 48 | 2943 | 2878 | 66 [65, 66] | 2.24 [2.22, 2.26] | 240 | 1161 |
| 64 | 2956 | 2892 | 63 [63, 64] | 2.15 [2.14, 2.17] | 242 | 1576 |
| 128 | 2974 | 2910 | 64 [63, 64] | 2.14 [2.11, 2.15] | 265 | 3210 |
| 256 | 4350 | 4324 | 27 [25, 29] | 0.61 [0.57, 0.66] | 369 | 6490 |
| 512 | 7198 | 7176 | 20 [19, 22] | 0.28 [0.27, 0.30] | 623 | 13145 |
| 1024 | 12852 | 12799 | 54 [53, 57] | 0.42 [0.41, 0.44] | 1031 | 26342 |
| 4096 | 45068 | 45020 | 52 [43, 58] | 0.12 [0.10, 0.13] | 3408 | 105468 |
| 16384 | 171269 | 171186 | 62 [48, 121] | 0.04 [0.03, 0.07] | 12858 | 421872 |
<!-- /table -->

Up to 1 KiB, Animagus is faster than Concertina in at least 98 percent of all
rounds with the SHA-3 instructions and in at least 94 percent in portable C. At
4 KiB it is faster in 87 to 95 percent of the rounds. At 16 KiB the gain is at most
0.04 percent and shows in only 62 to 66 percent of the rounds.

The SHA-3 instructions shorten an Animagus record by 21 to 25 percent.

With AES-128 the gain at 48 to 256 bytes is 43 to 47 cycles with the SHA-3
instructions and 28 to 49 in portable C. At 512 bytes there is no difference.

Encryption, AES-128, SHA-3 instructions:

<!-- table:lat128_enc@sha3 -->
| bytes | Concertina | Animagus | gain | gain % |
|---:|---:|---:|---:|---:|
| 32 | 2133 | 2120 | 14 [13, 16] | 0.64 [0.63, 0.76] |
| 48 | 2258 | 2211 | 47 [46, 50] | 2.08 [2.05, 2.22] |
| 64 | 2259 | 2215 | 45 [45, 47] | 1.99 [1.98, 2.08] |
| 128 | 2271 | 2225 | 45 [44, 48] | 1.97 [1.96, 2.10] |
| 256 | 3317 | 3271 | 46 [45, 46] | 1.39 [1.36, 1.40] |
| 512 | 5520 | 5523 | -3 [-3, -2] | -0.05 [-0.05, -0.04] |
| 1024 | 9912 | 9887 | 23 [22, 26] | 0.23 [0.22, 0.26] |
| 4096 | 35022 | 35004 | 21 [19, 26] | 0.06 [0.06, 0.08] |
| 16384 | 133368 | 133368 | 14 [0, 46] | 0.01 [0.00, 0.03] |
<!-- /table -->

Decryption, AES-128, SHA-3 instructions:

<!-- table:lat128_dec@sha3 -->
| bytes | Concertina | Animagus | gain | gain % |
|---:|---:|---:|---:|---:|
| 32 | 2135 | 2120 | 15 [15, 15] | 0.71 [0.71, 0.72] |
| 48 | 2257 | 2211 | 47 [46, 47] | 2.08 [2.06, 2.08] |
| 64 | 2259 | 2213 | 45 [45, 45] | 1.99 [1.98, 2.00] |
| 128 | 2270 | 2226 | 43 [43, 44] | 1.91 [1.91, 1.93] |
| 256 | 3315 | 3272 | 43 [43, 44] | 1.31 [1.30, 1.32] |
| 512 | 5519 | 5520 | 0 [-1, 2] | 0.00 [-0.02, 0.03] |
| 1024 | 9912 | 9884 | 28 [26, 28] | 0.28 [0.26, 0.28] |
| 4096 | 35029 | 35007 | 22 [15, 22] | 0.06 [0.04, 0.06] |
| 16384 | 133358 | 133323 | -0 [-0, 50] | -0.00 [-0.00, 0.04] |
<!-- /table -->

Encryption, AES-128, portable C:

<!-- table:lat128_enc@software -->
| bytes | Concertina | Animagus | gain | gain % |
|---:|---:|---:|---:|---:|
| 32 | 2830 | 2820 | 11 [8, 11] | 0.39 [0.29, 0.39] |
| 48 | 2877 | 2840 | 38 [37, 38] | 1.30 [1.27, 1.31] |
| 64 | 2889 | 2852 | 37 [37, 38] | 1.29 [1.27, 1.31] |
| 128 | 2907 | 2870 | 39 [38, 39] | 1.33 [1.32, 1.33] |
| 256 | 4276 | 4248 | 28 [28, 29] | 0.66 [0.65, 0.67] |
| 512 | 7083 | 7083 | -2 [-3, 1] | -0.02 [-0.05, 0.01] |
| 1024 | 12716 | 12683 | 35 [31, 39] | 0.28 [0.25, 0.31] |
| 4096 | 44705 | 44686 | 22 [8, 48] | 0.05 [0.02, 0.11] |
| 16384 | 169989 | 169963 | 24 [-1, 47] | 0.01 [-0.00, 0.03] |
<!-- /table -->

Decryption, AES-128, portable C:

<!-- table:lat128_dec@software -->
| bytes | Concertina | Animagus | gain | gain % |
|---:|---:|---:|---:|---:|
| 32 | 2839 | 2819 | 20 [20, 21] | 0.72 [0.70, 0.73] |
| 48 | 2888 | 2839 | 49 [49, 49] | 1.70 [1.68, 1.70] |
| 64 | 2901 | 2853 | 48 [47, 48] | 1.65 [1.62, 1.66] |
| 128 | 2916 | 2869 | 47 [46, 47] | 1.62 [1.59, 1.62] |
| 256 | 4283 | 4251 | 33 [33, 35] | 0.77 [0.76, 0.81] |
| 512 | 7089 | 7088 | 1 [-1, 3] | 0.02 [-0.02, 0.04] |
| 1024 | 12722 | 12684 | 34 [34, 38] | 0.27 [0.27, 0.30] |
| 4096 | 44715 | 44700 | 29 [27, 39] | 0.06 [0.06, 0.09] |
| 16384 | 170085 | 170020 | 85 [75, 105] | 0.05 [0.04, 0.06] |
<!-- /table -->

## Where the gain over Concertina comes from

At 48 bytes the AES calls that must wait for each other are three in Animagus
(scheduled) and five in Concertina. That predicts a gap of two AES calls.

SHA-3 instructions:

<!-- table:diff@sha3 -->
| bytes | op | difference | predicted | measured, typical | measured, fastest |
|---:|---|---|---:|---:|---:|
| 32 | enc | anim_repo - anim_sched | 0 | -21 [-22, -20] | -21 [-22, -20] |
| 32 | enc | conc - anim_sched | 32 | 23 [22, 23] | 23 [22, 23] |
| 32 | enc | conc - anim_repo | 32 | 43 [43, 44] | 43 [42, 44] |
| 32 | dec | anim_repo - anim_sched | 0 | -20 [-21, -19] | -20 [-21, -19] |
| 32 | dec | conc - anim_sched | 28 | 22 [22, 23] | 23 [22, 25] |
| 32 | dec | conc - anim_repo | 28 | 43 [43, 43] | 44 [42, 45] |
| 48 | enc | anim_repo - anim_sched | 32 | 9 [9, 9] | 9 [8, 10] |
| 48 | enc | conc - anim_sched | 64 | 68 [68, 69] | 68 [67, 68] |
| 48 | enc | conc - anim_repo | 32 | 59 [59, 60] | 58 [57, 60] |
| 48 | dec | anim_repo - anim_sched | 34 | 12 [11, 12] | 12 [11, 12] |
| 48 | dec | conc - anim_sched | 62 | 68 [68, 68] | 69 [69, 70] |
| 48 | dec | conc - anim_repo | 28 | 56 [56, 57] | 57 [57, 57] |
<!-- /table -->

Portable C:

<!-- table:diff@software -->
| bytes | op | difference | predicted | measured, typical | measured, fastest |
|---:|---|---|---:|---:|---:|
| 32 | enc | anim_repo - anim_sched | 0 | -29 [-31, -28] | -29 [-31, -26] |
| 32 | enc | conc - anim_sched | 32 | 38 [37, 39] | 39 [35, 40] |
| 32 | enc | conc - anim_repo | 32 | 67 [65, 68] | 68 [64, 69] |
| 32 | dec | anim_repo - anim_sched | 0 | -31 [-32, -29] | -30 [-32, -27] |
| 32 | dec | conc - anim_sched | 28 | 49 [48, 50] | 47 [47, 49] |
| 32 | dec | conc - anim_repo | 28 | 79 [77, 80] | 78 [76, 78] |
| 48 | enc | anim_repo - anim_sched | 32 | -2 [-4, 0] | -1 [-2, 0] |
| 48 | enc | conc - anim_sched | 64 | 50 [50, 51] | 50 [49, 52] |
| 48 | enc | conc - anim_repo | 32 | 52 [50, 54] | 51 [49, 53] |
| 48 | dec | anim_repo - anim_sched | 34 | 5 [4, 5] | 5 [4, 6] |
| 48 | dec | conc - anim_sched | 62 | 66 [65, 66] | 65 [65, 67] |
| 48 | dec | conc - anim_repo | 28 | 61 [60, 62] | 61 [59, 61] |
<!-- /table -->

With the SHA-3 instructions the measured gap at 48 bytes is 68 cycles in both
directions, and the prediction is 64 and 62. In portable C it is 50 in encryption
and 66 in decryption. The input format of the hash does not explain the gap here.
Measured on its own, the hash of a 16-byte tail takes 1054 cycles with the Animagus
format and 1050 with the Concertina format with the SHA-3 instructions, and 1365
with both in portable C.

On this CPU the scheduled order is not always the better one. At 32 bytes and at
256 bytes to 4 KiB the repository order is faster, by 20 to 58 cycles with the
SHA-3 instructions and 15 to 52 in portable C. At 48 to 128 bytes the two differ by
at most 12 cycles. The gain over Concertina in the latency tables would be larger
with the faster order at each length.

SHA-3 instructions:

<!-- table:share@sha3 -->
| op | bytes | conc - sched median | p25 | p75 | rounds > 0 | repo - sched median | p25 | p75 | rounds > 0 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| enc | 32 | 23 | 21 | 24 | 100 % | -21 | -23 | -20 | 0 % |
| enc | 48 | 68 | 67 | 69 | 100 % | 9 | 8 | 10 | 100 % |
| enc | 64 | 66 | 65 | 67 | 100 % | 6 | 5 | 7 | 99 % |
| enc | 128 | 64 | 63 | 65 | 100 % | 4 | 3 | 5 | 99 % |
| enc | 256 | 20 | 16 | 26 | 100 % | -45 | -48 | -38 | 0 % |
| enc | 512 | 18 | 12 | 28 | 100 % | -50 | -57 | -42 | 0 % |
| enc | 1024 | 45 | 35 | 52 | 100 % | -23 | -32 | -14 | 2 % |
| enc | 4096 | 43 | 25 | 59 | 95 % | -30 | -50 | -15 | 10 % |
| enc | 16384 | 32 | -34 | 79 | 62 % | -46 | -97 | 14 | 32 % |
| dec | 32 | 22 | 21 | 24 | 100 % | -20 | -21 | -19 | 0 % |
| dec | 48 | 68 | 67 | 69 | 100 % | 12 | 10 | 13 | 99 % |
| dec | 64 | 66 | 65 | 67 | 100 % | 6 | 5 | 7 | 100 % |
| dec | 128 | 62 | 61 | 64 | 100 % | 4 | 3 | 5 | 98 % |
| dec | 256 | 16 | 14 | 19 | 100 % | -47 | -50 | -44 | 0 % |
| dec | 512 | 12 | 8 | 17 | 98 % | -58 | -61 | -52 | 0 % |
| dec | 1024 | 36 | 30 | 45 | 100 % | -32 | -38 | -24 | 1 % |
| dec | 4096 | 32 | 15 | 48 | 89 % | -37 | -54 | -22 | 5 % |
| dec | 16384 | 46 | -18 | 97 | 66 % | -32 | -97 | 19 | 33 % |
<!-- /table -->

Portable C:

<!-- table:share@software -->
| op | bytes | conc - sched median | p25 | p75 | rounds > 0 | repo - sched median | p25 | p75 | rounds > 0 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| enc | 32 | 38 | 36 | 40 | 100 % | -29 | -32 | -26 | 0 % |
| enc | 48 | 50 | 48 | 52 | 100 % | -2 | -4 | 0 | 27 % |
| enc | 64 | 53 | 51 | 55 | 100 % | 3 | 1 | 5 | 83 % |
| enc | 128 | 54 | 52 | 56 | 100 % | -5 | -7 | -4 | 5 % |
| enc | 256 | 21 | 16 | 25 | 99 % | -29 | -35 | -22 | 0 % |
| enc | 512 | 20 | 11 | 30 | 94 % | -46 | -54 | -36 | 0 % |
| enc | 1024 | 54 | 43 | 65 | 100 % | -23 | -34 | -12 | 8 % |
| enc | 4096 | 50 | 19 | 86 | 87 % | -15 | -52 | 15 | 37 % |
| enc | 16384 | 48 | -68 | 202 | 63 % | -0 | -142 | 148 | 48 % |
| dec | 32 | 49 | 47 | 51 | 100 % | -30 | -32 | -28 | 0 % |
| dec | 48 | 66 | 64 | 67 | 100 % | 5 | 3 | 6 | 96 % |
| dec | 64 | 64 | 61 | 65 | 100 % | 3 | 1 | 5 | 84 % |
| dec | 128 | 64 | 61 | 65 | 100 % | -7 | -9 | -4 | 2 % |
| dec | 256 | 26 | 22 | 31 | 100 % | -35 | -39 | -28 | 0 % |
| dec | 512 | 20 | 13 | 30 | 98 % | -52 | -59 | -45 | 0 % |
| dec | 1024 | 55 | 47 | 66 | 100 % | -28 | -40 | -19 | 5 % |
| dec | 4096 | 50 | 19 | 77 | 87 % | -34 | -67 | -8 | 19 % |
| dec | 16384 | 94 | -40 | 214 | 66 % | -40 | -123 | 96 | 42 % |
<!-- /table -->

These tables pool the rounds of all AES-256 processes. `sched` and `repo` are the
two Animagus orders.

## Effect of the hash cost

The harness can run both designs with one Keccak permutation per hash, or with
none. These outputs are not Animagus or Concertina ciphertexts. They only show
how the gain changes when the hash gets cheaper.

SHA-3 instructions:

<!-- table:probe@sha3 -->
| bytes | direction | Keccak-f per hash | Concertina | Animagus | gain | gain % |
|---:|---|---:|---:|---:|---:|---:|
| 32 | enc | 2 (HMAC) | 2173 | 2150 | 23 [22, 23] | 1.0 [1.0, 1.1] |
| 32 | enc | 1 (probe 1) | 1132 | 1109 | 23 [22, 24] | 2.0 [2.0, 2.1] |
| 32 | enc | 0 (probe 2) | 207 | 185 | 22 [22, 23] | 10.8 [10.6, 11.1] |
| 32 | dec | 2 (HMAC) | 2173 | 2151 | 22 [22, 23] | 1.0 [1.0, 1.1] |
| 32 | dec | 1 (probe 1) | 1131 | 1109 | 22 [21, 23] | 1.9 [1.9, 2.0] |
| 32 | dec | 0 (probe 2) | 210 | 184 | 26 [24, 26] | 12.2 [11.4, 12.3] |
| 48 | enc | 2 (HMAC) | 2310 | 2242 | 68 [68, 69] | 3.0 [2.9, 3.0] |
| 48 | enc | 1 (probe 1) | 1270 | 1200 | 70 [69, 70] | 5.5 [5.4, 5.5] |
| 48 | enc | 0 (probe 2) | 246 | 179 | 66 [66, 67] | 27.0 [27.0, 27.2] |
| 48 | dec | 2 (HMAC) | 2310 | 2241 | 68 [68, 68] | 2.9 [2.9, 2.9] |
| 48 | dec | 1 (probe 1) | 1269 | 1198 | 70 [70, 71] | 5.6 [5.5, 5.6] |
| 48 | dec | 0 (probe 2) | 263 | 180 | 83 [83, 83] | 31.6 [31.6, 31.7] |
<!-- /table -->

Portable C:

<!-- table:probe@software -->
| bytes | direction | Keccak-f per hash | Concertina | Animagus | gain | gain % |
|---:|---|---:|---:|---:|---:|---:|
| 32 | enc | 2 (HMAC) | 2896 | 2858 | 38 [37, 39] | 1.3 [1.3, 1.4] |
| 32 | enc | 1 (probe 1) | 1541 | 1504 | 38 [35, 38] | 2.4 [2.3, 2.5] |
| 32 | enc | 0 (probe 2) | 207 | 185 | 23 [22, 23] | 11.0 [10.8, 11.1] |
| 32 | dec | 2 (HMAC) | 2907 | 2859 | 49 [48, 50] | 1.7 [1.7, 1.7] |
| 32 | dec | 1 (probe 1) | 1553 | 1505 | 48 [48, 49] | 3.1 [3.1, 3.1] |
| 32 | dec | 0 (probe 2) | 210 | 185 | 25 [24, 25] | 11.8 [11.5, 12.1] |
| 48 | enc | 2 (HMAC) | 2931 | 2881 | 50 [50, 51] | 1.7 [1.7, 1.7] |
| 48 | enc | 1 (probe 1) | 1577 | 1528 | 48 [48, 49] | 3.1 [3.0, 3.1] |
| 48 | enc | 0 (probe 2) | 246 | 179 | 66 [66, 66] | 27.0 [27.0, 27.0] |
| 48 | dec | 2 (HMAC) | 2943 | 2878 | 66 [65, 66] | 2.2 [2.2, 2.3] |
| 48 | dec | 1 (probe 1) | 1588 | 1525 | 64 [64, 65] | 4.0 [4.0, 4.1] |
| 48 | dec | 0 (probe 2) | 263 | 179 | 84 [84, 84] | 31.9 [31.8, 31.9] |
<!-- /table -->

With the SHA-3 instructions the share of the gain rises from 1.0 to 3.0 percent
with the real HMAC to 1.9 to 5.6 percent with one permutation and 11 to 32 percent
with none. Without any permutation the two series give the same gains to within one cycle, as
expected.

## Comparison with HCTR2

Latency of Animagus divided by the latency of HCTR2, AES-256 encryption. Below 1,
Animagus is faster.

SHA-3 instructions:

<!-- table:hctr2@sha3 -->
| bytes | HCTR2 reference, CLMUL | HCTR2 reference, generic POLYVAL | HCTR2, constant-time 64-bit multiplication POLYVAL |
|---:|---:|---:|---:|
| 32 | 8.9 [8.8, 9.0] | 2.86 [2.81, 2.97] | 6.26 [6.25, 6.27] |
| 48 | 9.3 [9.1, 9.5] | 1.93 [1.90, 2.01] | 4.93 [4.92, 4.93] |
| 64 | 9.2 [9.0, 9.2] | 1.42 [1.40, 1.48] | 3.95 [3.94, 3.95] |
| 128 | 8.4 [8.3, 8.5] | 0.70 [0.69, 0.73] | 2.19 [2.19, 2.19] |
| 256 | 9.1 [9.1, 9.3] | 0.52 [0.51, 0.54] | 1.71 [1.70, 1.71] |
| 512 | 9.0 [9.0, 9.1] | 0.43 [0.42, 0.45] | 1.45 [1.45, 1.45] |
| 1024 | 9.7 [9.7, 9.7] | 0.38 [0.37, 0.40] | 1.31 [1.31, 1.31] |
| 4096 | 10.4 [10.4, 10.4] | 0.33 [0.33, 0.35] | 1.17 [1.17, 1.17] |
| 16384 | 10.5 [10.5, 10.5] | 0.32 [0.31, 0.33] | 1.12 [1.12, 1.12] |
<!-- /table -->

Portable C:

<!-- table:hctr2@software -->
| bytes | HCTR2 reference, CLMUL | HCTR2 reference, generic POLYVAL | HCTR2, constant-time 64-bit multiplication POLYVAL |
|---:|---:|---:|---:|
| 32 | 12.0 [11.5, 12.0] | 3.80 [3.74, 3.94] | 8.32 [8.32, 8.33] |
| 48 | 11.9 [11.8, 12.1] | 2.48 [2.44, 2.58] | 6.34 [6.34, 6.34] |
| 64 | 11.9 [11.6, 11.9] | 1.83 [1.80, 1.90] | 5.08 [5.08, 5.08] |
| 128 | 11.0 [11.0, 11.1] | 0.91 [0.89, 0.95] | 2.82 [2.82, 2.82] |
| 256 | 11.8 [11.7, 12.0] | 0.67 [0.65, 0.70] | 2.20 [2.20, 2.20] |
| 512 | 11.5 [11.5, 11.6] | 0.55 [0.53, 0.57] | 1.86 [1.86, 1.86] |
| 1024 | 12.4 [12.4, 12.4] | 0.49 [0.48, 0.51] | 1.68 [1.67, 1.68] |
| 4096 | 13.2 [13.2, 13.2] | 0.43 [0.42, 0.45] | 1.49 [1.49, 1.49] |
| 16384 | 13.3 [13.3, 13.3] | 0.41 [0.40, 0.43] | 1.42 [1.42, 1.42] |
<!-- /table -->

The reference with PMULL uses the shared AES code here. Run exactly as published,
it is 11 to 22 percent slower up to 256 bytes and up to 4 percent faster from 512
bytes, so sharing the AES code does not put HCTR2 at a disadvantage for short
records.

## Throughput

Independent records, AES-256 encryption, core cycles per byte.

SHA-3 instructions:

<!-- table:thr@sha3 -->
| bytes | Concertina | Animagus | HCTR2 CLMUL | HCTR2 generic | HCTR2 64-bit mult. |
|---:|---:|---:|---:|---:|---:|
| 32 | 66.47 | 65.59 | 3.38 | 21.33 | 9.68 |
| 48 | 47.22 | 45.65 | 2.48 | 22.66 | 8.80 |
| 64 | 35.57 | 34.37 | 2.08 | 23.56 | 8.38 |
| 128 | 18.01 | 17.36 | 1.62 | 24.59 | 7.83 |
| 256 | 13.16 | 13.08 | 1.18 | 25.11 | 7.56 |
| 512 | 10.97 | 10.94 | 1.03 | 25.55 | 7.48 |
| 1024 | 9.79 | 9.75 | 0.89 | 25.67 | 7.43 |
| 4096 | 8.63 | 8.62 | 0.80 | 25.74 | 7.37 |
| 16384 | 8.21 | 8.21 | 0.78 | 25.76 | 7.34 |
<!-- /table -->

Portable C:

<!-- table:thr@software -->
| bytes | Concertina | Animagus | HCTR2 CLMUL | HCTR2 generic | HCTR2 64-bit mult. |
|---:|---:|---:|---:|---:|---:|
| 32 | 90.43 | 88.87 | 3.42 | 21.22 | 9.67 |
| 48 | 61.03 | 59.76 | 2.49 | 22.66 | 8.79 |
| 64 | 45.95 | 44.90 | 2.09 | 23.60 | 8.38 |
| 128 | 23.13 | 22.66 | 1.61 | 24.57 | 7.84 |
| 256 | 16.96 | 16.87 | 1.18 | 25.11 | 7.56 |
| 512 | 14.04 | 13.99 | 1.03 | 25.56 | 7.48 |
| 1024 | 12.54 | 12.49 | 0.89 | 25.67 | 7.43 |
| 4096 | 11.00 | 10.99 | 0.80 | 25.75 | 7.37 |
| 16384 | 10.45 | 10.45 | 0.78 | 25.76 | 7.34 |
<!-- /table -->

At 4096 bytes Animagus and Concertina reach about 535 MB/s with the SHA-3
instructions and 419 MB/s in portable C. HCTR2 reaches about 5.8 GB/s with PMULL,
626 MB/s with 64-bit multiplications and 179 MB/s with the generic code.

Key setup, in cycles and microseconds:

| Design | SHA-3 instructions | Portable C |
|---|---:|---:|
| Animagus | 33151 (7.2) | 44461 (9.6) |
| Concertina | 38857 (8.4) | 51787 (11.2) |
| HCTR2 reference | 508 (0.1) | 507 (0.1) |

The pinned Animagus library itself computes the heads with separate calls and
uses its own SHA-3 code. It needs 8536 cycles for a 32-byte record and 25.4 cycles
per byte at 4096 bytes with the SHA-3 instructions, and 11856 and 37.3 in portable
C. Its own HMAC of a 16-byte tail takes 2613 and 4259 cycles where the shared
routine takes 1054 and 1365. This explains about half of the difference at 32 bytes
with the SHA-3 instructions and about two thirds in portable C.

## Limits

- There is no variant with strictly sequential heads, so the series does not give
  the gain from head parallelism alone.
- Only Concertina and HCTR2 are compared. Adiantum, TET and HEH are not included.
- The harness does not clear secret values from memory. It is a measuring tool
  and should not be used as a library.
- macOS cannot pin a program to a core. The program asks for the highest
  scheduling class, and the core clock was the same in every process.
- The system counter of the Mac is coarser than a cycle counter. Each timing
  therefore covers four times as much work as on x86-64.
- In one of the five AES-256 processes with the SHA-3 instructions, the slowest
  tenth of the 48-byte timings was at least 17 percent above the median. In the
  other processes it was 1 to 4 percent. The medians over processes are not
  affected.

## Files and reproduction

The raw data, `environment.txt` and the generated tables are in
[`results/apple-m5-max`](../results/apple-m5-max), with one directory for each hash
setting. More tables are in `report_aes256.md` and `report_aes128.md` there.

    make deps
    make KECCAK=sha3 check && make KECCAK=sha3 sanitize
    make KECCAK=sha3 bench && make KECCAK=sha3 report
    make check && make sanitize
    make bench && make report

This recomputes the tables of this report that stand between table markers and
compares them with the text:

    python3 scripts/report_tables.py results/apple-m5-max --check reports/apple-m5-max.md
