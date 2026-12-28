// Exercise the patched memory reader, including an offset that must be rejected
// before adding it to the input address. No decoded audio or output device needed.
#include <assert.h>
#include <limits.h>
#include <external/stb_vorbis.c>

int main(void) {
    unsigned char data[8] = {0};
    stb_vorbis f = {0};
    f.stream_start = f.stream = data;
    f.stream_end = data + sizeof data;
    f.stream_len = sizeof data;
    assert(set_file_offset(&f, 7) && f.stream == data + 7);
    assert(!set_file_offset(&f, 8) && f.eof && f.stream == data + 8);
    assert(!set_file_offset(&f, UINT_MAX) && f.eof && f.stream == data + 8);
    assert(set_file_offset(&f, 0) && !f.eof && f.stream == data);
}
