// Home and Now Playing share one large title per frame. Rasterize the
// visible alphabet at display resolution, keeping the UI atlas small.
// The font is reused across frames, layout changes and compatible titles.
static Font headline;
static unsigned char *headline_data;
static int headline_len;
static unsigned char headline_chars[256];

static Font headline_font(const char *text, int size) {
    unsigned char needed[256] = {0};
    needed['?'] = needed['.'] = needed[' '] = 1;
    int rebuild = !headline.texture.id || headline.baseSize != size;
    for (const char *s = text; *s;) {
        int bytes;
        int cp = GetCodepointNext(s, &bytes);
        if (cp < 0 || cp > 255) return fonts[1];
        needed[cp] = 1;
        if (!headline_chars[cp]) rebuild = 1;
        s += bytes;
    }
    if (rebuild) {
        int codes[256], count = 0;
        for (int i = 0; i < 256; ++i) if (needed[i]) codes[count++] = i;
        if (!headline_data) headline_data = LoadFileData("assets/bold.ttf",&headline_len);
        if (!headline_data) return fonts[1];
        Font fresh = LoadFontFromMemory(".ttf",headline_data,headline_len,size,codes,count);
        if (!fresh.texture.id || fresh.texture.id == GetFontDefault().texture.id) return fonts[1];
        if (headline.texture.id) UnloadFont(headline);
        headline = fresh;
        memcpy(headline_chars, needed, sizeof needed);
    }
    return headline;
}

// Keep advances in fractional layout units but place glyphs on physical
// pixel boundaries. This avoids filtering the same edge a second time.
static void draw_headline(Font f, const char *s, int x, float y, float density, Color color) {
    float pen = x * density;
    float baseline = roundf(y * density) / density;
    while (*s) {
        int bytes;
        int cp = GetCodepointNext(s, &bytes);
        int k = GetGlyphIndex(f, cp);
        if (cp != ' ' && cp != '\t') {
            Vector2 origin = {roundf(pen) / density, baseline};
            DrawTextCodepoint(f, cp, origin, f.baseSize / density, color);
        }
        pen += (f.glyphs[k].advanceX ? f.glyphs[k].advanceX : f.recs[k].width) - 1.5f * density;
        s += bytes;
    }
}
