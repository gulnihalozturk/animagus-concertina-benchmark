## AES-128

Machine: Apple M5 Max, kernel 27.0.0, hypervisor flag not set, 18 CPUs online, compiler Apple LLVM 21.0.0 (clang-2100.4.1.1). Core clock 4.61 GHz (1 cycle = 0.217 ns). CPU pinning: NOT verified in every process; CPU -1.

3 processes x 50 rounds. In every round each configuration is timed 60 times; per round we keep the minimum (fastest) and the median (typical) of the repetitions. Variants of one group are timed back to back on identical start inputs, buffer address and chain length, in a rotating and reversing order. Tables show the median over processes and, in brackets, the [min, max] over processes.

Completeness check: all expected processes, sections, configurations and samples are present.

### 1. e, d and h

| quantity | typical | typical [min, max] over processes | best observed | best [min, max] over processes | per-round fastest |
|---|---:|---:|---:|---:|---:|
| e: AES forward, one block | 23.2 | [23.1, 23.2] | 22.8 | [22.8, 22.9] | 23.0 |
| d: AES inverse, one block | 22.6 | [22.6, 22.7] | 22.3 | [22.2, 22.3] | 22.3 |
| two independent forward blocks under two keys | 28.7 | [28.7, 28.7] | 26.3 | [24.7, 26.3] | 27.2 |
| two independent inverse blocks under two keys | 24.7 | [24.7, 24.7] | 23.6 | [23.6, 23.6] | 24.1 |
| Keccak-f[1600] | 668.0 | [667.6, 668.6] | 651.3 | [648.3, 653.2] | 658.0 |
| h: HMAC-SHA3-256, Animagus frame, empty tail | 1363.7 | [1363.2, 1364.0] | 1334.5 | [1329.0, 1336.8] | 1344.8 |
| h: HMAC-SHA3-256, Animagus frame, 16-byte tail | 1364.8 | [1364.3, 1365.1] | 1330.7 | [1330.5, 1334.6] | 1345.1 |
| h: HMAC-SHA3-256, Animagus frame, 64-byte tail | 1370.8 | [1370.1, 1371.7] | 1342.8 | [1340.8, 1344.8] | 1353.2 |
| h: HMAC-SHA3-256, Animagus frame, 1024-byte tail | 6170.4 | [6165.2, 6170.4] | 6035.7 | [6026.4, 6052.9] | 6084.0 |
| h: HMAC-SHA3-256, Concertina frame, empty tail | 1364.8 | [1362.5, 1365.1] | 1334.5 | [1330.4, 1334.8] | 1344.8 |
| h: HMAC-SHA3-256, Concertina frame, 16-byte tail | 1364.9 | [1364.8, 1365.1] | 1336.9 | [1334.8, 1338.5] | 1346.5 |
| h: HMAC-SHA3-256, Concertina frame, 64-byte tail | 1371.1 | [1370.8, 1371.7] | 1342.4 | [1340.8, 1342.9] | 1352.8 |
| h: HMAC-SHA3-256, Concertina frame, 1024-byte tail | 6170.8 | [6170.4, 6171.5] | 6042.6 | [6042.5, 6059.4] | 6091.3 |
| h: Animagus repository's own hmac_sha3_256_core_v2, empty tail | 4125.8 | [4122.9, 4295.9] | 4084.5 | [4084.4, 4099.9] | 4109.4 |
| h: Animagus repository's own hmac_sha3_256_core_v2, 16-byte tail | 4247.9 | [4243.1, 4253.5] | 4170.9 | [4162.3, 4180.6] | 4223.9 |
| h: Animagus repository's own hmac_sha3_256_core_v2, 1024-byte tail | 20170.3 | [20165.0, 20182.9] | 20051.2 | [20025.8, 20054.9] | 20105.8 |

best-observed values: d/e = 0.972 [0.971, 0.977]; h(16-byte tail)/e = 58 [58, 59]; 2e/(2h+5e) = 1.64 %.

Per-round spread of the micro measurements inside one process (typical value of the fastest 10 percent, the median and the slowest 10 percent of the rounds, median over processes):

| quantity | fastest decile of rounds | median round | slowest decile of rounds |
|---|---:|---:|---:|
| Keccak-f[1600] | 665.7 | 668.0 | 670.5 |
| h: HMAC-SHA3-256, Animagus frame, empty tail | 1360.8 | 1363.7 | 1366.9 |
| h: HMAC-SHA3-256, Animagus frame, 16-byte tail | 1360.9 | 1364.8 | 1368.9 |
| h: HMAC-SHA3-256, Concertina frame, 16-byte tail | 1360.9 | 1364.9 | 1368.8 |

### 2. Latency model against measurement (typical; h, e, d and the record latency with the same statistic)

Each process is compared with its own micro measurements (h, e, d from the same run number). Model terms: two complete HMACs in sequence, AES layers on the critical path, independent AES calls in one layer overlap, no overlap between AES and Keccak work. Layers on the critical path: Concertina 4 (32 bytes) and 5 (48 bytes, the CTR layer follows the four Feistel layers); Animagus scheduled 3 at both lengths (at 48 bytes the final head pair and the CTR layer are independent and issued together); Animagus in the repository order 3 at 32 bytes and 4 at 48 bytes (the final head pair follows the output hash, so the model leaves it exposed).

