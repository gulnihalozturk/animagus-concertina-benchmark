## AES-256

Machine: Apple M5 Max, kernel 27.0.0, hypervisor flag not set, 18 CPUs online, compiler Apple LLVM 21.0.0 (clang-2100.4.1.1). Core clock 4.61 GHz (1 cycle = 0.217 ns). Keccak with the SHA-3 instructions. CPU pinning: NOT verified in every process; CPU -1.

5 processes x 50 rounds. In every round each configuration is timed 60 times; per round we keep the minimum (fastest) and the median (typical) of the repetitions. Variants of one group are timed back to back on identical start inputs, buffer address and chain length, in a rotating and reversing order. Tables show the median over processes and, in brackets, the [min, max] over processes.

Completeness check: all expected processes, sections, configurations and samples are present.

### 1. e, d and h

| quantity | typical | typical [min, max] over processes | best observed | best [min, max] over processes | per-round fastest |
|---|---:|---:|---:|---:|---:|
| e: AES forward, one block | 32.2 | [32.2, 32.3] | 31.8 | [31.8, 31.9] | 32.0 |
| d: AES inverse, one block | 34.0 | [34.0, 34.0] | 33.6 | [33.5, 33.7] | 33.8 |
| two independent forward blocks under two keys | 40.0 | [40.0, 40.1] | 38.8 | [38.8, 38.8] | 39.0 |
| two independent inverse blocks under two keys | 35.0 | [35.0, 35.1] | 33.1 | [32.9, 33.3] | 33.7 |
| Keccak-f[1600] | 519.5 | [519.0, 603.7] | 510.0 | [509.8, 510.9] | 513.8 |
| h: HMAC-SHA3-256, Animagus frame, empty tail | 1054.1 | [1053.7, 1240.6] | 1036.5 | [1034.3, 1038.3] | 1044.7 |
| h: HMAC-SHA3-256, Animagus frame, 16-byte tail | 1054.4 | [1053.8, 1240.6] | 1036.4 | [1036.1, 1038.3] | 1044.7 |
| h: HMAC-SHA3-256, Animagus frame, 64-byte tail | 1052.6 | [1052.0, 1148.5] | 1036.1 | [1034.1, 1036.7] | 1042.1 |
| h: HMAC-SHA3-256, Animagus frame, 1024-byte tail | 4738.8 | [4736.4, 4744.8] | 4673.8 | [4658.0, 4678.6] | 4691.2 |
| h: HMAC-SHA3-256, Concertina frame, empty tail | 1052.5 | [1050.8, 1052.6] | 1034.4 | [1034.1, 1036.7] | 1040.6 |
| h: HMAC-SHA3-256, Concertina frame, 16-byte tail | 1049.5 | [1048.5, 1050.1] | 1034.1 | [1030.3, 1034.4] | 1039.5 |
| h: HMAC-SHA3-256, Concertina frame, 64-byte tail | 1048.5 | [1048.1, 1048.7] | 1032.5 | [1030.3, 1034.1] | 1038.2 |
| h: HMAC-SHA3-256, Concertina frame, 1024-byte tail | 4739.0 | [4736.5, 4739.8] | 4663.2 | [4648.4, 4665.8] | 4696.4 |
| h: Animagus repository's own hmac_sha3_256_core_v2, empty tail | 2489.6 | [2488.6, 2565.8] | 2421.4 | [2417.9, 2422.7] | 2465.5 |
| h: Animagus repository's own hmac_sha3_256_core_v2, 16-byte tail | 2613.4 | [2576.0, 2623.9] | 2503.9 | [2490.0, 2531.8] | 2585.5 |
| h: Animagus repository's own hmac_sha3_256_core_v2, 1024-byte tail | 13247.3 | [13228.5, 13263.2] | 13132.0 | [13087.2, 13143.2] | 13191.6 |

best-observed values: d/e = 1.056 [1.054, 1.058]; h(16-byte tail)/e = 33 [32, 33]; 2e/(2h+5e) = 2.85 %.

Per-round spread of the micro measurements inside one process (typical value of the fastest 10 percent, the median and the slowest 10 percent of the rounds, median over processes):

| quantity | fastest decile of rounds | median round | slowest decile of rounds |
|---|---:|---:|---:|
| Keccak-f[1600] | 518.7 | 519.5 | 528.3 |
| h: HMAC-SHA3-256, Animagus frame, empty tail | 1052.5 | 1054.3 | 1056.7 |
| h: HMAC-SHA3-256, Animagus frame, 16-byte tail | 1052.5 | 1054.5 | 1056.7 |
| h: HMAC-SHA3-256, Concertina frame, 16-byte tail | 1048.5 | 1049.5 | 1052.6 |

### 2. Latency model against measurement (typical; h, e, d and the record latency with the same statistic)

Each process is compared with its own micro measurements (h, e, d from the same run number). Model terms: two complete HMACs in sequence, AES layers on the critical path, independent AES calls in one layer overlap, no overlap between AES and Keccak work. Layers on the critical path: Concertina 4 (32 bytes) and 5 (48 bytes, the CTR layer follows the four Feistel layers); Animagus scheduled 3 at both lengths (at 48 bytes the final head pair and the CTR layer are independent and issued together); Animagus in the repository order 3 at 32 bytes and 4 at 48 bytes (the final head pair follows the output hash, so the model leaves it exposed).

