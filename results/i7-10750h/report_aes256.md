## AES-256

Machine: Intel(R) Core(TM) i7-10750H CPU @ 2.60GHz, kernel 6.18.58.1-microsoft-standard-WSL2, hypervisor flag set, 12 CPUs online, gcc 15.2.0. TSC 2.59 GHz (1 cycle = 0.386 ns). CPU pinning: verified in every process (affinity mask of one CPU, sched_getcpu equal to it at start); CPU 1.

5 processes x 100 rounds. In every round each configuration is timed 60 times; per round we keep the minimum (fastest) and the median (typical) of the repetitions. Variants of one group are timed back to back on identical start inputs, buffer address and chain length, in a rotating and reversing order. Tables show the median over processes and, in brackets, the [min, max] over processes.

Completeness check: all expected processes, sections, configurations and samples are present.

### 1. e, d and h

| quantity | typical | typical [min, max] over processes | best observed | best [min, max] over processes | per-round fastest |
|---|---:|---:|---:|---:|---:|
| e: AES forward, one block | 31.1 | [31.1, 31.1] | 30.9 | [30.9, 30.9] | 30.9 |
| d: AES inverse, one block | 31.1 | [31.1, 31.1] | 30.9 | [30.9, 30.9] | 31.0 |
| two independent forward blocks under two keys | 31.1 | [31.1, 31.1] | 31.1 | [31.1, 31.1] | 31.1 |
| two independent inverse blocks under two keys | 31.1 | [31.1, 31.1] | 31.1 | [31.1, 31.1] | 31.1 |
| Keccak-f[1600] | 903.3 | [903.2, 903.4] | 900.6 | [883.2, 900.8] | 901.1 |
| h: HMAC-SHA3-256, Animagus frame, empty tail | 1850.2 | [1847.9, 1861.6] | 1842.5 | [1808.5, 1855.0] | 1845.8 |
| h: HMAC-SHA3-256, Animagus frame, 16-byte tail | 1866.8 | [1864.3, 1875.8] | 1859.3 | [1824.3, 1868.7] | 1862.2 |
| h: HMAC-SHA3-256, Animagus frame, 64-byte tail | 1905.9 | [1903.8, 1916.2] | 1898.8 | [1896.5, 1909.3] | 1900.5 |
| h: HMAC-SHA3-256, Animagus frame, 1024-byte tail | 9010.5 | [9008.0, 9018.7] | 8976.7 | [8974.7, 8982.7] | 8986.0 |
| h: HMAC-SHA3-256, Concertina frame, empty tail | 1859.8 | [1857.7, 1870.8] | 1853.8 | [1851.0, 1863.8] | 1855.5 |
| h: HMAC-SHA3-256, Concertina frame, 16-byte tail | 1878.0 | [1875.2, 1886.8] | 1871.2 | [1867.7, 1879.2] | 1873.2 |
| h: HMAC-SHA3-256, Concertina frame, 64-byte tail | 1918.6 | [1917.3, 1929.5] | 1909.8 | [1908.8, 1921.3] | 1912.3 |
| h: HMAC-SHA3-256, Concertina frame, 1024-byte tail | 9024.8 | [9022.5, 9033.0] | 8987.3 | [8984.7, 8997.3] | 8995.7 |
| h: Animagus repository's own hmac_sha3_256_core_v2, empty tail | 3767.6 | [3766.2, 3768.4] | 3733.2 | [3727.8, 3738.4] | 3743.9 |
| h: Animagus repository's own hmac_sha3_256_core_v2, 16-byte tail | 3799.5 | [3797.4, 3799.9] | 3776.2 | [3767.8, 3779.6] | 3784.6 |
| h: Animagus repository's own hmac_sha3_256_core_v2, 1024-byte tail | 15248.7 | [15243.0, 15255.3] | 15160.0 | [15139.3, 15163.3] | 15187.0 |

best-observed values: d/e = 1.001 [1.001, 1.001]; h(16-byte tail)/e = 60 [59, 60]; 2e/(2h+5e) = 1.60 %.

Per-round spread of the micro measurements inside one process (typical value of the fastest 10 percent, the median and the slowest 10 percent of the rounds, median over processes):

| quantity | fastest decile of rounds | median round | slowest decile of rounds |
|---|---:|---:|---:|
| Keccak-f[1600] | 903.1 | 903.4 | 941.6 |
| h: HMAC-SHA3-256, Animagus frame, empty tail | 1849.6 | 1850.2 | 1928.5 |
| h: HMAC-SHA3-256, Animagus frame, 16-byte tail | 1866.2 | 1866.8 | 1945.8 |
| h: HMAC-SHA3-256, Concertina frame, 16-byte tail | 1876.9 | 1878.0 | 1956.5 |

### 2. Latency model against measurement (typical; h, e, d and the record latency with the same statistic)

Each process is compared with its own micro measurements (h, e, d from the same run number). Model terms: two complete HMACs in sequence, AES layers on the critical path, independent AES calls in one layer overlap, no overlap between AES and Keccak work. Layers on the critical path: Concertina 4 (32 bytes) and 5 (48 bytes, the CTR layer follows the four Feistel layers); Animagus scheduled 3 at both lengths (at 48 bytes the final head pair and the CTR layer are independent and issued together); Animagus in the repository order 3 at 32 bytes and 4 at 48 bytes (the final head pair follows the output hash, so the model leaves it exposed).

