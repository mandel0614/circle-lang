#!/bin/sh
set -eu

if [ "$#" -ne 1 ]; then
    echo "usage: $0 PATH_TO_CIRCLE" >&2
    exit 2
fi
circle=$1
case "$circle" in
    /*) ;;
    *) circle="$PWD/$circle" ;;
esac
root=$(CDPATH= cd "$(dirname "$0")/.." && pwd)
example="$root/examples/light_reporter.ce"
tmp=$(mktemp -d "${TMPDIR:-/tmp}/circle-cli.XXXXXX")
trap 'rm -rf "$tmp"' 0
trap 'exit 1' HUP INT TERM

expect_error() {
    if "$circle" "$@" >"$tmp/stdout" 2>"$tmp/stderr"; then
        echo "expected failure: $*" >&2
        exit 1
    fi
    if [ -s "$tmp/stdout" ] || [ ! -s "$tmp/stderr" ]; then
        echo "expected only a diagnostic on stderr: $*" >&2
        exit 1
    fi
}

"$circle" check "$example" >"$tmp/stdout" 2>"$tmp/stderr"
if [ -s "$tmp/stdout" ] || [ -s "$tmp/stderr" ]; then
    echo "expected a quiet successful check" >&2
    exit 1
fi

printf 'fluorescence=4\n' >"$tmp/expected"
"$circle" run "$example" light=8 >"$tmp/stdout"
diff "$tmp/expected" "$tmp/stdout"

cat >"$tmp/signals.ce" <<'EOF'
input signal
input baseline
output measured = signal
output difference = signal - baseline
EOF
printf 'measured=1.5\ndifference=-0.5\n' >"$tmp/expected"
"$circle" run "$tmp/signals.ce" baseline=2 signal=1.5 >"$tmp/stdout"
diff "$tmp/expected" "$tmp/stdout"
expect_error run "$tmp/signals.ce" signal=1e308 baseline=-1e308
expect_error run "$example"
expect_error run "$example" light=8 light=3
expect_error run "$example" light=hello

cat >"$tmp/invalid.ce" <<'EOF'
input signal
output measured = signal
output difference = signal - missing
EOF
expect_error check "$tmp/invalid.ce"
expect_error run "$tmp/invalid.ce" signal=1
expect_error compile "$tmp/invalid.ce"
for declaration in 'state level tracks light' 'state level tracks light by 1.5'; do
    printf 'input light\n%s\noutput fluorescence = level\n' "$declaration" >"$tmp/invalid.ce"
    expect_error check "$tmp/invalid.ce"
done

"$circle" compile "$example" >"$tmp/reporter.py"
"$circle" compile "$tmp/signals.ce" >"$tmp/signals.py"
python3 - "$tmp/reporter.py" "$tmp/signals.py" <<'PY'
import runpy
import sys

reporter = runpy.run_path(sys.argv[1])
state = reporter["initial_state"]()
assert state == {"level": 0}
for light, expected in [(0, 0), (8, 4), (8, 6), (0, 3)]:
    outputs, state = reporter["step"]({"light": light}, state)
    assert outputs == {"fluorescence": expected}
    assert state == {"level": expected}

signals = runpy.run_path(sys.argv[2])
result = signals["step"]({"baseline": 2, "signal": 1.5}, signals["initial_state"]())
assert result == ({"measured": 1.5, "difference": -0.5}, {})
PY
