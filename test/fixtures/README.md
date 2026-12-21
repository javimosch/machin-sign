# Fixtures

- `office-libreoffice.pdf` — real office PDF exported by LibreOffice Writer (classic xref, no object streams). Source: a markdown contract stub.
- `three-pages.pdf` — hand-built minimal 3-page classic PDF (python generator inline in spike history); deliberately bare /Resources.

Neither contains private data. Rules for what must survive: original bytes byte-identical in the output prefix (incremental update), text layer intact (pdftotext), renders in poppler and pdfium.
