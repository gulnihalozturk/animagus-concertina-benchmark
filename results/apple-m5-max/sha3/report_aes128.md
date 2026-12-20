## AES-128

Machine: Apple M5 Max, kernel 27.0.0, hypervisor flag not set, 18 CPUs online, compiler Apple LLVM 21.0.0 (clang-2100.4.1.1). Core clock 4.61 GHz (1 cycle = 0.217 ns). Keccak with the SHA-3 instructions. CPU pinning: NOT verified in every process; CPU -1.

3 processes x 50 rounds. In every round each configuration is timed 60 times; per round we keep the minimum (fastest) and the median (typical) of the repetitions. Variants of one group are timed back to back on identical start inputs, buffer address and chain length, in a rotating and reversing order. Tables show the median over processes and, in brackets, the [min, max] over processes.

Completeness check: all expected processes, sections, configurations and samples are present.

### 1. e, d and h

| quantity | typical | typical [min, max] over processes | best observed | best [min, max] over processes | per-round fastest |
|---|---:|---:|---:|---:|---:|
| e: AES forward, one block | 23.2 | [23.2, 23.2] | 22.8 | [22.8, 22.9] | 23.0 |
| d: AES inverse, one block | 22.5 | [22.4, 22.6] | 22.2 | [22.2, 22.3] | 22.3 |
| two independent forward blocks under two keys | 28.7 | [28.7, 28.7] | 24.9 | [24.1, 26.3] | 27.2 |
| two independent inverse blocks under two keys | 24.7 | [24.7, 24.7] | 23.7 | [23.6, 23.8] | 24.1 |
| Keccak-f[1600] | 519.5 | [519.3, 519.5] | 511.0 | [511.0, 511.0] | 513.8 |
| h: HMAC-SHA3-256, Animagus frame, empty tail | 1054.3 | [1053.1, 1054.3] | 1036.7 | [1034.3, 1038.3] | 1044.7 |
| h: HMAC-SHA3-256, Animagus frame, 16-byte tail | 1054.4 | [1054.3, 1056.7] | 1036.7 | [1036.6, 1038.2] | 1044.7 |
| h: HMAC-SHA3-256, Animagus frame, 64-byte tail | 1052.6 | [1052.6, 1052.7] | 1036.6 | [1032.7, 1038.3] | 1042.2 |
| h: HMAC-SHA3-256, Animagus frame, 1024-byte tail | 4738.8 | [4738.8, 4739.0] | 4665.8 | [4665.4, 4675.1] | 4691.2 |
| h: HMAC-SHA3-256, Concertina frame, empty tail | 1052.6 | [1050.3, 1052.6] | 1034.4 | [1032.7, 1036.6] | 1040.6 |
| h: HMAC-SHA3-256, Concertina frame, 16-byte tail | 1049.9 | [1048.7, 1049.9] | 1034.3 | [1032.7, 1034.3] | 1040.6 |
| h: HMAC-SHA3-256, Concertina frame, 64-byte tail | 1048.7 | [1048.7, 1048.7] | 1032.7 | [1030.2, 1032.7] | 1038.3 |
| h: HMAC-SHA3-256, Concertina frame, 1024-byte tail | 4739.2 | [4739.0, 4739.2] | 4675.0 | [4665.5, 4675.1] | 4697.3 |
| h: Animagus repository's own hmac_sha3_256_core_v2, empty tail | 2470.7 | [2446.8, 2470.9] | 2417.9 | [2413.1, 2422.7] | 2449.5 |
| h: Animagus repository's own hmac_sha3_256_core_v2, 16-byte tail | 2588.8 | [2563.5, 2594.6] | 2523.6 | [2513.8, 2523.6] | 2570.6 |
| h: Animagus repository's own hmac_sha3_256_core_v2, 1024-byte tail | 13231.3 | [13214.8, 13246.8] | 13118.8 | [13118.8, 13134.8] | 13182.9 |

best-observed values: d/e = 0.974 [0.972, 0.977]; h(16-byte tail)/e = 45 [45, 46]; 2e/(2h+5e) = 2.09 %.

Per-round spread of the micro measurements inside one process (typical value of the fastest 10 percent, the median and the slowest 10 percent of the rounds, median over processes):

| quantity | fastest decile of rounds | median round | slowest decile of rounds |
|---|---:|---:|---:|
| Keccak-f[1600] | 518.7 | 519.5 | 520.7 |
| h: HMAC-SHA3-256, Animagus frame, empty tail | 1052.6 | 1054.3 | 1056.7 |
| h: HMAC-SHA3-256, Animagus frame, 16-byte tail | 1052.7 | 1054.4 | 1056.7 |
| h: HMAC-SHA3-256, Concertina frame, 16-byte tail | 1048.6 | 1050.2 | 1052.6 |

### 2. Latency model against measurement (typical; h, e, d and the record latency with the same statistic)

Each process is compared with its own micro measurements (h, e, d from the same run number). Model terms: two complete HMACs in sequence, AES layers on the critical path, independent AES calls in one layer overlap, no overlap between AES and Keccak work. Layers on the critical path: Concertina 4 (32 bytes) and 5 (48 bytes, the CTR layer follows the four Feistel layers); Animagus scheduled 3 at both lengths (at 48 bytes the final head pair and the CTR layer are independent and issued together); Animagus in the repository order 3 at 32 bytes and 4 at 48 bytes (the final head pair follows the output hash, so the model leaves it exposed).

