#include <SDL3/SDL.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_MULTIPLE_MASTERS_H
#include <png.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <unistd.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif

// Event kinds returned to Blood
#define BL_EV_NONE        0
#define BL_EV_QUIT        1
#define BL_EV_RESIZE      2
#define BL_EV_MOUSE_MOVE  3
#define BL_EV_MOUSE_DOWN  4
#define BL_EV_MOUSE_UP    5
#define BL_EV_MOUSE_LEAVE      6
#define BL_EV_KEY_DOWN         7
#define BL_EV_MOUSE_RIGHT_DOWN 8
#define BL_EV_MOUSE_WHEEL      9

// Key codes returned to Blood
#define BL_KEY_NONE   0
#define BL_KEY_SPACE  1
#define BL_KEY_LEFT   2
#define BL_KEY_RIGHT  3
#define BL_KEY_ESCAPE 4
#define BL_KEY_F      5

// Cursor kinds
#define BL_CUR_DEFAULT 0
#define BL_CUR_POINTER 1
#define BL_CUR_EW      2

// Font face slots
#define BL_FACE_TITLE 0
#define BL_FACE_MONO  1
#define BL_FACE_CAP   8 // the rest hold fallback fonts

typedef struct {
    SDL_Window   *win;
    SDL_Renderer *ren;
    SDL_Texture  *tex;
    int           tex_w;
    int           tex_h;
    SDL_Cursor   *cur_default;
    SDL_Cursor   *cur_pointer;
    SDL_Cursor   *cur_ew;
    int           cur_kind;
    bool          fullscreen;
    bool          sdl_inited;
} BlWindow;

static BlWindow g_win = {0};

// FreeType glyph cache
#define GLYPH_CACHE_CAP 1024

typedef struct {
    uint64_t key; // (face << 40) | (size_q << 24) | codepoint
    int      w;
    int      h;
    int      left;
    int      top;
    float    advance;
    uint8_t *alpha;
    bool     used;
} BlGlyph;

typedef struct {
    FT_Library ft;
    FT_Face    faces[BL_FACE_CAP];
    bool       loaded[BL_FACE_CAP];
    int        cur_size_q[BL_FACE_CAP];
    BlGlyph    cache[GLYPH_CACHE_CAP];
    bool       inited;
} BlFonts;

static BlFonts g_fonts = {0};

static void copy_cstr(char *dst, size_t dst_cap, const uint8_t *src, size_t len) {
    if (!dst || dst_cap == 0) return;
    size_t n = len < dst_cap - 1 ? len : dst_cap - 1;
    if (src && n > 0) memcpy(dst, src, n);
    dst[n] = '\0';
}

static uint32_t decode_utf8(const uint8_t *s, size_t len, size_t *pos) {
    size_t i = *pos;
    if (i >= len) return 0;
    uint8_t c = s[i];
    if (c < 0x80) {
        *pos = i + 1;
        return c;
    } else if ((c & 0xE0) == 0xC0 && i + 1 < len) {
        *pos = i + 2;
        return ((uint32_t)(c & 0x1F) << 6) | (uint32_t)(s[i + 1] & 0x3F);
    } else if ((c & 0xF0) == 0xE0 && i + 2 < len) {
        *pos = i + 3;
        return ((uint32_t)(c & 0x0F) << 12) | ((uint32_t)(s[i + 1] & 0x3F) << 6) | (uint32_t)(s[i + 2] & 0x3F);
    } else if ((c & 0xF8) == 0xF0 && i + 3 < len) {
        *pos = i + 4;
        return ((uint32_t)(c & 0x07) << 18) | ((uint32_t)(s[i + 1] & 0x3F) << 12) |
               ((uint32_t)(s[i + 2] & 0x3F) << 6) | (uint32_t)(s[i + 3] & 0x3F);
    }
    *pos = i + 1;
    return '?';
}

// Characters that only join, direct, or restyle their neighbors.
static bool is_invisible(uint32_t cp) {
    return (cp >= 0x200B && cp <= 0x200F) || (cp >= 0xFE00 && cp <= 0xFE0F) || (cp >= 0xE0000 && cp <= 0xE007F);
}

static bool is_emoji(uint32_t cp) {
    return (cp >= 0x1F000 && cp <= 0x1FAFF) || (cp >= 0x2300 && cp <= 0x23FF) || (cp >= 0x2600 && cp <= 0x27BF) ||
           (cp >= 0x2B00 && cp <= 0x2BFF) || cp == 0x20E3;
}

