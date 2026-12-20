## AES-128

Machine: Intel(R) Xeon(R) Processor @ 2.30GHz, kernel 6.18.44-fc-v1098, hypervisor flag set, 2 CPUs online, gcc 13.3.0. TSC 2.30 GHz (1 cycle = 0.435 ns). CPU pinning: verified in every process (affinity mask of one CPU, sched_getcpu equal to it at start); CPU 1.

3 processes x 100 rounds. In every round each configuration is timed 60 times; per round we keep the minimum (fastest) and the median (typical) of the repetitions. Variants of one group are timed back to back on identical start inputs, buffer address and chain length, in a rotating and reversing order. Tables show the median over processes and, in brackets, the [min, max] over processes.

Completeness check: all expected processes, sections, configurations and samples are present.

### 1. e, d and h

| quantity | typical | typical [min, max] over processes | best observed | best [min, max] over processes | per-round fastest |
|---|---:|---:|---:|---:|---:|
| e: AES forward, one block | 19.5 | [19.5, 19.5] | 19.5 | [19.0, 19.5] | 19.5 |
| d: AES inverse, one block | 19.5 | [19.5, 19.5] | 19.5 | [19.0, 19.5] | 19.5 |
| two independent forward blocks under two keys | 19.5 | [19.5, 19.5] | 19.5 | [19.0, 19.5] | 19.5 |
| two independent inverse blocks under two keys | 19.5 | [19.5, 19.5] | 19.5 | [19.0, 19.5] | 19.5 |
| Keccak-f[1600] | 686.0 | [676.7, 694.4] | 673.4 | [657.4, 673.5] | 675.1 |
| h: HMAC-SHA3-256, Animagus frame, empty tail | 1413.7 | [1383.4, 1447.8] | 1374.5 | [1360.8, 1375.3] | 1378.2 |
| h: HMAC-SHA3-256, Animagus frame, 16-byte tail | 1426.2 | [1425.3, 1430.1] | 1387.0 | [1386.7, 1387.5] | 1419.0 |
| h: HMAC-SHA3-256, Animagus frame, 64-byte tail | 1467.6 | [1467.1, 1483.9] | 1410.7 | [1409.7, 1411.7] | 1460.2 |
| h: HMAC-SHA3-256, Animagus frame, 1024-byte tail | 6769.8 | [6762.2, 6836.0] | 6706.0 | [6563.3, 6706.7] | 6732.7 |
| h: HMAC-SHA3-256, Concertina frame, empty tail | 1451.7 | [1417.2, 1454.0] | 1374.8 | [1344.3, 1375.2] | 1414.2 |
| h: HMAC-SHA3-256, Concertina frame, 16-byte tail | 1426.5 | [1426.4, 1426.6] | 1385.8 | [1352.3, 1386.2] | 1422.1 |
| h: HMAC-SHA3-256, Concertina frame, 64-byte tail | 1476.1 | [1469.2, 1484.0] | 1426.7 | [1395.5, 1426.7] | 1465.0 |
| h: HMAC-SHA3-256, Concertina frame, 1024-byte tail | 6771.2 | [6761.7, 6779.3] | 6711.3 | [6570.7, 6712.7] | 6740.3 |
| h: Animagus repository's own hmac_sha3_256_core_v2, empty tail | 3055.8 | [3054.9, 3059.1] | 3015.6 | [2971.8, 3015.8] | 3036.0 |
| h: Animagus repository's own hmac_sha3_256_core_v2, 16-byte tail | 3083.7 | [3080.8, 3087.1] | 3036.6 | [2971.6, 3044.8] | 3061.7 |
| h: Animagus repository's own hmac_sha3_256_core_v2, 1024-byte tail | 11963.8 | [11954.8, 11964.8] | 11863.3 | [11601.3, 11864.0] | 11905.3 |

best-observed values: d/e = 1.000 [1.000, 1.000]; h(16-byte tail)/e = 71 [71, 73]; 2e/(2h+5e) = 1.36 %.

Per-round spread of the micro measurements inside one process (typical value of the fastest 10 percent, the median and the slowest 10 percent of the rounds, median over processes):

| quantity | fastest decile of rounds | median round | slowest decile of rounds |
|---|---:|---:|---:|
| Keccak-f[1600] | 676.0 | 686.2 | 1000.9 |
| h: HMAC-SHA3-256, Animagus frame, empty tail | 1380.3 | 1413.8 | 2104.2 |
| h: HMAC-SHA3-256, Animagus frame, 16-byte tail | 1393.6 | 1426.7 | 2108.4 |
| h: HMAC-SHA3-256, Concertina frame, 16-byte tail | 1393.8 | 1426.7 | 2124.2 |

### 2. Latency model against measurement (typical; h, e, d and the record latency with the same statistic)

Each process is compared with its own micro measurements (h, e, d from the same run number). Model terms: two complete HMACs in sequence, AES layers on the critical path, independent AES calls in one layer overlap, no overlap between AES and Keccak work. Layers on the critical path: Concertina 4 (32 bytes) and 5 (48 bytes, the CTR layer follows the four Feistel layers); Animagus scheduled 3 at both lengths (at 48 bytes the final head pair and the CTR layer are independent and issued together); Animagus in the repository order 3 at 32 bytes and 4 at 48 bytes (the final head pair follows the output hash, so the model leaves it exposed).