| bytes | design | direction | model | predicted | measured | measured - predicted | error |
|---:|---|---|---|---:|---:|---:|---:|
| 32 | Concertina | enc | 2h + 4e | 2198 | 2133 | -65 [-65, -59] | -2.9 % [-3.0, -2.7] |
| 32 | Concertina | dec | 2h + 4e | 2198 | 2135 | -63 [-63, -61] | -2.9 % [-2.9, -2.8] |
| 32 | Animagus | enc | 2h + 3e | 2178 | 2120 | -58 [-60, -56] | -2.7 % [-2.7, -2.6] |
| 32 | Animagus | dec | 2h + 2d + e | 2177 | 2120 | -57 [-59, -54] | -2.6 % [-2.7, -2.5] |
| 32 | Animagus, repository order | enc | 2h + 3e | 2178 | 2110 | -68 [-70, -66] | -3.1 % [-3.2, -3.0] |
| 32 | Animagus, repository order | dec | 2h + 2d + e | 2177 | 2110 | -67 [-69, -64] | -3.1 % [-3.2, -3.0] |
| 48 | Concertina | enc | 2h + 5e | 2216 | 2258 | 44 [42, 45] | +2.0 % [+1.9, +2.0] |
| 48 | Concertina | dec | 2h + 5e | 2216 | 2257 | 42 [40, 44] | +1.9 % [+1.8, +2.0] |
| 48 | Animagus | enc | 2h + 3e | 2178 | 2211 | 31 [28, 33] | +1.4 % [+1.3, +1.5] |
| 48 | Animagus | dec | 2h + d + 2e | 2178 | 2211 | 31 [29, 33] | +1.4 % [+1.3, +1.5] |
| 48 | Animagus, repository order | enc | 2h + 4e | 2202 | 2217 | 13 [10, 16] | +0.6 % [+0.5, +0.7] |
| 48 | Animagus, repository order | dec | 2h + 2d + 2e | 2200 | 2214 | 13 [9, 15] | +0.6 % [+0.4, +0.7] |

### 2b. Latency model against measurement (best observed; h, e, d and the record latency with the same statistic)

Each process is compared with its own micro measurements (h, e, d from the same run number). Model terms: two complete HMACs in sequence, AES layers on the critical path, independent AES calls in one layer overlap, no overlap between AES and Keccak work. Layers on the critical path: Concertina 4 (32 bytes) and 5 (48 bytes, the CTR layer follows the four Feistel layers); Animagus scheduled 3 at both lengths (at 48 bytes the final head pair and the CTR layer are independent and issued together); Animagus in the repository order 3 at 32 bytes and 4 at 48 bytes (the final head pair follows the output hash, so the model leaves it exposed).

| bytes | design | direction | model | predicted | measured | measured - predicted | error |
|---:|---|---|---|---:|---:|---:|---:|
| 32 | Concertina | enc | 2h + 4e | 2160 | 2107 | -53 [-55, -49] | -2.5 % [-2.5, -2.3] |
| 32 | Concertina | dec | 2h + 4e | 2160 | 2108 | -52 [-55, -50] | -2.4 % [-2.5, -2.3] |
| 32 | Animagus | enc | 2h + 3e | 2142 | 2093 | -50 [-50, -44] | -2.3 % [-2.3, -2.0] |
| 32 | Animagus | dec | 2h + 2d + e | 2141 | 2092 | -50 [-52, -42] | -2.3 % [-2.4, -2.0] |
| 32 | Animagus, repository order | enc | 2h + 3e | 2142 | 2084 | -60 [-62, -53] | -2.8 % [-2.9, -2.5] |
| 32 | Animagus, repository order | dec | 2h + 2d + e | 2141 | 2083 | -58 [-61, -53] | -2.7 % [-2.9, -2.5] |
| 48 | Concertina | enc | 2h + 5e | 2183 | 2230 | 47 [45, 50] | +2.2 % [+2.0, +2.3] |
| 48 | Concertina | dec | 2h + 5e | 2183 | 2227 | 44 [42, 50] | +2.0 % [+1.9, +2.3] |
| 48 | Animagus | enc | 2h + 3e | 2142 | 2185 | 42 [40, 43] | +2.0 % [+1.9, +2.0] |
| 48 | Animagus | dec | 2h + d + 2e | 2141 | 2182 | 40 [38, 44] | +1.8 % [+1.8, +2.1] |
| 48 | Animagus, repository order | enc | 2h + 4e | 2165 | 2189 | 23 [21, 27] | +1.0 % [+1.0, +1.3] |
| 48 | Animagus, repository order | dec | 2h + 2d + 2e | 2163 | 2187 | 23 [22, 23] | +1.1 % [+1.0, +1.1] |

### 2c. Predicted and measured differences

Predicted from the best-observed micro values with the layer counts of table 2. conc - anim_sched: 2e (encryption) and 3e - d (decryption) at 48 bytes, e and 3e - 2d at 32 bytes. anim_repo - anim_sched: the model gives e (encryption) and d (decryption) at 48 bytes, where the scheduled order hides the final head pair behind the CTR layer, and 0 at 32 bytes, where there is no CTR layer. A measured value below the prediction means that the hardware hides part of the exposed layer without the reordering.

| bytes | op | difference | predicted | measured, typical | measured, fastest |
|---:|---|---|---:|---:|---:|
| 32 | enc | anim_repo - anim_sched | 0 | -10 [-10, -10] | -10 [-11, -10] |
| 32 | enc | conc - anim_sched | 23 | 14 [13, 16] | 13 [13, 14] |
| 32 | dec | anim_repo - anim_sched | 0 | -10 [-10, -9] | -9 [-10, -9] |
| 32 | dec | conc - anim_sched | 24 | 15 [15, 15] | 16 [15, 17] |
| 48 | enc | anim_repo - anim_sched | 23 | 6 [6, 6] | 6 [3, 7] |
| 48 | enc | conc - anim_sched | 46 | 47 [46, 50] | 46 [44, 48] |
| 48 | dec | anim_repo - anim_sched | 22 | 4 [3, 4] | 3 [3, 4] |
| 48 | dec | conc - anim_sched | 46 | 47 [46, 47] | 46 [46, 46] |

### 3. Single-record latency (record i+1 takes record i's output as input and as tweak), typical cycles

Encryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2133 | 2110 | 2120 | 226 | 723 | 8527 |
| 48 | 2258 | 2217 | 2211 | 229 | 1123 | 8698 |
| 64 | 2259 | 2221 | 2215 | 232 | 1532 | 8929 |
| 128 | 2271 | 2230 | 2225 | 248 | 3135 | 9977 |
| 256 | 3317 | 3265 | 3271 | 334 | 6343 | 12955 |
| 512 | 5520 | 5467 | 5523 | 536 | 12811 | 19164 |
| 1024 | 9912 | 9859 | 9887 | 937 | 25757 | 31332 |
| 4096 | 35022 | 34970 | 35004 | 3122 | 103181 | 103944 |
| 16384 | 133368 | 133294 | 133368 | 11800 | 412838 | 392087 |

Decryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2135 | 2110 | 2120 | 224 | 722 | 8531 |
| 48 | 2257 | 2214 | 2211 | 228 | 1122 | 8701 |
| 64 | 2259 | 2219 | 2213 | 230 | 1530 | 8946 |
| 128 | 2270 | 2228 | 2226 | 247 | 3137 | 9980 |
| 256 | 3315 | 3263 | 3272 | 337 | 6341 | 12926 |
| 512 | 5519 | 5466 | 5520 | 535 | 12811 | 19132 |
| 1024 | 9912 | 9859 | 9884 | 938 | 25752 | 31363 |
| 4096 | 35029 | 34977 | 35007 | 3123 | 103182 | 103938 |
| 16384 | 133358 | 133301 | 133323 | 11805 | 412914 | 392087 |

Best-observed latency (minimum over all rounds of the per-round fastest timing, cycles), same layout:

Encryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2107 | 2084 | 2093 | 214 | 711 | 8078 |
| 48 | 2230 | 2189 | 2185 | 216 | 1112 | 8352 |
| 64 | 2229 | 2192 | 2186 | 219 | 1513 | 8599 |
| 128 | 2240 | 2203 | 2196 | 239 | 3119 | 9615 |
| 256 | 3276 | 3226 | 3228 | 326 | 6325 | 12665 |
| 512 | 5458 | 5398 | 5449 | 524 | 12790 | 18843 |
| 1024 | 9817 | 9757 | 9785 | 916 | 25704 | 31070 |
| 4096 | 34704 | 34645 | 34659 | 3103 | 103036 | 103402 |
| 16384 | 132106 | 132072 | 132005 | 11730 | 412144 | 390251 |

Decryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2108 | 2083 | 2092 | 216 | 714 | 8072 |
| 48 | 2227 | 2187 | 2182 | 217 | 1113 | 8357 |
| 64 | 2232 | 2188 | 2186 | 222 | 1515 | 8582 |
| 128 | 2239 | 2196 | 2196 | 239 | 3119 | 9634 |
| 256 | 3274 | 3220 | 3233 | 327 | 6321 | 12672 |
| 512 | 5458 | 5403 | 5454 | 521 | 12790 | 18816 |
| 1024 | 9817 | 9771 | 9791 | 911 | 25715 | 31094 |
| 4096 | 34671 | 34600 | 34689 | 3091 | 103036 | 103372 |
| 16384 | 132072 | 132106 | 132108 | 11708 | 412149 | 389992 |

### 3a. Gains (positive = anim_sched faster), paired inside each round

conc - anim_sched is the end-to-end difference; anim_repo - anim_sched is the effect of issuing the last two head AES calls before CTR and the output hash. Percentages are relative to the first variant in the same round. Cycles and percent: median over processes [min, max over processes].

| op | bytes | conc - anim_sched | % of conc | anim_repo - anim_sched | % of anim_repo | conc - anim_repo | % of conc |
|---|---:|---:|---:|---:|---:|---:|---:|
| enc | 32 | 14 [13, 16] | 0.64 [0.63, 0.76] | -10 [-10, -10] | -0.45 [-0.47, -0.45] | 23 [23, 25] | 1.10 [1.09, 1.18] |
| enc | 48 | 47 [46, 50] | 2.08 [2.05, 2.22] | 6 [6, 6] | 0.27 [0.26, 0.27] | 41 [41, 44] | 1.81 [1.80, 1.96] |
| enc | 64 | 45 [45, 47] | 1.99 [1.98, 2.08] | 6 [6, 7] | 0.29 [0.29, 0.30] | 39 [38, 41] | 1.71 [1.70, 1.80] |
| enc | 128 | 45 [44, 48] | 1.97 [1.96, 2.10] | 4 [4, 4] | 0.20 [0.19, 0.20] | 41 [40, 43] | 1.79 [1.77, 1.91] |
| enc | 256 | 46 [45, 46] | 1.39 [1.36, 1.40] | -6 [-7, -5] | -0.17 [-0.21, -0.16] | 52 [52, 52] | 1.56 [1.55, 1.56] |
| enc | 512 | -3 [-3, -2] | -0.05 [-0.05, -0.04] | -55 [-55, -55] | -1.01 [-1.02, -1.01] | 53 [52, 53] | 0.95 [0.94, 0.97] |
| enc | 1024 | 23 [22, 26] | 0.23 [0.22, 0.26] | -28 [-30, -28] | -0.28 [-0.30, -0.28] | 52 [51, 55] | 0.53 [0.51, 0.55] |
| enc | 4096 | 21 [19, 26] | 0.06 [0.06, 0.08] | -29 [-37, -29] | -0.08 [-0.11, -0.08] | 53 [52, 59] | 0.15 [0.15, 0.17] |
| enc | 16384 | 14 [0, 46] | 0.01 [0.00, 0.03] | -63 [-65, -2] | -0.05 [-0.05, -0.00] | 65 [64, 65] | 0.05 [0.05, 0.05] |
| dec | 32 | 15 [15, 15] | 0.71 [0.71, 0.72] | -10 [-10, -9] | -0.45 [-0.47, -0.43] | 25 [24, 25] | 1.16 [1.13, 1.19] |
| dec | 48 | 47 [46, 47] | 2.08 [2.06, 2.08] | 4 [3, 4] | 0.17 [0.15, 0.17] | 43 [43, 43] | 1.90 [1.90, 1.91] |
| dec | 64 | 45 [45, 45] | 1.99 [1.98, 2.00] | 5 [5, 6] | 0.23 [0.23, 0.25] | 40 [40, 40] | 1.77 [1.75, 1.78] |
| dec | 128 | 43 [43, 44] | 1.91 [1.91, 1.93] | 2 [2, 2] | 0.10 [0.08, 0.11] | 42 [41, 42] | 1.84 [1.81, 1.85] |
| dec | 256 | 43 [43, 44] | 1.31 [1.30, 1.32] | -9 [-9, -8] | -0.26 [-0.27, -0.25] | 52 [52, 52] | 1.57 [1.57, 1.58] |
| dec | 512 | 0 [-1, 2] | 0.00 [-0.02, 0.03] | -54 [-54, -53] | -0.99 [-0.99, -0.96] | 54 [53, 54] | 0.98 [0.96, 0.98] |
| dec | 1024 | 28 [26, 28] | 0.28 [0.26, 0.28] | -26 [-26, -24] | -0.26 [-0.26, -0.24] | 52 [52, 52] | 0.53 [0.52, 0.53] |
| dec | 4096 | 22 [15, 22] | 0.06 [0.04, 0.06] | -30 [-37, -29] | -0.08 [-0.11, -0.08] | 51 [49, 59] | 0.15 [0.14, 0.17] |
| dec | 16384 | -0 [-0, 50] | -0.00 [-0.00, 0.04] | -22 [-40, -18] | -0.02 [-0.03, -0.01] | 63 [18, 64] | 0.05 [0.01, 0.05] |

