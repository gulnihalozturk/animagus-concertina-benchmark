/*
 * wbbench.c -- common-primitive timing harness for wide-block modes on x86-64.
 *
 *   Animagus  (AES-NI, HMAC-SHA3-256, Animagus-AES-v2 encoding)
 *   Concertina (x86-64 port of src/scheme.c, Concertina's own byte encoding)
 *   HCTR2     (a) "tuned": POLYVAL written with the same intrinsics style as the
 *                 Animagus/Concertina cores
 *             (b) "ref": the unmodified google/hctr2 reference (hctr2.c logic, its
 *                 CLMUL assembly POLYVAL and its generic POLYVAL), with its three
 *                 block-cipher entry points redirected to the shared AES below
 *             (c) "ref_asis": the same reference exactly as published (its own
 *                 kernel AES-NI and XCTR assembly)
 *
 * All modes use ONE AES/CTR implementation (prims.h: AES-NI intrinsics over the Linux
 * crypto_aes_ctx key schedule), ONE Keccak-f[1600] (the scalar round macro generated
 * by Concertina's tools/gen_keccak_round.py) and ONE HMAC routine with precomputed
 * pad states.  Key derivation (Animagus and Concertina each with their own
 * SP 800-108 labels) reuses the Animagus repo's HMAC.  What differs between the
 * modes is only what the mode itself prescribes.
 */
#define _GNU_SOURCE
#if !defined(__aarch64__)
#include <immintrin.h>
#include <x86intrin.h>
#endif
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sched.h>
#include <sys/utsname.h>
#include <unistd.h>

#include "animagus.h"
#include "aes.h"
#include "hmac_sha3.h"
#include "sha3.h"

/* Concertina repo: known-answer vectors and HCTR2 official vectors */
#include "kat_generated.h"
#include "hctr2_testvecs.h"

typedef uint8_t u8; typedef uint32_t u32; typedef uint64_t u64;
#define FI static inline __attribute__((always_inline))
#define NOINL __attribute__((noinline))
typedef struct animagus_aes_ctx aes_t;


/* ------------------------------------------------------------------ AES-NI */
/* The implementation lives in prims.h and is shared with the HCTR2 reference TU. */
#include "prims.h"
FI blk aes_e(const aes_t *k, blk x) { return aes_e_s(&k->schedule, x); }
FI blk aes_d(const aes_t *k, blk x) { return aes_d_s(&k->schedule, x); }
FI void aes_e2(const aes_t *ka, const aes_t *kb, blk *x, blk *y) { aes_e2_s(&ka->schedule, &kb->schedule, x, y); }
FI void aes_d2(const aes_t *ka, const aes_t *kb, blk *x, blk *y) { aes_d2_s(&ka->schedule, &kb->schedule, x, y); }
FI int nr_of(const aes_t *k) { return nr_s(&k->schedule); }
static void ctr_xor(const aes_t *k, blk S, const u8 *in, u8 *out, size_t len, int xctr) { ctr_xor_s(&k->schedule, S, in, out, len, xctr); }

/* ------------------------------------------------------- Keccak / HMAC-SHA3 */
#define ROL64(x, n) (((x) << (n)) | ((x) >> (64 - (n))))
#include "keccak_round.inc"            /* Concertina repo: scalar Keccak round */
static const u64 KRC[24] = {
	0x0000000000000001ULL, 0x0000000000008082ULL, 0x800000000000808aULL,
	0x8000000080008000ULL, 0x000000000000808bULL, 0x0000000080000001ULL,
	0x8000000080008081ULL, 0x8000000000008009ULL, 0x000000000000008aULL,
	0x0000000000000088ULL, 0x0000000080008009ULL, 0x000000008000000aULL,
	0x000000008000808bULL, 0x800000000000008bULL, 0x8000000000008089ULL,
	0x8000000000008003ULL, 0x8000000000008002ULL, 0x8000000000000080ULL,
	0x000000000000800aULL, 0x800000008000000aULL, 0x8000000080008081ULL,
	0x8000000000008080ULL, 0x0000000080000001ULL, 0x8000000080008008ULL,
};
#define LL(M) M(0) M(1) M(2) M(3) M(4) M(5) M(6) M(7) M(8) M(9) M(10) M(11) M(12) \
	M(13) M(14) M(15) M(16) M(17) M(18) M(19) M(20) M(21) M(22) M(23) M(24)
#define K_LD(i) A##i = s[i];
#define K_ST(i) s[i] = A##i;
#if defined(__aarch64__)
#include "keccak_arm64.h"
#endif
#ifndef KECCAK_SHA3
static NOINL void keccakf(u64 s[25])
{
	u64 A0, A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15,
	    A16, A17, A18, A19, A20, A21, A22, A23, A24;
	u64 C0, C1, C2, C3, C4, D0, D1, D2, D3, D4, T, BC;
	LL(K_LD)
	for (int r = 0; r < 24; r++) KECCAK_ROUND_SCALAR(KRC[r]);
	LL(K_ST)
}
#endif

/* Timing probe for the h-sweep: 0 = HMAC-SHA3-256 (as specified, two Keccak-f
 * for short input), 1 = single permutation (KMAC-like cost, NOT the spec),
 * 2 = no permutation at all (isolates the AES critical path, NOT the spec).  */
static int g_hash_mode = 0;
static int g_rand_off = 1;

typedef struct { u64 in[25], out[25]; } hm_key;
static void hm_init(hm_key *k, const struct hmac_sha3_256_ctx *c)
{
	memcpy(k->in, c->inner_base.lanes, 200);
	memcpy(k->out, c->outer_base.lanes, 200);
}
FI void xor_in(u8 *sb, size_t pos, const u8 *d, size_t t)
{
	while (t && (pos & 7)) { sb[pos++] ^= *d++; t--; }
	while (t >= 8) {
		u64 a, b; memcpy(&a, sb + pos, 8); memcpy(&b, d, 8); a ^= b;
		memcpy(sb + pos, &a, 8); pos += 8; d += 8; t -= 8;
	}
	while (t) { sb[pos++] ^= *d++; t--; }
}
FI void absorb(u64 s[25], size_t *pos, const u8 *d, size_t n)
{
	while (n) {
		size_t room = 136 - *pos, t = n < room ? n : room;
		xor_in((u8 *)s, *pos, d, t);
		*pos += t; d += t; n -= t;
		if (*pos == 136) { if (g_hash_mode != 2) keccakf(s); *pos = 0; }
	}
}
/* HMAC-SHA3-256( tail || suffix ), suffix given as sufbits bits in FIPS 202
 * LSB-first byte order (sufbits may be a non-multiple of 8). */
static void hm_core(const hm_key *k, const u8 *tail, size_t tl, const u8 *suf,
		    size_t sufbits, u8 out[32])
{
	u64 s[25]; size_t pos = 0;
	memcpy(s, k->in, 200);
	absorb(s, &pos, tail, tl);
	absorb(s, &pos, suf, sufbits / 8);
	{
		unsigned r = (unsigned)(sufbits % 8);
		u8 last = r ? (u8)((suf[sufbits / 8] & ((1u << r) - 1)) | (0x6u << r)) : 0x06;
		((u8 *)s)[pos] ^= last;
		((u8 *)s)[135] ^= 0x80;
		if (g_hash_mode != 2) keccakf(s);
	}
	if (g_hash_mode == 0) {
		u64 o[25];
		memcpy(o, k->out, 200);
		for (int i = 0; i < 4; i++) o[i] ^= s[i];
		((u8 *)o)[32] ^= 0x06;
		((u8 *)o)[135] ^= 0x80;
		keccakf(o);
		memcpy(out, o, 32);
	} else {
		memcpy(out, s, 32);
	}
}
/* Animagus-AES-v2 frame: tail || role(2 bits) || T(128 bits) */
enum { AN_ROLE_P = 0x01, AN_ROLE_C = 0x02 };
FI void hm_an(const hm_key *k, const u8 *tail, size_t tl, unsigned role, const u8 T[16], u8 out[32])
{
	u64 t0, t1, w[3]; u8 suf[17];
	memcpy(&t0, T, 8); memcpy(&t1, T + 8, 8);
	w[0] = (t0 << 2) | role; w[1] = (t1 << 2) | (t0 >> 62); w[2] = t1 >> 62;
	memcpy(suf, &w[0], 8); memcpy(suf + 8, &w[1], 8); suf[16] = (u8)w[2];
	hm_core(k, tail, tl, suf, 130, out);
}
/* Concertina frame: tail || role byte || T */
enum { CO_ROLE_C = 0x01, CO_ROLE_P = 0x02 };
FI void hm_co(const hm_key *k, const u8 *tail, size_t tl, unsigned role, const u8 T[16], u8 out[32])
{
	u8 suf[17]; suf[0] = (u8)role; memcpy(suf + 1, T, 16);
	hm_core(k, tail, tl, suf, 136, out);
}

