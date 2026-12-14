/* Tests for libsensory. Each check prints its name on failure; the run ends
 * with "libsensory tests: N checks, F failures" and exits nonzero on any
 * failure. */
#define LIBSENSORY_IMPLEMENTATION
#include "../libsensory.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int checks = 0, failures = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        checks++;                                                            \
        if (!(cond)) {                                                       \
            failures++;                                                      \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);  \
        }                                                                    \
    } while (0)

#define NEAR(a, b, eps) (fabsf((float)(a) - (float)(b)) <= (eps))
#define PI_F 3.14159265f

static ls_vec3 v3(float x, float y, float z)
{
    ls_vec3 r;
    r.x = x; r.y = y; r.z = z;
    return r;
}

static ls_sound_desc snd(ls_category cat, float x, float y, float z,
                         float loud, float dur)
{
    ls_sound_desc d;
    memset(&d, 0, sizeof d);
    d.position = v3(x, y, z);
    d.loudness = loud;
    d.duration = dur;
    d.category = cat;
    d.glyph = -1;
    return d;
}

/* single sound, one frame, return its cue (or NULL) */
static const ls_cue *one_cue(ls_context *ctx, ls_sound_desc d)
{
    ls_emit(ctx, &d);
    ls_update(ctx, 0.1f);
    return ls_cue_count(ctx) ? &ls_cues(ctx)[0] : NULL;
}

static void test_directions_right_handed(void)
{
    ls_context *ctx = ls_create(NULL);
    const ls_cue *c;
    /* default listener: origin, facing -z, y up (OpenGL style) */
    c = one_cue(ctx, snd(LS_CAT_FOOTSTEP, 5, 0, 0, 1, 0.5f));
    CHECK(c && NEAR(c->azimuth, PI_F / 2, 1e-4f));
    CHECK(c && !c->behind && c->radar_x > 0.0f);
    ls_destroy(ctx);

    ctx = ls_create(NULL);
    c = one_cue(ctx, snd(LS_CAT_FOOTSTEP, 0, 0, 5, 1, 0.5f));
    CHECK(c && c->behind && NEAR(fabsf(c->azimuth), PI_F, 1e-4f));
    CHECK(c && c->edge_y < -0.99f);
    ls_destroy(ctx);

    ctx = ls_create(NULL);
    c = one_cue(ctx, snd(LS_CAT_FOOTSTEP, -5, 0, -5, 1, 0.5f));
    CHECK(c && NEAR(c->azimuth, -PI_F / 4, 1e-4f));
    CHECK(c && NEAR(c->edge_x, -1.0f, 1e-4f) && NEAR(c->edge_y, 1.0f, 1e-4f));
    ls_destroy(ctx);

    ctx = ls_create(NULL);
    c = one_cue(ctx, snd(LS_CAT_FOOTSTEP, 0, 5, -5, 1, 0.5f));
    CHECK(c && c->above && !c->below && NEAR(c->elevation, PI_F / 4, 1e-4f));
    ls_destroy(ctx);

    ctx = ls_create(NULL);
    c = one_cue(ctx, snd(LS_CAT_FOOTSTEP, 0, -5, -5, 1, 0.5f));
    CHECK(c && c->below && !c->above);
    ls_destroy(ctx);
}

static void test_directions_left_handed_and_turned(void)
{
    ls_config cfg;
    ls_context *ctx;
    const ls_cue *c;
    ls_config_default(&cfg);
    cfg.handedness = LS_LEFT_HANDED;
    /* Unity: forward +z, up +y, right +x */
    ctx = ls_create(&cfg);
    ls_set_listener(ctx, v3(0, 0, 0), v3(0, 0, 1), v3(0, 1, 0));
    c = one_cue(ctx, snd(LS_CAT_FOOTSTEP, 5, 0, 0, 1, 0.5f));
    CHECK(c && NEAR(c->azimuth, PI_F / 2, 1e-4f));
    ls_destroy(ctx);

    /* right-handed listener at (10,0,10) facing +x: right is +z */
    ctx = ls_create(NULL);
    ls_set_listener(ctx, v3(10, 0, 10), v3(1, 0, 0), v3(0, 1, 0));
    c = one_cue(ctx, snd(LS_CAT_FOOTSTEP, 10, 0, 15, 1, 0.5f));
    CHECK(c && NEAR(c->azimuth, PI_F / 2, 1e-4f) && NEAR(c->distance, 5, 1e-4f));
    ls_destroy(ctx);

    /* an up vector not perpendicular to forward is straightened */
    ctx = ls_create(NULL);
    ls_set_listener(ctx, v3(0, 0, 0), v3(0, 0, -1), v3(0, 1, -0.5f));
    c = one_cue(ctx, snd(LS_CAT_FOOTSTEP, 5, 0, 0, 1, 0.5f));
    CHECK(c && NEAR(c->azimuth, PI_F / 2, 1e-4f) && NEAR(c->elevation, 0, 1e-4f));
    ls_destroy(ctx);
}

