## AES-256

Machine: Apple M5 Max, kernel 27.0.0, hypervisor flag not set, 18 CPUs online, compiler Apple LLVM 21.0.0 (clang-2100.4.1.1). Core clock 4.61 GHz (1 cycle = 0.217 ns). CPU pinning: NOT verified in every process; CPU -1.

5 processes x 50 rounds. In every round each configuration is timed 60 times; per round we keep the minimum (fastest) and the median (typical) of the repetitions. Variants of one group are timed back to back on identical start inputs, buffer address and chain length, in a rotating and reversing order. Tables show the median over processes and, in brackets, the [min, max] over processes.

Completeness check: all expected processes, sections, configurations and samples are present.

### 1. e, d and h

| quantity | typical | typical [min, max] over processes | best observed | best [min, max] over processes | per-round fastest |
|---|---:|---:|---:|---:|---:|
| e: AES forward, one block | 32.2 | [32.2, 32.3] | 31.9 | [31.8, 32.0] | 32.0 |
| d: AES inverse, one block | 34.0 | [34.0, 34.1] | 33.6 | [33.5, 33.6] | 33.9 |
| two independent forward blocks under two keys | 40.1 | [39.9, 40.1] | 38.9 | [38.8, 38.9] | 39.0 |
| two independent inverse blocks under two keys | 35.2 | [34.7, 35.3] | 33.1 | [32.8, 33.2] | 33.6 |
| Keccak-f[1600] | 667.5 | [667.3, 668.6] | 652.0 | [651.3, 653.2] | 658.8 |
| h: HMAC-SHA3-256, Animagus frame, empty tail | 1362.6 | [1362.5, 1363.7] | 1334.5 | [1330.5, 1338.4] | 1344.8 |
| h: HMAC-SHA3-256, Animagus frame, 16-byte tail | 1364.8 | [1364.0, 1364.9] | 1332.8 | [1332.6, 1336.9] | 1346.3 |
| h: HMAC-SHA3-256, Animagus frame, 64-byte tail | 1370.6 | [1370.5, 1371.4] | 1344.8 | [1342.3, 1346.6] | 1352.8 |
| h: HMAC-SHA3-256, Animagus frame, 1024-byte tail | 6167.5 | [6167.1, 6170.5] | 6042.2 | [6026.4, 6051.8] | 6090.2 |
| h: HMAC-SHA3-256, Concertina frame, empty tail | 1363.7 | [1362.6, 1364.8] | 1336.8 | [1328.8, 1338.2] | 1344.8 |
| h: HMAC-SHA3-256, Concertina frame, 16-byte tail | 1364.8 | [1364.6, 1364.8] | 1336.8 | [1330.5, 1338.2] | 1346.3 |
| h: HMAC-SHA3-256, Concertina frame, 64-byte tail | 1370.6 | [1370.3, 1370.8] | 1342.5 | [1338.4, 1344.8] | 1352.8 |
| h: HMAC-SHA3-256, Concertina frame, 1024-byte tail | 6168.8 | [6167.2, 6170.2] | 6042.2 | [6026.4, 6051.8] | 6086.0 |
| h: Animagus repository's own hmac_sha3_256_core_v2, empty tail | 4225.0 | [4122.3, 4314.4] | 4089.3 | [4079.8, 4103.7] | 4127.7 |
| h: Animagus repository's own hmac_sha3_256_core_v2, 16-byte tail | 4259.1 | [4243.3, 4276.7] | 4177.8 | [4156.6, 4214.2] | 4230.8 |
| h: Animagus repository's own hmac_sha3_256_core_v2, 1024-byte tail | 20170.5 | [20147.5, 20197.0] | 20022.5 | [20019.3, 20057.8] | 20106.2 |

best-observed values: d/e = 1.053 [1.051, 1.058]; h(16-byte tail)/e = 42 [42, 42]; 2e/(2h+5e) = 2.26 %.

Per-round spread of the micro measurements inside one process (typical value of the fastest 10 percent, the median and the slowest 10 percent of the rounds, median over processes):

| quantity | fastest decile of rounds | median round | slowest decile of rounds |
|---|---:|---:|---:|
| Keccak-f[1600] | 665.5 | 667.5 | 670.5 |
| h: HMAC-SHA3-256, Animagus frame, empty tail | 1358.6 | 1362.6 | 1366.6 |
| h: HMAC-SHA3-256, Animagus frame, 16-byte tail | 1360.9 | 1364.8 | 1368.8 |
| h: HMAC-SHA3-256, Concertina frame, 16-byte tail | 1361.4 | 1364.8 | 1368.8 |

### 2. Latency model against measurement (typical; h, e, d and the record latency with the same statistic)

Each process is compared with its own micro measurements (h, e, d from the same run number). Model terms: two complete HMACs in sequence, AES layers on the critical path, independent AES calls in one layer overlap, no overlap between AES and Keccak work. Layers on the critical path: Concertina 4 (32 bytes) and 5 (48 bytes, the CTR layer follows the four Feistel layers); Animagus scheduled 3 at both lengths (at 48 bytes the final head pair and the CTR layer are independent and issued together); Animagus in the repository order 3 at 32 bytes and 4 at 48 bytes (the final head pair follows the output hash, so the model leaves it exposed).