| bytes | design | direction | model | predicted | measured | measured - predicted | error |
|---:|---|---|---|---:|---:|---:|---:|
| 32 | Concertina | enc | 2h + 4e | 2234 | 2173 | -61 [-61, -58] | -2.7 % [-2.7, -2.6] |
| 32 | Concertina | dec | 2h + 4e | 2234 | 2173 | -60 [-61, -58] | -2.7 % [-2.7, -2.6] |
| 32 | Animagus | enc | 2h + 3e | 2205 | 2150 | -55 [-427, -53] | -2.5 % [-16.6, -2.4] |
| 32 | Animagus | dec | 2h + 2d + e | 2208 | 2151 | -58 [-431, -57] | -2.6 % [-16.7, -2.6] |
| 32 | Animagus, repository order | enc | 2h + 3e | 2205 | 2129 | -76 [-448, -75] | -3.4 % [-17.4, -3.4] |
| 32 | Animagus, repository order | dec | 2h + 2d + e | 2208 | 2131 | -78 [-450, -77] | -3.5 % [-17.4, -3.5] |
| 48 | Concertina | enc | 2h + 5e | 2260 | 2310 | 51 [49, 51] | +2.2 % [+2.2, +2.3] |
| 48 | Concertina | dec | 2h + 5e | 2260 | 2310 | 49 [48, 51] | +2.2 % [+2.1, +2.3] |
| 48 | Animagus | enc | 2h + 3e | 2206 | 2242 | 37 [-336, 37] | +1.7 % [-13.0, +1.7] |
| 48 | Animagus | dec | 2h + d + 2e | 2207 | 2241 | 34 [-338, 35] | +1.5 % [-13.1, +1.6] |
| 48 | Animagus, repository order | enc | 2h + 4e | 2238 | 2250 | 13 [-359, 14] | +0.6 % [-13.8, +0.6] |
| 48 | Animagus, repository order | dec | 2h + 2d + 2e | 2241 | 2253 | 12 [-360, 12] | +0.5 % [-13.8, +0.5] |

### 2b. Latency model against measurement (best observed; h, e, d and the record latency with the same statistic)

Each process is compared with its own micro measurements (h, e, d from the same run number). Model terms: two complete HMACs in sequence, AES layers on the critical path, independent AES calls in one layer overlap, no overlap between AES and Keccak work. Layers on the critical path: Concertina 4 (32 bytes) and 5 (48 bytes, the CTR layer follows the four Feistel layers); Animagus scheduled 3 at both lengths (at 48 bytes the final head pair and the CTR layer are independent and issued together); Animagus in the repository order 3 at 32 bytes and 4 at 48 bytes (the final head pair follows the output hash, so the model leaves it exposed).

| bytes | design | direction | model | predicted | measured | measured - predicted | error |
|---:|---|---|---|---:|---:|---:|---:|
| 32 | Concertina | enc | 2h + 4e | 2196 | 2145 | -52 [-55, -49] | -2.4 % [-2.5, -2.2] |
| 32 | Concertina | dec | 2h + 4e | 2196 | 2145 | -53 [-54, -46] | -2.4 % [-2.5, -2.1] |
| 32 | Animagus | enc | 2h + 3e | 2168 | 2121 | -47 [-51, -39] | -2.2 % [-2.4, -1.8] |
| 32 | Animagus | dec | 2h + 2d + e | 2172 | 2124 | -50 [-55, -43] | -2.3 % [-2.5, -2.0] |
| 32 | Animagus, repository order | enc | 2h + 3e | 2168 | 2102 | -66 [-72, -63] | -3.1 % [-3.3, -2.9] |
| 32 | Animagus, repository order | dec | 2h + 2d + e | 2172 | 2103 | -69 [-81, -62] | -3.2 % [-3.7, -2.9] |
| 48 | Concertina | enc | 2h + 5e | 2227 | 2282 | 56 [54, 61] | +2.5 % [+2.4, +2.8] |
| 48 | Concertina | dec | 2h + 5e | 2227 | 2281 | 57 [50, 61] | +2.6 % [+2.2, +2.8] |
| 48 | Animagus | enc | 2h + 3e | 2168 | 2214 | 45 [43, 49] | +2.1 % [+2.0, +2.2] |
| 48 | Animagus | dec | 2h + d + 2e | 2170 | 2213 | 42 [39, 46] | +2.0 % [+1.8, +2.1] |
| 48 | Animagus, repository order | enc | 2h + 4e | 2200 | 2222 | 22 [20, 23] | +1.0 % [+0.9, +1.0] |
| 48 | Animagus, repository order | dec | 2h + 2d + 2e | 2204 | 2224 | 20 [18, 20] | +0.9 % [+0.8, +0.9] |

### 2c. Predicted and measured differences

Predicted from the best-observed micro values with the layer counts of table 2. conc - anim_sched: 2e (encryption) and 3e - d (decryption) at 48 bytes, e and 3e - 2d at 32 bytes. anim_repo - anim_sched: the model gives e (encryption) and d (decryption) at 48 bytes, where the scheduled order hides the final head pair behind the CTR layer, and 0 at 32 bytes, where there is no CTR layer. A measured value below the prediction means that the hardware hides part of the exposed layer without the reordering.

| bytes | op | difference | predicted | measured, typical | measured, fastest |
|---:|---|---|---:|---:|---:|
| 32 | enc | anim_repo - anim_sched | 0 | -21 [-22, -20] | -21 [-22, -20] |
| 32 | enc | conc - anim_sched | 32 | 23 [22, 23] | 23 [22, 23] |
| 32 | dec | anim_repo - anim_sched | 0 | -20 [-21, -19] | -20 [-21, -19] |
| 32 | dec | conc - anim_sched | 28 | 22 [22, 23] | 23 [22, 25] |
| 48 | enc | anim_repo - anim_sched | 32 | 9 [9, 9] | 9 [8, 10] |
| 48 | enc | conc - anim_sched | 64 | 68 [68, 69] | 68 [67, 68] |
| 48 | dec | anim_repo - anim_sched | 34 | 12 [11, 12] | 12 [11, 12] |
| 48 | dec | conc - anim_sched | 62 | 68 [68, 68] | 69 [69, 70] |

### 3. Single-record latency (record i+1 takes record i's output as input and as tweak), typical cycles

Encryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2173 | 2129 | 2150 | 241 | 752 | 8536 |
| 48 | 2310 | 2250 | 2242 | 242 | 1162 | 8723 |
| 64 | 2313 | 2253 | 2247 | 243 | 1578 | 8972 |
| 128 | 2322 | 2262 | 2258 | 268 | 3214 | 10005 |
| 256 | 3373 | 3310 | 3353 | 367 | 6493 | 13000 |
| 512 | 5623 | 5554 | 5604 | 620 | 13146 | 19131 |
| 1024 | 10027 | 9961 | 9984 | 1031 | 26347 | 31423 |
| 4096 | 35350 | 35280 | 35312 | 3406 | 105486 | 104156 |
| 16384 | 134501 | 134437 | 134500 | 12854 | 421948 | 392910 |

Decryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2173 | 2131 | 2151 | 236 | 755 | 8543 |
| 48 | 2310 | 2253 | 2241 | 241 | 1162 | 8734 |
| 64 | 2312 | 2252 | 2246 | 246 | 1578 | 8970 |
| 128 | 2322 | 2263 | 2259 | 269 | 3210 | 10012 |
| 256 | 3373 | 3309 | 3357 | 369 | 6491 | 12978 |
| 512 | 5621 | 5552 | 5611 | 620 | 13146 | 19221 |
| 1024 | 10027 | 9959 | 9992 | 1029 | 26345 | 31484 |
| 4096 | 35354 | 35283 | 35318 | 3406 | 105486 | 104180 |
| 16384 | 134501 | 134436 | 134466 | 12855 | 421946 | 392908 |

Best-observed latency (minimum over all rounds of the per-round fastest timing, cycles), same layout:

Encryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2145 | 2102 | 2121 | 231 | 743 | 8090 |
| 48 | 2282 | 2222 | 2214 | 233 | 1150 | 8370 |
| 64 | 2283 | 2223 | 2219 | 237 | 1559 | 8632 |
| 128 | 2294 | 2233 | 2231 | 261 | 3198 | 9681 |
| 256 | 3332 | 3267 | 3306 | 356 | 6473 | 12708 |
| 512 | 5556 | 5485 | 5514 | 604 | 13119 | 18860 |
| 1024 | 9937 | 9867 | 9869 | 1017 | 26280 | 31134 |
| 4096 | 35022 | 34950 | 34970 | 3390 | 105294 | 103583 |
| 16384 | 133154 | 133157 | 133196 | 12822 | 421364 | 390932 |

Decryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2145 | 2103 | 2124 | 228 | 744 | 8101 |
| 48 | 2281 | 2224 | 2213 | 232 | 1152 | 8372 |
| 64 | 2285 | 2224 | 2220 | 236 | 1560 | 8612 |
| 128 | 2294 | 2234 | 2232 | 260 | 3198 | 9651 |
| 256 | 3334 | 3266 | 3302 | 356 | 6470 | 12708 |
| 512 | 5559 | 5481 | 5519 | 609 | 13119 | 18864 |
| 1024 | 9930 | 9865 | 9881 | 1016 | 26302 | 31127 |
| 4096 | 35035 | 34955 | 34949 | 3390 | 105295 | 103594 |
| 16384 | 133348 | 133207 | 133131 | 12822 | 421364 | 391204 |

### 3a. Gains (positive = anim_sched faster), paired inside each round

conc - anim_sched is the end-to-end difference; anim_repo - anim_sched is the effect of issuing the last two head AES calls before CTR and the output hash. Percentages are relative to the first variant in the same round. Cycles and percent: median over processes [min, max over processes].

| op | bytes | conc - anim_sched | % of conc | anim_repo - anim_sched | % of anim_repo | conc - anim_repo | % of conc |
|---|---:|---:|---:|---:|---:|---:|---:|
| enc | 32 | 23 [22, 23] | 1.05 [1.01, 1.08] | -21 [-22, -20] | -0.98 [-1.05, -0.94] | 43 [43, 44] | 2.00 [2.00, 2.02] |
| enc | 48 | 68 [68, 69] | 2.96 [2.93, 2.97] | 9 [9, 9] | 0.40 [0.38, 0.41] | 59 [59, 60] | 2.57 [2.54, 2.60] |
| enc | 64 | 66 [66, 66] | 2.85 [2.84, 2.86] | 6 [6, 6] | 0.26 [0.25, 0.28] | 60 [60, 60] | 2.58 [2.58, 2.62] |
| enc | 128 | 64 [64, 65] | 2.76 [2.74, 2.79] | 4 [4, 4] | 0.17 [0.16, 0.18] | 60 [60, 61] | 2.59 [2.58, 2.62] |
| enc | 256 | 20 [18, 21] | 0.59 [0.54, 0.62] | -45 [-46, -43] | -1.35 [-1.39, -1.29] | 64 [63, 64] | 1.88 [1.88, 1.90] |
| enc | 512 | 20 [16, 23] | 0.36 [0.28, 0.40] | -49 [-54, -47] | -0.89 [-0.97, -0.84] | 69 [69, 71] | 1.23 [1.22, 1.26] |
| enc | 1024 | 45 [42, 47] | 0.45 [0.42, 0.46] | -22 [-26, -20] | -0.23 [-0.26, -0.20] | 67 [66, 68] | 0.67 [0.66, 0.68] |
| enc | 4096 | 43 [36, 46] | 0.12 [0.10, 0.13] | -30 [-34, -29] | -0.08 [-0.10, -0.08] | 74 [69, 76] | 0.20 [0.19, 0.21] |
| enc | 16384 | 42 [8, 60] | 0.03 [0.01, 0.04] | -41 [-63, -31] | -0.03 [-0.05, -0.02] | 64 [56, 109] | 0.05 [0.04, 0.08] |
| dec | 32 | 22 [22, 23] | 1.03 [1.01, 1.05] | -20 [-21, -19] | -0.94 [-0.99, -0.91] | 43 [43, 43] | 1.96 [1.96, 1.99] |
| dec | 48 | 68 [68, 68] | 2.94 [2.93, 2.95] | 12 [11, 12] | 0.52 [0.48, 0.53] | 56 [56, 57] | 2.43 [2.43, 2.46] |
| dec | 64 | 66 [66, 67] | 2.86 [2.84, 2.88] | 6 [5, 6] | 0.27 [0.24, 0.28] | 60 [59, 60] | 2.59 [2.57, 2.62] |
| dec | 128 | 63 [62, 63] | 2.69 [2.68, 2.69] | 4 [4, 4] | 0.18 [0.17, 0.20] | 58 [58, 59] | 2.51 [2.50, 2.52] |
| dec | 256 | 16 [15, 16] | 0.48 [0.46, 0.48] | -47 [-48, -47] | -1.43 [-1.44, -1.41] | 64 [63, 64] | 1.89 [1.88, 1.91] |
| dec | 512 | 13 [9, 13] | 0.23 [0.16, 0.24] | -58 [-60, -55] | -1.04 [-1.07, -0.99] | 70 [68, 70] | 1.24 [1.22, 1.25] |
| dec | 1024 | 36 [35, 39] | 0.36 [0.35, 0.39] | -32 [-34, -28] | -0.32 [-0.34, -0.28] | 68 [67, 70] | 0.68 [0.67, 0.69] |
| dec | 4096 | 33 [24, 38] | 0.09 [0.07, 0.11] | -38 [-42, -33] | -0.11 [-0.12, -0.09] | 70 [65, 72] | 0.20 [0.18, 0.20] |
| dec | 16384 | 41 [32, 56] | 0.03 [0.02, 0.04] | -33 [-56, -19] | -0.02 [-0.04, -0.01] | 76 [65, 96] | 0.06 [0.05, 0.07] |