/* ----------------------------------------------------------------- Animagus */
typedef struct { aes_t h1, h2, seed, ctr; hm_key hk; } an_ctx;
static int an_setup(an_ctx *c, const u8 *key, size_t kl)
{
	static const char *const roles[5] = {"head1", "head2", "seed", "ctr", "hash"};
	struct hmac_sha3_256_ctx root, hk;
	u8 w[5][32];
	if (hmac_sha3_256_init(&root, key, kl)) return -1;
	for (int i = 0; i < 5; i++) if (hmac_sha3_256_kdf_v2(&root, roles[i], kl, w[i])) return -1;
	if (animagus_aes_setkey(&c->h1, w[0], kl, ANIMAGUS_AES_HARDWARE) ||
	    animagus_aes_setkey(&c->h2, w[1], kl, ANIMAGUS_AES_HARDWARE) ||
	    animagus_aes_setkey(&c->seed, w[2], kl, ANIMAGUS_AES_HARDWARE) ||
	    animagus_aes_setkey(&c->ctr, w[3], kl, ANIMAGUS_AES_HARDWARE) ||
	    hmac_sha3_256_init(&hk, w[4], kl)) return -1;
	hm_init(&c->hk, &hk);
	return 0;
}
/* order as in the repo: CTR -> output HMAC -> final head calls */
static void an_enc_repo(const an_ctx *c, u8 *dst, const u8 *src, size_t len, const u8 *T)
{
	u8 x[32]; const size_t tl = len - 32;
	blk P1 = ld(src), P2 = ld(src + 16);
	hm_an(&c->hk, src + 32, tl, AN_ROLE_P, T, x);
	blk f = X(P1, ld(x + 16)), b = X(P2, ld(x));
	aes_e2(&c->h1, &c->h2, &f, &b);
	blk j = aes_e(&c->seed, X(f, b));
	blk fs = X(f, j), bs = X(b, j);
	ctr_xor(&c->ctr, j, src + 32, dst + 32, tl, 0);
	hm_an(&c->hk, dst + 32, tl, AN_ROLE_C, T, x);
	aes_e2(&c->h1, &c->h2, &fs, &bs);
	st(dst, X(fs, ld(x + 16)));
	st(dst + 16, X(bs, ld(x)));
}
/* final head calls issued before CTR and the output HMAC */
static void an_enc_sched(const an_ctx *c, u8 *dst, const u8 *src, size_t len, const u8 *T)
{
	u8 x[32]; const size_t tl = len - 32;
	blk P1 = ld(src), P2 = ld(src + 16);
	hm_an(&c->hk, src + 32, tl, AN_ROLE_P, T, x);
	blk f = X(P1, ld(x + 16)), b = X(P2, ld(x));
	aes_e2(&c->h1, &c->h2, &f, &b);
	blk j = aes_e(&c->seed, X(f, b));
	blk fs = X(f, j), bs = X(b, j);
	aes_e2(&c->h1, &c->h2, &fs, &bs);          /* hoisted */
	ctr_xor(&c->ctr, j, src + 32, dst + 32, tl, 0);
	hm_an(&c->hk, dst + 32, tl, AN_ROLE_C, T, x);
	st(dst, X(fs, ld(x + 16)));
	st(dst + 16, X(bs, ld(x)));
}
static void an_dec_repo(const an_ctx *c, u8 *dst, const u8 *src, size_t len, const u8 *T)
{
	u8 x[32]; const size_t tl = len - 32;
	blk C1 = ld(src), C2 = ld(src + 16);
	hm_an(&c->hk, src + 32, tl, AN_ROLE_C, T, x);
	blk fs = X(C1, ld(x + 16)), bs = X(C2, ld(x));
	aes_d2(&c->h1, &c->h2, &fs, &bs);
	blk j = aes_e(&c->seed, X(fs, bs));
	blk f = X(fs, j), b = X(bs, j);
	ctr_xor(&c->ctr, j, src + 32, dst + 32, tl, 0);
	hm_an(&c->hk, dst + 32, tl, AN_ROLE_P, T, x);
	aes_d2(&c->h1, &c->h2, &f, &b);
	st(dst, X(f, ld(x + 16)));
	st(dst + 16, X(b, ld(x)));
}
static void an_dec_sched(const an_ctx *c, u8 *dst, const u8 *src, size_t len, const u8 *T)
{
	u8 x[32]; const size_t tl = len - 32;
	blk C1 = ld(src), C2 = ld(src + 16);
	hm_an(&c->hk, src + 32, tl, AN_ROLE_C, T, x);
	blk fs = X(C1, ld(x + 16)), bs = X(C2, ld(x));
	aes_d2(&c->h1, &c->h2, &fs, &bs);
	blk j = aes_e(&c->seed, X(fs, bs));
	blk f = X(fs, j), b = X(bs, j);
	aes_d2(&c->h1, &c->h2, &f, &b);            /* hoisted */
	ctr_xor(&c->ctr, j, src + 32, dst + 32, tl, 0);
	hm_an(&c->hk, dst + 32, tl, AN_ROLE_P, T, x);
	st(dst, X(f, ld(x + 16)));
	st(dst + 16, X(b, ld(x)));
}

/* --------------------------------------------------------------- Concertina */
typedef struct { aes_t k[4], kctr; hm_key hk; } co_ctx;
static int co_setup(co_ctx *c, const u8 *key, size_t kl)
{
	static const char *const labels[6] = {"1", "2", "3", "4", "ctr", "hash"};
	struct hmac_sha3_256_ctx root, hk; u8 keys[6][32];
	if (hmac_sha3_256_init(&root, key, kl)) return -1;
	for (int u = 0; u < 6; u++) {
		u8 msg[64], out[32]; size_t n = 0, ln = strlen(labels[u]);
		msg[0] = 0; msg[1] = 0; msg[2] = 0; msg[3] = 1; n = 4;
		memcpy(msg + n, "concertina", 10); n += 10;
		msg[n++] = '/';
		memcpy(msg + n, labels[u], ln); n += ln;
		msg[n++] = 0x00;
		u32 bits = (u32)(8 * kl);
		msg[n++] = (u8)(bits >> 24); msg[n++] = (u8)(bits >> 16);
		msg[n++] = (u8)(bits >> 8); msg[n++] = (u8)bits;
		hmac_sha3_256_bytes(&root, msg, n, out);
		memcpy(keys[u], out, kl);
	}
	for (int u = 0; u < 4; u++)
		if (animagus_aes_setkey(&c->k[u], keys[u], kl, ANIMAGUS_AES_HARDWARE)) return -1;
	if (animagus_aes_setkey(&c->kctr, keys[4], kl, ANIMAGUS_AES_HARDWARE)) return -1;
	if (hmac_sha3_256_init(&hk, keys[5], kl)) return -1;
	hm_init(&c->hk, &hk);
	return 0;
}
static void co_enc(const co_ctx *c, u8 *dst, const u8 *src, size_t len, const u8 *T)
{
	u8 x[32]; const size_t tl = len - 32;
	blk P1 = ld(src), P2 = ld(src + 16);
	hm_co(&c->hk, src + 32, tl, CO_ROLE_P, T, x);
	blk u1 = X(P1, ld(x)), u2 = X(P2, ld(x + 16));
	blk r = X(u2, aes_e(&c->k[0], u1));
	blk l = X(u1, aes_e(&c->k[1], r));
	blk v2 = X(r, aes_e(&c->k[2], l));
	blk v1 = X(l, aes_e(&c->k[3], v2));
	blk S = X(X(u1, u2), X(v1, v2));
	ctr_xor(&c->kctr, S, src + 32, dst + 32, tl, 0);
	hm_co(&c->hk, dst + 32, tl, CO_ROLE_C, T, x);
	st(dst, X(v1, ld(x)));
	st(dst + 16, X(v2, ld(x + 16)));
}
static void co_dec(const co_ctx *c, u8 *dst, const u8 *src, size_t len, const u8 *T)
{
	u8 x[32]; const size_t tl = len - 32;
	blk C1 = ld(src), C2 = ld(src + 16);
	hm_co(&c->hk, src + 32, tl, CO_ROLE_C, T, x);
	blk v1 = X(C1, ld(x)), v2 = X(C2, ld(x + 16));
	blk l = X(v1, aes_e(&c->k[3], v2));
	blk r = X(v2, aes_e(&c->k[2], l));
	blk u1 = X(l, aes_e(&c->k[1], r));
	blk u2 = X(r, aes_e(&c->k[0], u1));
	blk S = X(X(u1, u2), X(v1, v2));
	ctr_xor(&c->kctr, S, src + 32, dst + 32, tl, 0);
	hm_co(&c->hk, dst + 32, tl, CO_ROLE_P, T, x);
	st(dst, X(u1, ld(x)));
	st(dst + 16, X(u2, ld(x + 16)));
}

