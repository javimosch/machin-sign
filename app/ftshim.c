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
    metrics[4] = (int64_t)g->advance.x;
    // pitch may differ from width (alignment); copy row by row
    for (int y = 0; y < h; y++) {
        const uint8_t* src = g->bitmap.buffer + (size_t)y * (size_t)(g->bitmap.pitch < 0 ? -g->bitmap.pitch : g->bitmap.pitch);
        for (int x = 0; x < w; x++) buf[(size_t)y * (size_t)w + (size_t)x] = src[x];
    }
    return 1;
}

/* ---- sha256, binary-safe, public-domain style implementation ---- */
#include <stdint.h>
#include <string.h>

typedef struct { uint32_t h[8]; uint64_t len; uint8_t buf[64]; int nbuf; } shactx;

static uint32_t ror32(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

static void sha_block(shactx *c, const uint8_t *p) {
    static const uint32_t K[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
        0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
        0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
        0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
        0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };
    uint32_t w[64];
    for (int i = 0; i < 16; i++)
        w[i] = (uint32_t)p[i*4]<<24 | (uint32_t)p[i*4+1]<<16 | (uint32_t)p[i*4+2]<<8 | p[i*4+3];
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = ror32(w[i-15],7) ^ ror32(w[i-15],18) ^ (w[i-15] >> 3);
        uint32_t s1 = ror32(w[i-2],17) ^ ror32(w[i-2],19) ^ (w[i-2] >> 10);
        w[i] = w[i-16] + s0 + w[i-7] + s1;
    }
    uint32_t a=c->h[0],b=c->h[1],cc=c->h[2],d=c->h[3],e=c->h[4],f=c->h[5],g=c->h[6],hh=c->h[7];
    for (int i = 0; i < 64; i++) {
        uint32_t S1 = ror32(e,6) ^ ror32(e,11) ^ ror32(e,25);
        uint32_t ch = (e & f) ^ (~e & g);
        uint32_t t1 = hh + S1 + ch + K[i] + w[i];
        uint32_t S0 = ror32(a,2) ^ ror32(a,13) ^ ror32(a,22);
        uint32_t maj = (a & b) ^ (a & cc) ^ (b & cc);
        uint32_t t2 = S0 + maj;
        hh=g; g=f; f=e; e=d+t1; d=cc; cc=b; b=a; a=t1+t2;
    }
    c->h[0]+=a; c->h[1]+=b; c->h[2]+=cc; c->h[3]+=d; c->h[4]+=e; c->h[5]+=f; c->h[6]+=g; c->h[7]+=hh;
}

/* one-shot: hash len bytes at data, write 32 raw digest bytes to out */
void ms_sha256(const void *data, int len, void *out) {
    shactx c;
    c.h[0]=0x6a09e667; c.h[1]=0xbb67ae85; c.h[2]=0x3c6ef372; c.h[3]=0xa54ff53a;
    c.h[4]=0x510e527f; c.h[5]=0x9b05688c; c.h[6]=0x1f83d9ab; c.h[7]=0x5be0cd19;
    c.len = 0; c.nbuf = 0;
    const uint8_t *p = data;
    int n = len;
    while (n > 0) {
        int take = 64 - c.nbuf; if (take > n) take = n;
        memcpy(c.buf + c.nbuf, p, take);
        c.nbuf += take; p += take; n -= take; c.len += take;
        if (c.nbuf == 64) { sha_block(&c, c.buf); c.nbuf = 0; }
    }
    uint64_t bits = c.len * 8;
    uint8_t pad = 0x80;
    
    /* finalize inline: append pad, zeros, length */
    c.buf[c.nbuf++] = pad;
    if (c.nbuf > 56) { while (c.nbuf < 64) c.buf[c.nbuf++] = 0; sha_block(&c, c.buf); c.nbuf = 0; }
    while (c.nbuf < 56) c.buf[c.nbuf++] = 0;
    for (int i = 7; i >= 0; i--) c.buf[c.nbuf++] = (uint8_t)(bits >> (i * 8));
    sha_block(&c, c.buf);
    uint8_t *o = out;
    for (int i = 0; i < 8; i++) {
        o[i*4] = (uint8_t)(c.h[i] >> 24); o[i*4+1] = (uint8_t)(c.h[i] >> 16);
        o[i*4+2] = (uint8_t)(c.h[i] >> 8); o[i*4+3] = (uint8_t)c.h[i];
    }
}


// glyph index for a glyph name (Type1 difference encodings) — 0 when missing.
// name is a NUL-terminated ascii string in a caller-owned buffer.
int64_t ms_name_index(int64_t fi, const void* name) {
    if (fi < 0 || fi >= g_nfaces) return 0;
    return (int64_t)FT_Get_Name_Index(g_faces[fi], (const FT_String*)name);
}

// rasterize one glyph BY INDEX at size64 — same contract as ms_raster but
// skips the charmap, for fonts whose encoding is a PDF difference table.
int64_t ms_raster_gid(int64_t fi, int64_t gid, int64_t size64, uint8_t* buf, int64_t* metrics) {
    if (fi < 0 || fi >= g_nfaces) return 0;
    FT_Face f = g_faces[fi];
    if (FT_Set_Char_Size(f, 0, (FT_F26Dot6)size64, 72, 72)) return 0;
    if (!gid) return 0;
    if (FT_Load_Glyph(f, (FT_UInt)gid, FT_LOAD_DEFAULT)) return 0;
    if (FT_Render_Glyph(f->glyph, FT_RENDER_MODE_NORMAL)) return 0;
    FT_GlyphSlot g = f->glyph;
    int w = (int)g->bitmap.width, h = (int)g->bitmap.rows;
    metrics[0] = w; metrics[1] = h;
    metrics[2] = g->bitmap_left; metrics[3] = g->bitmap_top;
    metrics[4] = (int64_t)g->advance.x;
    for (int y = 0; y < h; y++) {
        const uint8_t* src = g->bitmap.buffer + (size_t)y * (size_t)(g->bitmap.pitch < 0 ? -g->bitmap.pitch : g->bitmap.pitch);
        if (w * h <= 0) break;
        memcpy(buf + (size_t)y * (size_t)w, src, (size_t)w);
    }
    return 1;
}

// ---- image decoding (stb_image, vendored) ----
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_PSD
#define STBI_NO_TGA
#define STBI_NO_HDR
#define STBI_NO_PIC
#define STBI_NO_PNM
#include "stb_image.h"

// decode a compressed image buffer (jpeg/png) to 8-bit RGBA.
// wh (int64[2]) receives width, height. returns malloc'd rgba pixels
// (w*h*4 bytes, caller frees) or NULL when the data is not a decodable image.
void* ms_img_decode(const void* data, int64_t len, int64_t* wh) {
    int w = 0, h = 0, n = 0;
    unsigned char* px = stbi_load_from_memory((const stbi_uc*)data, (int)len, &w, &h, &n, 4);
    if (!px) return 0;
    wh[0] = w; wh[1] = h;
    return px;
}

// free a buffer returned by ms_img_decode
void ms_img_free(void* p) { if (p) stbi_image_free(p); }
