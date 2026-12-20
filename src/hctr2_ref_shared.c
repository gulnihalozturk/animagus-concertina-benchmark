/*
 * HCTR2 reference (google/hctr2) over the harness' shared AES-NI/CTR primitives.
 * hctr2_core.inc, polyval.c and the POLYVAL assembly are the reference files;
 * only the three calls that reach the block cipher (aes_encrypt, aes_decrypt,
 * xctr_crypt) are redirected to prims.h, the same code Animagus and Concertina use.
 */
#define aes_encrypt shr_aes_encrypt
#define aes_decrypt shr_aes_decrypt
#define xctr_crypt  shr_xctr_crypt
#include "aes.h"
#include "xctr.h"
#include "prims.h"

void shr_aes_encrypt(const struct aes_ctx *ctx, u8 *out, const u8 *in, bool simd)
{ (void)simd; st(out, aes_e_s(&ctx->aes_ctx, ld(in))); }
void shr_aes_decrypt(const struct aes_ctx *ctx, u8 *out, const u8 *in, bool simd)
{ (void)simd; st(out, aes_d_s(&ctx->aes_ctx, ld(in))); }
void shr_xctr_crypt(const struct aes_ctx *ctx, u8 *dst, const u8 *src, size_t nbytes, const u8 *iv, bool simd)
{ (void)simd; ctr_xor_s(&ctx->aes_ctx, ld(iv), src, dst, nbytes, 1); }

#include "hctr2_core.inc"
#define REFPFX hc_shared
#include "ref_wrap.inc"