| bytes | design | direction | model | predicted | measured | measured - predicted | error |
|---:|---|---|---|---:|---:|---:|---:|
| 32 | Concertina | enc | 2h + 4e | 3844 | 3918 | 74 [53, 81] | +1.9 % [+1.4, +2.1] |
| 32 | Concertina | dec | 2h + 4e | 3844 | 3919 | 76 [54, 81] | +2.0 % [+1.4, +2.1] |
| 32 | Animagus | enc | 2h + 3e | 3794 | 3877 | 85 [61, 88] | +2.2 % [+1.6, +2.3] |
| 32 | Animagus | dec | 2h + 2d + e | 3794 | 3880 | 87 [63, 91] | +2.3 % [+1.7, +2.4] |
| 32 | Animagus, repository order | enc | 2h + 3e | 3794 | 3882 | 89 [65, 92] | +2.3 % [+1.7, +2.4] |
| 32 | Animagus, repository order | dec | 2h + 2d + e | 3794 | 3879 | 87 [63, 101] | +2.3 % [+1.6, +2.7] |
| 48 | Concertina | enc | 2h + 5e | 3911 | 3980 | 69 [55, 72] | +1.8 % [+1.4, +1.8] |
| 48 | Concertina | dec | 2h + 5e | 3911 | 3980 | 68 [54, 72] | +1.7 % [+1.4, +1.8] |
| 48 | Animagus | enc | 2h + 3e | 3827 | 3939 | 112 [94, 117] | +2.9 % [+2.4, +3.1] |
| 48 | Animagus | dec | 2h + d + 2e | 3827 | 3940 | 113 [95, 117] | +3.0 % [+2.5, +3.1] |
| 48 | Animagus, repository order | enc | 2h + 4e | 3858 | 3943 | 84 [67, 88] | +2.2 % [+1.7, +2.3] |
| 48 | Animagus, repository order | dec | 2h + 2d + 2e | 3858 | 3941 | 83 [64, 87] | +2.1 % [+1.7, +2.3] |

### 2b. Latency model against measurement (best observed; h, e, d and the record latency with the same statistic)

Each process is compared with its own micro measurements (h, e, d from the same run number). Model terms: two complete HMACs in sequence, AES layers on the critical path, independent AES calls in one layer overlap, no overlap between AES and Keccak work. Layers on the critical path: Concertina 4 (32 bytes) and 5 (48 bytes, the CTR layer follows the four Feistel layers); Animagus scheduled 3 at both lengths (at 48 bytes the final head pair and the CTR layer are independent and issued together); Animagus in the repository order 3 at 32 bytes and 4 at 48 bytes (the final head pair follows the output hash, so the model leaves it exposed).

| bytes | design | direction | model | predicted | measured | measured - predicted | error |
|---:|---|---|---|---:|---:|---:|---:|
| 32 | Concertina | enc | 2h + 4e | 3831 | 3836 | 3 [-14, 13] | +0.1 % [-0.4, +0.3] |
| 32 | Concertina | dec | 2h + 4e | 3831 | 3837 | 5 [-13, 14] | +0.1 % [-0.3, +0.4] |
| 32 | Animagus | enc | 2h + 3e | 3778 | 3797 | 19 [-8, 88] | +0.5 % [-0.2, +2.4] |
| 32 | Animagus | dec | 2h + 2d + e | 3778 | 3799 | 20 [-2, 90] | +0.5 % [-0.1, +2.4] |
| 32 | Animagus, repository order | enc | 2h + 3e | 3778 | 3800 | 23 [-3, 89] | +0.6 % [-0.1, +2.4] |
| 32 | Animagus, repository order | dec | 2h + 2d + e | 3778 | 3797 | 19 [-6, 101] | +0.5 % [-0.1, +2.7] |
| 48 | Concertina | enc | 2h + 5e | 3897 | 3896 | -3 [-13, 6] | -0.1 % [-0.3, +0.2] |
| 48 | Concertina | dec | 2h + 5e | 3897 | 3896 | -1 [-13, 7] | -0.0 % [-0.3, +0.2] |
| 48 | Animagus | enc | 2h + 3e | 3811 | 3854 | 44 [24, 113] | +1.2 % [+0.6, +3.0] |
| 48 | Animagus | dec | 2h + d + 2e | 3811 | 3856 | 44 [26, 115] | +1.2 % [+0.7, +3.1] |
| 48 | Animagus, repository order | enc | 2h + 4e | 3842 | 3859 | 16 [-0, 87] | +0.4 % [-0.0, +2.3] |
| 48 | Animagus, repository order | dec | 2h + 2d + 2e | 3842 | 3858 | 14 [-2, 86] | +0.4 % [-0.1, +2.3] |

### 2c. Predicted and measured differences

Predicted from the best-observed micro values with the layer counts of table 2. conc - anim_sched: 2e (encryption) and 3e - d (decryption) at 48 bytes, e and 3e - 2d at 32 bytes. anim_repo - anim_sched: the model gives e (encryption) and d (decryption) at 48 bytes, where the scheduled order hides the final head pair behind the CTR layer, and 0 at 32 bytes, where there is no CTR layer. A measured value below the prediction means that the hardware hides part of the exposed layer without the reordering.

| bytes | op | difference | predicted | measured, typical | measured, fastest |
|---:|---|---|---:|---:|---:|
| 32 | enc | anim_repo - anim_sched | 0 | 4 [4, 7] | 4 [3, 6] |
| 32 | enc | conc - anim_sched | 31 | 39 [39, 46] | 39 [39, 46] |
| 32 | dec | anim_repo - anim_sched | 0 | -0 [-1, 14] | 0 [0, 11] |
| 32 | dec | conc - anim_sched | 31 | 38 [36, 43] | 39 [38, 45] |
| 48 | enc | anim_repo - anim_sched | 31 | 3 [3, 7] | 4 [3, 8] |
| 48 | enc | conc - anim_sched | 62 | 41 [39, 45] | 42 [41, 47] |
| 48 | dec | anim_repo - anim_sched | 31 | 1 [0, 1] | 2 [1, 2] |
| 48 | dec | conc - anim_sched | 62 | 39 [38, 43] | 40 [40, 46] |

### 3. Single-record latency (record i+1 takes record i's output as input and as tweak), typical cycles

Encryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 3918 | 3882 | 3877 | 139 | 543 | 9537 |
| 48 | 3980 | 3943 | 3939 | 143 | 843 | 9693 |
| 64 | 4034 | 3988 | 3986 | 146 | 1151 | 9836 |
| 128 | 4159 | 4095 | 4096 | 181 | 2376 | 10258 |
| 256 | 6280 | 6194 | 6192 | 286 | 4937 | 13813 |
| 512 | 10474 | 10384 | 10380 | 492 | 9888 | 20865 |
| 1024 | 18824 | 18712 | 18707 | 888 | 19762 | 34996 |
| 4096 | 66832 | 66692 | 66683 | 3345 | 78832 | 116034 |
| 16384 | 254477 | 254364 | 254381 | 12888 | 314810 | 434236 |

Decryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 3919 | 3879 | 3880 | 139 | 542 | 9555 |
| 48 | 3980 | 3941 | 3940 | 143 | 843 | 9710 |
| 64 | 4030 | 3984 | 3990 | 146 | 1151 | 9850 |
| 128 | 4149 | 4092 | 4103 | 182 | 2375 | 10266 |
| 256 | 6262 | 6187 | 6195 | 285 | 4939 | 13823 |
| 512 | 10452 | 10372 | 10375 | 492 | 9890 | 20861 |
| 1024 | 18799 | 18697 | 18701 | 888 | 19761 | 34979 |
| 4096 | 66798 | 66684 | 66656 | 3345 | 78828 | 116001 |
| 16384 | 254452 | 254380 | 254358 | 12889 | 314812 | 434221 |

Best-observed latency (minimum over all rounds of the per-round fastest timing, cycles), same layout:

Encryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 3836 | 3800 | 3797 | 136 | 530 | 9293 |
| 48 | 3896 | 3859 | 3854 | 140 | 823 | 9432 |
| 64 | 3947 | 3901 | 3899 | 143 | 1123 | 9584 |
| 128 | 4064 | 4005 | 4007 | 177 | 2321 | 9988 |
| 256 | 6122 | 6055 | 6055 | 279 | 4823 | 13466 |
| 512 | 10223 | 10135 | 10131 | 480 | 9648 | 20360 |
| 1024 | 18371 | 18264 | 18263 | 868 | 19297 | 34076 |
| 4096 | 65218 | 65126 | 65140 | 3275 | 77076 | 113414 |
| 16384 | 249018 | 249090 | 249124 | 12571 | 308014 | 425002 |

Decryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 3837 | 3797 | 3799 | 136 | 529 | 9313 |
| 48 | 3896 | 3858 | 3856 | 140 | 823 | 9454 |
| 64 | 3944 | 3899 | 3905 | 143 | 1123 | 9596 |
| 128 | 4054 | 4006 | 4014 | 177 | 2320 | 10002 |
| 256 | 6102 | 6051 | 6057 | 279 | 4827 | 13482 |
| 512 | 10202 | 10138 | 10141 | 481 | 9659 | 20359 |
| 1024 | 18339 | 18263 | 18270 | 868 | 19290 | 34054 |
| 4096 | 65142 | 65126 | 65126 | 3274 | 77006 | 113400 |
| 16384 | 249042 | 249140 | 249154 | 12573 | 307988 | 425068 |

### 3a. Gains (positive = anim_sched faster), paired inside each round

conc - anim_sched is the end-to-end difference; anim_repo - anim_sched is the effect of issuing the last two head AES calls before CTR and the output hash. Percentages are relative to the first variant in the same round. Cycles and percent: median over processes [min, max over processes].

| op | bytes | conc - anim_sched | % of conc | anim_repo - anim_sched | % of anim_repo | conc - anim_repo | % of conc |
|---|---:|---:|---:|---:|---:|---:|---:|
| enc | 32 | 39 [39, 46] | 1.00 [0.98, 1.16] | 4 [4, 7] | 0.11 [0.10, 0.18] | 35 [32, 42] | 0.89 [0.81, 1.06] |
| enc | 48 | 41 [39, 45] | 1.02 [0.99, 1.13] | 3 [3, 7] | 0.09 [0.06, 0.18] | 38 [33, 41] | 0.94 [0.83, 1.02] |
| enc | 64 | 46 [46, 49] | 1.14 [1.13, 1.21] | 1 [0, 4] | 0.02 [0.00, 0.09] | 46 [43, 47] | 1.13 [1.06, 1.15] |
| enc | 128 | 62 [62, 63] | 1.50 [1.48, 1.51] | -1 [-2, 1] | -0.03 [-0.04, 0.04] | 64 [61, 64] | 1.53 [1.46, 1.54] |
| enc | 256 | 88 [84, 89] | 1.39 [1.32, 1.42] | 2 [1, 3] | 0.03 [0.02, 0.05] | 86 [82, 86] | 1.36 [1.31, 1.37] |
| enc | 512 | 94 [89, 95] | 0.89 [0.84, 0.90] | 4 [3, 5] | 0.04 [0.03, 0.05] | 89 [86, 92] | 0.85 [0.81, 0.88] |
| enc | 1024 | 114 [110, 119] | 0.59 [0.59, 0.63] | 4 [3, 8] | 0.02 [0.02, 0.04] | 107 [105, 108] | 0.57 [0.55, 0.58] |
| enc | 4096 | 150 [142, 159] | 0.22 [0.21, 0.23] | 5 [0, 7] | 0.01 [0.00, 0.01] | 145 [128, 152] | 0.22 [0.19, 0.23] |
| enc | 16384 | -32 [-108, 88] | -0.01 [-0.04, 0.03] | -8 [-18, -5] | -0.00 [-0.01, -0.00] | -34 [-99, 81] | -0.01 [-0.04, 0.03] |
| dec | 32 | 38 [36, 43] | 0.98 [0.92, 1.10] | -0 [-1, 14] | -0.01 [-0.02, 0.35] | 37 [25, 44] | 0.95 [0.63, 1.11] |
| dec | 48 | 39 [38, 43] | 0.97 [0.96, 1.09] | 1 [0, 1] | 0.01 [0.01, 0.03] | 38 [37, 43] | 0.95 [0.94, 1.08] |
| dec | 64 | 38 [38, 41] | 0.95 [0.93, 1.02] | -6 [-9, -6] | -0.16 [-0.21, -0.15] | 45 [44, 48] | 1.11 [1.08, 1.18] |
| dec | 128 | 47 [46, 47] | 1.13 [1.12, 1.14] | -11 [-11, -11] | -0.26 [-0.26, -0.26] | 58 [57, 58] | 1.39 [1.37, 1.39] |
| dec | 256 | 66 [64, 66] | 1.04 [1.02, 1.06] | -8 [-8, -8] | -0.13 [-0.13, -0.13] | 73 [72, 74] | 1.17 [1.16, 1.18] |
| dec | 512 | 73 [71, 93] | 0.69 [0.67, 0.88] | -6 [-6, -2] | -0.06 [-0.06, -0.02] | 79 [77, 96] | 0.75 [0.74, 0.91] |
| dec | 1024 | 88 [85, 93] | 0.47 [0.45, 0.50] | -5 [-6, -3] | -0.02 [-0.03, -0.02] | 95 [88, 98] | 0.50 [0.47, 0.52] |
| dec | 4096 | 121 [118, 136] | 0.18 [0.18, 0.20] | 30 [24, 31] | 0.04 [0.04, 0.05] | 92 [90, 100] | 0.14 [0.13, 0.15] |
| dec | 16384 | -50 [-114, -22] | -0.02 [-0.04, -0.01] | 12 [6, 24] | 0.00 [0.00, 0.01] | -71 [-132, -28] | -0.03 [-0.05, -0.01] |

