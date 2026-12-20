## AES-256

Machine: Intel(R) Xeon(R) Processor @ 2.30GHz, kernel 6.18.44-fc-v1098, hypervisor flag set, 2 CPUs online, gcc 13.3.0. TSC 2.30 GHz (1 cycle = 0.435 ns). CPU pinning: verified in every process (affinity mask of one CPU, sched_getcpu equal to it at start); CPU 1.

5 processes x 100 rounds. In every round each configuration is timed 60 times; per round we keep the minimum (fastest) and the median (typical) of the repetitions. Variants of one group are timed back to back on identical start inputs, buffer address and chain length, in a rotating and reversing order. Tables show the median over processes and, in brackets, the [min, max] over processes.

Completeness check: all expected processes, sections, configurations and samples are present.

### 1. e, d and h

| quantity | typical | typical [min, max] over processes | best observed | best [min, max] over processes | per-round fastest |
|---|---:|---:|---:|---:|---:|
| e: AES forward, one block | 26.6 | [26.6, 26.9] | 26.6 | [26.6, 26.6] | 26.6 |
| d: AES inverse, one block | 26.6 | [26.6, 26.9] | 26.6 | [26.6, 26.6] | 26.6 |
| two independent forward blocks under two keys | 26.6 | [26.6, 26.8] | 26.6 | [26.6, 26.6] | 26.6 |
| two independent inverse blocks under two keys | 26.6 | [26.6, 26.9] | 26.6 | [26.6, 26.6] | 26.6 |
| Keccak-f[1600] | 682.4 | [676.6, 924.7] | 673.4 | [672.9, 673.4] | 675.3 |
| h: HMAC-SHA3-256, Animagus frame, empty tail | 1415.5 | [1382.8, 1885.0] | 1374.5 | [1374.3, 1375.0] | 1378.0 |
| h: HMAC-SHA3-256, Animagus frame, 16-byte tail | 1430.4 | [1424.2, 1939.5] | 1387.7 | [1386.8, 1388.2] | 1412.8 |
| h: HMAC-SHA3-256, Animagus frame, 64-byte tail | 1480.3 | [1465.1, 1955.9] | 1411.7 | [1408.3, 1413.5] | 1460.7 |
| h: HMAC-SHA3-256, Animagus frame, 1024-byte tail | 6782.8 | [6754.8, 9349.5] | 6705.3 | [6702.7, 6712.0] | 6734.0 |
| h: HMAC-SHA3-256, Concertina frame, empty tail | 1429.4 | [1415.5, 1887.5] | 1375.3 | [1375.0, 1376.0] | 1413.9 |
| h: HMAC-SHA3-256, Concertina frame, 16-byte tail | 1427.7 | [1424.1, 1920.3] | 1386.5 | [1385.5, 1387.2] | 1422.2 |
| h: HMAC-SHA3-256, Concertina frame, 64-byte tail | 1471.5 | [1468.1, 2008.6] | 1426.8 | [1417.8, 1428.7] | 1464.1 |
| h: HMAC-SHA3-256, Concertina frame, 1024-byte tail | 6785.7 | [6765.2, 9244.7] | 6710.7 | [6708.0, 6715.3] | 6741.3 |
| h: Animagus repository's own hmac_sha3_256_core_v2, empty tail | 3058.8 | [3054.9, 4244.0] | 3022.0 | [3012.4, 3024.6] | 3037.0 |
| h: Animagus repository's own hmac_sha3_256_core_v2, 16-byte tail | 3085.4 | [3079.4, 4350.1] | 3045.0 | [3042.6, 3050.4] | 3061.3 |
| h: Animagus repository's own hmac_sha3_256_core_v2, 1024-byte tail | 11964.5 | [11953.0, 17016.2] | 11866.7 | [11859.3, 11870.7] | 11911.3 |

best-observed values: d/e = 1.000 [1.000, 1.000]; h(16-byte tail)/e = 52 [52, 52]; 2e/(2h+5e) = 1.83 %.

Per-round spread of the micro measurements inside one process (typical value of the fastest 10 percent, the median and the slowest 10 percent of the rounds, median over processes):

| quantity | fastest decile of rounds | median round | slowest decile of rounds |
|---|---:|---:|---:|
| Keccak-f[1600] | 675.9 | 685.6 | 1087.2 |
| h: HMAC-SHA3-256, Animagus frame, empty tail | 1380.5 | 1415.6 | 2225.1 |
| h: HMAC-SHA3-256, Animagus frame, 16-byte tail | 1393.4 | 1430.6 | 2259.1 |
| h: HMAC-SHA3-256, Concertina frame, 16-byte tail | 1393.8 | 1428.0 | 2401.4 |

### 2. Latency model against measurement (typical; h, e, d and the record latency with the same statistic)

Each process is compared with its own micro measurements (h, e, d from the same run number). Model terms: two complete HMACs in sequence, AES layers on the critical path, independent AES calls in one layer overlap, no overlap between AES and Keccak work. Layers on the critical path: Concertina 4 (32 bytes) and 5 (48 bytes, the CTR layer follows the four Feistel layers); Animagus scheduled 3 at both lengths (at 48 bytes the final head pair and the CTR layer are independent and issued together); Animagus in the repository order 3 at 32 bytes and 4 at 48 bytes (the final head pair follows the output hash, so the model leaves it exposed).