### 3b. Typical against fastest trials

Same paired differences with the per-round minimum instead of the per-round median. The last column says whether the sign (which variant is ahead) is the same for both statistics in every process.

| op | bytes | difference | typical | fastest | same ordering |
|---|---:|---|---:|---:|---|
| enc | 32 | conc - anim_sched | 14 [13, 16] | 13 [13, 14] | yes |
| enc | 32 | anim_repo - anim_sched | -10 [-10, -10] | -10 [-11, -10] | yes |
| enc | 48 | conc - anim_sched | 47 [46, 50] | 46 [44, 48] | yes |
| enc | 48 | anim_repo - anim_sched | 6 [6, 6] | 6 [3, 7] | yes |
| enc | 64 | conc - anim_sched | 45 [45, 47] | 44 [44, 46] | yes |
| enc | 64 | anim_repo - anim_sched | 6 [6, 7] | 8 [6, 8] | yes |
| enc | 128 | conc - anim_sched | 45 [44, 48] | 44 [43, 47] | yes |
| enc | 128 | anim_repo - anim_sched | 4 [4, 4] | 4 [3, 4] | yes |
| enc | 256 | conc - anim_sched | 46 [45, 46] | 47 [46, 48] | yes |
| enc | 256 | anim_repo - anim_sched | -6 [-7, -5] | -6 [-7, -5] | yes |
| enc | 512 | conc - anim_sched | -3 [-3, -2] | -1 [-2, 0] | NO |
| enc | 512 | anim_repo - anim_sched | -55 [-55, -55] | -55 [-56, -54] | yes |
| enc | 1024 | conc - anim_sched | 23 [22, 26] | 25 [20, 27] | yes |
| enc | 1024 | anim_repo - anim_sched | -28 [-30, -28] | -30 [-32, -28] | yes |
| enc | 4096 | conc - anim_sched | 21 [19, 26] | 12 [12, 29] | yes |
| enc | 4096 | anim_repo - anim_sched | -29 [-37, -29] | -37 [-38, -29] | yes |
| enc | 16384 | conc - anim_sched | 14 [0, 46] | 64 [2, 114] | yes |
| enc | 16384 | anim_repo - anim_sched | -63 [-65, -2] | 0 [-63, 31] | NO |
| dec | 32 | conc - anim_sched | 15 [15, 15] | 16 [15, 17] | yes |
| dec | 32 | anim_repo - anim_sched | -10 [-10, -9] | -9 [-10, -9] | yes |
| dec | 48 | conc - anim_sched | 47 [46, 47] | 46 [46, 46] | yes |
| dec | 48 | anim_repo - anim_sched | 4 [3, 4] | 3 [3, 4] | yes |
| dec | 64 | conc - anim_sched | 45 [45, 45] | 45 [45, 45] | yes |
| dec | 64 | anim_repo - anim_sched | 5 [5, 6] | 5 [4, 5] | yes |
| dec | 128 | conc - anim_sched | 43 [43, 44] | 43 [43, 43] | yes |
| dec | 128 | anim_repo - anim_sched | 2 [2, 2] | 2 [2, 2] | yes |
| dec | 256 | conc - anim_sched | 43 [43, 44] | 45 [44, 46] | yes |
| dec | 256 | anim_repo - anim_sched | -9 [-9, -8] | -9 [-9, -7] | yes |
| dec | 512 | conc - anim_sched | 0 [-1, 2] | 3 [3, 7] | NO |
| dec | 512 | anim_repo - anim_sched | -54 [-54, -53] | -51 [-51, -51] | yes |
| dec | 1024 | conc - anim_sched | 28 [26, 28] | 24 [22, 25] | yes |
| dec | 1024 | anim_repo - anim_sched | -26 [-26, -24] | -26 [-26, -25] | yes |
| dec | 4096 | conc - anim_sched | 22 [15, 22] | 15 [15, 26] | yes |
| dec | 4096 | anim_repo - anim_sched | -30 [-37, -29] | -19 [-27, -11] | yes |
| dec | 16384 | conc - anim_sched | -0 [-0, 50] | 0 [0, 46] | NO |
| dec | 16384 | anim_repo - anim_sched | -22 [-40, -18] | 0 [-50, 66] | NO |

