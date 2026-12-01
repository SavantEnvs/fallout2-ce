// Comma-list string parsers (string_parsers.cc: strParseInt, strParseStrFromList) applied by the
// game to values of worldmap.txt, party.txt and ai.txt (integer lists, named-constant lists).
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <vector>
#include "common.h"
#include "string_parsers.h"
using namespace fallout;

static const char* kList[] = { "none", "low", "medium", "high", "always" };

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    // The parsers operate on NUL-terminated, mutable C strings: config values, which configRead
    // reads from lines of at most CONFIG_FILE_MAX_LINE_LENGTH (256) bytes (config.cc), so a value
    // (and the key copied out of it into the caller's buffer) is shorter than 256 bytes.
    if (size > 255) return -1;
    std::vector<char> buf(data, data + size);
    buf.push_back('\0');
    std::vector<char> work = buf;
    char* p;
    int value;
    // strParseKeyValue and strParseIntWithKey are deliberately not called: on any segment without
    // the delimiter that ends the string (e.g. the 1-byte input "a") they run atoi() one byte past
    // the terminating NUL (string_parsers.cc:260 and :204), so every input would stop on that one
    // bug and nothing else would be fuzzed. Reported in the PR as a finding.
    p = work.data();
    for (int i = 0; i < 64 && *p != '\0'; i++) {
        if (strParseInt(&p, &value) == -1) break;
    }
    work = buf;
    p = work.data();
    for (int i = 0; i < 64 && *p != '\0'; i++) {
        if (strParseStrFromList(&p, &value, kList, 5) == -1) break;
    }
    return 0;
}