/* -------------------------------------------------------------------- HCTR2 */
#define PV_N 8
typedef struct { blk pow[PV_N + 1], pows[PV_N + 1]; } pv_key;
#define CLM(a, b, imm) _mm_clmulepi64_si128((a), (b), (imm))
FI blk pv_reduce(blk lo, blk mid, blk hi)
{
	const blk c = _mm_set1_epi64x((long long)0xc200000000000000ULL);
	blk t;
	lo = X(lo, _mm_slli_si128(mid, 8));
	hi = X(hi, _mm_srli_si128(mid, 8));
	t = CLM(lo, c, 0x00);
	lo = X(t, _mm_shuffle_epi32(lo, 0x4e));
	t = CLM(lo, c, 0x00);
	lo = X(t, _mm_shuffle_epi32(lo, 0x4e));
	return X(lo, hi);
}
FI blk pv_mul(blk a, blk b, blk bs)
{
	blk lo = CLM(a, b, 0x00), hi = CLM(a, b, 0x11);
	blk mid = X(CLM(a, bs, 0x00), CLM(a, bs, 0x11));
	return pv_reduce(lo, mid, hi);
}
static void pv_setkey(pv_key *k, const u8 h[16])
{
	k->pow[1] = ld(h);
	k->pows[1] = _mm_shuffle_epi32(k->pow[1], 0x4e);
	for (int i = 2; i <= PV_N; i++) {
		k->pow[i] = pv_mul(k->pow[i - 1], k->pow[1], k->pows[1]);
		k->pows[i] = _mm_shuffle_epi32(k->pow[i], 0x4e);
	}
}
static void pv_update(blk *s_, const pv_key *k, const u8 *d, size_t nb)
{
	blk s = *s_;
	while (nb >= PV_N) {
		blk lo = _mm_setzero_si128(), mid = lo, hi = lo;
		for (int i = 0; i < PV_N; i++) {
			blk x = ld(d + 16 * i);
			const blk p = k->pow[PV_N - i], ps = k->pows[PV_N - i];
			if (i == 0) x = X(x, s);
			lo = X(lo, CLM(x, p, 0x00));
			hi = X(hi, CLM(x, p, 0x11));
			mid = X(mid, X(CLM(x, ps, 0x00), CLM(x, ps, 0x11)));
		}
		s = pv_reduce(lo, mid, hi);
		d += 16 * PV_N; nb -= PV_N;
	}
	while (nb--) { s = pv_mul(X(s, ld(d)), k->pow[1], k->pows[1]); d += 16; }
	*s_ = s;
}

/* portable POLYVAL (no PCLMULQDQ): constant-time 64-bit integer multiplications,
 * copied from the Concertina repo (src/polyval.c) to model platforms without
 * carry-less multiplication */
static inline u64 bmul64(u64 x, u64 y)
{
	const u64 m0 = 0x1111111111111111ULL, m1 = 0x2222222222222222ULL;
	const u64 m2 = 0x4444444444444444ULL, m3 = 0x8888888888888888ULL;
	u64 x0 = x & m0, x1 = x & m1, x2 = x & m2, x3 = x & m3;
	u64 y0 = y & m0, y1 = y & m1, y2 = y & m2, y3 = y & m3;
	u64 z0 = (x0 * y0) ^ (x1 * y3) ^ (x2 * y2) ^ (x3 * y1);
	u64 z1 = (x0 * y1) ^ (x1 * y0) ^ (x2 * y3) ^ (x3 * y2);
	u64 z2 = (x0 * y2) ^ (x1 * y1) ^ (x2 * y0) ^ (x3 * y3);
	u64 z3 = (x0 * y3) ^ (x1 * y2) ^ (x2 * y1) ^ (x3 * y0);
	return (z0 & m0) | (z1 & m1) | (z2 & m2) | (z3 & m3);
}
static inline u64 rev64(u64 x)
{
	x = ((x >> 1) & 0x5555555555555555ULL) | ((x & 0x5555555555555555ULL) << 1);
	x = ((x >> 2) & 0x3333333333333333ULL) | ((x & 0x3333333333333333ULL) << 2);
	x = ((x >> 4) & 0x0F0F0F0F0F0F0F0FULL) | ((x & 0x0F0F0F0F0F0F0F0FULL) << 4);
	return __builtin_bswap64(x);
}
static inline void clmul64(u64 x, u64 y, u64 *lo, u64 *hi)
{
	*lo = bmul64(x, y);
	*hi = rev64(bmul64(rev64(x), rev64(y))) >> 1;
}
static void pv_mul_portable(u64 a_lo, u64 a_hi, u64 b_lo, u64 b_hi, u64 *r_lo, u64 *r_hi)
{
	const u64 C = 0xc200000000000000ULL;
	u64 l0, l1, h0, h1, m0, m1, t0, t1;
	clmul64(a_lo, b_lo, &l0, &l1);
	clmul64(a_hi, b_hi, &h0, &h1);
	clmul64(a_lo ^ a_hi, b_lo ^ b_hi, &m0, &m1);
	m0 ^= l0 ^ h0; m1 ^= l1 ^ h1;
	l1 ^= m0; h0 ^= m1;
	clmul64(l0, C, &t0, &t1);
	t0 ^= l1; t1 ^= l0;
	clmul64(t0, C, &l0, &l1);
	l0 ^= t1; l1 ^= t0;
	*r_lo = l0 ^ h0; *r_hi = l1 ^ h1;
}
static int g_pv_portable_flag;  /* unused global placeholder to keep the dispatch static-free */
static void pv_update_portable(blk *s_, u64 h_lo, u64 h_hi, const u8 *d, size_t nb)
{
	u64 s_lo = (u64)_mm_cvtsi128_si64(*s_), s_hi = (u64)_mm_extract_epi64(*s_, 1);
	while (nb--) {
		u64 a, b; memcpy(&a, d, 8); memcpy(&b, d + 8, 8);
		s_lo ^= a; s_hi ^= b;
		pv_mul_portable(s_lo, s_hi, h_lo, h_hi, &s_lo, &s_hi);
		d += 16;
	}
	*s_ = _mm_set_epi64x((long long)s_hi, (long long)s_lo);
}
typedef struct { aes_t aes; pv_key pv; blk L; blk init[2]; int portable; u64 h_lo, h_hi; } hc_ctx;
FI void pv_upd(const hc_ctx *c, blk *s, const u8 *d, size_t nb) { if (c->portable) pv_update_portable(s, c->h_lo, c->h_hi, d, nb); else pv_update(s, &c->pv, d, nb); }
static void hc_first(const hc_ctx *c, blk *s, int divisible)
{
	u8 b[16] = {0};
	u64 v = (u64)16 * 8 * 2 + (divisible ? 2 : 3);
	memcpy(b, &v, 8);
	*s = _mm_setzero_si128();
	pv_upd(c, s, b, 1);
}
static int hc_setup_ex(hc_ctx *c, const u8 *key, size_t kl, int portable)
{
	u8 h[16], l[16] = {0};
	c->portable = portable;
	if (animagus_aes_setkey(&c->aes, key, kl, ANIMAGUS_AES_HARDWARE)) return -1;
	st(h, aes_e(&c->aes, _mm_setzero_si128()));
	l[0] = 1;
	c->L = aes_e(&c->aes, ld(l));
	pv_setkey(&c->pv, h);
	memcpy(&c->h_lo, h, 8); memcpy(&c->h_hi, h + 8, 8);
	hc_first(c, &c->init[0], 0);
	hc_first(c, &c->init[1], 1);
	return 0;
}
static int hc_setup(hc_ctx *c, const u8 *key, size_t kl) { return hc_setup_ex(c, key, kl, 0); }
FI void hc_hash(const hc_ctx *c, blk *s, const u8 *d, size_t len, int one_pad)
{
	size_t nb = len / 16, rem = len % 16;
	pv_upd(c, s, d, nb);
	if (rem) {
		u8 b[16] = {0};
		memcpy(b, d + 16 * nb, rem);
		if (one_pad) b[rem] = 1;
		pv_upd(c, s, b, 1);
	}
}
static void hc_crypt(const hc_ctx *c, u8 *dst, const u8 *src, size_t len, const u8 *T, int enc)
{
	const size_t n = len - 16;
	blk s1 = c->init[(n % 16) == 0], s2;
	hc_hash(c, &s1, T, 16, 0);
	s2 = s1;
	hc_hash(c, &s1, src + 16, n, 1);
	blk MM = X(ld(src), s1);
	blk UU = enc ? aes_e(&c->aes, MM) : aes_d(&c->aes, MM);
	blk S = X(X(MM, UU), c->L);
	ctr_xor(&c->aes, S, src + 16, dst + 16, n, 1);
	hc_hash(c, &s2, dst + 16, n, 1);
	st(dst, X(UU, s2));
}
static void hc_enc(const hc_ctx *c, u8 *d, const u8 *s, size_t l, const u8 *T) { hc_crypt(c, d, s, l, T, 1); }
static void hc_dec(const hc_ctx *c, u8 *d, const u8 *s, size_t l, const u8 *T) { hc_crypt(c, d, s, l, T, 0); }

/* HCTR2 reference (google/hctr2): two builds, see hctr2_ref_shared.c / hctr2_ref_asis.c */
#define HCREF_DECL(P) \
	extern size_t P##_size(void); extern int P##_setkey(void *, const u8 *, size_t, int); \
	extern void P##_enc(const void *, u8 *, const u8 *, size_t, const u8 *); \
	extern void P##_dec(const void *, u8 *, const u8 *, size_t, const u8 *); \
	extern void P##_enc_g(const void *, u8 *, const u8 *, size_t, const u8 *); \
	extern void P##_dec_g(const void *, u8 *, const u8 *, size_t, const u8 *);