| bytes | design | direction | model | predicted | measured | measured - predicted | error |
|---:|---|---|---|---:|---:|---:|---:|
| 32 | Concertina | enc | 2h + 4e | 2856 | 2896 | 40 [37, 42] | +1.4 % [+1.3, +1.5] |
| 32 | Concertina | dec | 2h + 4e | 2856 | 2907 | 52 [49, 54] | +1.8 % [+1.7, +1.9] |
| 32 | Animagus | enc | 2h + 3e | 2822 | 2858 | 36 [33, 37] | +1.3 % [+1.2, +1.3] |
| 32 | Animagus | dec | 2h + 2d + e | 2825 | 2859 | 33 [31, 34] | +1.2 % [+1.1, +1.2] |
| 32 | Animagus, repository order | enc | 2h + 3e | 2822 | 2829 | 7 [3, 8] | +0.2 % [+0.1, +0.3] |
| 32 | Animagus, repository order | dec | 2h + 2d + e | 2825 | 2828 | 2 [-1, 5] | +0.1 % [-0.0, +0.2] |
| 48 | Concertina | enc | 2h + 5e | 2891 | 2931 | 41 [40, 42] | +1.4 % [+1.4, +1.4] |
| 48 | Concertina | dec | 2h + 5e | 2891 | 2943 | 53 [52, 53] | +1.8 % [+1.8, +1.8] |
| 48 | Animagus | enc | 2h + 3e | 2826 | 2881 | 56 [55, 56] | +2.0 % [+1.9, +2.0] |
| 48 | Animagus | dec | 2h + d + 2e | 2828 | 2878 | 50 [49, 51] | +1.8 % [+1.7, +1.8] |
| 48 | Animagus, repository order | enc | 2h + 4e | 2858 | 2879 | 22 [19, 23] | +0.8 % [+0.7, +0.8] |
| 48 | Animagus, repository order | dec | 2h + 2d + 2e | 2862 | 2882 | 20 [20, 21] | +0.7 % [+0.7, +0.7] |

### 2b. Latency model against measurement (best observed; h, e, d and the record latency with the same statistic)

Each process is compared with its own micro measurements (h, e, d from the same run number). Model terms: two complete HMACs in sequence, AES layers on the critical path, independent AES calls in one layer overlap, no overlap between AES and Keccak work. Layers on the critical path: Concertina 4 (32 bytes) and 5 (48 bytes, the CTR layer follows the four Feistel layers); Animagus scheduled 3 at both lengths (at 48 bytes the final head pair and the CTR layer are independent and issued together); Animagus in the repository order 3 at 32 bytes and 4 at 48 bytes (the final head pair follows the output hash, so the model leaves it exposed).

| bytes | design | direction | model | predicted | measured | measured - predicted | error |
|---:|---|---|---|---:|---:|---:|---:|
| 32 | Concertina | enc | 2h + 4e | 2801 | 2849 | 49 [46, 61] | +1.7 % [+1.6, +2.2] |
| 32 | Concertina | dec | 2h + 4e | 2801 | 2854 | 58 [40, 70] | +2.1 % [+1.4, +2.5] |
| 32 | Animagus | enc | 2h + 3e | 2764 | 2806 | 41 [31, 49] | +1.5 % [+1.1, +1.8] |
| 32 | Animagus | dec | 2h + 2d + e | 2768 | 2808 | 40 [29, 44] | +1.4 % [+1.1, +1.6] |
| 32 | Animagus, repository order | enc | 2h + 3e | 2764 | 2779 | 12 [7, 22] | +0.4 % [+0.2, +0.8] |
| 32 | Animagus, repository order | dec | 2h + 2d + e | 2768 | 2778 | 6 [2, 21] | +0.2 % [+0.1, +0.7] |
| 48 | Concertina | enc | 2h + 5e | 2833 | 2886 | 53 [45, 66] | +1.9 % [+1.6, +2.3] |
| 48 | Concertina | dec | 2h + 5e | 2833 | 2891 | 57 [48, 77] | +2.0 % [+1.7, +2.7] |
| 48 | Animagus | enc | 2h + 3e | 2762 | 2834 | 67 [66, 74] | +2.4 % [+2.4, +2.7] |
| 48 | Animagus | dec | 2h + d + 2e | 2763 | 2827 | 62 [56, 67] | +2.3 % [+2.0, +2.4] |
| 48 | Animagus, repository order | enc | 2h + 4e | 2794 | 2831 | 35 [27, 42] | +1.2 % [+1.0, +1.5] |
| 48 | Animagus, repository order | dec | 2h + 2d + 2e | 2797 | 2831 | 34 [26, 37] | +1.2 % [+0.9, +1.3] |

### 2c. Predicted and measured differences

Predicted from the best-observed micro values with the layer counts of table 2. conc - anim_sched: 2e (encryption) and 3e - d (decryption) at 48 bytes, e and 3e - 2d at 32 bytes. anim_repo - anim_sched: the model gives e (encryption) and d (decryption) at 48 bytes, where the scheduled order hides the final head pair behind the CTR layer, and 0 at 32 bytes, where there is no CTR layer. A measured value below the prediction means that the hardware hides part of the exposed layer without the reordering.

| bytes | op | difference | predicted | measured, typical | measured, fastest |
|---:|---|---|---:|---:|---:|
| 32 | enc | anim_repo - anim_sched | 0 | -29 [-31, -28] | -29 [-31, -26] |
| 32 | enc | conc - anim_sched | 32 | 38 [37, 39] | 39 [35, 40] |
| 32 | dec | anim_repo - anim_sched | 0 | -31 [-32, -29] | -30 [-32, -27] |
| 32 | dec | conc - anim_sched | 29 | 49 [48, 50] | 47 [47, 49] |
| 48 | enc | anim_repo - anim_sched | 32 | -2 [-4, 0] | -1 [-2, 0] |
| 48 | enc | conc - anim_sched | 64 | 50 [50, 51] | 50 [49, 52] |
| 48 | dec | anim_repo - anim_sched | 34 | 5 [4, 5] | 5 [4, 6] |
| 48 | dec | conc - anim_sched | 62 | 66 [65, 66] | 65 [65, 67] |

### 3. Single-record latency (record i+1 takes record i's output as input and as tweak), typical cycles

Encryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2896 | 2829 | 2858 | 239 | 753 | 11856 |
| 48 | 2931 | 2879 | 2881 | 241 | 1160 | 12045 |
| 64 | 2943 | 2894 | 2890 | 244 | 1578 | 12270 |
| 128 | 2963 | 2903 | 2909 | 264 | 3213 | 13312 |
| 256 | 4341 | 4289 | 4321 | 366 | 6493 | 17782 |
| 512 | 7188 | 7122 | 7169 | 621 | 13149 | 27015 |
| 1024 | 12844 | 12766 | 12791 | 1031 | 26344 | 45299 |
| 4096 | 45065 | 44991 | 45010 | 3407 | 105468 | 152724 |
| 16384 | 171229 | 171152 | 171141 | 12855 | 421898 | 577344 |

Decryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2907 | 2828 | 2859 | 240 | 753 | 11856 |
| 48 | 2943 | 2882 | 2878 | 240 | 1161 | 12051 |
| 64 | 2956 | 2896 | 2892 | 242 | 1576 | 12272 |
| 128 | 2974 | 2904 | 2910 | 265 | 3210 | 13312 |
| 256 | 4350 | 4287 | 4324 | 369 | 6490 | 17778 |
| 512 | 7198 | 7125 | 7176 | 623 | 13145 | 27013 |
| 1024 | 12852 | 12769 | 12799 | 1031 | 26342 | 45301 |
| 4096 | 45068 | 44991 | 45020 | 3408 | 105468 | 152723 |
| 16384 | 171269 | 171151 | 171186 | 12858 | 421872 | 577344 |

Best-observed latency (minimum over all rounds of the per-round fastest timing, cycles), same layout:

Encryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2849 | 2779 | 2806 | 231 | 743 | 11451 |
| 48 | 2886 | 2831 | 2834 | 233 | 1150 | 11752 |
| 64 | 2895 | 2845 | 2841 | 238 | 1560 | 11927 |
| 128 | 2915 | 2852 | 2862 | 261 | 3199 | 13031 |
| 256 | 4269 | 4218 | 4242 | 355 | 6472 | 17544 |
| 512 | 7075 | 7003 | 7036 | 607 | 13122 | 26708 |
| 1024 | 12655 | 12554 | 12593 | 1017 | 26297 | 44992 |
| 4096 | 44434 | 44318 | 44338 | 3391 | 105322 | 152083 |
| 16384 | 168634 | 168153 | 168482 | 12829 | 421291 | 575229 |

Decryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2854 | 2778 | 2808 | 229 | 744 | 11451 |
| 48 | 2891 | 2831 | 2827 | 232 | 1152 | 11757 |
| 64 | 2905 | 2846 | 2845 | 237 | 1562 | 11927 |
| 128 | 2925 | 2853 | 2863 | 260 | 3198 | 13020 |
| 256 | 4275 | 4216 | 4242 | 355 | 6472 | 17517 |
| 512 | 7082 | 7013 | 7042 | 609 | 13116 | 26736 |
| 1024 | 12663 | 12585 | 12596 | 1011 | 26297 | 45010 |
| 4096 | 44396 | 44338 | 44319 | 3391 | 105322 | 152018 |
| 16384 | 168582 | 168346 | 168443 | 12819 | 421286 | 575233 |

### 3a. Gains (positive = anim_sched faster), paired inside each round

conc - anim_sched is the end-to-end difference; anim_repo - anim_sched is the effect of issuing the last two head AES calls before CTR and the output hash. Percentages are relative to the first variant in the same round. Cycles and percent: median over processes [min, max over processes].

| op | bytes | conc - anim_sched | % of conc | anim_repo - anim_sched | % of anim_repo | conc - anim_repo | % of conc |
|---|---:|---:|---:|---:|---:|---:|---:|
| enc | 32 | 38 [37, 39] | 1.30 [1.26, 1.36] | -29 [-31, -28] | -1.01 [-1.11, -0.99] | 67 [65, 68] | 2.32 [2.25, 2.35] |
| enc | 48 | 50 [50, 51] | 1.71 [1.69, 1.73] | -2 [-4, 0] | -0.06 [-0.13, 0.01] | 52 [50, 54] | 1.78 [1.71, 1.83] |
| enc | 64 | 53 [53, 54] | 1.81 [1.80, 1.82] | 3 [2, 4] | 0.10 [0.07, 0.14] | 50 [48, 51] | 1.71 [1.65, 1.74] |
| enc | 128 | 54 [54, 55] | 1.83 [1.81, 1.85] | -6 [-7, -4] | -0.20 [-0.23, -0.13] | 60 [59, 60] | 2.02 [1.99, 2.04] |
| enc | 256 | 21 [19, 22] | 0.48 [0.43, 0.50] | -29 [-30, -29] | -0.67 [-0.70, -0.67] | 51 [48, 52] | 1.18 [1.11, 1.20] |
| enc | 512 | 18 [16, 22] | 0.25 [0.23, 0.31] | -47 [-50, -43] | -0.66 [-0.70, -0.61] | 66 [63, 66] | 0.92 [0.88, 0.92] |
| enc | 1024 | 54 [51, 60] | 0.42 [0.40, 0.47] | -20 [-27, -19] | -0.16 [-0.21, -0.15] | 77 [71, 82] | 0.60 [0.55, 0.64] |
| enc | 4096 | 43 [39, 58] | 0.10 [0.09, 0.13] | -22 [-31, 5] | -0.05 [-0.07, 0.01] | 74 [45, 84] | 0.16 [0.10, 0.19] |
| enc | 16384 | 57 [35, 64] | 0.03 [0.02, 0.04] | 0 [-119, 98] | 0.00 [-0.07, 0.06] | 68 [-34, 183] | 0.04 [-0.02, 0.11] |
| dec | 32 | 49 [48, 50] | 1.68 [1.67, 1.70] | -31 [-32, -29] | -1.08 [-1.11, -1.01] | 79 [77, 80] | 2.71 [2.66, 2.77] |
| dec | 48 | 66 [65, 66] | 2.24 [2.22, 2.26] | 5 [4, 5] | 0.16 [0.15, 0.18] | 61 [60, 62] | 2.07 [2.05, 2.09] |
| dec | 64 | 63 [63, 64] | 2.15 [2.14, 2.17] | 3 [2, 5] | 0.11 [0.07, 0.16] | 60 [59, 61] | 2.04 [2.01, 2.06] |
| dec | 128 | 64 [63, 64] | 2.14 [2.11, 2.15] | -6 [-8, -6] | -0.22 [-0.26, -0.19] | 70 [70, 71] | 2.35 [2.34, 2.37] |
| dec | 256 | 27 [25, 29] | 0.61 [0.57, 0.66] | -35 [-37, -29] | -0.82 [-0.85, -0.68] | 61 [59, 62] | 1.41 [1.35, 1.44] |
| dec | 512 | 20 [19, 22] | 0.28 [0.27, 0.30] | -52 [-54, -51] | -0.73 [-0.75, -0.71] | 74 [73, 75] | 1.02 [1.01, 1.05] |
| dec | 1024 | 54 [53, 57] | 0.42 [0.41, 0.44] | -28 [-31, -26] | -0.22 [-0.24, -0.21] | 87 [82, 90] | 0.68 [0.64, 0.70] |
| dec | 4096 | 52 [43, 58] | 0.12 [0.10, 0.13] | -34 [-39, -23] | -0.08 [-0.09, -0.05] | 86 [75, 91] | 0.19 [0.17, 0.20] |
| dec | 16384 | 62 [48, 121] | 0.04 [0.03, 0.07] | -43 [-48, -4] | -0.03 [-0.03, -0.00] | 110 [44, 137] | 0.06 [0.03, 0.08] |

