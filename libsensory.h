/*
 * libsensory.h - turn game sound into things you can see.
 *
 * Copyright (c) 2026 HereLiesRepo. Free for free games under PolyForm
 * Noncommercial 1.0.0 (LICENSE.md); a game that makes money needs a paid
 * commercial license (COMMERCIAL.md).
 *
 * A single-file, drop-in C library for deaf and hard-of-hearing players.
 * The game tells libsensory about the sounds it plays (where they are, how
 * loud, what kind) and every frame libsensory hands back:
 *
 *   - cues: which direction each audible sound comes from, how loud it is,
 *     how far away, whether it is behind, above or below the player, a glyph
 *     shape for its kind, and where to draw it on a radar or on the edge of
 *     the screen;
 *   - captions: subtitles for speech and, if wanted, closed captions for
 *     sounds ("[Footsteps, behind you to the left, close]"), each with the
 *     direction it came from and a display time set by reading speed.
 *
 * For games that give no sound events (an overlay, a mod, a recording),
 * ls_mix_analyze reads the final stereo mix and reports level, left/right
 * direction, low/mid/high balance and sudden sounds.
 *
 * Usage: in exactly ONE C or C++ file write
 *
 *     #define LIBSENSORY_IMPLEMENTATION
 *     #include "libsensory.h"
 *
 * and include it normally everywhere else. Needs only the C standard
 * library and libm. Nothing in it has a fixed count limit: sounds, cues and
 * captions grow as needed (override LS_REALLOC / LS_FREE to use your own
 * allocator).
 *
 * Coordinates: the game's own world units and axes. Tell libsensory where
 * the listener is, which way it faces and which way is up, and whether the
 * engine is right-handed (OpenGL, Godot, Blender: forward x up = right) or
 * left-handed (Unity, Unreal, Direct3D: up x forward = right).
 *
 * Listener-relative sounds (LS_FLAG_RELATIVE) use listener space:
 * x = right, y = up, z = ahead.
 */
#ifndef LIBSENSORY_H
#define LIBSENSORY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define LS_VERSION_MAJOR 0
#define LS_VERSION_MINOR 1
#define LS_VERSION_PATCH 0

typedef struct ls_vec3 { float x, y, z; } ls_vec3;

typedef uint32_t ls_sound_id; /* 0 is never a valid id */

typedef enum ls_category {
    LS_CAT_FOOTSTEP = 0,
    LS_CAT_GUNFIRE,
    LS_CAT_EXPLOSION,
    LS_CAT_VOICE,
    LS_CAT_ALERT,     /* alarms, warnings, incoming danger */
    LS_CAT_VEHICLE,
    LS_CAT_ITEM,      /* doors, pickups, switches, interactions */
    LS_CAT_AMBIENT,
    LS_CAT_MUSIC,
    LS_CAT_OTHER,
    LS_CAT_COUNT      /* number of categories, not a limit on sounds */
} ls_category;

typedef enum ls_glyph {
    LS_GLYPH_FOOTPRINT = 0,
    LS_GLYPH_BURST,
    LS_GLYPH_STAR,
    LS_GLYPH_SPEECH,
    LS_GLYPH_EXCLAIM,
    LS_GLYPH_WHEEL,
    LS_GLYPH_HAND,
    LS_GLYPH_WAVE,
    LS_GLYPH_NOTE,
    LS_GLYPH_DOT
} ls_glyph;

typedef enum ls_band { LS_BAND_NEAR = 0, LS_BAND_MID, LS_BAND_FAR } ls_band;

enum {
    LS_RIGHT_HANDED = 0,
    LS_LEFT_HANDED  = 1
};

/* ls_sound_desc.flags */
enum {
    LS_FLAG_RELATIVE       = 1u << 0, /* position is in listener space */
    LS_FLAG_NONDIRECTIONAL = 1u << 1, /* narrator, radio, UI: no direction */
    LS_FLAG_NO_CUE         = 1u << 2  /* caption only, no on-screen cue */
};

#define LS_LOOP (-1.0f) /* ls_sound_desc.duration: plays until ls_stop */

typedef struct ls_config {
    float min_distance;       /* full loudness inside this radius (2) */
    float max_distance;       /* sounds beyond it are not shown (50) */
    float rolloff;            /* inverse-distance rolloff factor (0.5);
                                 gentler than real sound so distant
                                 sounds stay visible */
    float audible_threshold;  /* perceived loudness below which no cue (0.02) */
    float merge_angle;        /* radians; same-kind cues closer than this
                                 merge into one (0.26, about 15 degrees);
                                 0 turns merging off */
    float elevation_angle;    /* radians above/below level that count as
                                 "above"/"below" (0.35, about 20 degrees) */
    float attack;             /* seconds to fade a cue in (0.05) */
    float release;            /* seconds to fade a cue out (0.6) */
    float default_duration;   /* one-shot length when duration is 0 (0.3) */
    float caption_cps;        /* reading speed, characters per second (15) */
    float caption_min_time;   /* shortest caption on screen, seconds (1.5) */
    size_t caption_max_lines; /* 0 = no limit (default); otherwise the
                                 oldest captions give way to new ones */
    int auto_captions;        /* 1 = closed captions for non-speech sounds */
    int handedness;           /* LS_RIGHT_HANDED (default) or LS_LEFT_HANDED */
    float behind_weight;      /* urgency multiplier for sounds behind (1.0)
                                 versus in front (in_front_weight, 0.8):
                                 a deaf player cannot see what is behind */
    float in_front_weight;
    float category_weight[LS_CAT_COUNT]; /* how much each kind matters */
} ls_config;