static const BlGlyph *get_glyph(int face_id, float size_px, uint32_t cp) {
    if (!g_fonts.inited || face_id < 0 || face_id > 1 || !g_fonts.loaded[face_id]) return NULL;
    if (is_invisible(cp)) return NULL;
    int size_q = (int)lroundf(size_px * 4.0f);
    if (size_q < 4) size_q = 4;
    if (size_q > 4096) size_q = 4096;

    uint64_t key = ((uint64_t)face_id << 40) | ((uint64_t)(uint32_t)size_q << 24) | (uint64_t)(cp & 0xFFFFFFu);
    uint64_t hash = (key ^ (key >> 30)) * 0xbf58476d1ce4e5b9ULL;
    uint32_t slot = (uint32_t)(hash & (GLYPH_CACHE_CAP - 1));
    for (uint32_t probe = 0; probe < 16; probe++) {
        uint32_t idx = (slot + probe) & (GLYPH_CACHE_CAP - 1);
        if (g_fonts.cache[idx].used && g_fonts.cache[idx].key == key) {
            return &g_fonts.cache[idx];
        }
        if (!g_fonts.cache[idx].used) {
            slot = idx;
            break;
        }
    }

    int src = face_id;
    FT_UInt gid = FT_Get_Char_Index(g_fonts.faces[src], cp);
    for (int i = BL_FACE_MONO + 1; gid == 0 && i < BL_FACE_CAP && g_fonts.loaded[i]; i++) {
        gid = FT_Get_Char_Index(g_fonts.faces[i], cp);
        if (gid != 0) src = i;
    }
    if (gid == 0) {
        if (is_emoji(cp)) return NULL;
        gid = FT_Get_Char_Index(g_fonts.faces[src], 0xFFFD);
    }

    FT_Face face = g_fonts.faces[src];
    if (g_fonts.cur_size_q[src] != size_q) {
        FT_F26Dot6 sz = (FT_F26Dot6)lround((double)size_q * 16.0); // (size_q/4)*64
        FT_Set_Char_Size(face, 0, sz, 72, 72);
        g_fonts.cur_size_q[src] = size_q;
    }
    if (FT_Load_Glyph(face, gid, FT_LOAD_RENDER | FT_LOAD_TARGET_NORMAL) != 0) {
        return NULL;
    }

    BlGlyph *g = &g_fonts.cache[slot];
    if (g->used && g->alpha) {
        free(g->alpha);
        g->alpha = NULL;
    }

    FT_GlyphSlot gs = face->glyph;
    int bw = (int)gs->bitmap.width;
    int bh = (int)gs->bitmap.rows;
    g->key = key;
    g->w = bw;
    g->h = bh;
    g->left = gs->bitmap_left;
    g->top = gs->bitmap_top;
    g->advance = (float)gs->advance.x / 64.0f;
    g->used = true;
    if (bw > 0 && bh > 0) {
        g->alpha = (uint8_t *)malloc((size_t)bw * (size_t)bh);
        if (g->alpha) {
            for (int row = 0; row < bh; row++) {
                memcpy(g->alpha + (size_t)row * (size_t)bw,
                       gs->bitmap.buffer + (size_t)row * (size_t)gs->bitmap.pitch,
                       (size_t)bw);
            }
        }
    }
    return g;
}

int32_t bloodline_font_init(const uint8_t *anton_path, size_t anton_len,
                            const uint8_t *mono_path, size_t mono_len) {
    if (g_fonts.inited) return 1;
    if (FT_Init_FreeType(&g_fonts.ft) != 0) return 0;

    char p0[1024], p1[1024];
    copy_cstr(p0, sizeof(p0), anton_path, anton_len);
    copy_cstr(p1, sizeof(p1), mono_path, mono_len);

    if (FT_New_Face(g_fonts.ft, p0, 0, &g_fonts.faces[0]) == 0) {
        g_fonts.loaded[0] = true;
    }
    if (FT_New_Face(g_fonts.ft, p1, 0, &g_fonts.faces[1]) == 0) {
        g_fonts.loaded[1] = true;
    }
    g_fonts.cur_size_q[0] = -1;
    g_fonts.cur_size_q[1] = -1;
    g_fonts.inited = true;
    return (g_fonts.loaded[0] && g_fonts.loaded[1]) ? 1 : 0;
}