HCREF_DECL(hc_shared)
HCREF_DECL(hc_asis)
static void *hcref_new(size_t sz) { void *p; if (posix_memalign(&p, 64, sz)) abort(); memset(p, 0, sz); return p; }

/* repo library as-is (public API) */
typedef struct { animagus_ctx ctx; } lib_ctx;
static void lib_enc(const lib_ctx *c, u8 *d, const u8 *s, size_t l, const u8 *T) { animagus_encrypt(&c->ctx, d, s, l, T); }
static void lib_dec(const lib_ctx *c, u8 *d, const u8 *s, size_t l, const u8 *T) { animagus_decrypt(&c->ctx, d, s, l, T); }

/* ======================================================================== */
/*                               self-tests                                  */
/* ======================================================================== */
static u64 rng_s = 88172645463325252ULL;
static u64 rnd(void) { rng_s ^= rng_s << 13; rng_s ^= rng_s >> 7; rng_s ^= rng_s << 17; return rng_s; }
static void rnd_bytes(u8 *p, size_t n) { for (size_t i = 0; i < n; i++) p[i] = (u8)rnd(); }

static int fails, checks;
#define EXPECT(c, ...) do { checks++; if (!(c)) { fails++; if (fails < 20) { fprintf(stderr, "FAIL: "); fprintf(stderr, __VA_ARGS__); fprintf(stderr, "\n"); } } } while (0)

static void test_hash(void)
{
	g_hash_mode = 0;
	for (int ki = 0; ki < 2; ki++) {
		size_t kl = ki ? 32 : 16; u8 key[32], tail[512], T[16], o1[32], o2[32], suf[17];
		struct hmac_sha3_256_ctx rc; hm_key hk;
		rnd_bytes(key, kl); hmac_sha3_256_init(&rc, key, kl); hm_init(&hk, &rc);
		for (size_t tl = 0; tl <= 440; tl += (tl < 300 ? 1 : 7)) {
			rnd_bytes(tail, tl); rnd_bytes(T, 16);
			for (unsigned role = 0; role <= 2; role++) {
				hm_an(&hk, tail, tl, role, T, o1);
				hmac_sha3_256_core_v2(&rc, tail, tl, (enum animagus_hash_role)role, T, o2);
				EXPECT(!memcmp(o1, o2, 32), "hm_an tl=%zu role=%u", tl, role);
				hm_co(&hk, tail, tl, role, T, o1);
				suf[0] = (u8)role; memcpy(suf + 1, T, 16);
				hmac_sha3_256_bytes2(&rc, tail, tl, suf, 17, o2);
				EXPECT(!memcmp(o1, o2, 32), "hm_co tl=%zu role=%u", tl, role);
			}
		}
	}
}
static int n_an_cases;
static void test_animagus(void)
{
	static const size_t lens[] = {32,33,47,48,49,63,64,65,100,127,128,129,200,255,256,257,500,1000,1500,4096,5001};
	static const size_t kls[] = {16, 24, 32};
	static an_ctx ac; static lib_ctx lc;
	g_hash_mode = 0;
	for (int ki = 0; ki < 3; ki++) for (size_t li = 0; li < sizeof lens / sizeof *lens; li++) {
		size_t kl = kls[ki], len = lens[li];
		u8 key[32], T[16]; static u8 pt[6000], ct[6000], o[6000], b[6000];
		rnd_bytes(key, kl); rnd_bytes(T, 16); rnd_bytes(pt, len);
		EXPECT(animagus_init(&lc.ctx, key, kl) == ANIMAGUS_OK, "init");
		EXPECT(an_setup(&ac, key, kl) == 0, "an_setup");
		EXPECT(animagus_encrypt(&lc.ctx, ct, pt, len, T) == ANIMAGUS_OK, "lib enc");
		an_enc_repo(&ac, o, pt, len, T);  EXPECT(!memcmp(o, ct, len), "an_enc_repo kl=%zu len=%zu", kl, len);
		an_enc_sched(&ac, o, pt, len, T); EXPECT(!memcmp(o, ct, len), "an_enc_sched kl=%zu len=%zu", kl, len);
		memcpy(b, pt, len); an_enc_repo(&ac, b, b, len, T);  EXPECT(!memcmp(b, ct, len), "an_enc_repo inplace");
		memcpy(b, pt, len); an_enc_sched(&ac, b, b, len, T); EXPECT(!memcmp(b, ct, len), "an_enc_sched inplace");
		an_dec_repo(&ac, o, ct, len, T);  EXPECT(!memcmp(o, pt, len), "an_dec_repo kl=%zu len=%zu", kl, len);
		an_dec_sched(&ac, o, ct, len, T); EXPECT(!memcmp(o, pt, len), "an_dec_sched kl=%zu len=%zu", kl, len);
		memcpy(b, ct, len); an_dec_repo(&ac, b, b, len, T);  EXPECT(!memcmp(b, pt, len), "an_dec_repo inplace");
		memcpy(b, ct, len); an_dec_sched(&ac, b, b, len, T); EXPECT(!memcmp(b, pt, len), "an_dec_sched inplace");
		EXPECT(animagus_decrypt(&lc.ctx, o, ct, len, T) == ANIMAGUS_OK && !memcmp(o, pt, len), "lib dec");
		n_an_cases++;
	}
}
static int n_kat_used;
static void test_concertina(void)
{
	static co_ctx cc;
	g_hash_mode = 0;
	for (size_t i = 0; i < KAT_SCHEME_COUNT; i++) {
		const struct kat_scheme *v = &kat_scheme[i];
		u8 out[1100], buf[1100];
		if (v->hash != 0) continue;
		EXPECT(co_setup(&cc, v->key, v->key_len) == 0, "co_setup");
		co_enc(&cc, out, v->pt, v->len, v->tweak);
		EXPECT(!memcmp(out, v->ct, v->len), "Concertina KAT enc #%zu klen=%zu len=%zu", i, v->key_len, v->len);
		co_dec(&cc, buf, v->ct, v->len, v->tweak);
		EXPECT(!memcmp(buf, v->pt, v->len), "Concertina KAT dec #%zu", i);
		memcpy(buf, v->pt, v->len); co_enc(&cc, buf, buf, v->len, v->tweak);
		EXPECT(!memcmp(buf, v->ct, v->len), "Concertina KAT enc in place #%zu", i);
		memcpy(buf, v->ct, v->len); co_dec(&cc, buf, buf, v->len, v->tweak);
		EXPECT(!memcmp(buf, v->pt, v->len), "Concertina KAT dec in place #%zu", i);
		n_kat_used++;
	}
}
static int n_hc_used;
static void test_hctr2_set(const struct hctr2_testvec *tv, size_t n, size_t kl, int portable)
{
	static hc_ctx hc;
	for (size_t i = 0; i < n; i++) {
		static u8 out[8192];
		if (tv[i].tweak.len != 16 || tv[i].plaintext.len < 16 || tv[i].plaintext.len > sizeof out) continue;
		EXPECT(hc_setup_ex(&hc, tv[i].key.data, kl, portable) == 0, "hc_setup");
		hc_enc(&hc, out, tv[i].plaintext.data, tv[i].plaintext.len, tv[i].tweak.data);
		EXPECT(!memcmp(out, tv[i].ciphertext.data, tv[i].plaintext.len), "HCTR2 enc kl=%zu #%zu len=%zu", kl, i, tv[i].plaintext.len);
		hc_dec(&hc, out, tv[i].ciphertext.data, tv[i].plaintext.len, tv[i].tweak.data);
		EXPECT(!memcmp(out, tv[i].plaintext.data, tv[i].plaintext.len), "HCTR2 dec kl=%zu #%zu", kl, i);
		n_hc_used++;
	}
}
/* HCTR2 reference builds: official vectors + cross-checks against the tuned HCTR2 */
typedef int (*rf_setkey_fn)(void *, const u8 *, size_t, int);
typedef void (*rf_fn)(const void *, u8 *, const u8 *, size_t, const u8 *);
static int n_ref_used, n_ref_cross;
static void test_ref_variant(const char *nm, void *ctx, rf_setkey_fn sk, int simd_key, rf_fn en, rf_fn de,
			     const struct hctr2_testvec *tv, size_t n, size_t kl)
{
	for (size_t i = 0; i < n; i++) {
		static u8 out[8192];
		if (tv[i].tweak.len != 16 || tv[i].plaintext.len < 16 || tv[i].plaintext.len > sizeof out) continue;
		EXPECT(sk(ctx, tv[i].key.data, kl, simd_key) == 0, "%s setkey", nm);
		en(ctx, out, tv[i].plaintext.data, tv[i].plaintext.len, tv[i].tweak.data);
		EXPECT(!memcmp(out, tv[i].ciphertext.data, tv[i].plaintext.len), "%s enc kl=%zu #%zu len=%zu", nm, kl, i, tv[i].plaintext.len);
		de(ctx, out, tv[i].ciphertext.data, tv[i].plaintext.len, tv[i].tweak.data);
		EXPECT(!memcmp(out, tv[i].plaintext.data, tv[i].plaintext.len), "%s dec kl=%zu #%zu", nm, kl, i);
		/* in place */
		memcpy(out, tv[i].plaintext.data, tv[i].plaintext.len);
		en(ctx, out, out, tv[i].plaintext.len, tv[i].tweak.data);
		EXPECT(!memcmp(out, tv[i].ciphertext.data, tv[i].plaintext.len), "%s enc in place #%zu", nm, i);
		n_ref_used++;
	}
}
static void test_ref_all(void)
{
	static hc_ctx tuned;
	void *cs = hcref_new(hc_shared_size()), *cg = hcref_new(hc_shared_size()), *ca = hcref_new(hc_asis_size());
	const struct { const struct hctr2_testvec *tv; size_t n, kl; } sets[3] = {
		{hctr2_aes128_tv, hctr2_aes128_tv_count, 16}, {hctr2_aes192_tv, hctr2_aes192_tv_count, 24},
		{hctr2_aes256_tv, hctr2_aes256_tv_count, 32}};
	for (int k = 0; k < 3; k++) {
		test_ref_variant("ref(shared AES, CLMUL)", cs, hc_shared_setkey, 1, hc_shared_enc, hc_shared_dec, sets[k].tv, sets[k].n, sets[k].kl);
		test_ref_variant("ref(shared AES, generic)", cg, hc_shared_setkey, 0, hc_shared_enc_g, hc_shared_dec_g, sets[k].tv, sets[k].n, sets[k].kl);
		test_ref_variant("ref(as published)", ca, hc_asis_setkey, 1, hc_asis_enc, hc_asis_dec, sets[k].tv, sets[k].n, sets[k].kl);
	}
	/* random cross-check: all four HCTR2 builds compute the same permutation, enc and dec, in place too */
	for (size_t kl = 16; kl <= 32; kl += 8) for (int rep = 0; rep < 6; rep++) {
		u8 key[32], T[16]; static u8 pt[700], a[700], b[700], c[700], d[700], e[700];
		rnd_bytes(key, 32); rnd_bytes(T, 16);
		EXPECT(hc_setup_ex(&tuned, key, kl, rep & 1) == 0, "tuned setup");
		EXPECT(hc_shared_setkey(cs, key, kl, 1) == 0 && hc_shared_setkey(cg, key, kl, 0) == 0 && hc_asis_setkey(ca, key, kl, 1) == 0, "ref setkey");
		for (size_t len = 16; len <= 600; len += (len < 80 ? 1 : 37)) {
			rnd_bytes(pt, len);
			hc_enc(&tuned, a, pt, len, T);
			hc_shared_enc(cs, b, pt, len, T); hc_shared_enc_g(cg, c, pt, len, T); hc_asis_enc(ca, d, pt, len, T);
			EXPECT(!memcmp(a, b, len) && !memcmp(a, c, len) && !memcmp(a, d, len), "HCTR2 builds disagree (enc) kl=%zu len=%zu", kl, len);
			memcpy(e, pt, len); hc_shared_enc(cs, e, e, len, T);
			EXPECT(!memcmp(a, e, len), "ref in place enc len=%zu", len);
			hc_dec(&tuned, a, pt, len, T);
			hc_shared_dec(cs, b, pt, len, T); hc_shared_dec_g(cg, c, pt, len, T); hc_asis_dec(ca, d, pt, len, T);
			EXPECT(!memcmp(a, b, len) && !memcmp(a, c, len) && !memcmp(a, d, len), "HCTR2 builds disagree (dec) kl=%zu len=%zu", kl, len);
			n_ref_cross++;
		}
	}
	free(cs); free(cg); free(ca);
}
static int run_selftest(void)
{
	test_hash();
	test_animagus();
	test_concertina();
	for (int pt = 0; pt < 2; pt++) {
		test_hctr2_set(hctr2_aes128_tv, hctr2_aes128_tv_count, 16, pt);
		test_hctr2_set(hctr2_aes192_tv, hctr2_aes192_tv_count, 24, pt);
		test_hctr2_set(hctr2_aes256_tv, hctr2_aes256_tv_count, 32, pt);
	}
	test_ref_all();
	printf("SELFTEST %s: %d checks, %d failures | Animagus vs repo library: %d (key,len) cases x4 variants x in-place | "
	       "Concertina KATs (HMAC-SHA3, from kat_generated.h): %d | HCTR2 tuned, official vectors (PCLMUL and portable POLYVAL): %d | "
	       "HCTR2 reference builds (shared AES CLMUL, shared AES generic, as published), official vectors incl. in place: %d | "
	       "all four HCTR2 builds agree on random inputs: %d (key,len) cases\n",
	       fails ? "FAILED" : "PASSED", checks, fails, n_an_cases, n_kat_used, n_hc_used, n_ref_used, n_ref_cross);
	return fails;
}