### 3b. Typical against fastest trials

Same paired differences with the per-round minimum instead of the per-round median. The last column says whether the sign (which variant is ahead) is the same for both statistics in every process.

| op | bytes | difference | typical | fastest | same ordering |
|---|---:|---|---:|---:|---|
| enc | 32 | conc - anim_sched | 23 [22, 23] | 23 [22, 23] | yes |
| enc | 32 | anim_repo - anim_sched | -21 [-22, -20] | -21 [-22, -20] | yes |
| enc | 48 | conc - anim_sched | 68 [68, 69] | 68 [67, 68] | yes |
| enc | 48 | anim_repo - anim_sched | 9 [9, 9] | 9 [8, 10] | yes |
| enc | 64 | conc - anim_sched | 66 [66, 66] | 65 [64, 65] | yes |
| enc | 64 | anim_repo - anim_sched | 6 [6, 6] | 5 [5, 7] | yes |
| enc | 128 | conc - anim_sched | 64 [64, 65] | 64 [64, 65] | yes |
| enc | 128 | anim_repo - anim_sched | 4 [4, 4] | 4 [4, 5] | yes |
| enc | 256 | conc - anim_sched | 20 [18, 21] | 25 [25, 30] | yes |
| enc | 256 | anim_repo - anim_sched | -45 [-46, -43] | -38 [-40, -34] | yes |
| enc | 512 | conc - anim_sched | 20 [16, 23] | 34 [24, 37] | yes |
| enc | 512 | anim_repo - anim_sched | -49 [-54, -47] | -36 [-41, -33] | yes |
| enc | 1024 | conc - anim_sched | 45 [42, 47] | 52 [46, 56] | yes |
| enc | 1024 | anim_repo - anim_sched | -22 [-26, -20] | -14 [-18, -11] | yes |
| enc | 4096 | conc - anim_sched | 43 [36, 46] | 44 [29, 65] | yes |
| enc | 4096 | anim_repo - anim_sched | -30 [-34, -29] | -26 [-33, -15] | yes |
| enc | 16384 | conc - anim_sched | 42 [8, 60] | 48 [0, 67] | NO |
| enc | 16384 | anim_repo - anim_sched | -41 [-63, -31] | -12 [-64, 44] | NO |
| dec | 32 | conc - anim_sched | 22 [22, 23] | 23 [22, 25] | yes |
| dec | 32 | anim_repo - anim_sched | -20 [-21, -19] | -20 [-21, -19] | yes |
| dec | 48 | conc - anim_sched | 68 [68, 68] | 69 [69, 70] | yes |
| dec | 48 | anim_repo - anim_sched | 12 [11, 12] | 12 [11, 12] | yes |
| dec | 64 | conc - anim_sched | 66 [66, 67] | 66 [64, 66] | yes |
| dec | 64 | anim_repo - anim_sched | 6 [5, 6] | 6 [6, 6] | yes |
| dec | 128 | conc - anim_sched | 63 [62, 63] | 63 [62, 63] | yes |
| dec | 128 | anim_repo - anim_sched | 4 [4, 4] | 4 [3, 4] | yes |
| dec | 256 | conc - anim_sched | 16 [15, 16] | 20 [19, 21] | yes |
| dec | 256 | anim_repo - anim_sched | -47 [-48, -47] | -45 [-47, -43] | yes |
| dec | 512 | conc - anim_sched | 13 [9, 13] | 17 [15, 18] | yes |
| dec | 512 | anim_repo - anim_sched | -58 [-60, -55] | -56 [-58, -51] | yes |
| dec | 1024 | conc - anim_sched | 36 [35, 39] | 41 [38, 56] | yes |
| dec | 1024 | anim_repo - anim_sched | -32 [-34, -28] | -28 [-30, -19] | yes |
| dec | 4096 | conc - anim_sched | 33 [24, 38] | 44 [33, 44] | yes |
| dec | 4096 | anim_repo - anim_sched | -38 [-42, -33] | -24 [-44, -12] | yes |
| dec | 16384 | conc - anim_sched | 41 [32, 56] | 45 [-1, 65] | NO |
| dec | 16384 | anim_repo - anim_sched | -33 [-56, -19] | -64 [-128, -1] | yes |

### 3c. Is the HCTR2 comparison fair to HCTR2? (reference over shared AES against the reference as published)

Difference = shared minus published, paired inside each round (cycles, median over processes [min, max]).