// Adds a font for characters the bundled fonts lack. Ignores a font that is not installed or cannot scale.
void bloodline_font_add_fallback(const uint8_t *path, size_t len) {
    char cpath[1024];
    copy_cstr(cpath, sizeof(cpath), path, len);
    int slot = BL_FACE_MONO + 1;
    while (slot < BL_FACE_CAP && g_fonts.loaded[slot]) slot++;
    FT_Face face;
    if (!g_fonts.inited || slot == BL_FACE_CAP || FT_New_Face(g_fonts.ft, cpath, 0, &face) != 0) return;
    if (!FT_IS_SCALABLE(face)) {
        FT_Done_Face(face);
        return;
    }
    if (FT_HAS_MULTIPLE_MASTERS(face)) {
        FT_Fixed regular = 400 << 16; // a variable font can open at its thinnest weight
        FT_Set_Var_Design_Coordinates(face, 1, &regular);
    }
    g_fonts.faces[slot] = face;
    g_fonts.cur_size_q[slot] = -1;
    g_fonts.loaded[slot] = true;
}

void bloodline_font_shutdown(void) {
    if (!g_fonts.inited) return;
    for (int i = 0; i < GLYPH_CACHE_CAP; i++) {
        if (g_fonts.cache[i].alpha) {
            free(g_fonts.cache[i].alpha);
            g_fonts.cache[i].alpha = NULL;
        }
        g_fonts.cache[i].used = false;
    }
    for (int i = 0; i < BL_FACE_CAP; i++) {
        if (g_fonts.loaded[i]) {
            FT_Done_Face(g_fonts.faces[i]);
            g_fonts.loaded[i] = false;
        }
    }
    FT_Done_FreeType(g_fonts.ft);
    g_fonts.inited = false;
}

double bloodline_font_measure(int32_t face_id, double size_px, double letter_spacing,
                              const uint8_t *text, size_t len) {
    if (!g_fonts.inited || face_id < 0 || face_id > 1 || !g_fonts.loaded[face_id]) return 0.0;
    double pen = 0.0;
    size_t pos = 0;
    int count = 0;
    while (pos < len) {
        uint32_t cp = decode_utf8(text, len, &pos);
        const BlGlyph *g = get_glyph(face_id, (float)size_px, cp);
        if (g) {
            if (count > 0) pen += letter_spacing;
            pen += (double)g->advance;
            count++;
        }
    }
    return pen;
}

// Draws UTF-8 text into RGBA8 buffer. align: 0=left, 1=center, 2=right.
// y_mode: 0=top (approx ascender), 1=middle (cap-height centered), 2=baseline.
void bloodline_font_draw(uint8_t *rgba, size_t rgba_len, int32_t bw, int32_t bh,
                         int32_t face_id, double size_px, double letter_spacing,
                         double x, double y, int32_t align, int32_t y_mode,
                         int32_t cr, int32_t cg, int32_t cb, int32_t ca,
                         const uint8_t *text, size_t len) {
    if (!rgba || bw <= 0 || bh <= 0 || !g_fonts.inited || face_id < 0 || face_id > 1 || !g_fonts.loaded[face_id]) return;
    if ((size_t)bw * (size_t)bh * 4u > rgba_len) return;

    double total_w = (align != 0) ? bloodline_font_measure(face_id, size_px, letter_spacing, text, len) : 0.0;
    double pen_x = x;
    if (align == 1) pen_x -= total_w * 0.5;
    else if (align == 2) pen_x -= total_w;

    // Fetch cap/ascender metrics via 'H' glyph
    const BlGlyph *cap_g = get_glyph(face_id, (float)size_px, 'H');
    double cap_h = cap_g ? (double)cap_g->top : size_px * 0.72;
    double base_y = y;
    if (y_mode == 0) {
        base_y = y + cap_h;
    } else if (y_mode == 1) {
        base_y = y + cap_h * 0.5;
    }

    size_t pos = 0;
    int count = 0;
    float alpha_scale = (float)ca / 255.0f;

    while (pos < len) {
        uint32_t cp = decode_utf8(text, len, &pos);
        const BlGlyph *g = get_glyph(face_id, (float)size_px, cp);
        if (!g) continue;
        if (count > 0) pen_x += letter_spacing;
        count++;

        if (g->alpha && g->w > 0 && g->h > 0) {
            int gx0 = (int)lround(pen_x) + g->left;
            int gy0 = (int)lround(base_y) - g->top;
            for (int row = 0; row < g->h; row++) {
                int py = gy0 + row;
                if (py < 0 || py >= bh) continue;
                const uint8_t *src_row = g->alpha + (size_t)row * (size_t)g->w;
                uint8_t *dst_row = rgba + ((size_t)py * (size_t)bw) * 4u;
                for (int col = 0; col < g->w; col++) {
                    int px = gx0 + col;
                    if (px < 0 || px >= bw) continue;
                    uint8_t ga = src_row[col];
                    if (ga == 0) continue;
                    float a = ((float)ga / 255.0f) * alpha_scale;
                    float inv = 1.0f - a;
                    uint8_t *d = dst_row + (size_t)px * 4u;
                    d[0] = (uint8_t)(cr * a + d[0] * inv + 0.5f);
                    d[1] = (uint8_t)(cg * a + d[1] * inv + 0.5f);
                    d[2] = (uint8_t)(cb * a + d[2] * inv + 0.5f);
                    d[3] = 255;
                }
            }
        }
        pen_x += (double)g->advance;
    }
}

