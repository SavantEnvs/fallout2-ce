// .MSG message-list parser: messageListLoad (message.cc, incl. _message_load_field, upstream fix
// cd51e0cdd7) + item lookup + the badword filter, the way the game loads text\<lang>\game\*.msg.
#include <stdint.h>
#include <stddef.h>
#include "common.h"
#include "message.h"
using namespace fallout;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    fuzzEnterScratchDir();
    // messageListLoad opens "text\<language>\<path>" (default language "english").
    if (!fuzzWriteFile("text/english/fuzz.msg", data, size)) return -1;
    MessageList ml;
    if (!messageListInit(&ml)) return 0;
    if (messageListLoad(&ml, "fuzz.msg")) {
        MessageListItem item;
        for (int i = 0; i < ml.entries_num && i < 64; i++) {
            item.num = ml.entries[i].num;
            messageListGetItem(&ml, &item);
        }
        for (int id : { 0, 1, 100, 1000 }) getmsg(&ml, &item, id);
        messageListFilterGenderWords(&ml, 1);
        messageListFilterBadwords(&ml);
    }
    messageListFree(&ml);
    return 0;
}
