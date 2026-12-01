// Shared measuring/drawing over the current font, the way the UI lays out a text line: measure
// it with the font's own metrics, allocate a buffer of exactly that size, draw into it.
#ifndef FALLOUT2_FUZZ_FONT_COMMON_H
#define FALLOUT2_FUZZ_FONT_COMMON_H
#include <stdlib.h>
#include "text_font.h"

static inline void fuzzExerciseCurrentFont()
{
    using namespace fallout;
    static const char* kStrings[] = { "War never changes.", "0123456789 ABCXYZ abcxyz", "\x80\xA9\xFF~!@#", "" };
    for (const char* s : kStrings) {
        int w = fontGetStringWidth(s);
        int h = fontGetLineHeight();
        fontGetMonospacedStringWidth(s);
        fontGetBufferSize(s);
        fontGetCharacterWidth((unsigned char)s[0]);
        fontGetLetterSpacing();
        if (w <= 0 || h <= 0 || (long)w * h > (4L << 20)) continue;
        unsigned char* buf = (unsigned char*)calloc((size_t)w * h, 1);
        if (buf == nullptr) continue;
        fontDrawText(buf, s, w, w, 0x0F);
        free(buf);
    }
}
#endif
