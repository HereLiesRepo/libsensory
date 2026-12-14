# libsensory

Turn game sound into things you can see.

libsensory is a single-file C library that game developers drop into a game
so deaf and hard-of-hearing players get what hearing players get from sound:
footsteps behind them, gunfire to the left, a door opening above, a teammate
shouting. Hearing players can tell where a sound is without looking. With
libsensory a deaf player can too.

Each frame the game tells libsensory about the sounds it plays, and gets back:

- **Cues:** the direction of each sound, how loud and how far it is, whether
  it is behind, above or below, a glyph for its kind (footprint, burst,
  speech bubble...), and ready-made positions for a radar, the screen edge,
  or the spot on screen where it is.
- **Captions:** subtitles that point toward who is talking, timed by reading
  speed, and optional closed captions for sounds:
  `[Footsteps (2), behind you to the left, close]`.

Sounds behind the player rank higher by default, because those are the ones
a deaf player cannot see coming. Nearby sounds of the same kind merge into
one cue with a count, so the screen does not fill with clutter.

For a game that gives no sound events (an overlay, a mod, a recording),
`ls_mix_analyze` reads the final stereo mix and reports sudden sounds with
their left/right direction, level and whether they are low or high pitched.

## Use it

Copy `libsensory.h` into your project. In one C or C++ file:

```c
#define LIBSENSORY_IMPLEMENTATION
#include "libsensory.h"
```

Then:

```c
ls_config cfg;
ls_config_default(&cfg);
cfg.auto_captions = 1;                 /* closed captions for sounds */
cfg.handedness = LS_LEFT_HANDED;       /* Unity, Unreal, Direct3D */
ls_context *ls = ls_create(&cfg);

/* when the game plays a sound */
ls_sound_desc d = {0};
d.position = enemy_feet;               /* world position */
d.loudness = 0.6f;
d.category = LS_CAT_FOOTSTEP;
d.glyph = -1;                          /* the category's glyph */
ls_emit(ls, &d);

/* every frame */
ls_set_listener(ls, camera_pos, camera_forward, camera_up);
ls_update(ls, dt);
for (size_t i = 0; i < ls_cue_count(ls); i++) {
    const ls_cue *c = &ls_cues(ls)[i];
    /* draw glyph c->glyph at (c->edge_x, c->edge_y) on the screen edge,
       or at (c->radar_x, c->radar_y) on a radar, faded by c->alpha */
}
for (size_t i = 0; i < ls_caption_count(ls); i++) {
    const ls_caption *k = &ls_captions(ls)[i];
    /* draw k->speaker: k->text, with an arrow toward k->azimuth */
}
```

Looping sounds (`d.duration = LS_LOOP`) stay until `ls_stop`; move them with
`ls_move`. `ls_project` places a cue on screen with your view-projection
matrix and gives the edge point to point an arrow at when it is off screen.
`ls_cue_describe` writes a plain sentence for a cue, for screen readers or
captions.

## What it needs

The C standard library and libm. It builds as C99 and as C++. Nothing in it
has a fixed count limit: sounds, cues and captions grow as needed. Swap the
allocator by defining `LS_REALLOC` and `LS_FREE` before the implementation.

## Checks

`make check` builds and runs everything:

- 100,116 test checks, also under address and undefined-behaviour checking;
- a C++ build;
- two end-to-end runs: a scripted game scene printed as a radar with
  captions, and a WAV file read as a game's final mix;
- two deliberately broken copies of the library (left and right swapped,
  merging off), which the tests must catch.

## Limits worth knowing

- From a stereo mix alone, front and back cannot be told apart, so
  `ls_emit_from_mix` places sounds in the front half. Sound events from the
  game itself carry full direction.
- Captions are only as good as the text the game supplies; libsensory does
  not transcribe speech.
- Cue pointers and labels are valid until the next `ls_update`.

## License

Free for free games, paid for games that make money.

- Free games, game jams, students, research and charities: use it at no cost under [PolyForm Noncommercial 1.0.0](LICENSE.md).
- A game that makes money in any way needs a paid commercial license. See [COMMERCIAL.md](COMMERCIAL.md).

Donations are welcome too.