| bytes | design | direction | model | predicted | measured | measured - predicted | error |
|---:|---|---|---|---:|---:|---:|---:|
| 32 | Concertina | enc | 2h + 4e | 2822 | 2830 | 7 [6, 13] | +0.3 % [+0.2, +0.4] |
| 32 | Concertina | dec | 2h + 4e | 2822 | 2839 | 17 [16, 22] | +0.6 % [+0.6, +0.8] |
| 32 | Animagus | enc | 2h + 3e | 2797 | 2820 | 23 [22, 25] | +0.8 % [+0.8, +0.9] |
| 32 | Animagus | dec | 2h + 2d + e | 2796 | 2819 | 24 [22, 24] | +0.8 % [+0.8, +0.9] |
| 32 | Animagus, repository order | enc | 2h + 3e | 2797 | 2791 | -4 [-6, -4] | -0.2 % [-0.2, -0.2] |
| 32 | Animagus, repository order | dec | 2h + 2d + e | 2796 | 2792 | -3 [-3, -3] | -0.1 % [-0.1, -0.1] |
| 48 | Concertina | enc | 2h + 5e | 2845 | 2877 | 32 [31, 32] | +1.1 % [+1.1, +1.1] |
| 48 | Concertina | dec | 2h + 5e | 2845 | 2888 | 42 [42, 42] | +1.5 % [+1.5, +1.5] |
| 48 | Animagus | enc | 2h + 3e | 2799 | 2840 | 41 [40, 42] | +1.5 % [+1.4, +1.5] |
| 48 | Animagus | dec | 2h + d + 2e | 2799 | 2839 | 41 [40, 41] | +1.5 % [+1.4, +1.5] |
| 48 | Animagus, repository order | enc | 2h + 4e | 2822 | 2842 | 20 [19, 21] | +0.7 % [+0.7, +0.7] |
| 48 | Animagus, repository order | dec | 2h + 2d + 2e | 2821 | 2839 | 18 [17, 18] | +0.6 % [+0.6, +0.6] |

### 2b. Latency model against measurement (best observed; h, e, d and the record latency with the same statistic)

Each process is compared with its own micro measurements (h, e, d from the same run number). Model terms: two complete HMACs in sequence, AES layers on the critical path, independent AES calls in one layer overlap, no overlap between AES and Keccak work. Layers on the critical path: Concertina 4 (32 bytes) and 5 (48 bytes, the CTR layer follows the four Feistel layers); Animagus scheduled 3 at both lengths (at 48 bytes the final head pair and the CTR layer are independent and issued together); Animagus in the repository order 3 at 32 bytes and 4 at 48 bytes (the final head pair follows the output hash, so the model leaves it exposed).

| bytes | design | direction | model | predicted | measured | measured - predicted | error |
|---:|---|---|---|---:|---:|---:|---:|
| 32 | Concertina | enc | 2h + 4e | 2760 | 2783 | 24 [23, 30] | +0.9 % [+0.8, +1.1] |
| 32 | Concertina | dec | 2h + 4e | 2760 | 2789 | 32 [28, 36] | +1.2 % [+1.0, +1.3] |
| 32 | Animagus | enc | 2h + 3e | 2737 | 2771 | 38 [26, 44] | +1.4 % [+1.0, +1.6] |
| 32 | Animagus | dec | 2h + 2d + e | 2736 | 2770 | 34 [26, 48] | +1.2 % [+0.9, +1.8] |
| 32 | Animagus, repository order | enc | 2h + 3e | 2737 | 2742 | 4 [-1, 19] | +0.2 % [-0.0, +0.7] |
| 32 | Animagus, repository order | dec | 2h + 2d + e | 2736 | 2745 | 8 [4, 22] | +0.3 % [+0.2, +0.8] |
| 48 | Concertina | enc | 2h + 5e | 2788 | 2828 | 40 [36, 40] | +1.4 % [+1.3, +1.4] |
| 48 | Concertina | dec | 2h + 5e | 2788 | 2832 | 44 [39, 46] | +1.6 % [+1.4, +1.6] |
| 48 | Animagus | enc | 2h + 3e | 2730 | 2788 | 56 [51, 62] | +2.1 % [+1.9, +2.3] |
| 48 | Animagus | dec | 2h + d + 2e | 2730 | 2787 | 55 [50, 60] | +2.0 % [+1.8, +2.2] |
| 48 | Animagus, repository order | enc | 2h + 4e | 2753 | 2791 | 38 [29, 41] | +1.4 % [+1.0, +1.5] |
| 48 | Animagus, repository order | dec | 2h + 2d + 2e | 2752 | 2791 | 38 [31, 40] | +1.4 % [+1.1, +1.4] |

### 2c. Predicted and measured differences

Predicted from the best-observed micro values with the layer counts of table 2. conc - anim_sched: 2e (encryption) and 3e - d (decryption) at 48 bytes, e and 3e - 2d at 32 bytes. anim_repo - anim_sched: the model gives e (encryption) and d (decryption) at 48 bytes, where the scheduled order hides the final head pair behind the CTR layer, and 0 at 32 bytes, where there is no CTR layer. A measured value below the prediction means that the hardware hides part of the exposed layer without the reordering.

| bytes | op | difference | predicted | measured, typical | measured, fastest |
|---:|---|---|---:|---:|---:|
| 32 | enc | anim_repo - anim_sched | 0 | -27 [-31, -26] | -26 [-31, -26] |
| 32 | enc | conc - anim_sched | 23 | 11 [8, 11] | 10 [10, 13] |
| 32 | dec | anim_repo - anim_sched | 0 | -27 [-27, -26] | -27 [-28, -27] |
| 32 | dec | conc - anim_sched | 24 | 20 [20, 21] | 20 [19, 21] |
| 48 | enc | anim_repo - anim_sched | 23 | 2 [1, 2] | 2 [1, 4] |
| 48 | enc | conc - anim_sched | 46 | 38 [37, 38] | 38 [38, 40] |
| 48 | dec | anim_repo - anim_sched | 22 | 0 [-0, 0] | 1 [0, 2] |
| 48 | dec | conc - anim_sched | 46 | 49 [49, 49] | 47 [47, 50] |

### 3. Single-record latency (record i+1 takes record i's output as input and as tweak), typical cycles

Encryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2830 | 2791 | 2820 | 223 | 720 | 11844 |
| 48 | 2877 | 2842 | 2840 | 229 | 1120 | 12020 |
| 64 | 2889 | 2852 | 2852 | 230 | 1532 | 12248 |
| 128 | 2907 | 2863 | 2870 | 246 | 3134 | 13275 |
| 256 | 4276 | 4239 | 4248 | 337 | 6341 | 17758 |
| 512 | 7083 | 7035 | 7083 | 536 | 12806 | 26962 |
| 1024 | 12716 | 12652 | 12683 | 938 | 25743 | 45209 |
| 4096 | 44705 | 44659 | 44686 | 3125 | 103124 | 152469 |
| 16384 | 169989 | 170014 | 169963 | 11805 | 412644 | 576386 |

Decryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2839 | 2792 | 2819 | 225 | 722 | 11827 |
| 48 | 2888 | 2839 | 2839 | 227 | 1122 | 12026 |
| 64 | 2901 | 2855 | 2853 | 232 | 1531 | 12235 |
| 128 | 2916 | 2865 | 2869 | 250 | 3135 | 13272 |
| 256 | 4283 | 4237 | 4251 | 338 | 6338 | 17722 |
| 512 | 7089 | 7036 | 7088 | 535 | 12804 | 26974 |
| 1024 | 12722 | 12656 | 12684 | 937 | 25740 | 45248 |
| 4096 | 44715 | 44657 | 44700 | 3125 | 103124 | 152475 |
| 16384 | 170085 | 170020 | 170020 | 11806 | 412682 | 576307 |

Best-observed latency (minimum over all rounds of the per-round fastest timing, cycles), same layout:

Encryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2783 | 2742 | 2771 | 213 | 711 | 11436 |
| 48 | 2828 | 2791 | 2788 | 217 | 1111 | 11733 |
| 64 | 2841 | 2806 | 2803 | 220 | 1513 | 11972 |
| 128 | 2861 | 2812 | 2821 | 239 | 3119 | 12930 |
| 256 | 4211 | 4169 | 4174 | 326 | 6322 | 17532 |
| 512 | 6967 | 6932 | 6968 | 529 | 12785 | 26704 |
| 1024 | 12516 | 12454 | 12489 | 909 | 25690 | 44927 |
| 4096 | 44015 | 44012 | 44006 | 3086 | 102979 | 151771 |
| 16384 | 167332 | 167290 | 167141 | 11712 | 411917 | 574055 |

Decryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2789 | 2745 | 2770 | 216 | 713 | 11433 |
| 48 | 2832 | 2791 | 2787 | 217 | 1113 | 11729 |
| 64 | 2851 | 2804 | 2804 | 221 | 1515 | 11958 |
| 128 | 2869 | 2811 | 2820 | 239 | 3120 | 12916 |
| 256 | 4213 | 4166 | 4183 | 326 | 6319 | 17522 |
| 512 | 6984 | 6930 | 6982 | 526 | 12775 | 26681 |
| 1024 | 12527 | 12472 | 12492 | 913 | 25694 | 44908 |
| 4096 | 44014 | 44044 | 44003 | 3095 | 102978 | 151771 |
| 16384 | 167364 | 167036 | 167514 | 11694 | 411917 | 573947 |

### 3a. Gains (positive = anim_sched faster), paired inside each round

conc - anim_sched is the end-to-end difference; anim_repo - anim_sched is the effect of issuing the last two head AES calls before CTR and the output hash. Percentages are relative to the first variant in the same round. Cycles and percent: median over processes [min, max over processes].

| op | bytes | conc - anim_sched | % of conc | anim_repo - anim_sched | % of anim_repo | conc - anim_repo | % of conc |
|---|---:|---:|---:|---:|---:|---:|---:|
| enc | 32 | 11 [8, 11] | 0.39 [0.29, 0.39] | -27 [-31, -26] | -0.95 [-1.13, -0.94] | 38 [37, 39] | 1.34 [1.30, 1.38] |
| enc | 48 | 38 [37, 38] | 1.30 [1.27, 1.31] | 2 [1, 2] | 0.05 [0.05, 0.08] | 36 [35, 36] | 1.24 [1.21, 1.24] |
| enc | 64 | 37 [37, 38] | 1.29 [1.27, 1.31] | 1 [0, 2] | 0.02 [0.00, 0.06] | 36 [36, 37] | 1.26 [1.23, 1.28] |
| enc | 128 | 39 [38, 39] | 1.33 [1.32, 1.33] | -6 [-7, -5] | -0.22 [-0.24, -0.19] | 45 [44, 45] | 1.54 [1.51, 1.55] |
| enc | 256 | 28 [28, 29] | 0.66 [0.65, 0.67] | -9 [-10, -8] | -0.22 [-0.24, -0.18] | 37 [37, 38] | 0.86 [0.85, 0.88] |
| enc | 512 | -2 [-3, 1] | -0.02 [-0.05, 0.01] | -48 [-53, -48] | -0.68 [-0.76, -0.68] | 47 [46, 50] | 0.66 [0.65, 0.71] |
| enc | 1024 | 35 [31, 39] | 0.28 [0.25, 0.31] | -26 [-32, -24] | -0.20 [-0.25, -0.19] | 62 [61, 63] | 0.48 [0.48, 0.49] |
| enc | 4096 | 22 [8, 48] | 0.05 [0.02, 0.11] | -11 [-24, 0] | -0.03 [-0.05, 0.00] | 46 [24, 52] | 0.10 [0.05, 0.12] |
| enc | 16384 | 24 [-1, 47] | 0.01 [-0.00, 0.03] | 24 [12, 32] | 0.01 [0.01, 0.02] | 55 [-18, 63] | 0.03 [-0.01, 0.04] |
| dec | 32 | 20 [20, 21] | 0.72 [0.70, 0.73] | -27 [-27, -26] | -0.96 [-0.97, -0.94] | 47 [47, 47] | 1.65 [1.64, 1.66] |
| dec | 48 | 49 [49, 49] | 1.70 [1.68, 1.70] | 0 [-0, 0] | 0.00 [-0.01, 0.00] | 49 [48, 49] | 1.69 [1.68, 1.71] |
| dec | 64 | 48 [47, 48] | 1.65 [1.62, 1.66] | 2 [2, 2] | 0.07 [0.07, 0.07] | 46 [45, 46] | 1.57 [1.54, 1.58] |
| dec | 128 | 47 [46, 47] | 1.62 [1.59, 1.62] | -5 [-5, -5] | -0.17 [-0.18, -0.17] | 52 [50, 52] | 1.78 [1.72, 1.78] |
| dec | 256 | 33 [33, 35] | 0.77 [0.76, 0.81] | -12 [-14, -12] | -0.28 [-0.33, -0.28] | 46 [45, 46] | 1.07 [1.04, 1.08] |
| dec | 512 | 1 [-1, 3] | 0.02 [-0.02, 0.04] | -52 [-53, -51] | -0.74 [-0.75, -0.73] | 56 [53, 57] | 0.79 [0.75, 0.81] |
| dec | 1024 | 34 [34, 38] | 0.27 [0.27, 0.30] | -31 [-32, -30] | -0.25 [-0.25, -0.24] | 66 [66, 67] | 0.52 [0.52, 0.53] |
| dec | 4096 | 29 [27, 39] | 0.06 [0.06, 0.09] | -39 [-44, -34] | -0.09 [-0.10, -0.08] | 63 [57, 77] | 0.14 [0.13, 0.17] |
| dec | 16384 | 85 [75, 105] | 0.05 [0.04, 0.06] | -26 [-63, 16] | -0.02 [-0.04, 0.01] | 106 [69, 116] | 0.06 [0.04, 0.07] |

