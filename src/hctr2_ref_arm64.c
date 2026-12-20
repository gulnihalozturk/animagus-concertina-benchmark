/*
 * The AArch64 assembly of the HCTR2 reference comes from the Linux kernel and overwrites v8-v15, which
 * belong to the caller in user space.  The reference files are compiled with these three names replaced
 * (see Makefile); each function below calls the real one and makes the compiler save the registers.
 */
#include <stddef.h>
#include <stdint.h>
typedef uint8_t u8; typedef uint32_t u32;
struct polyval_key;
#define VECTOR_REGS "v8", "v9", "v10", "v11", "v12", "v13", "v14", "v15"
#define SAVE_VECTOR_REGS() __asm__ volatile("" : : : VECTOR_REGS, "memory")

void pmull_polyval_update(const struct polyval_key *key, const u8 *in, size_t nblocks, u8 *accumulator);
void pmull_polyval_mul(u8 *op1, const u8 *op2);
void ce_aes_xctr_encrypt(u8 out[], u8 const in[], u32 const rk[], int rounds, int bytes, u8 ctr[], int byte_ctr);

void saved_polyval_update(const struct polyval_key *key, const u8 *in, size_t nblocks, u8 *accumulator)
{ pmull_polyval_update(key, in, nblocks, accumulator); SAVE_VECTOR_REGS(); }
void saved_polyval_mul(u8 *op1, const u8 *op2)
{ pmull_polyval_mul(op1, op2); SAVE_VECTOR_REGS(); }
void saved_aes_xctr_encrypt(u8 out[], u8 const in[], u32 const rk[], int rounds, int bytes, u8 ctr[], int byte_ctr)
{ ce_aes_xctr_encrypt(out, in, rk, rounds, bytes, ctr, byte_ctr); SAVE_VECTOR_REGS(); }
