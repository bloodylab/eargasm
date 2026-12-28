// GDI's Unicode text layout handles script shaping and system font fallback.
// Draw onto a top-down DIB so its rows line up with the texture upload.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

// Native Windows normally has these scripts. Stripped-down installations
// and Wine may map Segoe UI to a font with no Arabic or Hebrew glyphs.
static void rtl_fallback(HDC dc, HFONT *font, const WCHAR *text, int count,
                         int px, int bold) {
    for (int i=0; i<count; ++i) {
        WCHAR ch=text[i];
        if ((ch<0x0590 || ch>0x06ff) && (ch<0xfb1d || ch>0xfbff) &&
            (ch<0xfe70 || ch>0xfefc)) continue;
        WORD glyph=0;
        if (GetGlyphIndicesW(dc,&ch,1,&glyph,GGI_MARK_NONEXISTING_GLYPHS)==GDI_ERROR ||
            (glyph && glyph!=0xffff)) continue;
        static int available;
        if (!available)
            available=AddFontResourceExW(L"assets/rtl.ttf",FR_PRIVATE,NULL)>0 ? 1 : -1;
        if (available<0) return;
        HFONT rtl=CreateFontW(-px,0,0,0,bold?FW_SEMIBOLD:FW_NORMAL,FALSE,FALSE,FALSE,
                              DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,
                              ANTIALIASED_QUALITY,DEFAULT_PITCH|FF_DONTCARE,L"Eargasm RTL");
        if (rtl && SelectObject(dc,rtl)) {
            DeleteObject(*font);
            *font=rtl;
        } else if (rtl) DeleteObject(rtl);
        return;
    }
}

static int platform_text(const char *s, int length, int px, int bold,
                         int max_width, int height, unsigned char *rgba) {
    if (!s || length <= 0 || px <= 0 || max_width <= 0 || height <= 0) return 0;
    if ((size_t)max_width > SIZE_MAX / 4 / (size_t)height) return 0;
    int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, length, NULL, 0);
    if (!count) return 0;
    WCHAR *text = malloc((size_t)count * sizeof *text);
    if (!text) return 0;
    HDC dc = NULL;
    HFONT font = NULL;
    HBITMAP image = NULL;
    int width = 0;
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, length, text, count) != count) goto finish;
    dc = CreateCompatibleDC(NULL);
    if (!dc) goto finish;
    font = CreateFontW(-px, 0, 0, 0, bold ? FW_SEMIBOLD : FW_NORMAL, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    if (!font || !SelectObject(dc, font)) goto finish;
    rtl_fallback(dc,&font,text,count,px,bold);
    UINT flags = DT_NOPREFIX | DT_SINGLELINE | DT_LEFT;
    for (int i = 0; i < count; ++i) {
        WORD direction;
        if (!GetStringTypeW(CT_CTYPE2, text + i, 1, &direction)) continue;
        if (direction == C2_RIGHTTOLEFT) flags |= DT_RTLREADING;
        if (direction == C2_LEFTTORIGHT || direction == C2_RIGHTTOLEFT) break;
    }
    RECT bounds = {0, 0, max_width, height};
    if (!DrawTextW(dc, text, count, &bounds, flags | DT_CALCRECT)) goto finish;
    width = bounds.right > max_width ? max_width : (int)bounds.right;
    if (!rgba || width <= 0) goto finish;
    BITMAPINFO info = {0};
    info.bmiHeader.biSize = sizeof info.bmiHeader;
    info.bmiHeader.biWidth = max_width;
    info.bmiHeader.biHeight = -height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void *pixels = NULL;
    image = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &pixels, NULL, 0);
    if (!image || !pixels || !SelectObject(dc, image)) { width = 0; goto finish; }
    size_t bytes = (size_t)max_width * height * 4;
    memset(pixels, 0, bytes);
    SetTextColor(dc, RGB(255,255,255));
    SetBkColor(dc, RGB(0,0,0));
    SetBkMode(dc, OPAQUE);
    RECT target = {0, 0, max_width, height};
    if (!DrawTextW(dc, text, count, &target, flags | DT_END_ELLIPSIS)) { width = 0; goto finish; }
    GdiFlush();
    const unsigned char *mask = pixels;
    for (size_t i = 0; i < bytes; i += 4) {
        rgba[i] = rgba[i+1] = rgba[i+2] = 255;
        rgba[i+3] = (unsigned char)((mask[i] + mask[i+1] + mask[i+2]) / 3);
    }
finish:
    if (dc) DeleteDC(dc);
    if (image) DeleteObject(image);
    if (font) DeleteObject(font);
    free(text);
    return width;
}