| bytes | design | direction | model | predicted | measured | measured - predicted | error |
|---:|---|---|---|---:|---:|---:|---:|
| 32 | Concertina | enc | 2h + 4e | 2982 | 2965 | -21 [-23, 57] | -0.7 % [-0.8, +2.0] |
| 32 | Concertina | dec | 2h + 4e | 2982 | 2963 | -24 [-31, 57] | -0.8 % [-1.1, +1.9] |
| 32 | Animagus | enc | 2h + 3e | 2886 | 2931 | 30 [-16, 106] | +1.0 % [-0.5, +3.7] |
| 32 | Animagus | dec | 2h + 2d + e | 2886 | 2935 | 21 [-17, 110] | +0.7 % [-0.6, +3.9] |
| 32 | Animagus, repository order | enc | 2h + 3e | 2886 | 2933 | 27 [-17, 108] | +0.9 % [-0.6, +3.8] |
| 32 | Animagus, repository order | dec | 2h + 2d + e | 2886 | 2933 | 8 [-21, 109] | +0.3 % [-0.7, +3.9] |
| 48 | Concertina | enc | 2h + 5e | 2951 | 2962 | 11 [10, 12] | +0.4 % [+0.3, +0.4] |
| 48 | Concertina | dec | 2h + 5e | 2951 | 2968 | 17 [10, 28] | +0.6 % [+0.3, +1.0] |
| 48 | Animagus | enc | 2h + 3e | 2911 | 2920 | 9 [6, 9] | +0.3 % [+0.2, +0.3] |
| 48 | Animagus | dec | 2h + d + 2e | 2911 | 2934 | 25 [11, 99] | +0.9 % [+0.4, +3.4] |
| 48 | Animagus, repository order | enc | 2h + 4e | 2930 | 2924 | -7 [-13, -6] | -0.2 % [-0.5, -0.2] |
| 48 | Animagus, repository order | dec | 2h + 2d + 2e | 2930 | 2929 | 1 [-7, 85] | +0.0 % [-0.2, +2.9] |

### 2b. Latency model against measurement (best observed; h, e, d and the record latency with the same statistic)

Each process is compared with its own micro measurements (h, e, d from the same run number). Model terms: two complete HMACs in sequence, AES layers on the critical path, independent AES calls in one layer overlap, no overlap between AES and Keccak work. Layers on the critical path: Concertina 4 (32 bytes) and 5 (48 bytes, the CTR layer follows the four Feistel layers); Animagus scheduled 3 at both lengths (at 48 bytes the final head pair and the CTR layer are independent and issued together); Animagus in the repository order 3 at 32 bytes and 4 at 48 bytes (the final head pair follows the output hash, so the model leaves it exposed).

| bytes | design | direction | model | predicted | measured | measured - predicted | error |
|---:|---|---|---|---:|---:|---:|---:|
| 32 | Concertina | enc | 2h + 4e | 2828 | 2850 | 22 [-44, 85] | +0.8 % [-1.6, +3.1] |
| 32 | Concertina | dec | 2h + 4e | 2828 | 2851 | 22 [17, 23] | +0.8 % [+0.6, +0.8] |
| 32 | Animagus | enc | 2h + 3e | 2808 | 2817 | 8 [-51, 41] | +0.3 % [-1.8, +1.5] |
| 32 | Animagus | dec | 2h + 2d + e | 2808 | 2820 | 11 [-21, 16] | +0.4 % [-0.7, +0.6] |
| 32 | Animagus, repository order | enc | 2h + 3e | 2808 | 2809 | 0 [-66, 31] | +0.0 % [-2.4, +1.1] |
| 32 | Animagus, repository order | dec | 2h + 2d + e | 2808 | 2805 | -2 [-35, -1] | -0.1 % [-1.3, -0.0] |
| 48 | Concertina | enc | 2h + 5e | 2869 | 2878 | 9 [-55, 80] | +0.3 % [-1.9, +2.9] |
| 48 | Concertina | dec | 2h + 5e | 2869 | 2881 | 12 [11, 79] | +0.4 % [+0.4, +2.8] |
| 48 | Animagus | enc | 2h + 3e | 2833 | 2839 | 6 [-53, 9] | +0.2 % [-1.9, +0.3] |
| 48 | Animagus | dec | 2h + d + 2e | 2833 | 2843 | 11 [10, 12] | +0.4 % [+0.4, +0.4] |
| 48 | Animagus, repository order | enc | 2h + 4e | 2852 | 2843 | -10 [-74, -5] | -0.4 % [-2.6, -0.2] |
| 48 | Animagus, repository order | dec | 2h + 2d + 2e | 2852 | 2846 | -8 [-11, -4] | -0.3 % [-0.4, -0.1] |

### 2c. Predicted and measured differences

Predicted from the best-observed micro values with the layer counts of table 2. conc - anim_sched: 2e (encryption) and 3e - d (decryption) at 48 bytes, e and 3e - 2d at 32 bytes. anim_repo - anim_sched: the model gives e (encryption) and d (decryption) at 48 bytes, where the scheduled order hides the final head pair behind the CTR layer, and 0 at 32 bytes, where there is no CTR layer. A measured value below the prediction means that the hardware hides part of the exposed layer without the reordering.

| bytes | op | difference | predicted | measured, typical | measured, fastest |
|---:|---|---|---:|---:|---:|
| 32 | enc | anim_repo - anim_sched | 0 | -9 [-13, -7] | -11 [-15, -10] |
| 32 | enc | conc - anim_sched | 20 | 30 [25, 32] | 30 [29, 30] |
| 32 | dec | anim_repo - anim_sched | 0 | -10 [-15, -9] | -11 [-16, -11] |
| 32 | dec | conc - anim_sched | 20 | 27 [20, 30] | 29 [28, 30] |
| 48 | enc | anim_repo - anim_sched | 20 | 4 [2, 5] | 3 [3, 4] |
| 48 | enc | conc - anim_sched | 39 | 42 [36, 42] | 38 [38, 38] |
| 48 | dec | anim_repo - anim_sched | 20 | 1 [-1, 2] | 2 [0, 3] |
| 48 | dec | conc - anim_sched | 39 | 37 [35, 38] | 37 [37, 37] |

### 3. Single-record latency (record i+1 takes record i's output as input and as tweak), typical cycles

Encryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2965 | 2933 | 2931 | 108 | 560 | 7632 |
| 48 | 2962 | 2924 | 2920 | 117 | 884 | 7749 |
| 64 | 2972 | 2940 | 2936 | 126 | 1211 | 7857 |
| 128 | 3080 | 3042 | 3039 | 144 | 2512 | 8244 |
| 256 | 4615 | 4581 | 4580 | 206 | 5135 | 10980 |
| 512 | 7683 | 7645 | 7645 | 330 | 10362 | 16501 |
| 1024 | 13879 | 13847 | 13840 | 583 | 20840 | 27483 |
| 4096 | 49362 | 49283 | 49293 | 2132 | 83570 | 89964 |
| 16384 | 190074 | 189750 | 190229 | 8289 | 334294 | 336201 |

Decryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2963 | 2933 | 2935 | 109 | 561 | 7664 |
| 48 | 2968 | 2929 | 2934 | 117 | 886 | 7801 |
| 64 | 2971 | 2940 | 2943 | 126 | 1210 | 7923 |
| 128 | 3081 | 3045 | 3047 | 144 | 2512 | 8311 |
| 256 | 4624 | 4583 | 4591 | 206 | 5134 | 11076 |
| 512 | 7689 | 7653 | 7650 | 330 | 10367 | 16500 |
| 1024 | 13915 | 13880 | 13878 | 584 | 20846 | 27514 |
| 4096 | 49400 | 49340 | 49327 | 2132 | 83575 | 89970 |
| 16384 | 189700 | 190012 | 190260 | 8294 | 334321 | 336385 |

Best-observed latency (minimum over all rounds of the per-round fastest timing, cycles), same layout:

Encryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2850 | 2809 | 2817 | 108 | 557 | 7531 |
| 48 | 2878 | 2843 | 2839 | 113 | 862 | 7442 |
| 64 | 2830 | 2791 | 2790 | 122 | 1200 | 7573 |
| 128 | 2994 | 2959 | 2957 | 143 | 2502 | 8123 |
| 256 | 4520 | 4489 | 4486 | 201 | 5008 | 10607 |
| 512 | 7419 | 7382 | 7386 | 324 | 10248 | 16239 |
| 1024 | 13735 | 13685 | 13675 | 568 | 20752 | 26556 |
| 4096 | 48908 | 48894 | 48900 | 2065 | 81320 | 87100 |
| 16384 | 186912 | 186776 | 186692 | 8050 | 323384 | 326206 |

Decryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2851 | 2805 | 2820 | 109 | 557 | 7545 |
| 48 | 2881 | 2846 | 2843 | 116 | 882 | 7641 |
| 64 | 2891 | 2858 | 2856 | 125 | 1198 | 7743 |
| 128 | 2995 | 2960 | 2958 | 135 | 2452 | 7872 |
| 256 | 4483 | 4455 | 4447 | 200 | 5114 | 10893 |
| 512 | 7581 | 7546 | 7546 | 325 | 10320 | 16260 |
| 1024 | 13709 | 13677 | 13679 | 568 | 20329 | 26604 |
| 4096 | 48898 | 48852 | 48864 | 2115 | 83028 | 89294 |
| 16384 | 182588 | 182570 | 182528 | 8118 | 330112 | 334036 |

### 3a. Gains (positive = anim_sched faster), paired inside each round

conc - anim_sched is the end-to-end difference; anim_repo - anim_sched is the effect of issuing the last two head AES calls before CTR and the output hash. Percentages are relative to the first variant in the same round. Cycles and percent: median over processes [min, max over processes].

| op | bytes | conc - anim_sched | % of conc | anim_repo - anim_sched | % of anim_repo | conc - anim_repo | % of conc |
|---|---:|---:|---:|---:|---:|---:|---:|
| enc | 32 | 30 [25, 32] | 0.97 [0.79, 1.08] | -9 [-13, -7] | -0.28 [-0.42, -0.20] | 37 [36, 40] | 1.25 [1.19, 1.34] |
| enc | 48 | 42 [36, 42] | 1.39 [1.19, 1.41] | 4 [2, 5] | 0.14 [0.04, 0.15] | 37 [35, 37] | 1.23 [1.15, 1.24] |
| enc | 64 | 36 [34, 36] | 1.19 [1.08, 1.22] | 4 [1, 4] | 0.13 [0.04, 0.14] | 32 [32, 32] | 1.07 [1.06, 1.07] |
| enc | 128 | 40 [38, 41] | 1.24 [1.20, 1.29] | 3 [3, 4] | 0.10 [0.10, 0.12] | 37 [36, 37] | 1.16 [1.10, 1.18] |
| enc | 256 | 35 [34, 36] | 0.75 [0.73, 0.78] | -0 [-0, 0] | -0.00 [-0.01, 0.00] | 36 [36, 37] | 0.77 [0.75, 0.78] |
| enc | 512 | 41 [38, 41] | 0.51 [0.50, 0.53] | 1 [-1, 3] | 0.02 [-0.02, 0.03] | 40 [39, 40] | 0.51 [0.50, 0.52] |
| enc | 1024 | 43 [43, 45] | 0.31 [0.31, 0.33] | -2 [-3, 1] | -0.01 [-0.02, 0.00] | 46 [42, 47] | 0.33 [0.30, 0.34] |
| enc | 4096 | 74 [42, 108] | 0.15 [0.08, 0.21] | -12 [-12, -10] | -0.02 [-0.03, -0.02] | 75 [56, 92] | 0.15 [0.11, 0.19] |
| enc | 16384 | 325 [184, 426] | 0.17 [0.10, 0.22] | 38 [26, 46] | 0.02 [0.01, 0.02] | 186 [40, 266] | 0.10 [0.02, 0.14] |
| dec | 32 | 27 [20, 30] | 0.85 [0.64, 1.03] | -10 [-15, -9] | -0.36 [-0.40, -0.28] | 38 [37, 42] | 1.26 [1.07, 1.38] |
| dec | 48 | 37 [35, 38] | 1.22 [1.10, 1.24] | 1 [-1, 2] | 0.05 [-0.05, 0.06] | 36 [36, 37] | 1.19 [1.17, 1.23] |
| dec | 64 | 32 [31, 34] | 1.09 [1.00, 1.12] | -0 [-1, 0] | -0.01 [-0.03, 0.01] | 32 [32, 34] | 1.08 [1.06, 1.15] |
| dec | 128 | 36 [35, 37] | 1.14 [1.12, 1.19] | -0 [-2, 0] | -0.00 [-0.05, 0.01] | 36 [36, 37] | 1.16 [1.12, 1.18] |
| dec | 256 | 34 [32, 36] | 0.71 [0.66, 0.77] | -2 [-4, -1] | -0.05 [-0.09, -0.03] | 37 [37, 38] | 0.80 [0.78, 0.82] |
| dec | 512 | 40 [38, 41] | 0.50 [0.49, 0.50] | -0 [-1, 1] | -0.00 [-0.02, 0.02] | 40 [37, 40] | 0.49 [0.48, 0.51] |
| dec | 1024 | 45 [42, 46] | 0.32 [0.30, 0.32] | 1 [0, 4] | 0.01 [0.00, 0.03] | 44 [43, 48] | 0.31 [0.31, 0.35] |
| dec | 4096 | 60 [51, 60] | 0.12 [0.10, 0.12] | 1 [-4, 8] | 0.00 [-0.01, 0.02] | 62 [56, 70] | 0.13 [0.11, 0.14] |
| dec | 16384 | 308 [230, 360] | 0.15 [0.12, 0.19] | 61 [19, 98] | 0.03 [0.01, 0.05] | 350 [154, 429] | 0.19 [0.08, 0.21] |

