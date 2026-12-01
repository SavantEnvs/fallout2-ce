// SNDLIST.LST sound-effects index parser: soundEffectsListInit (sound_effects_list.cc: entry
// count, per-entry name / data size / file size / tag lines), then the lookups the sfx cache does.
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "common.h"
#include "memory.h"
#include "sound_effects_list.h"
using namespace fallout;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    fuzzEnterScratchDir();
    // The game passes "sound\sfx\" (gameSoundInit); SNDLIST.LST is read from that directory.
    if (!fuzzWriteFile("SFX/SNDLIST.LST", data, size)) return -1;
    std::set<int> fds = fuzzOpenFds();
    if (soundEffectsListInit("SFX\\", 1, 0) == 0) {
        for (int tag = 2; tag < 2 + 2 * 64; tag += 2) {
            char* path = nullptr;
            int v;
            if (soundEffectsListGetFilePath(tag, &path) == 0 && path != nullptr) {
                int t;
                soundEffectsListGetTag(path, &t);
                internal_free(path);
            }
            soundEffectsListGetDataSize(tag, &v);
            soundEffectsListGetFileSize(tag, &v);
        }
        char name[] = "SFX\\WAE1XXX1.ACM";
        int t;
        soundEffectsListGetTag(name, &t);
        soundEffectsListExit();
    }
    fuzzCloseNewFds(fds);
    return 0;
}