typedef struct ls_sound_desc {
    ls_vec3 position;
    float loudness;        /* at min_distance; 1 = as loud as a gunshot */
    float duration;        /* seconds; 0 = default one-shot; LS_LOOP = loop */
    ls_category category;
    int glyph;             /* -1 = the category's glyph */
    unsigned flags;
    const char *label;     /* optional name, e.g. "Door"; copied */
    const char *caption;   /* optional subtitle text; copied */
    const char *speaker;   /* optional speaker name; copied */
} ls_sound_desc;

typedef struct ls_cue {
    ls_sound_id id;        /* the loudest sound in this cue */
    ls_category category;
    int glyph;
    const char *label;     /* the sound's label, or NULL */
    float azimuth;         /* radians: 0 ahead, +pi/2 right, -pi/2 left,
                              +-pi behind */
    float elevation;       /* radians, + up */
    float distance;        /* world units */
    float intensity;       /* perceived loudness, 0..1 */
    float alpha;           /* fade envelope, 0..1 */
    float urgency;         /* 0..1; cues are sorted by this, highest first */
    float radar_x, radar_y;/* on a unit radar disc: x right, y ahead */
    float edge_x, edge_y;  /* on the edge of a [-1,1] square, y up = ahead */
    ls_band band;
    int behind, above, below, nondirectional;
    unsigned count;        /* sounds merged into this cue */
} ls_cue;

typedef struct ls_caption {
    const char *speaker;   /* or NULL */
    const char *text;
    ls_sound_id source;
    ls_category category;  /* the source's kind */
    float azimuth;         /* direction of the source, when has_direction */
    int has_direction;
    int is_sound;          /* 1 = a closed caption for a sound, not speech */
    float age, ttl;        /* seconds shown, seconds it stays */
    float alpha;           /* 1, fading to 0 over the last release seconds */
} ls_caption;

typedef struct ls_context ls_context;

void ls_config_default(ls_config *cfg);

ls_context *ls_create(const ls_config *cfg); /* NULL cfg = defaults */
void ls_destroy(ls_context *ctx);
const ls_config *ls_get_config(const ls_context *ctx);

void ls_set_listener(ls_context *ctx, ls_vec3 position, ls_vec3 forward,
                     ls_vec3 up);

ls_sound_id ls_emit(ls_context *ctx, const ls_sound_desc *desc);
int ls_move(ls_context *ctx, ls_sound_id id, ls_vec3 position);
int ls_set_loudness(ls_context *ctx, ls_sound_id id, float loudness);
int ls_stop(ls_context *ctx, ls_sound_id id); /* fades out, then removed */
size_t ls_sound_count(const ls_context *ctx);

void ls_update(ls_context *ctx, float dt);    /* call once per frame */

size_t ls_cue_count(const ls_context *ctx);
const ls_cue *ls_cues(const ls_context *ctx);
size_t ls_caption_count(const ls_context *ctx);
const ls_caption *ls_captions(const ls_context *ctx); /* oldest first */

/* "Footsteps (3), behind you to the left, close". Writes at most cap bytes
 * including the terminating NUL, like snprintf, and returns the full length
 * the text needs (excluding NUL). */
size_t ls_cue_describe(const ls_cue *cue, char *buf, size_t cap);

const char *ls_category_name(ls_category cat);
const char *ls_glyph_name(int glyph);
int ls_category_glyph(ls_category cat);

/* Project a world point with a column-major 4x4 view-projection matrix
 * (OpenGL/glm layout). Returns 1 and the normalised screen point
 * (x right, y up, both -1..1) when the point is on screen. Returns 0 when it
 * is off screen or behind the camera, with the point on the screen edge in
 * the direction to turn, so an arrow can be drawn there. */
int ls_project(const float view_proj[16], ls_vec3 world, float *sx,
               float *sy);

/* ---- Reading the final mix (when the game gives no sound events) ---- */

typedef struct ls_mix {
    float sample_rate;
    float onset_ratio;     /* energy jump that counts as a sudden sound (3) */
    float floor_db;        /* quieter than this is ignored (-55 dBFS) */
    float refractory;      /* seconds between sudden sounds (0.08) */
    float slow_time;       /* seconds the background level averages (0.4) */
    /* running state */
    float low_state, high_state, slow_energy, prev_energy, since_onset;
    float a_low, a_high;
} ls_mix;

typedef struct ls_mix_frame {
    float level_db;        /* dBFS, -120 for silence */
    float pan;             /* -1 all left .. +1 all right */
    float low, mid, high;  /* share of energy below ~250 Hz, between, and
                              above ~4 kHz; they sum to 1 when not silent */
    int onset;             /* 1 = a sudden sound started in this block */
} ls_mix_frame;

void ls_mix_init(ls_mix *mix, float sample_rate);
void ls_mix_analyze(ls_mix *mix, const int16_t *interleaved_stereo,
                    size_t frames, ls_mix_frame *out);
/* Emit a short cue for a sudden sound found in the mix. Stereo cannot tell
 * front from back, so the cue is placed in the front half, left or right by
 * the pan. Returns 0 when the frame has no onset. */
ls_sound_id ls_emit_from_mix(ls_context *ctx, const ls_mix_frame *frame);

