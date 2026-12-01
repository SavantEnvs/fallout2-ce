// ACM (Interplay) compressed audio decoder: soundDecoderInit (header, subband/level setup) and
// soundDecoderDecode (sound_decoder.cc bitstream unpackers + subband synthesis), the decoder that
// audio.cc / audio_file.cc run over every SOUND\*.ACM speech, music and sfx file. The decoder is
// driven through its own read callback, here over the fuzz input.
//
// Not audioFileOpen(): it does not check soundDecoderInit's result, so every input that is not
// an ACM file (starting with the empty input libFuzzer runs first) dereferences NULL in
// audioFileRead -> soundDecoderDecode (sound_decoder.cc:1082) and the target could never iterate.
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "sound_decoder.h"
using namespace fallout;

namespace {
struct Reader {
    const uint8_t* data;
    size_t size;
    size_t pos;
};
} // namespace

static int readProc(void* opaque, void* buffer, unsigned int size)
{
    Reader* r = static_cast<Reader*>(opaque);
    size_t n = r->size - r->pos;
    if (n > size) n = size;
    memcpy(buffer, r->data + r->pos, n);
    r->pos += n;
    return (int)n;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    Reader r = { data, size, 0 };
    int channels = 0, rate = 0, samples = 0;
    SoundDecoder* d = soundDecoderInit(readProc, &r, &channels, &rate, &samples);
    if (d == nullptr) return 0;
    static unsigned char buf[4096];
    size_t total = 0, got;
    // Bound the decode: the header's sample count may claim gigabytes of output.
    while (total < (1u << 21) && (got = soundDecoderDecode(d, buf, sizeof(buf))) > 0) total += got;
    soundDecoderFree(d);
    return 0;
}