### 3b. Typical against fastest trials

Same paired differences with the per-round minimum instead of the per-round median. The last column says whether the sign (which variant is ahead) is the same for both statistics in every process.

| op | bytes | difference | typical | fastest | same ordering |
|---|---:|---|---:|---:|---|
| enc | 32 | conc - anim_sched | 30 [25, 32] | 30 [29, 30] | yes |
| enc | 32 | anim_repo - anim_sched | -9 [-13, -7] | -11 [-15, -10] | yes |
| enc | 48 | conc - anim_sched | 42 [36, 42] | 38 [38, 38] | yes |
| enc | 48 | anim_repo - anim_sched | 4 [2, 5] | 3 [3, 4] | yes |
| enc | 64 | conc - anim_sched | 36 [34, 36] | 34 [34, 34] | yes |
| enc | 64 | anim_repo - anim_sched | 4 [1, 4] | 2 [2, 3] | yes |
| enc | 128 | conc - anim_sched | 40 [38, 41] | 37 [36, 37] | yes |
| enc | 128 | anim_repo - anim_sched | 3 [3, 4] | 3 [2, 4] | yes |
| enc | 256 | conc - anim_sched | 35 [34, 36] | 32 [30, 32] | yes |
| enc | 256 | anim_repo - anim_sched | -0 [-0, 0] | -2 [-2, -0] | NO |
| enc | 512 | conc - anim_sched | 41 [38, 41] | 37 [36, 37] | yes |
| enc | 512 | anim_repo - anim_sched | 1 [-1, 3] | 2 [1, 3] | NO |
| enc | 1024 | conc - anim_sched | 43 [43, 45] | 44 [43, 48] | yes |
| enc | 1024 | anim_repo - anim_sched | -2 [-3, 1] | 1 [-0, 1] | NO |
| enc | 4096 | conc - anim_sched | 74 [42, 108] | 36 [23, 51] | yes |
| enc | 4096 | anim_repo - anim_sched | -12 [-12, -10] | -5 [-12, 2] | NO |
| enc | 16384 | conc - anim_sched | 325 [184, 426] | -32 [-37, -10] | NO |
| enc | 16384 | anim_repo - anim_sched | 38 [26, 46] | -119 [-142, -94] | NO |
| dec | 32 | conc - anim_sched | 27 [20, 30] | 29 [28, 30] | yes |
| dec | 32 | anim_repo - anim_sched | -10 [-15, -9] | -11 [-16, -11] | yes |
| dec | 48 | conc - anim_sched | 37 [35, 38] | 37 [37, 37] | yes |
| dec | 48 | anim_repo - anim_sched | 1 [-1, 2] | 2 [0, 3] | NO |
| dec | 64 | conc - anim_sched | 32 [31, 34] | 33 [33, 34] | yes |
| dec | 64 | anim_repo - anim_sched | -0 [-1, 0] | 1 [1, 2] | NO |
| dec | 128 | conc - anim_sched | 36 [35, 37] | 37 [37, 37] | yes |
| dec | 128 | anim_repo - anim_sched | -0 [-2, 0] | 1 [1, 2] | NO |
| dec | 256 | conc - anim_sched | 34 [32, 36] | 34 [32, 34] | yes |
| dec | 256 | anim_repo - anim_sched | -2 [-4, -1] | -2 [-3, -1] | yes |
| dec | 512 | conc - anim_sched | 40 [38, 41] | 38 [37, 38] | yes |
| dec | 512 | anim_repo - anim_sched | -0 [-1, 1] | 0 [-1, 3] | NO |
| dec | 1024 | conc - anim_sched | 45 [42, 46] | 44 [40, 48] | yes |
| dec | 1024 | anim_repo - anim_sched | 1 [0, 4] | -1 [-3, -0] | NO |
| dec | 4096 | conc - anim_sched | 60 [51, 60] | 29 [27, 32] | yes |
| dec | 4096 | anim_repo - anim_sched | 1 [-4, 8] | -12 [-12, -1] | NO |
| dec | 16384 | conc - anim_sched | 308 [230, 360] | -15 [-18, 23] | NO |
| dec | 16384 | anim_repo - anim_sched | 61 [19, 98] | -108 [-118, -99] | NO |