#ifdef __cplusplus
}
#endif

#endif /* LIBSENSORY_H */

/* ===================================================================== */

#ifdef LIBSENSORY_IMPLEMENTATION
#ifndef LIBSENSORY_IMPLEMENTATION_DONE
#define LIBSENSORY_IMPLEMENTATION_DONE

#include <math.h>
#include <string.h>

#ifndef LS_REALLOC
#include <stdlib.h>
#define LS_REALLOC(p, n) realloc((p), (n))
#define LS_FREE(p) free(p)
#endif

#define LS__PI 3.14159265358979323846f

typedef struct ls__sound {
    ls_sound_id id;
    ls_vec3 pos;
    float loudness;
    float duration;
    float age;
    float stop_age;
    float alpha;
    ls_category cat;
    int glyph;
    unsigned flags;
    int stopped;
    int auto_captioned;
    char *label;
} ls__sound;

typedef struct ls__cand {
    size_t sound;  /* index into sounds */
    size_t merged; /* index of the cue it ended up in */
    ls_cue cue;
} ls__cand;

struct ls_context {
    ls_config cfg;
    ls_vec3 lpos, lright, lup, lfwd;
    ls__sound *sounds;
    size_t nsounds, capsounds;
    ls__cand *cands, *scratch;
    size_t capcands, capscratch;
    ls_cue *cues;
    size_t ncues, capcues;
    ls_caption *caps;
    size_t ncaps, capcaps;
    ls_sound_id next_id;
};

static int ls__grow(void **arr, size_t *cap, size_t need, size_t elem)
{
    size_t ncap;
    void *p;
    if (need <= *cap) return 1;
    ncap = *cap ? *cap : 16;
    while (ncap < need) {
        if (ncap > ((size_t)-1) / 2 / elem) return 0;
        ncap *= 2;
    }
    p = LS_REALLOC(*arr, ncap * elem);
    if (!p) return 0;
    *arr = p;
    *cap = ncap;
    return 1;
}

static char *ls__strdup(const char *s)
{
    size_t n;
    char *d;
    if (!s) return NULL;
    n = strlen(s) + 1;
    d = (char *)LS_REALLOC(NULL, n);
    if (d) memcpy(d, s, n);
    return d;
}

