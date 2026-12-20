/*
 * prims_arm64.h -- AArch64 version of prims.h, with the same functions and the
 * same structure: the two head calls are interleaved round by round and CTR has
 * 8 blocks in flight.  Included by prims.h.
 *
 * AESE adds the round key before the S-box and AESENC adds it after MixColumns,
 * so the key indices are shifted by one; the result is the same.
 */
#ifndef PRIMS_ARM64_H
#define PRIMS_ARM64_H
#include <arm_neon.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "aes_linux.h"
#ifndef FI
#define FI static inline __attribute__((always_inline))
#endif
typedef uint8x16_t blk;
typedef uint64_t pu64;
typedef uint8_t pu8;

FI blk ld(const pu8 *p) { return vld1q_u8(p); }
FI void st(pu8 *p, blk x) { vst1q_u8(p, x); }
FI blk X(blk a, blk b) { return veorq_u8(a, b); }

FI int nr_s(const struct crypto_aes_ctx *s) { return 6 + (int)(s->key_length / 4); }

/* one round; MixColumns is kept next to AESE/AESD so that the CPU can fuse them */
#define AES_ER(x, k) vaesmcq_u8(vaeseq_u8((x), (k)))
#define AES_DR(x, k) vaesimcq_u8(vaesdq_u8((x), (k)))
#define RK(p, i) vld1q_u8((p) + 16 * (i))

FI blk aes_e_s(const struct crypto_aes_ctx *s, blk x)
{
	const pu8 *rk = (const pu8 *)s->key_enc;
	const int nr = nr_s(s);
	for (int i = 0; i < nr - 1; i++) x = AES_ER(x, RK(rk, i));
	return X(vaeseq_u8(x, RK(rk, nr - 1)), RK(rk, nr));
}
FI blk aes_d_s(const struct crypto_aes_ctx *s, blk x)
{
	const pu8 *rk = (const pu8 *)s->key_dec;
	const int nr = nr_s(s);
	for (int i = 0; i < nr - 1; i++) x = AES_DR(x, RK(rk, i));
	return X(vaesdq_u8(x, RK(rk, nr - 1)), RK(rk, nr));
}
/* two independent blocks under two keys, interleaved round by round */
FI void aes_e2_s(const struct crypto_aes_ctx *ka, const struct crypto_aes_ctx *kb, blk *x, blk *y)
{
	const pu8 *ra = (const pu8 *)ka->key_enc;
	const pu8 *rb = (const pu8 *)kb->key_enc;
	const int nr = nr_s(ka);
	blk a = *x, b = *y;
	for (int i = 0; i < nr - 1; i++) {
		a = AES_ER(a, RK(ra, i));
		b = AES_ER(b, RK(rb, i));
	}
	*x = X(vaeseq_u8(a, RK(ra, nr - 1)), RK(ra, nr));
	*y = X(vaeseq_u8(b, RK(rb, nr - 1)), RK(rb, nr));
}
FI void aes_d2_s(const struct crypto_aes_ctx *ka, const struct crypto_aes_ctx *kb, blk *x, blk *y)
{
	const pu8 *ra = (const pu8 *)ka->key_dec;
	const pu8 *rb = (const pu8 *)kb->key_dec;
	const int nr = nr_s(ka);
	blk a = *x, b = *y;
	for (int i = 0; i < nr - 1; i++) {
		a = AES_DR(a, RK(ra, i));
		b = AES_DR(b, RK(rb, i));
	}
	*x = X(vaesdq_u8(a, RK(ra, nr - 1)), RK(ra, nr));
	*y = X(vaesdq_u8(b, RK(rb, nr - 1)), RK(rb, nr));
}