static void test_loudness_and_range(void)
{
    float prev = 2.0f;
    int d;
    for (d = 1; d <= 40; d += 3) {
        ls_context *ctx = ls_create(NULL);
        const ls_cue *c = one_cue(ctx, snd(LS_CAT_GUNFIRE, 0, 0, -(float)d, 1, 0.5f));
        CHECK(c != NULL);
        if (c) {
            CHECK(c->intensity <= prev);
            prev = c->intensity;
        }
        ls_destroy(ctx);
    }
    {
        ls_context *ctx = ls_create(NULL);
        const ls_cue *c = one_cue(ctx, snd(LS_CAT_GUNFIRE, 0, 0, -60, 1, 0.5f));
        CHECK(c == NULL); /* beyond max_distance */
        ls_destroy(ctx);
    }
    {
        ls_context *ctx = ls_create(NULL);
        const ls_cue *c = one_cue(ctx, snd(LS_CAT_FOOTSTEP, 0, 0, -30, 0.1f, 0.5f));
        CHECK(c == NULL); /* too quiet to hear at that distance */
        ls_destroy(ctx);
    }
    {
        ls_context *ctx = ls_create(NULL);
        const ls_cue *c = one_cue(ctx, snd(LS_CAT_FOOTSTEP, 0, 0, -0.5f, 0.5f, 0.5f));
        CHECK(c && NEAR(c->intensity, 0.5f, 1e-5f) && c->band == LS_BAND_NEAR);
        ls_destroy(ctx);
    }
}

static void test_envelope_and_lifetime(void)
{
    ls_context *ctx = ls_create(NULL);
    ls_sound_desc d = snd(LS_CAT_EXPLOSION, 0, 0, -5, 1, 0.5f);
    ls_sound_id id = ls_emit(ctx, &d);
    int i, seen_full = 0;
    CHECK(id != 0);
    ls_update(ctx, 0.025f);
    CHECK(ls_cue_count(ctx) == 1 && NEAR(ls_cues(ctx)[0].alpha, 0.5f, 1e-4f));
    for (i = 0; i < 10; i++) {
        ls_update(ctx, 0.04f);
        if (ls_cue_count(ctx) && NEAR(ls_cues(ctx)[0].alpha, 1.0f, 1e-5f)) seen_full = 1;
    }
    CHECK(seen_full);
    /* past duration: fading */
    ls_update(ctx, 0.2f);
    CHECK(ls_cue_count(ctx) == 1 && ls_cues(ctx)[0].alpha < 1.0f);
    ls_update(ctx, 1.0f);
    CHECK(ls_cue_count(ctx) == 0 && ls_sound_count(ctx) == 0);
    CHECK(!ls_move(ctx, id, v3(0, 0, 0)));
    ls_destroy(ctx);
}

static void test_loop_move_stop(void)
{
    ls_context *ctx = ls_create(NULL);
    ls_sound_desc d = snd(LS_CAT_VEHICLE, 10, 0, 0, 1, LS_LOOP);
    ls_sound_id id = ls_emit(ctx, &d);
    int i;
    for (i = 0; i < 100; i++) ls_update(ctx, 0.1f);
    CHECK(ls_cue_count(ctx) == 1 && NEAR(ls_cues(ctx)[0].azimuth, PI_F / 2, 1e-4f));
    CHECK(ls_move(ctx, id, v3(-10, 0, 0)));
    ls_update(ctx, 0.1f);
    CHECK(ls_cue_count(ctx) == 1 && NEAR(ls_cues(ctx)[0].azimuth, -PI_F / 2, 1e-4f));
    CHECK(ls_set_loudness(ctx, id, 0.0f));
    ls_update(ctx, 0.1f);
    CHECK(ls_cue_count(ctx) == 0 && ls_sound_count(ctx) == 1);
    CHECK(ls_set_loudness(ctx, id, 1.0f));
    CHECK(ls_stop(ctx, id));
    ls_update(ctx, 0.3f);
    CHECK(ls_cue_count(ctx) == 1 && ls_cues(ctx)[0].alpha < 1.0f);
    ls_update(ctx, 0.4f);
    CHECK(ls_sound_count(ctx) == 0);
    CHECK(!ls_stop(ctx, id) && !ls_stop(ctx, 0) && !ls_stop(NULL, id));
    ls_destroy(ctx);
}

