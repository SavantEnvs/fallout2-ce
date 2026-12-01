// LIP lip-sync loader: lipsLoad (lips.cc: lips_fix_string — upstream fix bd7321b128 —, the v1/v2
// header, phoneme and marker tables). Input = [1 byte name length n][n bytes audio file name]
// [LIP file body]. The game passes speech file names from dialog scripts, so the name is fuzzed.
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <string>
#include "common.h"
#include "lips.h"
using namespace fallout;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    fuzzEnterScratchDir();
    if (size < 1) return -1;
    size_t n = data[0];
    // lipsLoad strcpy's the name into `char audioBaseName[16]` (lips.cc:258), so the only
    // bound applied is 1..15 bytes. Every byte value is passed through; a NUL ends the name
    // exactly as it would end the C string the game passes.
    if (n < 1 || n > 15 || size < 1 + n) return -1;
    std::string name((const char*)data + 1, strnlen((const char*)data + 1, n));
    // Mirror lipsLoad's own path building: cut at the first '.', keep the 8-byte
    // LipsData.file_name field, and treat '\\' as a directory separator like the file layer does.
    std::string base = name.substr(0, name.find('.')).substr(0, 8);
    for (char& c : base) if (c == '\\') c = '/';
    std::string path = "SOUND/SPEECH/HEAD/" + base + ".LIP";
    if (!fuzzWriteFile(path.c_str(), data + 1 + n, size - 1 - n)) return -1;

    // Reset the loader's global state so this input does not depend on the previous one.
    lipsFree();
    memset(&gLipsData, 0, sizeof(gLipsData));
    strcpy(gLipsData.field_58, "ACM");
    strcpy(gLipsData.field_5C, "TXT");
    strcpy(gLipsData.field_60, "LIP");

    std::set<int> fds = fuzzOpenFds();
    lipsLoad(name.c_str(), "HEAD");
    lipsFree();
    fuzzCloseNewFds(fds);
    remove(path.c_str());
    return 0;
}
