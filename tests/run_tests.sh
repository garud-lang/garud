#!/bin/sh
# Usage: run_tests.sh <path-to-garud>
# A case is cases/NAME.grd. If its first line is `// error: E0xxx` the run must fail with
# that code on stderr; otherwise it must exit 0 and print exactly cases/NAME.out
# (stdin comes from cases/NAME.in when present, else /dev/null).
GARUD=${1:-./garud}
DIR=$(dirname "$0")/cases
pass=0; fail=0
for f in "$DIR"/*.grd; do
    name=$(basename "$f" .grd)
    in="$DIR/$name.in"; [ -f "$in" ] || in=/dev/null
    want=$(head -n1 "$f" | sed -n 's|^// error: \(E[0-9]*\).*|\1|p')
    out=$("$GARUD" "$f" <"$in" 2>/tmp/garud_err.$$); status=$?
    if [ -n "$want" ]; then
        if [ $status -ne 0 ] && grep -q "\[$want\]" /tmp/garud_err.$$; then pass=$((pass+1))
        else fail=$((fail+1)); echo "FAIL $name: expected $want (status $status)"; head -5 /tmp/garud_err.$$; fi
    else
        if [ $status -eq 0 ] && [ "$out" = "$(cat "$DIR/$name.out")" ]; then pass=$((pass+1))
        else fail=$((fail+1)); echo "FAIL $name (status $status)"; head -5 /tmp/garud_err.$$; fi
    fi
done
rm -f /tmp/garud_err.$$

# Color: --color always adds escape sequences, never and non-terminal auto output stay plain,
# and the colored text is the plain text plus escape sequences only.
case_file="$DIR/E0401_immut.grd"
esc=$(printf '\033')
plain=$("$GARUD" --color never "$case_file" 2>&1 >/dev/null)
auto=$("$GARUD" "$case_file" 2>&1 >/dev/null)
colored=$("$GARUD" --color always "$case_file" 2>&1 >/dev/null)
stripped=$(printf '%s\n' "$colored" | sed "s/${esc}\[[0-9;]*m//g")
if [ "$plain" = "$auto" ] && ! printf '%s' "$plain" | grep -q "$esc"; then pass=$((pass+1)); else fail=$((fail+1)); echo "FAIL color: plain output"; fi
if printf '%s' "$colored" | grep -q "$esc"; then pass=$((pass+1)); else fail=$((fail+1)); echo "FAIL color: --color always"; fi
if [ "$stripped" = "$plain" ]; then pass=$((pass+1)); else fail=$((fail+1)); echo "FAIL color: layout changed by color"; fi
if "$GARUD" --color sometimes "$case_file" >/dev/null 2>&1; then fail=$((fail+1)); echo "FAIL color: bad value accepted"; else pass=$((pass+1)); fi

echo "passed $pass, failed $fail"
[ $fail -eq 0 ]