static void test_merging(void)
{
    ls_context *ctx = ls_create(NULL);
    ls_sound_desc d;
    const ls_cue *c;
    size_t i;
    int found_left = 0;
    d = snd(LS_CAT_FOOTSTEP, 5, 0, 0, 1, 1); ls_emit(ctx, &d);
    d = snd(LS_CAT_FOOTSTEP, 5, 0, 0.5f, 0.9f, 1); ls_emit(ctx, &d);
    d = snd(LS_CAT_FOOTSTEP, 5, 0, -0.5f, 0.8f, 1); ls_emit(ctx, &d);
    d = snd(LS_CAT_FOOTSTEP, -5, 0, 0, 1, 1); ls_emit(ctx, &d);
    d = snd(LS_CAT_ITEM, 5, 0, 0, 1, 1); ls_emit(ctx, &d);
    ls_update(ctx, 0.1f);
    CHECK(ls_cue_count(ctx) == 3);
    for (i = 0; i < ls_cue_count(ctx); i++) {
        c = &ls_cues(ctx)[i];
        if (c->category == LS_CAT_FOOTSTEP && c->azimuth > 0) CHECK(c->count == 3);
        if (c->category == LS_CAT_FOOTSTEP && c->azimuth < 0) {
            CHECK(c->count == 1);
            found_left = 1;
        }
        if (c->category == LS_CAT_ITEM) CHECK(c->count == 1);
    }
    CHECK(found_left);
    ls_destroy(ctx);

    {
        ls_config cfg;
        ls_config_default(&cfg);
        cfg.merge_angle = 0.0f;
        ctx = ls_create(&cfg);
        d = snd(LS_CAT_FOOTSTEP, 5, 0, 0, 1, 1); ls_emit(ctx, &d);
        d = snd(LS_CAT_FOOTSTEP, 5, 0, 0.5f, 1, 1); ls_emit(ctx, &d);
        ls_update(ctx, 0.1f);
        CHECK(ls_cue_count(ctx) == 2);
        ls_destroy(ctx);
    }
}

static void test_urgency_order(void)
{
    ls_context *ctx = ls_create(NULL);
    ls_sound_desc d;
    const ls_cue *c;
    d = snd(LS_CAT_FOOTSTEP, 0, 0, -3, 1, 1); ls_emit(ctx, &d);
    d = snd(LS_CAT_AMBIENT, 0, 0, -2, 1, 1); ls_emit(ctx, &d);
    d = snd(LS_CAT_EXPLOSION, 0, 0, 10, 1, 1); ls_emit(ctx, &d);
    ls_update(ctx, 0.1f);
    CHECK(ls_cue_count(ctx) == 3);
    c = ls_cues(ctx);
    CHECK(c[0].category == LS_CAT_FOOTSTEP || c[0].category == LS_CAT_EXPLOSION);
    CHECK(c[2].category == LS_CAT_AMBIENT);
    CHECK(c[0].urgency >= c[1].urgency && c[1].urgency >= c[2].urgency);
    ls_destroy(ctx);

    /* same sound, behind outranks ahead */
    ctx = ls_create(NULL);
    d = snd(LS_CAT_FOOTSTEP, 0, 0, -5, 1, 1); ls_emit(ctx, &d);
    d = snd(LS_CAT_FOOTSTEP, 0, 0, 5, 1, 1); ls_emit(ctx, &d);
    ls_update(ctx, 0.1f);
    CHECK(ls_cue_count(ctx) == 2 && ls_cues(ctx)[0].behind);
    ls_destroy(ctx);
}