### 3b. Typical against fastest trials

Same paired differences with the per-round minimum instead of the per-round median. The last column says whether the sign (which variant is ahead) is the same for both statistics in every process.

| op | bytes | difference | typical | fastest | same ordering |
|---|---:|---|---:|---:|---|
| enc | 32 | conc - anim_sched | 38 [37, 39] | 39 [35, 40] | yes |
| enc | 32 | anim_repo - anim_sched | -29 [-31, -28] | -29 [-31, -26] | yes |
| enc | 48 | conc - anim_sched | 50 [50, 51] | 50 [49, 52] | yes |
| enc | 48 | anim_repo - anim_sched | -2 [-4, 0] | -1 [-2, 0] | NO |
| enc | 64 | conc - anim_sched | 53 [53, 54] | 54 [51, 54] | yes |
| enc | 64 | anim_repo - anim_sched | 3 [2, 4] | 3 [2, 7] | yes |
| enc | 128 | conc - anim_sched | 54 [54, 55] | 56 [53, 56] | yes |
| enc | 128 | anim_repo - anim_sched | -6 [-7, -4] | -5 [-7, -4] | yes |
| enc | 256 | conc - anim_sched | 21 [19, 22] | 27 [24, 28] | yes |
| enc | 256 | anim_repo - anim_sched | -29 [-30, -29] | -30 [-31, -26] | yes |
| enc | 512 | conc - anim_sched | 18 [16, 22] | 31 [26, 34] | yes |
| enc | 512 | anim_repo - anim_sched | -47 [-50, -43] | -41 [-44, -36] | yes |
| enc | 1024 | conc - anim_sched | 54 [51, 60] | 57 [49, 61] | yes |
| enc | 1024 | anim_repo - anim_sched | -20 [-27, -19] | -21 [-22, -13] | yes |
| enc | 4096 | conc - anim_sched | 43 [39, 58] | 58 [-0, 77] | NO |
| enc | 4096 | anim_repo - anim_sched | -22 [-31, 5] | -30 [-77, 24] | yes |
| enc | 16384 | conc - anim_sched | 57 [35, 64] | 95 [1, 232] | yes |
| enc | 16384 | anim_repo - anim_sched | 0 [-119, 98] | 1 [-0, 134] | NO |
| dec | 32 | conc - anim_sched | 49 [48, 50] | 47 [47, 49] | yes |
| dec | 32 | anim_repo - anim_sched | -31 [-32, -29] | -30 [-32, -27] | yes |
| dec | 48 | conc - anim_sched | 66 [65, 66] | 65 [65, 67] | yes |
| dec | 48 | anim_repo - anim_sched | 5 [4, 5] | 5 [4, 6] | yes |
| dec | 64 | conc - anim_sched | 63 [63, 64] | 63 [61, 64] | yes |
| dec | 64 | anim_repo - anim_sched | 3 [2, 5] | 3 [1, 5] | yes |
| dec | 128 | conc - anim_sched | 64 [63, 64] | 63 [62, 65] | yes |
| dec | 128 | anim_repo - anim_sched | -6 [-8, -6] | -7 [-9, -6] | yes |
| dec | 256 | conc - anim_sched | 27 [25, 29] | 30 [26, 32] | yes |
| dec | 256 | anim_repo - anim_sched | -35 [-37, -29] | -34 [-39, -30] | yes |
| dec | 512 | conc - anim_sched | 20 [19, 22] | 32 [28, 35] | yes |
| dec | 512 | anim_repo - anim_sched | -52 [-54, -51] | -42 [-50, -41] | yes |
| dec | 1024 | conc - anim_sched | 54 [53, 57] | 63 [56, 65] | yes |
| dec | 1024 | anim_repo - anim_sched | -28 [-31, -26] | -24 [-32, -18] | yes |
| dec | 4096 | conc - anim_sched | 52 [43, 58] | 43 [20, 67] | yes |
| dec | 4096 | anim_repo - anim_sched | -34 [-39, -23] | -29 [-38, -19] | yes |
| dec | 16384 | conc - anim_sched | 62 [48, 121] | 48 [-54, 98] | NO |
| dec | 16384 | anim_repo - anim_sched | -43 [-48, -4] | -29 [-95, 54] | NO |

### 3c. Is the HCTR2 comparison fair to HCTR2? (reference over shared AES against the reference as published)

Difference = shared minus published, paired inside each round (cycles, median over processes [min, max]).