static float ls__clampf(float v, float lo, float hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

static ls_vec3 ls__v(float x, float y, float z)
{
    ls_vec3 r;
    r.x = x; r.y = y; r.z = z;
    return r;
}
static ls_vec3 ls__sub(ls_vec3 a, ls_vec3 b) { return ls__v(a.x - b.x, a.y - b.y, a.z - b.z); }
static float ls__dot(ls_vec3 a, ls_vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static ls_vec3 ls__cross(ls_vec3 a, ls_vec3 b)
{
    return ls__v(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
                 a.x * b.y - a.y * b.x);
}
static ls_vec3 ls__scale(ls_vec3 a, float s) { return ls__v(a.x * s, a.y * s, a.z * s); }
static ls_vec3 ls__norm(ls_vec3 a, ls_vec3 fallback)
{
    float l = sqrtf(ls__dot(a, a));
    if (!(l > 1e-12f)) return fallback;
    return ls__scale(a, 1.0f / l);
}

void ls_config_default(ls_config *c)
{
    if (!c) return;
    memset(c, 0, sizeof *c);
    c->min_distance = 2.0f;
    c->max_distance = 50.0f;
    c->rolloff = 0.5f;
    c->audible_threshold = 0.02f;
    c->merge_angle = 0.26f;
    c->elevation_angle = 0.35f;
    c->attack = 0.05f;
    c->release = 0.6f;
    c->default_duration = 0.3f;
    c->caption_cps = 15.0f;
    c->caption_min_time = 1.5f;
    c->caption_max_lines = 0;
    c->auto_captions = 0;
    c->handedness = LS_RIGHT_HANDED;
    c->behind_weight = 1.0f;
    c->in_front_weight = 0.8f;
    c->category_weight[LS_CAT_FOOTSTEP] = 0.75f;
    c->category_weight[LS_CAT_GUNFIRE] = 0.95f;
    c->category_weight[LS_CAT_EXPLOSION] = 1.0f;
    c->category_weight[LS_CAT_VOICE] = 0.6f;
    c->category_weight[LS_CAT_ALERT] = 0.9f;
    c->category_weight[LS_CAT_VEHICLE] = 0.65f;
    c->category_weight[LS_CAT_ITEM] = 0.45f;
    c->category_weight[LS_CAT_AMBIENT] = 0.1f;
    c->category_weight[LS_CAT_MUSIC] = 0.1f;
    c->category_weight[LS_CAT_OTHER] = 0.5f;
}

static void ls__listener_basis(ls_context *ctx, ls_vec3 fwd, ls_vec3 up)
{
    ls_vec3 f = ls__norm(fwd, ls__v(0.0f, 0.0f, -1.0f));
    ls_vec3 u, r;
    /* make up perpendicular to forward */
    u = ls__sub(up, ls__scale(f, ls__dot(up, f)));
    u = ls__norm(u, fabsf(f.y) < 0.9f ? ls__v(0.0f, 1.0f, 0.0f)
                                      : ls__v(0.0f, 0.0f, 1.0f));
    u = ls__norm(ls__sub(u, ls__scale(f, ls__dot(u, f))), u);
    if (ctx->cfg.handedness == LS_LEFT_HANDED)
        r = ls__cross(u, f);
    else
        r = ls__cross(f, u);
    ctx->lfwd = f;
    ctx->lup = u;
    ctx->lright = ls__norm(r, ls__v(1.0f, 0.0f, 0.0f));
}

ls_context *ls_create(const ls_config *cfg)
{
    ls_context *ctx = (ls_context *)LS_REALLOC(NULL, sizeof *ctx);
    if (!ctx) return NULL;
    memset(ctx, 0, sizeof *ctx);
    if (cfg) ctx->cfg = *cfg;
    else ls_config_default(&ctx->cfg);
    if (!(ctx->cfg.min_distance > 0.0f)) ctx->cfg.min_distance = 1e-3f;
    if (ctx->cfg.max_distance < ctx->cfg.min_distance)
        ctx->cfg.max_distance = ctx->cfg.min_distance;
    ctx->next_id = 1;
    ctx->lpos = ls__v(0.0f, 0.0f, 0.0f);
    ls__listener_basis(ctx, ls__v(0.0f, 0.0f, ctx->cfg.handedness == LS_LEFT_HANDED ? 1.0f : -1.0f),
                       ls__v(0.0f, 1.0f, 0.0f));
    return ctx;
}

static void ls__free_caption(ls_caption *c)
{
    LS_FREE((void *)c->speaker);
    LS_FREE((void *)c->text);
}

void ls_destroy(ls_context *ctx)
{
    size_t i;
    if (!ctx) return;
    for (i = 0; i < ctx->nsounds; i++) LS_FREE(ctx->sounds[i].label);
    for (i = 0; i < ctx->ncaps; i++) ls__free_caption(&ctx->caps[i]);
    LS_FREE(ctx->sounds);
    LS_FREE(ctx->cands);
    LS_FREE(ctx->scratch);
    LS_FREE(ctx->cues);
    LS_FREE(ctx->caps);
    LS_FREE(ctx);
}

const ls_config *ls_get_config(const ls_context *ctx)
{
    return ctx ? &ctx->cfg : NULL;
}

void ls_set_listener(ls_context *ctx, ls_vec3 position, ls_vec3 forward,
                     ls_vec3 up)
{
    if (!ctx) return;
    ctx->lpos = position;
    ls__listener_basis(ctx, forward, up);
}

static ls__sound *ls__find(ls_context *ctx, ls_sound_id id)
{
    size_t i;
    if (!ctx || !id) return NULL;
    for (i = 0; i < ctx->nsounds; i++)
        if (ctx->sounds[i].id == id) return &ctx->sounds[i];
    return NULL;
}

/* listener-space direction of a sound: x right, y up, z ahead */
static ls_vec3 ls__local(const ls_context *ctx, const ls__sound *s)
{
    ls_vec3 d;
    if (s->flags & LS_FLAG_RELATIVE) return s->pos;
    d = ls__sub(s->pos, ctx->lpos);
    return ls__v(ls__dot(d, ctx->lright), ls__dot(d, ctx->lup),
                 ls__dot(d, ctx->lfwd));
}

static size_t ls__textlen(const char *s) { return s ? strlen(s) : 0; }

static float ls__caption_ttl(const ls_context *ctx, const char *text,
                             float duration)
{
    float t = ctx->cfg.caption_cps > 0.0f
                  ? (float)ls__textlen(text) / ctx->cfg.caption_cps
                  : 0.0f;
    if (t < ctx->cfg.caption_min_time) t = ctx->cfg.caption_min_time;
    if (duration > t) t = duration;
    return t;
}

static int ls__add_caption(ls_context *ctx, const char *speaker,
                           const char *text, ls_sound_id src,
                           ls_category cat, int has_dir, float az,
                           int is_sound, float ttl)
{
    ls_caption *c;
    if (!ls__grow((void **)&ctx->caps, &ctx->capcaps, ctx->ncaps + 1,
                  sizeof *ctx->caps))
        return 0;
    c = &ctx->caps[ctx->ncaps];
    memset(c, 0, sizeof *c);
    c->text = ls__strdup(text);
    if (!c->text) return 0;
    c->speaker = speaker ? ls__strdup(speaker) : NULL;
    if (speaker && !c->speaker) {
        LS_FREE((void *)c->text);
        return 0;
    }
    c->source = src;
    c->category = cat;
    c->has_direction = has_dir;
    c->azimuth = az;
    c->is_sound = is_sound;
    c->ttl = ttl;
    c->alpha = 1.0f;
    ctx->ncaps++;
    if (ctx->cfg.caption_max_lines > 0 &&
        ctx->ncaps > ctx->cfg.caption_max_lines) {
        size_t drop = ctx->ncaps - ctx->cfg.caption_max_lines, i;
        for (i = 0; i < drop; i++) ls__free_caption(&ctx->caps[i]);
        memmove(ctx->caps, ctx->caps + drop,
                (ctx->ncaps - drop) * sizeof *ctx->caps);
        ctx->ncaps -= drop;
    }
    return 1;
}

ls_sound_id ls_emit(ls_context *ctx, const ls_sound_desc *desc)
{
    ls__sound *s;
    ls_sound_id id;
    if (!ctx || !desc) return 0;
    if ((unsigned)desc->category >= (unsigned)LS_CAT_COUNT) return 0;
    if (!ls__grow((void **)&ctx->sounds, &ctx->capsounds, ctx->nsounds + 1,
                  sizeof *ctx->sounds))
        return 0;
    id = ctx->next_id++;
    if (ctx->next_id == 0) ctx->next_id = 1;
    s = &ctx->sounds[ctx->nsounds];
    memset(s, 0, sizeof *s);
    s->id = id;
    s->pos = desc->position;
    s->loudness = desc->loudness < 0.0f ? 0.0f : desc->loudness;
    s->duration = desc->duration < 0.0f ? LS_LOOP
                  : desc->duration == 0.0f ? ctx->cfg.default_duration
                                           : desc->duration;
    s->cat = desc->category;
    s->glyph = desc->glyph >= 0 ? desc->glyph : ls_category_glyph(desc->category);
    s->flags = desc->flags;
    s->label = ls__strdup(desc->label);
    if (desc->label && !s->label) return 0;
    ctx->nsounds++;

    if (desc->caption && desc->caption[0]) {
        int nondir = (desc->flags & LS_FLAG_NONDIRECTIONAL) != 0;
        ls_vec3 l = ls__local(ctx, s);
        float az = atan2f(l.x, l.z);
        ls__add_caption(ctx, desc->speaker, desc->caption, id, s->cat,
                        !nondir, az,
                        0, ls__caption_ttl(ctx, desc->caption,
                                           s->duration > 0.0f ? s->duration : 0.0f));
    }
    return id;
}

int ls_move(ls_context *ctx, ls_sound_id id, ls_vec3 position)
{
    ls__sound *s = ls__find(ctx, id);
    if (!s) return 0;
    s->pos = position;
    return 1;
}

int ls_set_loudness(ls_context *ctx, ls_sound_id id, float loudness)
{
    ls__sound *s = ls__find(ctx, id);
    if (!s) return 0;
    s->loudness = loudness < 0.0f ? 0.0f : loudness;
    return 1;
}

int ls_stop(ls_context *ctx, ls_sound_id id)
{
    ls__sound *s = ls__find(ctx, id);
    if (!s) return 0;
    if (!s->stopped) {
        s->stopped = 1;
        s->stop_age = s->age;
    }
    return 1;
}

size_t ls_sound_count(const ls_context *ctx) { return ctx ? ctx->nsounds : 0; }

static float ls__angle_diff(float a, float b)
{
    float d = fabsf(a - b);
    while (d > LS__PI) d = fabsf(d - 2.0f * LS__PI);
    return d;
}

static int ls__cand_cmp(const ls__cand *a, const ls__cand *b)
{
    if (a->cue.urgency > b->cue.urgency) return -1;
    if (a->cue.urgency < b->cue.urgency) return 1;
    if (a->cue.id < b->cue.id) return -1;
    if (a->cue.id > b->cue.id) return 1;
    return 0;
}

/* stable bottom-up merge sort, n log n, no recursion; tmp holds n */
static void ls__sort_cands(ls__cand *c, ls__cand *tmp, size_t n)
{
    size_t width, lo;
    ls__cand *src = c, *dst = tmp;
    if (n < 2) return;
    for (width = 1; width < n; width *= 2) {
        for (lo = 0; lo < n; lo += 2 * width) {
            size_t mid = lo + width < n ? lo + width : n;
            size_t hi = lo + 2 * width < n ? lo + 2 * width : n;
            size_t a = lo, b = mid, k = lo;
            while (a < mid && b < hi)
                dst[k++] = ls__cand_cmp(&src[b], &src[a]) < 0 ? src[b++] : src[a++];
            while (a < mid) dst[k++] = src[a++];
            while (b < hi) dst[k++] = src[b++];
        }
        { ls__cand *t = src; src = dst; dst = t; }
    }
    if (src != c) memcpy(c, src, n * sizeof *c);
}

static void ls__fill_cue(const ls_context *ctx, const ls__sound *s,
                         ls_cue *cue)
{
    const ls_config *cfg = &ctx->cfg;
    ls_vec3 l = ls__local(ctx, s);
    float dist = sqrtf(ls__dot(l, l));
    float horiz = sqrtf(l.x * l.x + l.z * l.z);
    float eff = dist < cfg->min_distance ? cfg->min_distance : dist;
    float gain = cfg->min_distance /
                 (cfg->min_distance + cfg->rolloff * (eff - cfg->min_distance));
    float rad, m, w;
    memset(cue, 0, sizeof *cue);
    cue->id = s->id;
    cue->category = s->cat;
    cue->glyph = s->glyph;
    cue->label = s->label;
    cue->count = 1;
    cue->alpha = s->alpha;
    cue->nondirectional = (s->flags & LS_FLAG_NONDIRECTIONAL) != 0;
    if (cue->nondirectional) {
        dist = 0.0f;
        gain = 1.0f;
        l = ls__v(0.0f, 0.0f, 1.0f);
        horiz = 1.0f;
    }
    cue->distance = dist;
    cue->intensity = ls__clampf(s->loudness * gain, 0.0f, 1.0f);
    if (dist < 1e-6f) {
        cue->azimuth = 0.0f;
        cue->elevation = 0.0f;
    } else {
        cue->azimuth = atan2f(l.x, l.z);
        cue->elevation = atan2f(l.y, horiz);
    }
    cue->behind = !cue->nondirectional && fabsf(cue->azimuth) > LS__PI * 0.5f;
    cue->above = cue->elevation > cfg->elevation_angle;
    cue->below = cue->elevation < -cfg->elevation_angle;
    rad = cfg->max_distance > 0.0f ? ls__clampf(dist / cfg->max_distance, 0.0f, 1.0f) : 0.0f;
    cue->band = rad < 0.2f ? LS_BAND_NEAR : rad < 0.5f ? LS_BAND_MID : LS_BAND_FAR;
    cue->radar_x = sinf(cue->azimuth) * rad;
    cue->radar_y = cosf(cue->azimuth) * rad;
    cue->edge_x = sinf(cue->azimuth);
    cue->edge_y = cosf(cue->azimuth);
    m = fabsf(cue->edge_x) > fabsf(cue->edge_y) ? fabsf(cue->edge_x) : fabsf(cue->edge_y);
    if (m > 1e-6f) {
        cue->edge_x /= m;
        cue->edge_y /= m;
    }
    w = cfg->category_weight[s->cat] *
        (cue->behind ? cfg->behind_weight : cfg->in_front_weight);
    cue->urgency = ls__clampf(w * cue->intensity, 0.0f, 1.0f);
}

void ls_update(ls_context *ctx, float dt)
{
    size_t i, w, nc = 0;
    const ls_config *cfg;
    if (!ctx) return;
    cfg = &ctx->cfg;
    if (dt < 0.0f) dt = 0.0f;

    /* age sounds, fade, drop finished ones (order kept) */
    for (i = 0, w = 0; i < ctx->nsounds; i++) {
        ls__sound *s = &ctx->sounds[i];
        float in, out = 1.0f;
        s->age += dt;
        if (!s->stopped && s->duration >= 0.0f && s->age >= s->duration) {
            s->stopped = 1;
            s->stop_age = s->duration;
        }
        in = cfg->attack > 0.0f ? ls__clampf(s->age / cfg->attack, 0.0f, 1.0f) : 1.0f;
        if (s->stopped)
            out = cfg->release > 0.0f
                      ? 1.0f - (s->age - s->stop_age) / cfg->release
                      : 0.0f;
        if (s->stopped && out <= 0.0f) {
            LS_FREE(s->label);
            continue;
        }
        s->alpha = in < out ? in : out;
        if (w != i) ctx->sounds[w] = *s;
        w++;
    }
    ctx->nsounds = w;

    /* candidate cues */
    if (!ls__grow((void **)&ctx->cands, &ctx->capcands, ctx->nsounds,
                  sizeof *ctx->cands) ||
        !ls__grow((void **)&ctx->scratch, &ctx->capscratch, ctx->nsounds,
                  sizeof *ctx->scratch)) {
        ctx->ncues = 0;
        return;
    }
    for (i = 0; i < ctx->nsounds; i++) {
        ls__sound *s = &ctx->sounds[i];
        ls__cand *c;
        if (s->flags & LS_FLAG_NO_CUE) continue;
        c = &ctx->cands[nc];
        ls__fill_cue(ctx, s, &c->cue);
        if (!c->cue.nondirectional && c->cue.distance > cfg->max_distance) continue;
        if (c->cue.intensity < cfg->audible_threshold) continue;
        c->sound = i;
        nc++;
    }
    ls__sort_cands(ctx->cands, ctx->scratch, nc);

    /* merge same-kind cues that point the same way */
    if (!ls__grow((void **)&ctx->cues, &ctx->capcues, nc, sizeof *ctx->cues)) {
        ctx->ncues = 0;
        return;
    }
    ctx->ncues = 0;
    for (i = 0; i < nc; i++) {
        ls__cand *cd = &ctx->cands[i];
        const ls_cue *c = &cd->cue;
        size_t j;
        int merged = 0;
        if (cfg->merge_angle > 0.0f) {
            for (j = 0; j < ctx->ncues; j++) {
                ls_cue *o = &ctx->cues[j];
                if (o->category != c->category || o->nondirectional != c->nondirectional)
                    continue;
                if (ls__angle_diff(o->azimuth, c->azimuth) > cfg->merge_angle)
                    continue;
                if (fabsf(o->elevation - c->elevation) > cfg->merge_angle)
                    continue;
                o->count++;
                if (c->alpha > o->alpha) o->alpha = c->alpha;
                cd->merged = j;
                merged = 1;
                break;
            }
        }
        if (!merged) {
            cd->merged = ctx->ncues;
            ctx->cues[ctx->ncues++] = *c;
        }
    }

    /* closed captions for sounds the first time they are heard */
    if (cfg->auto_captions) {
        for (i = 0; i < nc; i++) {
            ls__sound *s = &ctx->sounds[ctx->cands[i].sound];
            const ls_cue *c = &ctx->cues[ctx->cands[i].merged];
            size_t j, need;
            int dup = 0;
            char *text;
            if (s->auto_captioned || s->cat == LS_CAT_VOICE ||
                s->cat == LS_CAT_AMBIENT || s->cat == LS_CAT_MUSIC)
                continue;
            s->auto_captioned = 1;
            for (j = 0; j < ctx->ncaps; j++) {
                const ls_caption *k = &ctx->caps[j];
                if (k->is_sound && k->category == s->cat &&
                    k->has_direction == !c->nondirectional &&
                    ls__angle_diff(k->azimuth, c->azimuth) <= cfg->merge_angle) {
                    dup = 1;
                    break;
                }
            }
            if (dup) continue;
            need = ls_cue_describe(c, NULL, 0);
            text = (char *)LS_REALLOC(NULL, need + 3);
            if (!text) continue;
            text[0] = '[';
            ls_cue_describe(c, text + 1, need + 1);
            text[need + 1] = ']';
            text[need + 2] = '\0';
            ls__add_caption(ctx, NULL, text, s->id, s->cat,
                            !c->nondirectional, c->azimuth, 1, ls__caption_ttl(ctx, text, 0.0f));
            LS_FREE(text);
        }
    }

    /* age captions, follow moving speakers, drop expired */
    for (i = 0, w = 0; i < ctx->ncaps; i++) {
        ls_caption *c = &ctx->caps[i];
        const ls__sound *s;
        c->age += dt;
        if (c->age >= c->ttl) {
            ls__free_caption(c);
            continue;
        }
        s = ls__find(ctx, c->source);
        if (s && c->has_direction) {
            ls_vec3 l = ls__local(ctx, s);
            if (l.x != 0.0f || l.z != 0.0f) c->azimuth = atan2f(l.x, l.z);
        }
        c->alpha = cfg->release > 0.0f
                       ? ls__clampf((c->ttl - c->age) / cfg->release, 0.0f, 1.0f)
                       : 1.0f;
        if (w != i) ctx->caps[w] = *c;
        w++;
    }
    ctx->ncaps = w;
}

size_t ls_cue_count(const ls_context *ctx) { return ctx ? ctx->ncues : 0; }
const ls_cue *ls_cues(const ls_context *ctx) { return ctx ? ctx->cues : NULL; }
size_t ls_caption_count(const ls_context *ctx) { return ctx ? ctx->ncaps : 0; }
const ls_caption *ls_captions(const ls_context *ctx) { return ctx ? ctx->caps : NULL; }

const char *ls_category_name(ls_category cat)
{
    static const char *const names[LS_CAT_COUNT] = {
        "Footsteps", "Gunfire", "Explosion", "Voice", "Alert",
        "Vehicle", "Item", "Ambient sound", "Music", "Sound"};
    if ((unsigned)cat >= (unsigned)LS_CAT_COUNT) return "Sound";
    return names[cat];
}

int ls_category_glyph(ls_category cat)
{
    static const int glyphs[LS_CAT_COUNT] = {
        LS_GLYPH_FOOTPRINT, LS_GLYPH_BURST, LS_GLYPH_STAR, LS_GLYPH_SPEECH,
        LS_GLYPH_EXCLAIM, LS_GLYPH_WHEEL, LS_GLYPH_HAND, LS_GLYPH_WAVE,
        LS_GLYPH_NOTE, LS_GLYPH_DOT};
    if ((unsigned)cat >= (unsigned)LS_CAT_COUNT) return LS_GLYPH_DOT;
    return glyphs[cat];
}

const char *ls_glyph_name(int glyph)
{
    static const char *const names[] = {"footprint", "burst", "star",
                                        "speech", "exclaim", "wheel",
                                        "hand", "wave", "note", "dot"};
    if (glyph < 0 || (size_t)glyph >= sizeof names / sizeof names[0])
        return "dot";
    return names[glyph];
}

typedef struct ls__buf {
    char *p;
    size_t cap, len;
} ls__buf;

static void ls__put(ls__buf *b, const char *s)
{
    size_t n = strlen(s);
    if (b->cap > 0 && b->len < b->cap - 1) {
        size_t room = b->cap - 1 - b->len;
        memcpy(b->p + b->len, s, n < room ? n : room);
    }
    b->len += n;
}

static void ls__put_uint(ls__buf *b, unsigned v)
{
    char tmp[24];
    size_t n = 0, i;
    char out[24];
    do {
        tmp[n++] = (char)('0' + v % 10u);
        v /= 10u;
    } while (v);
    for (i = 0; i < n; i++) out[i] = tmp[n - 1 - i];
    out[n] = '\0';
    ls__put(b, out);
}

static const char *ls__direction_words(float az)
{
    float deg = az * (180.0f / LS__PI);
    float a = fabsf(deg);
    int right = deg >= 0.0f;
    if (a <= 22.5f) return "ahead";
    if (a <= 67.5f) return right ? "ahead to the right" : "ahead to the left";
    if (a <= 112.5f) return right ? "to your right" : "to your left";
    if (a <= 157.5f) return right ? "behind you to the right" : "behind you to the left";
    return "behind you";
}

size_t ls_cue_describe(const ls_cue *cue, char *buf, size_t cap)
{
    ls__buf b;
    b.p = buf;
    b.cap = buf ? cap : 0;
    b.len = 0;
    if (!cue) {
        if (buf && cap) buf[0] = '\0';
        return 0;
    }
    ls__put(&b, cue->label ? cue->label : ls_category_name(cue->category));
    if (cue->count > 1) {
        ls__put(&b, " (");
        ls__put_uint(&b, cue->count);
        ls__put(&b, ")");
    }
    if (!cue->nondirectional) {
        ls__put(&b, ", ");
        ls__put(&b, ls__direction_words(cue->azimuth));
        if (cue->above) ls__put(&b, ", above");
        if (cue->below) ls__put(&b, ", below");
        ls__put(&b, cue->band == LS_BAND_NEAR ? ", close"
                    : cue->band == LS_BAND_MID ? ", mid-range"
                                               : ", far");
    }
    if (b.cap > 0) b.p[b.len < b.cap ? b.len : b.cap - 1] = '\0';
    return b.len;
}

int ls_project(const float m[16], ls_vec3 p, float *sx, float *sy)
{
    float cx, cy, cw, nx, ny, mm;
    int on = 0;
    if (!m) return 0;
    cx = m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12];
    cy = m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13];
    cw = m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15];
    if (cw > 1e-6f) {
        nx = cx / cw;
        ny = cy / cw;
        if (fabsf(nx) <= 1.0f && fabsf(ny) <= 1.0f) on = 1;
    } else {
        /* behind the camera: turn the way the point lies */
        nx = cx;
        ny = cy;
        if (fabsf(nx) < 1e-6f && fabsf(ny) < 1e-6f) ny = -1.0f;
    }
    if (!on) {
        mm = fabsf(nx) > fabsf(ny) ? fabsf(nx) : fabsf(ny);
        if (mm > 1e-12f) {
            nx /= mm;
            ny /= mm;
        }
    }
    if (sx) *sx = nx;
    if (sy) *sy = ny;
    return on;
}

