#!/bin/sh
# Clones the three upstream repositories at the pinned commits into deps/.
set -e
cd "$(dirname "$0")/.."
. ./deps.lock
fetch() {  # name url ref
	if [ -d "deps/$1/.git" ]; then
		git -C "deps/$1" fetch -q origin
	else
		mkdir -p deps && git clone -q "$2" "deps/$1"
	fi
	git -C "deps/$1" checkout -q "$3"
	echo "deps/$1 at $(git -C deps/$1 rev-parse --short HEAD)"
}
fetch animagus   "$ANIMAGUS_URL"   "$ANIMAGUS_REF"
fetch concertina "$CONCERTINA_URL" "$CONCERTINA_REF"
fetch hctr2      "$HCTR2_URL"      "$HCTR2_REF"
