## AES-128

Machine: Intel(R) Core(TM) i7-10750H CPU @ 2.60GHz, kernel 6.18.58.1-microsoft-standard-WSL2, hypervisor flag set, 12 CPUs online, gcc 15.2.0. TSC 2.59 GHz (1 cycle = 0.386 ns). CPU pinning: verified in every process (affinity mask of one CPU, sched_getcpu equal to it at start); CPU 1.

3 processes x 100 rounds. In every round each configuration is timed 60 times; per round we keep the minimum (fastest) and the median (typical) of the repetitions. Variants of one group are timed back to back on identical start inputs, buffer address and chain length, in a rotating and reversing order. Tables show the median over processes and, in brackets, the [min, max] over processes.

Completeness check: all expected processes, sections, configurations and samples are present.

### 1. e, d and h

| quantity | typical | typical [min, max] over processes | best observed | best [min, max] over processes | per-round fastest |
|---|---:|---:|---:|---:|---:|
| e: AES forward, one block | 22.6 | [22.6, 22.6] | 22.0 | [22.0, 22.4] | 22.5 |
| d: AES inverse, one block | 22.8 | [22.7, 22.8] | 22.2 | [22.1, 22.5] | 22.7 |
| two independent forward blocks under two keys | 22.7 | [22.7, 22.7] | 22.2 | [22.1, 22.6] | 22.6 |
| two independent inverse blocks under two keys | 22.7 | [22.7, 22.7] | 22.1 | [22.1, 22.6] | 22.6 |
| Keccak-f[1600] | 903.2 | [902.6, 903.4] | 883.0 | [882.7, 900.7] | 900.9 |
| h: HMAC-SHA3-256, Animagus frame, empty tail | 1851.1 | [1811.6, 1852.3] | 1808.8 | [1804.7, 1844.8] | 1846.7 |
| h: HMAC-SHA3-256, Animagus frame, 16-byte tail | 1866.4 | [1861.6, 1868.6] | 1824.5 | [1820.8, 1859.7] | 1861.0 |
| h: HMAC-SHA3-256, Animagus frame, 64-byte tail | 1905.1 | [1903.6, 1908.8] | 1864.5 | [1859.7, 1899.3] | 1900.0 |
| h: HMAC-SHA3-256, Animagus frame, 1024-byte tail | 9008.3 | [9007.7, 9032.3] | 8822.7 | [8815.3, 8977.3] | 8984.7 |
| h: HMAC-SHA3-256, Concertina frame, empty tail | 1860.7 | [1857.9, 1863.7] | 1821.5 | [1814.7, 1853.7] | 1855.8 |
| h: HMAC-SHA3-256, Concertina frame, 16-byte tail | 1876.9 | [1875.4, 1879.6] | 1836.7 | [1833.0, 1869.7] | 1872.0 |
| h: HMAC-SHA3-256, Concertina frame, 64-byte tail | 1917.7 | [1917.6, 1922.2] | 1877.2 | [1872.2, 1909.5] | 1911.7 |
| h: HMAC-SHA3-256, Concertina frame, 1024-byte tail | 9021.0 | [9020.7, 9047.3] | 8986.0 | [8830.7, 8987.3] | 8994.0 |
| h: Animagus repository's own hmac_sha3_256_core_v2, empty tail | 3767.2 | [3765.2, 3768.2] | 3721.2 | [3649.2, 3735.2] | 3741.8 |
| h: Animagus repository's own hmac_sha3_256_core_v2, 16-byte tail | 3798.5 | [3797.1, 3800.6] | 3765.0 | [3697.6, 3780.8] | 3784.0 |
| h: Animagus repository's own hmac_sha3_256_core_v2, 1024-byte tail | 15243.3 | [15242.7, 15250.2] | 14874.7 | [14856.7, 15155.3] | 15180.0 |

best-observed values: d/e = 1.005 [1.002, 1.010]; h(16-byte tail)/e = 83 [83, 83]; 2e/(2h+5e) = 1.17 %.

Per-round spread of the micro measurements inside one process (typical value of the fastest 10 percent, the median and the slowest 10 percent of the rounds, median over processes):

| quantity | fastest decile of rounds | median round | slowest decile of rounds |
|---|---:|---:|---:|
| Keccak-f[1600] | 885.7 | 903.2 | 941.5 |
| h: HMAC-SHA3-256, Animagus frame, empty tail | 1815.1 | 1851.1 | 1929.2 |
| h: HMAC-SHA3-256, Animagus frame, 16-byte tail | 1831.0 | 1866.4 | 1944.7 |
| h: HMAC-SHA3-256, Concertina frame, 16-byte tail | 1876.1 | 1876.9 | 1955.3 |

### 2. Latency model against measurement (typical; h, e, d and the record latency with the same statistic)

Each process is compared with its own micro measurements (h, e, d from the same run number). Model terms: two complete HMACs in sequence, AES layers on the critical path, independent AES calls in one layer overlap, no overlap between AES and Keccak work. Layers on the critical path: Concertina 4 (32 bytes) and 5 (48 bytes, the CTR layer follows the four Feistel layers); Animagus scheduled 3 at both lengths (at 48 bytes the final head pair and the CTR layer are independent and issued together); Animagus in the repository order 3 at 32 bytes and 4 at 48 bytes (the final head pair follows the output hash, so the model leaves it exposed).