/* ======================================================================== */
/*                               measurement                                 */
/* ======================================================================== */
#if defined(__aarch64__)
#include "platform_arm64.h"
#else
#define WORK 1           /* work per timing; larger where the clock is coarser */
#define EST_RECORDS 8    /* records per timing when the iteration counts are estimated */
#define CLOCK_META ""
#define END_META ""
#define END_ARGS
static double tsc_ghz;
static inline u64 t_start(void) { _mm_lfence(); u64 t = __rdtsc(); _mm_lfence(); return t; }
static inline u64 t_end(void) { unsigned a; u64 t = __rdtscp(&a); _mm_lfence(); return t; }
static volatile u8 g_sink;
static void calibrate_tsc(void)
{
	struct timespec a, b; clock_gettime(CLOCK_MONOTONIC_RAW, &a);
	u64 t0 = t_start();
	do { clock_gettime(CLOCK_MONOTONIC_RAW, &b); }
	while ((b.tv_sec - a.tv_sec) * 1e9 + (b.tv_nsec - a.tv_nsec) < 2e8);
	u64 t1 = t_end();
	tsc_ghz = (double)(t1 - t0) / ((b.tv_sec - a.tv_sec) * 1e9 + (b.tv_nsec - a.tv_nsec));
}
#endif

typedef void (*fn_t)(const void *, u8 *, const u8 *, size_t, const u8 *);
typedef struct { const char *name; const void *ctx; fn_t enc, dec; } wmode;

/* Every mode is called through fn_t. The entry functions below have exactly that signature and cast the
 * context to its real type inside, so no function pointer is ever converted to an incompatible type.
 * (The HCTR2 reference wrappers already have this signature.) */
#define ENTRY(NAME, CTX, FN) \
	static void NAME(const void *c, u8 *d, const u8 *s, size_t n, const u8 *T) { FN((const CTX *)c, d, s, n, T); }
ENTRY(ent_lib_enc, lib_ctx, lib_enc)
ENTRY(ent_lib_dec, lib_ctx, lib_dec)
ENTRY(ent_an_enc_repo, an_ctx, an_enc_repo)
ENTRY(ent_an_dec_repo, an_ctx, an_dec_repo)
ENTRY(ent_an_enc_sched, an_ctx, an_enc_sched)
ENTRY(ent_an_dec_sched, an_ctx, an_dec_sched)
ENTRY(ent_co_enc, co_ctx, co_enc)
ENTRY(ent_co_dec, co_ctx, co_dec)
ENTRY(ent_hc_enc, hc_ctx, hc_enc)
ENTRY(ent_hc_dec, hc_ctx, hc_dec)

static FILE *jf;
static void jsamples(const double *v, int n)
{
	fprintf(jf, "[");
	for (int i = 0; i < n; i++) fprintf(jf, "%s%.2f", i ? "," : "", v[i]);
	fprintf(jf, "]");
}

/* ---- micro chains ---- */
static NOINL double mi_e(const aes_t *k, int it) { blk x = _mm_set1_epi8(1); u64 t0 = t_start(); for (int i = 0; i < it; i++) x = aes_e(k, x); u64 t1 = t_end(); g_sink = (u8)_mm_cvtsi128_si32(x); return (double)(t1 - t0) / it; }
static NOINL double mi_d(const aes_t *k, int it) { blk x = _mm_set1_epi8(1); u64 t0 = t_start(); for (int i = 0; i < it; i++) x = aes_d(k, x); u64 t1 = t_end(); g_sink = (u8)_mm_cvtsi128_si32(x); return (double)(t1 - t0) / it; }
static NOINL double mi_e2(const aes_t *k, const aes_t *k2, int it) { blk x = _mm_set1_epi8(1), y = _mm_set1_epi8(2); u64 t0 = t_start(); for (int i = 0; i < it; i++) aes_e2(k, k2, &x, &y); u64 t1 = t_end(); g_sink = (u8)_mm_cvtsi128_si32(X(x, y)); return (double)(t1 - t0) / it; }
static NOINL double mi_d2(const aes_t *k, const aes_t *k2, int it) { blk x = _mm_set1_epi8(1), y = _mm_set1_epi8(2); u64 t0 = t_start(); for (int i = 0; i < it; i++) aes_d2(k, k2, &x, &y); u64 t1 = t_end(); g_sink = (u8)_mm_cvtsi128_si32(X(x, y)); return (double)(t1 - t0) / it; }
static NOINL double mi_p(int it) { u64 s[25]; memset(s, 0x5a, 200); u64 t0 = t_start(); for (int i = 0; i < it; i++) keccakf(s); u64 t1 = t_end(); g_sink = (u8)s[3]; return (double)(t1 - t0) / it; }
static NOINL double mi_hm(const hm_key *k, size_t tl, int an, int it)
{
	static u8 tail[4096]; u8 T[16] = {1, 2, 3}, o[32]; memset(tail, 7, sizeof tail);
	u64 t0 = t_start();
	for (int i = 0; i < it; i++) { if (an) hm_an(k, tail, tl, AN_ROLE_P, T, o); else hm_co(k, tail, tl, CO_ROLE_P, T, o); memcpy(T, o, 16); }
	u64 t1 = t_end(); g_sink = o[0]; return (double)(t1 - t0) / it;
}