| op | bytes | ref, shared AES | ref, as published | difference | % of shared | HCTR2 tuned (own POLYVAL) |
|---|---:|---:|---:|---:|---:|---:|
| enc | 32 | 241 | 281 | -40 [-42, -37] | -16.7 [-17.8, -15.0] | 178 |
| enc | 48 | 242 | 294 | -52 [-58, -49] | -21.3 [-24.3, -19.7] | 222 |
| enc | 64 | 243 | 297 | -54 [-55, -48] | -22.4 [-22.6, -19.3] | 263 |
| enc | 128 | 268 | 315 | -46 [-51, -43] | -16.9 [-19.3, -15.7] | 439 |
| enc | 256 | 367 | 407 | -40 [-45, -38] | -11.0 [-12.4, -10.4] | 533 |
| enc | 512 | 620 | 598 | 23 [18, 25] | 3.8 [3.0, 4.0] | 810 |
| enc | 1024 | 1031 | 1001 | 32 [28, 32] | 3.1 [2.8, 3.1] | 1290 |
| enc | 4096 | 3406 | 3360 | 45 [43, 47] | 1.3 [1.3, 1.4] | 3987 |
| enc | 16384 | 12854 | 12837 | 17 [16, 20] | 0.1 [0.1, 0.2] | 14717 |
| dec | 32 | 236 | 280 | -44 [-44, -39] | -18.7 [-18.7, -16.3] | 176 |
| dec | 48 | 241 | 293 | -52 [-56, -48] | -21.1 [-23.7, -19.5] | 222 |
| dec | 64 | 246 | 297 | -52 [-55, -50] | -20.9 [-22.6, -20.0] | 257 |
| dec | 128 | 269 | 316 | -44 [-52, -43] | -16.2 [-19.5, -15.9] | 441 |
| dec | 256 | 369 | 407 | -37 [-40, -37] | -10.1 [-10.8, -9.9] | 532 |
| dec | 512 | 620 | 597 | 23 [20, 24] | 3.7 [3.2, 3.9] | 813 |
| dec | 1024 | 1029 | 1001 | 29 [24, 31] | 2.8 [2.3, 3.0] | 1291 |
| dec | 4096 | 3406 | 3360 | 46 [46, 47] | 1.4 [1.3, 1.4] | 3987 |
| dec | 16384 | 12855 | 12840 | 16 [14, 18] | 0.1 [0.1, 0.1] | 14717 |

### 3d. How often is the paired difference positive?

Per round the difference of the per-round medians of two variants; all rounds of all processes pooled. share > 0 is the fraction of rounds in which the first variant is slower; p25 and p75 are the quartiles of the pooled differences. A difference is called resolved in the text when it has the same sign in at least 80 percent of the rounds (share > 0 of at least 0.80, or at most 0.20).

| op | bytes | conc - anim_sched: median | p25 | p75 | share > 0 | anim_repo - anim_sched: median | p25 | p75 | share > 0 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| enc | 32 | 23 | 21 | 24 | 1.00 | -21 | -23 | -20 | 0.00 |
| enc | 48 | 68 | 67 | 69 | 1.00 | 9 | 8 | 10 | 1.00 |
| enc | 64 | 66 | 65 | 67 | 1.00 | 6 | 5 | 7 | 0.99 |
| enc | 128 | 64 | 63 | 65 | 1.00 | 4 | 3 | 5 | 0.99 |
| enc | 256 | 20 | 16 | 26 | 1.00 | -45 | -48 | -38 | 0.00 |
| enc | 512 | 18 | 12 | 28 | 1.00 | -50 | -57 | -42 | 0.00 |
| enc | 1024 | 45 | 35 | 52 | 1.00 | -23 | -32 | -14 | 0.02 |
| enc | 4096 | 43 | 25 | 59 | 0.95 | -30 | -50 | -15 | 0.10 |
| enc | 16384 | 32 | -34 | 79 | 0.62 | -46 | -97 | 14 | 0.32 |
| dec | 32 | 22 | 21 | 24 | 1.00 | -20 | -21 | -19 | 0.00 |
| dec | 48 | 68 | 67 | 69 | 1.00 | 12 | 10 | 13 | 0.99 |
| dec | 64 | 66 | 65 | 67 | 1.00 | 6 | 5 | 7 | 1.00 |
| dec | 128 | 62 | 61 | 64 | 1.00 | 4 | 3 | 5 | 0.98 |
| dec | 256 | 16 | 14 | 19 | 1.00 | -47 | -50 | -44 | 0.00 |
| dec | 512 | 12 | 8 | 17 | 0.98 | -58 | -61 | -52 | 0.00 |
| dec | 1024 | 36 | 30 | 45 | 1.00 | -32 | -38 | -24 | 0.01 |
| dec | 4096 | 32 | 15 | 48 | 0.89 | -37 | -54 | -22 | 0.05 |
| dec | 16384 | 46 | -18 | 97 | 0.66 | -32 | -97 | 19 | 0.33 |

### 4. Hash-cost probes (modified code paths, not conformant)

These are timing probes on modified code, not HMAC-SHA3-256 and not KMAC256. Probe 1 drops the outer permutation of the HMAC and keeps the inner one (one Keccak-f for tails up to 118 bytes, that is records up to 150 bytes, and two at 256 bytes); probe 2 drops every permutation but keeps the framing, the absorption and all other code, so the AES work and the remaining overhead are what is left. Gains are conc - anim_sched, paired inside each round.

