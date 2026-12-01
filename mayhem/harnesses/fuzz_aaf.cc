// AAF (interface) font loader: interfaceFontsInit -> interfaceFontLoad (font_manager.cc:
// big-endian header, 256 glyph descriptors, glyph data) for font0.aaf, then measure/draw text
// through the modern font manager (fonts 100..109).
#include <stdint.h>
#include <stddef.h>
#include "common.h"
#include "font_common.h"
#include "font_manager.h"
#include "text_font.h"
using namespace fallout;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    fuzzEnterScratchDir();
    static bool registered = false;
    if (!registered) {
        fontManagerAdd(&gModernFontManager); // what gameInit does for the interface fonts
        registered = true;
    }
    if (!fuzzWriteFile("font0.aaf", data, size)) return -1;
    std::set<int> fds = fuzzOpenFds();
    // interfaceFontLoad returns on errors without closing its stream; fds are reset below.
    if (interfaceFontsInit() == 0) {
        fontSetCurrent(100);
        fuzzExerciseCurrentFont();
    }
    interfaceFontsExit();
    fuzzCloseNewFds(fds);
    return 0;
}