int32_t bloodline_write_png(const uint8_t *path, size_t path_len,
                            const uint8_t *rgba, size_t rgba_len,
                            int32_t w, int32_t h) {
    if (!path || !rgba || w <= 0 || h <= 0) return 0;
    if ((size_t)w * (size_t)h * 4u > rgba_len) return 0;
    char cpath[1024];
    copy_cstr(cpath, sizeof(cpath), path, path_len);

    FILE *fp = fopen(cpath, "wb");
    if (!fp) return 0;

    png_structp png_ptr = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (!png_ptr) { fclose(fp); return 0; }
    png_infop info_ptr = png_create_info_struct(png_ptr);
    if (!info_ptr) { png_destroy_write_struct(&png_ptr, NULL); fclose(fp); return 0; }
    if (setjmp(png_jmpbuf(png_ptr))) {
        png_destroy_write_struct(&png_ptr, &info_ptr);
        fclose(fp);
        return 0;
    }
    png_init_io(png_ptr, fp);
    png_set_IHDR(png_ptr, info_ptr, (png_uint_32)w, (png_uint_32)h, 8,
                 PNG_COLOR_TYPE_RGB, PNG_INTERLACE_NONE,
                 PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT);
    png_write_info(png_ptr, info_ptr);

    uint8_t *row_rgb = (uint8_t *)malloc((size_t)w * 3u);
    if (!row_rgb) {
        png_destroy_write_struct(&png_ptr, &info_ptr);
        fclose(fp);
        return 0;
    }
    for (int y = 0; y < h; y++) {
        const uint8_t *src = rgba + (size_t)y * (size_t)w * 4u;
        for (int x = 0; x < w; x++) {
            row_rgb[x * 3 + 0] = src[x * 4 + 0];
            row_rgb[x * 3 + 1] = src[x * 4 + 1];
            row_rgb[x * 3 + 2] = src[x * 4 + 2];
        }
        png_write_row(png_ptr, row_rgb);
    }
    free(row_rgb);
    png_write_end(png_ptr, NULL);
    png_destroy_write_struct(&png_ptr, &info_ptr);
    fclose(fp);
    return 1;
}

int32_t bloodline_win_open(int32_t w, int32_t h, const uint8_t *title, size_t title_len) {
    if (!g_win.sdl_inited) {
        if (!SDL_Init(SDL_INIT_VIDEO)) return 0;
        g_win.sdl_inited = true;
    }
    char ctitle[256];
    copy_cstr(ctitle, sizeof(ctitle), title, title_len);

    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    g_win.win = SDL_CreateWindow(ctitle, w, h, flags);
    if (!g_win.win) return 0;
    SDL_SetWindowMinimumSize(g_win.win, 360, 420);

    g_win.ren = SDL_CreateRenderer(g_win.win, NULL);
    if (!g_win.ren) {
        SDL_DestroyWindow(g_win.win);
        g_win.win = NULL;
        return 0;
    }
    SDL_SetRenderVSync(g_win.ren, 1);
    g_win.cur_default = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_DEFAULT);
    g_win.cur_pointer = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_POINTER);
    g_win.cur_ew = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_EW_RESIZE);
    g_win.cur_kind = BL_CUR_DEFAULT;
    g_win.fullscreen = false;
    return 1;
}

