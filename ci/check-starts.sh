#!/usr/bin/env bash
# check-starts.sh <binary> — the app must open its window and stay up on every
# Ubuntu we support, using only that system's own libraries. The CLI must
# round-trip a real signature in shell with no display at all.
set -euo pipefail
bin="$(readlink -f "${1:?usage: check-starts.sh <binary>}")"
fixture="$(readlink -f "$(dirname "$0")/../test/fixtures/office-libreoffice.pdf")"
for image in ubuntu:22.04 ubuntu:24.04; do
    echo "== $image"
    docker run --rm -v "$bin:/app:ro" -v "$fixture:/fixture.pdf:ro" "$image" bash -c '
        { apt-get update -qq && DEBIAN_FRONTEND=noninteractive apt-get install -y -qq \
            libfreetype6 libharfbuzz0b libgl1 libgl1-mesa-dri libssl3 zlib1g \
            fonts-dejavu-core xvfb xauth; } >/dev/null 2>&1 || exit 90
        mkdir /tmp/home
        code=0
        HOME=/tmp/home timeout 10 xvfb-run -a /app >/tmp/out 2>&1 || code=$?
        cat /tmp/out
        # "ready" is printed after the first frame; 124 = still running when stopped
        grep -qx ready /tmp/out && [ "$code" -eq 124 ] || { echo "exit $code"; exit 1; }
        # the CLI surface must answer with no display at all — and round-trip
        # a real signature: sign the fixture, verify the evidence chain
        vout=$(HOME=/tmp/home /app version) || { echo "cli version exit $?"; exit 1; }
        echo "$vout" | grep -q "\"ok\":true" || { echo "cli version bad: $vout"; exit 1; }
        cp /fixture.pdf /tmp/home/doc.pdf
        sout=$(HOME=/tmp/home /app sign /tmp/home/doc.pdf --name "CI Smoke" --page 1 --x 100 --y 100) \
            || { echo "cli sign exit $?"; exit 1; }
        echo "$sout" | grep -q "\"ok\":true" || { echo "cli sign bad: $sout"; exit 1; }
        ls /tmp/home/doc-signed.pdf >/dev/null || { echo "no signed output"; exit 1; }
        vout=$(HOME=/tmp/home /app verify /tmp/home/doc-signed.pdf) || { echo "cli verify exit $?"; exit 1; }
        echo "$vout" | grep -q "\"original_intact\":true" || { echo "verify chain bad: $vout"; exit 1; }
        echo "$vout" | grep -q "\"signed_unmodified\":true" || { echo "verify chain bad: $vout"; exit 1; }
        # semantic exit codes: missing file 92, unsigned verify 94
        HOME=/tmp/home /app info /tmp/home/missing.pdf 2>/dev/null; rc=$?
        [ "$rc" -eq 92 ] || { echo "cli missing-file exit $rc, want 92"; exit 1; }
        HOME=/tmp/home /app verify /tmp/home/doc.pdf 2>/dev/null; rc=$?
        [ "$rc" -eq 94 ] || { echo "cli unsigned-verify exit $rc, want 94"; exit 1; }
        echo "cli smoke ok"
    ' || { echo "::error::the app did not start on $image (90: the check could not be set up)"; exit 1; }
done