| op | bytes | ref, shared AES | ref, as published | difference | % of shared | HCTR2 tuned (own POLYVAL) |
|---|---:|---:|---:|---:|---:|---:|
| enc | 32 | 239 | 281 | -42 [-43, -34] | -17.6 [-18.0, -13.6] | 178 |
| enc | 48 | 241 | 294 | -53 [-57, -50] | -21.9 [-24.1, -20.6] | 222 |
| enc | 64 | 244 | 297 | -54 [-55, -48] | -22.2 [-22.6, -19.2] | 263 |
| enc | 128 | 264 | 316 | -52 [-52, -51] | -19.6 [-19.9, -19.3] | 442 |
| enc | 256 | 366 | 407 | -41 [-46, -38] | -11.1 [-12.7, -10.3] | 528 |
| enc | 512 | 621 | 598 | 24 [20, 25] | 3.9 [3.2, 4.0] | 813 |
| enc | 1024 | 1031 | 1001 | 31 [30, 32] | 3.0 [2.9, 3.1] | 1289 |
| enc | 4096 | 3407 | 3360 | 47 [45, 48] | 1.4 [1.3, 1.4] | 3987 |
| enc | 16384 | 12855 | 12840 | 18 [17, 19] | 0.1 [0.1, 0.1] | 14720 |
| dec | 32 | 240 | 280 | -39 [-45, -37] | -16.4 [-19.0, -15.1] | 176 |
| dec | 48 | 240 | 294 | -54 [-56, -48] | -22.4 [-23.5, -19.7] | 223 |
| dec | 64 | 242 | 297 | -55 [-56, -49] | -22.8 [-23.3, -19.8] | 262 |
| dec | 128 | 265 | 316 | -51 [-52, -44] | -19.0 [-19.9, -16.0] | 442 |
| dec | 256 | 369 | 407 | -38 [-41, -37] | -10.3 [-11.3, -10.0] | 532 |
| dec | 512 | 623 | 597 | 26 [25, 27] | 4.2 [4.0, 4.3] | 814 |
| dec | 1024 | 1031 | 1000 | 31 [28, 32] | 3.0 [2.8, 3.1] | 1289 |
| dec | 4096 | 3408 | 3361 | 47 [43, 48] | 1.4 [1.3, 1.4] | 3988 |
| dec | 16384 | 12858 | 12841 | 17 [16, 18] | 0.1 [0.1, 0.1] | 14720 |

### 3d. How often is the paired difference positive?

Per round the difference of the per-round medians of two variants; all rounds of all processes pooled. share > 0 is the fraction of rounds in which the first variant is slower; p25 and p75 are the quartiles of the pooled differences. A difference is called resolved in the text when it has the same sign in at least 80 percent of the rounds (share > 0 of at least 0.80, or at most 0.20).

| op | bytes | conc - anim_sched: median | p25 | p75 | share > 0 | anim_repo - anim_sched: median | p25 | p75 | share > 0 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| enc | 32 | 38 | 36 | 40 | 1.00 | -29 | -32 | -26 | 0.00 |
| enc | 48 | 50 | 48 | 52 | 1.00 | -2 | -4 | 0 | 0.27 |
| enc | 64 | 53 | 51 | 55 | 1.00 | 3 | 1 | 5 | 0.83 |
| enc | 128 | 54 | 52 | 56 | 1.00 | -5 | -7 | -4 | 0.05 |
| enc | 256 | 21 | 16 | 25 | 0.99 | -29 | -35 | -22 | 0.00 |
| enc | 512 | 20 | 11 | 30 | 0.94 | -46 | -54 | -36 | 0.00 |
| enc | 1024 | 54 | 43 | 65 | 1.00 | -23 | -34 | -12 | 0.08 |
| enc | 4096 | 50 | 19 | 86 | 0.87 | -15 | -51 | 15 | 0.37 |
| enc | 16384 | 48 | -68 | 201 | 0.63 | -0 | -140 | 148 | 0.48 |
| dec | 32 | 49 | 47 | 51 | 1.00 | -30 | -32 | -28 | 0.00 |
| dec | 48 | 66 | 64 | 67 | 1.00 | 5 | 3 | 6 | 0.96 |
| dec | 64 | 64 | 61 | 65 | 1.00 | 3 | 1 | 5 | 0.84 |
| dec | 128 | 64 | 61 | 65 | 1.00 | -7 | -9 | -4 | 0.02 |
| dec | 256 | 26 | 22 | 31 | 1.00 | -35 | -39 | -28 | 0.00 |
| dec | 512 | 20 | 13 | 30 | 0.98 | -52 | -59 | -45 | 0.00 |
| dec | 1024 | 55 | 47 | 66 | 1.00 | -28 | -40 | -19 | 0.05 |
| dec | 4096 | 50 | 19 | 77 | 0.87 | -34 | -67 | -8 | 0.19 |
| dec | 16384 | 94 | -37 | 214 | 0.66 | -40 | -123 | 96 | 0.42 |

### 4. Hash-cost probes (modified code paths, not conformant)

These are timing probes on modified code, not HMAC-SHA3-256 and not KMAC256. Probe 1 drops the outer permutation of the HMAC and keeps the inner one (one Keccak-f for tails up to 118 bytes, that is records up to 150 bytes, and two at 256 bytes); probe 2 drops every permutation but keeps the framing, the absorption and all other code, so the AES work and the remaining overhead are what is left. Gains are conc - anim_sched, paired inside each round.