### 3c. Is the HCTR2 comparison fair to HCTR2? (reference over shared AES against the reference as published)

Difference = shared minus published, paired inside each round (cycles, median over processes [min, max]).

| op | bytes | ref, shared AES | ref, as published | difference | % of shared | HCTR2 tuned (own POLYVAL) |
|---|---:|---:|---:|---:|---:|---:|
| enc | 32 | 226 | 263 | -37 [-38, -36] | -16.4 [-16.9, -16.1] | 151 |
| enc | 48 | 229 | 274 | -46 [-48, -44] | -20.0 [-21.0, -19.3] | 208 |
| enc | 64 | 232 | 279 | -47 [-48, -46] | -20.0 [-20.9, -19.9] | 242 |
| enc | 128 | 248 | 292 | -44 [-46, -42] | -17.8 [-18.6, -16.8] | 422 |
| enc | 256 | 334 | 380 | -46 [-47, -41] | -13.8 [-14.0, -12.1] | 503 |
| enc | 512 | 536 | 552 | -16 [-16, -15] | -2.9 [-3.0, -2.8] | 730 |
| enc | 1024 | 937 | 914 | 22 [20, 24] | 2.4 [2.1, 2.6] | 1200 |
| enc | 4096 | 3122 | 3040 | 82 [80, 85] | 2.6 [2.6, 2.7] | 3694 |
| enc | 16384 | 11800 | 11572 | 227 [220, 231] | 1.9 [1.9, 2.0] | 13634 |
| dec | 32 | 224 | 263 | -38 [-40, -36] | -17.1 [-18.2, -15.7] | 161 |
| dec | 48 | 228 | 273 | -46 [-49, -46] | -20.3 [-21.8, -20.2] | 207 |
| dec | 64 | 230 | 278 | -48 [-49, -43] | -20.7 [-21.6, -18.4] | 242 |
| dec | 128 | 247 | 292 | -46 [-46, -42] | -18.4 [-18.9, -17.0] | 423 |
| dec | 256 | 337 | 380 | -42 [-47, -41] | -12.6 [-14.2, -11.9] | 498 |
| dec | 512 | 535 | 551 | -17 [-17, -16] | -3.1 [-3.2, -3.0] | 732 |
| dec | 1024 | 938 | 914 | 22 [19, 24] | 2.4 [2.1, 2.5] | 1201 |
| dec | 4096 | 3123 | 3041 | 79 [78, 81] | 2.5 [2.5, 2.6] | 3693 |
| dec | 16384 | 11805 | 11578 | 226 [220, 234] | 1.9 [1.9, 2.0] | 13634 |

### 3d. How often is the paired difference positive?

Per round the difference of the per-round medians of two variants; all rounds of all processes pooled. share > 0 is the fraction of rounds in which the first variant is slower; p25 and p75 are the quartiles of the pooled differences. A difference is called resolved in the text when it has the same sign in at least 80 percent of the rounds (share > 0 of at least 0.80, or at most 0.20).

| op | bytes | conc - anim_sched: median | p25 | p75 | share > 0 | anim_repo - anim_sched: median | p25 | p75 | share > 0 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| enc | 32 | 14 | 13 | 16 | 1.00 | -10 | -11 | -9 | 0.00 |
| enc | 48 | 48 | 46 | 50 | 1.00 | 6 | 5 | 7 | 1.00 |
| enc | 64 | 45 | 44 | 47 | 1.00 | 6 | 5 | 7 | 1.00 |
| enc | 128 | 45 | 44 | 47 | 1.00 | 4 | 3 | 5 | 1.00 |
| enc | 256 | 46 | 44 | 47 | 1.00 | -6 | -7 | -4 | 0.01 |
| enc | 512 | -3 | -5 | -0 | 0.22 | -55 | -57 | -53 | 0.00 |
| enc | 1024 | 24 | 20 | 29 | 1.00 | -28 | -32 | -24 | 0.00 |
| enc | 4096 | 22 | 10 | 34 | 0.89 | -30 | -44 | -18 | 0.09 |
| enc | 16384 | 20 | -32 | 73 | 0.58 | -46 | -114 | 1 | 0.25 |
| dec | 32 | 15 | 14 | 16 | 1.00 | -10 | -11 | -9 | 0.00 |
| dec | 48 | 47 | 46 | 48 | 1.00 | 4 | 3 | 5 | 0.98 |
| dec | 64 | 45 | 44 | 47 | 1.00 | 5 | 4 | 6 | 1.00 |
| dec | 128 | 43 | 42 | 45 | 1.00 | 2 | 1 | 3 | 0.92 |
| dec | 256 | 43 | 42 | 44 | 1.00 | -8 | -10 | -7 | 0.00 |
| dec | 512 | 0 | -3 | 3 | 0.49 | -54 | -56 | -50 | 0.01 |
| dec | 1024 | 27 | 24 | 32 | 1.00 | -25 | -30 | -21 | 0.00 |
| dec | 4096 | 22 | 7 | 33 | 0.85 | -30 | -44 | -18 | 0.07 |
| dec | 16384 | 15 | -45 | 65 | 0.54 | -24 | -73 | 20 | 0.39 |

### 4. Hash-cost probes (modified code paths, not conformant)

These are timing probes on modified code, not HMAC-SHA3-256 and not KMAC256. Probe 1 drops the outer permutation of the HMAC and keeps the inner one (one Keccak-f for tails up to 118 bytes, that is records up to 150 bytes, and two at 256 bytes); probe 2 drops every permutation but keeps the framing, the absorption and all other code, so the AES work and the remaining overhead are what is left. Gains are conc - anim_sched, paired inside each round.