### 3b. Typical against fastest trials

Same paired differences with the per-round minimum instead of the per-round median. The last column says whether the sign (which variant is ahead) is the same for both statistics in every process.

| op | bytes | difference | typical | fastest | same ordering |
|---|---:|---|---:|---:|---|
| enc | 32 | conc - anim_sched | 11 [8, 11] | 10 [10, 13] | yes |
| enc | 32 | anim_repo - anim_sched | -27 [-31, -26] | -26 [-31, -26] | yes |
| enc | 48 | conc - anim_sched | 38 [37, 38] | 38 [38, 40] | yes |
| enc | 48 | anim_repo - anim_sched | 2 [1, 2] | 2 [1, 4] | yes |
| enc | 64 | conc - anim_sched | 37 [37, 38] | 37 [37, 37] | yes |
| enc | 64 | anim_repo - anim_sched | 1 [0, 2] | 1 [-1, 1] | NO |
| enc | 128 | conc - anim_sched | 39 [38, 39] | 38 [38, 40] | yes |
| enc | 128 | anim_repo - anim_sched | -6 [-7, -5] | -5 [-6, -4] | yes |
| enc | 256 | conc - anim_sched | 28 [28, 29] | 29 [27, 29] | yes |
| enc | 256 | anim_repo - anim_sched | -9 [-10, -8] | -8 [-8, -8] | yes |
| enc | 512 | conc - anim_sched | -2 [-3, 1] | -3 [-3, -2] | NO |
| enc | 512 | anim_repo - anim_sched | -48 [-53, -48] | -47 [-52, -47] | yes |
| enc | 1024 | conc - anim_sched | 35 [31, 39] | 36 [32, 41] | yes |
| enc | 1024 | anim_repo - anim_sched | -26 [-32, -24] | -26 [-29, -24] | yes |
| enc | 4096 | conc - anim_sched | 22 [8, 48] | 29 [20, 67] | yes |
| enc | 4096 | anim_repo - anim_sched | -11 [-24, 0] | -6 [-38, 19] | NO |
| enc | 16384 | conc - anim_sched | 24 [-1, 47] | 96 [46, 212] | NO |
| enc | 16384 | anim_repo - anim_sched | 24 [12, 32] | 18 [-0, 94] | NO |
| dec | 32 | conc - anim_sched | 20 [20, 21] | 20 [19, 21] | yes |
| dec | 32 | anim_repo - anim_sched | -27 [-27, -26] | -27 [-28, -27] | yes |
| dec | 48 | conc - anim_sched | 49 [49, 49] | 47 [47, 50] | yes |
| dec | 48 | anim_repo - anim_sched | 0 [-0, 0] | 1 [0, 2] | NO |
| dec | 64 | conc - anim_sched | 48 [47, 48] | 47 [45, 48] | yes |
| dec | 64 | anim_repo - anim_sched | 2 [2, 2] | 2 [-0, 4] | NO |
| dec | 128 | conc - anim_sched | 47 [46, 47] | 47 [44, 49] | yes |
| dec | 128 | anim_repo - anim_sched | -5 [-5, -5] | -5 [-6, -5] | yes |
| dec | 256 | conc - anim_sched | 33 [33, 35] | 33 [32, 33] | yes |
| dec | 256 | anim_repo - anim_sched | -12 [-14, -12] | -15 [-15, -12] | yes |
| dec | 512 | conc - anim_sched | 1 [-1, 3] | 3 [2, 3] | NO |
| dec | 512 | anim_repo - anim_sched | -52 [-53, -51] | -52 [-54, -51] | yes |
| dec | 1024 | conc - anim_sched | 34 [34, 38] | 35 [29, 38] | yes |
| dec | 1024 | anim_repo - anim_sched | -31 [-32, -30] | -36 [-40, -31] | yes |
| dec | 4096 | conc - anim_sched | 29 [27, 39] | 38 [-6, 54] | NO |
| dec | 4096 | anim_repo - anim_sched | -39 [-44, -34] | -29 [-33, -6] | yes |
| dec | 16384 | conc - anim_sched | 85 [75, 105] | 96 [-23, 116] | NO |
| dec | 16384 | anim_repo - anim_sched | -26 [-63, 16] | -22 [-26, 97] | NO |