| op | bytes | Keccak-f per hash | Concertina | Animagus scheduled | conc - anim_sched | % of conc | anim_repo - anim_sched |
|---|---:|---|---:|---:|---:|---:|---:|
| enc | 32 | 2 (HMAC, as specified) | 2896 | 2858 | 38 [37, 39] | 1.3 [1.3, 1.4] | -29 [-31, -28] |
| enc | 32 | 1 (probe 1) | 1541 | 1504 | 38 [35, 38] | 2.4 [2.3, 2.5] | -30 [-33, -27] |
| enc | 32 | 0 (probe 2) | 207 | 185 | 23 [22, 23] | 11.0 [10.8, 11.1] | -5 [-7, -5] |
| enc | 48 | 2 (HMAC, as specified) | 2931 | 2881 | 50 [50, 51] | 1.7 [1.7, 1.7] | -2 [-4, 0] |
| enc | 48 | 1 (probe 1) | 1577 | 1528 | 48 [48, 49] | 3.1 [3.0, 3.1] | -3 [-5, -2] |
| enc | 48 | 0 (probe 2) | 246 | 179 | 66 [66, 66] | 27.0 [27.0, 27.0] | 15 [14, 15] |
| enc | 64 | 2 (HMAC, as specified) | 2943 | 2890 | 53 [53, 54] | 1.8 [1.8, 1.8] | 3 [2, 4] |
| enc | 64 | 1 (probe 1) | 1589 | 1538 | 51 [51, 52] | 3.2 [3.2, 3.3] | 2 [2, 3] |
| enc | 64 | 0 (probe 2) | 244 | 185 | 60 [59, 60] | 24.4 [24.3, 24.4] | -3 [-4, -2] |
| enc | 256 | 3 (HMAC, as specified) | 4341 | 4321 | 21 [19, 22] | 0.5 [0.4, 0.5] | -29 [-30, -29] |
| enc | 256 | 2 (probe 1) | 2986 | 2967 | 20 [19, 21] | 0.7 [0.6, 0.7] | -31 [-34, -29] |
| enc | 256 | 0 (probe 2) | 347 | 316 | 31 [30, 31] | 9.0 [8.7, 9.1] | -3 [-4, -1] |
| dec | 32 | 2 (HMAC, as specified) | 2907 | 2859 | 49 [48, 50] | 1.7 [1.7, 1.7] | -31 [-32, -29] |
| dec | 32 | 1 (probe 1) | 1553 | 1505 | 48 [48, 49] | 3.1 [3.1, 3.1] | -30 [-31, -29] |
| dec | 32 | 0 (probe 2) | 210 | 185 | 25 [24, 25] | 11.8 [11.5, 12.1] | -7 [-8, -6] |
| dec | 48 | 2 (HMAC, as specified) | 2943 | 2878 | 66 [65, 66] | 2.2 [2.2, 2.3] | 5 [4, 5] |
| dec | 48 | 1 (probe 1) | 1588 | 1525 | 64 [64, 65] | 4.0 [4.0, 4.1] | 3 [2, 3] |
| dec | 48 | 0 (probe 2) | 263 | 179 | 84 [84, 84] | 31.9 [31.8, 31.9] | 12 [11, 13] |
| dec | 64 | 2 (HMAC, as specified) | 2956 | 2892 | 63 [63, 64] | 2.1 [2.1, 2.2] | 3 [2, 5] |
| dec | 64 | 1 (probe 1) | 1602 | 1539 | 62 [61, 63] | 3.9 [3.8, 3.9] | 3 [2, 3] |
| dec | 64 | 0 (probe 2) | 249 | 186 | 63 [63, 63] | 25.3 [25.2, 25.4] | 2 [2, 2] |
| dec | 256 | 3 (HMAC, as specified) | 4350 | 4324 | 27 [25, 29] | 0.6 [0.6, 0.7] | -35 [-37, -29] |
| dec | 256 | 2 (probe 1) | 2996 | 2968 | 27 [27, 29] | 0.9 [0.9, 1.0] | -36 [-39, -33] |
| dec | 256 | 0 (probe 2) | 348 | 315 | 33 [32, 34] | 9.6 [9.1, 9.7] | -2 [-2, -1] |

### 5. Ratio of Animagus (scheduled) to HCTR2 variants, latency, typical, ratio of the per-process values

| op | bytes | anim_sched / HCTR2 ref (CLMUL) | anim_sched / HCTR2 ref (generic POLYVAL) | anim_sched / HCTR2 tuned (64-bit multiplication POLYVAL) | conc / HCTR2 ref (CLMUL) |
|---|---:|---:|---:|---:|---:|
| enc | 32 | 12.0 [11.5, 12.0] | 3.80 [3.74, 3.94] | 8.32 [8.32, 8.33] | 12.1 [11.7, 12.1] |
| enc | 48 | 11.9 [11.8, 12.1] | 2.48 [2.44, 2.58] | 6.34 [6.34, 6.34] | 12.2 [12.0, 12.3] |
| enc | 64 | 11.9 [11.6, 11.9] | 1.83 [1.80, 1.90] | 5.08 [5.08, 5.08] | 12.1 [11.8, 12.1] |
| enc | 128 | 11.0 [11.0, 11.1] | 0.91 [0.89, 0.95] | 2.82 [2.82, 2.82] | 11.2 [11.2, 11.3] |
| enc | 256 | 11.8 [11.7, 12.0] | 0.67 [0.65, 0.70] | 2.20 [2.20, 2.20] | 11.8 [11.8, 12.0] |
| enc | 512 | 11.5 [11.5, 11.6] | 0.55 [0.53, 0.57] | 1.86 [1.86, 1.86] | 11.6 [11.5, 11.6] |
| enc | 1024 | 12.4 [12.4, 12.4] | 0.49 [0.48, 0.51] | 1.68 [1.67, 1.68] | 12.5 [12.4, 12.5] |
| enc | 4096 | 13.2 [13.2, 13.2] | 0.43 [0.42, 0.45] | 1.49 [1.49, 1.49] | 13.2 [13.2, 13.2] |
| enc | 16384 | 13.3 [13.3, 13.3] | 0.41 [0.40, 0.43] | 1.42 [1.42, 1.42] | 13.3 [13.3, 13.3] |
| dec | 32 | 11.9 [11.8, 12.1] | 3.80 [3.72, 3.92] | 8.33 [8.33, 8.34] | 12.1 [12.0, 12.3] |
| dec | 48 | 12.0 [11.7, 12.1] | 2.48 [2.43, 2.57] | 6.33 [6.32, 6.33] | 12.3 [12.0, 12.4] |
| dec | 64 | 11.9 [11.6, 12.0] | 1.83 [1.80, 1.91] | 5.08 [5.08, 5.08] | 12.2 [11.9, 12.2] |
| dec | 128 | 11.0 [10.7, 11.1] | 0.91 [0.89, 0.95] | 2.83 [2.83, 2.83] | 11.2 [10.9, 11.3] |
| dec | 256 | 11.7 [11.7, 11.8] | 0.67 [0.65, 0.70] | 2.20 [2.20, 2.20] | 11.8 [11.8, 11.9] |
| dec | 512 | 11.5 [11.5, 11.5] | 0.55 [0.53, 0.57] | 1.86 [1.86, 1.86] | 11.6 [11.5, 11.6] |
| dec | 1024 | 12.4 [12.4, 12.4] | 0.49 [0.48, 0.51] | 1.68 [1.68, 1.68] | 12.5 [12.4, 12.5] |
| dec | 4096 | 13.2 [13.2, 13.2] | 0.43 [0.42, 0.45] | 1.49 [1.49, 1.49] | 13.2 [13.2, 13.2] |
| dec | 16384 | 13.3 [13.3, 13.3] | 0.41 [0.40, 0.43] | 1.42 [1.42, 1.42] | 13.3 [13.3, 13.3] |

