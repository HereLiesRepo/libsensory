/* Reads a 16-bit stereo PCM WAV and prints the visual cues libsensory would
 * show for it, as if it were a game's final mix.
 * Usage: wav_cues file.wav */
#define LIBSENSORY_IMPLEMENTATION
#include "../libsensory.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t rd32(const unsigned char *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 |
           (uint32_t)p[3] << 24;
}
static uint16_t rd16(const unsigned char *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

int main(int argc, char **argv)
{
    FILE *f;
    unsigned char *data = NULL;
    size_t size = 0, cap = 0, got, pos = 12;
    uint32_t rate = 0;
    const unsigned char *pcm = NULL;
    size_t frames = 0, i, block;
    int16_t *buf;
    ls_mix mix;
    ls_context *ctx;
    if (argc != 2 || !(f = fopen(argv[1], "rb"))) {
        fprintf(stderr, "usage: wav_cues file.wav\n");
        return 2;
    }
    for (;;) { /* read the whole file, any size */
        if (size == cap) {
            unsigned char *p;
            cap = cap ? cap * 2 : 65536;
            p = realloc(data, cap);
            if (!p) return 1;
            data = p;
        }
        got = fread(data + size, 1, cap - size, f);
        size += got;
        if (got == 0) break;
    }
    fclose(f);
    if (size < 12 || memcmp(data, "RIFF", 4) || memcmp(data + 8, "WAVE", 4)) {
        fprintf(stderr, "not a WAV file\n");
        return 1;
    }
    while (pos + 8 <= size) {
        uint32_t len = rd32(data + pos + 4);
        if (!memcmp(data + pos, "fmt ", 4) && len >= 16 && pos + 24 <= size) {
            if (rd16(data + pos + 8) != 1 || rd16(data + pos + 10) != 2 ||
                rd16(data + pos + 22) != 16) {
                fprintf(stderr, "need 16-bit stereo PCM\n");
                return 1;
            }
            rate = rd32(data + pos + 12);
        } else if (!memcmp(data + pos, "data", 4)) {
            pcm = data + pos + 8;
            frames = (len < size - pos - 8 ? len : size - pos - 8) / 4;
        }
        pos += 8 + len + (len & 1u);
    }
    if (!rate || !pcm) {
        fprintf(stderr, "no audio found\n");
        return 1;
    }
    block = rate / 50; /* 20 ms */
    buf = malloc(block * 4);
    if (!buf) return 1;
    ls_mix_init(&mix, (float)rate);
    ctx = ls_create(NULL);
    for (i = 0; i < frames; i += block) {
        size_t n = frames - i < block ? frames - i : block, j;
        ls_mix_frame fr;
        for (j = 0; j < n * 2; j++)
            buf[j] = (int16_t)rd16(pcm + (i * 2 + j) * 2);
        ls_mix_analyze(&mix, buf, n, &fr);
        if (ls_emit_from_mix(ctx, &fr)) {
            ls_update(ctx, 0.0f);
            ls_update(ctx, (float)n / (float)rate);
            if (ls_cue_count(ctx)) {
                char text[128];
                const ls_cue *c = &ls_cues(ctx)[0];
                ls_cue_describe(c, text, sizeof text);
                printf("%6.2fs  %-6.1f dBFS  pan %+.2f  -> %s\n",
                       (double)i / rate, (double)fr.level_db, (double)fr.pan, text);
            }
        } else {
            ls_update(ctx, (float)n / (float)rate);
        }
    }
    ls_destroy(ctx);
    free(buf);
    free(data);
    return 0;
}