### 3c. Is the HCTR2 comparison fair to HCTR2? (reference over shared AES against the reference as published)

Difference = shared minus published, paired inside each round (cycles, median over processes [min, max]).

| op | bytes | ref, shared AES | ref, as published | difference | % of shared | HCTR2 tuned (own POLYVAL) |
|---|---:|---:|---:|---:|---:|---:|
| enc | 32 | 223 | 263 | -39 [-40, -36] | -17.3 [-18.1, -16.0] | 161 |
| enc | 48 | 229 | 274 | -45 [-50, -45] | -19.8 [-22.2, -19.5] | 207 |
| enc | 64 | 230 | 279 | -50 [-53, -49] | -21.6 [-23.5, -21.4] | 245 |
| enc | 128 | 246 | 292 | -46 [-46, -44] | -18.6 [-18.7, -18.0] | 422 |
| enc | 256 | 337 | 380 | -43 [-44, -42] | -12.6 [-13.0, -12.3] | 501 |
| enc | 512 | 536 | 552 | -16 [-16, -15] | -3.0 [-3.1, -2.8] | 727 |
| enc | 1024 | 938 | 915 | 24 [21, 24] | 2.5 [2.3, 2.6] | 1200 |
| enc | 4096 | 3125 | 3045 | 80 [80, 80] | 2.5 [2.5, 2.6] | 3691 |
| enc | 16384 | 11805 | 11592 | 215 [209, 217] | 1.8 [1.8, 1.8] | 13634 |
| dec | 32 | 225 | 263 | -37 [-39, -35] | -16.5 [-17.5, -15.3] | 161 |
| dec | 48 | 227 | 274 | -47 [-48, -45] | -20.9 [-21.4, -19.4] | 207 |
| dec | 64 | 232 | 278 | -46 [-47, -44] | -19.7 [-20.5, -18.6] | 242 |
| dec | 128 | 250 | 292 | -42 [-46, -42] | -17.0 [-18.5, -16.6] | 422 |
| dec | 256 | 338 | 380 | -41 [-43, -41] | -12.2 [-12.7, -12.0] | 502 |
| dec | 512 | 535 | 551 | -16 [-17, -16] | -3.1 [-3.1, -3.0] | 729 |
| dec | 1024 | 937 | 914 | 22 [18, 23] | 2.4 [2.0, 2.4] | 1203 |
| dec | 4096 | 3125 | 3044 | 81 [79, 82] | 2.6 [2.5, 2.6] | 3693 |
| dec | 16384 | 11806 | 11591 | 217 [215, 218] | 1.8 [1.8, 1.8] | 13637 |

### 3d. How often is the paired difference positive?

Per round the difference of the per-round medians of two variants; all rounds of all processes pooled. share > 0 is the fraction of rounds in which the first variant is slower; p25 and p75 are the quartiles of the pooled differences. A difference is called resolved in the text when it has the same sign in at least 80 percent of the rounds (share > 0 of at least 0.80, or at most 0.20).

| op | bytes | conc - anim_sched: median | p25 | p75 | share > 0 | anim_repo - anim_sched: median | p25 | p75 | share > 0 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| enc | 32 | 10 | 8 | 12 | 0.99 | -28 | -31 | -25 | 0.00 |
| enc | 48 | 37 | 35 | 39 | 1.00 | 2 | 0 | 4 | 0.76 |
| enc | 64 | 37 | 35 | 40 | 1.00 | 1 | -2 | 3 | 0.57 |
| enc | 128 | 38 | 37 | 40 | 1.00 | -7 | -8 | -3 | 0.04 |
| enc | 256 | 28 | 25 | 31 | 1.00 | -9 | -12 | -6 | 0.03 |
| enc | 512 | -1 | -8 | 3 | 0.47 | -49 | -57 | -44 | 0.00 |
| enc | 1024 | 35 | 26 | 44 | 0.99 | -27 | -35 | -17 | 0.05 |
| enc | 4096 | 29 | -5 | 58 | 0.70 | -14 | -46 | 23 | 0.40 |
| enc | 16384 | 24 | -76 | 171 | 0.54 | 20 | -97 | 187 | 0.56 |
| dec | 32 | 21 | 19 | 22 | 1.00 | -27 | -29 | -25 | 0.00 |
| dec | 48 | 49 | 47 | 51 | 1.00 | -0 | -2 | 2 | 0.49 |
| dec | 64 | 47 | 46 | 50 | 1.00 | 2 | 0 | 4 | 0.76 |
| dec | 128 | 47 | 45 | 49 | 1.00 | -5 | -7 | -3 | 0.09 |
| dec | 256 | 33 | 30 | 36 | 1.00 | -12 | -16 | -9 | 0.00 |
| dec | 512 | 1 | -3 | 7 | 0.55 | -52 | -57 | -47 | 0.00 |
| dec | 1024 | 36 | 28 | 45 | 0.99 | -31 | -39 | -21 | 0.00 |
| dec | 4096 | 29 | -5 | 58 | 0.70 | -39 | -75 | -0 | 0.24 |
| dec | 16384 | 85 | -53 | 191 | 0.67 | -22 | -144 | 94 | 0.44 |

### 4. Hash-cost probes (modified code paths, not conformant)

These are timing probes on modified code, not HMAC-SHA3-256 and not KMAC256. Probe 1 drops the outer permutation of the HMAC and keeps the inner one (one Keccak-f for tails up to 118 bytes, that is records up to 150 bytes, and two at 256 bytes); probe 2 drops every permutation but keeps the framing, the absorption and all other code, so the AES work and the remaining overhead are what is left. Gains are conc - anim_sched, paired inside each round.