### 3c. Is the HCTR2 comparison fair to HCTR2? (reference over shared AES against the reference as published)

Difference = shared minus published, paired inside each round (cycles, median over processes [min, max]).

| op | bytes | ref, shared AES | ref, as published | difference | % of shared | HCTR2 tuned (own POLYVAL) |
|---|---:|---:|---:|---:|---:|---:|
| enc | 32 | 108 | 111 | -2 [-2, -2] | -2.1 [-2.1, -2.0] | 104 |
| enc | 48 | 117 | 118 | -1 [-1, -1] | -0.6 [-0.7, -0.5] | 128 |
| enc | 64 | 126 | 126 | 0 [0, 1] | 0.3 [0.3, 0.7] | 147 |
| enc | 128 | 144 | 147 | -3 [-3, -3] | -2.0 [-2.1, -1.9] | 240 |
| enc | 256 | 206 | 197 | 10 [10, 11] | 4.8 [4.8, 5.2] | 316 |
| enc | 512 | 330 | 316 | 16 [15, 16] | 4.5 [4.5, 4.6] | 447 |
| enc | 1024 | 583 | 574 | 9 [9, 9] | 1.5 [1.5, 1.5] | 698 |
| enc | 4096 | 2132 | 2130 | 1 [1, 3] | 0.1 [0.0, 0.1] | 2233 |
| enc | 16384 | 8289 | 8361 | -73 [-77, -33] | -0.9 [-0.9, -0.4] | 8370 |
| dec | 32 | 109 | 110 | -1 [-1, -1] | -1.2 [-1.2, -1.2] | 104 |
| dec | 48 | 117 | 118 | -1 [-1, -0] | -0.6 [-0.6, -0.3] | 129 |
| dec | 64 | 126 | 126 | -0 [-0, 0] | -0.1 [-0.1, 0.2] | 147 |
| dec | 128 | 144 | 146 | -2 [-2, -2] | -1.3 [-1.3, -1.2] | 240 |
| dec | 256 | 206 | 196 | 11 [11, 13] | 5.3 [5.3, 6.0] | 316 |
| dec | 512 | 330 | 316 | 14 [14, 15] | 4.3 [4.3, 4.3] | 447 |
| dec | 1024 | 584 | 574 | 10 [10, 10] | 1.7 [1.7, 1.8] | 699 |
| dec | 4096 | 2132 | 2130 | 2 [1, 2] | 0.1 [0.0, 0.1] | 2233 |
| dec | 16384 | 8294 | 8332 | -41 [-48, 2] | -0.5 [-0.6, 0.0] | 8373 |

### 3d. How often is the paired difference positive?

Per round the difference of the per-round medians of two variants; all rounds of all processes pooled. share > 0 is the fraction of rounds in which the first variant is slower; p25 and p75 are the quartiles of the pooled differences. A difference is called resolved in the text when it has the same sign in at least 80 percent of the rounds (share > 0 of at least 0.80, or at most 0.20).

| op | bytes | conc - anim_sched: median | p25 | p75 | share > 0 | anim_repo - anim_sched: median | p25 | p75 | share > 0 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| enc | 32 | 29 | 8 | 50 | 0.81 | -8 | -13 | 2 | 0.29 |
| enc | 48 | 40 | 32 | 45 | 0.92 | 4 | 0 | 7 | 0.76 |
| enc | 64 | 36 | 27 | 39 | 0.93 | 3 | -1 | 7 | 0.73 |
| enc | 128 | 40 | 34 | 44 | 0.91 | 3 | 0 | 6 | 0.77 |
| enc | 256 | 35 | 30 | 43 | 0.92 | -0 | -5 | 5 | 0.48 |
| enc | 512 | 40 | 32 | 51 | 0.94 | 1 | -7 | 7 | 0.52 |
| enc | 1024 | 44 | 29 | 63 | 0.88 | -1 | -14 | 11 | 0.46 |
| enc | 4096 | 72 | 13 | 155 | 0.79 | -12 | -53 | 33 | 0.42 |
| enc | 16384 | 291 | -437 | 1094 | 0.67 | 44 | -630 | 640 | 0.54 |
| dec | 32 | 27 | 9 | 46 | 0.80 | -11 | -18 | -3 | 0.19 |
| dec | 48 | 36 | 24 | 43 | 0.86 | 1 | -5 | 6 | 0.56 |
| dec | 64 | 33 | 25 | 38 | 0.92 | -0 | -6 | 3 | 0.49 |
| dec | 128 | 36 | 28 | 42 | 0.91 | -1 | -7 | 5 | 0.48 |
| dec | 256 | 34 | 27 | 44 | 0.92 | -3 | -10 | 4 | 0.35 |
| dec | 512 | 40 | 30 | 50 | 0.89 | 0 | -8 | 7 | 0.51 |
| dec | 1024 | 45 | 32 | 74 | 0.88 | 2 | -13 | 16 | 0.54 |
| dec | 4096 | 58 | 3 | 135 | 0.75 | 3 | -46 | 40 | 0.52 |
| dec | 16384 | 305 | -456 | 1226 | 0.67 | 62 | -826 | 637 | 0.59 |

### 4. Hash-cost probes (modified code paths, not conformant)

These are timing probes on modified code, not HMAC-SHA3-256 and not KMAC256. Probe 1 drops the outer permutation of the HMAC and keeps the inner one (one Keccak-f for tails up to 118 bytes, that is records up to 150 bytes, and two at 256 bytes); probe 2 drops every permutation but keeps the framing, the absorption and all other code, so the AES work and the remaining overhead are what is left. Gains are conc - anim_sched, paired inside each round.

