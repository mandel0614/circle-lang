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
example="$root/examples/steering.ce"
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

printf 'turn=3\n' >"$tmp/expected"
"$circle" run "$example" right=5 left=2 >"$tmp/stdout"
diff "$tmp/expected" "$tmp/stdout"
printf 'turn=-3\n' >"$tmp/expected"
"$circle" run "$example" left=5 right=2 >"$tmp/stdout"
diff "$tmp/expected" "$tmp/stdout"

cat >"$tmp/invalid.ce" <<'EOF'
input left
input right
output first = left - right
output second = left - missing
EOF
expect_error check "$tmp/invalid.ce"
expect_error run "$tmp/invalid.ce" left=2 right=5
expect_error run "$example" right=5
expect_error run "$example" left=2 left=3 right=5
expect_error run "$example" left=2 right=hello

cat >"$tmp/outputs.ce" <<'EOF'
input left
input right
output first = left
output difference = right - left
EOF
printf 'first=1.5\ndifference=0.5\n' >"$tmp/expected"
"$circle" run "$tmp/outputs.ce" left=1.5 right=2 >"$tmp/stdout"
diff "$tmp/expected" "$tmp/stdout"
expect_error run "$tmp/outputs.ce" left=-1e308 right=1e308
