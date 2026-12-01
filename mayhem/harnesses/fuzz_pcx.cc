// PCX image reader: pcxRead (pcx.cc: header, RLE scanlines, trailing 256-colour palette), used for
// splash screens and datafileRead.
#include <stdint.h>
#include <stddef.h>
#include "common.h"
#include "memory_manager.h"
#include "pcx.h"
using namespace fallout;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    fuzzEnterScratchDir();
    if (!fuzzWriteFile("fuzz.pcx", data, size)) return -1;
    int w = 0, h = 0;
    unsigned char palette[768];
    std::set<int> fds = fuzzOpenFds();
    unsigned char* pixels = pcxRead("fuzz.pcx", &w, &h, palette);
    if (pixels != nullptr) internal_free_safe(pixels, __FILE__, __LINE__);
    fuzzCloseNewFds(fds);
    return 0;
}
