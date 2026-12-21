// ftshim.c — freetype bridge for the machin-sign renderer spike.
//
// Same discipline as machin-bkn's QuickJS bridge: plain scalar/pointer
// signatures only, no C structs crossing the boundary, so MFL needs no
// fragile struct-offset peeking. MFL owns compositing and positioning;
// this file owns exactly what freetype knows: faces, char mapping, glyph
// rasterization.
//
// Font data memory belongs to the caller: FT_New_Memory_Face does not copy,
// so the buffer must outlive the face (the spike leaks it deliberately).

#include <stdint.h>
#include <ft2build.h>
#include FT_FREETYPE_H

static FT_Library g_lib;
#define MS_FACES 16
static FT_Face g_faces[MS_FACES];
static int g_nfaces;

// load a font memory buffer -> face index, or -1
int64_t ms_face_new(const void* data, int64_t len) {
    if (!g_lib && FT_Init_FreeType(&g_lib)) return -1;
    if (g_nfaces >= MS_FACES) return -1;
    FT_Face f;
    if (FT_New_Memory_Face(g_lib, (const FT_Byte*)data, (FT_Long)len, 0, &f)) return -1;
    // subset fonts in the wild often carry a single non-Unicode cmap (e.g. a
    // Mac format-0 mapping content bytes straight onto glyphs). freetype only
    // auto-activates Unicode cmaps, so with nothing active FT_Get_Char_Index
    // returns 0 for everything — fall back to the first charmap the font has.
    if (!f->charmap && f->num_charmaps > 0) FT_Set_Charmap(f, f->charmaps[0]);
    g_faces[g_nfaces] = f;
    return g_nfaces++;
}

// does the font's cmap map this character code to a real glyph? -> glyph index (0 = missing)
int64_t ms_char_index(int64_t fi, int64_t code) {
    if (fi < 0 || fi >= g_nfaces) return 0;
    return (int64_t)FT_Get_Char_Index(g_faces[fi], (FT_ULong)code);
}

// rasterize one character at size64 (26.6 fixed-point pixel size).
// buf receives coverage bytes row-major, w*h, must be at least size*size bytes.
// metrics (int64[4]) receives: width, height, bearing_left, bearing_top (all pixels).
// returns 1 on success, 0 when the glyph is missing or the render failed.
int64_t ms_raster(int64_t fi, int64_t code, int64_t size64, uint8_t* buf, int64_t* metrics) {
    if (fi < 0 || fi >= g_nfaces) return 0;
    FT_Face f = g_faces[fi];
    if (FT_Set_Char_Size(f, 0, (FT_F26Dot6)size64, 72, 72)) return 0;
    FT_UInt gid = FT_Get_Char_Index(f, (FT_ULong)code);
    if (!gid) return 0;
    if (FT_Load_Glyph(f, gid, FT_LOAD_DEFAULT)) return 0;
    if (FT_Render_Glyph(f->glyph, FT_RENDER_MODE_NORMAL)) return 0;
    FT_GlyphSlot g = f->glyph;
    int w = (int)g->bitmap.width, h = (int)g->bitmap.rows;
    metrics[0] = w; metrics[1] = h;
    metrics[2] = g->bitmap_left; metrics[3] = g->bitmap_top;
    // pitch may differ from width (alignment); copy row by row
    for (int y = 0; y < h; y++) {
        const uint8_t* src = g->bitmap.buffer + (size_t)y * (size_t)(g->bitmap.pitch < 0 ? -g->bitmap.pitch : g->bitmap.pitch);
        for (int x = 0; x < w; x++) buf[(size_t)y * (size_t)w + (size_t)x] = src[x];
    }
    return 1;
}