### 3b. Typical against fastest trials

Same paired differences with the per-round minimum instead of the per-round median. The last column says whether the sign (which variant is ahead) is the same for both statistics in every process.

| op | bytes | difference | typical | fastest | same ordering |
|---|---:|---|---:|---:|---|
| enc | 32 | conc - anim_sched | 39 [39, 46] | 39 [39, 46] | yes |
| enc | 32 | anim_repo - anim_sched | 4 [4, 7] | 4 [3, 6] | yes |
| enc | 48 | conc - anim_sched | 41 [39, 45] | 42 [41, 47] | yes |
| enc | 48 | anim_repo - anim_sched | 3 [3, 7] | 4 [3, 8] | yes |
| enc | 64 | conc - anim_sched | 46 [46, 49] | 47 [47, 51] | yes |
| enc | 64 | anim_repo - anim_sched | 1 [0, 4] | 0 [0, 4] | yes |
| enc | 128 | conc - anim_sched | 62 [62, 63] | 58 [58, 59] | yes |
| enc | 128 | anim_repo - anim_sched | -1 [-2, 1] | -1 [-1, 3] | yes |
| enc | 256 | conc - anim_sched | 88 [84, 89] | 74 [72, 75] | yes |
| enc | 256 | anim_repo - anim_sched | 2 [1, 3] | -1 [-1, -0] | NO |
| enc | 512 | conc - anim_sched | 94 [89, 95] | 100 [81, 101] | yes |
| enc | 512 | anim_repo - anim_sched | 4 [3, 5] | 1 [0, 1] | yes |
| enc | 1024 | conc - anim_sched | 114 [110, 119] | 112 [108, 140] | yes |
| enc | 1024 | anim_repo - anim_sched | 4 [3, 8] | 2 [0, 3] | NO |
| enc | 4096 | conc - anim_sched | 150 [142, 159] | 187 [186, 208] | yes |
| enc | 4096 | anim_repo - anim_sched | 5 [0, 7] | 0 [0, 6] | NO |
| enc | 16384 | conc - anim_sched | -32 [-108, 88] | -15 [-60, 27] | yes |
| enc | 16384 | anim_repo - anim_sched | -8 [-18, -5] | -9 [-15, -3] | yes |
| dec | 32 | conc - anim_sched | 38 [36, 43] | 39 [38, 45] | yes |
| dec | 32 | anim_repo - anim_sched | -0 [-1, 14] | 0 [0, 11] | NO |
| dec | 48 | conc - anim_sched | 39 [38, 43] | 40 [40, 46] | yes |
| dec | 48 | anim_repo - anim_sched | 1 [0, 1] | 2 [1, 2] | yes |
| dec | 64 | conc - anim_sched | 38 [38, 41] | 40 [39, 42] | yes |
| dec | 64 | anim_repo - anim_sched | -6 [-9, -6] | -6 [-6, -5] | yes |
| dec | 128 | conc - anim_sched | 47 [46, 47] | 42 [41, 42] | yes |
| dec | 128 | anim_repo - anim_sched | -11 [-11, -11] | -10 [-10, -10] | yes |
| dec | 256 | conc - anim_sched | 66 [64, 66] | 49 [48, 50] | yes |
| dec | 256 | anim_repo - anim_sched | -8 [-8, -8] | -10 [-10, -10] | yes |
| dec | 512 | conc - anim_sched | 73 [71, 93] | 61 [58, 70] | yes |
| dec | 512 | anim_repo - anim_sched | -6 [-6, -2] | -7 [-10, -7] | yes |
| dec | 1024 | conc - anim_sched | 88 [85, 93] | 75 [71, 84] | yes |
| dec | 1024 | anim_repo - anim_sched | -5 [-6, -3] | -7 [-7, -3] | yes |
| dec | 4096 | conc - anim_sched | 121 [118, 136] | 115 [90, 136] | yes |
| dec | 4096 | anim_repo - anim_sched | 30 [24, 31] | 16 [14, 18] | yes |
| dec | 16384 | conc - anim_sched | -50 [-114, -22] | -59 [-90, -4] | yes |
| dec | 16384 | anim_repo - anim_sched | 12 [6, 24] | -2 [-8, 16] | NO |

### 3c. Is the HCTR2 comparison fair to HCTR2? (reference over shared AES against the reference as published)

Difference = shared minus published, paired inside each round (cycles, median over processes [min, max]).

