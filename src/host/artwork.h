// Local static and animated GIF album artwork cache with pre-decode safety limits.
#ifndef EARGASM_ARTWORK_H
#define EARGASM_ARTWORK_H

#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/stat.h>
#ifdef _WIN32
__declspec(dllimport) void * __stdcall CreateFileW(const wchar_t *,unsigned long,unsigned long,void *,unsigned long,unsigned long,void *);
__declspec(dllimport) unsigned long __stdcall GetFileType(void *);
__declspec(dllimport) int __stdcall GetFileSizeEx(void *,int64_t *);
__declspec(dllimport) int __stdcall ReadFile(void *,void *,unsigned long,unsigned long *,void *);
__declspec(dllimport) int __stdcall CloseHandle(void *);
#include <wchar.h>
// Including windows.h here would conflict with raylib's graphics API.
__declspec(dllimport) int __stdcall MultiByteToWideChar(unsigned int, unsigned long, const char *, int, wchar_t *, int);
#else
#include <fcntl.h>
#include <unistd.h>
#endif
#include <string.h>

enum {
    ART_CACHE_BASE          = 24,
    ART_CACHE_SLOTS         = 64,
    ART_PATH_CAP            = 2048,
    ART_STATIC_MAX_SIDE     = 512,
    ART_MAX_FILE_BYTES      = 16 * 1024 * 1024, // 16 MiB static file cap
    ART_GIF_MAX_FILE_BYTES  = 8 * 1024 * 1024,  // 8 MiB animated GIF file cap
    ART_GIF_MAX_STATIC_DIM  = 4096,             // Hard dimension cap for any GIF
    ART_GIF_MAX_STATIC_PX   = 16 * 1024 * 1024, // 16M pixels (64 MiB RGBA) hard cap for 1 frame
    ART_GIF_MAX_DIM         = 1024,             // Max canvas width/height for animated decode
    ART_GIF_MAX_FRAMES      = 120,              // Max frames for animated decode
    ART_GIF_MAX_SIDE        = 256,              // Max cached square side for animated frames
    ART_GIF_MIN_SIDE        = 64,               // Min target side when fitting slot RAM cap
    ART_GIF_DEFAULT_DELAY   = 100,              // ms when GCE missing or < 20ms
    ART_GIF_MIN_DELAY       = 20,               // ms
    ART_GIF_MAX_DELAY       = 5000              // ms
};

#define ART_GIF_MAX_DECODE_BYTES (64ULL * 1024ULL * 1024ULL) // 64 MiB pre-decode RGBA cap
#define ART_GIF_MAX_SLOT_BYTES   (16ULL * 1024ULL * 1024ULL) // 16 MiB per-cover retained RAM cap
#define ART_GIF_MAX_TOTAL_BYTES  (32ULL * 1024ULL * 1024ULL) // 32 MiB total cache retained RAM cap

typedef enum {
    ART_GIF_REJECT   = 0, // Invalid or dimension bomb: never invoke decoder
    ART_GIF_STATIC   = 1, // Valid GIF: decode first frame only
    ART_GIF_ANIMATED = 2  // Valid multi-frame GIF within all animation limits
} ArtGifVerdict;

typedef struct {
    ArtGifVerdict verdict;
    int width, height;
    int frames;
    uint16_t delays[ART_GIF_MAX_FRAMES];
} ArtGifInfo;

static int art_gif_is_magic(const unsigned char *data, size_t len) {
    return len >= 6 && (!memcmp(data, "GIF87a", 6) || !memcmp(data, "GIF89a", 6));
}