static void test_describe(void)
{
    ls_context *ctx = ls_create(NULL);
    ls_sound_desc d;
    char buf[128], small[8];
    size_t n;
    d = snd(LS_CAT_FOOTSTEP, -3, 0, 3, 1, 1); ls_emit(ctx, &d);
    d = snd(LS_CAT_FOOTSTEP, -3, 0, 3.2f, 1, 1); ls_emit(ctx, &d);
    ls_update(ctx, 0.1f);
    CHECK(ls_cue_count(ctx) == 1);
    n = ls_cue_describe(&ls_cues(ctx)[0], buf, sizeof buf);
    CHECK(strcmp(buf, "Footsteps (2), behind you to the left, close") == 0);
    CHECK(n == strlen(buf));
    CHECK(ls_cue_describe(&ls_cues(ctx)[0], NULL, 0) == n);
    CHECK(ls_cue_describe(&ls_cues(ctx)[0], small, sizeof small) == n);
    CHECK(strcmp(small, "Footste") == 0);
    ls_destroy(ctx);

    ctx = ls_create(NULL);
    d = snd(LS_CAT_ITEM, 0, 10, -10, 1, 1);
    d.label = "Door";
    ls_emit(ctx, &d);
    ls_update(ctx, 0.1f);
    ls_cue_describe(&ls_cues(ctx)[0], buf, sizeof buf);
    CHECK(strcmp(buf, "Door, ahead, above, mid-range") == 0);
    ls_destroy(ctx);

    ctx = ls_create(NULL);
    d = snd(LS_CAT_VOICE, 0, 0, 0, 1, 1);
    d.flags = LS_FLAG_NONDIRECTIONAL;
    ls_emit(ctx, &d);
    ls_update(ctx, 0.1f);
    ls_cue_describe(&ls_cues(ctx)[0], buf, sizeof buf);
    CHECK(strcmp(buf, "Voice") == 0 && ls_cues(ctx)[0].nondirectional);
    ls_destroy(ctx);
}

static void test_captions(void)
{
    ls_config cfg;
    ls_context *ctx = ls_create(NULL);
    ls_sound_desc d = snd(LS_CAT_VOICE, 5, 0, 0, 1, 2.0f);
    ls_sound_id id;
    const ls_caption *c;
    int i;
    d.speaker = "Ava";
    d.caption = "Cover me, I'm going in.";
    id = ls_emit(ctx, &d);
    CHECK(ls_caption_count(ctx) == 1);
    c = ls_captions(ctx);
    CHECK(strcmp(c->speaker, "Ava") == 0 && strcmp(c->text, "Cover me, I'm going in.") == 0);
    CHECK(c->has_direction && NEAR(c->azimuth, PI_F / 2, 1e-4f) && !c->is_sound);
    CHECK(c->ttl >= 2.0f && c->source == id);
    /* the speaker moves; the caption follows */
    ls_move(ctx, id, v3(-5, 0, 0));
    ls_update(ctx, 0.1f);
    CHECK(NEAR(ls_captions(ctx)[0].azimuth, -PI_F / 2, 1e-4f));
    for (i = 0; i < 40; i++) ls_update(ctx, 0.1f);
    CHECK(ls_caption_count(ctx) == 0);
    ls_destroy(ctx);

    /* long text stays longer: reading speed */
    ctx = ls_create(NULL);
    d = snd(LS_CAT_VOICE, 0, 0, -1, 1, 0.5f);
    d.caption = "This is a much longer line of dialogue that takes a while to read on screen.";
    ls_emit(ctx, &d);
    CHECK(NEAR(ls_captions(ctx)[0].ttl, (float)strlen(d.caption) / 15.0f, 1e-4f));
    ls_destroy(ctx);

    /* a limit when the game asks for one ... */
    ls_config_default(&cfg);
    cfg.caption_max_lines = 3;
    ctx = ls_create(&cfg);
    for (i = 0; i < 5; i++) {
        char line[32];
        sprintf(line, "line %d", i);
        d = snd(LS_CAT_VOICE, 0, 0, -1, 1, 1);
        d.caption = line;
        ls_emit(ctx, &d);
    }
    CHECK(ls_caption_count(ctx) == 3 && strcmp(ls_captions(ctx)[0].text, "line 2") == 0);
    ls_destroy(ctx);

    /* ... and none by default */
    ctx = ls_create(NULL);
    for (i = 0; i < 5000; i++) {
        d = snd(LS_CAT_VOICE, 0, 0, -1, 1, 1);
        d.caption = "x";
        ls_emit(ctx, &d);
    }
    CHECK(ls_caption_count(ctx) == 5000);
    ls_destroy(ctx);
}

