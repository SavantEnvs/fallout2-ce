// Functional oracle for the fallout2-ce loaders the harnesses fuzz: known input -> known output.
// Each check prints "PASS <name>" or "FAIL <name>"; mayhem/test.sh counts them.
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include "harnesses/common.h"
#include "config.h"
#include "memory_manager.h"
#include "message.h"
#include "pcx.h"
#include "string_parsers.h"
using namespace fallout;

static int failures = 0;
static void check(const char* name, bool ok)
{
    printf("%s %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok) failures++;
}
static bool put(const char* path, const std::string& s)
{
    return fuzzWriteFile(path, (const uint8_t*)s.data(), s.size());
}

static void testMessages()
{
    put("text/english/t.msg", "{100}{}{Hello, wanderer.}\n# comment\n{101}{voice1}{Second\nline}\n{205}{}{War never changes.}\n");
    MessageList ml;
    messageListInit(&ml);
    bool loaded = messageListLoad(&ml, "t.msg");
    check("msg_load", loaded && ml.entries_num == 3);
    MessageListItem item;
    item.num = 205;
    check("msg_get_205", messageListGetItem(&ml, &item) && strcmp(item.text, "War never changes.") == 0);
    item.num = 101;
    check("msg_get_101_audio", messageListGetItem(&ml, &item) && strcmp(item.audio, "voice1") == 0
            && strncmp(item.text, "Second", 6) == 0);
    item.num = 102;
    check("msg_missing", !messageListGetItem(&ml, &item));
    check("msg_getmsg", strcmp(getmsg(&ml, &item, 100), "Hello, wanderer.") == 0);
    messageListFree(&ml);
    // A field longer than the 1024-byte field buffer must be rejected, not truncated.
    put("text/english/long.msg", "{1}{}{" + std::string(2000, 'x') + "}\n");
    messageListInit(&ml);
    check("msg_field_too_long", !messageListLoad(&ml, "long.msg"));
    messageListFree(&ml);
}

static void testConfig()
{
    put("t.ini", "[system]\nlanguage = german \nmaster_dat=master.dat\n\n[sound]\nmusic_volume=12345\nlist=1,2,3\nflag=1\nratio=2.5\n");
    Config c;
    configInit(&c);
    check("cfg_read", configRead(&c, "t.ini", false));
    char* s = nullptr;
    check("cfg_string_trim", configGetString(&c, "system", "language", &s) && strcmp(s, "german") == 0);
    int v = 0;
    check("cfg_int", configGetInt(&c, "sound", "music_volume", &v) && v == 12345);
    int arr[3] = { 0, 0, 0 };
    check("cfg_intlist", configGetIntList(&c, "sound", "list", arr, 3) && arr[0] == 1 && arr[1] == 2 && arr[2] == 3);
    double d = 0;
    check("cfg_double", configGetDouble(&c, "sound", "ratio", &d) && d == 2.5);
    check("cfg_missing", !configGetString(&c, "system", "nope", &s));
    configSetInt(&c, "sound", "music_volume", 7);
    check("cfg_write", configWrite(&c, "out.ini", false));
    configFree(&c);
    Config c2;
    configInit(&c2);
    configRead(&c2, "out.ini", false);
    v = 0;
    check("cfg_roundtrip", configGetInt(&c2, "sound", "music_volume", &v) && v == 7
            && configGetString(&c2, "system", "master_dat", &s) && strcmp(s, "master.dat") == 0);
    configFree(&c2);
}

static void testStringParsers()
{
    char buf[] = "radius:12, chance:40";
    char* p = buf;
    char key[260];
    int v = -1;
    bool ok = strParseKeyValue(&p, key, &v, ":") == 0 && strcmp(key, "radius") == 0 && v == 12;
    ok = ok && strParseKeyValue(&p, key, &v, ":") == 0 && strcmp(key, "chance") == 0 && v == 40;
    check("strparse_keyvalue", ok);
    char buf2[] = "7, 42";
    p = buf2;
    ok = strParseInt(&p, &v) == 0 && v == 7 && strParseInt(&p, &v) == 0 && v == 42;
    check("strparse_int", ok);
    const char* list[] = { "low", "medium", "high" };
    char buf3[] = "high";
    p = buf3;
    check("strparse_list", strParseStrFromList(&p, &v, list, 3) == 0 && v == 2);
}

static void testPcx()
{
    // 4x2, 8 bpp, 1 plane, RLE: row0 = run of 4 x 0x05, row1 = literals 1,2,3,4; then palette.
    std::string f(128, '\0');
    f[0] = 10; f[1] = 5; f[2] = 1; f[3] = 8;
    f[8] = 3; f[10] = 1;          // xmax=3, ymax=1
    f[65] = 1; f[66] = 4;          // planes=1, bytesPerLine=4
    f += std::string("\xC4\x05", 2);
    f += std::string("\x01\x02\x03\x04", 4);
    f += '\x0C';
    for (int i = 0; i < 256; i++) { f += (char)i; f += (char)(255 - i); f += (char)(i / 2); }
    put("t.pcx", f);
    int w = 0, h = 0;
    unsigned char pal[768];
    unsigned char* px = pcxRead("t.pcx", &w, &h, pal);
    bool ok = px != nullptr && w == 4 && h == 2 && px[0] == 5 && px[3] == 5 && px[4] == 1 && px[7] == 4;
    check("pcx_decode", ok);
    check("pcx_palette", px != nullptr && pal[3 * 200] == 200 && pal[3 * 200 + 1] == 55 && pal[3 * 200 + 2] == 100);
    if (px != nullptr) internal_free_safe(px, __FILE__, __LINE__);
}

int main()
{
    fuzzEnterScratchDir();
    testMessages();
    testConfig();
    testStringParsers();
    testPcx();
    printf("selftest: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