| op | bytes | Keccak-f per hash | Concertina | Animagus scheduled | conc - anim_sched | % of conc | anim_repo - anim_sched |
|---|---:|---|---:|---:|---:|---:|---:|
| enc | 32 | 2 (HMAC, as specified) | 2965 | 2931 | 30 [25, 32] | 1.0 [0.8, 1.1] | -9 [-13, -7] |
| enc | 32 | 1 (probe 1) | 1542 | 1504 | 31 [30, 34] | 2.1 [1.8, 2.2] | -7 [-11, -7] |
| enc | 32 | 0 (probe 2) | 162 | 140 | 22 [21, 24] | 13.5 [12.8, 14.7] | -18 [-24, -16] |
| enc | 48 | 2 (HMAC, as specified) | 2962 | 2920 | 42 [36, 42] | 1.4 [1.2, 1.4] | 4 [2, 5] |
| enc | 48 | 1 (probe 1) | 1532 | 1494 | 39 [37, 40] | 2.6 [2.4, 2.6] | 5 [3, 5] |
| enc | 48 | 0 (probe 2) | 187 | 155 | 31 [27, 31] | 16.7 [14.2, 16.9] | -4 [-9, -1] |
| enc | 64 | 2 (HMAC, as specified) | 2972 | 2936 | 36 [34, 36] | 1.2 [1.1, 1.2] | 4 [1, 4] |
| enc | 64 | 1 (probe 1) | 1542 | 1512 | 32 [32, 33] | 2.0 [1.9, 2.1] | 5 [4, 5] |
| enc | 64 | 0 (probe 2) | 189 | 157 | 31 [29, 31] | 16.2 [15.7, 16.7] | -4 [-7, -3] |
| enc | 256 | 3 (HMAC, as specified) | 4615 | 4580 | 35 [34, 36] | 0.7 [0.7, 0.8] | -0 [-0, 0] |
| enc | 256 | 2 (probe 1) | 3236 | 3208 | 33 [33, 34] | 1.0 [1.0, 1.0] | -1 [-1, 1] |
| enc | 256 | 0 (probe 2) | 508 | 473 | 36 [35, 37] | 6.8 [6.8, 7.1] | 3 [3, 5] |
| dec | 32 | 2 (HMAC, as specified) | 2963 | 2935 | 27 [20, 30] | 0.9 [0.6, 1.0] | -10 [-15, -9] |
| dec | 32 | 1 (probe 1) | 1545 | 1507 | 32 [31, 34] | 2.1 [1.9, 2.3] | -10 [-10, -8] |
| dec | 32 | 0 (probe 2) | 163 | 140 | 23 [23, 25] | 14.0 [13.7, 15.1] | -19 [-23, -17] |
| dec | 48 | 2 (HMAC, as specified) | 2968 | 2934 | 37 [35, 38] | 1.2 [1.1, 1.2] | 1 [-1, 2] |
| dec | 48 | 1 (probe 1) | 1534 | 1496 | 41 [38, 43] | 2.7 [2.4, 2.7] | 5 [3, 5] |
| dec | 48 | 0 (probe 2) | 192 | 155 | 36 [33, 37] | 18.8 [16.8, 19.1] | -4 [-9, -2] |
| dec | 64 | 2 (HMAC, as specified) | 2971 | 2943 | 32 [31, 34] | 1.1 [1.0, 1.1] | -0 [-1, 0] |
| dec | 64 | 1 (probe 1) | 1546 | 1516 | 33 [31, 34] | 2.1 [2.0, 2.2] | 3 [3, 4] |
| dec | 64 | 0 (probe 2) | 191 | 157 | 33 [33, 34] | 17.4 [17.1, 17.8] | -4 [-6, -3] |
| dec | 256 | 3 (HMAC, as specified) | 4624 | 4591 | 34 [32, 36] | 0.7 [0.7, 0.8] | -2 [-4, -1] |
| dec | 256 | 2 (probe 1) | 3220 | 3191 | 35 [33, 36] | 1.1 [1.0, 1.1] | -2 [-2, -0] |
| dec | 256 | 0 (probe 2) | 506 | 471 | 35 [34, 35] | 6.8 [6.8, 6.9] | 3 [2, 3] |

### 5. Ratio of Animagus (scheduled) to HCTR2 variants, latency, typical, ratio of the per-process values

| op | bytes | anim_sched / HCTR2 ref (CLMUL) | anim_sched / HCTR2 ref (generic POLYVAL) | anim_sched / HCTR2 tuned (64-bit multiplication POLYVAL) | conc / HCTR2 ref (CLMUL) |
|---|---:|---:|---:|---:|---:|
| enc | 32 | 27.1 [26.9, 27.1] | 5.23 [5.10, 5.28] | 7.16 [7.11, 7.17] | 27.4 [27.3, 27.4] |
| enc | 48 | 24.9 [24.9, 24.9] | 3.30 [3.22, 3.33] | 4.77 [4.77, 4.79] | 25.3 [25.2, 25.3] |
| enc | 64 | 23.3 [23.3, 23.3] | 2.42 [2.36, 2.45] | 3.60 [3.60, 3.60] | 23.6 [23.5, 23.6] |
| enc | 128 | 21.1 [21.1, 21.2] | 1.21 [1.18, 1.23] | 1.85 [1.85, 1.86] | 21.4 [21.4, 21.4] |
| enc | 256 | 22.2 [22.1, 22.2] | 0.89 [0.87, 0.90] | 1.39 [1.39, 1.39] | 22.4 [22.3, 22.4] |
| enc | 512 | 23.1 [23.1, 23.1] | 0.74 [0.72, 0.75] | 1.16 [1.16, 1.17] | 23.3 [23.2, 23.3] |
| enc | 1024 | 23.8 [23.7, 24.0] | 0.66 [0.64, 0.68] | 1.05 [1.05, 1.06] | 23.8 [23.8, 24.0] |
| enc | 4096 | 23.1 [23.1, 23.1] | 0.59 [0.57, 0.59] | 0.93 [0.93, 0.93] | 23.2 [23.1, 23.3] |
| enc | 16384 | 23.0 [22.8, 23.0] | 0.57 [0.55, 0.57] | 0.90 [0.89, 0.90] | 22.9 [22.9, 22.9] |
| dec | 32 | 26.9 [26.7, 26.9] | 5.24 [5.08, 5.28] | 7.16 [7.09, 7.17] | 27.2 [27.0, 27.2] |
| dec | 48 | 25.1 [25.0, 25.8] | 3.31 [3.22, 3.43] | 4.80 [4.78, 4.94] | 25.4 [25.3, 25.4] |
| dec | 64 | 23.3 [23.3, 23.3] | 2.43 [2.37, 2.45] | 3.61 [3.60, 3.61] | 23.5 [23.5, 23.6] |
| dec | 128 | 21.2 [21.2, 21.3] | 1.21 [1.18, 1.23] | 1.85 [1.85, 1.86] | 21.4 [21.4, 21.4] |
| dec | 256 | 22.2 [22.1, 22.2] | 0.89 [0.87, 0.90] | 1.39 [1.39, 1.39] | 22.4 [22.2, 22.4] |
| dec | 512 | 23.2 [23.2, 23.2] | 0.74 [0.72, 0.74] | 1.16 [1.16, 1.16] | 23.3 [23.3, 23.3] |
| dec | 1024 | 23.8 [23.7, 23.9] | 0.67 [0.64, 0.67] | 1.05 [1.05, 1.06] | 23.8 [23.8, 24.0] |
| dec | 4096 | 23.1 [23.1, 23.2] | 0.59 [0.57, 0.60] | 0.93 [0.93, 0.93] | 23.2 [23.2, 23.2] |
| dec | 16384 | 22.9 [22.8, 23.1] | 0.57 [0.55, 0.58] | 0.90 [0.89, 0.90] | 22.9 [22.8, 23.0] |