| op | bytes | ref, shared AES | ref, as published | difference | % of shared | HCTR2 tuned (own POLYVAL) |
|---|---:|---:|---:|---:|---:|---:|
| enc | 32 | 139 | 142 | -3 [-3, -3] | -1.9 [-1.9, -1.9] | 134 |
| enc | 48 | 143 | 145 | -3 [-3, -2] | -1.7 [-1.8, -1.7] | 168 |
| enc | 64 | 146 | 149 | -3 [-3, -3] | -1.9 [-1.9, -1.9] | 201 |
| enc | 128 | 181 | 183 | -2 [-2, -2] | -1.2 [-1.2, -1.2] | 349 |
| enc | 256 | 286 | 283 | 3 [3, 3] | 1.0 [0.9, 1.0] | 481 |
| enc | 512 | 492 | 484 | 8 [8, 8] | 1.7 [1.7, 1.7] | 702 |
| enc | 1024 | 888 | 879 | 9 [9, 9] | 1.0 [1.0, 1.0] | 1134 |
| enc | 4096 | 3345 | 3252 | 94 [93, 96] | 2.8 [2.8, 2.9] | 3801 |
| enc | 16384 | 12888 | 12774 | 115 [113, 140] | 0.9 [0.9, 1.1] | 14219 |
| dec | 32 | 139 | 142 | -3 [-3, -3] | -2.4 [-2.4, -2.3] | 134 |
| dec | 48 | 143 | 146 | -3 [-3, -3] | -1.9 [-1.9, -1.9] | 168 |
| dec | 64 | 146 | 149 | -3 [-3, -3] | -1.7 [-1.7, -1.7] | 201 |
| dec | 128 | 182 | 183 | -2 [-2, -2] | -1.0 [-1.1, -1.0] | 349 |
| dec | 256 | 285 | 283 | 2 [2, 2] | 0.7 [0.7, 0.7] | 481 |
| dec | 512 | 492 | 484 | 9 [8, 9] | 1.7 [1.7, 1.7] | 702 |
| dec | 1024 | 888 | 880 | 8 [8, 8] | 0.9 [0.9, 1.0] | 1135 |
| dec | 4096 | 3345 | 3251 | 94 [94, 94] | 2.8 [2.8, 2.8] | 3801 |
| dec | 16384 | 12889 | 12771 | 117 [105, 124] | 0.9 [0.8, 1.0] | 14224 |

### 3d. How often is the paired difference positive?

Per round the difference of the per-round medians of two variants; all rounds of all processes pooled. share > 0 is the fraction of rounds in which the first variant is slower; p25 and p75 are the quartiles of the pooled differences. A difference is called resolved in the text when it has the same sign in at least 80 percent of the rounds (share > 0 of at least 0.80, or at most 0.20).

| op | bytes | conc - anim_sched: median | p25 | p75 | share > 0 | anim_repo - anim_sched: median | p25 | p75 | share > 0 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| enc | 32 | 40 | 39 | 43 | 1.00 | 4 | 4 | 5 | 0.98 |
| enc | 48 | 41 | 40 | 43 | 1.00 | 4 | 3 | 5 | 0.98 |
| enc | 64 | 47 | 46 | 48 | 1.00 | 1 | 0 | 3 | 0.80 |
| enc | 128 | 62 | 62 | 63 | 1.00 | -1 | -2 | -0 | 0.23 |
| enc | 256 | 87 | 83 | 90 | 1.00 | 2 | 1 | 3 | 0.86 |
| enc | 512 | 93 | 89 | 98 | 1.00 | 4 | 1 | 7 | 0.81 |
| enc | 1024 | 113 | 103 | 124 | 1.00 | 5 | 0 | 12 | 0.73 |
| enc | 4096 | 148 | 121 | 180 | 0.99 | 5 | -10 | 21 | 0.57 |
| enc | 16384 | -46 | -112 | 161 | 0.42 | -8 | -34 | 16 | 0.38 |
| dec | 32 | 38 | 37 | 41 | 1.00 | -0 | -1 | 1 | 0.33 |
| dec | 48 | 39 | 38 | 41 | 1.00 | 1 | 0 | 1 | 0.74 |
| dec | 64 | 39 | 38 | 40 | 0.99 | -7 | -8 | -6 | 0.01 |
| dec | 128 | 47 | 46 | 48 | 1.00 | -11 | -11 | -10 | 0.00 |
| dec | 256 | 65 | 61 | 68 | 1.00 | -8 | -9 | -7 | 0.01 |
| dec | 512 | 74 | 67 | 81 | 1.00 | -6 | -9 | -2 | 0.14 |
| dec | 1024 | 89 | 77 | 100 | 1.00 | -5 | -9 | 1 | 0.29 |
| dec | 4096 | 122 | 90 | 161 | 0.98 | 29 | 12 | 43 | 0.86 |
| dec | 16384 | -57 | -139 | 129 | 0.39 | 15 | -10 | 40 | 0.66 |

### 4. Hash-cost probes (modified code paths, not conformant)

These are timing probes on modified code, not HMAC-SHA3-256 and not KMAC256. Probe 1 drops the outer permutation of the HMAC and keeps the inner one (one Keccak-f for tails up to 118 bytes, that is records up to 150 bytes, and two at 256 bytes); probe 2 drops every permutation but keeps the framing, the absorption and all other code, so the AES work and the remaining overhead are what is left. Gains are conc - anim_sched, paired inside each round.

