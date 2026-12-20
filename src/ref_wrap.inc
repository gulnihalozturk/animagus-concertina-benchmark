/*
 * ref_wrap.inc -- exported entry points around the unmodified HCTR2 reference
 * (hctr2_core.inc = google/hctr2 benchmark/src/hctr2.c up to the unit-test code).
 * REFPFX is hc_shared or hc_asis.  *_enc/_dec use the CLMUL POLYVAL (simd = true),
 * *_enc_g/_dec_g use the reference's generic (non-CLMUL) POLYVAL (simd = false).
 */
#define CAT2(a, b) a##b
#define CAT(a, b) CAT2(a, b)
#define REFFN(n) CAT(REFPFX, n)
size_t REFFN(_size)(void) { return sizeof(struct hctr2_ctx); }
int REFFN(_setkey)(void *c, const u8 *key, size_t kl, int simd)
{
	if (kl != 16 && kl != 24 && kl != 32) return -1;
	hctr2_setkey((struct hctr2_ctx *)c, key, kl, simd != 0);
	return 0;
}
void REFFN(_enc)(const void *c, u8 *d, const u8 *s, size_t n, const u8 *T)
{ hctr2_crypt((const struct hctr2_ctx *)c, d, s, n, T, 16, true, true); }
void REFFN(_dec)(const void *c, u8 *d, const u8 *s, size_t n, const u8 *T)
{ hctr2_crypt((const struct hctr2_ctx *)c, d, s, n, T, 16, false, true); }
void REFFN(_enc_g)(const void *c, u8 *d, const u8 *s, size_t n, const u8 *T)
{ hctr2_crypt((const struct hctr2_ctx *)c, d, s, n, T, 16, true, false); }
void REFFN(_dec_g)(const void *c, u8 *d, const u8 *s, size_t n, const u8 *T)
{ hctr2_crypt((const struct hctr2_ctx *)c, d, s, n, T, 16, false, false); }
