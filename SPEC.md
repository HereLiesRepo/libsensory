# libsensory protocol specification

Status: draft foundation, version 0.1  
Wire format: fixed 32-byte event record  
Core implementation: C99

This document defines the first portable semantic-event record. It does not yet standardize a visual grammar, audio rendering, haptic rendering, calibration profile, or engine API. Those belong in versioned companion specifications.

## 1. Design boundary

A producer describes an event in the simulated world. It does not prescribe a particular icon, color, sound, vibration, HUD location, or display technology.

The event record is generic. `intensity` is a normalized semantic magnitude chosen by the producer; it is not inherently acoustic energy, loudness, damage, or threat. Its meaning must be documented by the event class or game integration.

The protocol has three layers:

- **Semantic event layer:** versioned, deterministic event records.
- **Perceptual renderer layer:** replaceable mappings to visual, audio, haptic, or multimodal cues.
- **Calibration layer:** user-controlled profiles evaluated through observable task performance.

The latter two layers are intentionally not smuggled into the event packet.

## 2. Wire record

Every record is exactly 32 bytes. Multi-byte integers are little-endian. Signed values use two's-complement encoding. No C struct layout, compiler padding, pointer size, or host endianness is part of the wire contract.

| Offset | Size | Field | Encoding |
|---:|---:|---|---|
| 0 | 1 | protocol_version | unsigned, currently 1 |
| 1 | 1 | operation | event lifecycle operation |
| 2 | 2 | class_id | unsigned event class |
| 4 | 2 | source_id | unsigned producer identity, scoped to a session |
| 6 | 2 | flags | validity and state flags |
| 8 | 4 | event_id | unsigned event identity, scoped to source and session |
| 12 | 4 | timestamp_ms | source-local monotonic milliseconds, modulo 2^32 |
| 16 | 2 | azimuth_cdeg | signed centidegrees |
| 18 | 2 | elevation_cdeg | signed centidegrees |
| 20 | 2 | distance_cm | unsigned centimetres |
| 22 | 2 | intensity_q15 | normalized unsigned value, 0..32767 |
| 24 | 2 | radial_velocity_cm_s | signed centimetres per second |
| 26 | 2 | tangential_velocity_cm_s | signed centimetres per second |
| 28 | 2 | cadence_q8_8 | unsigned events per second, fixed-point with 8 fractional bits |
| 30 | 2 | confidence_q15 | normalized unsigned value, 0..32767 |

Unknown or inapplicable optional values are encoded as zero and their validity flag is clear. This makes the packet canonical and avoids uninitialized padding or sentinel ambiguity.

## 3. Lifecycle operations

- `SENSORY_OP_BEGIN`: a new event becomes active.
- `SENSORY_OP_UPDATE`: an active event changes.
- `SENSORY_OP_END`: the event is no longer active.

A receiver must not treat an event as eternal. Producers should send END when possible; receivers must also apply a bounded stale-event timeout appropriate to their application. A future transport profile may define snapshot/resynchronization messages.

Event IDs are unique among simultaneously active events from the same source within a session. They may be reused after END has been applied. A source must not reuse an ID while the prior event with that ID may still be active.

## 4. Coordinate convention

When `SENSORY_FLAG_DIRECTION_VALID` is set:

- Azimuth is in centidegrees in the range -18000 through +17999.
- Elevation is in centidegrees in the range -9000 through +9000.
- The reference frame is listener/device-relative: +Z is forward, +X is right, +Y is up.
- Positive azimuth rotates from +Z toward +X. Positive elevation points upward.
- The producer is responsible for transforming world coordinates into the listener/device frame.

When direction is not valid, both direction fields must be zero. This packet describes a direction, not an absolute world coordinate. A future spatial profile may define world-frame anchors and pose updates.

## 5. Units and validity flags

All flags are independent:

| Flag | Meaning |
|---|---|
| `DIRECTION_VALID` | azimuth and elevation are meaningful |
| `DISTANCE_VALID` | distance is meaningful |
| `VELOCITY_VALID` | radial and tangential velocity are meaningful |
| `CADENCE_VALID` | cadence is meaningful |
| `CONFIDENCE_VALID` | confidence is meaningful |
| `OCCLUDED` | producer reports obstruction/occlusion |
| `APPROXIMATE` | one or more values are estimated/coarse |
| `CRITICAL` | producer marks the event as requiring high-priority handling |

Confidence and occlusion are separate. Occlusion does not imply low confidence, and low confidence does not imply occlusion.

Intensity and confidence are unsigned normalized Q0.15 values in the range 0..32767. Cadence is unsigned Q8.8 events per second. Velocity is signed centimetres per second. Distance is unsigned centimetres. These ranges are deliberately finite; integrations must clamp or abstain rather than wrap or silently reinterpret out-of-range values.

A producer should set only the flags for values it actually supplies. If a validity flag is clear, its associated field must be zero:

- direction flag clear: azimuth and elevation are zero;
- distance flag clear: distance is zero;
- velocity flag clear: both velocity fields are zero;
- cadence flag clear: cadence is zero;
- confidence flag clear: confidence is zero.

## 6. Time and ordering

`timestamp_ms` is monotonic within the source's clock domain. It is not wall-clock time and does not synchronize separate producers. Consumers can compute elapsed time modulo 2^32 using unsigned subtraction, provided compared intervals are shorter than 2^31 milliseconds.

Integrations that merge independent clock domains must establish a clock mapping outside this base record. Arrival order is not a substitute for event timestamps. Receivers should define deterministic tie-breaking, for example timestamp, source_id, then event_id.

## 7. Event classes

Class IDs 1 through 8 are initially reserved:

1. speech
2. footstep
3. impact
4. projectile
5. ambient
6. system
7. actor_state
8. object_state

Class ID zero is invalid. Values above 8 are available for registered or application-defined classes. Implementations must preserve unknown class IDs and must not discard an event merely because its class is not known to the renderer. Unknown classes can be rendered through a generic fallback.

## 8. Bounded implementation requirements

A conforming core implementation:

- performs no heap allocation;
- performs no network or file I/O;
- does not require floating-point support;
- accepts caller-owned buffers;
- validates packet length, version, flags, ranges, and canonical zero values;
- serializes each event to exactly 32 bytes;
- does not depend on native struct packing or alignment.

A wearable integration should be able to encode, decode, and validate one event without allocating a frame-sized object graph. Higher-level batching, aggregation, renderer budgets, and profile storage are optional modules with explicit memory bounds.

## 9. Privacy

The base library collects no user data. It has no analytics, network stack, account identity, or background reporting.

Any optional playtest tool must be separate from the runtime library, disabled by default, understandable to participants, and explicitly opt-in. It should prefer aggregate task metrics over raw gameplay streams. Raw audio, video, location, chat, account identifiers, and persistent device identifiers must not be collected by default.

## 10. Compatibility

The first byte is the protocol version. A receiver must reject unsupported versions rather than guessing. Future incompatible packet changes require a new version or a separately negotiated extension. Reserved flag bits must be zero in version 1.

The in-memory C API may evolve separately from the wire contract. The wire record is the interoperability boundary.
