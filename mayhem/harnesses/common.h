// Shared helpers for the fallout2-ce harnesses. The engine's loaders take paths (relative paths
// resolve against the cwd when no DAT archive is mounted, xfile.cc:xfileOpen), so each process
// works in its own private scratch directory under $TMPDIR and writes the input there.
#ifndef FALLOUT2_FUZZ_COMMON_H
#define FALLOUT2_FUZZ_COMMON_H
#include <stddef.h>
#include <stdint.h>
#include <set>

// Creates (once) a private scratch dir under $TMPDIR (default /tmp) and chdirs into it.
void fuzzEnterScratchDir();
// Writes data to the relative path (creating parent dirs). Returns false on I/O error.
bool fuzzWriteFile(const char* path, const uint8_t* data, size_t size);
// Snapshot of open fds / close every fd not in a snapshot. Some loaders leak their stream on a
// parse error (lips.cc "FIXME: stream is not closed"); closing them keeps each input independent
// of the ones before it (otherwise the process runs out of fds and every later open fails).
std::set<int> fuzzOpenFds();
void fuzzCloseNewFds(const std::set<int>& before);
#endif