| op | bytes | Keccak-f per hash | Concertina | Animagus scheduled | conc - anim_sched | % of conc | anim_repo - anim_sched |
|---|---:|---|---:|---:|---:|---:|---:|
| enc | 32 | 2 (HMAC, as specified) | 2830 | 2820 | 11 [8, 11] | 0.4 [0.3, 0.4] | -27 [-31, -26] |
| enc | 32 | 1 (probe 1) | 1475 | 1466 | 10 [6, 10] | 0.6 [0.4, 0.7] | -27 [-31, -27] |
| enc | 32 | 0 (probe 2) | 163 | 153 | 10 [8, 10] | 6.0 [4.7, 6.0] | -5 [-13, -5] |
| enc | 48 | 2 (HMAC, as specified) | 2877 | 2840 | 38 [37, 38] | 1.3 [1.3, 1.3] | 2 [1, 2] |
| enc | 48 | 1 (probe 1) | 1522 | 1486 | 36 [36, 37] | 2.4 [2.4, 2.4] | 0 [-0, 1] |
| enc | 48 | 0 (probe 2) | 195 | 152 | 43 [43, 43] | 22.0 [21.9, 22.1] | 8 [8, 8] |
| enc | 64 | 2 (HMAC, as specified) | 2889 | 2852 | 37 [37, 38] | 1.3 [1.3, 1.3] | 1 [0, 2] |
| enc | 64 | 1 (probe 1) | 1535 | 1502 | 34 [34, 34] | 2.2 [2.2, 2.2] | -0 [-1, -0] |
| enc | 64 | 0 (probe 2) | 189 | 145 | 44 [44, 44] | 23.3 [23.2, 23.4] | 6 [6, 6] |
| enc | 256 | 3 (HMAC, as specified) | 4276 | 4248 | 28 [28, 29] | 0.7 [0.6, 0.7] | -9 [-10, -8] |
| enc | 256 | 2 (probe 1) | 2922 | 2893 | 29 [29, 30] | 1.0 [1.0, 1.0] | -10 [-12, -9] |
| enc | 256 | 0 (probe 2) | 287 | 265 | 22 [21, 22] | 7.5 [7.3, 7.6] | -2 [-2, -2] |
| dec | 32 | 2 (HMAC, as specified) | 2839 | 2819 | 20 [20, 21] | 0.7 [0.7, 0.7] | -27 [-27, -26] |
| dec | 32 | 1 (probe 1) | 1485 | 1466 | 19 [19, 20] | 1.3 [1.2, 1.3] | -27 [-27, -26] |
| dec | 32 | 0 (probe 2) | 168 | 155 | 13 [13, 16] | 8.0 [7.9, 9.6] | -5 [-5, -5] |
| dec | 48 | 2 (HMAC, as specified) | 2888 | 2839 | 49 [49, 49] | 1.7 [1.7, 1.7] | 0 [-0, 0] |
| dec | 48 | 1 (probe 1) | 1535 | 1486 | 48 [48, 48] | 3.1 [3.1, 3.1] | 0 [-0, 0] |
| dec | 48 | 0 (probe 2) | 215 | 152 | 63 [63, 63] | 29.4 [29.3, 29.5] | -3 [-3, -2] |
| dec | 64 | 2 (HMAC, as specified) | 2901 | 2853 | 48 [47, 48] | 1.6 [1.6, 1.7] | 2 [2, 2] |
| dec | 64 | 1 (probe 1) | 1546 | 1501 | 45 [45, 46] | 2.9 [2.9, 2.9] | 2 [2, 2] |
| dec | 64 | 0 (probe 2) | 197 | 145 | 52 [52, 52] | 26.6 [26.5, 26.6] | 6 [6, 6] |
| dec | 256 | 3 (HMAC, as specified) | 4283 | 4251 | 33 [33, 35] | 0.8 [0.8, 0.8] | -12 [-14, -12] |
| dec | 256 | 2 (probe 1) | 2931 | 2895 | 36 [36, 37] | 1.2 [1.2, 1.3] | -13 [-13, -13] |
| dec | 256 | 0 (probe 2) | 286 | 265 | 21 [20, 21] | 7.3 [7.1, 7.4] | -1 [-2, -1] |

### 5. Ratio of Animagus (scheduled) to HCTR2 variants, latency, typical, ratio of the per-process values