| op | bytes | Keccak-f per hash | Concertina | Animagus scheduled | conc - anim_sched | % of conc | anim_repo - anim_sched |
|---|---:|---|---:|---:|---:|---:|---:|
| enc | 32 | 2 (HMAC, as specified) | 2133 | 2120 | 14 [13, 16] | 0.6 [0.6, 0.8] | -10 [-10, -10] |
| enc | 32 | 1 (probe 1) | 1092 | 1079 | 13 [13, 17] | 1.2 [1.2, 1.5] | -8 [-8, -7] |
| enc | 32 | 0 (probe 2) | 163 | 154 | 10 [7, 15] | 6.0 [4.5, 8.6] | -7 [-14, -6] |
| enc | 48 | 2 (HMAC, as specified) | 2258 | 2211 | 47 [46, 50] | 2.1 [2.1, 2.2] | 6 [6, 6] |
| enc | 48 | 1 (probe 1) | 1217 | 1169 | 47 [47, 50] | 3.9 [3.9, 4.1] | 6 [5, 6] |
| enc | 48 | 0 (probe 2) | 195 | 152 | 43 [42, 44] | 21.9 [21.4, 22.3] | 7 [6, 7] |
| enc | 64 | 2 (HMAC, as specified) | 2259 | 2215 | 45 [45, 47] | 2.0 [2.0, 2.1] | 6 [6, 7] |
| enc | 64 | 1 (probe 1) | 1218 | 1171 | 46 [46, 49] | 3.8 [3.8, 4.0] | 3 [3, 4] |
| enc | 64 | 0 (probe 2) | 189 | 144 | 44 [44, 45] | 23.5 [23.2, 23.7] | 5 [5, 6] |
| enc | 256 | 3 (HMAC, as specified) | 3317 | 3271 | 46 [45, 46] | 1.4 [1.4, 1.4] | -6 [-7, -5] |
| enc | 256 | 2 (probe 1) | 2274 | 2226 | 47 [47, 47] | 2.1 [2.1, 2.1] | -7 [-8, -7] |
| enc | 256 | 0 (probe 2) | 290 | 267 | 22 [22, 23] | 7.8 [7.7, 8.0] | 2 [0, 3] |
| dec | 32 | 2 (HMAC, as specified) | 2135 | 2120 | 15 [15, 15] | 0.7 [0.7, 0.7] | -10 [-10, -9] |
| dec | 32 | 1 (probe 1) | 1091 | 1078 | 13 [13, 13] | 1.2 [1.2, 1.2] | -9 [-9, -9] |
| dec | 32 | 0 (probe 2) | 168 | 154 | 14 [14, 16] | 8.2 [8.1, 9.6] | -5 [-5, -5] |
| dec | 48 | 2 (HMAC, as specified) | 2257 | 2211 | 47 [46, 47] | 2.1 [2.1, 2.1] | 4 [3, 4] |
| dec | 48 | 1 (probe 1) | 1215 | 1169 | 47 [46, 47] | 3.8 [3.8, 3.9] | 3 [3, 4] |
| dec | 48 | 0 (probe 2) | 215 | 152 | 63 [63, 63] | 29.2 [29.2, 29.2] | -3 [-3, -3] |
| dec | 64 | 2 (HMAC, as specified) | 2259 | 2213 | 45 [45, 45] | 2.0 [2.0, 2.0] | 5 [5, 6] |
| dec | 64 | 1 (probe 1) | 1217 | 1171 | 46 [45, 46] | 3.7 [3.7, 3.7] | 3 [3, 3] |
| dec | 64 | 0 (probe 2) | 196 | 144 | 52 [52, 52] | 26.7 [26.6, 26.8] | 6 [6, 6] |
| dec | 256 | 3 (HMAC, as specified) | 3315 | 3272 | 43 [43, 44] | 1.3 [1.3, 1.3] | -9 [-9, -8] |
| dec | 256 | 2 (probe 1) | 2272 | 2228 | 44 [44, 44] | 1.9 [1.9, 2.0] | -9 [-9, -9] |
| dec | 256 | 0 (probe 2) | 290 | 269 | 22 [21, 22] | 7.5 [7.1, 7.5] | -1 [-1, -1] |

### 5. Ratio of Animagus (scheduled) to HCTR2 variants, latency, typical, ratio of the per-process values

