# machin-sign v0.1.0

First release. Local-first PDF signing: the file never leaves the computer,
signing is local, and the original is never overwritten.

**Desktop app.** Open a PDF, draw your signature once (or type it) and reuse it
across documents, place it on the page with the mouse, drag to adjust, save a
signed copy next to the original. An evidence file beside the copy records the
fingerprint of the original and of the signed file — the verify view (or
`machin-sign verify`) checks both.

**Same binary, agent-first CLI.** `info`, `sign`, `verify`, `feedback` — JSON
on stdout, typed errors, semantic exit codes. A script can countersign a PDF
with no display at all.

Honest limits, reported loudly rather than failed silently:

- PDFs with compressed object streams (xref streams) cannot be read yet —
  the app says so and points at the workaround instead of guessing.
- A simple electronic signature proves intent and integrity, not identity.
  This is not a qualified (QES) signature.

Runs on Ubuntu 22.04 and 24.04, amd64 and arm64 — every binary is started and
round-trip tested in clean containers before publishing.
