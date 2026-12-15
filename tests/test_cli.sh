#!/bin/sh
set -eu

cli=${1:?northstar CLI path required}
fixture=${2:?fixture writer path required}
tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/northstar-cli.XXXXXX")
trap 'rm -rf "$tmpdir"' EXIT HUP INT TERM
a="$tmpdir/marker-a"
b="$tmpdir/marker-b"

expect_status() {
    expected=$1
    shift
    set +e
    "$@" >"$tmpdir/out" 2>"$tmpdir/err"
    actual=$?
    set -e
    if [ "$actual" -ne "$expected" ]; then
        echo "FAIL: expected exit $expected, got $actual: $*" >&2
        cat "$tmpdir/out" "$tmpdir/err" >&2
        exit 1
    fi
}

"$fixture" "$a" stable
expect_status 0 "$cli" status "$a" "$b"
expect_status 0 "$cli" rollback --check "$a" "$b"

"$fixture" "$b" pending
expect_status 10 "$cli" status "$a" "$b"
expect_status 10 "$cli" rollback --check "$a" "$b"
expect_status 10 "$cli" status --json "$a" "$b"

expect_status 20 "$cli" status "$tmpdir/missing-a" "$tmpdir/missing-b"
expect_status 2 "$cli"
expect_status 2 "$cli" status "$a"
echo "test_cli: all exit-code assertions passed"