| op | bytes | anim_sched / HCTR2 ref (CLMUL) | anim_sched / HCTR2 ref (generic POLYVAL) | anim_sched / HCTR2 tuned (64-bit multiplication POLYVAL) | conc / HCTR2 ref (CLMUL) |
|---|---:|---:|---:|---:|---:|
| enc | 32 | 12.6 [12.4, 12.7] | 3.92 [3.84, 3.98] | 8.84 [8.84, 8.84] | 12.7 [12.5, 12.7] |
| enc | 48 | 12.4 [12.4, 12.6] | 2.54 [2.48, 2.58] | 6.58 [6.56, 6.59] | 12.6 [12.6, 12.8] |
| enc | 64 | 12.4 [12.4, 12.6] | 1.86 [1.83, 1.90] | 5.23 [5.22, 5.23] | 12.6 [12.6, 12.8] |
| enc | 128 | 11.7 [11.6, 11.7] | 0.92 [0.89, 0.93] | 2.85 [2.85, 2.85] | 11.8 [11.7, 11.8] |
| enc | 256 | 12.6 [12.6, 12.6] | 0.67 [0.65, 0.68] | 2.19 [2.19, 2.19] | 12.7 [12.6, 12.7] |
| enc | 512 | 13.2 [13.2, 13.2] | 0.55 [0.54, 0.56] | 1.87 [1.87, 1.87] | 13.2 [13.2, 13.2] |
| enc | 1024 | 13.5 [13.5, 13.6] | 0.49 [0.48, 0.50] | 1.68 [1.68, 1.68] | 13.6 [13.5, 13.6] |
| enc | 4096 | 14.3 [14.3, 14.3] | 0.43 [0.42, 0.44] | 1.50 [1.50, 1.50] | 14.3 [14.3, 14.3] |
| enc | 16384 | 14.4 [14.4, 14.4] | 0.41 [0.40, 0.42] | 1.43 [1.43, 1.43] | 14.4 [14.4, 14.4] |
| dec | 32 | 12.5 [12.5, 12.6] | 3.90 [3.82, 3.97] | 8.84 [8.82, 8.85] | 12.6 [12.5, 12.7] |
| dec | 48 | 12.5 [12.4, 12.6] | 2.53 [2.48, 2.57] | 6.58 [6.57, 6.58] | 12.7 [12.6, 12.8] |
| dec | 64 | 12.3 [12.2, 12.4] | 1.86 [1.83, 1.90] | 5.23 [5.23, 5.23] | 12.5 [12.4, 12.6] |
| dec | 128 | 11.5 [11.4, 11.6] | 0.92 [0.90, 0.93] | 2.86 [2.86, 2.86] | 11.7 [11.6, 11.8] |
| dec | 256 | 12.6 [12.5, 12.6] | 0.67 [0.65, 0.68] | 2.19 [2.19, 2.20] | 12.7 [12.6, 12.7] |
| dec | 512 | 13.2 [13.2, 13.2] | 0.55 [0.54, 0.56] | 1.87 [1.87, 1.87] | 13.2 [13.2, 13.2] |
| dec | 1024 | 13.5 [13.5, 13.6] | 0.49 [0.48, 0.50] | 1.68 [1.68, 1.68] | 13.6 [13.6, 13.6] |
| dec | 4096 | 14.3 [14.3, 14.3] | 0.43 [0.42, 0.44] | 1.50 [1.50, 1.50] | 14.3 [14.3, 14.3] |
| dec | 16384 | 14.4 [14.4, 14.4] | 0.41 [0.40, 0.42] | 1.43 [1.43, 1.43] | 14.4 [14.4, 14.4] |

Latency at 16 KiB, typical cycles, per process (to see whether the order of the modes is stable):

| op | process | anim_sched | conc | HCTR2 ref generic | HCTR2 tuned 64-bit mult. | HCTR2 ref CLMUL |
|---|---:|---:|---:|---:|---:|---:|
| enc | 1 | 169963 | 169989 | 404163 | 119106 | 11805 |
| enc | 2 | 169926 | 169984 | 412644 | 119102 | 11802 |
| enc | 3 | 170020 | 170075 | 423212 | 119160 | 11807 |
| dec | 1 | 170024 | 170085 | 404163 | 119120 | 11806 |
| dec | 2 | 169984 | 170012 | 412682 | 119119 | 11804 |
| dec | 3 | 170020 | 170119 | 423213 | 119180 | 11810 |

### 6. Throughput, independent records (typical cycles per byte)

Encryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | HCTR2 64-bit mult. POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 32 | 88.32 | 86.64 | 87.63 | 3.11 | 20.12 | 8.91 | 370.70 |
| 48 | 59.89 | 58.87 | 58.84 | 2.26 | 21.79 | 8.30 | 250.79 |
| 64 | 45.11 | 44.35 | 44.30 | 1.76 | 22.78 | 8.01 | 191.54 |
| 128 | 22.70 | 22.31 | 22.36 | 1.34 | 23.92 | 7.64 | 103.87 |
| 256 | 16.70 | 16.54 | 16.58 | 0.99 | 24.51 | 7.46 | 69.73 |
| 512 | 13.83 | 13.73 | 13.83 | 0.86 | 24.89 | 7.36 | 52.75 |
| 1024 | 12.42 | 12.35 | 12.38 | 0.80 | 25.08 | 7.35 | 44.22 |
| 4096 | 10.92 | 10.91 | 10.91 | 0.73 | 25.18 | 7.30 | 37.25 |
| 16384 | 10.38 | 10.38 | 10.38 | 0.71 | 25.19 | 7.28 | 35.19 |

Decryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | HCTR2 64-bit mult. POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 32 | 88.69 | 86.72 | 87.60 | 3.14 | 20.26 | 8.96 | 370.49 |
| 48 | 60.12 | 58.85 | 58.81 | 2.25 | 21.72 | 8.31 | 250.74 |
| 64 | 45.28 | 44.32 | 44.31 | 1.77 | 22.77 | 8.01 | 191.55 |
| 128 | 22.77 | 22.32 | 22.36 | 1.35 | 23.94 | 7.62 | 103.68 |
| 256 | 16.73 | 16.54 | 16.59 | 0.99 | 24.50 | 7.46 | 69.74 |
| 512 | 13.84 | 13.73 | 13.83 | 0.86 | 24.89 | 7.36 | 52.68 |
| 1024 | 12.43 | 12.36 | 12.39 | 0.80 | 25.08 | 7.35 | 44.24 |
| 4096 | 10.92 | 10.90 | 10.91 | 0.73 | 25.18 | 7.30 | 37.25 |
| 16384 | 10.38 | 10.37 | 10.38 | 0.71 | 25.19 | 7.28 | 35.19 |

Paired throughput difference conc - anim_sched, cycles per byte and percent of conc (median over processes [min, max]):