| bytes | design | direction | model | predicted | measured | measured - predicted | error |
|---:|---|---|---|---:|---:|---:|---:|
| 32 | Concertina | enc | 2h + 4e | 3812 | 3889 | 79 [71, 99] | +2.1 % [+1.9, +2.6] |
| 32 | Concertina | dec | 2h + 4e | 3812 | 3889 | 78 [71, 99] | +2.1 % [+1.9, +2.6] |
| 32 | Animagus | enc | 2h + 3e | 3770 | 3860 | 92 [88, 169] | +2.4 % [+2.3, +4.6] |
| 32 | Animagus | dec | 2h + 2d + e | 3770 | 3865 | 94 [92, 173] | +2.5 % [+2.4, +4.7] |
| 32 | Animagus, repository order | enc | 2h + 3e | 3770 | 3866 | 104 [93, 174] | +2.8 % [+2.5, +4.7] |
| 32 | Animagus, repository order | dec | 2h + 2d + e | 3770 | 3864 | 99 [91, 172] | +2.6 % [+2.4, +4.7] |
| 48 | Concertina | enc | 2h + 5e | 3867 | 3946 | 76 [74, 96] | +2.0 % [+1.9, +2.5] |
| 48 | Concertina | dec | 2h + 5e | 3867 | 3946 | 75 [74, 94] | +1.9 % [+1.9, +2.4] |
| 48 | Animagus | enc | 2h + 3e | 3801 | 3916 | 116 [111, 125] | +3.1 % [+2.9, +3.3] |
| 48 | Animagus | dec | 2h + d + 2e | 3801 | 3917 | 117 [112, 126] | +3.1 % [+2.9, +3.3] |
| 48 | Animagus, repository order | enc | 2h + 4e | 3823 | 3919 | 102 [92, 104] | +2.7 % [+2.4, +2.7] |
| 48 | Animagus, repository order | dec | 2h + 2d + 2e | 3823 | 3917 | 99 [89, 103] | +2.6 % [+2.3, +2.7] |

### 2b. Latency model against measurement (best observed; h, e, d and the record latency with the same statistic)

Each process is compared with its own micro measurements (h, e, d from the same run number). Model terms: two complete HMACs in sequence, AES layers on the critical path, independent AES calls in one layer overlap, no overlap between AES and Keccak work. Layers on the critical path: Concertina 4 (32 bytes) and 5 (48 bytes, the CTR layer follows the four Feistel layers); Animagus scheduled 3 at both lengths (at 48 bytes the final head pair and the CTR layer are independent and issued together); Animagus in the repository order 3 at 32 bytes and 4 at 48 bytes (the final head pair follows the output hash, so the model leaves it exposed).

| bytes | design | direction | model | predicted | measured | measured - predicted | error |
|---:|---|---|---|---:|---:|---:|---:|
| 32 | Concertina | enc | 2h + 4e | 3731 | 3808 | 77 [30, 89] | +2.1 % [+0.8, +2.4] |
| 32 | Concertina | dec | 2h + 4e | 3731 | 3807 | 76 [31, 85] | +2.0 % [+0.8, +2.3] |
| 32 | Animagus | enc | 2h + 3e | 3684 | 3779 | 95 [24, 104] | +2.6 % [+0.6, +2.8] |
| 32 | Animagus | dec | 2h + 2d + e | 3684 | 3784 | 100 [27, 107] | +2.7 % [+0.7, +2.9] |
| 32 | Animagus, repository order | enc | 2h + 3e | 3684 | 3785 | 100 [36, 110] | +2.7 % [+0.9, +3.0] |
| 32 | Animagus, repository order | dec | 2h + 2d + e | 3684 | 3784 | 100 [31, 107] | +2.7 % [+0.8, +2.9] |
| 48 | Concertina | enc | 2h + 5e | 3783 | 3862 | 79 [25, 80] | +2.1 % [+0.6, +2.1] |
| 48 | Concertina | dec | 2h + 5e | 3783 | 3861 | 78 [28, 78] | +2.1 % [+0.7, +2.1] |
| 48 | Animagus | enc | 2h + 3e | 3715 | 3832 | 115 [45, 126] | +3.1 % [+1.2, +3.4] |
| 48 | Animagus | dec | 2h + d + 2e | 3715 | 3836 | 117 [49, 128] | +3.2 % [+1.3, +3.4] |
| 48 | Animagus, repository order | enc | 2h + 4e | 3737 | 3835 | 98 [33, 104] | +2.6 % [+0.9, +2.8] |
| 48 | Animagus, repository order | dec | 2h + 2d + 2e | 3737 | 3835 | 96 [32, 105] | +2.6 % [+0.8, +2.8] |

### 2c. Predicted and measured differences

Predicted from the best-observed micro values with the layer counts of table 2. conc - anim_sched: 2e (encryption) and 3e - d (decryption) at 48 bytes, e and 3e - 2d at 32 bytes. anim_repo - anim_sched: the model gives e (encryption) and d (decryption) at 48 bytes, where the scheduled order hides the final head pair behind the CTR layer, and 0 at 32 bytes, where there is no CTR layer. A measured value below the prediction means that the hardware hides part of the exposed layer without the reordering.

| bytes | op | difference | predicted | measured, typical | measured, fastest |
|---:|---|---|---:|---:|---:|
| 32 | enc | anim_repo - anim_sched | 0 | 6 [5, 12] | 5 [5, 12] |
| 32 | enc | conc - anim_sched | 22 | 29 [25, 49] | 29 [25, 48] |
| 32 | dec | anim_repo - anim_sched | 0 | -1 [-1, 4] | -1 [-1, 5] |
| 32 | dec | conc - anim_sched | 22 | 24 [20, 46] | 25 [20, 46] |
| 48 | enc | anim_repo - anim_sched | 22 | 3 [1, 9] | 4 [2, 10] |
| 48 | enc | conc - anim_sched | 44 | 30 [24, 46] | 33 [26, 47] |
| 48 | dec | anim_repo - anim_sched | 22 | -0 [-0, 5] | 0 [-0, 6] |
| 48 | dec | conc - anim_sched | 44 | 29 [22, 43] | 30 [22, 44] |

### 3. Single-record latency (record i+1 takes record i's output as input and as tweak), typical cycles

Encryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 3889 | 3866 | 3860 | 122 | 530 | 9521 |
| 48 | 3946 | 3919 | 3916 | 126 | 835 | 9661 |
| 64 | 3994 | 3964 | 3964 | 129 | 1150 | 9808 |
| 128 | 4102 | 4064 | 4067 | 154 | 2386 | 10216 |
| 256 | 6193 | 6143 | 6141 | 242 | 4976 | 13754 |
| 512 | 10383 | 10298 | 10294 | 415 | 9969 | 20758 |
| 1024 | 18636 | 18556 | 18553 | 742 | 19930 | 34819 |
| 4096 | 66270 | 66126 | 66108 | 2731 | 79548 | 115436 |
| 16384 | 252253 | 252192 | 252198 | 10698 | 317873 | 431874 |

Decryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 3889 | 3864 | 3865 | 122 | 529 | 9543 |
| 48 | 3946 | 3917 | 3917 | 126 | 836 | 9679 |
| 64 | 3992 | 3961 | 3966 | 128 | 1151 | 9822 |
| 128 | 4095 | 4063 | 4070 | 154 | 2386 | 10229 |
| 256 | 6181 | 6138 | 6141 | 242 | 4978 | 13768 |
| 512 | 10339 | 10285 | 10287 | 414 | 9975 | 20771 |
| 1024 | 18620 | 18547 | 18549 | 742 | 19936 | 34824 |
| 4096 | 66238 | 66121 | 66093 | 2729 | 79564 | 115410 |
| 16384 | 252227 | 252186 | 252191 | 10699 | 317864 | 431841 |

Best-observed latency (minimum over all rounds of the per-round fastest timing, cycles), same layout:

Encryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 3808 | 3785 | 3779 | 119 | 518 | 9284 |
| 48 | 3862 | 3835 | 3832 | 123 | 816 | 9413 |
| 64 | 3909 | 3878 | 3878 | 126 | 1124 | 9545 |
| 128 | 4011 | 3980 | 3980 | 151 | 2333 | 9955 |
| 256 | 6053 | 6005 | 6001 | 236 | 4868 | 13414 |
| 512 | 10111 | 10043 | 10050 | 405 | 9743 | 20263 |
| 1024 | 18199 | 18111 | 18110 | 726 | 19489 | 33920 |
| 4096 | 64742 | 64624 | 64612 | 2648 | 77848 | 112820 |
| 16384 | 247000 | 246884 | 246892 | 10432 | 311286 | 422688 |

Decryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 3807 | 3784 | 3784 | 119 | 517 | 9290 |
| 48 | 3861 | 3835 | 3836 | 123 | 817 | 9432 |
| 64 | 3907 | 3876 | 3880 | 126 | 1123 | 9560 |
| 128 | 4004 | 3974 | 3983 | 151 | 2332 | 9966 |
| 256 | 6034 | 6000 | 6008 | 236 | 4868 | 13425 |
| 512 | 10107 | 10052 | 10057 | 405 | 9745 | 20268 |
| 1024 | 18163 | 18115 | 18111 | 726 | 19488 | 33948 |
| 4096 | 64610 | 64626 | 64616 | 2648 | 77852 | 112818 |
| 16384 | 246910 | 246930 | 246922 | 10432 | 311210 | 422700 |

### 3a. Gains (positive = anim_sched faster), paired inside each round

conc - anim_sched is the end-to-end difference; anim_repo - anim_sched is the effect of issuing the last two head AES calls before CTR and the output hash. Percentages are relative to the first variant in the same round. Cycles and percent: median over processes [min, max over processes].

| op | bytes | conc - anim_sched | % of conc | anim_repo - anim_sched | % of anim_repo | conc - anim_repo | % of conc |
|---|---:|---:|---:|---:|---:|---:|---:|
| enc | 32 | 29 [25, 49] | 0.74 [0.64, 1.25] | 6 [5, 12] | 0.14 [0.14, 0.32] | 23 [19, 37] | 0.60 [0.50, 0.93] |
| enc | 48 | 30 [24, 46] | 0.75 [0.60, 1.15] | 3 [1, 9] | 0.07 [0.03, 0.22] | 27 [23, 37] | 0.68 [0.57, 0.93] |
| enc | 64 | 31 [29, 52] | 0.77 [0.72, 1.30] | 0 [-1, 5] | 0.00 [-0.03, 0.13] | 31 [30, 48] | 0.77 [0.76, 1.18] |
| enc | 128 | 35 [34, 58] | 0.85 [0.83, 1.39] | -3 [-3, 2] | -0.07 [-0.08, 0.05] | 38 [37, 55] | 0.93 [0.90, 1.34] |
| enc | 256 | 52 [51, 78] | 0.84 [0.82, 1.25] | 2 [2, 4] | 0.04 [0.03, 0.06] | 50 [49, 75] | 0.81 [0.79, 1.20] |
| enc | 512 | 87 [56, 90] | 0.83 [0.54, 0.86] | 3 [3, 4] | 0.03 [0.03, 0.04] | 80 [53, 86] | 0.77 [0.50, 0.81] |
| enc | 1024 | 80 [75, 104] | 0.43 [0.40, 0.56] | 2 [2, 3] | 0.01 [0.01, 0.02] | 78 [71, 102] | 0.42 [0.38, 0.54] |
| enc | 4096 | 164 [145, 173] | 0.24 [0.22, 0.26] | 5 [4, 8] | 0.01 [0.01, 0.01] | 154 [141, 178] | 0.23 [0.21, 0.27] |
| enc | 16384 | -24 [-24, 40] | -0.01 [-0.01, 0.02] | -18 [-19, -16] | -0.01 [-0.01, -0.01] | 10 [8, 60] | 0.00 [0.00, 0.02] |
| dec | 32 | 24 [20, 46] | 0.62 [0.51, 1.17] | -1 [-1, 4] | -0.02 [-0.02, 0.11] | 25 [21, 42] | 0.64 [0.54, 1.06] |
| dec | 48 | 29 [22, 43] | 0.73 [0.55, 1.09] | -0 [-0, 5] | -0.01 [-0.01, 0.13] | 29 [22, 38] | 0.74 [0.56, 0.96] |
| dec | 64 | 26 [22, 45] | 0.65 [0.55, 1.13] | -5 [-5, 0] | -0.12 [-0.12, 0.01] | 31 [27, 45] | 0.77 [0.68, 1.11] |
| dec | 128 | 23 [23, 46] | 0.57 [0.56, 1.12] | -9 [-9, -6] | -0.22 [-0.22, -0.14] | 32 [32, 52] | 0.79 [0.78, 1.26] |
| dec | 256 | 38 [37, 61] | 0.61 [0.60, 0.98] | -4 [-4, -3] | -0.06 [-0.07, -0.05] | 42 [41, 64] | 0.67 [0.67, 1.03] |
| dec | 512 | 45 [44, 78] | 0.43 [0.42, 0.75] | -4 [-4, -3] | -0.03 [-0.03, -0.03] | 50 [48, 80] | 0.48 [0.46, 0.76] |
| dec | 1024 | 65 [61, 93] | 0.34 [0.33, 0.50] | -0 [-2, 2] | -0.00 [-0.01, 0.01] | 66 [62, 87] | 0.35 [0.33, 0.47] |
| dec | 4096 | 140 [122, 156] | 0.21 [0.18, 0.23] | 17 [17, 27] | 0.03 [0.03, 0.04] | 118 [104, 127] | 0.18 [0.16, 0.19] |
| dec | 16384 | -13 [-32, -1] | -0.01 [-0.01, -0.00] | 6 [-10, 8] | 0.00 [-0.00, 0.00] | -8 [-26, -4] | -0.00 [-0.01, -0.00] |