| bytes | design | direction | model | predicted | measured | measured - predicted | error |
|---:|---|---|---|---:|---:|---:|---:|
| 32 | Concertina | enc | 2h + 4e | 2965 | 2989 | 24 [-382, 30] | +0.8 % [-9.8, +1.0] |
| 32 | Concertina | dec | 2h + 4e | 2965 | 3002 | 9 [-842, 65] | +0.3 % [-21.7, +2.2] |
| 32 | Animagus | enc | 2h + 3e | 2911 | 2947 | 42 [-293, 75] | +1.4 % [-7.6, +2.6] |
| 32 | Animagus | dec | 2h + 2d + e | 2911 | 2937 | 33 [-887, 84] | +1.1 % [-23.0, +2.9] |
| 32 | Animagus, repository order | enc | 2h + 3e | 2911 | 2943 | 45 [-476, 63] | +1.5 % [-12.4, +2.2] |
| 32 | Animagus, repository order | dec | 2h + 2d + e | 2911 | 2916 | 26 [-891, 65] | +0.9 % [-23.1, +2.3] |
| 48 | Concertina | enc | 2h + 5e | 2988 | 2998 | 12 [-971, 15] | +0.4 % [-24.4, +0.5] |
| 48 | Concertina | dec | 2h + 5e | 2988 | 3002 | 14 [-947, 15] | +0.5 % [-23.8, +0.5] |
| 48 | Animagus | enc | 2h + 3e | 2941 | 2944 | 4 [-1004, 12] | +0.1 % [-25.4, +0.4] |
| 48 | Animagus | dec | 2h + d + 2e | 2941 | 2952 | 16 [-983, 26] | +0.5 % [-24.8, +0.9] |
| 48 | Animagus, repository order | enc | 2h + 4e | 2967 | 2954 | -13 [-1033, -6] | -0.4 % [-25.9, -0.2] |
| 48 | Animagus, repository order | dec | 2h + 2d + 2e | 2967 | 2958 | -5 [-999, 8] | -0.2 % [-25.1, +0.3] |

### 2b. Latency model against measurement (best observed; h, e, d and the record latency with the same statistic)

Each process is compared with its own micro measurements (h, e, d from the same run number). Model terms: two complete HMACs in sequence, AES layers on the critical path, independent AES calls in one layer overlap, no overlap between AES and Keccak work. Layers on the critical path: Concertina 4 (32 bytes) and 5 (48 bytes, the CTR layer follows the four Feistel layers); Animagus scheduled 3 at both lengths (at 48 bytes the final head pair and the CTR layer are independent and issued together); Animagus in the repository order 3 at 32 bytes and 4 at 48 bytes (the final head pair follows the output hash, so the model leaves it exposed).

| bytes | design | direction | model | predicted | measured | measured - predicted | error |
|---:|---|---|---|---:|---:|---:|---:|
| 32 | Concertina | enc | 2h + 4e | 2857 | 2880 | 22 [21, 24] | +0.8 % [+0.7, +0.8] |
| 32 | Concertina | dec | 2h + 4e | 2857 | 2879 | 22 [-47, 24] | +0.8 % [-1.6, +0.8] |
| 32 | Animagus | enc | 2h + 3e | 2829 | 2841 | 12 [11, 14] | +0.4 % [+0.4, +0.5] |
| 32 | Animagus | dec | 2h + 2d + e | 2829 | 2841 | 11 [-50, 14] | +0.4 % [-1.8, +0.5] |
| 32 | Animagus, repository order | enc | 2h + 3e | 2829 | 2829 | 0 [-1, 2] | +0.0 % [-0.0, +0.1] |
| 32 | Animagus, repository order | dec | 2h + 2d + e | 2829 | 2830 | 1 [-66, 4] | +0.0 % [-2.3, +0.1] |
| 48 | Concertina | enc | 2h + 5e | 2906 | 2852 | -52 [-131, 8] | -1.8 % [-4.5, +0.3] |
| 48 | Concertina | dec | 2h + 5e | 2906 | 2914 | 8 [-59, 10] | +0.3 % [-2.0, +0.4] |
| 48 | Animagus | enc | 2h + 3e | 2855 | 2859 | 3 [-130, 10] | +0.1 % [-4.5, +0.4] |
| 48 | Animagus | dec | 2h + d + 2e | 2855 | 2861 | 5 [-57, 9] | +0.2 % [-2.0, +0.3] |
| 48 | Animagus, repository order | enc | 2h + 4e | 2882 | 2813 | -68 [-150, -10] | -2.4 % [-5.2, -0.4] |
| 48 | Animagus, repository order | dec | 2h + 2d + 2e | 2882 | 2870 | -12 [-80, -7] | -0.4 % [-2.8, -0.3] |

### 2c. Predicted and measured differences

Predicted from the best-observed micro values with the layer counts of table 2. conc - anim_sched: 2e (encryption) and 3e - d (decryption) at 48 bytes, e and 3e - 2d at 32 bytes. anim_repo - anim_sched: the model gives e (encryption) and d (decryption) at 48 bytes, where the scheduled order hides the final head pair behind the CTR layer, and 0 at 32 bytes, where there is no CTR layer. A measured value below the prediction means that the hardware hides part of the exposed layer without the reordering.

| bytes | op | difference | predicted | measured, typical | measured, fastest |
|---:|---|---|---:|---:|---:|
| 32 | enc | anim_repo - anim_sched | 0 | -9 [-12, -8] | -11 [-13, -9] |
| 32 | enc | conc - anim_sched | 27 | 40 [35, 42] | 38 [37, 38] |
| 32 | dec | anim_repo - anim_sched | 0 | -12 [-14, -10] | -10 [-14, -10] |
| 32 | dec | conc - anim_sched | 27 | 37 [33, 40] | 36 [36, 37] |
| 48 | enc | anim_repo - anim_sched | 27 | 10 [9, 11] | 9 [8, 10] |
| 48 | enc | conc - anim_sched | 53 | 55 [53, 55] | 52 [50, 53] |
| 48 | dec | anim_repo - anim_sched | 27 | 8 [4, 9] | 8 [6, 9] |
| 48 | dec | conc - anim_sched | 53 | 52 [48, 54] | 50 [50, 53] |

### 3. Single-record latency (record i+1 takes record i's output as input and as tweak), typical cycles

Encryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2989 | 2943 | 2947 | 125 | 582 | 7676 |
| 48 | 2998 | 2954 | 2944 | 133 | 913 | 7792 |
| 64 | 3010 | 2970 | 2959 | 138 | 1248 | 7902 |
| 128 | 3115 | 3085 | 3067 | 160 | 2577 | 8296 |
| 256 | 4690 | 4638 | 4637 | 243 | 5276 | 11055 |
| 512 | 7782 | 7729 | 7738 | 385 | 10680 | 16573 |
| 1024 | 14069 | 14009 | 14020 | 678 | 21424 | 27548 |
| 4096 | 50048 | 49902 | 49925 | 2446 | 85855 | 90232 |
| 16384 | 192046 | 192478 | 192282 | 9530 | 344932 | 337284 |

Decryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 3002 | 2916 | 2937 | 124 | 583 | 7724 |
| 48 | 3002 | 2958 | 2952 | 132 | 919 | 7879 |
| 64 | 3014 | 2977 | 2972 | 138 | 1246 | 7960 |
| 128 | 3131 | 3099 | 3095 | 160 | 2575 | 8318 |
| 256 | 4702 | 4637 | 4642 | 243 | 5281 | 11124 |
| 512 | 7836 | 7786 | 7780 | 384 | 10653 | 16577 |
| 1024 | 14073 | 14028 | 14030 | 678 | 21416 | 27549 |
| 4096 | 50038 | 49967 | 49906 | 2447 | 85806 | 90239 |
| 16384 | 192860 | 193190 | 193095 | 9540 | 345704 | 337249 |

Best-observed latency (minimum over all rounds of the per-round fastest timing, cycles), same layout:

Encryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2880 | 2829 | 2841 | 123 | 578 | 7547 |
| 48 | 2852 | 2813 | 2859 | 132 | 908 | 7664 |
| 64 | 2924 | 2886 | 2876 | 137 | 1241 | 7763 |
| 128 | 3024 | 2994 | 2981 | 159 | 2565 | 8151 |
| 256 | 4580 | 4537 | 4529 | 235 | 5168 | 10679 |
| 512 | 7577 | 7605 | 7609 | 375 | 10343 | 16039 |
| 1024 | 13880 | 13825 | 13818 | 671 | 21052 | 27097 |
| 4096 | 49406 | 49294 | 49352 | 2377 | 83898 | 87746 |
| 16384 | 189038 | 188808 | 188878 | 9256 | 336658 | 327332 |

Decryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2879 | 2830 | 2841 | 122 | 580 | 7559 |
| 48 | 2914 | 2870 | 2861 | 129 | 904 | 7574 |
| 64 | 2926 | 2887 | 2876 | 137 | 1239 | 7779 |
| 128 | 3026 | 2997 | 2983 | 159 | 2507 | 8162 |
| 256 | 4581 | 4534 | 4531 | 230 | 5129 | 10687 |
| 512 | 7661 | 7608 | 7610 | 372 | 10419 | 15964 |
| 1024 | 13878 | 13814 | 13818 | 671 | 21308 | 27190 |
| 4096 | 49394 | 49356 | 49368 | 2374 | 83910 | 87586 |
| 16384 | 189036 | 188758 | 188818 | 9243 | 334408 | 327336 |

### 3a. Gains (positive = anim_sched faster), paired inside each round

conc - anim_sched is the end-to-end difference; anim_repo - anim_sched is the effect of issuing the last two head AES calls before CTR and the output hash. Percentages are relative to the first variant in the same round. Cycles and percent: median over processes [min, max over processes].

| op | bytes | conc - anim_sched | % of conc | anim_repo - anim_sched | % of anim_repo | conc - anim_repo | % of conc |
|---|---:|---:|---:|---:|---:|---:|---:|
| enc | 32 | 40 [35, 42] | 1.29 [0.92, 1.42] | -9 [-12, -8] | -0.31 [-0.42, -0.28] | 49 [46, 55] | 1.61 [1.41, 1.83] |
| enc | 48 | 55 [53, 55] | 1.75 [1.72, 1.83] | 10 [9, 11] | 0.34 [0.29, 0.37] | 45 [43, 46] | 1.48 [1.41, 1.53] |
| enc | 64 | 50 [48, 52] | 1.65 [1.52, 1.71] | 10 [9, 11] | 0.33 [0.31, 0.38] | 40 [38, 41] | 1.30 [1.23, 1.35] |
| enc | 128 | 49 [47, 50] | 1.55 [1.49, 1.58] | 18 [16, 18] | 0.56 [0.50, 0.58] | 32 [31, 32] | 1.00 [0.97, 1.02] |
| enc | 256 | 53 [52, 54] | 1.08 [1.08, 1.13] | 2 [1, 3] | 0.03 [0.03, 0.06] | 52 [50, 52] | 1.09 [1.05, 1.11] |
| enc | 512 | 56 [54, 58] | 0.70 [0.68, 0.73] | 1 [-1, 2] | 0.02 [-0.02, 0.03] | 55 [53, 60] | 0.70 [0.67, 0.72] |
| enc | 1024 | 64 [60, 67] | 0.45 [0.41, 0.46] | -2 [-5, 5] | -0.02 [-0.04, 0.04] | 64 [62, 68] | 0.44 [0.43, 0.47] |
| enc | 4096 | 105 [88, 120] | 0.20 [0.16, 0.23] | 0 [-10, 5] | 0.00 [-0.02, 0.01] | 108 [84, 118] | 0.21 [0.16, 0.23] |
| enc | 16384 | 381 [343, 398] | 0.18 [0.16, 0.20] | 119 [42, 152] | 0.06 [0.02, 0.08] | 336 [239, 464] | 0.17 [0.11, 0.22] |
| dec | 32 | 37 [33, 40] | 1.21 [1.12, 1.33] | -12 [-14, -10] | -0.36 [-0.48, -0.35] | 49 [45, 54] | 1.57 [1.48, 1.82] |
| dec | 48 | 52 [48, 54] | 1.71 [1.54, 1.80] | 8 [4, 9] | 0.28 [0.15, 0.28] | 44 [43, 47] | 1.42 [1.35, 1.56] |
| dec | 64 | 48 [46, 48] | 1.53 [1.42, 1.61] | 7 [6, 9] | 0.24 [0.18, 0.29] | 40 [39, 43] | 1.29 [1.22, 1.39] |
| dec | 128 | 46 [46, 48] | 1.43 [1.39, 1.48] | 12 [10, 12] | 0.34 [0.33, 0.40] | 35 [33, 35] | 1.04 [1.00, 1.07] |
| dec | 256 | 52 [51, 52] | 1.05 [1.02, 1.08] | -3 [-3, 0] | -0.05 [-0.07, 0.01] | 52 [51, 56] | 1.11 [1.02, 1.13] |
| dec | 512 | 53 [49, 56] | 0.63 [0.62, 0.70] | -3 [-4, -1] | -0.04 [-0.06, -0.01] | 55 [53, 59] | 0.68 [0.64, 0.70] |
| dec | 1024 | 64 [60, 66] | 0.43 [0.41, 0.46] | 2 [-2, 4] | 0.01 [-0.01, 0.03] | 62 [60, 64] | 0.43 [0.42, 0.44] |
| dec | 4096 | 101 [85, 131] | 0.19 [0.16, 0.25] | 4 [-2, 13] | 0.01 [-0.00, 0.03] | 101 [89, 127] | 0.20 [0.18, 0.23] |
| dec | 16384 | 258 [199, 329] | 0.12 [0.10, 0.17] | 42 [-46, 144] | 0.02 [-0.02, 0.07] | 330 [145, 403] | 0.15 [0.05, 0.20] |