// Validate GIF header, bounds, frame count, and decode memory BEFORE any untrusted decode.
static ArtGifVerdict art_gif_inspect(const unsigned char *data, size_t len, ArtGifInfo *out) {
    memset(out, 0, sizeof *out);
    if (!data || len < 14 || !art_gif_is_magic(data, len)) return ART_GIF_REJECT;
    int w = (int)((unsigned)data[6] | ((unsigned)data[7] << 8));
    int h = (int)((unsigned)data[8] | ((unsigned)data[9] << 8));
    out->width = w;
    out->height = h;
    if (w <= 0 || h <= 0 || w > ART_GIF_MAX_STATIC_DIM || h > ART_GIF_MAX_STATIC_DIM)
        return ART_GIF_REJECT;
    if ((uint64_t)w * (uint64_t)h > (uint64_t)ART_GIF_MAX_STATIC_PX)
        return ART_GIF_REJECT;
    if (len > ART_GIF_MAX_FILE_BYTES || w > ART_GIF_MAX_DIM || h > ART_GIF_MAX_DIM) {
        out->verdict = ART_GIF_STATIC;
        return ART_GIF_STATIC;
    }

    size_t pos = 13;
    if (data[10] & 0x80) {
        size_t gct = (size_t)3 << ((data[10] & 7) + 1);
        if (gct > len - pos) return ART_GIF_REJECT;
        pos += gct;
    }

    uint16_t pending_delay = ART_GIF_DEFAULT_DELAY;
    int frames = 0;
    int trailer = 0;
    int fallback_static = 0;

    while (pos < len) {
        unsigned char block = data[pos++];
        if (block == 0x3B) { trailer = 1; break; }
        if (block == 0x00) continue;
        if (block == 0x21) {
            if (pos >= len) { fallback_static = 1; break; }
            unsigned char label = data[pos++];
            if (label == 0xF9 && pos < len && data[pos] == 4 && len - pos >= 5) {
                unsigned cs = (unsigned)data[pos + 2] | ((unsigned)data[pos + 3] << 8);
                unsigned ms = cs * 10u;
                if (ms < ART_GIF_MIN_DELAY) ms = ART_GIF_DEFAULT_DELAY;
                if (ms > ART_GIF_MAX_DELAY) ms = ART_GIF_MAX_DELAY;
                pending_delay = (uint16_t)ms;
            }
            while (pos < len) {
                unsigned char sub = data[pos++];
                if (sub == 0) break;
                if (sub > len - pos) { fallback_static = 1; pos = len; break; }
                pos += sub;
            }
        } else if (block == 0x2C) {
            if (len - pos < 9) { fallback_static = 1; break; }
            unsigned left = (unsigned)data[pos] | ((unsigned)data[pos + 1] << 8);
            unsigned top  = (unsigned)data[pos + 2] | ((unsigned)data[pos + 3] << 8);
            unsigned iw   = (unsigned)data[pos + 4] | ((unsigned)data[pos + 5] << 8);
            unsigned ih   = (unsigned)data[pos + 6] | ((unsigned)data[pos + 7] << 8);
            unsigned char packed = data[pos + 8];
            pos += 9;
            if (iw == 0 || ih == 0 || left + iw > (unsigned)w || top + ih > (unsigned)h) {
                fallback_static = 1;
                break;
            }
            if (packed & 0x80) {
                size_t lct = (size_t)3 << ((packed & 7) + 1);
                if (lct > len - pos) { fallback_static = 1; break; }
                pos += lct;
            }
            if (pos >= len || data[pos] > 12) { fallback_static = 1; break; }
            pos++;
            while (pos < len) {
                unsigned char sub = data[pos++];
                if (sub == 0) break;
                if (sub > len - pos) { fallback_static = 1; pos = len; break; }
                pos += sub;
            }
            if (fallback_static) break;
            if (frames >= ART_GIF_MAX_FRAMES) { fallback_static = 1; break; }
            out->delays[frames] = pending_delay;
            pending_delay = ART_GIF_DEFAULT_DELAY;
            frames++;
            if ((uint64_t)w * (uint64_t)h * 4ULL * (uint64_t)frames > ART_GIF_MAX_DECODE_BYTES) {
                fallback_static = 1;
                break;
            }
        } else {
            fallback_static = 1;
            break;
        }
    }

    out->frames = frames;
    if (frames == 0 || (!fallback_static && !trailer)) return ART_GIF_REJECT;
    out->verdict = (fallback_static || frames == 1) ? ART_GIF_STATIC : ART_GIF_ANIMATED;
    return out->verdict;
}