Latency at 16 KiB, typical cycles, per process (to see whether the order of the modes is stable):

| op | process | anim_sched | conc | HCTR2 ref generic | HCTR2 tuned 64-bit mult. | HCTR2 ref CLMUL |
|---|---:|---:|---:|---:|---:|---:|
| enc | 1 | 171228 | 171272 | 419373 | 120230 | 12857 |
| enc | 2 | 171133 | 171228 | 431467 | 120268 | 12855 |
| enc | 3 | 171200 | 171239 | 421898 | 120248 | 12858 |
| enc | 4 | 171141 | 171229 | 402579 | 120262 | 12855 |
| enc | 5 | 171131 | 171190 | 430703 | 120230 | 12855 |
| dec | 1 | 171179 | 171280 | 419373 | 120248 | 12858 |
| dec | 2 | 171128 | 171296 | 431469 | 120234 | 12858 |
| dec | 3 | 171201 | 171238 | 421872 | 120235 | 12860 |
| dec | 4 | 171186 | 171269 | 402579 | 120229 | 12857 |
| dec | 5 | 171186 | 171237 | 430704 | 120234 | 12855 |

### 6. Throughput, independent records (typical cycles per byte)

Encryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | HCTR2 64-bit mult. POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 32 | 90.43 | 87.75 | 88.87 | 3.42 | 21.22 | 9.67 | 370.85 |
| 48 | 61.03 | 59.63 | 59.76 | 2.49 | 22.66 | 8.79 | 251.38 |
| 64 | 45.95 | 44.83 | 44.90 | 2.09 | 23.60 | 8.38 | 191.84 |
| 128 | 23.13 | 22.61 | 22.66 | 1.61 | 24.57 | 7.84 | 103.75 |
| 256 | 16.96 | 16.74 | 16.87 | 1.18 | 25.11 | 7.56 | 69.89 |
| 512 | 14.04 | 13.90 | 13.99 | 1.03 | 25.56 | 7.48 | 52.90 |
| 1024 | 12.54 | 12.46 | 12.49 | 0.89 | 25.67 | 7.43 | 44.30 |
| 4096 | 11.00 | 10.98 | 10.99 | 0.80 | 25.75 | 7.37 | 37.31 |
| 16384 | 10.45 | 10.45 | 10.45 | 0.78 | 25.76 | 7.34 | 35.25 |

Decryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | HCTR2 64-bit mult. POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 32 | 90.77 | 87.72 | 88.81 | 3.46 | 21.28 | 9.67 | 370.94 |
| 48 | 61.25 | 59.65 | 59.67 | 2.48 | 22.69 | 8.79 | 251.34 |
| 64 | 46.14 | 44.88 | 44.90 | 2.10 | 23.52 | 8.38 | 191.86 |
| 128 | 23.21 | 22.62 | 22.68 | 1.61 | 24.56 | 7.83 | 103.92 |
| 256 | 16.99 | 16.73 | 16.88 | 1.19 | 25.10 | 7.56 | 69.65 |
| 512 | 14.06 | 13.91 | 14.01 | 1.03 | 25.56 | 7.48 | 52.86 |
| 1024 | 12.55 | 12.47 | 12.50 | 0.89 | 25.67 | 7.43 | 44.33 |
| 4096 | 11.00 | 10.98 | 10.99 | 0.80 | 25.75 | 7.37 | 37.32 |
| 16384 | 10.45 | 10.45 | 10.45 | 0.78 | 25.76 | 7.34 | 35.26 |

Paired throughput difference conc - anim_sched, cycles per byte and percent of conc (median over processes [min, max]):