### 3b. Typical against fastest trials

Same paired differences with the per-round minimum instead of the per-round median. The last column says whether the sign (which variant is ahead) is the same for both statistics in every process.

| op | bytes | difference | typical | fastest | same ordering |
|---|---:|---|---:|---:|---|
| enc | 32 | conc - anim_sched | 40 [35, 42] | 38 [37, 38] | yes |
| enc | 32 | anim_repo - anim_sched | -9 [-12, -8] | -11 [-13, -9] | yes |
| enc | 48 | conc - anim_sched | 55 [53, 55] | 52 [50, 53] | yes |
| enc | 48 | anim_repo - anim_sched | 10 [9, 11] | 9 [8, 10] | yes |
| enc | 64 | conc - anim_sched | 50 [48, 52] | 48 [47, 50] | yes |
| enc | 64 | anim_repo - anim_sched | 10 [9, 11] | 10 [9, 10] | yes |
| enc | 128 | conc - anim_sched | 49 [47, 50] | 44 [42, 47] | yes |
| enc | 128 | anim_repo - anim_sched | 18 [16, 18] | 14 [14, 16] | yes |
| enc | 256 | conc - anim_sched | 53 [52, 54] | 51 [49, 52] | yes |
| enc | 256 | anim_repo - anim_sched | 2 [1, 3] | 2 [2, 3] | yes |
| enc | 512 | conc - anim_sched | 56 [54, 58] | 52 [49, 54] | yes |
| enc | 512 | anim_repo - anim_sched | 1 [-1, 2] | 2 [0, 3] | NO |
| enc | 1024 | conc - anim_sched | 64 [60, 67] | 61 [58, 72] | yes |
| enc | 1024 | anim_repo - anim_sched | -2 [-5, 5] | -1 [-4, 7] | NO |
| enc | 4096 | conc - anim_sched | 105 [88, 120] | 80 [54, 92] | yes |
| enc | 4096 | anim_repo - anim_sched | 0 [-10, 5] | -12 [-19, 2] | NO |
| enc | 16384 | conc - anim_sched | 381 [343, 398] | 40 [13, 53] | yes |
| enc | 16384 | anim_repo - anim_sched | 119 [42, 152] | -105 [-126, -91] | NO |
| dec | 32 | conc - anim_sched | 37 [33, 40] | 36 [36, 37] | yes |
| dec | 32 | anim_repo - anim_sched | -12 [-14, -10] | -10 [-14, -10] | yes |
| dec | 48 | conc - anim_sched | 52 [48, 54] | 50 [50, 53] | yes |
| dec | 48 | anim_repo - anim_sched | 8 [4, 9] | 8 [6, 9] | yes |
| dec | 64 | conc - anim_sched | 48 [46, 48] | 48 [47, 48] | yes |
| dec | 64 | anim_repo - anim_sched | 7 [6, 9] | 8 [8, 10] | yes |
| dec | 128 | conc - anim_sched | 46 [46, 48] | 42 [41, 45] | yes |
| dec | 128 | anim_repo - anim_sched | 12 [10, 12] | 12 [11, 15] | yes |
| dec | 256 | conc - anim_sched | 52 [51, 52] | 51 [49, 52] | yes |
| dec | 256 | anim_repo - anim_sched | -3 [-3, 0] | 1 [-1, 3] | NO |
| dec | 512 | conc - anim_sched | 53 [49, 56] | 54 [47, 55] | yes |
| dec | 512 | anim_repo - anim_sched | -3 [-4, -1] | 1 [-2, 3] | NO |
| dec | 1024 | conc - anim_sched | 64 [60, 66] | 64 [56, 68] | yes |
| dec | 1024 | anim_repo - anim_sched | 2 [-2, 4] | 2 [-0, 6] | NO |
| dec | 4096 | conc - anim_sched | 101 [85, 131] | 74 [44, 79] | yes |
| dec | 4096 | anim_repo - anim_sched | 4 [-2, 13] | -22 [-25, -12] | NO |
| dec | 16384 | conc - anim_sched | 258 [199, 329] | 19 [0, 67] | NO |
| dec | 16384 | anim_repo - anim_sched | 42 [-46, 144] | -94 [-110, -73] | NO |

### 3c. Is the HCTR2 comparison fair to HCTR2? (reference over shared AES against the reference as published)

Difference = shared minus published, paired inside each round (cycles, median over processes [min, max]).

