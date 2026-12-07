/* Writes a short 16-bit stereo WAV for wav_cues to read: quiet room tone,
 * three footsteps on the left, a bang on the right, a low rumble in the
 * middle. Usage: make_demo_wav out.wav */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define RATE 48000
#define SECS 4

static void put32(FILE *f, uint32_t v)
{
    fputc((int)(v & 255u), f); fputc((int)((v >> 8) & 255u), f);
    fputc((int)((v >> 16) & 255u), f); fputc((int)((v >> 24) & 255u), f);
}
static void put16(FILE *f, uint16_t v)
{
    fputc(v & 255, f); fputc((v >> 8) & 255, f);
}

int main(int argc, char **argv)
{
    const uint32_t n = RATE * SECS;
    float *l = calloc(n, sizeof *l), *r = calloc(n, sizeof *r);
    uint32_t i, k, seed = 12345u;
    FILE *f;
    if (argc != 2 || !l || !r) {
        fprintf(stderr, "usage: make_demo_wav out.wav\n");
        return 2;
    }
    for (i = 0; i < n; i++) { /* faint noise */
        seed = seed * 1664525u + 1013904223u;
        l[i] = r[i] = ((float)(seed >> 9) / 4194304.0f - 1.0f) * 0.002f;
    }
    for (k = 0; k < 3; k++) { /* footsteps: short clicks, mostly left */
        uint32_t s = (uint32_t)(RATE * (0.5 + 0.4 * k));
        for (i = 0; i < RATE / 20 && s + i < n; i++) {
            float e = expf(-(float)i / (RATE / 200.0f));
            seed = seed * 1664525u + 1013904223u;
            float x = ((float)(seed >> 9) / 4194304.0f - 1.0f) * e * 0.5f;
            l[s + i] += x;
            r[s + i] += x * 0.15f;
        }
    }
    { /* bang on the right at 2.2 s */
        uint32_t s = (uint32_t)(RATE * 2.2);
        for (i = 0; i < RATE / 4 && s + i < n; i++) {
            float e = expf(-(float)i / (RATE / 20.0f));
            seed = seed * 1664525u + 1013904223u;
            float x = ((float)(seed >> 9) / 4194304.0f - 1.0f) * e * 0.9f;
            l[s + i] += x * 0.2f;
            r[s + i] += x;
        }
    }
    { /* low rumble, centre, from 3.0 s */
        uint32_t s = (uint32_t)(RATE * 3.0);
        for (i = 0; s + i < n; i++) {
            float x = sinf(2.0f * 3.14159265f * 45.0f * (float)i / RATE) * 0.6f;
            l[s + i] += x;
            r[s + i] += x;
        }
    }
    f = fopen(argv[1], "wb");
    if (!f) return 1;
    fwrite("RIFF", 1, 4, f); put32(f, 36 + n * 4); fwrite("WAVEfmt ", 1, 8, f);
    put32(f, 16); put16(f, 1); put16(f, 2); put32(f, RATE); put32(f, RATE * 4);
    put16(f, 4); put16(f, 16); fwrite("data", 1, 4, f); put32(f, n * 4);
    for (i = 0; i < n; i++) {
        float a = l[i] > 1 ? 1 : l[i] < -1 ? -1 : l[i];
        float b = r[i] > 1 ? 1 : r[i] < -1 ? -1 : r[i];
        put16(f, (uint16_t)(int16_t)(a * 32767.0f));
        put16(f, (uint16_t)(int16_t)(b * 32767.0f));
    }
    fclose(f);
    free(l); free(r);
    return 0;
}
