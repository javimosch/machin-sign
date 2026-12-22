<p align="center"><img src="docs/icon.svg" width="112" alt="machin-sign — a signature squiggle in ink"></p>

# machin-sign

Local-first PDF signing, part of the Machin 365 suite. One binary, two faces:
a desktop app for people and an agent-first CLI for scripts.

**The file never leaves the computer. Signing is local. The original is never
overwritten.**

## Desktop app

Open a PDF, draw your signature once (or type it) and reuse it across
documents, place it on the page with the mouse, drag to adjust, save a signed
copy next to the original. Signatures are named profiles, so a family can
share one computer — switching signers is one click. An evidence file beside
the copy records the fingerprints of the original and the signed file, the
signer and the placement; the verify view checks both.

## CLI

```
machin-sign info file.pdf
machin-sign sign file.pdf --name "A. Signer" --page 1 --x 120 --y 140 [--w 170 --h 55] [--out out.pdf]
machin-sign verify file-signed.pdf
machin-sign feedback "message"
```

JSON on stdout, typed errors, semantic exit codes (80 unsupported, 92 not
found, 94 no evidence). Drawn signatures are captured in the desktop app;
the CLI signs typed signatures.

## Honest limits

- The preview renderer covers the common cases — compressed object/xref
  streams, embedded TrueType fonts (Type1 and CID/Type0), base-14 fonts
  via system fallbacks, jpeg/flate images, clip rectangles — but it is not
  a full PDF renderer. Known gaps: CIDToGIDMap streams, ICC color
  correction, patterns, transparency groups. Where it differs from a real
  renderer, the signed copy is still correct: signing never depends on the
  preview.
- A simple electronic signature proves intent and integrity, not identity.
  This is not a qualified (QES) signature.

## Install

Download the binary for your architecture from the
[latest release](https://github.com/javimosch/machin-sign/releases/latest),
or install it from the Machin 365 launcher, which verifies the checksum in
`catalog.json` and keeps the binary current.

## Build

```
ci/toolchain.sh /tmp/tc   # pinned machin compiler + machin-desktop
. /tmp/tc/env 2>/dev/null # or read its output: MACHIN=.. MDK_DESKTOP=..
./build.sh                # -> build/machin-sign
test/run.sh               # write-engine + CLI round-trip tests
ci/check-starts.sh build/machin-sign   # clean-container smoke, needs docker
```

`spike/` holds the original write-engine proof of concept; `test/fixtures/`
has the real-world PDFs the tests run against.