| op | bytes | ref, shared AES | ref, as published | difference | % of shared | HCTR2 tuned (own POLYVAL) |
|---|---:|---:|---:|---:|---:|---:|
| enc | 32 | 125 | 126 | -0 [-0, -0] | -0.3 [-0.3, -0.1] | 118 |
| enc | 48 | 133 | 134 | -1 [-1, -1] | -0.8 [-0.8, -0.8] | 142 |
| enc | 64 | 138 | 142 | -5 [-5, -4] | -3.3 [-3.3, -3.2] | 162 |
| enc | 128 | 160 | 162 | -2 [-2, -2] | -1.1 [-1.1, -1.1] | 255 |
| enc | 256 | 243 | 225 | 19 [19, 21] | 7.8 [7.8, 8.6] | 346 |
| enc | 512 | 385 | 361 | 24 [24, 25] | 6.3 [6.3, 6.4] | 498 |
| enc | 1024 | 678 | 655 | 23 [23, 24] | 3.4 [3.4, 3.5] | 788 |
| enc | 4096 | 2446 | 2434 | 12 [11, 15] | 0.5 [0.4, 0.6] | 2547 |
| enc | 16384 | 9530 | 9509 | 18 [17, 20] | 0.2 [0.2, 0.2] | 9618 |
| dec | 32 | 124 | 125 | -1 [-1, -1] | -1.0 [-1.0, -0.9] | 117 |
| dec | 48 | 132 | 135 | -3 [-3, -2] | -2.3 [-2.3, -1.3] | 142 |
| dec | 64 | 138 | 142 | -4 [-4, -4] | -2.8 [-2.8, -2.7] | 161 |
| dec | 128 | 160 | 161 | -2 [-2, -2] | -1.1 [-1.1, -1.0] | 255 |
| dec | 256 | 243 | 224 | 19 [19, 20] | 8.0 [7.9, 8.1] | 346 |
| dec | 512 | 384 | 360 | 24 [24, 24] | 6.2 [6.1, 6.2] | 497 |
| dec | 1024 | 678 | 655 | 24 [24, 24] | 3.5 [3.5, 3.5] | 788 |
| dec | 4096 | 2447 | 2432 | 14 [12, 16] | 0.6 [0.5, 0.6] | 2546 |
| dec | 16384 | 9540 | 9560 | 14 [-32, 19] | 0.1 [-0.3, 0.2] | 9636 |

### 3d. How often is the paired difference positive?

Per round the difference of the per-round medians of two variants; all rounds of all processes pooled. share > 0 is the fraction of rounds in which the first variant is slower; p25 and p75 are the quartiles of the pooled differences. A difference is called resolved in the text when it has the same sign in at least 80 percent of the rounds (share > 0 of at least 0.80, or at most 0.20).

| op | bytes | conc - anim_sched: median | p25 | p75 | share > 0 | anim_repo - anim_sched: median | p25 | p75 | share > 0 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| enc | 32 | 40 | 23 | 52 | 0.88 | -10 | -14 | 1 | 0.28 |
| enc | 48 | 54 | 45 | 58 | 0.93 | 10 | 5 | 13 | 0.79 |
| enc | 64 | 50 | 43 | 54 | 0.92 | 10 | 5 | 14 | 0.82 |
| enc | 128 | 49 | 43 | 54 | 0.92 | 17 | 12 | 21 | 0.84 |
| enc | 256 | 53 | 46 | 62 | 0.93 | 2 | -5 | 8 | 0.59 |
| enc | 512 | 56 | 45 | 69 | 0.92 | 1 | -9 | 9 | 0.54 |
| enc | 1024 | 64 | 49 | 95 | 0.91 | -2 | -15 | 15 | 0.47 |
| enc | 4096 | 103 | 46 | 196 | 0.85 | 1 | -47 | 50 | 0.50 |
| enc | 16384 | 372 | -317 | 1183 | 0.70 | 116 | -231 | 848 | 0.62 |
| dec | 32 | 37 | 26 | 57 | 0.89 | -12 | -17 | -1 | 0.23 |
| dec | 48 | 52 | 42 | 57 | 0.95 | 7 | -1 | 13 | 0.73 |
| dec | 64 | 48 | 40 | 53 | 0.92 | 7 | 2 | 13 | 0.78 |
| dec | 128 | 46 | 39 | 53 | 0.96 | 12 | 4 | 18 | 0.81 |
| dec | 256 | 52 | 44 | 60 | 0.91 | -2 | -9 | 5 | 0.40 |
| dec | 512 | 53 | 39 | 65 | 0.91 | -3 | -13 | 7 | 0.43 |
| dec | 1024 | 64 | 48 | 88 | 0.89 | 2 | -13 | 16 | 0.54 |
| dec | 4096 | 104 | 40 | 183 | 0.84 | 6 | -42 | 60 | 0.55 |
| dec | 16384 | 284 | -502 | 1051 | 0.64 | 39 | -614 | 686 | 0.54 |

### 4. Hash-cost probes (modified code paths, not conformant)

These are timing probes on modified code, not HMAC-SHA3-256 and not KMAC256. Probe 1 drops the outer permutation of the HMAC and keeps the inner one (one Keccak-f for tails up to 118 bytes, that is records up to 150 bytes, and two at 256 bytes); probe 2 drops every permutation but keeps the framing, the absorption and all other code, so the AES work and the remaining overhead are what is left. Gains are conc - anim_sched, paired inside each round.