| op | bytes | anim_sched / HCTR2 ref (CLMUL) | anim_sched / HCTR2 ref (generic POLYVAL) | anim_sched / HCTR2 tuned (64-bit multiplication POLYVAL) | conc / HCTR2 ref (CLMUL) |
|---|---:|---:|---:|---:|---:|
| enc | 32 | 9.4 [9.3, 9.4] | 2.93 [2.89, 2.99] | 6.64 [6.63, 6.64] | 9.4 [9.4, 9.5] |
| enc | 48 | 9.7 [9.6, 9.7] | 1.97 [1.93, 2.01] | 5.12 [5.10, 5.12] | 9.9 [9.8, 10.0] |
| enc | 64 | 9.5 [9.5, 9.6] | 1.45 [1.42, 1.47] | 4.06 [4.06, 4.06] | 9.7 [9.7, 9.8] |
| enc | 128 | 9.0 [8.9, 9.0] | 0.71 [0.69, 0.72] | 2.21 [2.21, 2.21] | 9.1 [9.1, 9.2] |
| enc | 256 | 9.8 [9.6, 9.8] | 0.52 [0.50, 0.53] | 1.70 [1.70, 1.70] | 9.9 [9.8, 9.9] |
| enc | 512 | 10.3 [10.3, 10.3] | 0.43 [0.42, 0.44] | 1.46 [1.46, 1.46] | 10.3 [10.3, 10.3] |
| enc | 1024 | 10.6 [10.5, 10.6] | 0.38 [0.38, 0.39] | 1.31 [1.31, 1.31] | 10.6 [10.6, 10.6] |
| enc | 4096 | 11.2 [11.2, 11.2] | 0.34 [0.33, 0.35] | 1.17 [1.17, 1.17] | 11.2 [11.2, 11.2] |
| enc | 16384 | 11.3 [11.3, 11.3] | 0.32 [0.32, 0.33] | 1.12 [1.12, 1.12] | 11.3 [11.3, 11.3] |
| dec | 32 | 9.4 [9.4, 9.5] | 2.94 [2.88, 2.98] | 6.64 [6.63, 6.64] | 9.5 [9.5, 9.6] |
| dec | 48 | 9.7 [9.7, 9.9] | 1.97 [1.93, 2.01] | 5.12 [5.11, 5.12] | 9.9 [9.9, 10.1] |
| dec | 64 | 9.6 [9.5, 9.7] | 1.45 [1.42, 1.47] | 4.06 [4.06, 4.06] | 9.8 [9.7, 9.9] |
| dec | 128 | 9.0 [8.9, 9.1] | 0.71 [0.69, 0.72] | 2.22 [2.22, 2.22] | 9.2 [9.1, 9.2] |
| dec | 256 | 9.7 [9.6, 9.8] | 0.52 [0.50, 0.53] | 1.69 [1.69, 1.69] | 9.8 [9.8, 9.9] |
| dec | 512 | 10.3 [10.3, 10.3] | 0.43 [0.42, 0.44] | 1.46 [1.46, 1.46] | 10.3 [10.3, 10.3] |
| dec | 1024 | 10.5 [10.5, 10.6] | 0.38 [0.37, 0.39] | 1.31 [1.31, 1.31] | 10.6 [10.6, 10.6] |
| dec | 4096 | 11.2 [11.2, 11.2] | 0.34 [0.33, 0.35] | 1.17 [1.17, 1.17] | 11.2 [11.2, 11.2] |
| dec | 16384 | 11.3 [11.3, 11.3] | 0.32 [0.32, 0.33] | 1.12 [1.12, 1.12] | 11.3 [11.3, 11.3] |

Latency at 16 KiB, typical cycles, per process (to see whether the order of the modes is stable):

| op | process | anim_sched | conc | HCTR2 ref generic | HCTR2 tuned 64-bit mult. | HCTR2 ref CLMUL |
|---|---:|---:|---:|---:|---:|---:|
| enc | 1 | 133387 | 133387 | 404390 | 119152 | 11800 |
| enc | 2 | 133368 | 133368 | 412838 | 119176 | 11806 |
| enc | 3 | 133224 | 133287 | 422322 | 119084 | 11794 |
| dec | 1 | 133323 | 133387 | 404390 | 119145 | 11805 |
| dec | 2 | 133352 | 133358 | 412914 | 119175 | 11809 |
| dec | 3 | 133225 | 133242 | 422321 | 119069 | 11796 |

### 6. Throughput, independent records (typical cycles per byte)

Encryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | HCTR2 64-bit mult. POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 32 | 65.24 | 64.34 | 64.64 | 3.16 | 20.23 | 8.93 | 266.54 |
| 48 | 46.17 | 45.15 | 45.01 | 2.25 | 21.80 | 8.31 | 181.39 |
| 64 | 34.68 | 33.93 | 33.84 | 1.76 | 22.81 | 8.01 | 139.79 |
| 128 | 17.60 | 17.16 | 17.12 | 1.34 | 23.95 | 7.62 | 78.06 |
| 256 | 12.94 | 12.75 | 12.77 | 0.98 | 24.52 | 7.42 | 50.55 |
| 512 | 10.77 | 10.67 | 10.78 | 0.86 | 24.90 | 7.35 | 37.45 |
| 1024 | 9.67 | 9.63 | 9.65 | 0.80 | 25.09 | 7.35 | 30.69 |
| 4096 | 8.55 | 8.54 | 8.55 | 0.73 | 25.18 | 7.30 | 25.39 |
| 16384 | 8.14 | 8.14 | 8.14 | 0.71 | 25.20 | 7.28 | 23.95 |

Decryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | HCTR2 64-bit mult. POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 32 | 65.26 | 64.35 | 64.63 | 3.15 | 20.12 | 8.98 | 265.87 |
| 48 | 46.20 | 45.14 | 45.00 | 2.25 | 21.86 | 8.32 | 181.39 |
| 64 | 34.67 | 33.90 | 33.83 | 1.76 | 22.80 | 8.01 | 139.50 |
| 128 | 17.59 | 17.16 | 17.12 | 1.34 | 23.98 | 7.61 | 77.85 |
| 256 | 12.94 | 12.75 | 12.77 | 1.00 | 24.52 | 7.46 | 50.63 |
| 512 | 10.77 | 10.67 | 10.77 | 0.86 | 24.90 | 7.36 | 37.38 |
| 1024 | 9.68 | 9.63 | 9.65 | 0.80 | 25.09 | 7.35 | 30.67 |
| 4096 | 8.55 | 8.54 | 8.55 | 0.73 | 25.18 | 7.30 | 25.38 |
| 16384 | 8.14 | 8.14 | 8.14 | 0.71 | 25.20 | 7.28 | 23.94 |

Paired throughput difference conc - anim_sched, cycles per byte and percent of conc (median over processes [min, max]):

