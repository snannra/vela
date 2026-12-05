#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
compiler=${CXX:-g++}
testdir=$(mktemp -d "${TMPDIR:-/tmp}/vela-tests.XXXXXX")
trap 'rm -rf "$testdir"' EXIT HUP INT TERM
flags='-std=c++17 -Wall -Wextra -Iinclude'
$compiler $flags -DVELA_STANDALONE_TESTS src/stepcount.cpp test/test_motion/test_main.cpp -o "$testdir/motion"
"$testdir/motion"
$compiler $flags src/stepcount.cpp test/test_step_evaluation/evaluation.cpp -o "$testdir/evaluation"
"$testdir/evaluation"
$compiler $flags -DVELA_STANDALONE_TESTS src/HeartRate.cpp test/test_heart/test_main.cpp -o "$testdir/heart"
"$testdir/heart"
$compiler $flags -DVELA_STANDALONE_TESTS src/BleProtocol.cpp test/test_ble/test_main.cpp -o "$testdir/ble"
"$testdir/ble"
$compiler $flags src/Session.cpp test/test_session/test_main.cpp -o "$testdir/session"
"$testdir/session"
$compiler $flags -DVELA_STANDALONE_TESTS src/Activity.cpp test/test_activity/test_main.cpp -o "$testdir/activity"
"$testdir/activity"
printf '%s\n' 'All standalone host tests passed.'