### 3b. Typical against fastest trials

Same paired differences with the per-round minimum instead of the per-round median. The last column says whether the sign (which variant is ahead) is the same for both statistics in every process.

| op | bytes | difference | typical | fastest | same ordering |
|---|---:|---|---:|---:|---|
| enc | 32 | conc - anim_sched | 29 [25, 49] | 29 [25, 48] | yes |
| enc | 32 | anim_repo - anim_sched | 6 [5, 12] | 5 [5, 12] | yes |
| enc | 48 | conc - anim_sched | 30 [24, 46] | 33 [26, 47] | yes |
| enc | 48 | anim_repo - anim_sched | 3 [1, 9] | 4 [2, 10] | yes |
| enc | 64 | conc - anim_sched | 31 [29, 52] | 34 [30, 52] | yes |
| enc | 64 | anim_repo - anim_sched | 0 [-1, 5] | 2 [-0, 6] | yes |
| enc | 128 | conc - anim_sched | 35 [34, 58] | 34 [32, 56] | yes |
| enc | 128 | anim_repo - anim_sched | -3 [-3, 2] | -2 [-3, 3] | yes |
| enc | 256 | conc - anim_sched | 52 [51, 78] | 48 [46, 76] | yes |
| enc | 256 | anim_repo - anim_sched | 2 [2, 4] | -0 [-0, 1] | NO |
| enc | 512 | conc - anim_sched | 87 [56, 90] | 84 [65, 98] | yes |
| enc | 512 | anim_repo - anim_sched | 3 [3, 4] | -1 [-2, -1] | NO |
| enc | 1024 | conc - anim_sched | 80 [75, 104] | 96 [90, 119] | yes |
| enc | 1024 | anim_repo - anim_sched | 2 [2, 3] | -3 [-5, -2] | NO |
| enc | 4096 | conc - anim_sched | 164 [145, 173] | 203 [172, 204] | yes |
| enc | 4096 | anim_repo - anim_sched | 5 [4, 8] | 2 [-4, 3] | NO |
| enc | 16384 | conc - anim_sched | -24 [-24, 40] | 29 [28, 102] | NO |
| enc | 16384 | anim_repo - anim_sched | -18 [-19, -16] | -15 [-16, -12] | yes |
| dec | 32 | conc - anim_sched | 24 [20, 46] | 25 [20, 46] | yes |
| dec | 32 | anim_repo - anim_sched | -1 [-1, 4] | -1 [-1, 5] | yes |
| dec | 48 | conc - anim_sched | 29 [22, 43] | 30 [22, 44] | yes |
| dec | 48 | anim_repo - anim_sched | -0 [-0, 5] | 0 [-0, 6] | yes |
| dec | 64 | conc - anim_sched | 26 [22, 45] | 28 [23, 45] | yes |
| dec | 64 | anim_repo - anim_sched | -5 [-5, 0] | -4 [-5, 1] | yes |
| dec | 128 | conc - anim_sched | 23 [23, 46] | 22 [22, 45] | yes |
| dec | 128 | anim_repo - anim_sched | -9 [-9, -6] | -8 [-9, -5] | yes |
| dec | 256 | conc - anim_sched | 38 [37, 61] | 28 [26, 55] | yes |
| dec | 256 | anim_repo - anim_sched | -4 [-4, -3] | -6 [-6, -5] | yes |
| dec | 512 | conc - anim_sched | 45 [44, 78] | 40 [37, 70] | yes |
| dec | 512 | anim_repo - anim_sched | -4 [-4, -3] | -4 [-4, -4] | yes |
| dec | 1024 | conc - anim_sched | 65 [61, 93] | 61 [52, 81] | yes |
| dec | 1024 | anim_repo - anim_sched | -0 [-2, 2] | -2 [-7, -1] | NO |
| dec | 4096 | conc - anim_sched | 140 [122, 156] | 120 [109, 131] | yes |
| dec | 4096 | anim_repo - anim_sched | 17 [17, 27] | 7 [6, 12] | yes |
| dec | 16384 | conc - anim_sched | -13 [-32, -1] | 4 [-8, 12] | NO |
| dec | 16384 | anim_repo - anim_sched | 6 [-10, 8] | 0 [-8, 3] | NO |