| op | bytes | Keccak-f per hash | Concertina | Animagus scheduled | conc - anim_sched | % of conc | anim_repo - anim_sched |
|---|---:|---|---:|---:|---:|---:|---:|
| enc | 32 | 2 (HMAC, as specified) | 2173 | 2150 | 23 [22, 23] | 1.0 [1.0, 1.1] | -21 [-22, -20] |
| enc | 32 | 1 (probe 1) | 1132 | 1109 | 23 [22, 24] | 2.0 [2.0, 2.1] | -21 [-22, -20] |
| enc | 32 | 0 (probe 2) | 207 | 185 | 22 [22, 23] | 10.8 [10.6, 11.1] | -7 [-8, -5] |
| enc | 48 | 2 (HMAC, as specified) | 2310 | 2242 | 68 [68, 69] | 3.0 [2.9, 3.0] | 9 [9, 9] |
| enc | 48 | 1 (probe 1) | 1270 | 1200 | 70 [69, 70] | 5.5 [5.4, 5.5] | 10 [9, 10] |
| enc | 48 | 0 (probe 2) | 246 | 179 | 66 [66, 67] | 27.0 [27.0, 27.2] | 15 [14, 16] |
| enc | 64 | 2 (HMAC, as specified) | 2313 | 2247 | 66 [66, 66] | 2.9 [2.8, 2.9] | 6 [6, 6] |
| enc | 64 | 1 (probe 1) | 1271 | 1204 | 66 [66, 67] | 5.2 [5.2, 5.3] | 6 [6, 7] |
| enc | 64 | 0 (probe 2) | 244 | 185 | 60 [59, 60] | 24.4 [24.2, 24.5] | -3 [-3, -3] |
| enc | 256 | 3 (HMAC, as specified) | 3373 | 3353 | 20 [18, 21] | 0.6 [0.5, 0.6] | -45 [-46, -43] |
| enc | 256 | 2 (probe 1) | 2328 | 2306 | 22 [20, 22] | 0.9 [0.9, 1.0] | -43 [-46, -43] |
| enc | 256 | 0 (probe 2) | 347 | 315 | 31 [31, 33] | 9.0 [8.9, 9.5] | 1 [-2, 1] |
| dec | 32 | 2 (HMAC, as specified) | 2173 | 2151 | 22 [22, 23] | 1.0 [1.0, 1.1] | -20 [-21, -19] |
| dec | 32 | 1 (probe 1) | 1131 | 1109 | 22 [21, 23] | 1.9 [1.9, 2.0] | -21 [-21, -20] |
| dec | 32 | 0 (probe 2) | 210 | 184 | 26 [24, 26] | 12.2 [11.4, 12.3] | -6 [-8, -6] |
| dec | 48 | 2 (HMAC, as specified) | 2310 | 2241 | 68 [68, 68] | 2.9 [2.9, 2.9] | 12 [11, 12] |
| dec | 48 | 1 (probe 1) | 1269 | 1198 | 70 [70, 71] | 5.6 [5.5, 5.6] | 10 [10, 10] |
| dec | 48 | 0 (probe 2) | 263 | 180 | 83 [83, 83] | 31.6 [31.6, 31.7] | 12 [11, 13] |
| dec | 64 | 2 (HMAC, as specified) | 2312 | 2246 | 66 [66, 67] | 2.9 [2.8, 2.9] | 6 [5, 6] |
| dec | 64 | 1 (probe 1) | 1269 | 1204 | 66 [66, 66] | 5.2 [5.2, 5.2] | 6 [6, 7] |
| dec | 64 | 0 (probe 2) | 249 | 187 | 62 [61, 63] | 24.7 [24.5, 25.3] | 1 [1, 3] |
| dec | 256 | 3 (HMAC, as specified) | 3373 | 3357 | 16 [15, 16] | 0.5 [0.5, 0.5] | -47 [-48, -47] |
| dec | 256 | 2 (probe 1) | 2329 | 2312 | 16 [16, 17] | 0.7 [0.7, 0.7] | -46 [-47, -45] |
| dec | 256 | 0 (probe 2) | 349 | 319 | 31 [30, 31] | 8.8 [8.5, 9.0] | -2 [-4, -1] |

### 5. Ratio of Animagus (scheduled) to HCTR2 variants, latency, typical, ratio of the per-process values

| op | bytes | anim_sched / HCTR2 ref (CLMUL) | anim_sched / HCTR2 ref (generic POLYVAL) | anim_sched / HCTR2 tuned (64-bit multiplication POLYVAL) | conc / HCTR2 ref (CLMUL) |
|---|---:|---:|---:|---:|---:|
| enc | 32 | 8.9 [8.8, 9.0] | 2.86 [2.81, 2.97] | 6.26 [6.25, 6.27] | 9.0 [8.9, 9.1] |
| enc | 48 | 9.3 [9.1, 9.5] | 1.93 [1.90, 2.01] | 4.93 [4.92, 4.93] | 9.5 [9.4, 9.8] |
| enc | 64 | 9.2 [9.0, 9.2] | 1.42 [1.40, 1.48] | 3.95 [3.94, 3.95] | 9.5 [9.3, 9.5] |
| enc | 128 | 8.4 [8.3, 8.5] | 0.70 [0.69, 0.73] | 2.19 [2.19, 2.19] | 8.7 [8.5, 8.8] |
| enc | 256 | 9.1 [9.1, 9.3] | 0.52 [0.51, 0.54] | 1.71 [1.70, 1.71] | 9.2 [9.2, 9.3] |
| enc | 512 | 9.0 [9.0, 9.1] | 0.43 [0.42, 0.45] | 1.45 [1.45, 1.45] | 9.1 [9.0, 9.1] |
| enc | 1024 | 9.7 [9.7, 9.7] | 0.38 [0.37, 0.40] | 1.31 [1.31, 1.31] | 9.7 [9.7, 9.8] |
| enc | 4096 | 10.4 [10.4, 10.4] | 0.33 [0.33, 0.35] | 1.17 [1.17, 1.17] | 10.4 [10.4, 10.4] |
| enc | 16384 | 10.5 [10.5, 10.5] | 0.32 [0.31, 0.33] | 1.12 [1.12, 1.12] | 10.5 [10.5, 10.5] |
| dec | 32 | 9.1 [8.9, 9.1] | 2.85 [2.81, 2.96] | 6.26 [6.26, 6.26] | 9.2 [9.0, 9.2] |
| dec | 48 | 9.3 [9.1, 9.4] | 1.93 [1.89, 2.00] | 4.92 [4.92, 4.92] | 9.6 [9.4, 9.7] |
| dec | 64 | 9.1 [9.0, 9.3] | 1.42 [1.40, 1.48] | 3.94 [3.94, 3.95] | 9.4 [9.3, 9.5] |
| dec | 128 | 8.4 [8.3, 8.5] | 0.70 [0.69, 0.73] | 2.19 [2.19, 2.19] | 8.6 [8.5, 8.8] |
| dec | 256 | 9.1 [9.1, 9.1] | 0.52 [0.51, 0.54] | 1.71 [1.71, 1.71] | 9.1 [9.1, 9.2] |
| dec | 512 | 9.1 [9.0, 9.1] | 0.43 [0.42, 0.45] | 1.46 [1.46, 1.46] | 9.1 [9.0, 9.1] |
| dec | 1024 | 9.7 [9.7, 9.7] | 0.38 [0.37, 0.40] | 1.31 [1.31, 1.31] | 9.7 [9.7, 9.8] |
| dec | 4096 | 10.4 [10.4, 10.4] | 0.33 [0.33, 0.35] | 1.17 [1.17, 1.17] | 10.4 [10.4, 10.4] |
| dec | 16384 | 10.5 [10.5, 10.5] | 0.32 [0.31, 0.33] | 1.12 [1.12, 1.12] | 10.5 [10.5, 10.5] |