/* CTR keystream XOR, 8 blocks in flight; the two counter encodings are described in prims.h */
FI blk ctr_block(blk S, pu64 i, int xctr)
{
	return xctr ? X(S, vreinterpretq_u8_u64(vcombine_u64(vcreate_u64(i), vcreate_u64(0))))
		    : X(S, vreinterpretq_u8_u64(vcombine_u64(vcreate_u64(0), vcreate_u64(__builtin_bswap64(i)))));
}
static void ctr_xor_s(const struct crypto_aes_ctx *k, blk S, const pu8 *in, pu8 *out, size_t len, int xctr)
{
	const pu8 *krk = (const pu8 *)k->key_enc;
	const int nr = nr_s(k);
	blk rk[15];
	pu64 ctr = xctr ? 1 : 0;
	for (int r = 0; r <= nr; r++) rk[r] = RK(krk, r);
	while (len >= 128) {
		blk b[8];
		for (int j = 0; j < 8; j++) b[j] = ctr_block(S, ctr + j, xctr);
		for (int r = 0; r < nr - 1; r++)
			for (int j = 0; j < 8; j++) b[j] = AES_ER(b[j], rk[r]);
		for (int j = 0; j < 8; j++)
			st(out + 16 * j, X(X(vaeseq_u8(b[j], rk[nr - 1]), rk[nr]), ld(in + 16 * j)));
		in += 128; out += 128; len -= 128; ctr += 8;
	}
	while (len >= 16) {
		blk b = ctr_block(S, ctr, xctr);
		for (int r = 0; r < nr - 1; r++) b = AES_ER(b, rk[r]);
		st(out, X(X(vaeseq_u8(b, rk[nr - 1]), rk[nr]), ld(in)));
		in += 16; out += 16; len -= 16; ctr++;
	}
	if (len) {
		pu8 ks[16];
		blk b = ctr_block(S, ctr, xctr);
		for (int r = 0; r < nr - 1; r++) b = AES_ER(b, rk[r]);
		st(ks, X(vaeseq_u8(b, rk[nr - 1]), rk[nr]));
		for (size_t i = 0; i < len; i++) out[i] = in[i] ^ ks[i];
	}
}

/* The few SSE and PCLMULQDQ intrinsics that wbbench.c uses outside prims.h (its own HCTR2 and the
 * timing chains), so that this code is the same on both architectures. */
FI blk _mm_setzero_si128(void) { return vdupq_n_u8(0); }
FI blk _mm_set1_epi8(int v) { return vdupq_n_u8((pu8)v); }
FI blk _mm_set1_epi64x(long long v) { return vreinterpretq_u8_s64(vdupq_n_s64(v)); }
FI blk _mm_set_epi64x(long long hi, long long lo) { return vreinterpretq_u8_u64(vcombine_u64(vcreate_u64((pu64)lo), vcreate_u64((pu64)hi))); }
FI int _mm_cvtsi128_si32(blk x) { return vgetq_lane_s32(vreinterpretq_s32_u8(x), 0); }
FI long long _mm_cvtsi128_si64(blk x) { return vgetq_lane_s64(vreinterpretq_s64_u8(x), 0); }
#define _mm_extract_epi64(x, i) vgetq_lane_s64(vreinterpretq_s64_u8(x), (i))
#define _mm_slli_si128(x, n) vextq_u8(vdupq_n_u8(0), (x), 16 - (n))
#define _mm_srli_si128(x, n) vextq_u8((x), vdupq_n_u8(0), (n))
/* only 0x4e, the swap of the two halves, is used */
FI blk swap_halves(blk x) { return vextq_u8(x, x, 8); }
#define _mm_shuffle_epi32(x, imm) ((void)sizeof(char[(imm) == 0x4e ? 1 : -1]), swap_halves(x))
FI blk clmul_lo(blk a, blk b)
{ return vreinterpretq_u8_p128(vmull_p64(vgetq_lane_p64(vreinterpretq_p64_u8(a), 0), vgetq_lane_p64(vreinterpretq_p64_u8(b), 0))); }
FI blk clmul_hi(blk a, blk b)
{ return vreinterpretq_u8_p128(vmull_high_p64(vreinterpretq_p64_u8(a), vreinterpretq_p64_u8(b))); }
/* only 0x00 (low halves) and 0x11 (high halves) are used */
#define _mm_clmulepi64_si128(a, b, imm) ((void)sizeof(char[(imm) == 0x00 || (imm) == 0x11 ? 1 : -1]), \
					 (imm) == 0x00 ? clmul_lo((a), (b)) : clmul_hi((a), (b)))
#endif
