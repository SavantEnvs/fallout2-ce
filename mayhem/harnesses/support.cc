#include "common.h"

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <string>

namespace fallout {
// Defined in src/win32.cc next to main(), which the harnesses do not link.
bool gProgramIsActive = false;
} // namespace fallout

void fuzzEnterScratchDir()
{
    static bool done = false;
    if (done) return;
    const char* tmp = getenv("TMPDIR");
    if (tmp == nullptr || *tmp == '\0') tmp = "/tmp";
    std::string tmpl = std::string(tmp) + "/fallout2-fuzz.XXXXXX";
    char* dir = mkdtemp(&tmpl[0]);
    if (dir == nullptr || chdir(dir) != 0) {
        perror("fallout2 harness: scratch dir");
        abort();
    }
    done = true;
}

bool fuzzWriteFile(const char* path, const uint8_t* data, size_t size)
{
    std::string p(path);
    for (size_t i = 1; i < p.size(); i++) {
        if (p[i] == '/') {
            std::string d = p.substr(0, i);
            if (mkdir(d.c_str(), 0700) != 0 && errno != EEXIST) return false;
        }
    }
    FILE* f = fopen(path, "wb");
    if (f == nullptr) return false;
    bool ok = size == 0 || fwrite(data, 1, size, f) == size;
    return fclose(f) == 0 && ok;
}

std::set<int> fuzzOpenFds()
{
    std::set<int> fds;
    DIR* d = opendir("/proc/self/fd");
    if (d == nullptr) return fds;
    int self = dirfd(d);
    while (struct dirent* e = readdir(d)) {
        if (e->d_name[0] == '.') continue;
        int fd = atoi(e->d_name);
        if (fd != self) fds.insert(fd);
    }
    closedir(d);
    return fds;
}

void fuzzCloseNewFds(const std::set<int>& before)
{
    for (int fd : fuzzOpenFds()) {
        if (before.count(fd) == 0) close(fd);
    }
}
