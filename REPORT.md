# Animagus, Concertina and HCTR2 on one platform

This report compares the wide-block modes Animagus, Concertina and HCTR2 on one platform, with the same code for every component the designs have in common. It reports the primitive costs e, d and h, a latency model checked against measurement, single-record latency in both directions, throughput, the effect of the keyed-hash cost, and HCTR2 as a baseline. The platform is an Intel Xeon at 2.3 GHz (KVM virtual machine, 2 vCPU, AES-NI and PCLMULQDQ, no SHA-3 instructions), Linux 6.18.44, gcc 13.3 with -O3. Cycles are TSC reference cycles, 1 cycle = 0.435 ns at 2.30 GHz. The core clock cannot be read from inside the virtual machine, so these are not core cycles. All 24 measurement processes were pinned to vCPU 1 (the program checks the affinity mask and sched_getcpu() at the start, refuses to run if it cannot pin itself, and records the CPU again at the end). The vCPUs are not isolated from the host, and the data show host-dependent slow stretches that are described under Limits.

The short answer: with the same AES, Keccak and HMAC code in every design, Animagus is faster than Concertina by 37 to 55 cycles for records of 32 to 128 bytes in both directions (1.2 to 1.8 percent), by 52 to 64 cycles from 256 bytes to 1 KiB, and by about 100 cycles (0.2 percent) at 4 KiB. The difference is positive in 84 to 96 percent of the individual rounds from 32 bytes to 4 KiB and is not resolved at 16 KiB. It is small because two HMAC-SHA3-256 computations take about 2775 of the 2950 cycles of a 48-byte record. The gain comes mostly from the shorter AES chain, three layers against five at 48 bytes and against four at 32 bytes. Issuing the last head calls before CTR and the output hash adds 7 to 18 cycles at 48 to 128 bytes, costs 9 to 12 cycles at 32 bytes and has no resolved effect from 256 bytes up; the model predicted 27 cycles at 48 bytes. Against HCTR2 with carry-less multiplication both designs are 19 to 24 times slower at every length. With the constant-time portable POLYVAL, HCTR2 is faster up to 1 KiB and Animagus is 6 percent faster at 4 KiB and 10 percent faster at 16 KiB. With the reference's generic POLYVAL, Animagus is faster from 256 bytes.

## What is shared and what is not

The Concertina repository targets AArch64 and does not build on x86. The Animagus repository's SHA-3 and HMAC are written for simplicity and side-channel hygiene, not speed: a loop-based Keccak, the 130-bit frame absorbed bit by bit, intermediate values cleared. Running the two repositories as they are would compare two hash implementations, not two modes. We therefore built a harness in which every component that two designs have in common is one piece of code.

| component | Animagus | Concertina | HCTR2 |
|---|---|---|---|
| AES block, two-key parallel pair | prims.h | prims.h | prims.h, called from the reference |
| CTR keystream | prims.h, counter J xor BE128(i) | prims.h, same encoding | prims.h, XCTR counter |
| AES key schedule | Linux crypto_aes_ctx | same | same layout |
| Keccak-f[1600] | scalar round macro from the Concertina repository | same | none |
| HMAC-SHA3-256 | one routine, precomputed pad states | same | none |
| Key derivation | Animagus repository HMAC, own labels | same HMAC, own labels | none |
| Head | two branches and seed, 2h + 3e | four-round Feistel, 2h + 5e | reference hctr2_crypt, unmodified |
| POLYVAL | none | none | reference CLMUL assembly, reference generic code, constant-time 64-bit multiplication code from the Concertina repository, own CLMUL code |

