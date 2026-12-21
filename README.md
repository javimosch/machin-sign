# machin-sign

Local-first document signing, part of the Machin 365 suite. Early spike stage:
`spike/pdfsign.src` proves a machin program can stamp a vector signature overlay
onto a real PDF page as an incremental update (original bytes untouched).

```
machin build spike/pdfsign.mfl -o pdfsign
./pdfsign in.pdf out.pdf page x y     # page is 1-based, x/y in PDF points from bottom-left
```

Scope cuts, reported loudly when hit: classic xref tables only, no object
streams. See the machin-365 epic `machin-365-mwi` for the product decisions.
