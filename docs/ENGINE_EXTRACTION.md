# Open-source engine direction and HereLiesStudio extraction

## Goal

Build an open-source, C-first game engine in which accessibility is a native information path rather than a HUD feature bolted on later.

libsensory is not the engine. It is the portable semantic-event protocol that the engine and external games can use. Keeping it independent is what lets a small game, a phone companion, a wearable renderer, or a different engine adopt the same event contract.

## Proposed repository boundaries

**libsensory**
- event schema and wire format;
- validation, serialization, bounded event processing;
- renderer and calibration contracts;
- conformance tests and community test tools.

**Open-source engine**
- scene and entity identity;
- actor, character, and animation systems;
- input and device abstraction;
- physics and world-state events;
- asset and material pipeline;
- renderer interfaces and platform backends;
- deterministic replay and test courts;
- native libsensory producer and renderer adapters.

**Content and examples**
- sample characters and scenes;
- game-specific bot behavior;
- optional genre-specific systems;
- separately licensed art, models, audio, and other assets.

Content should not be a dependency of the engine runtime. The engine can support a wide range of genres without embedding any one genre's assets or scenes.

## Candidate donors from HereLiesStudio

HereLiesStudio is currently a private, very large multiview 2D-to-3D character/asset project. It is a source of candidate engineering work, not a public module that can be copied wholesale.

Potentially reusable areas after file-level review:
- generic scene and actor state interfaces;
- character animation and control abstractions;
- stable entity/mesh identity and provenance mechanisms;
- renderer-state observation and deterministic replay;
- generic geometry, material, and asset pipeline components;
- tests that prove behavior and reject known-bad alternatives.

Every extracted component needs:
1. a precise source path and commit;
2. dependency and API review;
3. removal of unrelated project-specific assumptions;
4. license and asset-rights review;
5. a standalone test proving the extracted behavior;
6. documented differences from the donor implementation.

Do not copy private project history, generated assets, source images, credentials, or unrelated content archives into public repositories.

## Character and bot systems

The public engine should support character and bot actors through generic interfaces: identity, transform, animation state, perception state, action state, and emitted world events.

A bot should emit semantic facts such as actor moved, actor began speaking, actor changed state, or actor entered a region. libsensory can carry selected events to an accessible renderer. It should not contain game-specific behavior trees or combat mechanics.

## Adult and other game content

The engine can remain content-agnostic and support projects across genres. Adult-oriented assets or scenes, when used by a separate game, belong in separately managed content packages with their own access, licensing, and distribution rules. They are not part of the accessibility protocol or the engine's required runtime.

## Public extraction rule

The existing HereLiesStudio repository should remain private until a deliberate public-source audit is complete. A new public engine repository should contain only reviewed, generic modules and independently buildable tests. That avoids exposing unrelated material and prevents a giant asset pipeline from becoming an accidental engine dependency.