// Compute square cached frame side fitting both ART_GIF_MAX_SIDE and ART_GIF_MAX_SLOT_BYTES.
static int art_gif_target_side(int src_w, int src_h, int frames) {
    if (src_w <= 0 || src_h <= 0 || frames <= 1) return 0;
    int side = src_w < src_h ? src_w : src_h;
    if (side > ART_GIF_MAX_SIDE) side = ART_GIF_MAX_SIDE;
    while (side > ART_GIF_MIN_SIDE &&
           (uint64_t)side * (uint64_t)side * 4ULL * (uint64_t)frames > ART_GIF_MAX_SLOT_BYTES) {
        side = (side * 3) / 4;
    }
    if ((uint64_t)side * (uint64_t)side * 4ULL * (uint64_t)frames > ART_GIF_MAX_SLOT_BYTES)
        return 0;
    return side;
}

// Center-square crop and bilinear resize one RGBA8 frame into dst (side x side x 4).
static void art_crop_resize_rgba(const unsigned char *src, int sw, int sh,
                                 unsigned char *dst, int side) {
    int crop = sw < sh ? sw : sh;
    int ox = (sw - crop) / 2;
    int oy = (sh - crop) / 2;
    if (crop == side) {
        if (sw == side && sh == side) {
            memcpy(dst, src, (size_t)side * (size_t)side * 4);
            return;
        }
        for (int y = 0; y < side; y++) {
            memcpy(dst + (size_t)y * (size_t)side * 4,
                   src + ((size_t)(oy + y) * (size_t)sw + (size_t)ox) * 4,
                   (size_t)side * 4);
        }
        return;
    }
    float scale = (float)crop / (float)side;
    for (int y = 0; y < side; y++) {
        float fy = (y + 0.5f) * scale - 0.5f;
        if (fy < 0.0f) fy = 0.0f;
        int y0 = (int)fy;
        int y1 = y0 + 1 < crop ? y0 + 1 : crop - 1;
        float wy = fy - (float)y0;
        const unsigned char *row0 = src + ((size_t)(oy + y0) * (size_t)sw + (size_t)ox) * 4;
        const unsigned char *row1 = src + ((size_t)(oy + y1) * (size_t)sw + (size_t)ox) * 4;
        unsigned char *out = dst + (size_t)y * (size_t)side * 4;
        for (int x = 0; x < side; x++) {
            float fx = (x + 0.5f) * scale - 0.5f;
            if (fx < 0.0f) fx = 0.0f;
            int x0 = (int)fx;
            int x1 = x0 + 1 < crop ? x0 + 1 : crop - 1;
            float wx = fx - (float)x0;
            const unsigned char *p00 = row0 + (size_t)x0 * 4;
            const unsigned char *p10 = row0 + (size_t)x1 * 4;
            const unsigned char *p01 = row1 + (size_t)x0 * 4;
            const unsigned char *p11 = row1 + (size_t)x1 * 4;
            for (int c = 0; c < 4; c++) {
                float top = p00[c] + (p10[c] - p00[c]) * wx;
                float bot = p01[c] + (p11[c] - p01[c]) * wx;
                float v = top + (bot - top) * wy;
                out[x * 4 + c] = (unsigned char)(v < 0.0f ? 0 : (v > 255.0f ? 255 : (int)(v + 0.5f)));
            }
        }
    }
}