| op | bytes | Keccak-f per hash | Concertina | Animagus scheduled | conc - anim_sched | % of conc | anim_repo - anim_sched |
|---|---:|---|---:|---:|---:|---:|---:|
| enc | 32 | 2 (HMAC, as specified) | 2989 | 2947 | 40 [35, 42] | 1.3 [0.9, 1.4] | -9 [-12, -8] |
| enc | 32 | 1 (probe 1) | 1569 | 1513 | 39 [38, 40] | 2.5 [2.5, 2.6] | -8 [-10, -8] |
| enc | 32 | 0 (probe 2) | 194 | 163 | 31 [30, 32] | 15.7 [15.6, 16.6] | -25 [-27, -23] |
| enc | 48 | 2 (HMAC, as specified) | 2998 | 2944 | 55 [53, 55] | 1.8 [1.7, 1.8] | 10 [9, 11] |
| enc | 48 | 1 (probe 1) | 1571 | 1519 | 52 [49, 53] | 3.3 [2.6, 3.4] | 9 [8, 10] |
| enc | 48 | 0 (probe 2) | 226 | 180 | 46 [45, 47] | 20.3 [20.1, 20.5] | -5 [-7, -2] |
| enc | 64 | 2 (HMAC, as specified) | 3010 | 2959 | 50 [48, 52] | 1.7 [1.5, 1.7] | 10 [9, 11] |
| enc | 64 | 1 (probe 1) | 1580 | 1534 | 48 [48, 49] | 3.0 [3.0, 3.1] | 9 [9, 10] |
| enc | 64 | 0 (probe 2) | 225 | 180 | 43 [42, 45] | 19.1 [18.8, 20.0] | -2 [-4, 0] |
| enc | 256 | 3 (HMAC, as specified) | 4690 | 4637 | 53 [52, 54] | 1.1 [1.1, 1.1] | 2 [1, 3] |
| enc | 256 | 2 (probe 1) | 3281 | 3231 | 47 [47, 52] | 1.4 [1.4, 1.5] | 1 [-0, 2] |
| enc | 256 | 0 (probe 2) | 568 | 518 | 51 [50, 52] | 8.7 [8.6, 9.0] | 4 [4, 4] |
| dec | 32 | 2 (HMAC, as specified) | 3002 | 2937 | 37 [33, 40] | 1.2 [1.1, 1.3] | -12 [-14, -10] |
| dec | 32 | 1 (probe 1) | 1568 | 1529 | 39 [37, 41] | 2.5 [2.3, 2.6] | -11 [-12, -10] |
| dec | 32 | 0 (probe 2) | 194 | 164 | 31 [30, 33] | 15.9 [15.3, 16.6] | -26 [-28, -24] |
| dec | 48 | 2 (HMAC, as specified) | 3002 | 2952 | 52 [48, 54] | 1.7 [1.5, 1.8] | 8 [4, 9] |
| dec | 48 | 1 (probe 1) | 1572 | 1518 | 54 [53, 56] | 3.4 [3.3, 3.5] | 9 [9, 10] |
| dec | 48 | 0 (probe 2) | 228 | 180 | 48 [47, 51] | 21.1 [20.8, 21.9] | -5 [-7, -2] |
| dec | 64 | 2 (HMAC, as specified) | 3014 | 2972 | 48 [46, 48] | 1.5 [1.4, 1.6] | 7 [6, 9] |
| dec | 64 | 1 (probe 1) | 1581 | 1533 | 48 [48, 50] | 3.0 [2.9, 3.2] | 8 [7, 8] |
| dec | 64 | 0 (probe 2) | 230 | 180 | 48 [48, 49] | 21.0 [21.0, 21.4] | -2 [-4, 0] |
| dec | 256 | 3 (HMAC, as specified) | 4702 | 4642 | 52 [51, 52] | 1.1 [1.0, 1.1] | -3 [-3, 0] |
| dec | 256 | 2 (probe 1) | 3296 | 3249 | 50 [49, 53] | 1.5 [1.5, 1.5] | 0 [-1, 2] |
| dec | 256 | 0 (probe 2) | 569 | 517 | 52 [51, 53] | 9.0 [8.7, 9.2] | 7 [5, 8] |

### 5. Ratio of Animagus (scheduled) to HCTR2 variants, latency, typical, ratio of the per-process values

| op | bytes | anim_sched / HCTR2 ref (CLMUL) | anim_sched / HCTR2 ref (generic POLYVAL) | anim_sched / HCTR2 tuned (64-bit multiplication POLYVAL) | conc / HCTR2 ref (CLMUL) |
|---|---:|---:|---:|---:|---:|
| enc | 32 | 23.5 [23.3, 28.4] | 5.01 [4.99, 6.11] | 6.94 [6.89, 8.37] | 23.9 [23.7, 27.9] |
| enc | 48 | 22.1 [22.1, 22.2] | 3.23 [3.18, 3.33] | 4.70 [4.70, 4.73] | 22.5 [22.5, 22.5] |
| enc | 64 | 21.5 [21.4, 21.7] | 2.38 [2.35, 2.46] | 3.57 [3.57, 3.61] | 21.8 [21.8, 22.0] |
| enc | 128 | 19.2 [19.2, 19.2] | 1.19 [1.18, 1.24] | 1.85 [1.84, 1.85] | 19.5 [19.5, 19.5] |
| enc | 256 | 19.1 [18.9, 19.2] | 0.88 [0.87, 0.91] | 1.39 [1.39, 1.40] | 19.3 [19.1, 19.4] |
| enc | 512 | 20.1 [20.0, 20.3] | 0.73 [0.72, 0.75] | 1.17 [1.16, 1.17] | 20.2 [20.2, 20.4] |
| enc | 1024 | 20.7 [20.6, 21.1] | 0.66 [0.65, 0.68] | 1.06 [1.05, 1.08] | 20.8 [20.7, 21.2] |
| enc | 4096 | 20.4 [20.3, 20.4] | 0.58 [0.58, 0.60] | 0.94 [0.93, 0.94] | 20.5 [20.4, 20.5] |
| enc | 16384 | 20.2 [20.0, 20.4] | 0.56 [0.56, 0.58] | 0.90 [0.89, 0.91] | 20.2 [20.0, 20.4] |
| dec | 32 | 23.6 [23.6, 23.8] | 5.02 [4.96, 5.17] | 6.92 [6.90, 6.97] | 24.1 [23.9, 24.5] |
| dec | 48 | 22.4 [22.1, 22.5] | 3.23 [3.19, 3.34] | 4.70 [4.69, 4.73] | 22.7 [22.5, 22.8] |
| dec | 64 | 21.6 [21.5, 21.6] | 2.38 [2.36, 2.46] | 3.58 [3.57, 3.60] | 21.9 [21.8, 22.0] |
| dec | 128 | 19.4 [19.2, 19.4] | 1.20 [1.19, 1.24] | 1.86 [1.85, 1.87] | 19.6 [19.5, 19.7] |
| dec | 256 | 19.1 [19.1, 19.3] | 0.88 [0.87, 0.91] | 1.39 [1.39, 1.40] | 19.3 [19.3, 19.5] |
| dec | 512 | 20.2 [20.1, 20.3] | 0.73 [0.72, 0.75] | 1.17 [1.16, 1.17] | 20.4 [20.2, 20.5] |
| dec | 1024 | 20.7 [20.6, 20.9] | 0.66 [0.65, 0.68] | 1.06 [1.05, 1.07] | 20.7 [20.7, 21.1] |
| dec | 4096 | 20.4 [20.3, 20.6] | 0.59 [0.58, 0.60] | 0.94 [0.94, 0.95] | 20.4 [20.4, 20.6] |
| dec | 16384 | 20.2 [20.0, 23.9] | 0.56 [0.55, 0.66] | 0.90 [0.89, 1.06] | 20.2 [20.0, 23.8] |

