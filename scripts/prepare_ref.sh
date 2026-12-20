#!/bin/sh
# Derives the HCTR2 reference translation inputs from deps/hctr2 into the directory given as $1 (default build/ref).
# Only the unit-test / benchmark-template tails of three files are removed, and one
# relative include in gf128.h is made local. No cipher logic is edited.
set -e
cd "$(dirname "$0")/.."
H=deps/hctr2; S=$H/benchmark/src; O=${1:-build/ref}
rm -rf $O && mkdir -p $O
cp $S/aes.c $S/aes.h $S/polyval.h $S/xctr.h $S/util.h $S/cipherbench.h $S/testvec.h $S/asm_common.h $O/
cp $H/third_party/linux-kernel/gf128.c $H/third_party/linux-kernel/aes_linux.h $O/
cp $S/x86_64/polyval-clmulni_asm.S $H/third_party/linux-kernel/x86_64/aes_ctrby8_avx-x86_64.S $O/
cp $S/aarch64/polyval-ce-core.S $O/
cp $H/test_vectors/converted/cstruct/hctr2_testvecs.h $O/
sed '/^static void test_hctr2_testvec/,$d' $S/hctr2.c      > $O/hctr2_core.inc
sed '/^static void _polyval(/,$d'          $S/polyval.c    > $O/polyval.c
sed '/^static void xctr_aes128_setkey/,$d' $S/xctr.c       > $O/xctr.c
sed 's#"../../benchmark/src/util.h"#"util.h"#' $H/third_party/linux-kernel/gf128.h > $O/gf128.h
printf '#pragma once\n#define SYMBOLS_HAVE_UNDERSCORE_PREFIX 0\n' > $O/cbconfig.h
# the harness shares one AES key schedule type between the Animagus and HCTR2 trees: check it is the same file
if ! cmp -s $O/aes_linux.h deps/animagus/third_party/linux-kernel/aes_linux.h; then
	echo "WARNING: aes_linux.h differs between deps/hctr2 and deps/animagus; the shared key-schedule assumption does not hold" >&2
	exit 1
fi
# nothing but deletions allowed in the three truncated files
for f in hctr2.c:hctr2_core.inc polyval.c:polyval.c xctr.c:xctr.c; do
	if diff $S/${f%%:*} $O/${f##*:} | grep -q '^>'; then echo "unexpected edit in ${f%%:*}" >&2; exit 1; fi
done
echo "$O prepared from $(git -C $H rev-parse --short HEAD)"
