#!/bin/sh
set -eu

tool=./build/bininspect
temporary=$(mktemp -d)
trap 'rm -rf "$temporary"' EXIT HUP INT TERM

"$tool" --help | grep -Fq 'Usage: bininspect'
"$tool" --version | grep -Fq 'bininspect '

printf 'ABAB' | "$tool" - > "$temporary/stdin"
grep -Fxq 'Size: 4 bytes' "$temporary/stdin"
grep -Fxq 'Signature: ASCII text' "$temporary/stdin"
grep -Fxq 'Distinct bytes: 2 / 256' "$temporary/stdin"
grep -Fxq 'Entropy: 1.000 bits/byte' "$temporary/stdin"

printf '123456789' | "$tool" --json - > "$temporary/json"
python3 -m json.tool "$temporary/json" > /dev/null
grep -Fq '"crc32": "0xcbf43926"' "$temporary/json"

printf '\0\0hello_world\0\0abc\0\0' > "$temporary/strings.bin"
"$tool" --strings 5 "$temporary/strings.bin" > "$temporary/strings.out"
grep -Fxq '0x00000002: hello_world' "$temporary/strings.out"
if grep -Fq 'abc' "$temporary/strings.out"; then
    echo 'Expected abc (len 3) to be filtered out' >&2
    exit 1
fi

printf '\211PNG\r\n\032\n' > "$temporary/header.png"
"$tool" "$temporary/header.png" > "$temporary/report"
grep -Fxq 'Signature: PNG' "$temporary/report"

: > "$temporary/empty"
"$tool" "$temporary/empty" > "$temporary/empty_report"
grep -Fxq 'Signature: empty' "$temporary/empty_report"
grep -Fxq 'Entropy: 0.000 bits/byte' "$temporary/empty_report"

if "$tool" "$temporary/missing" > /dev/null 2>&1; then
    echo 'Expected failure for missing file' >&2
    exit 1
fi

if "$tool" --unknown-flag - > /dev/null 2>&1; then
    echo 'Expected failure for unknown flag' >&2
    exit 1
fi

echo 'CLI integration checks passed.'