static unsigned char *art_read_file(const char *path, size_t max_bytes, size_t *out_len) {
    *out_len = 0;
    if (!path || !*path) return NULL;
#ifdef _WIN32
    wchar_t wide[ART_PATH_CAP];
    if (!MultiByteToWideChar(65001, 8, path, -1, wide, ART_PATH_CAP)) return NULL;
    // GENERIC_READ, share read/write/delete, OPEN_EXISTING, open the
    // reparse point itself. A regular disk file must have a bounded size.
    void *file = CreateFileW(wide,0x80000000u,7,NULL,3,0x00200000,NULL);
    if (file == (void *)(intptr_t)-1) return NULL;
    int64_t sz = 0;
    if (GetFileType(file) != 1 || !GetFileSizeEx(file,&sz) || sz <= 0 || (uint64_t)sz > max_bytes) {
        CloseHandle(file);
        return NULL;
    }
    unsigned char *buf = malloc((size_t)sz);
    unsigned long got = 0;
    int64_t after = 0;
    int ok = buf && ReadFile(file,buf,(unsigned long)sz,&got,NULL) &&
             GetFileSizeEx(file,&after) && after == sz;
    CloseHandle(file);
    if (!ok || got != (unsigned long)sz) { free(buf); return NULL; }
#else
    // Do not block the render thread on a pipe masquerading as artwork.
    int fd = open(path, O_RDONLY | O_NONBLOCK | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0) return NULL;
    struct stat st;
    if (fstat(fd, &st) || !S_ISREG(st.st_mode)) { close(fd); return NULL; }
    FILE *f = fdopen(fd, "rb");
    if (!f) { close(fd); return NULL; }
    int64_t sz = st.st_size;
    if (sz <= 0 || (uint64_t)sz > max_bytes) { fclose(f); return NULL; }
    unsigned char *buf = (unsigned char *)malloc((size_t)sz);
    if (!buf) { fclose(f); return NULL; }
    size_t got = fread(buf, 1, (size_t)sz, f);
    int extra = fgetc(f);
    fclose(f);
    if (got != (size_t)sz || extra != EOF) { free(buf); return NULL; }
#endif
    *out_len = got;
    return buf;
}

typedef struct {
    char path[ART_PATH_CAP];
    Texture2D tex;
    uint64_t use;
    uint64_t last_pass;
    unsigned char *frames;
    uint16_t delays[ART_GIF_MAX_FRAMES];
    int frame_count;
    int current_frame;
    int side;
    size_t frame_bytes;
    size_t anim_bytes;
    double next_at;
} Cover;

static Cover art_cache[ART_CACHE_SLOTS];
static uint64_t art_tick;
static uint64_t art_pass;
static size_t art_total_anim_bytes;
static int art_motion = 1;
static int art_has_visible;
static double art_next_due;
static int shelf_loads, shelf_pending;
static int art_capacity = ART_CACHE_BASE;
static uint64_t art_frame_start;

// Keep cached covers immediate. Reserve capacity for the transport and
// sidebar, and bound cold decodes during fast scrolling on large grids.
int eg_shelf_ready(const char *path, size_t n) {
    if (!n || n >= ART_PATH_CAP) return 1;
    int visible = 0;
    for (int i = 0; i < art_capacity; i++) {
        if (strlen(art_cache[i].path) == n && !memcmp(art_cache[i].path,path,n)) return 1;
        if (art_cache[i].use > art_frame_start) visible++;
    }
    // Count distinct slots drawn this pass, including the queue. Grow
    // only when the visible set needs more room than the normal cache.
    if (visible >= ART_CACHE_SLOTS - 4) return -1;
    if (visible >= art_capacity - 4) art_capacity = visible + 5;
    if (shelf_loads < 2) { shelf_loads++; return 1; }
    shelf_pending = 1;
    return 0;
}

static void art_release_anim(Cover *slot) {
    if (slot->frames) {
        free(slot->frames);
        slot->frames = NULL;
    }
    if (slot->anim_bytes <= art_total_anim_bytes) art_total_anim_bytes -= slot->anim_bytes;
    else art_total_anim_bytes = 0;
    slot->anim_bytes = 0;
    slot->frame_count = slot->tex.id ? 1 : 0;
    slot->current_frame = 0;
    slot->next_at = 0.0;
}

static void art_clear_slot(Cover *slot) {
    art_release_anim(slot);
    if (slot->tex.id) UnloadTexture(slot->tex);
    memset(slot, 0, sizeof *slot);
}

