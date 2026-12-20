#!/bin/sh
# Full measurement series.  Every wbbench invocation is a separate process (different ASLR and stack layouts, no
# state shared between micro, setup and record measurements).  The script stops at the first failing command.
#
# usage: scripts/run_all.sh [outdir]
# environment:
#   BIN=build/wbbench   binary to run (use the optimised release build, never the sanitizer build)
#   ROUNDS=100          rounds per process (50 on AArch64, where each timing covers four times as much work)
#   PIN=--require-pin   wbbench refuses to run if it cannot pin itself to one CPU; set PIN= to allow unpinned runs
#                       (macOS has no way to pin a program, so PIN is empty there)
#
# Output, per process: <outdir>/aes256_run<i>_{micro,setup,rec}.jsonl for i = 1..5 and
#                      <outdir>/aes128_run<i>_{micro,setup,rec}.jsonl for i = 1..3, plus environment.txt.
set -eu
cd "$(dirname "$0")/.."
OUT=${1:-results/local}
BIN=${BIN:-build/wbbench}
case $(uname -m) in
arm64|aarch64)
	ROUNDS=${ROUNDS:-50}
	ARM_SOURCES="prims_arm64.h keccak_arm64.h platform_arm64.h hctr2_ref_arm64.c" ;;
*)
	ROUNDS=${ROUNDS:-100}
	ARM_SOURCES= ;;
esac
if [ "$(uname -s)" = Darwin ]; then
	PIN=${PIN-}
	UNAME="uname -srm"                    # without the host name
else
	PIN=${PIN---require-pin}
	UNAME="uname -a"
fi
command -v sha256sum >/dev/null || sha256sum() { shasum -a 256 "$@"; }

[ -x "$BIN" ] || { echo "run_all.sh: $BIN not found, run make first" >&2; exit 1; }
mkdir -p "$OUT"

{
	echo "date: $(date -u +%Y-%m-%dT%H:%M:%SZ)"
	echo "uname: $($UNAME)"
	echo "gcc: $(${CC:-gcc} --version | head -n 1)"
	echo "python: $(python3 --version 2>&1)"
	echo "binary: $BIN  rounds: $ROUNDS  pin option: ${PIN:-none}"
	echo "sha256: $(sha256sum "$BIN" | cut -d" " -f1)  $BIN"
	( cd src && sha256sum wbbench.c prims.h hctr2_ref_shared.c hctr2_ref_asis.c ref_wrap.inc ref_support.c $ARM_SOURCES | sed "s/^/sha256: /" )
	echo "--- lscpu"
	lscpu 2>/dev/null || echo "lscpu not available"
	if [ "$(uname -s)" = Darwin ]; then
		echo "--- sysctl"
		sysctl machdep.cpu.brand_string hw.perflevel0 hw.perflevel1 hw.optional.arm.FEAT_AES hw.optional.arm.FEAT_PMULL hw.optional.arm.FEAT_SHA3 || true
		sw_vers
	fi
	echo "--- thread siblings of cpu1"
	cat /sys/devices/system/cpu/cpu1/topology/thread_siblings_list 2>/dev/null || echo "not available"
	echo "--- deps.lock"
	cat deps.lock
} > "$OUT/environment.txt"

"$BIN" --only=selftest

# On AArch64 cycles come from the core clock measured at the start, so it must be the same at the end.
# LC_ALL=C: in a locale with a decimal comma the awk of macOS reads 4.2838 as 4.
clock_ok() {
	{ head -n 1 "$1"; tail -n 1 "$1"; } | LC_ALL=C awk -F'"tsc_ghz":|"core_ghz_end":' \
		'/tsc_ghz/ { s = $2 + 0 } /core_ghz_end/ { e = $2 + 0 } END { exit !(e == 0 || (e < 1.02 * s && s < 1.02 * e)) }'
}
run() {     # run <name> <wbbench arguments...>
	name=$1; shift
	echo "== $name"
	for try in 1 2 3; do
		# shellcheck disable=SC2086
		"$BIN" "$@" --rounds="$ROUNDS" $PIN --out="$OUT/$name.jsonl" > /dev/null
		if clock_ok "$OUT/$name.jsonl"; then break; fi
		echo "   the core clock changed during run $try"
	done
}

# AES-256 and AES-128 processes alternate, so that slow stretches of the shared host affect both key sizes alike.
for i in 1 2 3 4 5; do
	for part in micro setup rec; do
		run "aes256_run${i}_$part" --key=32 --only=$part --seed=$((1000 + i))
	done
	if [ "$i" -le 3 ]; then
		for part in micro setup rec; do
			run "aes128_run${i}_$part" --key=16 --only=$part --seed=$((2000 + i))
		done
	fi
done
echo "raw data in $OUT; summarise with: make report"
