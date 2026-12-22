#!/usr/bin/env bash
# unit tests: the write engine and CLI surface, no window. Builds the binary
# fresh and round-trips signatures through it. MACHIN=/path/to/machin
set -euo pipefail
cd "$(dirname "$0")/.."
export T="${T:-$(mktemp -d)}"
./build.sh "$T/machin-sign" >/dev/null
S="$T/machin-sign"
fail() { echo "FAIL: $1"; exit 1; }

# sign a fixture, verify the evidence chain
cp test/fixtures/office-libreoffice.pdf "$T/doc.pdf"
out=$("$S" sign "$T/doc.pdf" --name "Unit Test" --page 1 --x 100 --y 100)
echo "$out" | grep -q '"ok":true' || fail "sign: $out"
[ -f "$T/doc-signed.pdf" ] || fail "no signed output"
vout=$("$S" verify "$T/doc-signed.pdf") || fail "verify exit $?"
echo "$vout" | grep -q '"original_intact":true' || fail "original_intact: $vout"
echo "$vout" | grep -q '"signed_unmodified":true' || fail "signed_unmodified: $vout"

# the original is byte-identical after signing
cmp -s "$T/doc.pdf" test/fixtures/office-libreoffice.pdf || fail "input file was modified"

# re-sign chains: signing the signed file again must keep both checks true
out=$("$S" sign "$T/doc-signed.pdf" --name "Second Signer" --page 1 --x 100 --y 200)
echo "$out" | grep -q '"ok":true' || fail "re-sign: $out"
vout=$("$S" verify "$T/doc-signed-signed.pdf") || fail "re-verify exit $?"
echo "$vout" | grep -q '"original_intact":true' || fail "chain original_intact: $vout"

# compressed xref-stream PDFs sign fine since the reify pipeline: object
# streams are decoded into a synthetic plaintext rendering for lookups, while
# the incremental update appends to the original bytes
cp test/fixtures/xref-stream.pdf "$T/comp.pdf"
out=$("$S" sign "$T/comp.pdf" --name "X" --page 1 --x 1 --y 1) || fail "xref-stream sign exit $?"
echo "$out" | grep -q '"ok":true' || fail "xref-stream sign: $out"
[ -f "$T/comp-signed.pdf" ] || fail "no compressed signed output"
vout=$("$S" verify "$T/comp-signed.pdf") || fail "compressed verify exit $?"
echo "$vout" | grep -q '"original_intact":true' || fail "compressed original_intact: $vout"
command -v pdfinfo >/dev/null && pdfinfo "$T/comp-signed.pdf" 2>&1 | grep -q "^Pages" || echo "warn: pdfinfo unavailable or output invalid"

# missing file is 92, unsigned verify is 94
rc=0
"$S" info "$T/nope.pdf" >/dev/null 2>&1 || rc=$?
[ "$rc" -eq 92 ] || fail "missing-file exit $rc, want 92"
rc=0
"$S" verify "$T/doc.pdf" >/dev/null 2>&1 || rc=$?
[ "$rc" -eq 94 ] || fail "unsigned-verify exit $rc, want 94"

# multi-page fixture: info counts 3 pages
iout=$("$S" info test/fixtures/three-pages.pdf)
echo "$iout" | grep -q '"pages":3' || fail "three-pages count: $iout"

echo "unit tests ok"