static NOINL double mi_hrepo(const struct hmac_sha3_256_ctx *rc, size_t tl, int it)
{
	static u8 tail[4096]; u8 T[16] = {1, 2, 3}, o[32]; memset(tail, 7, sizeof tail);
	u64 t0 = t_start();
	for (int i = 0; i < it; i++) { hmac_sha3_256_core_v2(rc, tail, tl, ANIMAGUS_ROLE_PLAINTEXT_TAIL, T, o); memcpy(T, o, 16); }
	u64 t1 = t_end(); g_sink = o[0]; return (double)(t1 - t0) / it;
}
static struct hmac_sha3_256_ctx g_repo_hmac;
#define BATCH_MICRO 60
static int cmpd(const void *a, const void *b);
typedef struct { const char *name; int kind; size_t tl; int an; } micro_t;
static void run_micro(const an_ctx *ac, int rounds)
{
	const micro_t ms[] = {
		{"e", 0, 0, 0}, {"d", 1, 0, 0}, {"e_pair_parallel", 2, 0, 0}, {"d_pair_parallel", 3, 0, 0},
		{"keccak_f", 4, 0, 0},
		{"h_anim_t0", 5, 0, 1}, {"h_anim_t16", 5, 16, 1}, {"h_anim_t64", 5, 64, 1}, {"h_anim_t1024", 5, 1024, 1},
		{"h_conc_t0", 5, 0, 0}, {"h_conc_t16", 5, 16, 0}, {"h_conc_t64", 5, 64, 0}, {"h_conc_t1024", 5, 1024, 0},
		{"h_repo_t0", 6, 0, 0}, {"h_repo_t16", 6, 16, 0}, {"h_repo_t1024", 6, 1024, 0},
	};
	const size_t nm = sizeof ms / sizeof *ms;
	if (rounds <= 0 || (size_t)rounds > SIZE_MAX / (2 * nm * sizeof(double))) { fprintf(stderr, "run_micro: bad round count %d\n", rounds); exit(5); }
	/* one array of nm * rounds values for the per-round minima and one for the per-round medians */
	double *vmin = calloc(nm * (size_t)rounds, sizeof(double)), *vmed = calloc(nm * (size_t)rounds, sizeof(double));
	if (!vmin || !vmed) { fprintf(stderr, "run_micro: out of memory for %zu x %d values\n", nm, rounds); exit(5); }
	g_hash_mode = 0;
	for (int r = -2; r < rounds; r++) for (size_t m = 0; m < nm; m++) {
		double c[BATCH_MICRO];
		for (int b = 0; b < BATCH_MICRO; b++) {   /* 60 short chains per round and measurement */
			switch (ms[m].kind) {
			case 0: c[b] = mi_e(&ac->h1, 600 * WORK); break;
			case 1: c[b] = mi_d(&ac->h1, 600 * WORK); break;
			case 2: c[b] = mi_e2(&ac->h1, &ac->h2, 600 * WORK); break;
			case 3: c[b] = mi_d2(&ac->h1, &ac->h2, 600 * WORK); break;
			case 4: c[b] = mi_p(25 * WORK); break;
			case 6: c[b] = mi_hrepo(&g_repo_hmac, ms[m].tl, (ms[m].tl > 100 ? 3 : 10) * WORK); break;
			default: c[b] = mi_hm(&ac->hk, ms[m].tl, ms[m].an, (ms[m].tl > 100 ? 3 : 12) * WORK); break;
			}
		}
		if (r < 0) continue;                        /* two warm-up rounds */
		qsort(c, BATCH_MICRO, sizeof *c, cmpd);
		vmin[m * (size_t)rounds + (size_t)r] = c[0];
		vmed[m * (size_t)rounds + (size_t)r] = 0.5 * (c[BATCH_MICRO / 2 - 1] + c[BATCH_MICRO / 2]);
	}
	for (size_t m = 0; m < nm; m++) {
		fprintf(jf, "{\"sec\":\"micro\",\"name\":\"%s\",\"min\":", ms[m].name);
		jsamples(vmin + m * (size_t)rounds, rounds); fprintf(jf, ",\"med\":");
		jsamples(vmed + m * (size_t)rounds, rounds); fprintf(jf, "}\n");
	}
	free(vmin); free(vmed);
}

/* ---- record-level ---- */
static u8 *abuf(size_t n) { void *p; if (posix_memalign(&p, 64, n)) abort(); memset(p, 0x33, n); return p; }

static double lat_once(const wmode *m, int dec, size_t len, int it, u8 *buf, u8 *T)
{
	fn_t f = dec ? m->dec : m->enc;
	u64 t0 = t_start();
	for (int i = 0; i < it; i++) { f(m->ctx, buf, buf, len, T); memcpy(T, buf, 16); }
	u64 t1 = t_end();
	return (double)(t1 - t0) / it;
}
#define THR_ARENA (1u << 20)
static double thr_once(const wmode *m, int dec, size_t len, int nrec, u8 *src, u8 *dst, const u8 *T)
{
	fn_t f = dec ? m->dec : m->enc;
	u64 t0 = t_start();
	for (int i = 0; i < nrec; i++) f(m->ctx, dst + (size_t)i * len, src + (size_t)i * len, len, T);
	u64 t1 = t_end();
	return (double)(t1 - t0) / ((double)nrec * (double)len);   /* cycles per byte */
}

typedef struct { int kind, mode, dec; size_t len; int hmode, iters; double *mn, *md, *raw; } cfg_t;

#define BATCH 60   /* repetitions per configuration per round; each repetition is ~25 microseconds of work */
static int cmpd(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return (x > y) - (x < y); }
static int is_trio(const char *n) { return !strcmp(n, "anim_repo") || !strcmp(n, "anim_sched") || !strcmp(n, "conc"); }
static void *xcalloc(size_t n, size_t sz) { void *p = calloc(n, sz); if (!p) { fprintf(stderr, "out of memory (%zu x %zu)\n", n, sz); exit(5); } return p; }

/*
 * Record-level runs.  Variants that are compared with each other form a group: the same direction, length and
 * hash mode.  Anim_repo, anim_sched and conc form one group, the remaining modes a second one.  A round works
 * through one group like this: it draws one starting plaintext, one starting tweak and one 16-byte-aligned buffer
 * offset, and then performs BATCH repetitions.  In repetition b every variant of the group is timed once, in this
 * order: a rotation of the variants by (b + round), reversed in every second block of n repetitions.  Every
 * repetition starts from the same plaintext, tweak and buffer address and runs the same number of chained records.
 * The variants therefore see the same mixture of machine states (this VM switches the speed of scalar Keccak code
 * on a time scale of milliseconds, longer than one timing but shorter than a block of 60 timings of one variant),
 * and every variant takes every position equally often in every round (BATCH is a multiple of 2n for n = 3 and n = 6).
 * The groups are visited in a new random order in every round, so that no configuration is tied to a fixed phase
 * of periodic disturbances of the host.
 * Per round and configuration we keep the minimum and the median of the BATCH timings; for the 48-byte
 * paired experiment (real HMAC, both directions) all timings are kept in repetition order.
 */