| op | bytes | Keccak-f per hash | Concertina | Animagus scheduled | conc - anim_sched | % of conc | anim_repo - anim_sched |
|---|---:|---|---:|---:|---:|---:|---:|
| enc | 32 | 2 (HMAC, as specified) | 3918 | 3877 | 39 [39, 46] | 1.0 [1.0, 1.2] | 4 [4, 7] |
| enc | 32 | 1 (probe 1) | 2035 | 1984 | 51 [50, 55] | 2.5 [2.5, 2.7] | -7 [-9, -4] |
| enc | 32 | 0 (probe 2) | 236 | 189 | 46 [46, 47] | 19.7 [19.7, 19.7] | -18 [-18, -16] |
| enc | 48 | 2 (HMAC, as specified) | 3980 | 3939 | 41 [39, 45] | 1.0 [1.0, 1.1] | 3 [3, 7] |
| enc | 48 | 1 (probe 1) | 2095 | 2027 | 68 [66, 70] | 3.2 [3.2, 3.3] | 8 [8, 11] |
| enc | 48 | 0 (probe 2) | 277 | 226 | 51 [51, 58] | 18.5 [18.5, 20.5] | -1 [-1, 0] |
| enc | 64 | 2 (HMAC, as specified) | 4034 | 3986 | 46 [46, 49] | 1.1 [1.1, 1.2] | 1 [0, 4] |
| enc | 64 | 1 (probe 1) | 2143 | 2072 | 72 [69, 73] | 3.3 [3.2, 3.4] | 6 [6, 10] |
| enc | 64 | 0 (probe 2) | 314 | 247 | 67 [67, 77] | 21.4 [21.3, 23.9] | 7 [6, 8] |
| enc | 256 | 3 (HMAC, as specified) | 6280 | 6192 | 88 [84, 89] | 1.4 [1.3, 1.4] | 2 [1, 3] |
| enc | 256 | 2 (probe 1) | 4437 | 4356 | 83 [79, 86] | 1.9 [1.8, 1.9] | 3 [-1, 3] |
| enc | 256 | 0 (probe 2) | 711 | 641 | 70 [38, 71] | 9.8 [5.4, 9.9] | -0 [-0, 4] |
| dec | 32 | 2 (HMAC, as specified) | 3919 | 3880 | 38 [36, 43] | 1.0 [0.9, 1.1] | -0 [-1, 14] |
| dec | 32 | 1 (probe 1) | 2034 | 1984 | 50 [49, 55] | 2.5 [2.4, 2.7] | -9 [-9, -8] |
| dec | 32 | 0 (probe 2) | 240 | 189 | 51 [51, 51] | 21.1 [21.1, 21.2] | -18 [-18, -18] |
| dec | 48 | 2 (HMAC, as specified) | 3980 | 3940 | 39 [38, 43] | 1.0 [1.0, 1.1] | 1 [0, 1] |
| dec | 48 | 1 (probe 1) | 2095 | 2026 | 69 [68, 71] | 3.3 [3.2, 3.4] | 9 [8, 9] |
| dec | 48 | 0 (probe 2) | 291 | 226 | 65 [65, 67] | 22.5 [22.5, 22.9] | -1 [-1, -0] |
| dec | 64 | 2 (HMAC, as specified) | 4030 | 3990 | 38 [38, 41] | 0.9 [0.9, 1.0] | -6 [-9, -6] |
| dec | 64 | 1 (probe 1) | 2144 | 2071 | 72 [71, 73] | 3.4 [3.3, 3.4] | 6 [5, 8] |
| dec | 64 | 0 (probe 2) | 315 | 247 | 68 [68, 69] | 21.5 [21.5, 21.8] | 6 [6, 6] |
| dec | 256 | 3 (HMAC, as specified) | 6262 | 6195 | 66 [64, 66] | 1.0 [1.0, 1.1] | -8 [-8, -8] |
| dec | 256 | 2 (probe 1) | 4423 | 4355 | 67 [65, 67] | 1.5 [1.5, 1.5] | -7 [-7, -5] |
| dec | 256 | 0 (probe 2) | 707 | 646 | 61 [34, 62] | 8.7 [4.9, 8.7] | -5 [-5, -4] |

### 5. Ratio of Animagus (scheduled) to HCTR2 variants, latency, typical, ratio of the per-process values

| op | bytes | anim_sched / HCTR2 ref (CLMUL) | anim_sched / HCTR2 ref (generic POLYVAL) | anim_sched / HCTR2 tuned (64-bit multiplication POLYVAL) | conc / HCTR2 ref (CLMUL) |
|---|---:|---:|---:|---:|---:|
| enc | 32 | 27.8 [27.8, 27.9] | 7.14 [7.03, 7.37] | 7.94 [7.94, 7.95] | 28.1 [28.1, 28.2] |
| enc | 48 | 27.6 [27.6, 27.6] | 4.67 [4.58, 4.82] | 5.44 [5.44, 5.44] | 27.9 [27.8, 27.9] |
| enc | 64 | 27.3 [27.3, 27.3] | 3.47 [3.38, 3.56] | 4.15 [4.15, 4.15] | 27.6 [27.6, 27.6] |
| enc | 128 | 22.6 [22.6, 22.6] | 1.72 [1.69, 1.78] | 2.14 [2.14, 2.14] | 22.9 [22.9, 22.9] |
| enc | 256 | 21.7 [21.7, 21.7] | 1.25 [1.23, 1.29] | 1.59 [1.59, 1.59] | 22.0 [22.0, 22.0] |
| enc | 512 | 21.1 [21.1, 21.1] | 1.05 [1.03, 1.08] | 1.35 [1.35, 1.35] | 21.3 [21.2, 21.3] |
| enc | 1024 | 21.1 [21.1, 21.1] | 0.95 [0.93, 0.98] | 1.23 [1.22, 1.23] | 21.2 [21.2, 21.2] |
| enc | 4096 | 19.9 [19.9, 19.9] | 0.85 [0.83, 0.87] | 1.10 [1.10, 1.10] | 20.0 [20.0, 20.0] |
| enc | 16384 | 19.7 [19.7, 19.8] | 0.81 [0.79, 0.83] | 1.05 [1.05, 1.06] | 19.7 [19.7, 19.8] |
| dec | 32 | 27.9 [27.9, 28.0] | 7.16 [7.01, 7.39] | 7.95 [7.95, 7.96] | 28.2 [28.2, 28.3] |
| dec | 48 | 27.6 [27.6, 27.6] | 4.68 [4.58, 4.83] | 5.44 [5.44, 5.44] | 27.9 [27.9, 27.9] |
| dec | 64 | 27.3 [27.3, 27.3] | 3.47 [3.38, 3.56] | 4.15 [4.15, 4.16] | 27.5 [27.5, 27.6] |
| dec | 128 | 22.6 [22.6, 22.6] | 1.73 [1.69, 1.78] | 2.14 [2.14, 2.15] | 22.9 [22.8, 22.9] |
| dec | 256 | 21.7 [21.7, 21.7] | 1.25 [1.23, 1.29] | 1.59 [1.59, 1.59] | 21.9 [21.9, 21.9] |
| dec | 512 | 21.1 [21.1, 21.1] | 1.05 [1.03, 1.08] | 1.35 [1.35, 1.35] | 21.2 [21.2, 21.3] |
| dec | 1024 | 21.1 [21.1, 21.1] | 0.95 [0.93, 0.98] | 1.23 [1.23, 1.23] | 21.2 [21.2, 21.2] |
| dec | 4096 | 19.9 [19.9, 19.9] | 0.85 [0.83, 0.87] | 1.10 [1.10, 1.10] | 20.0 [20.0, 20.0] |
| dec | 16384 | 19.7 [19.7, 19.8] | 0.81 [0.79, 0.83] | 1.05 [1.05, 1.05] | 19.7 [19.7, 19.7] |

