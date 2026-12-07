# Architecture and integration direction

## Keep meaning separate from presentation

The game or simulation remains authoritative for what happened. A character controller, AI actor, animation system, physics system, projectile system, or world-state system can produce a semantic event. None of those producers should need to know whether the player uses headphones, a monitor, a phone, or glasses.

```text
game / simulation
  |-- character + bot behavior
  |-- animation + movement
  |-- physics + collision
  |-- world + object state
  |
  v
semantic event producer
  |
  v
libsensory event protocol
  |
  +--> visual renderer
  +--> audio renderer
  +--> haptic renderer
  +--> multimodal renderer
          |
          v
device output (monitor / phone / wearable / glasses)
```

The calibration layer sits beside the renderer. It stores user-controlled preferences and measured test outcomes; it does not rewrite the authoritative event or expose a diagnostic label about the user.

## Small-device design

The v1 record is 32 bytes and uses integer fields. The C core has no heap allocation, no floating-point dependency, no platform SDK dependency, and no I/O. A glasses integration can consume one event at a time and hand it to a platform-specific renderer. The protocol does not assume that the wearable itself runs the game engine. A phone, console, or PC can produce semantic events and forward them over a transport chosen by the application.

The base library deliberately does not implement Bluetooth, Wi-Fi, rendering, tracking, or device permissions. Those are adapters and platform concerns, not part of the wire contract.

## Character and bot integration

A character or bot should emit state changes and world events, not presentation commands. Examples include:

- actor began speaking;
- actor moved through a sector;
- actor changed stance or behavior state;
- an object became interactable;
- a projectile entered a relevant region;
- an impact or mechanism transition occurred.

A game-specific adapter maps source events into stable class IDs and documents the units and semantics of its intensity/cadence values. The same event should remain meaningful when the rendering device changes.

## Toward an open-source game engine

libsensory should remain a small standalone library. It can be a first shared subsystem in a broader open-source engine, but folding the entire engine into this repository would make the protocol harder to reuse.

A sensible separation is:

- `libsensory`: portable event protocol and reference implementation;
- engine core: scene, entity, animation, input, physics, assets, scripting, and renderer interfaces;
- engine adapters: game events to libsensory, and libsensory cues to device outputs;
- test tools: deterministic replay, synthetic event generators, renderer conformance, and opt-in human playtests.

Generic character/animation code can be evaluated for porting as a separately reviewed module. Private project history, asset corpora, and unrelated adult-oriented content should not be copied into this public protocol repository. Any future engine extraction should preserve its own provenance, license, asset permissions, and test history.

## Community contribution loop

The community should be able to contribute:

1. new event mappings and renderer adapters;
2. synthetic scenarios and deterministic conformance cases;
3. playtest protocols and accessibility feedback;
4. aggregate, explicitly shared test results;
5. independent implementations in other languages or engines.

No contribution requires uploading gameplay recordings or personal data. A playtest must still work when a participant declines telemetry.