Latency at 16 KiB, typical cycles, per process (to see whether the order of the modes is stable):

| op | process | anim_sched | conc | HCTR2 ref generic | HCTR2 tuned 64-bit mult. | HCTR2 ref CLMUL |
|---|---:|---:|---:|---:|---:|---:|
| enc | 1 | 190536 | 190119 | 332022 | 212306 | 8289 |
| enc | 2 | 190229 | 190074 | 334294 | 211965 | 8286 |
| enc | 3 | 189120 | 189697 | 344188 | 212064 | 8289 |
| dec | 1 | 191769 | 190456 | 332044 | 212344 | 8294 |
| dec | 2 | 190260 | 189700 | 334321 | 212124 | 8333 |
| dec | 3 | 189504 | 189499 | 344207 | 212112 | 8283 |

### 6. Throughput, independent records (typical cycles per byte)

Encryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | HCTR2 64-bit mult. POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 32 | 92.68 | 91.48 | 91.53 | 2.18 | 16.86 | 12.50 | 239.20 |
| 48 | 61.68 | 60.94 | 60.89 | 1.61 | 17.99 | 12.54 | 161.48 |
| 64 | 46.41 | 45.92 | 45.89 | 1.34 | 18.62 | 12.61 | 122.98 |
| 128 | 24.05 | 23.79 | 23.77 | 0.99 | 19.57 | 12.78 | 64.50 |
| 256 | 18.05 | 17.90 | 17.91 | 0.76 | 20.07 | 12.85 | 42.94 |
| 512 | 15.05 | 14.98 | 14.97 | 0.63 | 20.25 | 12.84 | 32.16 |
| 1024 | 13.59 | 13.54 | 13.54 | 0.56 | 20.37 | 12.86 | 26.69 |
| 4096 | 12.04 | 12.03 | 12.03 | 0.52 | 20.41 | 12.91 | 21.96 |
| 16384 | 11.57 | 11.61 | 11.61 | 0.51 | 20.41 | 12.95 | 20.53 |

Decryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | HCTR2 64-bit mult. POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 32 | 92.69 | 91.35 | 91.48 | 2.18 | 16.88 | 12.50 | 239.92 |
| 48 | 61.69 | 60.98 | 61.20 | 1.60 | 18.03 | 12.53 | 162.88 |
| 64 | 46.45 | 46.01 | 46.05 | 1.35 | 18.61 | 12.61 | 123.76 |
| 128 | 24.09 | 23.80 | 23.86 | 0.99 | 19.56 | 12.79 | 64.77 |
| 256 | 18.06 | 17.92 | 17.94 | 0.76 | 20.07 | 12.86 | 43.20 |
| 512 | 15.03 | 14.95 | 14.96 | 0.63 | 20.25 | 12.85 | 32.34 |
| 1024 | 13.58 | 13.54 | 13.54 | 0.56 | 20.37 | 12.88 | 26.89 |
| 4096 | 12.06 | 12.04 | 12.04 | 0.52 | 20.41 | 12.92 | 21.97 |
| 16384 | 11.59 | 11.59 | 11.59 | 0.51 | 20.41 | 12.95 | 20.52 |

Paired throughput difference conc - anim_sched, cycles per byte and percent of conc (median over processes [min, max]):

