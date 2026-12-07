# libsensory

**A small, open sensory-accessibility protocol for games and interactive systems.**

libsensory carries semantic world events to replaceable sensory renderers. A game can describe *what happened* without dictating how a player must perceive it. A renderer can then express the same event through visual, audio, haptic, or multimodal output.

The project is intended to be usable across desktop games, consoles, phones, wearable displays, and glasses-class devices. The core is deliberately small: C99, no third-party dependencies, no required heap allocation, no required floating-point math, and no network activity.

## Project principles

- **Semantic first.** Producers publish event meaning, not HUD instructions, colors, sounds, or device-specific effects.
- **Renderer independent.** Visual, audio, haptic, and mixed renderers can be replaced without changing event producers.
- **Small-device capable.** Fixed-size messages, caller-owned storage, bounded work, and integer-based core operations.
- **Accessible by design.** Meaning should survive monochrome output, color remapping, low resolution, and different sensory channels.
- **Privacy by default.** The library collects no telemetry and makes no network requests. Any playtest reporting is a separate, explicit, opt-in tool.
- **Community governed.** Deaf and hard-of-hearing players, other disabled players, researchers, and game developers should help shape the protocol and its tests.

## Current status

This repository is an early protocol foundation, not a finished accessibility standard. The current branch defines a compact event packet and a reference C implementation. Renderer grammars, calibration, engine adapters, and human validation are planned as separate layers.

## Build and test

```sh
make
make test
```

The library is C99 and has no runtime dependency beyond the C standard library. The public C struct is an in-memory API type; it is **not** the wire representation. Use the encode/decode functions for portable packets.

## Architecture

1. A game system emits a semantic event: for example, a nearby actor moved, a projectile passed, a mechanism changed state, or an impact occurred.
2. The protocol carries that event with source identity, timing, optional spatial data, intensity, motion, cadence, and confidence.
3. A device-specific renderer maps it into visual, audio, haptic, or combined cues.
4. Optional calibration measures task performance and tunes a user's rendering profile. It does not infer or label a person's neurological capacity.

See [the architecture note](docs/ARCHITECTURE.md), [the protocol specification](SPEC.md), the [wearable profile](docs/WEARABLE_PROFILE.md), and [community testing](docs/COMMUNITY_PLAYTESTING.md). Aggregate results can use the [playtest report template](docs/PLAYTEST_REPORT_TEMPLATE.md). The [roadmap](ROADMAP.md) and [engine extraction plan](docs/ENGINE_EXTRACTION.md) describe the broader open-source engine direction.

## License

MIT. The project is intended to remain freely usable and reusable. The maintainers are not building a paid tier or a proprietary service around this library.
