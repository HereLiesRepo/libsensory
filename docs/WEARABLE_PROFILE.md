# Wearable and glasses-class integration profile

This document records design constraints for lightweight wearable renderers. It is not a claim of compatibility with a particular commercial device or SDK.

## Deployment models

**Host-rendered:** the game runs on a PC, console, or phone. It produces semantic events and sends compact records to a wearable companion. The wearable only needs to receive, validate, prioritize, and render cues.

**Device-rendered:** a capable wearable or nearby companion process receives events and performs some or all rendering locally. The event API remains the same.

The protocol does not assume the glasses run the simulation, expose a public application API, or provide a particular wireless transport.

## Base constraints

- One event is exactly 32 bytes on the wire.
- The core performs no heap allocation and requires no floating-point math.
- A consumer can process one event at a time.
- No network, tracking, camera, microphone, or display SDK is required by libsensory.
- Event storage, queue capacity, and stale-event timeouts are supplied and bounded by the embedding application.
- Optional batching and aggregation must define hard limits and deterministic overflow behavior.

A transport adapter must define framing, delivery guarantees, maximum queue size, clock mapping, authentication, and how stale events are discarded. Those details do not belong in the event record itself.

## Rendering considerations

A glasses renderer has a constrained field of view and competes with the real world. It should prefer sparse, glanceable cues over a miniature recreation of a conventional HUD.

The renderer should:
- preserve event meaning when hue is removed or remapped;
- use geometry, luminance, position, and temporal structure redundantly;
- avoid relying on a single flash or color to communicate a critical event;
- bound cue count and visual energy;
- provide a predictable quiet/low-clutter mode;
- degrade gracefully when direction, distance, or confidence is unavailable.

The protocol does not prescribe brightness, flicker frequency, opacity, or display placement. Those need device-specific safety, comfort, and human-factors testing.

## Calibration

Calibration should measure task outcomes: detection accuracy, missed events, false positives, reaction-time distributions, clutter tolerance, and performance at different visual eccentricities. It should not claim to measure a participant's neurological capacity.

Profiles should be portable as data, user-controlled, and separable from the device. Do not store medical diagnoses or infer them from task results.

## Device-specific work still required

For each target glasses platform, an adapter must independently establish:
- supported application and accessory APIs;
- permissions and pairing model;
- available display area and rendering limits;
- input and accessibility affordances;
- power, thermal, and latency budgets;
- behavior when the glasses disconnect or the host application pauses.

The present repository contains no Meta SDK integration and makes no claim that a particular Meta glasses model can run a third-party renderer.
