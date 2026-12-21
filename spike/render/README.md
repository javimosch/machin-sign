# render spike — pure-machin PDF rendering

`pdfrend file.pdf out.ppm [page] [scale]` renders one PDF page to a PPM:
full parse (xref chain, object graph, stream inflation), font pipeline
(embedded subset TrueType -> freetype via ftshim.c), content-stream
interpretation (text state machine), compositing to RGBA, PPM out.

Verified 2026-12-21 against test/fixtures/office-libreoffice.pdf page 1:
215/215 glyphs rendered, output visually indistinguishable from pdftoppm
at pixel level (remaining diff is AA-edge variance between freetype and
pdfium rasterizers).

## findings that shaped it

- LibreOffice subset fonts carry a Mac format-0 cmap mapping content byte N
  straight to glyph N — freetype resolves them with no /Encoding or
  /ToUnicode parsing. BUT freetype only auto-activates Unicode cmaps: the
  shim must FT_Set_Charmap(face, charmaps[0]) when none is active, or every
  glyph comes back missing.
- /ToUnicode is for extraction, not rendering.
- FT_New_Memory_Face does not copy the font buffer — the allocation must
  outlive the face (the spike leaks it deliberately).
- advances come from the PDF /Widths array per spec, not freetype metrics.

## not yet implemented (counted and logged per run)

vector path ops (m/l/c/re/f/S — the scanline fill), clipping (W/n),
cm/CTM transforms, TJ arrays, images, colorspaces beyond rg/g.
Corpus page 1 uses none of them visibly (its one clip rect is page-sized),
so the verification above stands for text — a graphics-rich fixture is the
next test vector.

## build

gcc -c ftshim.c && ar rcs libftshim.a ftshim.o
machin build pdfrend.mfl -o pdfrend   # cflags in the extern carry the abs path