static void art_evict_anim_budget(Cover *keep, size_t needed) {
    while (art_total_anim_bytes + needed > ART_GIF_MAX_TOTAL_BYTES) {
        Cover *victim = NULL;
        for (int i = 0; i < ART_CACHE_SLOTS; i++) {
            Cover *it = &art_cache[i];
            if (it == keep || !it->frames) continue;
            if (!victim || it->use < victim->use) victim = it;
        }
        if (!victim) break;
        if (victim->tex.id && victim->current_frame != 0) {
            UpdateTexture(victim->tex, victim->frames);
        }
        art_release_anim(victim);
    }
}

// Safely load a static Image (first frame for GIFs), enforcing GIF dimension limits pre-decode.
static Image art_load_static_image(const char *path) {
    Image empty = {0};
    size_t len = 0;
    unsigned char *bytes = art_read_file(path, ART_MAX_FILE_BYTES, &len);
    if (!bytes) return empty;
    if (art_gif_is_magic(bytes, len)) {
        ArtGifInfo info;
        ArtGifVerdict v = art_gif_inspect(bytes, len, &info);
        if (v == ART_GIF_REJECT) {
            free(bytes);
            return empty;
        }
        Image img = LoadImageFromMemory(".gif", bytes, (int)len);
        free(bytes);
        return img;
    }
    const char *type = GetFileExtension(path);
    Image img = type ? LoadImageFromMemory(type, bytes, (int)len) : empty;
    free(bytes);
    return img;
}

static void art_upload_static(Cover *slot, Image img) {
    if (!img.data) return;
    int side = img.width < img.height ? img.width : img.height;
    ImageCrop(&img, (Rectangle){(float)(img.width - side) / 2.0f,
                                (float)(img.height - side) / 2.0f,
                                (float)side, (float)side});
    if (side > ART_STATIC_MAX_SIDE) {
        ImageResize(&img, ART_STATIC_MAX_SIDE, ART_STATIC_MAX_SIDE);
        side = ART_STATIC_MAX_SIDE;
    }
    slot->tex = LoadTextureFromImage(img);
    UnloadImage(img);
    if (slot->tex.id) {
        SetTextureFilter(slot->tex, TEXTURE_FILTER_BILINEAR);
        slot->frame_count = 1;
        slot->side = side;
    }
}

static void art_load_slot(Cover *slot, const char *path) {
    art_clear_slot(slot);
    size_t plen = strlen(path);
    if (plen >= sizeof slot->path) return;
    memcpy(slot->path, path, plen + 1);

    size_t len = 0;
    unsigned char *bytes = art_read_file(path, ART_MAX_FILE_BYTES, &len);
    if (!bytes) return;

    if (!art_gif_is_magic(bytes, len)) {
        const char *type = GetFileExtension(path);
        if (type) art_upload_static(slot, LoadImageFromMemory(type, bytes, (int)len));
        free(bytes);
        return;
    }

    ArtGifInfo info;
    ArtGifVerdict verdict = art_gif_inspect(bytes, len, &info);
    if (verdict == ART_GIF_REJECT) {
        free(bytes);
        return;
    }

    if (verdict == ART_GIF_ANIMATED) {
        int decoded = 0;
        Image anim = LoadImageAnimFromMemory(".gif", bytes, (int)len, &decoded);
        if (anim.data && decoded == info.frames && anim.width == info.width && anim.height == info.height &&
            anim.format == PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
            int n = decoded;
            int side = art_gif_target_side(anim.width, anim.height, n);
            size_t fbytes = (size_t)side * (size_t)side * 4;
            size_t total = fbytes * (size_t)n;
            if (side > 0 && total <= ART_GIF_MAX_SLOT_BYTES) {
                art_evict_anim_budget(slot, total);
                if (art_total_anim_bytes + total <= ART_GIF_MAX_TOTAL_BYTES) {
                    unsigned char *buf = (unsigned char *)malloc(total);
                    if (buf) {
                        size_t src_stride = (size_t)anim.width * (size_t)anim.height * 4;
                        for (int f = 0; f < n; f++) {
                            const unsigned char *src = (const unsigned char *)anim.data + (size_t)f * src_stride;
                            art_crop_resize_rgba(src, anim.width, anim.height,
                                                 buf + (size_t)f * fbytes, side);
                            slot->delays[f] = info.delays[f];
                        }
                        UnloadImage(anim);
                        free(bytes);
                        slot->tex = LoadTextureFromImage((Image){
                            buf, side, side, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8
                        });
                        if (slot->tex.id) {
                            SetTextureFilter(slot->tex, TEXTURE_FILTER_BILINEAR);
                            slot->frames = buf;
                            slot->frame_count = n;
                            slot->current_frame = 0;
                            slot->side = side;
                            slot->frame_bytes = fbytes;
                            slot->anim_bytes = total;
                            slot->next_at = 0.0;
                            art_total_anim_bytes += total;
                            return;
                        }
                        free(buf);
                        return;
                    }
                }
            }
        }
        if (anim.data) UnloadImage(anim);
    }

    // First-frame fallback for static GIFs or animated GIFs exceeding limits/budget.
    Image first = LoadImageFromMemory(".gif", bytes, (int)len);
    free(bytes);
    art_upload_static(slot, first);
}