static void run_records(const wmode *modes, int nmodes, int rounds, int quick_sweep, long only_len)
{
	static const size_t lens_all[] = {32, 48, 64, 128, 256, 512, 1024, 4096, 16384};
	static const size_t sweep_all[] = {32, 48, 64, 256};
	size_t lens[9], sweep_lens[4]; int nl = 0, ns = 0;
	if (rounds <= 0) { fprintf(stderr, "run_records: bad round count %d\n", rounds); exit(5); }
	for (size_t i = 0; i < sizeof lens_all / sizeof *lens_all; i++) if (only_len <= 0 || (size_t)only_len == lens_all[i]) lens[nl++] = lens_all[i];
	for (size_t i = 0; i < sizeof sweep_all / sizeof *sweep_all; i++) if (only_len <= 0 || (size_t)only_len == sweep_all[i]) sweep_lens[ns++] = sweep_all[i];
	if (nl == 0) lens[nl++] = (size_t)only_len;
	const size_t maxc = 2 * 2 * (size_t)nl * (size_t)nmodes + 2 * 2 * (size_t)ns * 3 + 8;
	cfg_t *cf = xcalloc(maxc, sizeof *cf); int *gs = xcalloc(maxc, sizeof *gs), *gn = xcalloc(maxc, sizeof *gn); int nc = 0, ng = 0;
	for (int k = 0; k < 2; k++)          /* 0 = latency chain, 1 = throughput */
		for (int d = 0; d < 2; d++) for (int l = 0; l < nl; l++) for (int part = 0; part < 2; part++) {
			int started = 0;
			for (int m = 0; m < nmodes; m++) {
				if (is_trio(modes[m].name) != (part == 0)) continue;
				if (!started) { gs[ng] = nc; gn[ng] = 0; ng++; started = 1; }
				cf[nc++] = (cfg_t){k, m, d, lens[l], 0, 0, NULL, NULL, NULL}; gn[ng - 1]++;
			}
		}
	if (quick_sweep)                     /* hash-cost timing probes, latency chain only, paired trio */
		for (int hm = 1; hm <= 2; hm++) for (int d = 0; d < 2; d++) for (int l = 0; l < ns; l++) {
			gs[ng] = nc; gn[ng] = 0; ng++;
			for (int m = 0; m < nmodes; m++) if (is_trio(modes[m].name)) { cf[nc++] = (cfg_t){0, m, d, sweep_lens[l], hm, 0, NULL, NULL, NULL}; gn[ng - 1]++; }
		}
	if ((size_t)nc > maxc || (size_t)ng > maxc) { fprintf(stderr, "run_records: configuration table overflow\n"); exit(5); }
	for (int c = 0; c < nc; c++) {
		cfg_t *x = &cf[c];
		x->mn = xcalloc((size_t)rounds, sizeof(double)); x->md = xcalloc((size_t)rounds, sizeof(double));
		if (x->kind == 0 && x->hmode == 0 && x->len == 48 && is_trio(modes[x->mode].name)) x->raw = xcalloc((size_t)rounds * BATCH, sizeof(double));
	}
	u8 *buf = abuf(20000 + 4096), *src = abuf(THR_ARENA + 4096), *dst = abuf(THR_ARENA + 4096); u8 T[16], T0[16], T0r[16];
	static u8 P0[20000];
	rnd_bytes(T0, 16); rnd_bytes(src, THR_ARENA + 4096);
	const double target = 6.0e4 * WORK * tsc_ghz / 2.3;   /* ~25 us of work per repetition */
	double *est = xcalloc((size_t)nc, sizeof(double));
	for (int c = 0; c < nc; c++) {                 /* calibrate iteration counts: cycles per record */
		cfg_t *x = &cf[c]; g_hash_mode = x->hmode;
		memcpy(T, T0, 16); rnd_bytes(buf, x->len);
		if (x->kind == 0) { double e = lat_once(&modes[x->mode], x->dec, x->len, EST_RECORDS, buf, T); est[c] = lat_once(&modes[x->mode], x->dec, x->len, EST_RECORDS, buf, T); (void)e; }
		else { size_t cap = THR_ARENA / x->len; est[c] = thr_once(&modes[x->mode], x->dec, x->len, cap > EST_RECORDS ? EST_RECORDS : (int)cap, src, dst, T0) * (double)x->len; }
	}
	for (int g = 0; g < ng; g++) {                 /* paired variants share one iteration count (median of their estimates) */
		double e3[3]; int n3 = 0;
		for (int i = 0; i < gn[g]; i++) if (is_trio(modes[cf[gs[g] + i].mode].name) && n3 < 3) e3[n3++] = est[gs[g] + i];
		qsort(e3, (size_t)n3, sizeof *e3, cmpd);
		for (int i = 0; i < gn[g]; i++) {
			cfg_t *x = &cf[gs[g] + i]; double e = (n3 == 3 && is_trio(modes[x->mode].name)) ? e3[1] : est[gs[g] + i];
			x->iters = (int)(target / (e > 1 ? e : 1)); if (x->iters < 1) x->iters = 1;
			if (x->kind == 1) { int cap = (int)(THR_ARENA / x->len); if (x->iters > cap) x->iters = cap; }
		}
	}
	int *ord = xcalloc((size_t)ng, sizeof(int));
	for (int r = -2; r < rounds; r++) {
	for (int i = 0; i < ng; i++) ord[i] = i;
	for (int i = ng - 1; i > 0; i--) { int j = (int)(rnd() % (u64)(i + 1)); int t = ord[i]; ord[i] = ord[j]; ord[j] = t; }   /* new group order in every round */
	for (int gi = 0; gi < ng; gi++) {
		const int g = ord[gi];
		cfg_t *first = &cf[gs[g]]; const int n = gn[g], kk = r < 0 ? 0 : r;
		double v[6][BATCH];
		if (n > 6) { fprintf(stderr, "run_records: group of %d variants\n", n); exit(5); }
		/* buffer placement: one pseudo-random 16-byte-aligned offset per round and group (seeded by --seed),
		 * the same for every variant of the group */
		const size_t off = (r < 0 || !g_rand_off) ? 0 : (size_t)(rnd() % 256) * 16;
		rnd_bytes(T0r, 16); if (first->kind == 0) rnd_bytes(P0, first->len);   /* starting tweak and plaintext of this round, common to the group */
		for (int b = 0; b < BATCH; b++) for (int i = 0; i < n; i++) {
			int j = (i + b + kk) % n; if (((b + kk) / n) & 1) j = n - 1 - j;
			cfg_t *x = &cf[gs[g] + j]; g_hash_mode = x->hmode;
			memcpy(T, T0r, 16);
			if (x->kind == 0) { memcpy(buf + off, P0, x->len); v[j][b] = lat_once(&modes[x->mode], x->dec, x->len, x->iters, buf + off, T); }
			else v[j][b] = thr_once(&modes[x->mode], x->dec, x->len, x->iters, src + off, dst + off, T0r);
		}
		if (r < 0) continue;
		for (int j = 0; j < n; j++) {
			cfg_t *x = &cf[gs[g] + j]; double vs[BATCH];
			if (x->raw) memcpy(x->raw + (size_t)r * BATCH, v[j], sizeof vs);
			memcpy(vs, v[j], sizeof vs); qsort(vs, BATCH, sizeof *vs, cmpd);
			x->mn[r] = vs[0]; x->md[r] = 0.5 * (vs[BATCH / 2 - 1] + vs[BATCH / 2]);
		}
	}
	}
	free(ord);
	g_hash_mode = 0;
	for (int c = 0; c < nc; c++) {
		cfg_t *x = &cf[c];
		fprintf(jf, "{\"sec\":\"%s\",\"mode\":\"%s\",\"op\":\"%s\",\"len\":%zu,\"hash_probe\":%d,\"iters\":%d,\"batch\":%d,\"min\":",
			x->kind ? "thr" : "lat", modes[x->mode].name, x->dec ? "dec" : "enc", x->len, x->hmode, x->iters, BATCH);
		jsamples(x->mn, rounds); fprintf(jf, ",\"med\":"); jsamples(x->md, rounds);
		if (x->raw) { fprintf(jf, ",\"raw\":"); jsamples(x->raw, rounds * BATCH); }
		fprintf(jf, "}\n");
		free(x->mn); free(x->md); free(x->raw);
	}
	free(est); free(cf); free(gs); free(gn); free(buf); free(src); free(dst);
}

/* ---- key setup ---- */
static void run_setup(const u8 *key, size_t kl, int rounds)
{
	static an_ctx ac; static co_ctx cc; static hc_ctx hc; static animagus_ctx lc;
	void *rs = hcref_new(hc_shared_size()), *ra = hcref_new(hc_asis_size());
	const char *names[6] = {"setup_anim", "setup_conc", "setup_hctr2", "setup_anim_lib", "setup_hctr2_ref", "setup_hctr2_ref_asis"};
	if (rounds <= 0) { fprintf(stderr, "run_setup: bad round count %d\n", rounds); exit(5); }
	double *v = xcalloc(6 * (size_t)rounds, sizeof(double)); const int it = 300 * WORK;
	g_hash_mode = 0;
	for (int r = -1; r < rounds; r++) for (int m = 0; m < 6; m++) {
		u64 t0 = t_start();
		for (int i = 0; i < it; i++) {
			if (m == 0) an_setup(&ac, key, kl); else if (m == 1) co_setup(&cc, key, kl);
			else if (m == 2) hc_setup(&hc, key, kl); else if (m == 3) animagus_init(&lc, key, kl);
			else if (m == 4) hc_shared_setkey(rs, key, kl, 1); else hc_asis_setkey(ra, key, kl, 1);
		}
		u64 t1 = t_end();
		if (r >= 0) v[(size_t)m * (size_t)rounds + (size_t)r] = (double)(t1 - t0) / it;
	}
	for (int m = 0; m < 6; m++) { fprintf(jf, "{\"sec\":\"setup\",\"name\":\"%s\",\"samples\":", names[m]); jsamples(v + (size_t)m * (size_t)rounds, rounds); fprintf(jf, "}\n"); }
	free(v); free(rs); free(ra);
}

#ifndef __APPLE__   /* macOS: platform_arm64.h */
static void cpu_model(char *out, size_t n)
{
	FILE *f = fopen("/proc/cpuinfo", "r"); char l[512]; out[0] = 0;
	while (f && fgets(l, sizeof l, f)) if (!strncmp(l, "model name", 10)) { char *c = strchr(l, ':'); if (c) { snprintf(out, n, "%s", c + 2); out[strcspn(out, "\n")] = 0; } break; }
	if (f) fclose(f);
}
#endif