| op | bytes | conc - anim_sched | % of conc | anim_repo - anim_sched | % of anim_repo |
|---|---:|---:|---:|---:|---:|
| enc | 32 | 0.985 [0.935, 1.010] | 1.07 [0.99, 1.09] | -0.235 [-0.390, -0.235] | -0.26 [-0.40, -0.25] |
| enc | 48 | 0.855 [0.720, 0.870] | 1.36 [1.07, 1.39] | 0.070 [0.020, 0.110] | 0.12 [0.03, 0.17] |
| enc | 64 | 0.555 [0.530, 0.560] | 1.19 [1.12, 1.20] | 0.050 [0.045, 0.050] | 0.11 [0.10, 0.11] |
| enc | 128 | 0.310 [0.295, 0.310] | 1.25 [1.21, 1.29] | 0.030 [0.025, 0.030] | 0.13 [0.10, 0.13] |
| enc | 256 | 0.140 [0.140, 0.140] | 0.78 [0.77, 0.78] | 0.000 [-0.010, 0.000] | 0.00 [-0.06, 0.00] |
| enc | 512 | 0.080 [0.080, 0.080] | 0.52 [0.51, 0.53] | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] |
| enc | 1024 | 0.040 [0.040, 0.040] | 0.30 [0.30, 0.30] | -0.005 [-0.010, 0.000] | -0.04 [-0.07, 0.00] |
| enc | 4096 | 0.010 [0.010, 0.020] | 0.08 [0.08, 0.17] | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] |
| enc | 16384 | 0.020 [0.020, 0.025] | 0.17 [0.17, 0.18] | 0.010 [0.010, 0.010] | 0.09 [0.07, 0.09] |
| dec | 32 | 0.905 [0.710, 1.030] | 0.93 [0.68, 1.10] | -0.330 [-0.340, -0.285] | -0.32 [-0.35, -0.31] |
| dec | 48 | 0.760 [0.670, 0.785] | 1.23 [1.09, 1.28] | 0.015 [-0.050, 0.015] | 0.02 [-0.07, 0.02] |
| dec | 64 | 0.495 [0.470, 0.530] | 1.04 [0.99, 1.11] | 0.000 [0.000, 0.020] | 0.00 [0.00, 0.04] |
| dec | 128 | 0.280 [0.275, 0.280] | 1.12 [1.12, 1.17] | 0.000 [-0.010, 0.010] | 0.00 [-0.04, 0.04] |
| dec | 256 | 0.130 [0.120, 0.140] | 0.70 [0.64, 0.72] | -0.010 [-0.030, -0.005] | -0.06 [-0.17, -0.02] |
| dec | 512 | 0.070 [0.070, 0.080] | 0.47 [0.47, 0.53] | -0.010 [-0.010, -0.010] | -0.07 [-0.07, -0.07] |
| dec | 1024 | 0.040 [0.040, 0.050] | 0.30 [0.30, 0.30] | 0.000 [-0.010, 0.000] | 0.00 [-0.07, 0.00] |
| dec | 4096 | 0.020 [0.010, 0.020] | 0.17 [0.08, 0.17] | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] |
| dec | 16384 | 0.020 [0.010, 0.030] | 0.17 [0.09, 0.26] | 0.010 [0.000, 0.010] | 0.09 [0.00, 0.09] |

Throughput at 16 KiB per process (typical cycles per byte):

| op | process | anim_sched | conc | HCTR2 ref generic | HCTR2 tuned 64-bit mult. | HCTR2 ref CLMUL |
|---|---:|---:|---:|---:|---:|---:|
| enc | 1 | 11.675 | 11.705 | 20.280 | 12.970 | 0.510 |
| enc | 2 | 11.520 | 11.570 | 20.410 | 12.950 | 0.510 |
| enc | 3 | 11.610 | 11.565 | 21.010 | 12.940 | 0.510 |
| dec | 1 | 11.605 | 11.590 | 20.260 | 12.970 | 0.510 |
| dec | 2 | 11.585 | 11.600 | 20.410 | 12.950 | 0.510 |
| dec | 3 | 11.565 | 11.560 | 21.010 | 12.950 | 0.510 |

### 7. Key setup

| design | cycles | microseconds |
|---|---:|---:|
| Animagus (harness, repository KDF) | 20616 [20589, 20832] | 9.0 |
| Concertina (x86 port) | 23536 [23415, 23749] | 10.2 |
| HCTR2 tuned (AES-NI key schedule) | 306 [305, 306] | 0.1 |
| HCTR2 reference over shared AES (its own key setup) | 333 [332, 334] | 0.1 |
| HCTR2 reference as published | 358 [357, 358] | 0.2 |
| Animagus library animagus_init | 22245 [22143, 22290] | 9.7 |

### 8. 48-byte experiment, raw repetitions (real HMAC, ready key, direct 16-byte tweak)

All 6000 timings per variant and process are kept in repetition order. Repetition b of one round was timed for the three variants one after the other (rotating and reversing order), on the same start inputs and buffer address, so the timings with the same b and round form a triple measured within about 100 microseconds.

Pooled timings of all rounds and processes (cycles per record):

| op | variant | repetitions | median | p10 | p90 | minimum |
|---|---|---:|---:|---:|---:|---:|
| enc | anim_repo | 18000 | 2928 | 2855 | 5011 | 2778 |
| enc | anim_sched | 18000 | 2927 | 2852 | 4999 | 2779 |
| enc | conc | 18000 | 2966 | 2890 | 5037 | 2815 |
| dec | anim_repo | 18000 | 2957 | 2858 | 5379 | 2842 |
| dec | anim_sched | 18000 | 2953 | 2858 | 5388 | 2842 |
| dec | conc | 18000 | 2974 | 2893 | 5393 | 2879 |

Differences within a triple (first minus second variant, positive = second variant faster), pooled over all triples: median, 25th and 75th percentile, share of triples with a positive difference; and the median of each process's triples, median [min, max] over processes.

| op | difference | triples | median | p25 | p75 | positive share | per-process median [min, max] |
|---|---|---:|---:|---:|---:|---:|---:|
| enc | conc - anim_sched | 18000 | 40 | 24 | 50 | 81 % | 41 [38, 41] |
| enc | anim_repo - anim_sched | 18000 | 5 | -2 | 19 | 69 % | 5 [3, 5] |
| enc | conc - anim_repo | 18000 | 35 | 19 | 45 | 80 % | 35 [34, 36] |
| dec | conc - anim_sched | 18000 | 37 | 15 | 50 | 79 % | 38 [35, 38] |
| dec | anim_repo - anim_sched | 18000 | 3 | -8 | 18 | 59 % | 3 [2, 4] |
| dec | conc - anim_repo | 18000 | 35 | 14 | 47 | 78 % | 35 [34, 35] |

