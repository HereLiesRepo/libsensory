/* A scripted scene, printed as the text a game would draw: a radar with a
 * glyph for each sound, the closed captions, and subtitles.
 *
 *   cc radar_demo.c -o radar_demo -lm && ./radar_demo
 */
#define LIBSENSORY_IMPLEMENTATION
#include "../libsensory.h"

#include <stdio.h>
#include <string.h>

#define W 21
#define H 11

static ls_vec3 v3(float x, float y, float z)
{
    ls_vec3 r;
    r.x = x; r.y = y; r.z = z;
    return r;
}

static char glyph_char(int g)
{
    static const char c[] = "FB*SAVHWND";
    return (g >= 0 && g < 10) ? c[g] : '.';
}

static void draw(const ls_context *ctx, float t)
{
    char grid[H][W + 1];
    size_t i;
    int r, k;
    for (r = 0; r < H; r++) {
        memset(grid[r], ' ', W);
        grid[r][W] = '\0';
    }
    for (k = 0; k < W; k++) grid[0][k] = grid[H - 1][k] = '-';
    for (r = 0; r < H; r++) grid[r][0] = grid[r][W - 1] = '|';
    grid[H / 2][W / 2] = '^'; /* the player, facing up */
    for (i = 0; i < ls_cue_count(ctx); i++) {
        const ls_cue *c = &ls_cues(ctx)[i];
        int x = (int)((c->radar_x + 1.0f) * 0.5f * (float)(W - 3) + 1.5f);
        int y = (int)((1.0f - c->radar_y) * 0.5f * (float)(H - 3) + 1.5f);
        if (c->nondirectional) continue;
        grid[y][x] = glyph_char(c->glyph);
    }
    printf("t=%.1fs\n", (double)t);
    for (r = 0; r < H; r++) printf("  %s\n", grid[r]);
    for (i = 0; i < ls_cue_count(ctx); i++) {
        char buf[128];
        ls_cue_describe(&ls_cues(ctx)[i], buf, sizeof buf);
        printf("  cue %-48s urgency %.2f\n", buf, (double)ls_cues(ctx)[i].urgency);
    }
    for (i = 0; i < ls_caption_count(ctx); i++) {
        const ls_caption *c = &ls_captions(ctx)[i];
        if (c->speaker)
            printf("  caption %s: %s\n", c->speaker, c->text);
        else
            printf("  caption %s\n", c->text);
    }
    printf("\n");
}

int main(void)
{
    ls_config cfg;
    ls_context *ctx;
    ls_sound_desc d;
    ls_sound_id steps = 0, truck;
    float t;
    int frame;

    ls_config_default(&cfg);
    cfg.auto_captions = 1;
    cfg.max_distance = 40.0f;
    ctx = ls_create(&cfg);
    ls_set_listener(ctx, v3(0, 0, 0), v3(0, 0, -1), v3(0, 1, 0));

    memset(&d, 0, sizeof d);
    d.glyph = -1;
    d.category = LS_CAT_VEHICLE;
    d.position = v3(30, 0, -10);
    d.loudness = 1.0f;
    d.duration = LS_LOOP;
    d.label = "Truck engine";
    truck = ls_emit(ctx, &d);

    for (frame = 0; frame <= 60; frame++) {
        t = (float)frame * 0.1f;
        if (frame % 5 == 0 && t < 4.0f) {
            /* someone sneaking up from behind-left */
            memset(&d, 0, sizeof d);
            d.glyph = -1;
            d.category = LS_CAT_FOOTSTEP;
            d.position = v3(-6.0f + t, 0, 9.0f - 2.0f * t);
            d.loudness = 0.5f;
            d.duration = 0.2f;
            steps = ls_emit(ctx, &d);
        }
        if (frame == 15) {
            memset(&d, 0, sizeof d);
            d.glyph = -1;
            d.category = LS_CAT_GUNFIRE;
            d.position = v3(-15, 2, -15);
            d.loudness = 1.0f;
            d.duration = 0.3f;
            ls_emit(ctx, &d);
        }
        if (frame == 25) {
            memset(&d, 0, sizeof d);
            d.glyph = -1;
            d.category = LS_CAT_VOICE;
            d.flags = LS_FLAG_NONDIRECTIONAL | LS_FLAG_NO_CUE;
            d.loudness = 1.0f;
            d.duration = 2.0f;
            d.speaker = "Radio";
            d.caption = "Contact behind you!";
            ls_emit(ctx, &d);
        }
        if (frame == 40) ls_stop(ctx, truck);
        ls_move(ctx, truck, v3(30.0f - 2.0f * t, 0, -10));
        ls_update(ctx, 0.1f);
        if (frame % 10 == 0) draw(ctx, t);
    }
    (void)steps;
    ls_destroy(ctx);
    return 0;
}