Latency at 16 KiB, typical cycles, per process (to see whether the order of the modes is stable):

| op | process | anim_sched | conc | HCTR2 ref generic | HCTR2 tuned 64-bit mult. | HCTR2 ref CLMUL |
|---|---:|---:|---:|---:|---:|---:|
| enc | 1 | 254592 | 254514 | 314810 | 241304 | 12888 |
| enc | 2 | 254381 | 254406 | 322114 | 241304 | 12929 |
| enc | 3 | 254353 | 254374 | 312825 | 241264 | 12888 |
| enc | 4 | 254532 | 254588 | 304886 | 241280 | 12887 |
| enc | 5 | 254350 | 254477 | 321766 | 241288 | 12894 |
| dec | 1 | 254550 | 254466 | 314812 | 241313 | 12889 |
| dec | 2 | 254346 | 254452 | 322105 | 241338 | 12890 |
| dec | 3 | 254358 | 254358 | 312826 | 241302 | 12889 |
| dec | 4 | 254544 | 254476 | 304879 | 241298 | 12888 |
| dec | 5 | 254351 | 254332 | 321764 | 241305 | 12896 |

### 6. Throughput, independent records (typical cycles per byte)

Encryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | HCTR2 64-bit mult. POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 32 | 122.56 | 121.49 | 121.31 | 3.68 | 16.89 | 15.26 | 298.68 |
| 48 | 83.00 | 82.26 | 82.20 | 2.66 | 17.53 | 15.12 | 202.35 |
| 64 | 63.09 | 62.39 | 62.36 | 2.13 | 18.02 | 15.03 | 153.93 |
| 128 | 32.51 | 32.03 | 32.04 | 1.40 | 18.60 | 14.98 | 80.30 |
| 256 | 24.53 | 24.19 | 24.19 | 1.12 | 19.34 | 15.30 | 54.11 |
| 512 | 20.46 | 20.28 | 20.27 | 0.97 | 19.35 | 15.07 | 40.84 |
| 1024 | 18.38 | 18.27 | 18.27 | 0.87 | 19.34 | 14.95 | 34.30 |
| 4096 | 16.31 | 16.28 | 16.28 | 0.82 | 19.28 | 14.86 | 28.38 |
| 16384 | 15.53 | 15.53 | 15.53 | 0.79 | 19.24 | 14.80 | 26.52 |

Decryption:

| bytes | Concertina | Animagus, repository order | Animagus, scheduled | HCTR2 ref, CLMUL POLYVAL | HCTR2 ref, generic POLYVAL | HCTR2 64-bit mult. POLYVAL | Animagus library as published |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 32 | 122.59 | 121.42 | 121.42 | 3.64 | 16.87 | 15.27 | 299.25 |
| 48 | 82.99 | 82.23 | 82.21 | 2.66 | 17.52 | 15.12 | 202.61 |
| 64 | 63.03 | 62.36 | 62.46 | 2.13 | 18.01 | 15.04 | 154.16 |
| 128 | 32.45 | 32.02 | 32.10 | 1.40 | 18.59 | 14.98 | 80.38 |
| 256 | 24.47 | 24.17 | 24.20 | 1.12 | 19.35 | 15.30 | 54.14 |
| 512 | 20.42 | 20.26 | 20.28 | 0.97 | 19.35 | 15.07 | 40.86 |
| 1024 | 18.36 | 18.26 | 18.27 | 0.87 | 19.34 | 14.95 | 34.29 |
| 4096 | 16.31 | 16.28 | 16.27 | 0.82 | 19.28 | 14.86 | 28.37 |
| 16384 | 15.53 | 15.53 | 15.53 | 0.79 | 19.24 | 14.80 | 26.52 |

Paired throughput difference conc - anim_sched, cycles per byte and percent of conc (median over processes [min, max]):