Latency at 16 KiB, typical cycles, per process (to see whether the order of the modes is stable):

| op | process | anim_sched | conc | HCTR2 ref generic | HCTR2 tuned 64-bit mult. | HCTR2 ref CLMUL |
|---|---:|---:|---:|---:|---:|---:|
| enc | 1 | 193433 | 193130 | 345243 | 213538 | 9537 |
| enc | 2 | 194270 | 194460 | 344932 | 213348 | 9525 |
| enc | 3 | 192088 | 191962 | 340622 | 213338 | 9521 |
| enc | 4 | 190140 | 190716 | 329429 | 213135 | 9530 |
| enc | 5 | 192282 | 192046 | 345594 | 213258 | 9540 |
| dec | 1 | 228338 | 227332 | 348167 | 214848 | 9571 |
| dec | 2 | 194599 | 196058 | 356892 | 214398 | 9540 |
| dec | 3 | 191972 | 191946 | 340618 | 213302 | 9519 |
| dec | 4 | 190188 | 190978 | 329414 | 213198 | 9533 |
| dec | 5 | 193095 | 192860 | 345704 | 213408 | 9547 |

### 6. Throughput, independent records (typical cycles per byte)

Encryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | HCTR2 64-bit mult. POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 32 | 93.52 | 91.18 | 91.33 | 2.46 | 17.55 | 12.98 | 240.53 |
| 48 | 62.47 | 61.52 | 61.35 | 1.84 | 18.59 | 12.86 | 162.73 |
| 64 | 47.03 | 46.42 | 46.28 | 1.49 | 19.18 | 12.81 | 123.71 |
| 128 | 24.37 | 24.11 | 23.99 | 1.11 | 20.05 | 12.92 | 64.93 |
| 256 | 18.41 | 18.14 | 18.13 | 0.91 | 20.66 | 12.98 | 43.30 |
| 512 | 15.29 | 15.18 | 15.18 | 0.74 | 20.82 | 12.95 | 32.50 |
| 1024 | 13.80 | 13.71 | 13.71 | 0.65 | 20.94 | 12.96 | 26.95 |
| 4096 | 12.19 | 12.17 | 12.16 | 0.60 | 20.96 | 12.95 | 22.03 |
| 16384 | 11.74 | 11.75 | 11.75 | 0.58 | 21.12 | 13.04 | 20.62 |

Decryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | HCTR2 64-bit mult. POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 32 | 93.57 | 91.83 | 91.73 | 2.45 | 17.56 | 12.97 | 241.41 |
| 48 | 62.51 | 61.59 | 61.58 | 1.82 | 18.79 | 12.87 | 163.43 |
| 64 | 47.05 | 46.41 | 46.33 | 1.49 | 19.15 | 12.80 | 124.22 |
| 128 | 24.38 | 24.12 | 24.06 | 1.10 | 20.05 | 12.93 | 65.16 |
| 256 | 18.31 | 18.11 | 18.13 | 0.91 | 20.78 | 13.01 | 43.53 |
| 512 | 15.23 | 15.11 | 15.11 | 0.74 | 20.82 | 12.98 | 32.72 |
| 1024 | 13.73 | 13.66 | 13.66 | 0.65 | 20.93 | 12.96 | 26.91 |
| 4096 | 12.19 | 12.18 | 12.17 | 0.60 | 20.97 | 12.97 | 22.05 |
| 16384 | 11.75 | 11.76 | 11.76 | 0.58 | 21.06 | 13.04 | 20.62 |

Paired throughput difference conc - anim_sched, cycles per byte and percent of conc (median over processes [min, max]):