static void test_auto_captions(void)
{
    ls_config cfg;
    ls_context *ctx;
    ls_sound_desc d;
    ls_config_default(&cfg);
    cfg.auto_captions = 1;
    ctx = ls_create(&cfg);
    d = snd(LS_CAT_GUNFIRE, 0, 0, 5, 1, 0.2f); ls_emit(ctx, &d);
    d = snd(LS_CAT_GUNFIRE, 0.2f, 0, 5, 1, 0.2f); ls_emit(ctx, &d); /* same place */
    d = snd(LS_CAT_AMBIENT, 0, 0, -2, 1, 0.2f); ls_emit(ctx, &d);   /* not captioned */
    ls_update(ctx, 0.05f);
    CHECK(ls_caption_count(ctx) == 1);
    CHECK(ls_caption_count(ctx) && ls_captions(ctx)[0].is_sound &&
          strcmp(ls_captions(ctx)[0].text, "[Gunfire (2), behind you, close]") == 0);
    ls_update(ctx, 0.05f); /* heard again: not captioned twice */
    CHECK(ls_caption_count(ctx) == 1);
    ls_destroy(ctx);
}

static void test_many_sounds_no_limit(void)
{
    ls_context *ctx = ls_create(NULL);
    ls_sound_desc d;
    int i;
    ls_config cfg;
    for (i = 0; i < 100000; i++) {
        d = snd(LS_CAT_OTHER, (float)(i % 17) - 8.0f, 0, (float)(i % 13) - 6.5f, 1, 5);
        CHECK(ls_emit(ctx, &d) == (ls_sound_id)(i + 1));
    }
    ls_update(ctx, 0.1f);
    CHECK(ls_sound_count(ctx) == 100000);
    CHECK(ls_cue_count(ctx) > 0);
    ls_destroy(ctx);

    /* without merging, every audible sound gets its own cue */
    ls_config_default(&cfg);
    cfg.merge_angle = 0.0f;
    ctx = ls_create(&cfg);
    for (i = 0; i < 20000; i++) {
        d = snd(LS_CAT_OTHER, 3, 0, 0, 1, 5);
        ls_emit(ctx, &d);
    }
    ls_update(ctx, 0.1f);
    CHECK(ls_cue_count(ctx) == 20000);
    ls_destroy(ctx);
}

static void test_project(void)
{
    /* perspective, 90 degree fov, aspect 1, near 0.1, far 100, camera at
       origin looking down -z (column-major) */
    float n = 0.1f, f = 100.0f, m[16];
    float sx, sy;
    memset(m, 0, sizeof m);
    m[0] = 1.0f;
    m[5] = 1.0f;
    m[10] = (f + n) / (n - f);
    m[11] = -1.0f;
    m[14] = 2.0f * f * n / (n - f);
    CHECK(ls_project(m, v3(0, 0, -5), &sx, &sy) == 1 && NEAR(sx, 0, 1e-5f) && NEAR(sy, 0, 1e-5f));
    CHECK(ls_project(m, v3(2, 1, -5), &sx, &sy) == 1 && NEAR(sx, 0.4f, 1e-5f) && NEAR(sy, 0.2f, 1e-5f));
    CHECK(ls_project(m, v3(10, 0, -5), &sx, &sy) == 0 && NEAR(sx, 1, 1e-5f) && NEAR(sy, 0, 1e-5f));
    CHECK(ls_project(m, v3(0, 0, 5), &sx, &sy) == 0 && NEAR(sx, 0, 1e-5f) && NEAR(sy, -1, 1e-5f));
    CHECK(ls_project(m, v3(-3, 0, 5), &sx, &sy) == 0 && NEAR(sx, -1, 1e-5f));
    CHECK(ls_project(NULL, v3(0, 0, 0), &sx, &sy) == 0);
}

static void fill_tone(int16_t *buf, size_t frames, float hz, float amp_l,
                      float amp_r, float rate)
{
    size_t i;
    for (i = 0; i < frames; i++) {
        float s = sinf(2.0f * PI_F * hz * (float)i / rate);
        buf[2 * i] = (int16_t)(s * amp_l * 32000.0f);
        buf[2 * i + 1] = (int16_t)(s * amp_r * 32000.0f);
    }
}

