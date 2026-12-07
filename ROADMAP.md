# Roadmap

The long-term direction is an open-source game engine with sensory accessibility built into its event architecture. libsensory remains a small, reusable subsystem that other engines can adopt independently.

## Stage 0: portable protocol foundation

- [x] Define a versioned 32-byte semantic event record.
- [x] Add a dependency-free C99 encoder, decoder, and validator.
- [x] Separate wire serialization from native C struct layout.
- [x] Add conformance tests and GCC/Clang CI.
- [x] Add privacy and community playtest principles.
- [ ] Review and freeze the v1 field contract with external implementers.

## Stage 1: deterministic event runtime

- [ ] Add caller-owned bounded event queues and deterministic overflow rules.
- [ ] Define event expiry, snapshot/resynchronization, and multi-source clock mapping.
- [ ] Add a bounded priority budgeter with deterministic tie-breaking.
- [ ] Add aggregation rules that preserve counts and temporal patterns.
- [ ] Add replay fixtures and malformed-input fuzz tests.

## Stage 2: perceptual renderer contract

- [ ] Define renderer-neutral cue tokens.
- [ ] Define redundant category grammar across geometry, luminance, timing, motion, and optional hue.
- [ ] Specify monochrome and reduced-field-of-view fallbacks.
- [ ] Define visual, audio, and haptic adapter contracts.
- [ ] Validate display gamut mapping without claiming perceptual independence from mathematical channel separation.

## Stage 3: calibration and community tools

- [ ] Build an offline test harness with no account or telemetry requirement.
- [ ] Let participants export aggregate reports only after explicit consent.
- [ ] Co-design test scenarios with deaf and hard-of-hearing players.
- [ ] Measure detection accuracy, false positives, missed events, latency, workload, and cross-game transfer.
- [ ] Publish negative results and known limitations alongside successful results.

## Stage 4: engine and game integrations

- [ ] Add a small sample game that emits semantic events from actor, animation, physics, and world-state systems.
- [ ] Add adapters for independent game engines.
- [ ] Prototype a glasses-class companion renderer through a documented platform adapter.
- [ ] Measure end-to-end latency, data rate, memory, battery, and thermal costs on actual target hardware.

## Stage 5: open-source engine

- [ ] Establish a separate public engine repository and API boundary.
- [ ] Extract only generic, license-cleared engine modules from HereLiesStudio.
- [ ] Make semantic events native to scene, actor, animation, physics, and input systems.
- [ ] Keep the engine modular so libsensory is optional and reusable.
- [ ] Keep art, character packs, game-specific simulations, and other content separate from engine code.

A checkmark means the item is present in this repository or has been validated. It does not imply that later stages are complete.