void bloodline_win_close(void) {
    if (g_win.tex) { SDL_DestroyTexture(g_win.tex); g_win.tex = NULL; }
    if (g_win.cur_default) { SDL_DestroyCursor(g_win.cur_default); g_win.cur_default = NULL; }
    if (g_win.cur_pointer) { SDL_DestroyCursor(g_win.cur_pointer); g_win.cur_pointer = NULL; }
    if (g_win.cur_ew) { SDL_DestroyCursor(g_win.cur_ew); g_win.cur_ew = NULL; }
    if (g_win.ren) { SDL_DestroyRenderer(g_win.ren); g_win.ren = NULL; }
    if (g_win.win) { SDL_DestroyWindow(g_win.win); g_win.win = NULL; }
    if (g_win.sdl_inited) { SDL_Quit(); g_win.sdl_inited = false; }
}

void bloodline_win_size(int32_t *out_wh, size_t out_len) {
    if (!out_wh || out_len < 2 || !g_win.win) return;
    int w = 0, h = 0;
    SDL_GetWindowSize(g_win.win, &w, &h);
    out_wh[0] = (int32_t)w;
    out_wh[1] = (int32_t)h;
}

double bloodline_win_scale(void) {
    if (!g_win.win) return 1.0;
    float s = SDL_GetWindowDisplayScale(g_win.win);
    if (s < 1.0f) s = 1.0f;
    if (s > 2.5f) s = 2.5f;
    return (double)s;
}

void bloodline_win_set_cursor(int32_t kind) {
    if (!g_win.win || g_win.cur_kind == kind) return;
    g_win.cur_kind = kind;
    if (kind == BL_CUR_POINTER && g_win.cur_pointer) SDL_SetCursor(g_win.cur_pointer);
    else if (kind == BL_CUR_EW && g_win.cur_ew) SDL_SetCursor(g_win.cur_ew);
    else if (g_win.cur_default) SDL_SetCursor(g_win.cur_default);
}

void bloodline_win_toggle_fullscreen(void) {
    if (!g_win.win) return;
    g_win.fullscreen = !g_win.fullscreen;
    SDL_SetWindowFullscreen(g_win.win, g_win.fullscreen);
}

void bloodline_win_exit_fullscreen(void) {
    if (!g_win.win || !g_win.fullscreen) return;
    g_win.fullscreen = false;
    SDL_SetWindowFullscreen(g_win.win, false);
}

int32_t bloodline_win_present(const uint8_t *rgba, size_t rgba_len, int32_t w, int32_t h) {
    if (!g_win.ren || !rgba || w <= 0 || h <= 0) return 0;
    if ((size_t)w * (size_t)h * 4u > rgba_len) return 0;
    if (!g_win.tex || g_win.tex_w != w || g_win.tex_h != h) {
        if (g_win.tex) SDL_DestroyTexture(g_win.tex);
        g_win.tex = SDL_CreateTexture(g_win.ren, SDL_PIXELFORMAT_RGBA32,
                                      SDL_TEXTUREACCESS_STREAMING, w, h);
        if (!g_win.tex) return 0;
        SDL_SetTextureScaleMode(g_win.tex, SDL_SCALEMODE_LINEAR);
        g_win.tex_w = w;
        g_win.tex_h = h;
    }
    SDL_UpdateTexture(g_win.tex, NULL, rgba, w * 4);
    SDL_RenderClear(g_win.ren);
    SDL_RenderTexture(g_win.ren, g_win.tex, NULL, NULL);
    SDL_RenderPresent(g_win.ren);
    return 1;
}