static void test_mix(void)
{
    enum { RATE = 48000, BLOCK = 1024 };
    static int16_t buf[2 * BLOCK];
    ls_mix mix;
    ls_mix_frame fr;
    ls_context *ctx;
    int i, onsets = 0;

    ls_mix_init(&mix, RATE);
    fill_tone(buf, BLOCK, 1000, 1, 0, RATE);
    ls_mix_analyze(&mix, buf, BLOCK, &fr);
    CHECK(fr.pan < -0.99f && fr.level_db > -10.0f);

    ls_mix_init(&mix, RATE);
    fill_tone(buf, BLOCK, 1000, 0.1f, 0.9f, RATE);
    ls_mix_analyze(&mix, buf, BLOCK, &fr);
    CHECK(NEAR(fr.pan, 0.8f, 0.01f));

    ls_mix_init(&mix, RATE);
    fill_tone(buf, BLOCK, 60, 1, 1, RATE);
    for (i = 0; i < 4; i++) ls_mix_analyze(&mix, buf, BLOCK, &fr);
    CHECK(fr.low > 0.6f && fr.low > fr.high);
    ls_mix_init(&mix, RATE);
    fill_tone(buf, BLOCK, 12000, 1, 1, RATE);
    for (i = 0; i < 4; i++) ls_mix_analyze(&mix, buf, BLOCK, &fr);
    CHECK(fr.high > 0.5f && fr.high > fr.low);

    /* silence, then a bang on the right, then the same level holding */
    ls_mix_init(&mix, RATE);
    memset(buf, 0, sizeof buf);
    for (i = 0; i < 20; i++) {
        ls_mix_analyze(&mix, buf, BLOCK, &fr);
        onsets += fr.onset;
    }
    CHECK(onsets == 0 && fr.level_db == -120.0f);
    fill_tone(buf, BLOCK, 800, 0.2f, 1.0f, RATE);
    ls_mix_analyze(&mix, buf, BLOCK, &fr);
    CHECK(fr.onset == 1 && fr.pan > 0.5f);
    ctx = ls_create(NULL);
    CHECK(ls_emit_from_mix(ctx, &fr) != 0);
    ls_update(ctx, 0.05f);
    CHECK(ls_cue_count(ctx) == 1 && ls_cues(ctx)[0].azimuth > 0.5f && !ls_cues(ctx)[0].behind);
    onsets = 0;
    for (i = 0; i < 30; i++) {
        ls_mix_analyze(&mix, buf, BLOCK, &fr);
        onsets += fr.onset;
    }
    CHECK(onsets == 0); /* steady sound is not a new bang */
    fr.onset = 0;
    CHECK(ls_emit_from_mix(ctx, &fr) == 0);
    ls_destroy(ctx);
}

static void test_bad_input(void)
{
    ls_context *ctx = ls_create(NULL);
    ls_sound_desc d = snd(LS_CAT_COUNT, 0, 0, 0, 1, 1);
    ls_mix_frame fr;
    CHECK(ls_emit(ctx, &d) == 0);
    CHECK(ls_emit(ctx, NULL) == 0 && ls_emit(NULL, &d) == 0);
    CHECK(ls_cue_count(NULL) == 0 && ls_cues(NULL) == NULL);
    CHECK(ls_cue_describe(NULL, NULL, 0) == 0);
    ls_update(NULL, 1.0f);
    ls_update(ctx, -1.0f);
    ls_destroy(NULL);
    ls_mix_analyze(NULL, NULL, 0, &fr);
    CHECK(fr.level_db == -120.0f && fr.onset == 0);
    CHECK(strcmp(ls_category_name((ls_category)99), "Sound") == 0);
    CHECK(strcmp(ls_glyph_name(LS_GLYPH_SPEECH), "speech") == 0);
    CHECK(strcmp(ls_glyph_name(-3), "dot") == 0);
    ls_destroy(ctx);
}

int main(void)
{
    test_directions_right_handed();
    test_directions_left_handed_and_turned();
    test_loudness_and_range();
    test_envelope_and_lifetime();
    test_loop_move_stop();
    test_merging();
    test_urgency_order();
    test_describe();
    test_captions();
    test_auto_captions();
    test_many_sounds_no_limit();
    test_project();
    test_mix();
    test_bad_input();
    printf("libsensory tests: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