| op | bytes | conc - anim_sched | % of conc | anim_repo - anim_sched | % of anim_repo |
|---|---:|---:|---:|---:|---:|
| enc | 32 | 0.590 [0.580, 0.590] | 0.90 [0.89, 0.90] | -0.310 [-0.320, -0.310] | -0.48 [-0.50, -0.48] |
| enc | 48 | 1.170 [1.165, 1.200] | 2.54 [2.52, 2.60] | 0.130 [0.120, 0.135] | 0.29 [0.27, 0.30] |
| enc | 64 | 0.845 [0.845, 0.910] | 2.44 [2.44, 2.61] | 0.090 [0.080, 0.090] | 0.27 [0.24, 0.27] |
| enc | 128 | 0.480 [0.480, 0.480] | 2.73 [2.73, 2.73] | 0.040 [0.040, 0.050] | 0.23 [0.23, 0.29] |
| enc | 256 | 0.170 [0.170, 0.170] | 1.32 [1.31, 1.32] | -0.020 [-0.020, -0.020] | -0.16 [-0.16, -0.16] |
| enc | 512 | -0.010 [-0.010, -0.010] | -0.09 [-0.09, -0.09] | -0.110 [-0.110, -0.110] | -1.03 [-1.03, -1.03] |
| enc | 1024 | 0.020 [0.020, 0.020] | 0.21 [0.21, 0.21] | -0.030 [-0.030, -0.030] | -0.31 [-0.31, -0.31] |
| enc | 4096 | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] | -0.010 [-0.010, -0.010] | -0.12 [-0.12, -0.12] |
| enc | 16384 | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] |
| dec | 32 | 0.645 [0.640, 0.650] | 0.99 [0.98, 0.99] | -0.270 [-0.280, -0.265] | -0.42 [-0.44, -0.41] |
| dec | 48 | 1.180 [1.180, 1.230] | 2.56 [2.55, 2.66] | 0.125 [0.115, 0.140] | 0.28 [0.26, 0.31] |
| dec | 64 | 0.850 [0.840, 0.920] | 2.45 [2.42, 2.65] | 0.080 [0.070, 0.080] | 0.24 [0.21, 0.24] |
| dec | 128 | 0.470 [0.470, 0.480] | 2.68 [2.67, 2.73] | 0.050 [0.050, 0.050] | 0.29 [0.29, 0.29] |
| dec | 256 | 0.160 [0.160, 0.165] | 1.24 [1.24, 1.28] | -0.020 [-0.030, -0.020] | -0.16 [-0.24, -0.16] |
| dec | 512 | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] | -0.100 [-0.100, -0.100] | -0.94 [-0.94, -0.94] |
| dec | 1024 | 0.020 [0.020, 0.025] | 0.21 [0.21, 0.26] | -0.020 [-0.030, -0.020] | -0.21 [-0.31, -0.21] |
| dec | 4096 | 0.010 [0.000, 0.010] | 0.12 [0.00, 0.12] | -0.010 [-0.010, -0.005] | -0.12 [-0.12, -0.06] |
| dec | 16384 | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] |

Throughput at 16 KiB per process (typical cycles per byte):

| op | process | anim_sched | conc | HCTR2 ref generic | HCTR2 tuned 64-bit mult. | HCTR2 ref CLMUL |
|---|---:|---:|---:|---:|---:|---:|
| enc | 1 | 8.140 | 8.140 | 24.680 | 7.280 | 0.710 |
| enc | 2 | 8.140 | 8.140 | 25.200 | 7.280 | 0.710 |
| enc | 3 | 8.130 | 8.130 | 25.780 | 7.270 | 0.710 |
| dec | 1 | 8.140 | 8.140 | 24.680 | 7.280 | 0.710 |
| dec | 2 | 8.140 | 8.140 | 25.200 | 7.280 | 0.710 |
| dec | 3 | 8.130 | 8.130 | 25.780 | 7.270 | 0.710 |

### 7. Key setup

| design | cycles | microseconds |
|---|---:|---:|
| Animagus (harness, repository KDF) | 32454 [31648, 32520] | 7.0 |
| Concertina (x86 port) | 38271 [38141, 38403] | 8.3 |
| HCTR2 tuned (AES-NI key schedule) | 3566 [3491, 3574] | 0.8 |
| HCTR2 reference over shared AES (its own key setup) | 398 [397, 401] | 0.1 |
| HCTR2 reference as published | 397 [396, 400] | 0.1 |
| Animagus library animagus_init | 42489 [41227, 42606] | 9.2 |

### 8. 48-byte experiment, raw repetitions (real HMAC, ready key, direct 16-byte tweak)

All 6000 timings per variant and process are kept in repetition order. Repetition b of one round was timed for the three variants one after the other (rotating and reversing order), on the same start inputs and buffer address, so the timings with the same b and round form a triple measured within about 100 microseconds.

Pooled timings of all rounds and processes (cycles per record):

| op | variant | repetitions | median | p10 | p90 | minimum |
|---|---|---:|---:|---:|---:|---:|
| enc | anim_repo | 9000 | 2216 | 2206 | 2230 | 2187 |
| enc | anim_sched | 9000 | 2211 | 2200 | 2224 | 2184 |
| enc | conc | 9000 | 2259 | 2247 | 2272 | 2227 |
| dec | anim_repo | 9000 | 2214 | 2204 | 2230 | 2185 |
| dec | anim_sched | 9000 | 2210 | 2200 | 2226 | 2181 |
| dec | conc | 9000 | 2257 | 2247 | 2273 | 2225 |

Differences within a triple (first minus second variant, positive = second variant faster), pooled over all triples: median, 25th and 75th percentile, share of triples with a positive difference; and the median of each process's triples, median [min, max] over processes.

| op | difference | triples | median | p25 | p75 | positive share | per-process median [min, max] |
|---|---|---:|---:|---:|---:|---:|---:|
| enc | conc - anim_sched | 9000 | 47 | 43 | 53 | 98 % | 47 [47, 50] |
| enc | anim_repo - anim_sched | 9000 | 6 | 1 | 10 | 81 % | 6 [6, 6] |
| enc | conc - anim_repo | 9000 | 42 | 38 | 47 | 98 % | 41 [41, 44] |
| dec | conc - anim_sched | 9000 | 47 | 43 | 51 | 98 % | 47 [46, 47] |
| dec | anim_repo - anim_sched | 9000 | 4 | -0 | 7 | 73 % | 3 [3, 4] |
| dec | conc - anim_repo | 9000 | 43 | 39 | 47 | 97 % | 43 [43, 44] |