Latency at 16 KiB, typical cycles, per process (to see whether the order of the modes is stable):

| op | process | anim_sched | conc | HCTR2 ref generic | HCTR2 tuned 64-bit mult. | HCTR2 ref CLMUL |
|---|---:|---:|---:|---:|---:|---:|
| enc | 1 | 134426 | 134483 | 419401 | 120218 | 12852 |
| enc | 2 | 134527 | 134540 | 431439 | 120198 | 12854 |
| enc | 3 | 134500 | 134501 | 421948 | 120266 | 12858 |
| enc | 4 | 134400 | 134458 | 402298 | 120174 | 12848 |
| enc | 5 | 134500 | 134557 | 430784 | 120252 | 12858 |
| dec | 1 | 134466 | 134490 | 419401 | 120216 | 12853 |
| dec | 2 | 134540 | 134590 | 431364 | 120260 | 12855 |
| dec | 3 | 134438 | 134501 | 421946 | 120238 | 12859 |
| dec | 4 | 134402 | 134463 | 402269 | 120149 | 12848 |
| dec | 5 | 134501 | 134551 | 430784 | 120242 | 12858 |

### 6. Throughput, independent records (typical cycles per byte)

Encryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | HCTR2 64-bit mult. POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 32 | 66.47 | 64.97 | 65.59 | 3.38 | 21.33 | 9.68 | 267.09 |
| 48 | 47.22 | 45.86 | 45.65 | 2.48 | 22.66 | 8.80 | 181.94 |
| 64 | 35.57 | 34.44 | 34.37 | 2.08 | 23.56 | 8.38 | 140.30 |
| 128 | 18.01 | 17.43 | 17.36 | 1.62 | 24.59 | 7.83 | 77.69 |
| 256 | 13.16 | 12.92 | 13.08 | 1.18 | 25.11 | 7.56 | 50.88 |
| 512 | 10.97 | 10.84 | 10.94 | 1.03 | 25.55 | 7.48 | 37.55 |
| 1024 | 9.79 | 9.73 | 9.75 | 0.89 | 25.67 | 7.43 | 30.77 |
| 4096 | 8.63 | 8.61 | 8.62 | 0.80 | 25.74 | 7.37 | 25.44 |
| 16384 | 8.21 | 8.21 | 8.21 | 0.78 | 25.76 | 7.34 | 23.99 |

Decryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | HCTR2 64-bit mult. POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 32 | 66.48 | 65.00 | 65.58 | 3.44 | 21.30 | 9.67 | 267.14 |
| 48 | 47.23 | 45.95 | 45.64 | 2.47 | 22.70 | 8.81 | 181.95 |
| 64 | 35.56 | 34.44 | 34.35 | 2.09 | 23.53 | 8.39 | 140.29 |
| 128 | 18.00 | 17.43 | 17.37 | 1.61 | 24.55 | 7.83 | 78.30 |
| 256 | 13.16 | 12.92 | 13.10 | 1.19 | 25.11 | 7.56 | 50.65 |
| 512 | 10.97 | 10.84 | 10.95 | 1.03 | 25.55 | 7.48 | 37.52 |
| 1024 | 9.79 | 9.72 | 9.75 | 0.89 | 25.67 | 7.43 | 30.76 |
| 4096 | 8.63 | 8.61 | 8.62 | 0.80 | 25.74 | 7.37 | 25.44 |
| 16384 | 8.21 | 8.21 | 8.21 | 0.78 | 25.75 | 7.34 | 23.99 |

Paired throughput difference conc - anim_sched, cycles per byte and percent of conc (median over processes [min, max]):