void ls_mix_init(ls_mix *mix, float sample_rate)
{
    if (!mix) return;
    memset(mix, 0, sizeof *mix);
    mix->sample_rate = sample_rate > 0.0f ? sample_rate : 48000.0f;
    mix->onset_ratio = 3.0f;
    mix->floor_db = -55.0f;
    mix->refractory = 0.08f;
    mix->slow_time = 0.4f;
    mix->a_low = 1.0f - expf(-2.0f * LS__PI * 250.0f / mix->sample_rate);
    mix->a_high = 1.0f - expf(-2.0f * LS__PI * 4000.0f / mix->sample_rate);
    mix->since_onset = 1e9f;
}

void ls_mix_analyze(ls_mix *mix, const int16_t *x, size_t frames,
                    ls_mix_frame *out)
{
    double el = 0.0, er = 0.0, elow = 0.0, emid = 0.0, ehigh = 0.0, e, tot;
    float rl, rr, block_s, k;
    size_t i;
    if (!out) return;
    memset(out, 0, sizeof *out);
    out->level_db = -120.0f;
    if (!mix || !x || frames == 0) return;
    for (i = 0; i < frames; i++) {
        float l = (float)x[2 * i] / 32768.0f;
        float r = (float)x[2 * i + 1] / 32768.0f;
        float mono = 0.5f * (l + r), low, high, mid;
        mix->low_state += mix->a_low * (mono - mix->low_state);
        mix->high_state += mix->a_high * (mono - mix->high_state);
        low = mix->low_state;
        high = mono - mix->high_state;
        mid = mix->high_state - mix->low_state;
        el += (double)l * l;
        er += (double)r * r;
        elow += (double)low * low;
        emid += (double)mid * mid;
        ehigh += (double)high * high;
    }
    e = (el + er) / (2.0 * (double)frames);
    out->level_db = e > 1e-12 ? (float)(10.0 * log10(e)) : -120.0f;
    rl = (float)sqrt(el / (double)frames);
    rr = (float)sqrt(er / (double)frames);
    out->pan = (rl + rr) > 1e-9f ? (rr - rl) / (rr + rl) : 0.0f;
    tot = elow + emid + ehigh;
    if (tot > 1e-15) {
        out->low = (float)(elow / tot);
        out->mid = (float)(emid / tot);
        out->high = (float)(ehigh / tot);
    }
    block_s = (float)frames / mix->sample_rate;
    mix->since_onset += block_s;
    /* a sudden sound jumps above both the background and the block
       before it, so a sound that keeps going is not counted again */
    if (out->level_db > mix->floor_db &&
        (float)e > mix->onset_ratio * (mix->slow_energy > mix->prev_energy
                                           ? mix->slow_energy
                                           : mix->prev_energy) &&
        mix->since_onset >= mix->refractory) {
        out->onset = 1;
        mix->since_onset = 0.0f;
    }
    k = mix->slow_time > 0.0f ? ls__clampf(block_s / mix->slow_time, 0.0f, 1.0f) : 1.0f;
    mix->slow_energy += ((float)e - mix->slow_energy) * k;
    mix->prev_energy = (float)e;
}

ls_sound_id ls_emit_from_mix(ls_context *ctx, const ls_mix_frame *f)
{
    ls_sound_desc d;
    float az, dist, loud;
    if (!ctx || !f || !f->onset) return 0;
    memset(&d, 0, sizeof d);
    az = asinf(ls__clampf(f->pan, -1.0f, 1.0f));
    dist = ctx->cfg.min_distance;
    d.position = ls__v(sinf(az) * dist, 0.0f, cosf(az) * dist);
    loud = ls__clampf((f->level_db + 60.0f) / 60.0f, 0.0f, 1.0f);
    d.loudness = loud;
    d.duration = 0.0f;
    d.category = LS_CAT_OTHER;
    d.glyph = LS_GLYPH_WAVE;
    d.flags = LS_FLAG_RELATIVE;
    d.label = f->low > 0.6f ? "Low rumble"
              : f->high > 0.5f ? "High-pitched sound"
                               : "Sound";
    return ls_emit(ctx, &d);
}

#endif /* LIBSENSORY_IMPLEMENTATION_DONE */
#endif /* LIBSENSORY_IMPLEMENTATION */
