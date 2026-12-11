#!/bin/sh
# Builds the real GameNetwork/NetCommandWrapperList.cpp of each game tree against
# the stubs in this directory and runs the regression tests under ASan/UBSan.
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
OUT=${OUT:-"$HERE/build"}
CXX=${CXX:-g++}
mkdir -p "$OUT"

status=0
for tree in Generals GeneralsMD; do
	echo "== $tree"
	"$CXX" -std=c++11 -g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=undefined \
		-I"$HERE/stubs" -I"$ROOT/$tree/Code/GameEngine/Include" \
		"$HERE/NetCommandWrapperListTest.cpp" \
		"$ROOT/$tree/Code/GameEngine/Source/GameNetwork/NetCommandWrapperList.cpp" \
		-o "$OUT/NetCommandWrapperListTest_$tree"
	if ! "$OUT/NetCommandWrapperListTest_$tree"; then
		echo "FAILED: $tree"
		status=1
	fi
done
exit $status