| op | bytes | conc - anim_sched | % of conc | anim_repo - anim_sched | % of anim_repo |
|---|---:|---:|---:|---:|---:|
| enc | 32 | 0.900 [0.885, 0.910] | 1.36 [1.31, 1.37] | -0.625 [-0.630, -0.620] | -0.96 [-0.97, -0.95] |
| enc | 48 | 1.580 [1.560, 1.590] | 3.35 [3.31, 3.36] | 0.220 [0.210, 0.225] | 0.48 [0.46, 0.49] |
| enc | 64 | 1.190 [1.185, 1.210] | 3.35 [3.33, 3.40] | 0.070 [0.060, 0.080] | 0.20 [0.17, 0.23] |
| enc | 128 | 0.640 [0.630, 0.640] | 3.55 [3.50, 3.56] | 0.060 [0.055, 0.060] | 0.34 [0.32, 0.34] |
| enc | 256 | 0.080 [0.080, 0.090] | 0.61 [0.61, 0.68] | -0.160 [-0.160, -0.150] | -1.24 [-1.24, -1.16] |
| enc | 512 | 0.040 [0.030, 0.040] | 0.36 [0.27, 0.36] | -0.100 [-0.100, -0.090] | -0.92 [-0.92, -0.83] |
| enc | 1024 | 0.040 [0.040, 0.040] | 0.41 [0.41, 0.41] | -0.020 [-0.020, -0.020] | -0.21 [-0.21, -0.21] |
| enc | 4096 | 0.010 [0.010, 0.010] | 0.12 [0.12, 0.12] | -0.010 [-0.010, -0.005] | -0.12 [-0.12, -0.06] |
| enc | 16384 | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] | 0.000 [-0.005, 0.000] | 0.00 [-0.06, 0.00] |
| dec | 32 | 0.900 [0.900, 0.915] | 1.35 [1.35, 1.38] | -0.580 [-0.585, -0.570] | -0.89 [-0.90, -0.88] |
| dec | 48 | 1.580 [1.565, 1.590] | 3.35 [3.31, 3.36] | 0.290 [0.290, 0.305] | 0.63 [0.63, 0.66] |
| dec | 64 | 1.215 [1.195, 1.240] | 3.41 [3.35, 3.48] | 0.090 [0.080, 0.090] | 0.26 [0.23, 0.26] |
| dec | 128 | 0.620 [0.620, 0.630] | 3.45 [3.45, 3.50] | 0.060 [0.050, 0.060] | 0.34 [0.29, 0.34] |
| dec | 256 | 0.060 [0.060, 0.070] | 0.46 [0.46, 0.53] | -0.180 [-0.180, -0.170] | -1.39 [-1.39, -1.32] |
| dec | 512 | 0.020 [0.020, 0.020] | 0.18 [0.18, 0.18] | -0.110 [-0.110, -0.110] | -1.01 [-1.02, -1.01] |
| dec | 1024 | 0.035 [0.030, 0.040] | 0.36 [0.31, 0.41] | -0.030 [-0.030, -0.030] | -0.31 [-0.31, -0.31] |
| dec | 4096 | 0.010 [0.010, 0.010] | 0.12 [0.12, 0.12] | -0.010 [-0.010, -0.010] | -0.12 [-0.12, -0.12] |
| dec | 16384 | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] |

Throughput at 16 KiB per process (typical cycles per byte):

| op | process | anim_sched | conc | HCTR2 ref generic | HCTR2 tuned 64-bit mult. | HCTR2 ref CLMUL |
|---|---:|---:|---:|---:|---:|---:|
| enc | 1 | 8.200 | 8.210 | 25.600 | 7.340 | 0.780 |
| enc | 2 | 8.210 | 8.210 | 26.330 | 7.340 | 0.780 |
| enc | 3 | 8.210 | 8.210 | 25.755 | 7.340 | 0.780 |
| enc | 4 | 8.210 | 8.210 | 24.560 | 7.340 | 0.780 |
| enc | 5 | 8.210 | 8.210 | 26.290 | 7.340 | 0.780 |
| dec | 1 | 8.210 | 8.210 | 25.600 | 7.340 | 0.780 |
| dec | 2 | 8.210 | 8.210 | 26.330 | 7.340 | 0.780 |
| dec | 3 | 8.210 | 8.210 | 25.750 | 7.340 | 0.780 |
| dec | 4 | 8.210 | 8.210 | 24.560 | 7.340 | 0.780 |
| dec | 5 | 8.210 | 8.210 | 26.290 | 7.340 | 0.780 |

### 7. Key setup

| design | cycles | microseconds |
|---|---:|---:|
| Animagus (harness, repository KDF) | 33151 [31946, 33490] | 7.2 |
| Concertina (x86 port) | 38857 [37596, 39607] | 8.4 |
| HCTR2 tuned (AES-NI key schedule) | 3772 [3460, 3900] | 0.8 |
| HCTR2 reference over shared AES (its own key setup) | 508 [507, 509] | 0.1 |
| HCTR2 reference as published | 504 [503, 505] | 0.1 |
| Animagus library animagus_init | 43341 [41987, 43920] | 9.4 |

### 8. 48-byte experiment, raw repetitions (real HMAC, ready key, direct 16-byte tweak)

All 6000 timings per variant and process are kept in repetition order. Repetition b of one round was timed for the three variants one after the other (rotating and reversing order), on the same start inputs and buffer address, so the timings with the same b and round form a triple measured within about 100 microseconds.

Pooled timings of all rounds and processes (cycles per record):

| op | variant | repetitions | median | p10 | p90 | minimum |
|---|---|---:|---:|---:|---:|---:|
| enc | anim_repo | 15000 | 2251 | 2240 | 2270 | 2220 |
| enc | anim_sched | 15000 | 2242 | 2231 | 2261 | 2212 |
| enc | conc | 15000 | 2310 | 2299 | 2329 | 2281 |
| dec | anim_repo | 15000 | 2253 | 2242 | 2270 | 2222 |
| dec | anim_sched | 15000 | 2242 | 2231 | 2258 | 2209 |
| dec | conc | 15000 | 2309 | 2299 | 2325 | 2277 |

Differences within a triple (first minus second variant, positive = second variant faster), pooled over all triples: median, 25th and 75th percentile, share of triples with a positive difference; and the median of each process's triples, median [min, max] over processes.

| op | difference | triples | median | p25 | p75 | positive share | per-process median [min, max] |
|---|---|---:|---:|---:|---:|---:|---:|
| enc | conc - anim_sched | 15000 | 68 | 65 | 72 | 97 % | 68 [68, 69] |
| enc | anim_repo - anim_sched | 15000 | 9 | 5 | 12 | 91 % | 9 [8, 9] |
| enc | conc - anim_repo | 15000 | 59 | 56 | 63 | 97 % | 59 [59, 60] |
| dec | conc - anim_sched | 15000 | 68 | 65 | 71 | 98 % | 68 [68, 68] |
| dec | anim_repo - anim_sched | 15000 | 11 | 8 | 15 | 94 % | 11 [11, 12] |
| dec | conc - anim_repo | 15000 | 57 | 53 | 60 | 97 % | 57 [56, 57] |

