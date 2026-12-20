/*
 * prims.h -- the ONE AES-NI / CTR implementation used by every mode in the harness
 * (Animagus, Concertina, HCTR2 tuned, HCTR2 reference over shared AES).
 * Works directly on the Linux crypto_aes_ctx key schedule (aes_linux.h), which is
 * byte-identical in the Animagus and HCTR2 repositories.
 */
#ifndef PRIMS_H
#define PRIMS_H
#if defined(__aarch64__)
#include "prims_arm64.h"
#else
#include <immintrin.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "aes_linux.h"
#ifndef FI
#define FI static inline __attribute__((always_inline))
#endif
typedef __m128i blk;
typedef uint64_t pu64;
typedef uint8_t pu8;

FI blk ld(const pu8 *p) { return _mm_loadu_si128((const __m128i *)p); }
FI void st(pu8 *p, blk x) { _mm_storeu_si128((__m128i *)p, x); }
FI blk X(blk a, blk b) { return _mm_xor_si128(a, b); }

FI int nr_s(const struct crypto_aes_ctx *s) { return 6 + (int)(s->key_length / 4); }

FI blk aes_e_s(const struct crypto_aes_ctx *s, blk x)
{
	const __m128i *rk = (const __m128i *)s->key_enc;
	const int nr = nr_s(s);
	x = X(x, rk[0]);
	for (int i = 1; i < nr; i++) x = _mm_aesenc_si128(x, rk[i]);
	return _mm_aesenclast_si128(x, rk[nr]);
}
FI blk aes_d_s(const struct crypto_aes_ctx *s, blk x)
{
	const __m128i *rk = (const __m128i *)s->key_dec;
	const int nr = nr_s(s);
	x = X(x, rk[0]);
	for (int i = 1; i < nr; i++) x = _mm_aesdec_si128(x, rk[i]);
	return _mm_aesdeclast_si128(x, rk[nr]);
}
/* two independent blocks under two keys, interleaved round by round */
FI void aes_e2_s(const struct crypto_aes_ctx *ka, const struct crypto_aes_ctx *kb, blk *x, blk *y)
{
	const __m128i *ra = (const __m128i *)ka->key_enc;
	const __m128i *rb = (const __m128i *)kb->key_enc;
	const int nr = nr_s(ka);
	blk a = X(*x, ra[0]), b = X(*y, rb[0]);
	for (int i = 1; i < nr; i++) {
		a = _mm_aesenc_si128(a, ra[i]);
		b = _mm_aesenc_si128(b, rb[i]);
	}
	*x = _mm_aesenclast_si128(a, ra[nr]);
	*y = _mm_aesenclast_si128(b, rb[nr]);
}
FI void aes_d2_s(const struct crypto_aes_ctx *ka, const struct crypto_aes_ctx *kb, blk *x, blk *y)
{
	const __m128i *ra = (const __m128i *)ka->key_dec;
	const __m128i *rb = (const __m128i *)kb->key_dec;
	const int nr = nr_s(ka);
	blk a = X(*x, ra[0]), b = X(*y, rb[0]);
	for (int i = 1; i < nr; i++) {
		a = _mm_aesdec_si128(a, ra[i]);
		b = _mm_aesdec_si128(b, rb[i]);
	}
	*x = _mm_aesdeclast_si128(a, ra[nr]);
	*y = _mm_aesdeclast_si128(b, rb[nr]);
}

/* CTR keystream XOR, 8 blocks in flight.
 * xctr=0: block i = E(S xor <i>_128 big-endian), i = 0,1,...  (Animagus, Concertina)
 * xctr=1: block i = E(S xor le64(i)||0^64),     i = 1,2,...  (HCTR2 XCTR)      */
FI blk ctr_block(blk S, pu64 i, int xctr)
{
	return xctr ? X(S, _mm_set_epi64x(0, (long long)i))
		    : X(S, _mm_set_epi64x((long long)__builtin_bswap64(i), 0));
}
static void ctr_xor_s(const struct crypto_aes_ctx *k, blk S, const pu8 *in, pu8 *out, size_t len, int xctr)
{
	const __m128i *krk = (const __m128i *)k->key_enc;
	const int nr = nr_s(k);
	blk rk[15];
	pu64 ctr = xctr ? 1 : 0;
	for (int r = 0; r <= nr; r++) rk[r] = krk[r];
	while (len >= 128) {
		blk b[8];
		for (int j = 0; j < 8; j++) b[j] = X(ctr_block(S, ctr + j, xctr), rk[0]);
		for (int r = 1; r < nr; r++)
			for (int j = 0; j < 8; j++) b[j] = _mm_aesenc_si128(b[j], rk[r]);
		for (int j = 0; j < 8; j++)
			st(out + 16 * j, X(_mm_aesenclast_si128(b[j], rk[nr]), ld(in + 16 * j)));
		in += 128; out += 128; len -= 128; ctr += 8;
	}
	while (len >= 16) {
		blk b = X(ctr_block(S, ctr, xctr), rk[0]);
		for (int r = 1; r < nr; r++) b = _mm_aesenc_si128(b, rk[r]);
		st(out, X(_mm_aesenclast_si128(b, rk[nr]), ld(in)));
		in += 16; out += 16; len -= 16; ctr++;
	}
	if (len) {
		pu8 ks[16];
		blk b = X(ctr_block(S, ctr, xctr), rk[0]);
		for (int r = 1; r < nr; r++) b = _mm_aesenc_si128(b, rk[r]);
		st(ks, _mm_aesenclast_si128(b, rk[nr]));
		for (size_t i = 0; i < len; i++) out[i] = in[i] ^ ks[i];
	}
}
#endif /* !__aarch64__ */
#endif
