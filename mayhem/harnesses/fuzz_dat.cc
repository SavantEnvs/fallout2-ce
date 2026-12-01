// DAT2 archive reader: dbaseOpen (dfile.cc: directory parser), dbaseFindFirstEntry/NextEntry
// (fpattern), and dfileOpen/dfileRead/dfileReadString/dfileSeek over each entry (zlib inflate
// for compressed entries) — what the game does with master.dat / critter.dat / patch000.dat.
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include "common.h"
#include "dfile.h"
using namespace fallout;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    fuzzEnterScratchDir();
    if (!fuzzWriteFile("fuzz.dat", data, size)) return -1;
    DBase* db = dbaseOpen("fuzz.dat");
    if (db == nullptr) return 0;
    DFileFindData fd;
    int entries = 0;
    if (dbaseFindFirstEntry(db, &fd, "*")) {
        do {
            DFile* f = dfileOpen(db, fd.fileName, "rb");
            if (f != nullptr) {
                char buf[4096];
                long sz = dfileGetSize(f);
                size_t total = 0;
                size_t got;
                while (total < (1u << 20) && (got = dfileRead(buf, 1, sizeof(buf), f)) > 0) total += got;
                dfileSeek(f, sz / 2, SEEK_SET);
                dfileReadString(buf, sizeof(buf), f);
                dfileSeek(f, -1, SEEK_END);
                dfileReadChar(f);
                dfileTell(f);
                dfileRewind(f);
                dfileReadChar(f);
                dfileEof(f);
                dfileClose(f);
            }
        } while (++entries < 64 && dbaseFindNextEntry(db, &fd));
        dbaseFindClose(db, &fd);
    }
    dbaseClose(db);
    return 0;
}
