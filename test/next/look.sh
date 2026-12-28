#!/bin/sh
# look.sh NAME SECONDS PROBE [SCENARIO LINE ...]: one silent run in pinesy-harness.
# PROBE is a Lua file, or - for none. MP_HARNESS is the folder of pinesy-harness,
# MP_BUILD is release or debug. Prints the folder of the run.
: "${MP_HARNESS:?the folder of pinesy-harness}"
root=$(cd "$(dirname "$0")/../.." && pwd)
name=$1; seconds=$2; probe=$3; shift 3
build=$root/build/${MP_BUILD:-release}
mkdir -p "$root/build/test"
scn=$root/build/test/mp-$name.scn
{
    echo "put $build/MatchPoint.nex /mp/mp.nex"
    echo "put $root/original/MATCHPOI.TAP /mp/MATCHPOI.TAP"
    echo 'autostart .cd "/mp"'
    echo 'autostart .nexload mp.nex'
    echo no-network
    echo mame -nothrottle -sound none
    echo "seconds $seconds"
    echo timeout 100
    for l in "$@"; do echo "$l"; done
} > "$scn"
[ "$probe" = - ] || export PINESY_HARNESS_PROBE="$probe"
MP_MAP=$build/tmp/MatchPoint.map python3 "$MP_HARNESS/run.py" "$scn" | sed -n 's/^run dir *//p'