// Polls one SDL event into out_ev[4] = { kind, a, b, c }
int32_t bloodline_win_poll(int32_t *out_ev, size_t out_len) {
    if (!out_ev || out_len < 4) return 0;
    out_ev[0] = BL_EV_NONE; out_ev[1] = 0; out_ev[2] = 0; out_ev[3] = 0;
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        switch (ev.type) {
            case SDL_EVENT_QUIT:
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                out_ev[0] = BL_EV_QUIT;
                return 1;
            case SDL_EVENT_WINDOW_RESIZED:
            case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: {
                int w = 0, h = 0;
                SDL_GetWindowSize(g_win.win, &w, &h);
                out_ev[0] = BL_EV_RESIZE;
                out_ev[1] = w;
                out_ev[2] = h;
                return 1;
            }
            case SDL_EVENT_MOUSE_MOTION:
                out_ev[0] = BL_EV_MOUSE_MOVE;
                out_ev[1] = (int32_t)lroundf(ev.motion.x);
                out_ev[2] = (int32_t)lroundf(ev.motion.y);
                return 1;
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
                if (ev.button.button == SDL_BUTTON_LEFT) {
                    out_ev[0] = BL_EV_MOUSE_DOWN;
                    out_ev[1] = (int32_t)lroundf(ev.button.x);
                    out_ev[2] = (int32_t)lroundf(ev.button.y);
                    return 1;
                } else if (ev.button.button == SDL_BUTTON_RIGHT) {
                    out_ev[0] = BL_EV_MOUSE_RIGHT_DOWN;
                    out_ev[1] = (int32_t)lroundf(ev.button.x);
                    out_ev[2] = (int32_t)lroundf(ev.button.y);
                    return 1;
                }
                break;
            case SDL_EVENT_MOUSE_WHEEL:
                if (ev.wheel.y != 0.0f) {
                    out_ev[0] = BL_EV_MOUSE_WHEEL;
                    out_ev[1] = ev.wheel.y > 0.0f ? 1 : -1;
                    return 1;
                }
                break;
            case SDL_EVENT_MOUSE_BUTTON_UP:
                if (ev.button.button == SDL_BUTTON_LEFT) {
                    out_ev[0] = BL_EV_MOUSE_UP;
                    out_ev[1] = (int32_t)lroundf(ev.button.x);
                    out_ev[2] = (int32_t)lroundf(ev.button.y);
                    return 1;
                }
                break;
            case SDL_EVENT_WINDOW_MOUSE_LEAVE:
                out_ev[0] = BL_EV_MOUSE_LEAVE;
                return 1;
            case SDL_EVENT_KEY_DOWN: {
                int32_t k = BL_KEY_NONE;
                if (ev.key.key == SDLK_SPACE) k = BL_KEY_SPACE;
                else if (ev.key.key == SDLK_LEFT) k = BL_KEY_LEFT;
                else if (ev.key.key == SDLK_RIGHT) k = BL_KEY_RIGHT;
                else if (ev.key.key == SDLK_ESCAPE) k = BL_KEY_ESCAPE;
                else if (ev.key.key == SDLK_F) k = BL_KEY_F;
                if (k != BL_KEY_NONE) {
                    out_ev[0] = BL_EV_KEY_DOWN;
                    out_ev[1] = k;
                    return 1;
                }
                break;
            }
            default:
                break;
        }
    }
    return 0;
}

uint64_t bloodline_now_ms(void) {
    return (uint64_t)SDL_GetTicks();
}

void bloodline_sleep_ms(uint32_t ms) {
    SDL_Delay(ms);
}

void bloodline_copy_bytes(uint8_t *dst, size_t dst_len, const uint8_t *src, size_t src_len) {
    if (!dst || !src) return;
    size_t n = dst_len < src_len ? dst_len : src_len;
    if (n > 0) memcpy(dst, src, n);
}

int32_t bloodline_open_url(const uint8_t *url, size_t len) {
    if (!url || len == 0) return 0;
    char buf[1024];
    copy_cstr(buf, sizeof(buf), url, len);
    return SDL_OpenURL(buf) ? 1 : 0;
}

int32_t bloodline_exe_dir(uint8_t *out, size_t cap) {
    if (!out || cap == 0) return 0;
    char raw[PATH_MAX];
    raw[0] = '\0';
#ifdef __APPLE__
    uint32_t sz = (uint32_t)sizeof(raw);
    if (_NSGetExecutablePath(raw, &sz) != 0) return 0;
#else
    ssize_t n = readlink("/proc/self/exe", raw, sizeof(raw) - 1);
    if (n <= 0) return 0;
    raw[n] = '\0';
#endif
    char resolved[PATH_MAX];
    const char *p = realpath(raw, resolved) ? resolved : raw;
    const char *slash = strrchr(p, '/');
    if (!slash) return 0;
    size_t dlen = (size_t)(slash - p);
    if (dlen == 0) dlen = 1;
    if (dlen > cap) dlen = cap;
    memcpy(out, p, dlen);
    return (int32_t)dlen;
}