| op | bytes | conc - anim_sched | % of conc | anim_repo - anim_sched | % of anim_repo |
|---|---:|---:|---:|---:|---:|
| enc | 32 | 1.605 [1.580, 1.615] | 1.77 [1.74, 1.78] | -1.085 [-1.140, -1.080] | -1.24 [-1.30, -1.23] |
| enc | 48 | 1.270 [1.260, 1.285] | 2.08 [2.06, 2.11] | -0.120 [-0.135, -0.120] | -0.20 [-0.23, -0.20] |
| enc | 64 | 1.060 [1.040, 1.070] | 2.31 [2.26, 2.33] | -0.080 [-0.090, -0.050] | -0.18 [-0.20, -0.11] |
| enc | 128 | 0.470 [0.460, 0.470] | 2.03 [1.99, 2.03] | -0.050 [-0.060, -0.050] | -0.22 [-0.27, -0.22] |
| enc | 256 | 0.090 [0.090, 0.095] | 0.53 [0.53, 0.56] | -0.115 [-0.130, -0.110] | -0.69 [-0.77, -0.66] |
| enc | 512 | 0.040 [0.030, 0.045] | 0.29 [0.21, 0.32] | -0.090 [-0.110, -0.090] | -0.65 [-0.79, -0.65] |
| enc | 1024 | 0.050 [0.050, 0.060] | 0.40 [0.40, 0.48] | -0.030 [-0.030, -0.020] | -0.24 [-0.24, -0.16] |
| enc | 4096 | 0.010 [0.010, 0.015] | 0.09 [0.09, 0.14] | -0.010 [-0.010, 0.000] | -0.09 [-0.09, 0.00] |
| enc | 16384 | 0.010 [0.000, 0.010] | 0.10 [0.00, 0.10] | 0.000 [0.000, 0.010] | 0.00 [0.00, 0.10] |
| dec | 32 | 1.955 [1.940, 1.980] | 2.16 [2.14, 2.18] | -1.090 [-1.120, -1.060] | -1.24 [-1.28, -1.21] |
| dec | 48 | 1.600 [1.595, 1.610] | 2.61 [2.61, 2.63] | 0.000 [-0.010, 0.010] | 0.00 [-0.02, 0.02] |
| dec | 64 | 1.230 [1.220, 1.245] | 2.67 [2.64, 2.70] | -0.030 [-0.040, -0.020] | -0.07 [-0.09, -0.04] |
| dec | 128 | 0.540 [0.530, 0.550] | 2.33 [2.28, 2.37] | -0.050 [-0.065, -0.050] | -0.22 [-0.29, -0.22] |
| dec | 256 | 0.110 [0.105, 0.120] | 0.65 [0.62, 0.71] | -0.140 [-0.140, -0.130] | -0.84 [-0.84, -0.78] |
| dec | 512 | 0.050 [0.040, 0.050] | 0.36 [0.28, 0.36] | -0.105 [-0.110, -0.100] | -0.76 [-0.79, -0.72] |
| dec | 1024 | 0.060 [0.050, 0.060] | 0.48 [0.40, 0.48] | -0.030 [-0.035, -0.030] | -0.24 [-0.28, -0.24] |
| dec | 4096 | 0.010 [0.010, 0.020] | 0.09 [0.09, 0.18] | -0.010 [-0.010, -0.005] | -0.09 [-0.09, -0.05] |
| dec | 16384 | 0.010 [0.000, 0.010] | 0.10 [0.00, 0.10] | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] |

Throughput at 16 KiB per process (typical cycles per byte):

| op | process | anim_sched | conc | HCTR2 ref generic | HCTR2 tuned 64-bit mult. | HCTR2 ref CLMUL |
|---|---:|---:|---:|---:|---:|---:|
| enc | 1 | 10.450 | 10.450 | 25.600 | 7.340 | 0.780 |
| enc | 2 | 10.450 | 10.450 | 26.330 | 7.340 | 0.780 |
| enc | 3 | 10.450 | 10.450 | 25.760 | 7.340 | 0.780 |
| enc | 4 | 10.450 | 10.450 | 24.580 | 7.340 | 0.780 |
| enc | 5 | 10.450 | 10.450 | 26.290 | 7.340 | 0.780 |
| dec | 1 | 10.450 | 10.450 | 25.605 | 7.340 | 0.780 |
| dec | 2 | 10.450 | 10.450 | 26.330 | 7.340 | 0.780 |
| dec | 3 | 10.450 | 10.460 | 25.760 | 7.340 | 0.780 |
| dec | 4 | 10.450 | 10.460 | 24.580 | 7.340 | 0.780 |
| dec | 5 | 10.450 | 10.450 | 26.290 | 7.340 | 0.780 |

### 7. Key setup

| design | cycles | microseconds |
|---|---:|---:|
| Animagus (harness, repository KDF) | 44461 [43921, 45395] | 9.6 |
| Concertina (x86 port) | 51787 [50988, 52951] | 11.2 |
| HCTR2 tuned (AES-NI key schedule) | 3668 [3424, 3888] | 0.8 |
| HCTR2 reference over shared AES (its own key setup) | 507 [506, 511] | 0.1 |
| HCTR2 reference as published | 502 [497, 503] | 0.1 |
| Animagus library animagus_init | 51386 [50501, 52654] | 11.1 |

### 8. 48-byte experiment, raw repetitions (real HMAC, ready key, direct 16-byte tweak)

All 6000 timings per variant and process are kept in repetition order. Repetition b of one round was timed for the three variants one after the other (rotating and reversing order), on the same start inputs and buffer address, so the timings with the same b and round form a triple measured within about 100 microseconds.

Pooled timings of all rounds and processes (cycles per record):

| op | variant | repetitions | median | p10 | p90 | minimum |
|---|---|---:|---:|---:|---:|---:|
| enc | anim_repo | 15000 | 2880 | 2859 | 2905 | 2821 |
| enc | anim_sched | 15000 | 2882 | 2860 | 2906 | 2827 |
| enc | conc | 15000 | 2931 | 2911 | 2957 | 2879 |
| dec | anim_repo | 15000 | 2882 | 2861 | 2907 | 2829 |
| dec | anim_sched | 15000 | 2877 | 2856 | 2903 | 2823 |
| dec | conc | 15000 | 2943 | 2921 | 2968 | 2884 |

Differences within a triple (first minus second variant, positive = second variant faster), pooled over all triples: median, 25th and 75th percentile, share of triples with a positive difference; and the median of each process's triples, median [min, max] over processes.

| op | difference | triples | median | p25 | p75 | positive share | per-process median [min, max] |
|---|---|---:|---:|---:|---:|---:|---:|
| enc | conc - anim_sched | 15000 | 50 | 44 | 57 | 98 % | 50 [49, 51] |
| enc | anim_repo - anim_sched | 15000 | -2 | -8 | 4 | 42 % | -2 [-3, 0] |
| enc | conc - anim_repo | 15000 | 52 | 46 | 58 | 98 % | 52 [50, 53] |
| dec | conc - anim_sched | 15000 | 66 | 59 | 72 | 98 % | 66 [65, 66] |
| dec | anim_repo - anim_sched | 15000 | 5 | -2 | 11 | 70 % | 5 [4, 5] |
| dec | conc - anim_repo | 15000 | 61 | 55 | 67 | 98 % | 61 [61, 61] |