| op | bytes | conc - anim_sched | % of conc | anim_repo - anim_sched | % of anim_repo |
|---|---:|---:|---:|---:|---:|
| enc | 32 | 1.235 [1.020, 1.305] | 1.29 [1.04, 1.39] | -0.370 [-0.470, -0.250] | -0.41 [-0.52, -0.24] |
| enc | 48 | 1.095 [1.025, 1.140] | 1.73 [1.59, 1.81] | 0.175 [0.110, 0.180] | 0.25 [0.18, 0.30] |
| enc | 64 | 0.780 [0.760, 0.800] | 1.63 [1.59, 1.70] | 0.150 [0.130, 0.170] | 0.31 [0.28, 0.36] |
| enc | 128 | 0.360 [0.360, 0.370] | 1.48 [1.44, 1.48] | 0.110 [0.110, 0.130] | 0.46 [0.46, 0.54] |
| enc | 256 | 0.210 [0.200, 0.210] | 1.09 [1.09, 1.10] | 0.010 [0.000, 0.015] | 0.05 [0.00, 0.06] |
| enc | 512 | 0.110 [0.110, 0.120] | 0.73 [0.66, 0.77] | 0.000 [0.000, 0.010] | 0.00 [0.00, 0.07] |
| enc | 1024 | 0.060 [0.060, 0.070] | 0.44 [0.38, 0.44] | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] |
| enc | 4096 | 0.030 [0.020, 0.030] | 0.25 [0.16, 0.25] | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] |
| enc | 16384 | 0.020 [0.010, 0.020] | 0.17 [0.09, 0.17] | 0.000 [0.000, 0.010] | 0.00 [0.00, 0.09] |
| dec | 32 | 1.135 [1.070, 1.345] | 1.22 [1.16, 1.34] | -0.470 [-0.545, -0.380] | -0.45 [-0.58, -0.35] |
| dec | 48 | 1.040 [0.965, 1.055] | 1.63 [1.41, 1.67] | 0.100 [0.060, 0.120] | 0.15 [0.10, 0.16] |
| dec | 64 | 0.755 [0.740, 0.785] | 1.57 [1.43, 1.60] | 0.100 [0.085, 0.125] | 0.22 [0.17, 0.26] |
| dec | 128 | 0.350 [0.335, 0.360] | 1.43 [1.29, 1.46] | 0.080 [0.070, 0.095] | 0.33 [0.25, 0.38] |
| dec | 256 | 0.200 [0.190, 0.220] | 1.04 [1.04, 1.09] | 0.000 [-0.010, 0.000] | 0.00 [-0.06, 0.00] |
| dec | 512 | 0.110 [0.105, 0.115] | 0.71 [0.66, 0.72] | 0.000 [-0.010, 0.000] | 0.00 [-0.07, 0.00] |
| dec | 1024 | 0.060 [0.060, 0.070] | 0.44 [0.44, 0.47] | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] |
| dec | 4096 | 0.020 [0.020, 0.030] | 0.16 [0.16, 0.25] | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] |
| dec | 16384 | 0.020 [0.020, 0.020] | 0.17 [0.15, 0.17] | 0.000 [0.000, 0.020] | 0.00 [0.00, 0.11] |

Throughput at 16 KiB per process (typical cycles per byte):

| op | process | anim_sched | conc | HCTR2 ref generic | HCTR2 tuned 64-bit mult. | HCTR2 ref CLMUL |
|---|---:|---:|---:|---:|---:|---:|
| enc | 1 | 12.140 | 12.005 | 21.170 | 13.305 | 0.585 |
| enc | 2 | 11.750 | 11.740 | 21.115 | 13.060 | 0.590 |
| enc | 3 | 11.740 | 11.710 | 20.790 | 13.030 | 0.580 |
| enc | 4 | 11.600 | 11.640 | 20.110 | 13.010 | 0.580 |
| enc | 5 | 11.865 | 11.815 | 21.115 | 13.040 | 0.590 |
| dec | 1 | 12.055 | 12.030 | 21.495 | 14.380 | 0.595 |
| dec | 2 | 11.760 | 11.775 | 21.060 | 13.035 | 0.580 |
| dec | 3 | 11.700 | 11.700 | 20.790 | 13.030 | 0.580 |
| dec | 4 | 11.610 | 11.645 | 20.110 | 13.020 | 0.580 |
| dec | 5 | 11.780 | 11.745 | 21.100 | 13.040 | 0.580 |

### 7. Key setup

| design | cycles | microseconds |
|---|---:|---:|
| Animagus (harness, repository KDF) | 21146 [20857, 38040] | 9.2 |
| Concertina (x86 port) | 23979 [23722, 43080] | 10.4 |
| HCTR2 tuned (AES-NI key schedule) | 381 [380, 528] | 0.2 |
| HCTR2 reference over shared AES (its own key setup) | 400 [398, 544] | 0.2 |
| HCTR2 reference as published | 432 [431, 585] | 0.2 |
| Animagus library animagus_init | 22595 [22349, 40974] | 9.8 |

### 8. 48-byte experiment, raw repetitions (real HMAC, ready key, direct 16-byte tweak)

All 6000 timings per variant and process are kept in repetition order. Repetition b of one round was timed for the three variants one after the other (rotating and reversing order), on the same start inputs and buffer address, so the timings with the same b and round form a triple measured within about 100 microseconds.

Pooled timings of all rounds and processes (cycles per record):

| op | variant | repetitions | median | p10 | p90 | minimum |
|---|---|---:|---:|---:|---:|---:|
| enc | anim_repo | 30000 | 2959 | 2883 | 5626 | 2733 |
| enc | anim_sched | 30000 | 2953 | 2875 | 5620 | 2726 |
| enc | conc | 30000 | 3003 | 2926 | 5658 | 2775 |
| dec | anim_repo | 30000 | 2963 | 2885 | 5644 | 2801 |
| dec | anim_sched | 30000 | 2964 | 2879 | 5639 | 2797 |
| dec | conc | 30000 | 3006 | 2927 | 5677 | 2845 |

Differences within a triple (first minus second variant, positive = second variant faster), pooled over all triples: median, 25th and 75th percentile, share of triples with a positive difference; and the median of each process's triples, median [min, max] over processes.

| op | difference | triples | median | p25 | p75 | positive share | per-process median [min, max] |
|---|---|---:|---:|---:|---:|---:|---:|
| enc | conc - anim_sched | 30000 | 54 | 39 | 63 | 84 % | 54 [53, 55] |
| enc | anim_repo - anim_sched | 30000 | 10 | 1 | 24 | 76 % | 11 [9, 11] |
| enc | conc - anim_repo | 30000 | 44 | 29 | 53 | 82 % | 44 [43, 44] |
| dec | conc - anim_sched | 30000 | 52 | 35 | 63 | 83 % | 51 [51, 53] |
| dec | anim_repo - anim_sched | 30000 | 8 | -4 | 22 | 70 % | 9 [6, 10] |
| dec | conc - anim_repo | 30000 | 43 | 28 | 53 | 82 % | 43 [42, 45] |