| op | bytes | conc - anim_sched | % of conc | anim_repo - anim_sched | % of anim_repo |
|---|---:|---:|---:|---:|---:|
| enc | 32 | 0.710 [0.700, 0.735] | 0.80 [0.79, 0.83] | -0.970 [-0.990, -0.910] | -1.12 [-1.14, -1.05] |
| enc | 48 | 1.050 [1.045, 1.055] | 1.75 [1.74, 1.76] | 0.030 [0.030, 0.030] | 0.05 [0.05, 0.05] |
| enc | 64 | 0.800 [0.780, 0.810] | 1.78 [1.73, 1.79] | 0.040 [0.025, 0.055] | 0.09 [0.06, 0.12] |
| enc | 128 | 0.340 [0.330, 0.340] | 1.50 [1.45, 1.50] | -0.050 [-0.050, -0.050] | -0.22 [-0.22, -0.22] |
| enc | 256 | 0.120 [0.120, 0.120] | 0.72 [0.72, 0.72] | -0.040 [-0.040, -0.030] | -0.24 [-0.24, -0.18] |
| enc | 512 | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] | -0.100 [-0.100, -0.095] | -0.73 [-0.73, -0.69] |
| enc | 1024 | 0.030 [0.030, 0.040] | 0.24 [0.24, 0.32] | -0.030 [-0.030, -0.030] | -0.24 [-0.24, -0.24] |
| enc | 4096 | 0.010 [0.005, 0.010] | 0.09 [0.05, 0.09] | 0.000 [-0.010, 0.000] | 0.00 [-0.09, 0.00] |
| enc | 16384 | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] |
| dec | 32 | 1.030 [1.000, 1.125] | 1.16 [1.13, 1.27] | -0.885 [-0.890, -0.795] | -1.02 [-1.03, -0.92] |
| dec | 48 | 1.300 [1.300, 1.300] | 2.16 [2.16, 2.17] | 0.030 [0.020, 0.040] | 0.05 [0.03, 0.07] |
| dec | 64 | 0.980 [0.980, 0.980] | 2.16 [2.16, 2.16] | 0.030 [0.020, 0.035] | 0.07 [0.05, 0.08] |
| dec | 128 | 0.405 [0.400, 0.410] | 1.78 [1.76, 1.80] | -0.035 [-0.040, -0.030] | -0.16 [-0.18, -0.13] |
| dec | 256 | 0.140 [0.140, 0.140] | 0.84 [0.84, 0.84] | -0.050 [-0.050, -0.050] | -0.30 [-0.30, -0.30] |
| dec | 512 | 0.010 [0.000, 0.010] | 0.07 [0.00, 0.07] | -0.110 [-0.110, -0.110] | -0.80 [-0.80, -0.80] |
| dec | 1024 | 0.040 [0.040, 0.040] | 0.32 [0.32, 0.32] | -0.030 [-0.040, -0.030] | -0.24 [-0.32, -0.24] |
| dec | 4096 | 0.010 [0.000, 0.010] | 0.09 [0.00, 0.09] | -0.010 [-0.010, 0.000] | -0.09 [-0.09, 0.00] |
| dec | 16384 | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] |

Throughput at 16 KiB per process (typical cycles per byte):

| op | process | anim_sched | conc | HCTR2 ref generic | HCTR2 tuned 64-bit mult. | HCTR2 ref CLMUL |
|---|---:|---:|---:|---:|---:|---:|
| enc | 1 | 10.370 | 10.380 | 24.670 | 7.270 | 0.710 |
| enc | 2 | 10.380 | 10.380 | 25.190 | 7.280 | 0.710 |
| enc | 3 | 10.380 | 10.380 | 25.830 | 7.280 | 0.710 |
| dec | 1 | 10.375 | 10.370 | 24.670 | 7.280 | 0.710 |
| dec | 2 | 10.370 | 10.380 | 25.190 | 7.280 | 0.710 |
| dec | 3 | 10.380 | 10.380 | 25.830 | 7.280 | 0.710 |

### 7. Key setup

| design | cycles | microseconds |
|---|---:|---:|
| Animagus (harness, repository KDF) | 43951 [43682, 44043] | 9.5 |
| Concertina (x86 port) | 51275 [50805, 51401] | 11.1 |
| HCTR2 tuned (AES-NI key schedule) | 3523 [3436, 3555] | 0.8 |
| HCTR2 reference over shared AES (its own key setup) | 396 [395, 398] | 0.1 |
| HCTR2 reference as published | 399 [394, 401] | 0.1 |
| Animagus library animagus_init | 50968 [50431, 51023] | 11.1 |

### 8. 48-byte experiment, raw repetitions (real HMAC, ready key, direct 16-byte tweak)

All 6000 timings per variant and process are kept in repetition order. Repetition b of one round was timed for the three variants one after the other (rotating and reversing order), on the same start inputs and buffer address, so the timings with the same b and round form a triple measured within about 100 microseconds.

Pooled timings of all rounds and processes (cycles per record):

| op | variant | repetitions | median | p10 | p90 | minimum |
|---|---|---:|---:|---:|---:|---:|
| enc | anim_repo | 9000 | 2842 | 2821 | 2865 | 2789 |
| enc | anim_sched | 9000 | 2840 | 2819 | 2863 | 2787 |
| enc | conc | 9000 | 2877 | 2856 | 2900 | 2821 |
| dec | anim_repo | 9000 | 2839 | 2819 | 2864 | 2790 |
| dec | anim_sched | 9000 | 2839 | 2818 | 2864 | 2785 |
| dec | conc | 9000 | 2888 | 2867 | 2913 | 2823 |

Differences within a triple (first minus second variant, positive = second variant faster), pooled over all triples: median, 25th and 75th percentile, share of triples with a positive difference; and the median of each process's triples, median [min, max] over processes.

| op | difference | triples | median | p25 | p75 | positive share | per-process median [min, max] |
|---|---|---:|---:|---:|---:|---:|---:|
| enc | conc - anim_sched | 9000 | 37 | 30 | 45 | 98 % | 38 [37, 38] |
| enc | anim_repo - anim_sched | 9000 | 2 | -6 | 9 | 58 % | 2 [2, 2] |
| enc | conc - anim_repo | 9000 | 35 | 28 | 43 | 97 % | 36 [35, 36] |
| dec | conc - anim_sched | 9000 | 49 | 41 | 57 | 98 % | 49 [49, 49] |
| dec | anim_repo - anim_sched | 9000 | 0 | -7 | 8 | 51 % | 0 [0, 1] |
| dec | conc - anim_repo | 9000 | 49 | 41 | 57 | 98 % | 49 [48, 49] |