| op | bytes | conc - anim_sched | % of conc | anim_repo - anim_sched | % of anim_repo |
|---|---:|---:|---:|---:|---:|
| enc | 32 | 1.185 [1.180, 1.420] | 0.96 [0.96, 1.15] | 0.180 [0.160, 0.240] | 0.14 [0.13, 0.20] |
| enc | 48 | 0.810 [0.570, 1.090] | 0.97 [0.69, 1.30] | 0.070 [-0.170, 0.140] | 0.09 [-0.21, 0.17] |
| enc | 64 | 0.710 [0.700, 0.750] | 1.11 [1.11, 1.17] | 0.020 [0.010, 0.040] | 0.03 [0.02, 0.06] |
| enc | 128 | 0.470 [0.470, 0.480] | 1.45 [1.44, 1.48] | 0.000 [-0.010, 0.020] | 0.00 [-0.03, 0.06] |
| enc | 256 | 0.340 [0.340, 0.345] | 1.39 [1.35, 1.39] | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] |
| enc | 512 | 0.180 [0.180, 0.190] | 0.88 [0.88, 0.91] | 0.010 [0.000, 0.010] | 0.05 [0.00, 0.05] |
| enc | 1024 | 0.110 [0.105, 0.110] | 0.60 [0.57, 0.60] | 0.000 [0.000, 0.010] | 0.00 [0.00, 0.05] |
| enc | 4096 | 0.030 [0.030, 0.030] | 0.18 [0.18, 0.18] | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] |
| enc | 16384 | 0.000 [-0.010, 0.000] | 0.00 [-0.06, 0.00] | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] |
| dec | 32 | 1.160 [1.080, 1.310] | 0.95 [0.88, 1.07] | 0.020 [0.010, 0.470] | 0.02 [0.01, 0.38] |
| dec | 48 | 0.760 [0.740, 0.860] | 0.92 [0.88, 1.04] | 0.010 [0.010, 0.020] | 0.01 [0.01, 0.02] |
| dec | 64 | 0.560 [0.540, 0.600] | 0.87 [0.86, 0.95] | -0.110 [-0.110, -0.105] | -0.18 [-0.18, -0.16] |
| dec | 128 | 0.350 [0.340, 0.360] | 1.08 [1.05, 1.08] | -0.080 [-0.080, -0.080] | -0.25 [-0.25, -0.25] |
| dec | 256 | 0.270 [0.270, 0.270] | 1.10 [1.06, 1.10] | -0.030 [-0.030, -0.030] | -0.12 [-0.12, -0.12] |
| dec | 512 | 0.140 [0.140, 0.140] | 0.69 [0.69, 0.69] | -0.010 [-0.010, -0.010] | -0.05 [-0.05, -0.05] |
| dec | 1024 | 0.090 [0.090, 0.100] | 0.49 [0.49, 0.54] | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] |
| dec | 4096 | 0.030 [0.030, 0.030] | 0.18 [0.18, 0.18] | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] |
| dec | 16384 | 0.000 [-0.010, 0.000] | 0.00 [-0.06, 0.00] | 0.000 [0.000, 0.000] | 0.00 [0.00, 0.00] |

Throughput at 16 KiB per process (typical cycles per byte):

| op | process | anim_sched | conc | HCTR2 ref generic | HCTR2 tuned 64-bit mult. | HCTR2 ref CLMUL |
|---|---:|---:|---:|---:|---:|---:|
| enc | 1 | 15.540 | 15.540 | 19.240 | 14.800 | 0.790 |
| enc | 2 | 15.530 | 15.530 | 19.690 | 14.800 | 0.790 |
| enc | 3 | 15.530 | 15.530 | 19.120 | 14.800 | 0.790 |
| enc | 4 | 15.540 | 15.540 | 18.640 | 14.800 | 0.790 |
| enc | 5 | 15.530 | 15.530 | 19.650 | 14.800 | 0.790 |
| dec | 1 | 15.540 | 15.530 | 19.240 | 14.800 | 0.790 |
| dec | 2 | 15.530 | 15.530 | 19.690 | 14.800 | 0.790 |
| dec | 3 | 15.530 | 15.530 | 19.120 | 14.800 | 0.790 |
| dec | 4 | 15.540 | 15.530 | 18.640 | 14.800 | 0.790 |
| dec | 5 | 15.530 | 15.530 | 19.650 | 14.800 | 0.790 |

### 7. Key setup

| design | cycles | microseconds |
|---|---:|---:|
| Animagus (harness, repository KDF) | 27034 [27018, 27377] | 10.4 |
| Concertina (x86 port) | 31008 [30900, 31213] | 12.0 |
| HCTR2 tuned (AES-NI key schedule) | 454 [454, 454] | 0.2 |
| HCTR2 reference over shared AES (its own key setup) | 485 [485, 485] | 0.2 |
| HCTR2 reference as published | 521 [521, 525] | 0.2 |
| Animagus library animagus_init | 29089 [28992, 29256] | 11.2 |

### 8. 48-byte experiment, raw repetitions (real HMAC, ready key, direct 16-byte tweak)

All 6000 timings per variant and process are kept in repetition order. Repetition b of one round was timed for the three variants one after the other (rotating and reversing order), on the same start inputs and buffer address, so the timings with the same b and round form a triple measured within about 100 microseconds.

Pooled timings of all rounds and processes (cycles per record):

| op | variant | repetitions | median | p10 | p90 | minimum |
|---|---|---:|---:|---:|---:|---:|
| enc | anim_repo | 30000 | 3944 | 3938 | 4108 | 3856 |
| enc | anim_sched | 30000 | 3940 | 3935 | 4105 | 3854 |
| enc | conc | 30000 | 3981 | 3976 | 4147 | 3894 |
| dec | anim_repo | 30000 | 3941 | 3937 | 4109 | 3855 |
| dec | anim_sched | 30000 | 3941 | 3935 | 4109 | 3854 |
| dec | conc | 30000 | 3981 | 3976 | 4149 | 3892 |

Differences within a triple (first minus second variant, positive = second variant faster), pooled over all triples: median, 25th and 75th percentile, share of triples with a positive difference; and the median of each process's triples, median [min, max] over processes.

| op | difference | triples | median | p25 | p75 | positive share | per-process median [min, max] |
|---|---|---:|---:|---:|---:|---:|---:|
| enc | conc - anim_sched | 30000 | 42 | 38 | 46 | 96 % | 41 [40, 45] |
| enc | anim_repo - anim_sched | 30000 | 4 | 1 | 7 | 79 % | 4 [3, 7] |
| enc | conc - anim_repo | 30000 | 38 | 34 | 42 | 96 % | 38 [33, 41] |
| dec | conc - anim_sched | 30000 | 40 | 36 | 44 | 96 % | 39 [39, 44] |
| dec | anim_repo - anim_sched | 30000 | 1 | -2 | 4 | 56 % | 1 [1, 1] |
| dec | conc - anim_repo | 30000 | 40 | 36 | 43 | 96 % | 38 [38, 43] |