static void art_begin_frame(void) {
    art_pass++;
    art_frame_start = art_tick;
    shelf_loads = shelf_pending = 0;
    art_has_visible = 0;
    art_next_due = 0.0;
}

static void art_close(void) {
    for (int i = 0; i < ART_CACHE_SLOTS; i++) art_clear_slot(&art_cache[i]);
    art_frame_start = 0;
    art_capacity = ART_CACHE_BASE;
    shelf_loads = shelf_pending = 0;
    art_tick = 0;
    art_pass = 0;
    art_total_anim_bytes = 0;
    art_has_visible = 0;
    art_next_due = 0.0;
}

static void art_step_slot(Cover *slot, double now) {
    if (slot->frame_count <= 1 || !slot->frames) return;
    if (!art_motion) {
        if (slot->current_frame != 0) {
            slot->current_frame = 0;
            UpdateTexture(slot->tex, slot->frames);
        }
        slot->next_at = 0.0;
        return;
    }
    if (slot->last_pass != art_pass) {
        slot->last_pass = art_pass;
        if (slot->next_at <= 0.0 || now - slot->next_at > 0.5) {
            slot->next_at = now + (double)slot->delays[slot->current_frame] * 0.001;
        } else if (now >= slot->next_at) {
            // Preserve the original deadline. Skip missed frames while uploading
            // just once per pass even on the battery-saver frame budget.
            do {
                slot->current_frame = (slot->current_frame + 1) % slot->frame_count;
                slot->next_at += (double)slot->delays[slot->current_frame] * 0.001;
            } while (now >= slot->next_at);
            UpdateTexture(slot->tex, slot->frames + (size_t)slot->current_frame * slot->frame_bytes);
        }
    }
    double rem = slot->next_at - now;
    if (rem < 0.005) rem = 0.005;
    if (rem > 5.0) rem = 5.0;
    if (!art_has_visible || rem < art_next_due) {
        art_has_visible = 1;
        art_next_due = rem;
    }
}

static Texture2D art_texture(const char *path) {
    if (!path || !*path) return (Texture2D){0};
    Cover *slot = art_cache;
    for (int i = 0; i < art_capacity; i++) {
        if (!strcmp(art_cache[i].path, path)) { slot = &art_cache[i]; break; }
        if (art_cache[i].use < slot->use) slot = &art_cache[i];
    }
    if (strcmp(slot->path, path)) art_load_slot(slot, path);
    slot->use = ++art_tick;
    if (!slot->tex.id) return (Texture2D){0};
    if (slot->frame_count > 1) art_step_slot(slot, GetTime());
    return slot->tex;
}

void eg_art_motion(int enabled) {
    art_motion = enabled != 0;
    if (!art_motion) {
        art_has_visible = 0;
        art_next_due = 0.0;
    }
}

double eg_art_next(void) {
    if (shelf_pending) return 0.005;
    return (art_motion && art_has_visible) ? art_next_due : 0.0;
}

#endif
