/*
 * keccak_arm64.h -- Keccak-f[1600] with the Armv8.2 SHA-3 instructions, for AArch64 builds with
 * KECCAK=sha3.  It takes the place of the scalar keccakf() of wbbench.c, so Animagus and Concertina
 * share it.  The round comes from the same generated file as the scalar one (Concertina repository).
 *
 * The Animagus library chooses its SHA-3 code at run time.  Here it gets the kind this build uses, so
 * that the library rows and the key setup do not mix the two.
 */
#ifndef KECCAK_ARM64_H
#define KECCAK_ARM64_H
#include "animagus_internal.h"

#ifdef KECCAK_SHA3
#define LIB_SHA3 SHA3_HARDWARE
#define KECCAK_NAME "sha3"
/* only this function may use the instructions */
#if defined(__clang__)
#define KECCAK_TARGET __attribute__((target("sha3")))
#else
#define KECCAK_TARGET __attribute__((target("arch=armv8.2-a+sha3")))
#endif
#define KV_LD(i) A##i = vdupq_n_u64(s[i]);
#define KV_ST(i) s[i] = vgetq_lane_u64(A##i, 0);
static NOINL KECCAK_TARGET void keccakf(u64 s[25])
{
	uint64x2_t A0, A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15,
	    A16, A17, A18, A19, A20, A21, A22, A23, A24;
	uint64x2_t C0, C1, C2, C3, C4, D0, D1, D2, D3, D4, T, BC;
	LL(KV_LD)
	for (int r = 0; r < 24; r++) KECCAK_ROUND_CE(KRC[r]);
	LL(KV_ST)
}
#else
#define LIB_SHA3 SHA3_PORTABLE
#define KECCAK_NAME "scalar"
#endif

#define hmac_sha3_256_init(ctx, key, len) hmac_sha3_256_init_ex((ctx), (key), (len), LIB_SHA3)
#define animagus_init(ctx, key, len) animagus_init_backends((ctx), (key), (len), ANIMAGUS_AES_HARDWARE, LIB_SHA3)
#endif
