// INI/config parser: configRead (config.cc on dictionary.cc), the reader behind fallout2.cfg,
// ddraw.ini (sfall), f2_res.ini and the game's .txt tables; then the typed getters + configWrite.
#include <stdint.h>
#include <stddef.h>
#include "common.h"
#include "config.h"
using namespace fallout;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    fuzzEnterScratchDir();
    if (!fuzzWriteFile("fuzz.ini", data, size)) return -1;
    Config config;
    if (!configInit(&config)) return 0;
    if (configRead(&config, "fuzz.ini", false)) {
        for (int s = 0; s < config.entriesLength && s < 32; s++) {
            const char* section = config.entries[s].key;
            ConfigSection* sec = (ConfigSection*)config.entries[s].value;
            for (int k = 0; k < sec->entriesLength && k < 32; k++) {
                const char* key = sec->entries[k].key;
                int iv;
                int list[8];
                double dv;
                bool bv;
                char* sv;
                configGetString(&config, section, key, &sv);
                configGetInt(&config, section, key, &iv);
                configGetIntList(&config, section, key, list, 8);
                configGetDouble(&config, section, key, &dv);
                configGetBool(&config, section, key, &bv);
            }
        }
        configWrite(&config, "fuzz.out.ini", false);
    }
    configFree(&config);
    return 0;
}
