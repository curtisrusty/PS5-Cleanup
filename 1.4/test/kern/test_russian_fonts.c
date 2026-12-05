/* Verify the existing native renderer's font fallback for Russian. */
#include <stdio.h>
#include <stdlib.h>
#define STB_TRUETYPE_IMPLEMENTATION
#include "../../probelauf/fremd/stb_truetype.h"
static unsigned char *load(const char *path, stbtt_fontinfo *font)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END)) { fclose(f); return NULL; }
    long n = ftell(f);
    if (n <= 0 || fseek(f, 0, SEEK_SET)) { fclose(f); return NULL; }
    unsigned char *data = malloc((size_t)n);
    if (!data || fread(data, 1, (size_t)n, f) != (size_t)n) { free(data); fclose(f); return NULL; }
    fclose(f);
    if (!stbtt_InitFont(font, data, stbtt_GetFontOffsetForIndex(data, 0))) { free(data); return NULL; }
    return data;
}
int main(void)
{
    const char *paths[] = {"app/bilder_11/Inter-Regular.otf", "app/bilder_11/Inter-Bold.otf", "app/bilder_11/Inter-SemiBold.otf", "app/bilder_11/Inter-ExtraBold.otf", "probelauf/fremd/DejaVuSans.ttf", "probelauf/fremd/DejaVuSans-Bold.ttf"};
    stbtt_fontinfo font[6]; unsigned char *data[6]; int count = 0;
    for (int i = 0; i < 6; i++) if (!(data[i] = load(paths[i], &font[i]))) { fprintf(stderr, "Cannot load %s\n", paths[i]); return 1; }
    for (int f = 0; f < 4; f++) for (int i = 0; i < 66; i++) {
        int cp = i < 64 ? 0x410 + i : (i == 64 ? 0x401 : 0x451);
        int q = f;
        if (!stbtt_FindGlyphIndex(&font[q], cp)) q = (f == 0 || f == 2) ? 4 : 5;
        int w, h, x, y, adv, lsb;
        float s = stbtt_ScaleForMappingEmToPixels(&font[q], 24);
        unsigned char *bitmap = stbtt_GetCodepointBitmap(&font[q], s, s, cp, &w, &h, &x, &y);
        stbtt_GetCodepointHMetrics(&font[q], cp, &adv, &lsb);
        if (!stbtt_FindGlyphIndex(&font[q], cp) || !bitmap || w <= 0 || h <= 0 || adv <= 0) { fprintf(stderr, "Missing glyph U+%04X, style %d\n", cp, f); return 1; }
        stbtt_FreeBitmap(bitmap, NULL); count++;
    }
    for (int i = 0; i < 6; i++) free(data[i]);
    printf("Russian glyph rendering: %d checks passed\n", count);
    return 0;
}