### 3c. Is the HCTR2 comparison fair to HCTR2? (reference over shared AES against the reference as published)

Difference = shared minus published, paired inside each round (cycles, median over processes [min, max]).

| op | bytes | ref, shared AES | ref, as published | difference | % of shared | HCTR2 tuned (own POLYVAL) |
|---|---:|---:|---:|---:|---:|---:|
| enc | 32 | 122 | 124 | -2 [-2, -2] | -1.9 [-1.9, -1.9] | 118 |
| enc | 48 | 126 | 129 | -3 [-6, -3] | -2.0 [-4.7, -2.0] | 151 |
| enc | 64 | 129 | 132 | -3 [-3, -3] | -2.1 [-2.1, -2.1] | 185 |
| enc | 128 | 154 | 160 | -5 [-5, -5] | -3.4 [-3.4, -3.4] | 324 |
| enc | 256 | 242 | 243 | -1 [-1, -1] | -0.4 [-0.4, -0.4] | 437 |
| enc | 512 | 415 | 409 | 5 [5, 10] | 1.2 [1.2, 2.4] | 624 |
| enc | 1024 | 742 | 737 | 6 [6, 6] | 0.8 [0.8, 0.8] | 989 |
| enc | 4096 | 2731 | 2701 | 31 [30, 32] | 1.2 [1.1, 1.2] | 3251 |
| enc | 16384 | 10698 | 10589 | 110 [107, 110] | 1.0 [1.0, 1.0] | 12038 |
| dec | 32 | 122 | 125 | -3 [-3, -3] | -2.4 [-2.4, -2.4] | 118 |
| dec | 48 | 126 | 128 | -3 [-3, -3] | -2.1 [-2.1, -2.1] | 151 |
| dec | 64 | 128 | 131 | -3 [-3, -3] | -2.4 [-2.4, -2.4] | 185 |
| dec | 128 | 154 | 159 | -5 [-5, -5] | -3.2 [-3.2, -3.2] | 323 |
| dec | 256 | 242 | 243 | -1 [-1, -1] | -0.4 [-0.4, -0.4] | 437 |
| dec | 512 | 414 | 409 | 5 [5, 5] | 1.2 [1.2, 1.2] | 624 |
| dec | 1024 | 742 | 737 | 5 [5, 5] | 0.7 [0.7, 0.7] | 989 |
| dec | 4096 | 2729 | 2701 | 28 [27, 28] | 1.0 [1.0, 1.0] | 3251 |
| dec | 16384 | 10699 | 10586 | 112 [110, 114] | 1.0 [1.0, 1.1] | 12039 |

### 3d. How often is the paired difference positive?

Per round the difference of the per-round medians of two variants; all rounds of all processes pooled. share > 0 is the fraction of rounds in which the first variant is slower; p25 and p75 are the quartiles of the pooled differences. A difference is called resolved in the text when it has the same sign in at least 80 percent of the rounds (share > 0 of at least 0.80, or at most 0.20).

| op | bytes | conc - anim_sched: median | p25 | p75 | share > 0 | anim_repo - anim_sched: median | p25 | p75 | share > 0 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| enc | 32 | 29 | 26 | 48 | 1.00 | 6 | 5 | 12 | 1.00 |
| enc | 48 | 30 | 24 | 45 | 1.00 | 3 | 1 | 8 | 0.95 |
| enc | 64 | 31 | 29 | 52 | 0.99 | 0 | -1 | 4 | 0.56 |
| enc | 128 | 36 | 34 | 57 | 1.00 | -2 | -3 | 1 | 0.33 |
| enc | 256 | 54 | 50 | 76 | 1.00 | 2 | 1 | 4 | 0.86 |
| enc | 512 | 80 | 59 | 91 | 1.00 | 4 | 1 | 8 | 0.80 |
| enc | 1024 | 86 | 72 | 101 | 1.00 | 2 | -2 | 7 | 0.62 |
| enc | 4096 | 162 | 130 | 188 | 1.00 | 6 | -11 | 22 | 0.60 |
| enc | 16384 | -6 | -69 | 207 | 0.48 | -18 | -41 | 4 | 0.28 |
| dec | 32 | 24 | 20 | 45 | 1.00 | -0 | -1 | 4 | 0.38 |
| dec | 48 | 29 | 22 | 43 | 1.00 | 0 | -1 | 5 | 0.54 |
| dec | 64 | 26 | 23 | 45 | 1.00 | -4 | -5 | -0 | 0.24 |
| dec | 128 | 24 | 23 | 46 | 1.00 | -8 | -9 | -6 | 0.00 |
| dec | 256 | 40 | 35 | 59 | 1.00 | -4 | -5 | -3 | 0.04 |
| dec | 512 | 50 | 42 | 71 | 1.00 | -4 | -6 | -0 | 0.21 |
| dec | 1024 | 72 | 57 | 88 | 0.99 | 0 | -6 | 5 | 0.49 |
| dec | 4096 | 140 | 101 | 171 | 1.00 | 19 | 2 | 38 | 0.77 |
| dec | 16384 | -16 | -78 | 197 | 0.47 | 0 | -21 | 22 | 0.50 |

### 4. Hash-cost probes (modified code paths, not conformant)

These are timing probes on modified code, not HMAC-SHA3-256 and not KMAC256. Probe 1 drops the outer permutation of the HMAC and keeps the inner one (one Keccak-f for tails up to 118 bytes, that is records up to 150 bytes, and two at 256 bytes); probe 2 drops every permutation but keeps the framing, the absorption and all other code, so the AES work and the remaining overhead are what is left. Gains are conc - anim_sched, paired inside each round.

