#!/bin/sh
# look.sh NAME SECONDS PROBE [SCENARIO LINE ...]: one run in the pinesy harness, with a Lua probe
# and no sound. WOTT_HARNESS is the folder of pinesy-harness, WOTT_BUILD is release or debug.
# Prints the folder of the run.
: "${WOTT_HARNESS:?the folder of pinesy-harness}"
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd)
name=$1; seconds=$2; probe=$3; shift 3
build=$root/build/${WOTT_BUILD:-release}
mkdir -p "$root/build/test"
scn="$root/build/test/$name.scn"
{
    echo "put $build/WayOfTheTiger.nex /wott/wott.nex"
    n=0
    for f in "1 - Side 1" "1 - Side 2" "2 - Side 1" "2 - Side 2"; do
        n=$((n + 1))
        cmp -s "$root/original/Way Of The Tiger - Tape $f.tzx" "$root/build/test/side$n.tzx" || cp "$root/original/Way Of The Tiger - Tape $f.tzx" "$root/build/test/side$n.tzx"
        echo "put $root/build/test/side$n.tzx /wott/side$n.tzx"        # the harness takes no name with a space
    done
    echo 'autostart .cd "/wott"'
    n=0
    for f in "1 - Side 1" "1 - Side 2" "2 - Side 1" "2 - Side 2"; do
        n=$((n + 1))
        echo "autostart MOVE \"side$n.tzx\" TO \"Way Of The Tiger - Tape $f.tzx\""
    done
    echo 'autostart .nexload wott.nex'
    echo no-network
    echo mame -nothrottle
    echo "seconds $seconds"
    echo timeout 150
    for l in "$@"; do echo "$l"; done
} > "$scn"
WOTT_MAP="$build/tmp/WayOfTheTiger.map" PINESY_HARNESS_PROBE=$probe python3 "$WOTT_HARNESS/run.py" "$scn" | sed -n 's/^run dir *//p'
