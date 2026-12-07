# Contributing

libsensory is an open infrastructure project. Contributions from players, accessibility practitioners, researchers, engine developers, and embedded developers are welcome.

## Before opening a change

- Read [SPEC.md](SPEC.md) and keep semantic event meaning separate from rendering.
- Keep the base library dependency-free and suitable for constrained devices.
- Do not add heap allocation, network access, telemetry, or platform SDK dependencies to the core.
- Keep wire changes versioned and document compatibility.
- Add deterministic tests for boundary values, malformed packets, and failure cases.
- Do not claim human accessibility benefits from simulation tests alone.

## Useful contributions

- C and C++ portability fixes;
- Rust, Godot, Unreal, and other engine adapters;
- visual, audio, or haptic renderer experiments;
- synthetic scenarios and reproducible test fixtures;
- monochrome, low-resolution, overlap, and clutter conformance tests;
- deaf and hard-of-hearing community playtest protocols;
- documentation describing limits and known failures.

## Privacy

The core library must remain free of analytics and network behavior. Playtest telemetry belongs in a separate opt-in tool. Never submit another person's identifiable playtest data without their explicit permission.

## Licensing

By submitting a contribution, you agree that it may be distributed under the repository's MIT license. Do not contribute code or assets unless you have the rights to do so.