static int has_hypervisor(void)
{
	FILE *f = fopen("/proc/cpuinfo", "r"); char l[4096]; int h = 0;
	while (f && fgets(l, sizeof l, f)) if (!strncmp(l, "flags", 5)) { h = strstr(l, " hypervisor") != NULL; break; }
	if (f) fclose(f);
	return h;
}

#ifndef __APPLE__   /* macOS: platform_arm64.h */
/* Pin the process to one CPU and verify it: the affinity mask must contain exactly that CPU and the
 * kernel must report that we are running there. The outcome is written to the output file. */
typedef struct { int requested, ok, cpu_start, n_after, n_online; } pin_info;
static pin_info pin_to_cpu(void)
{
	pin_info p = {-1, 0, -1, 0, (int)sysconf(_SC_NPROCESSORS_ONLN)};
	cpu_set_t allowed, cs, after; CPU_ZERO(&allowed); CPU_ZERO(&cs); CPU_ZERO(&after);
	if (sched_getaffinity(0, sizeof allowed, &allowed)) return p;
	int pick = -1;
	if (CPU_ISSET(1, &allowed)) pick = 1;
	else for (int c = 0; c < CPU_SETSIZE; c++) if (CPU_ISSET(c, &allowed)) { pick = c; break; }
	if (pick < 0) return p;
	p.requested = pick; CPU_SET(pick, &cs);
	if (sched_setaffinity(0, sizeof cs, &cs)) return p;
	if (sched_getaffinity(0, sizeof after, &after)) return p;
	p.n_after = CPU_COUNT(&after); p.cpu_start = sched_getcpu();
	p.ok = (p.n_after == 1 && CPU_ISSET(pick, &after) && p.cpu_start == pick);
	return p;
}
#endif

int main(int argc, char **argv)
{
	size_t kl = 32; int rounds = 41; const char *outp = NULL, *only = "all"; int sweep = 1, require_pin = 0; long only_len = 0; unsigned long long seed = 0;
	for (int i = 1; i < argc; i++) {
		if (!strncmp(argv[i], "--key=", 6)) kl = (size_t)atoi(argv[i] + 6);
		else if (!strncmp(argv[i], "--rounds=", 9)) rounds = atoi(argv[i] + 9);
		else if (!strncmp(argv[i], "--out=", 6)) outp = argv[i] + 6;
		else if (!strncmp(argv[i], "--only=", 7)) only = argv[i] + 7;
		else if (!strcmp(argv[i], "--no-sweep")) sweep = 0;
		else if (!strcmp(argv[i], "--fixed-offset")) g_rand_off = 0;
		else if (!strncmp(argv[i], "--seed=", 7)) { seed = strtoull(argv[i] + 7, 0, 0); rng_s ^= seed * 0x9E3779B97F4A7C15ULL; }
		else if (!strncmp(argv[i], "--len=", 6)) only_len = atol(argv[i] + 6);
		else if (!strcmp(argv[i], "--require-pin")) require_pin = 1;
		else { fprintf(stderr, "unknown option %s\n", argv[i]); return 4; }
	}
	if (rounds <= 0 || rounds > 1000000) { fprintf(stderr, "--rounds must be between 1 and 1000000\n"); return 4; }
	if (kl != 16 && kl != 24 && kl != 32) { fprintf(stderr, "--key must be 16, 24 or 32\n"); return 4; }
	if (only_len < 0 || only_len > 16384) { fprintf(stderr, "--len must be at most 16384\n"); return 4; }
	if (strcmp(only, "all") && strcmp(only, "selftest") && strcmp(only, "micro") && strcmp(only, "setup") && strcmp(only, "rec") && strcmp(only, "offscan")) { fprintf(stderr, "unknown --only=%s\n", only); return 4; }
	const pin_info pin = pin_to_cpu();
	if (!pin.ok) {
		fprintf(stderr, "WARNING: could not pin to one CPU (requested %d, affinity count %d, running on %d)\n", pin.requested, pin.n_after, pin.cpu_start);
		if (require_pin) return 6;
	}
	if (!animagus_aes_hardware_available()) { fprintf(stderr, "AES-NI/hardware backend unavailable\n"); return 2; }
#ifdef KECCAK_SHA3
	if (!sha3_hardware_available()) { fprintf(stderr, "this CPU has no SHA-3 instructions\n"); return 2; }
#endif
	if (!strcmp(only, "selftest") || !strcmp(only, "all")) { if (run_selftest()) return 1; if (!strcmp(only, "selftest")) return 0; }

	static an_ctx ac; static co_ctx cc; static hc_ctx hc, hcp; static lib_ctx lc;
	u8 key[32]; rnd_bytes(key, 32);
	void *hr_s = hcref_new(hc_shared_size()), *hr_g = hcref_new(hc_shared_size()), *hr_a = hcref_new(hc_asis_size());
	if (an_setup(&ac, key, kl) || co_setup(&cc, key, kl) || hc_setup(&hc, key, kl) || hc_setup_ex(&hcp, key, kl, 1) || animagus_init(&lc.ctx, key, kl) ||
	    hc_shared_setkey(hr_s, key, kl, 1) || hc_shared_setkey(hr_g, key, kl, 0) || hc_asis_setkey(hr_a, key, kl, 1)) { fprintf(stderr, "setup failed\n"); return 3; }
	{ u8 hk[32]; rnd_bytes(hk, 32); hmac_sha3_256_init(&g_repo_hmac, hk, 32); }
	calibrate_tsc();
	jf = outp ? fopen(outp, "w") : stdout;
	if (!jf) { perror("output file"); return 7; }
	{ char cm[256]; struct utsname un; cpu_model(cm, sizeof cm); uname(&un);
	  fprintf(jf, "{\"sec\":\"meta\",\"cpu\":\"%s\",\"tsc_ghz\":%.4f,\"key_bytes\":%zu,\"rounds\":%d,\"only\":\"%s\",\"seed\":%llu,"
		"\"kernel\":\"%s\",\"hypervisor\":%d,\"cpus_online\":%d,\"pin_requested\":%d,\"pin_ok\":%d,\"pin_cpu_start\":%d,\"pin_affinity_count\":%d,\"cc\":\"%s\"" CLOCK_META "}\n",
		cm, tsc_ghz, kl, rounds, only, seed, un.release, has_hypervisor(), pin.n_online, pin.requested, pin.ok, pin.cpu_start, pin.n_after, __VERSION__); }
	const wmode modes[] = {
		{"anim_lib",   &lc, ent_lib_enc,       ent_lib_dec},
		{"anim_repo",  &ac, ent_an_enc_repo,   ent_an_dec_repo},
		{"anim_sched", &ac, ent_an_enc_sched,  ent_an_dec_sched},
		{"conc",       &cc, ent_co_enc,        ent_co_dec},
		{"hctr2_tuned",     &hc,  ent_hc_enc,        ent_hc_dec},
		{"hctr2_tuned_ct",  &hcp, ent_hc_enc,        ent_hc_dec},
		{"hctr2_ref",       hr_s, hc_shared_enc,     hc_shared_dec},
		{"hctr2_ref_gen",   hr_g, hc_shared_enc_g,   hc_shared_dec_g},
		{"hctr2_ref_asis",  hr_a, hc_asis_enc,       hc_asis_dec},
	};
	const int nmodes = (int)(sizeof modes / sizeof *modes);
	if (!strcmp(only, "offscan")) {
		u8 *b = abuf(20000 + 4096), T[16], T0[16]; rnd_bytes(T0, 16);
		const size_t L = 32 + 16 * (size_t)(getenv("OFFLEN") ? atoi(getenv("OFFLEN")) : 0);
		for (size_t off = 0; off < 4096; off += 16) {
			printf("%zu", off);
			for (int m = 1; m <= 3; m++) {
				double v[7];
				for (int k = 0; k < 7; k++) { memcpy(T, T0, 16); rnd_bytes(b + off, L); v[k] = lat_once(&modes[m == 3 ? 3 : m], 0, L, 200, b + off, T); }
				for (int i = 0; i < 7; i++) for (int j = i + 1; j < 7; j++) if (v[j] < v[i]) { double t = v[i]; v[i] = v[j]; v[j] = t; }
				printf(" %.0f", v[3]);
			}
			printf("\n");
		}
		free(hr_s); free(hr_g); free(hr_a);
		return 0;
	}
	if (!strcmp(only, "all") || !strcmp(only, "micro")) run_micro(&ac, rounds);
	if (!strcmp(only, "all") || !strcmp(only, "setup")) run_setup(key, kl, rounds);
	if (!strcmp(only, "all") || !strcmp(only, "rec")) run_records(modes, nmodes, rounds, sweep, only_len);
	fprintf(jf, "{\"sec\":\"end\",\"only\":\"%s\",\"rounds\":%d,\"pin_cpu_end\":%d" END_META "}\n", only, rounds, sched_getcpu() END_ARGS);
	free(hr_s); free(hr_g); free(hr_a);
	if (outp && fclose(jf)) { perror("closing output"); return 7; }
	return 0;
}
