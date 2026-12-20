/*
 * platform_arm64.h -- clock, CPU pinning and CPU name for AArch64 (Apple silicon and Linux).
 *
 * User programs cannot read a cycle counter on macOS.  Time comes from the system counter and is
 * converted to core cycles with the core clock, which is measured at the start of the process with a
 * chain of dependent additions and measured again at the end (core_ghz_end in the output).
 */
#ifndef PLATFORM_ARM64_H
#define PLATFORM_ARM64_H

/* The counter can be as coarse as 42 ns on Apple silicon, about 190 core cycles, so one timing
 * covers four times as much work as on x86-64. */
#define WORK 4
#define EST_RECORDS 64
#define CLOCK_META ",\"clock\":\"core\",\"keccak\":\"" KECCAK_NAME "\",\"pin_supported\":" PIN_SUPPORTED
#define END_META ",\"core_ghz_end\":%.4f"
#define END_ARGS , core_ghz()

static double tsc_ghz;          /* core clock; named as on x86-64, where it is the TSC clock */
static double cycles_per_tick;
static u64 tick_base;
static inline u64 read_ticks(void) { u64 t; __asm__ volatile("isb\n\tmrs %0, cntvct_el0\n\tisb" : "=r"(t) : : "memory"); return t; }
static inline u64 t_start(void) { return (u64)((double)(read_ticks() - tick_base) * cycles_per_tick); }
static inline u64 t_end(void) { return (u64)((double)(read_ticks() - tick_base) * cycles_per_tick); }
static volatile u8 g_sink;

static double raw_ns(void)
{
	struct timespec t; clock_gettime(CLOCK_MONOTONIC_RAW, &t);
	static time_t s0; if (!s0) s0 = t.tv_sec;
	return (double)(t.tv_sec - s0) * 1e9 + (double)t.tv_nsec;
}
/* 64 dependent additions per loop, one cycle each; the addend is a register because some CPUs fold
 * additions of constants */
static double core_ghz(void)
{
	double best = 0;
	for (int run = 0; run < 9; run++) {
		u64 n = 16000, a = 0, one = 1; const double t0 = raw_ns();
		__asm__ volatile("1:\n\t.rept 64\n\tadd %[a], %[a], %[one]\n\t.endr\n\tsubs %[n], %[n], #1\n\tb.ne 1b"
				 : [a] "+r"(a), [n] "+r"(n) : [one] "r"(one) : "cc");
		const double g = 64.0 * 16000.0 / (raw_ns() - t0);
		if (g > best) best = g;
	}
	return best;
}
static void calibrate_tsc(void)
{
	(void)core_ghz();                         /* bring the core to its full clock */
	const double n0 = raw_ns(); tick_base = read_ticks();
	double n1; do n1 = raw_ns(); while (n1 - n0 < 2e8);
	const double ticks_per_ns = (double)(read_ticks() - tick_base) / (n1 - n0);
	tsc_ghz = core_ghz();
	cycles_per_tick = tsc_ghz / ticks_per_ns;
}

#ifdef __APPLE__
/* macOS cannot pin a thread to a CPU.  The highest quality-of-service class keeps it on the fast cores. */
#include <pthread.h>
#include <sys/sysctl.h>
#define PIN_SUPPORTED "0"
typedef struct { int requested, ok, cpu_start, n_after, n_online; } pin_info;
static int sched_getcpu(void) { return -1; }
static pin_info pin_to_cpu(void)
{
	pin_info p = {-1, 0, -1, 0, (int)sysconf(_SC_NPROCESSORS_ONLN)};
	pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);
	return p;
}
static void cpu_model(char *out, size_t n)
{
	if (sysctlbyname("machdep.cpu.brand_string", out, &n, NULL, 0)) out[0] = 0;
}
#else
#define PIN_SUPPORTED "1"
#endif
#endif
