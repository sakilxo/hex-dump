#!/bin/sh
# Tests for hex-dump. Compares against xxd when it is installed.
# Usage: BIN=./build/hex-dump sh tests/run_tests.sh

BIN=${BIN:-./build/hex-dump}
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
export LC_ALL=C

pass=0
fail=0

ok()  { pass=$((pass + 1)); printf 'ok   %s\n' "$1"; }
bad() { fail=$((fail + 1)); printf 'FAIL %s\n' "$1"; }

# ---- fixtures ---------------------------------------------------------
: > "$TMP/empty"
printf 'A' > "$TMP/one"
head -c 15   /dev/urandom > "$TMP/n15"
head -c 16   /dev/urandom > "$TMP/n16"
head -c 17   /dev/urandom > "$TMP/n17"
head -c 1000 /dev/urandom > "$TMP/n1000"
head -c 64   /dev/zero    > "$TMP/zeros"
i=0
while [ "$i" -lt 256 ]; do
    printf "\\$(printf '%03o' "$i")"
    i=$((i + 1))
done > "$TMP/all"

FILES="empty one n15 n16 n17 n1000 zeros all"

# ---- compare against xxd ---------------------------------------------
if command -v xxd >/dev/null 2>&1; then
    for f in $FILES; do
        "$BIN" -v "$TMP/$f" > "$TMP/mine"
        xxd "$TMP/$f" > "$TMP/ref"
        cmp -s "$TMP/mine" "$TMP/ref" && ok "matches xxd: $f" || bad "matches xxd: $f"
    done

    "$BIN" -v -n 37 "$TMP/n1000" > "$TMP/mine"
    xxd -l 37 "$TMP/n1000" > "$TMP/ref"
    cmp -s "$TMP/mine" "$TMP/ref" && ok "-n matches xxd -l" || bad "-n matches xxd -l"

    "$BIN" -v -s 100 -n 50 "$TMP/n1000" > "$TMP/mine"
    xxd -s 100 -l 50 "$TMP/n1000" > "$TMP/ref"
    cmp -s "$TMP/mine" "$TMP/ref" && ok "-s matches xxd -s" || bad "-s matches xxd -s"

    "$BIN" -v -c 8 "$TMP/n17" > "$TMP/mine"
    xxd -c 8 "$TMP/n17" > "$TMP/ref"
    cmp -s "$TMP/mine" "$TMP/ref" && ok "-c matches xxd -c" || bad "-c matches xxd -c"
else
    printf 'skip xxd comparisons (xxd not installed)\n'
fi

# ---- round trip -------------------------------------------------------
for f in $FILES; do
    "$BIN" -v "$TMP/$f" | "$BIN" -r > "$TMP/rt"
    cmp -s "$TMP/rt" "$TMP/$f" && ok "round trip: $f" || bad "round trip: $f"
done

# ---- stdin ------------------------------------------------------------
"$BIN" "$TMP/n1000" > "$TMP/a"
"$BIN" < "$TMP/n1000" > "$TMP/b"
cat "$TMP/n1000" | "$BIN" - > "$TMP/c"
if cmp -s "$TMP/a" "$TMP/b" && cmp -s "$TMP/a" "$TMP/c"; then
    ok "stdin matches file input"
else
    bad "stdin matches file input"
fi

# skipping must also work on a pipe, where seeking is impossible
"$BIN" -s 100 -n 50 "$TMP/n1000" > "$TMP/a"
cat "$TMP/n1000" | "$BIN" -s 100 -n 50 > "$TMP/b"
cmp -s "$TMP/a" "$TMP/b" && ok "-s works on a pipe" || bad "-s works on a pipe"

# ---- squeeze ----------------------------------------------------------
stars=$("$BIN" "$TMP/zeros" | grep -c '^\*$')
[ "$stars" -eq 1 ] && ok "repeated lines squeezed" || bad "repeated lines squeezed"

stars=$("$BIN" -v "$TMP/zeros" | grep -c '^\*$')
[ "$stars" -eq 0 ] && ok "-v disables squeeze" || bad "-v disables squeeze"

# ---- errors -----------------------------------------------------------
"$BIN" "$TMP/does-not-exist" >/dev/null 2>&1 && bad "missing file fails" || ok "missing file fails"
"$BIN" -c 0 "$TMP/one" >/dev/null 2>&1 && bad "-c 0 rejected" || ok "-c 0 rejected"
"$BIN" -n abc "$TMP/one" >/dev/null 2>&1 && bad "bad -n rejected" || ok "bad -n rejected"

printf '\n%d passed, %d failed\n' "$pass" "$fail"
[ "$fail" -eq 0 ]