The variants in the tables are named as follows. anim_lib is the public API of the Animagus library as published (animagus_encrypt and animagus_decrypt, built like the repository's release target with its own Keccak and HMAC). anim_repo is the harness port of Animagus in the repository's code order: CTR, output HMAC, then the final two head AES calls. anim_sched is the same port with the final head calls issued before CTR and the output HMAC. conc is the x86 port of Concertina. The HCTR2 variants are hctr2_ref (google/hctr2 reference, block cipher on the shared AES, CLMUL assembly POLYVAL), hctr2_ref_gen (the same with the reference's generic POLYVAL), hctr2_ref_asis (the reference exactly as published, with its own AES-NI and XCTR assembly), hctr2_tuned (own CLMUL POLYVAL) and hctr2_tuned_ct (the constant-time 64-bit multiplication POLYVAL from the Concertina repository). In the tables "Animagus" means anim_sched unless the column says otherwise.

prims.h is a single file compiled into both the harness and the HCTR2 reference unit with the same flags. Only the three calls through which the reference reaches the block cipher (aes_encrypt, aes_decrypt, xctr_crypt) are redirected to it. HCTR2 was also run exactly as published to see what sharing the AES layer does to it. Shared minus published is between -5 and 0 cycles for records up to 128 bytes, 19 to 24 cycles (3.4 to 8.0 percent) at 256 to 1024 bytes, and 12 to 18 cycles (0.1 to 0.6 percent) at 4 and 16 KiB, so the shared AES costs HCTR2 a few percent at 256 to 1024 bytes and does not favour it. The table is in section 3c of [report_aes256.md](results/reference-run/report_aes256.md).

Animagus and Concertina run as ports inside the harness. Concertina's port keeps its encoding, role bytes and KDF labels and was checked against the repository's known-answer vectors. Animagus is measured in the two code orders described above; the scheduled order is the one the latency analysis of the design assumes.

Before any measurement the harness runs 11655 checks with no failure: Animagus against the repository library for 63 key and length cases, in place and out of place, in both orders; the HMAC frames against the repository's own functions for tails of 0 to 440 bytes; 45 Concertina vectors; the official HCTR2 vectors for all builds, including in place; and a cross-check that the four HCTR2 builds agree on 1422 random key, tweak and length combinations. Changing the start counter of the shared XCTR code from 1 to 2 makes 4008 of the checks fail. A second build with AddressSanitizer and UndefinedBehaviorSanitizer (`make sanitize`) passes the same checks and runs 100 rounds of the micro, setup and 48-byte record measurements without a report. It is never used for timing.

Latency is measured on a chain in which record i+1 takes the output of record i as input and as its 16-byte tweak, so consecutive records cannot overlap. The key is set up once and the tweak is passed directly, as in a record protocol with a ready key. Both HMACs are computed in full. One timed repetition is a chain of 1 to 20 records (about 25 microseconds of work up to 1 KiB, a single record from 4 KiB), in place, and its time is divided by the chain length. A process runs 100 rounds. In each round the variants of a group (Animagus in both orders and Concertina, or the six other variants) start from the same plaintext and tweak and use the same buffer address, a random 16-byte-aligned offset. The round consists of 60 repetitions; in each repetition every variant of the group is timed once, in an order that rotates and reverses from repetition to repetition so that each variant takes each position equally often. The groups are visited in a new random order in every round. Of the 60 repetitions per variant and round we keep the minimum and the median. Three statistics appear in the report. Typical is the median over the 100 rounds of the per-round median. Fastest is the median over rounds of the per-round minimum. Best observed is the minimum over all rounds of the per-round minimum, the cost in the undisturbed state, because disturbances of the host only add time. Differences between variants are formed inside each round from timings that were taken back to back on identical inputs and are then summarised over rounds ("paired"). We use 5 independent process launches for AES-256 and 3 for AES-128, and report the median over processes with the [min, max] over processes in brackets.

## e, d and h

<!-- table:edh -->
| quantity | AES-256, cycles | AES-128, cycles |
|---|---:|---:|
| e, one AES block forward | 26.6 | 19.5 |
| d, one AES block inverse | 26.6 | 19.5 |
| two independent blocks under two keys | 26.6 | 19.5 |
| Keccak-f[1600] | 673.4 | 673.4 |
| h, HMAC-SHA3-256, 16-byte tail | 1387.7 | 1387.0 |
| h, 1024-byte tail | 6705.3 | 6706.0 |
<!-- /table -->

Best observed values, median over processes. Over the five AES-256 processes the range is at most 0.5 cycles for e, d and Keccak-f and 1.4 cycles for h(16-byte tail). Typical values of the AES-256 processes are 26.6 for e, 682 for Keccak-f and 1430 for h(16-byte tail); the typical Keccak-f and h are higher because many rounds run in a slow state of the host (see Limits). The generated table with typical, best and fastest values is in section 1 of [report_aes256.md](results/reference-run/report_aes256.md).

d/e is 1.00, so d < 3e holds with a large margin, and two independent AES calls cost one call, so the parallelism the model assumes exists on this core. One HMAC costs 52e with AES-256 and 71e with AES-128. The HMAC routine is the same for both frames: with a 16-byte tail the Animagus frame costs 1387.7 and the Concertina frame 1386.5 cycles (best observed).

## Latency against the model

The model has no fitted parameter. A record costs two complete HMAC-SHA3-256 computations in sequence, 2h, plus the AES layers on the critical path, each costing e (forward) or d (inverse) as measured above. Independent AES calls in one layer overlap, for example the two head branches, because two calls cost the same as one. No overlap between AES and Keccak work is assumed.

The layers follow from the data dependencies of the code. In Concertina the four Feistel rounds are four layers of forward AES; at 48 bytes the CTR block, which needs the output of the fourth round, is a fifth, and the output hash needs the ciphertext tail. In Animagus encryption the head pair (e) is followed by the seed call (e) and then the CTR block (e) that the output hash needs. The final head pair needs the seed value but not the CTR output. With the pair issued before CTR and the output hash (anim_sched) it is off the critical path, which gives 3 layers at 48 bytes. In the repository order it is issued after the output hash and the model counts it as exposed, 4 layers. In decryption the head pair and the final pair use d, so the layer sum is d + 2e (scheduled) and 2d + 2e (repository order) at 48 bytes, and 2d + e in both orders at 32 bytes. At equal AES cost the critical paths at 48 bytes are 2h + 3e for Animagus and 2h + 5e for Concertina, a predicted difference of 2e in encryption and 3e - d in decryption, 53 cycles in both.

At 32 bytes the tail is empty, so there is no CTR layer and both HMAC inputs, the one before and the one after the head, depend only on the role byte and the tweak. Neither hash waits for an AES result. The AES chains have 3 layers in Animagus (head pair, seed, final pair) and 4 in Concertina, in both orders of Animagus, a predicted difference of e in encryption and 3e - 2d in decryption. Because the hash inputs are known at the start, the two hashes and the AES chain could be overlapped in principle, on two cores for example, which would bring the latency towards h + 3e and h + 4e. The model does not assume this. It describes this harness, which runs the two hashes one after the other on one thread, and the measured values below agree with the sum. We did not measure the two-core case or an implementation that interleaves the hashes on one core.

<!-- table:model -->
| bytes | design | direction | model | predicted | measured | error |
|---:|---|---|---|---:|---:|---:|
| 32 | Concertina | enc | 2h + 4e | 2965 | 2989 | +0.8 % |
| 32 | Concertina | dec | 2h + 4e | 2965 | 3002 | +0.3 % |
| 32 | Animagus, scheduled | enc | 2h + 3e | 2911 | 2947 | +1.4 % |
| 32 | Animagus, scheduled | dec | 2h + 2d + e | 2911 | 2937 | +1.1 % |
| 32 | Animagus, repository order | enc | 2h + 3e | 2911 | 2943 | +1.5 % |
| 32 | Animagus, repository order | dec | 2h + 2d + e | 2911 | 2916 | +0.9 % |
| 48 | Concertina | enc | 2h + 5e | 2988 | 2998 | +0.4 % |
| 48 | Concertina | dec | 2h + 5e | 2988 | 3002 | +0.5 % |
| 48 | Animagus, scheduled | enc | 2h + 3e | 2941 | 2944 | +0.1 % |
| 48 | Animagus, scheduled | dec | 2h + d + 2e | 2941 | 2952 | +0.5 % |
| 48 | Animagus, repository order | enc | 2h + 4e | 2967 | 2954 | -0.4 % |
| 48 | Animagus, repository order | dec | 2h + 2d + 2e | 2967 | 2958 | -0.2 % |
<!-- /table -->

Typical latency of each design, AES-256, predicted from the typical e, d and h of the same process and compared with the typical latency of the same process, median over the five processes. The record latency of each direction is its own measurement, not a copy of the other direction. All twelve rows are within -0.4 and +1.5 percent. The [min, max] over processes (section 2 of the generated report) is wide in some rows, for example -9.8 to +1.0 percent for Concertina at 32 bytes, because in process 1 the micro measurement ran mostly in the slow state of the host (typical Keccak-f 925 cycles, 88 of 100 rounds slow) while its 48-byte record measurements did not, so that process predicts about 1000 cycles more than it measures (3975 against 3005 for Concertina at 48 bytes). The other four processes are within -1.1 and +2.9 percent. With best-observed values on both sides the medians are within -2.4 and +0.8 percent (section 2b of the generated report). The largest negative errors are Animagus in the repository order at 48 bytes (-2.4 percent in encryption) and Concertina encryption at 48 bytes (-1.8 percent): the best records are faster than the sum of the isolated costs, so the records overlap part of the work that the model adds up. We did not determine which part, and the no-overlap assumption should be read as an upper bound.

<!-- table:diff -->
| bytes | op | difference | predicted | measured, typical | measured, fastest |
|---:|---|---|---:|---:|---:|
| 32 | enc | anim_repo - anim_sched | 0 | -9 [-12, -8] | -11 [-13, -9] |
| 32 | enc | conc - anim_sched | 27 | 40 [35, 42] | 38 [37, 38] |
| 32 | enc | conc - anim_repo | 27 | 49 [46, 55] | 48 [48, 52] |
| 32 | dec | anim_repo - anim_sched | 0 | -12 [-14, -10] | -10 [-14, -10] |
| 32 | dec | conc - anim_sched | 27 | 37 [33, 40] | 36 [36, 37] |
| 32 | dec | conc - anim_repo | 27 | 49 [45, 54] | 47 [47, 51] |
| 48 | enc | anim_repo - anim_sched | 27 | 10 [9, 11] | 9 [8, 10] |
| 48 | enc | conc - anim_sched | 53 | 55 [53, 55] | 52 [50, 53] |
| 48 | enc | conc - anim_repo | 27 | 45 [43, 46] | 43 [42, 44] |
| 48 | dec | anim_repo - anim_sched | 27 | 8 [4, 9] | 8 [6, 9] |
| 48 | dec | conc - anim_sched | 53 | 52 [48, 54] | 50 [50, 53] |
| 48 | dec | conc - anim_repo | 27 | 44 [43, 47] | 43 [43, 44] |
<!-- /table -->

Predicted from the best-observed e and d of AES-256 and compared with the paired differences measured in the records. The total difference to Concertina agrees with the prediction at 48 bytes (55 against 53 in encryption, 52 against 53 in decryption), but the two parts it consists of do not. Animagus in the repository order is already 45 [43, 46] cycles ahead of Concertina at 48 bytes, where the model predicts e = 27, and the reordering adds 10 [9, 11] cycles, where the model predicts 27. At 32 bytes the difference to Concertina is 40 [35, 42] cycles against a predicted 27, and the reordering does not help: the repository order is 9 to 12 cycles faster. Per layer of difference, Concertina is 45 to 49 cycles behind the repository order (predicted 27), and the reordering gains 10 where 27 are predicted, so the exposed layer of the repository order costs less than the model assumes. We did not isolate the reason for either deviation; the data show that the measured parts differ from the modelled ones while their sum at 48 bytes agrees. Most of the advantage over Concertina is present in the repository order, which has no scheduling change: 45 of 55 cycles at 48 bytes in encryption, and at 32 bytes all of it (49 against 40).

## Single-record latency

Cycles per record, AES-256, typical values. Animagus is anim_sched. Gain is Concertina minus Animagus formed inside each round, positive meaning Animagus is faster, as median over the five processes [min, max]; gain % is the same difference relative to Concertina in the same round. The gain is the median of the per-round differences, not the difference of the two printed columns: the columns are medians of each variant over the rounds. They agree where the noise is small and differ where rounds vary by thousands of cycles, as at 16 KiB. The last two columns are the HCTR2 reference with CLMUL POLYVAL and with its generic POLYVAL.

Encryption:

<!-- table:lat_enc -->
| bytes | Concertina | Animagus | gain | gain % | HCTR2 CLMUL | HCTR2 generic |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 2989 | 2947 | 40 [35, 42] | 1.29 [0.92, 1.42] | 125 | 582 |
| 48 | 2998 | 2944 | 55 [53, 55] | 1.75 [1.72, 1.83] | 133 | 913 |
| 64 | 3010 | 2959 | 50 [48, 52] | 1.65 [1.52, 1.71] | 138 | 1248 |
| 128 | 3115 | 3067 | 49 [47, 50] | 1.55 [1.49, 1.58] | 160 | 2577 |
| 256 | 4690 | 4637 | 53 [52, 54] | 1.08 [1.08, 1.13] | 243 | 5276 |
| 512 | 7782 | 7738 | 56 [54, 58] | 0.70 [0.68, 0.73] | 385 | 10680 |
| 1024 | 14069 | 14020 | 64 [60, 67] | 0.45 [0.41, 0.46] | 678 | 21424 |
| 4096 | 50048 | 49925 | 105 [88, 120] | 0.20 [0.16, 0.23] | 2446 | 85855 |
| 16384 | 192046 | 192282 | 381 [343, 398] | 0.18 [0.16, 0.20] | 9530 | 344932 |
<!-- /table -->

Decryption:

<!-- table:lat_dec -->
| bytes | Concertina | Animagus | gain | gain % | HCTR2 CLMUL | HCTR2 generic |
|---:|---:|---:|---:|---:|---:|---:|
| 32 | 3002 | 2937 | 37 [33, 40] | 1.21 [1.12, 1.33] | 124 | 583 |
| 48 | 3002 | 2952 | 52 [48, 54] | 1.71 [1.54, 1.80] | 132 | 919 |
| 64 | 3014 | 2972 | 48 [46, 48] | 1.53 [1.42, 1.61] | 138 | 1246 |
| 128 | 3131 | 3095 | 46 [46, 48] | 1.43 [1.39, 1.48] | 160 | 2575 |
| 256 | 4702 | 4642 | 52 [51, 52] | 1.05 [1.02, 1.08] | 243 | 5281 |
| 512 | 7836 | 7780 | 53 [49, 56] | 0.63 [0.62, 0.70] | 384 | 10653 |
| 1024 | 14073 | 14030 | 64 [60, 66] | 0.43 [0.41, 0.46] | 678 | 21416 |
| 4096 | 50038 | 49906 | 101 [85, 131] | 0.19 [0.16, 0.25] | 2447 | 85806 |
| 16384 | 192860 | 193095 | 258 [199, 329] | 0.12 [0.10, 0.17] | 9540 | 345704 |
<!-- /table -->

The gain is 40, 55, 50 and 49 cycles in encryption and 37, 52, 48 and 46 in decryption at 32, 48, 64 and 128 bytes, which is 1.2 to 1.8 percent. At 256 to 1024 bytes it is 52 to 64 cycles (1.1 percent at 256 bytes, 0.4 percent at 1 KiB) and at 4 KiB about 100 cycles (0.2 percent). The sign is the same in every process and in at least 84 percent of the individual rounds for every length up to 4 KiB (section 3d of the generated report). At 16 KiB the per-round difference between the two designs has quartiles of about -300 and +1200 cycles in encryption and -500 and +1050 in decryption, positive in 70 and 64 percent of the rounds, and the printed gain of 381 and 258 cycles is not a resolved result. We do not rank Animagus and Concertina at 16 KiB. The absolute gain grows from about 50 cycles at 256 bytes to about 105 at 4 KiB. The model does not predict this and the code order does not explain it (the two Animagus orders do not differ at 4 KiB), so we do not attribute it to a design choice and have not investigated it.

With AES-128 (2e = 39 cycles) the gain is 30, 42, 36 and 40 cycles in encryption and 27, 37, 32 and 36 in decryption at 32 to 128 bytes, 0.9 to 1.4 percent, and 34 to 45 cycles from 256 bytes to 1 KiB. The tables are in [report_aes128.md](results/reference-run/report_aes128.md).

The two Animagus orders differ as follows (anim_repo minus anim_sched, positive meaning the scheduled order is faster, median [min, max] over processes). At 48 bytes it is 10 [9, 11] cycles in encryption and 8 [4, 9] in decryption, at 64 bytes 10 and 7, at 128 bytes 18 and 12, which is 0.2 to 0.6 percent, and the scheduled order is faster in 73 to 84 percent of the rounds. At 32 bytes it is -9 [-12, -8] in encryption and -12 [-14, -10] in decryption: the repository order is faster in 72 and 77 percent of the rounds. From 256 bytes to 4 KiB the median is between -3 and +6 cycles, the quartiles span zero and 40 to 59 percent of the rounds favour the scheduled order, so there is no difference we can resolve. With AES-128 the effect at 48, 64 and 128 bytes is 4, 4 and 3 cycles in encryption and 1, 0 and 0 in decryption, and -9 and -10 at 32 bytes. The scheduled order is therefore a small gain for 48 to 128 byte records on this core, absent in AES-128 decryption, and nothing beyond that.

Fastest trials and typical times give the same ordering of Concertina and Animagus in every process for every length up to 4 KiB in both directions, and at 16 KiB in encryption. At 16 KiB in decryption the fastest-trial difference is 19 [0, 67] against 258 typical and is 0 in one process. For the two Animagus orders the two statistics agree in every process at 32 to 128 bytes. From 256 bytes up the sign differs between the statistics in some processes (for example 4 KiB in encryption: 0 typical, -12 fastest; 16 KiB: +119 typical, -105 fastest), which is what no difference looks like. Section 3b of the generated report has all rows.

Special 48-byte experiment, AES-256, both directions separately. The key is set up, the 16-byte tweak is passed directly with the record, and both HMACs are real. In each repetition b of each round the three variants are timed one after the other on the same start plaintext, tweak and buffer address, in a rotating and reversing order, and all 6000 timings of every variant and process (100 rounds times 60 repetitions) are stored in repetition order in the rec files, so every value below can be recomputed from the raw data. The pooled timings of the three variants over the five processes are:

<!-- table:rec48_pooled -->
| op | variant | repetitions | median | p10 | p90 | minimum |
|---|---|---:|---:|---:|---:|---:|
| enc | anim_repo | 30000 | 2959 | 2883 | 5626 | 2733 |
| enc | anim_sched | 30000 | 2953 | 2875 | 5620 | 2726 |
| enc | conc | 30000 | 3003 | 2926 | 5658 | 2775 |
| dec | anim_repo | 30000 | 2963 | 2885 | 5644 | 2801 |
| dec | anim_sched | 30000 | 2964 | 2879 | 5639 | 2797 |
| dec | conc | 30000 | 3006 | 2927 | 5677 | 2845 |
<!-- /table -->

The slowest tenth of the repetitions takes about 1.9 times the median in every variant. We did not identify the cause and have not checked how often such a disturbance hits only one variant of a repetition. The three timings of a repetition are taken within about 75 microseconds of each other, and the quartiles below show how much the disturbances widen the differences. Differences inside the triples of one repetition, first variant minus second (positive = second variant faster), pooled over all 30000 triples per direction, and per-process medians:

<!-- table:rec48 -->
| op | difference | triples | median | p25 | p75 | share > 0 | per-process median [min, max] |
|---|---|---:|---:|---:|---:|---:|---:|
| enc | conc - anim_sched | 30000 | 54 | 39 | 63 | 84 % | 54 [53, 55] |
| enc | anim_repo - anim_sched | 30000 | 10 | 1 | 24 | 76 % | 11 [9, 11] |
| enc | conc - anim_repo | 30000 | 44 | 29 | 53 | 82 % | 44 [43, 44] |
| dec | conc - anim_sched | 30000 | 52 | 35 | 63 | 83 % | 51 [51, 53] |
| dec | anim_repo - anim_sched | 30000 | 8 | -4 | 22 | 70 % | 9 [6, 10] |
| dec | conc - anim_repo | 30000 | 43 | 28 | 53 | 82 % | 43 [42, 45] |
<!-- /table -->

Animagus (scheduled) is ahead of Concertina in 84 percent of the triples in encryption and 83 percent in decryption, by a median of 54 and 52 cycles, which agrees with the per-round gains of the table above. The repository order is ahead of Concertina by 44 and 43 cycles in 82 percent of the triples, and the scheduled order is ahead of the repository order by 10 and 8 cycles in 76 and 70 percent. In decryption the lower quartile of that difference is -4, so the effect of the reordering at 48 bytes is a small shift, not a sign that holds in every triple.

## Cost of the keyed hash

To separate the AES chain from the hash we replaced the hash in both designs by one Keccak-f and by no permutation at all. These are timing probes on modified code paths, the outputs are not conformant, and they are not KMAC256 or any other standardized function. Probe 1 drops the outer permutation of the HMAC and keeps the inner one. For tails up to 118 bytes (records up to 150 bytes) that is one Keccak-f per hash, and at 256 bytes two, against two and three in the real HMAC. A KMAC256 implementation with a precomputed key state would need one permutation per hash on a short record, so we expect it to behave like probe 1, but we did not implement or measure KMAC256. Probe 2 drops every permutation and keeps the framing, the absorption, the AES work and all other code, so what is left is the AES chain plus the remaining overhead, not the AES chain alone. With one Keccak-f per hash the whole latency of both designs roughly halves, for example 2989 to 1569 cycles for Concertina at 32 bytes.

<!-- table:probe -->
| bytes | direction | Keccak-f per hash | Concertina | Animagus | gain | gain % |
|---:|---|---:|---:|---:|---:|---:|
| 32 | enc | 2 (HMAC) | 2989 | 2947 | 40 [35, 42] | 1.3 [0.9, 1.4] |
| 32 | enc | 1 (probe 1) | 1569 | 1513 | 39 [38, 40] | 2.5 [2.5, 2.6] |
| 32 | enc | 0 (probe 2) | 194 | 163 | 31 [30, 32] | 15.7 [15.6, 16.6] |
| 32 | dec | 2 (HMAC) | 3002 | 2937 | 37 [33, 40] | 1.2 [1.1, 1.3] |
| 32 | dec | 1 (probe 1) | 1568 | 1529 | 39 [37, 41] | 2.5 [2.3, 2.6] |
| 32 | dec | 0 (probe 2) | 194 | 164 | 31 [30, 33] | 15.9 [15.3, 16.6] |
| 48 | enc | 2 (HMAC) | 2998 | 2944 | 55 [53, 55] | 1.8 [1.7, 1.8] |
| 48 | enc | 1 (probe 1) | 1571 | 1519 | 52 [49, 53] | 3.3 [2.6, 3.4] |
| 48 | enc | 0 (probe 2) | 226 | 180 | 46 [45, 47] | 20.3 [20.1, 20.5] |
| 48 | dec | 2 (HMAC) | 3002 | 2952 | 52 [48, 54] | 1.7 [1.5, 1.8] |
| 48 | dec | 1 (probe 1) | 1572 | 1518 | 54 [53, 56] | 3.4 [3.3, 3.5] |
| 48 | dec | 0 (probe 2) | 228 | 180 | 48 [47, 51] | 21.1 [20.8, 21.9] |
<!-- /table -->

The absolute gain stays near 30 to 55 cycles while the hash cost changes, so the relative gain depends on how cheap the hash is: 1.3 percent with the HMAC, 2.5 with one Keccak-f per hash and 15.7 with none at 32 bytes, and 1.8, 3.3 and 20.3 at 48 bytes in encryption. The probe tables for 64 and 256 bytes are in section 4 of the generated report. On a core with SHA-3 instructions h is smaller and the relative gain should be larger. We could not measure that here. The scheduling effect (anim_repo minus anim_sched) in the probes is also small: 9 cycles at 48 bytes with one permutation in both directions, -5 with none, and negative at 32 bytes in every probe.

## HCTR2 as a baseline

Ratio of Animagus latency (scheduled, encryption) to three HCTR2 variants, each a complete mode on the same AES backend, as median over the five processes of the per-process ratio of typical latencies, with [min, max]. The decryption ratios differ from these by at most 0.3 in any column and are in section 5 of the generated report.

<!-- table:hctr2 -->
| bytes | HCTR2 reference, CLMUL | HCTR2 reference, generic POLYVAL | HCTR2, constant-time 64-bit multiplication POLYVAL |
|---:|---:|---:|---:|
| 32 | 23.5 [23.3, 28.4] | 5.01 [4.99, 6.11] | 6.94 [6.89, 8.37] |
| 48 | 22.1 [22.1, 22.2] | 3.23 [3.18, 3.33] | 4.70 [4.70, 4.73] |
| 64 | 21.5 [21.4, 21.7] | 2.38 [2.35, 2.46] | 3.57 [3.57, 3.61] |
| 128 | 19.2 [19.2, 19.2] | 1.19 [1.18, 1.24] | 1.85 [1.84, 1.85] |
| 256 | 19.1 [18.9, 19.2] | 0.88 [0.87, 0.91] | 1.39 [1.39, 1.40] |
| 512 | 20.1 [20.0, 20.3] | 0.73 [0.72, 0.75] | 1.17 [1.16, 1.17] |
| 1024 | 20.7 [20.6, 21.1] | 0.66 [0.65, 0.68] | 1.06 [1.05, 1.08] |
| 4096 | 20.4 [20.3, 20.4] | 0.58 [0.58, 0.60] | 0.94 [0.93, 0.94] |
| 16384 | 20.2 [20.0, 20.4] | 0.56 [0.56, 0.58] | 0.90 [0.89, 0.91] |
<!-- /table -->

With carry-less multiplication HCTR2 needs 125 to 160 cycles for 32 to 128 bytes against about 2950 to 3070 for Animagus, so replacing the polynomial hash by HMAC costs a factor of 19 to 24 on this processor at every length. Without it the answer depends on the portable POLYVAL. With the reference's generic code (about 21 cycles per byte) Animagus is slower below 256 bytes (1.19 at 128 bytes) and faster from 256 bytes (0.88), and needs 56 percent of the HCTR2 time at 16 KiB. With the constant-time 64-bit multiplication code (13.0 cycles per byte) HCTR2 is faster up to 1 KiB, where the ratio is 1.06, and Animagus is faster at 4 KiB (0.94) and at 16 KiB (0.90).

The 16 KiB ordering against the constant-time HCTR2, per process, AES-256 encryption (typical cycles, and best observed for the last two columns):

<!-- table:hctr2_16k -->
| process | Animagus | Concertina | HCTR2 64-bit mult. | HCTR2 generic | HCTR2 CLMUL | Animagus, best | HCTR2 64-bit mult., best |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 193433 | 193130 | 213538 | 345243 | 9537 | 184530 | 207860 |
| 2 | 194270 | 194460 | 213348 | 344932 | 9525 | 189096 | 210154 |
| 3 | 192088 | 191962 | 213338 | 340622 | 9521 | 188878 | 202182 |
| 4 | 190140 | 190716 | 213135 | 329429 | 9530 | 184512 | 201984 |
| 5 | 192282 | 192046 | 213258 | 345594 | 9540 | 188982 | 206538 |
<!-- /table -->

Animagus is ahead of the constant-time HCTR2 in every process in encryption. In decryption it is ahead in four of five processes by the same margin; in process 1 the decryption run at 16 KiB was in the slow state of the host and Animagus took 228338 cycles against 214848 for HCTR2 (best observed in that process 189118 against 205856). On best-observed values Animagus is ahead in all ten process and direction combinations, 184 to 189 thousand cycles against 202 to 210 thousand. With AES-128 it is ahead in all six combinations at 16 KiB (189 to 192 thousand against 212 thousand typical). Concertina has the same ordering against HCTR2 in every row, including the exception in process 1 (227331 cycles). Animagus is therefore ahead of the constant-time HCTR2 by about 10 percent at 16 KiB, but a slow stretch of the host adds 15 to 20 percent to a 16 KiB record of the Keccak-based designs (228338 cycles in process 1 against about 193000 in the others), which is more than the margin, so the ordering can flip on a host in that state. HCTR2 does not use Keccak and did not change. Against HCTR2 with CLMUL (9.5 thousand cycles) there is no ordering question.

## Throughput

Independent records, encryption, AES-256, typical cycles per byte.

<!-- table:thr -->
| bytes | Concertina | Animagus | HCTR2 CLMUL | HCTR2 generic | HCTR2 64-bit mult. |
|---:|---:|---:|---:|---:|---:|
| 32 | 93.52 | 91.33 | 2.46 | 17.55 | 12.98 |
| 48 | 62.47 | 61.35 | 1.84 | 18.59 | 12.86 |
| 64 | 47.03 | 46.28 | 1.49 | 19.18 | 12.81 |
| 128 | 24.37 | 23.99 | 1.11 | 20.05 | 12.92 |
| 256 | 18.41 | 18.13 | 0.91 | 20.66 | 12.98 |
| 512 | 15.29 | 15.18 | 0.74 | 20.82 | 12.95 |
| 1024 | 13.80 | 13.71 | 0.65 | 20.94 | 12.96 |
| 4096 | 12.19 | 12.16 | 0.60 | 20.96 | 12.95 |
| 16384 | 11.74 | 11.75 | 0.58 | 21.12 | 13.04 |
<!-- /table -->

The columns are typical values of each variant. The difference of two columns can differ from the paired difference by up to 1 cycle per byte at 32 bytes (process 5: 2.33 against 1.02), so the differences below are the paired figures, which compare variants measured back to back. Concertina and Animagus have similar throughput, since both absorb the tail twice with HMAC-SHA3-256. Animagus is ahead by 1.2 cycles per byte at 32 bytes (1.3 percent), 0.21 at 256 bytes (1.1 percent), 0.06 at 1 KiB (0.4 percent) and 0.02 at 16 KiB (0.2 percent); in decryption the figures are 1.1, 0.20, 0.06 and 0.02. The scheduled order of Animagus is ahead of the repository order by 0.18, 0.15 and 0.11 cycles per byte at 48, 64 and 128 bytes, behind by 0.37 at 32 bytes and equal from 256 bytes. The paired throughput tables are in section 6 of the generated report. At 16 KiB Animagus needs 11.75 cycles per byte against 13.04 for the constant-time HCTR2 and 21.1 for the generic one, and HCTR2 with CLMUL needs 0.58. Against the constant-time HCTR2 the order changes between 1 KiB (13.71 against 12.96, HCTR2 ahead) and 4 KiB (12.16 against 12.95). Key setup costs about 21146 cycles for Animagus (9.2 microseconds), 23979 for Concertina and 381 to 432 for the HCTR2 variants (typical, median over processes; in processes 1 and 2, which ran in the slow state, they were 38040 and 33845 for Animagus and 43080 and 39488 for Concertina).

## The repositories as shipped

The public API of the Animagus library takes 7676 cycles for a 32-byte record in encryption (7724 in decryption), against 2947 in the harness, and 337284 cycles at 16 KiB against 192282. In throughput it needs 240.5 cycles per byte at 32 bytes against 91.3. The difference is the hash: the library's own hmac_sha3_256_core_v2 takes 3045 cycles for a 16-byte tail where the shared routine takes 1388 (best observed). This reflects the library's choices, the loop-based Keccak, bit-by-bit absorption and clearing of intermediates. The shared routine has neither clearing nor a side-channel audit, so part of the difference is the price of those properties. Concertina has no x86 build in its repository, so there is no as-shipped Concertina measurement here. A comparison with Concertina's published Apple M4 numbers needs a Keccak path of the same kind in the Animagus library, or the library's time measures the hash code and not the mode.

## Limits

The results come from one virtual machine without SHA-3 instructions, so absolute numbers and the relative weight of h will differ elsewhere, and this does not replace Concertina's own measurement on its target platform. Animagus and Concertina are ports onto shared components, not the repositories' own code paths. The chain is measured on one thread; the case in which the two hashes of a short record run on two cores was not measured.

The host changes the speed of the scalar Keccak code over time. In the reference run the typical Keccak-f is 677 to 694 cycles in seven of eight processes and 925 in the first AES-256 process, where 88 of 100 rounds were slow; across processes between 9 and 38 percent of the rounds in the other seven are above 760 cycles, and the slowest tenth of the rounds is at about 1090 (table in section 1 of the generated report). A complete series that ended 5 minutes before the reference run started, made with the previous group order in the record measurements, was in a slow state in all eight processes: typical Keccak-f 820 cycles in six of them and 1177 and 1289 in the other two ([results/earlier-run](results/earlier-run) holds its micro files and environment only, since its record files come from an earlier build of the harness). The best observed Keccak-f is 673 to 674 cycles in the reference run (one AES-128 process reached 657) and in seven of the eight processes of the earlier series (737 in the eighth, which stayed slow). Address layout and stack padding, the choice of the vCPU the process is pinned to, and time drift alone did not explain the switching in tests that are not part of the shipped data, so we do not know the cause. AES latency does not show it. In the 820 state a hash permutation costs about 150 cycles more, which is about 580 cycles more for a 48-byte record, so absolute typical values are not comparable between configurations, processes or runs. We therefore base absolute costs and the model on typical and best-observed values side by side, and the conclusions on paired differences, which compare variants measured back to back in the same state. The slowest tenth of the repetitions (about 1.9 times the median at 48 bytes) widens the paired quartiles but does not change the sign of the paired medians from 32 bytes to 4 KiB.

Intervals rest on five processes for AES-256 and three for AES-128 and sample only part of the layout effects. Animagus against Concertina is not resolved at 16 KiB, and the two orders of Animagus are not resolved from 256 bytes up. The comparison with HCTR2 without carry-less multiplication changes with the portable POLYVAL chosen. The per-layer cost in the records (45 to 49 cycles) differs from the isolated e (26.6), the reordering effect differs from the model's, and the growth of the gain above 1 KiB has no model; we have not isolated the reasons. Not measured here: KMAC256, a core with SHA-3 instructions, any platform other than this x86-64 virtual machine, and Concertina as shipped on x86.

## Summary

On one processor (Intel Xeon, 2.3 GHz, KVM guest, AES-NI and PCLMULQDQ, no SHA-3 instructions), all designs run over the same AES-NI and CTR code, the Keccak-based designs over the same Keccak-f and HMAC routine, and HCTR2 is the unmodified google/hctr2 reference with its block-cipher calls routed to that shared code. Here e = d = 26.6 cycles with AES-256 (19.5 with AES-128) and one HMAC-SHA3-256 on a short input costs about 1390 cycles. The measured single-record latency matches the model within 1.5 percent in typical values. For records of 32 to 128 bytes, Animagus is faster than Concertina by 37 to 55 cycles (1.2 to 1.8 percent) in both directions, close to the predicted 2e = 53 cycles at 48 bytes, and by 52 to 64 cycles up to 1 KiB; the difference is positive in 84 to 96 percent of the rounds up to 4 KiB and not resolved at 16 KiB. It comes mostly from the shorter AES chain, not from the order in which the final head calls are issued, which is worth 7 to 18 cycles at 48 to 128 bytes and nothing resolvable above. It is small because the hash dominates: with one Keccak-f per hash in both designs it is 2.5 to 3.4 percent, and with the hash removed 16 to 21 percent. Against HCTR2 with carry-less multiplication both designs are 19 to 24 times slower at every length. With the reference's generic POLYVAL, Animagus is 3.2 times slower at 48 bytes, 1.19 times slower at 128 bytes and faster from 256 bytes. With the constant-time 64-bit multiplication POLYVAL it is 4.7 times slower at 48 bytes, 1.06 times slower at 1 KiB, 6 percent faster at 4 KiB and 10 percent faster at 16 KiB, with the 16 KiB ordering depending on the state of the host in one of ten process and direction combinations.

## Reproduction

    make deps && make && make check && make bench && make report

The code is Linux x86-64 only. deps.lock pins the three upstream commits. The data behind this report are in results/reference-run: one JSONL file per measurement process (aes256_run1..5 and aes128_run1..3, each in micro, setup and rec parts, with the 48-byte repetitions in the rec files), environment.txt with the machine, compiler and file hashes, and the generated tables report_aes256.md and report_aes128.md. `make sanitize` runs the sanitizer build. `make check-report` (or `python3 scripts/report_tables.py results/reference-run --check REPORT.md`) recomputes every table of this report that sits between table markers from the raw data and compares it with the text; `python3 scripts/report_tables.py results/local` prints the same tables for a new run. `scripts/run_all.sh [outdir]` takes ROUNDS, BIN and PIN from the environment and writes to results/local by default.
