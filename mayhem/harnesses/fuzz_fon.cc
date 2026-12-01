// FON bitmap font loader: textFontLoad (text_font.cc: glyph table, data size
// derived from the last glyph) for font0.fon, then measure/draw text through the font manager.
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include "common.h"
#include "font_common.h"
#include "text_font.h"
using namespace fallout;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    fuzzEnterScratchDir();
    static bool registered = false;
    if (!registered) {
        fontManagerAdd(&gTextFontManager); // what textFontsInit does on the first load
        registered = true;
    }
    if (!fuzzWriteFile("font0.fon", data, size)) return -1;
    std::set<int> fds = fuzzOpenFds();
    // textFontLoad is the per-font loader textFontsInit runs for font0..font9.fon; on failure it
    // frees what it allocated itself.
    if (textFontLoad(0) == 0) {
        fontSetCurrent(0);
        fuzzExerciseCurrentFont();
        textFontsExit();
    }
    fuzzCloseNewFds(fds);
    return 0;
}
