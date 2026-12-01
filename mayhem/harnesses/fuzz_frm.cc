// FRM art reader: artLoad (art.cc: artReadHeader, per-direction frame tables, artRead frame data),
// then the frame accessors the renderer uses.
#include <stdint.h>
#include <stddef.h>
#include "common.h"
#include "art.h"
#include "memory.h"
using namespace fallout;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    fuzzEnterScratchDir();
    if (!fuzzWriteFile("fuzz.frm", data, size)) return -1;
    Art* art = artLoad("fuzz.frm");
    if (art != nullptr) {
        int frames = artGetFrameCount(art);
        artGetFramesPerSecond(art);
        for (int dir = 0; dir < 6; dir++) {
            for (int f = 0; f < frames && f < 32; f++) {
                artGetWidth(art, f, dir);
                artGetHeight(art, f, dir);
                artGetFrameData(art, f, dir);
            }
        }
        internal_free(art);
    }
    return 0;
}