| op | bytes | Keccak-f per hash | Concertina | Animagus scheduled | conc - anim_sched | % of conc | anim_repo - anim_sched |
|---|---:|---|---:|---:|---:|---:|---:|
| enc | 32 | 2 (HMAC, as specified) | 3889 | 3860 | 29 [25, 49] | 0.7 [0.6, 1.2] | 6 [5, 12] |
| enc | 32 | 1 (probe 1) | 2000 | 1958 | 42 [41, 46] | 2.1 [2.1, 2.3] | -8 [-8, -5] |
| enc | 32 | 0 (probe 2) | 202 | 164 | 38 [38, 39] | 18.9 [18.8, 19.2] | -15 [-15, -15] |
| enc | 48 | 2 (HMAC, as specified) | 3946 | 3916 | 30 [24, 46] | 0.8 [0.6, 1.2] | 3 [1, 9] |
| enc | 48 | 1 (probe 1) | 2050 | 2000 | 51 [50, 54] | 2.5 [2.4, 2.6] | 1 [1, 4] |
| enc | 48 | 0 (probe 2) | 235 | 199 | 36 [36, 37] | 15.2 [15.2, 15.8] | -4 [-4, -4] |
| enc | 64 | 2 (HMAC, as specified) | 3994 | 3964 | 31 [29, 52] | 0.8 [0.7, 1.3] | 0 [-1, 5] |
| enc | 64 | 1 (probe 1) | 2097 | 2043 | 55 [53, 55] | 2.6 [2.5, 2.6] | 2 [1, 22] |
| enc | 64 | 0 (probe 2) | 270 | 219 | 51 [51, 52] | 18.9 [18.9, 19.3] | 1 [1, 1] |
| enc | 256 | 3 (HMAC, as specified) | 6193 | 6141 | 52 [51, 78] | 0.8 [0.8, 1.2] | 2 [2, 4] |
| enc | 256 | 2 (probe 1) | 4347 | 4302 | 45 [45, 46] | 1.0 [1.0, 1.1] | 5 [5, 29] |
| enc | 256 | 0 (probe 2) | 640 | 579 | 61 [60, 62] | 9.5 [9.3, 9.6] | 3 [3, 3] |
| dec | 32 | 2 (HMAC, as specified) | 3889 | 3865 | 24 [20, 46] | 0.6 [0.5, 1.2] | -1 [-1, 4] |
| dec | 32 | 1 (probe 1) | 2000 | 1958 | 42 [42, 45] | 2.1 [2.1, 2.3] | -8 [-9, -3] |
| dec | 32 | 0 (probe 2) | 206 | 164 | 42 [42, 43] | 20.4 [20.4, 20.6] | -14 [-15, -12] |
| dec | 48 | 2 (HMAC, as specified) | 3946 | 3917 | 29 [22, 43] | 0.7 [0.6, 1.1] | -0 [-0, 5] |
| dec | 48 | 1 (probe 1) | 2051 | 2000 | 52 [52, 54] | 2.5 [2.5, 2.6] | 1 [1, 6] |
| dec | 48 | 0 (probe 2) | 249 | 199 | 50 [50, 50] | 20.0 [19.9, 20.0] | -4 [-4, -2] |
| dec | 64 | 2 (HMAC, as specified) | 3992 | 3966 | 26 [22, 45] | 0.6 [0.6, 1.1] | -5 [-5, 0] |
| dec | 64 | 1 (probe 1) | 2097 | 2042 | 55 [55, 55] | 2.6 [2.6, 2.6] | 1 [-0, 5] |
| dec | 64 | 0 (probe 2) | 272 | 220 | 53 [49, 53] | 19.3 [17.9, 19.3] | 2 [1, 5] |
| dec | 256 | 3 (HMAC, as specified) | 6181 | 6141 | 38 [37, 61] | 0.6 [0.6, 1.0] | -4 [-4, -3] |
| dec | 256 | 2 (probe 1) | 4335 | 4300 | 34 [34, 34] | 0.8 [0.8, 0.8] | -0 [-0, 0] |
| dec | 256 | 0 (probe 2) | 637 | 583 | 54 [51, 54] | 8.5 [8.0, 8.5] | -1 [-1, 0] |

### 5. Ratio of Animagus (scheduled) to HCTR2 variants, latency, typical, ratio of the per-process values

