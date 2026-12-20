/*
 * HCTR2 reference exactly as published: its own aes.c (kernel aesni_ecb_enc/dec),
 * xctr.c (kernel aes_xctr_enc_*_avx_by8) and POLYVAL assembly.
 */
#include "aes.h"
#include "xctr.h"
#include "polyval.h"
#include "aes_linux.h"
#include "hctr2_core.inc"
#define REFPFX hc_asis
#include "ref_wrap.inc"