| op | bytes | anim_sched / HCTR2 ref (CLMUL) | anim_sched / HCTR2 ref (generic POLYVAL) | anim_sched / HCTR2 tuned (64-bit multiplication POLYVAL) | conc / HCTR2 ref (CLMUL) |
|---|---:|---:|---:|---:|---:|
| enc | 32 | 31.7 [31.7, 31.7] | 7.28 [6.90, 7.42] | 8.19 [8.19, 8.20] | 31.9 [31.9, 32.1] |
| enc | 48 | 31.1 [31.1, 31.1] | 4.69 [4.35, 4.78] | 5.54 [5.54, 5.54] | 31.3 [31.2, 31.4] |
| enc | 64 | 30.8 [30.8, 30.8] | 3.45 [3.16, 3.52] | 4.21 [4.21, 4.21] | 31.0 [31.0, 31.2] |
| enc | 128 | 26.3 [26.3, 26.3] | 1.70 [1.54, 1.74] | 2.16 [2.15, 2.16] | 26.6 [26.5, 26.7] |
| enc | 256 | 25.4 [25.4, 25.4] | 1.23 [1.11, 1.26] | 1.59 [1.59, 1.59] | 25.6 [25.6, 25.7] |
| enc | 512 | 24.8 [24.6, 24.8] | 1.03 [0.93, 1.06] | 1.35 [1.35, 1.35] | 25.0 [24.8, 25.1] |
| enc | 1024 | 25.0 [25.0, 25.0] | 0.93 [0.84, 0.95] | 1.23 [1.23, 1.23] | 25.1 [25.1, 25.1] |
| enc | 4096 | 24.2 [24.2, 24.2] | 0.83 [0.75, 0.85] | 1.10 [1.10, 1.10] | 24.3 [24.3, 24.3] |
| enc | 16384 | 23.6 [23.6, 23.6] | 0.79 [0.71, 0.81] | 1.05 [1.05, 1.05] | 23.6 [23.6, 23.6] |
| dec | 32 | 31.8 [31.8, 31.8] | 7.30 [6.92, 7.42] | 8.21 [8.21, 8.21] | 32.0 [31.9, 32.2] |
| dec | 48 | 31.1 [31.1, 31.1] | 4.69 [4.35, 4.78] | 5.55 [5.55, 5.55] | 31.4 [31.3, 31.5] |
| dec | 64 | 30.9 [30.9, 30.9] | 3.45 [3.16, 3.52] | 4.21 [4.21, 4.21] | 31.1 [31.1, 31.2] |
| dec | 128 | 26.4 [26.4, 26.4] | 1.71 [1.55, 1.75] | 2.16 [2.16, 2.16] | 26.6 [26.5, 26.7] |
| dec | 256 | 25.4 [25.4, 25.4] | 1.23 [1.11, 1.26] | 1.59 [1.59, 1.59] | 25.6 [25.6, 25.7] |
| dec | 512 | 24.8 [24.8, 24.9] | 1.03 [0.93, 1.06] | 1.35 [1.35, 1.35] | 25.0 [25.0, 25.0] |
| dec | 1024 | 25.0 [25.0, 25.0] | 0.93 [0.84, 0.95] | 1.23 [1.23, 1.23] | 25.1 [25.1, 25.1] |
| dec | 4096 | 24.2 [24.2, 24.2] | 0.83 [0.75, 0.85] | 1.10 [1.10, 1.10] | 24.3 [24.3, 24.3] |
| dec | 16384 | 23.6 [23.6, 23.6] | 0.79 [0.71, 0.81] | 1.05 [1.05, 1.05] | 23.6 [23.6, 23.6] |

Latency at 16 KiB, typical cycles, per process (to see whether the order of the modes is stable):

| op | process | anim_sched | conc | HCTR2 ref generic | HCTR2 tuned 64-bit mult. | HCTR2 ref CLMUL |
|---|---:|---:|---:|---:|---:|---:|
| enc | 1 | 252214 | 252253 | 310213 | 239112 | 10698 |
| enc | 2 | 252198 | 252338 | 354544 | 239198 | 10698 |
| enc | 3 | 252175 | 252212 | 317873 | 239118 | 10698 |
| dec | 1 | 252194 | 252238 | 310214 | 239122 | 10698 |
| dec | 2 | 252164 | 252206 | 354548 | 239196 | 10699 |
| dec | 3 | 252191 | 252227 | 317864 | 239136 | 10699 |

### 6. Throughput, independent records (typical cycles per byte)

Encryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | HCTR2 64-bit mult. POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 32 | 121.66 | 121.01 | 120.79 | 3.12 | 16.50 | 14.71 | 297.94 |
| 48 | 82.30 | 81.78 | 81.71 | 2.29 | 17.38 | 14.73 | 201.78 |
| 64 | 62.50 | 62.04 | 62.02 | 1.81 | 18.02 | 14.73 | 153.59 |
| 128 | 32.08 | 31.81 | 31.82 | 1.17 | 18.68 | 14.76 | 79.98 |
| 256 | 24.19 | 23.99 | 23.99 | 0.95 | 19.49 | 15.15 | 53.89 |
| 512 | 20.22 | 20.11 | 20.11 | 0.82 | 19.50 | 14.93 | 40.65 |
| 1024 | 18.20 | 18.12 | 18.12 | 0.73 | 19.49 | 14.83 | 34.15 |
| 4096 | 16.18 | 16.15 | 16.15 | 0.70 | 19.45 | 14.73 | 28.22 |
| 16384 | 15.40 | 15.39 | 15.39 | 0.66 | 19.42 | 14.67 | 26.38 |

Decryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | HCTR2 64-bit mult. POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 32 | 121.66 | 120.93 | 120.93 | 3.11 | 16.47 | 14.72 | 298.48 |
| 48 | 82.31 | 81.74 | 81.73 | 2.29 | 17.38 | 14.74 | 201.94 |
| 64 | 62.47 | 62.01 | 62.09 | 1.80 | 18.01 | 14.73 | 153.70 |
| 128 | 32.04 | 31.80 | 31.86 | 1.17 | 18.67 | 14.76 | 80.10 |
| 256 | 24.16 | 23.98 | 24.00 | 0.95 | 19.50 | 15.15 | 53.93 |
| 512 | 20.20 | 20.10 | 20.10 | 0.81 | 19.51 | 14.93 | 40.69 |
| 1024 | 18.19 | 18.11 | 18.11 | 0.73 | 19.50 | 14.82 | 34.17 |
| 4096 | 16.17 | 16.14 | 16.14 | 0.70 | 19.45 | 14.73 | 28.23 |
| 16384 | 15.39 | 15.39 | 15.39 | 0.66 | 19.42 | 14.67 | 26.38 |

Paired throughput difference conc - anim_sched, cycles per byte and percent of conc (median over processes [min, max]):

| op | bytes | conc - anim_sched | % of conc | anim_repo - anim_sched | % of anim_repo |
|---|---:|---:|---:|---:|---:|
| enc | 32 | 0.865 [0.755, 1.530] | 0.71 [0.62, 1.25] | 0.220 [0.210, 0.410] | 0.18 [0.17, 0.34] |
| enc | 48 | 0.580 [0.450, 0.910] | 0.70 [0.55, 1.10] | 0.070 [0.040, 0.180] | 0.08 [0.05, 0.22] |
| enc | 64 | 0.490 [0.450, 0.810] | 0.78 [0.72, 1.29] | 0.020 [0.010, 0.090] | 0.03 [0.02, 0.14] |
| enc | 128 | 0.260 [0.260, 0.430] | 0.81 [0.78, 1.33] | -0.010 [-0.010, 0.020] | -0.03 [-0.03, 0.06] |
| enc | 256 | 0.200 [0.200, 0.300] | 0.83 [0.83, 1.23] | 0.000 [0.000, 0.010] | 0.00 [0.00, 0.04] |
| enc | 512 | 0.115 [0.110, 0.160] | 0.56 [0.54, 0.79] | 0.010 [0.010, 0.010] | 0.05 [0.05, 0.05] |
| enc | 1024 | 0.080 [0.080, 0.110] | 0.44 [0.43, 0.57] | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] |
| enc | 4096 | 0.030 [0.030, 0.040] | 0.19 [0.19, 0.25] | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] |
| enc | 16384 | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] |
| dec | 32 | 0.740 [0.620, 1.430] | 0.61 [0.51, 1.16] | 0.000 [0.000, 0.150] | 0.00 [0.00, 0.12] |
| dec | 48 | 0.580 [0.450, 0.910] | 0.70 [0.54, 1.09] | 0.010 [0.010, 0.110] | 0.01 [0.01, 0.13] |
| dec | 64 | 0.390 [0.330, 0.690] | 0.61 [0.53, 1.10] | -0.080 [-0.090, -0.010] | -0.13 [-0.15, -0.02] |
| dec | 128 | 0.170 [0.170, 0.360] | 0.53 [0.53, 1.09] | -0.070 [-0.070, -0.045] | -0.22 [-0.22, -0.14] |
| dec | 256 | 0.160 [0.160, 0.260] | 0.66 [0.64, 1.07] | -0.020 [-0.020, -0.020] | -0.08 [-0.08, -0.08] |
| dec | 512 | 0.090 [0.090, 0.150] | 0.45 [0.45, 0.74] | -0.010 [-0.010, -0.010] | -0.05 [-0.05, -0.05] |
| dec | 1024 | 0.070 [0.070, 0.100] | 0.39 [0.39, 0.55] | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] |
| dec | 4096 | 0.040 [0.030, 0.040] | 0.25 [0.19, 0.25] | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] |
| dec | 16384 | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] |

Throughput at 16 KiB per process (typical cycles per byte):

| op | process | anim_sched | conc | HCTR2 ref generic | HCTR2 tuned 64-bit mult. | HCTR2 ref CLMUL |
|---|---:|---:|---:|---:|---:|---:|
| enc | 1 | 15.400 | 15.400 | 18.960 | 14.670 | 0.660 |
| enc | 2 | 15.390 | 15.400 | 21.660 | 14.680 | 0.660 |
| enc | 3 | 15.390 | 15.400 | 19.420 | 14.660 | 0.660 |
| dec | 1 | 15.390 | 15.390 | 18.960 | 14.670 | 0.660 |
| dec | 2 | 15.390 | 15.390 | 21.660 | 14.680 | 0.660 |
| dec | 3 | 15.390 | 15.390 | 19.420 | 14.670 | 0.660 |

### 7. Key setup

| design | cycles | microseconds |
|---|---:|---:|
| Animagus (harness, repository KDF) | 26838 [26737, 26953] | 10.4 |
| Concertina (x86 port) | 30740 [30572, 31082] | 11.9 |
| HCTR2 tuned (AES-NI key schedule) | 384 [383, 385] | 0.1 |
| HCTR2 reference over shared AES (its own key setup) | 410 [410, 414] | 0.2 |
| HCTR2 reference as published | 439 [439, 470] | 0.2 |
| Animagus library animagus_init | 28933 [28818, 29036] | 11.2 |

### 8. 48-byte experiment, raw repetitions (real HMAC, ready key, direct 16-byte tweak)

All 6000 timings per variant and process are kept in repetition order. Repetition b of one round was timed for the three variants one after the other (rotating and reversing order), on the same start inputs and buffer address, so the timings with the same b and round form a triple measured within about 100 microseconds.

Pooled timings of all rounds and processes (cycles per record):

| op | variant | repetitions | median | p10 | p90 | minimum |
|---|---|---:|---:|---:|---:|---:|
| enc | anim_repo | 18000 | 3922 | 3915 | 4090 | 3834 |
| enc | anim_sched | 18000 | 3917 | 3911 | 4084 | 3830 |
| enc | conc | 18000 | 3950 | 3938 | 4128 | 3856 |
| dec | anim_repo | 18000 | 3920 | 3913 | 4084 | 3833 |
| dec | anim_sched | 18000 | 3918 | 3913 | 4083 | 3832 |
| dec | conc | 18000 | 3949 | 3937 | 4124 | 3854 |

Differences within a triple (first minus second variant, positive = second variant faster), pooled over all triples: median, 25th and 75th percentile, share of triples with a positive difference; and the median of each process's triples, median [min, max] over processes.

| op | difference | triples | median | p25 | p75 | positive share | per-process median [min, max] |
|---|---|---:|---:|---:|---:|---:|---:|
| enc | conc - anim_sched | 18000 | 31 | 25 | 44 | 95 % | 30 [24, 46] |
| enc | anim_repo - anim_sched | 18000 | 4 | -0 | 9 | 74 % | 3 [1, 9] |
| enc | conc - anim_repo | 18000 | 29 | 23 | 36 | 95 % | 27 [23, 37] |
| dec | conc - anim_sched | 18000 | 30 | 22 | 42 | 96 % | 29 [22, 44] |
| dec | anim_repo - anim_sched | 18000 | 2 | -3 | 6 | 60 % | -0 [-1, 5] |
| dec | conc - anim_repo | 18000 | 30 | 23 | 37 | 96 % | 29 [22, 38] |

