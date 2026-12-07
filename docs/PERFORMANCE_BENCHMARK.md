# Sensory renderer performance benchmark specification

Status: proposed acceptance contract  
Scope: bounded event budgeting, peripheral visual rendering, and speaker visemes

This document defines how performance claims are measured. The numbers discussed in design notes are hypotheses until a named build, device, workload, and measurement report demonstrate them. A desktop result does not establish performance on every decade-old integrated GPU.

## 1. Goals and non-goals

Establish bounded CPU cost for translating at most 64 semantic events into at most 16 perceptual tokens; bounded GPU cost for a peripheral overlay without a full-screen framebuffer copy; bounded viseme update cost; end-to-end frame-time impact at 60 Hz and 144 Hz; and correctness under overload.

This benchmark does not establish human detection accuracy, accessibility effectiveness, or lip-reading comprehension. Those require separate, consent-based human studies.

## 2. Normative workload limits

| Item | Normal maximum | Stress case |
|---|---:|---:|
| Input semantic events per frame | 64 | 256 |
| Output peripheral tokens | 16 | 16 |
| Directional sectors | 16 | 16 |
| Active speakers considered | 8 | 32 |
| Viseme weights per speaker | 15 | 15 |
| Overlay coverage | 15% of framebuffer pixels | 25% |
| Dynamic allocation in frame path | 0 | 0 |

Coverage means the fraction of framebuffer pixels actually rasterized by the overlay geometry, not the width of each margin. For normalized width margin x on both sides and height margin y on top and bottom, coverage is 1 - (1 - 2x) * (1 - 2y). A 15% margin on all four sides covers 51% of the screen. The normal acceptance limit is therefore no more than 15% actual pixel coverage.

## 3. CPU budgeter benchmark

For each measured frame, process 64 preinitialized event records: validate and classify, apply deterministic priority and tie-breaking, aggregate into 16 sectors, select at most 16 tokens, convert selected colors once per token, and write to caller-owned output storage.

No heap allocation, I/O, logging, or harness work may occur inside the timed region. Trigonometric functions must not be called per event unless that implementation variant is explicitly being measured.

Workloads:
- Typical: 16 events, 4 active sectors.
- Nominal maximum: 64 events, 16 sectors, 16 output tokens.
- Adversarial: 64 events concentrated in one sector, equal priorities, timestamp ties, alternating critical/noncritical events.
- Overflow: 256 inputs with deterministic admission/rejection and no buffer overrun.

Acceptance on the named legacy CPU reference machine:
- Nominal maximum p95 <= 0.020 ms per frame.
- Nominal maximum p99 <= 0.030 ms per frame.
- Zero allocations and no unbounded loops.
- Identical output for identical input and configuration.
- Deterministic, memory-safe overflow behavior.

Report median, p95, p99, maximum, and sample count. Never report only the best run.

## 4. Peripheral renderer benchmark

Required implementation properties:
- Draw a hollow border/perimeter mesh or equivalent clipped geometry.
- Do not copy or resolve the full framebuffer solely for the overlay.
- Do not sample the scene color buffer unless that variant is separately identified and measured.
- Upload at most 16 tokens through a bounded constant/uniform buffer.
- Precompute token color conversion and angular parameters outside the fragment shader.
- Avoid per-fragment trigonometric functions.
- Handle angular wraparound correctly at -180/180 degrees.
- Document the alpha blend convention.
- Provide a fallback for devices without the required uniform-buffer support.

An eight-vertex frame is one possible mesh representation, not a required topology. Measured rasterized coverage and draw cost are the contract.

The fragment shader should reject irrelevant tokens using cheap comparisons before evaluating waveform/falloff expressions. Angular distance must use wrapped angular difference. Early-out reduces arithmetic; it does not eliminate fragment invocation for covered pixels. The report must not claim otherwise.

Acceptance on the named legacy integrated-GPU reference device, at declared resolution and graphics API:
- Overlay GPU timestamp p95 <= 0.150 ms at <=15% pixel coverage.
- Overlay GPU timestamp p99 <= 0.250 ms.
- No full-screen color-buffer copy/resolve attributable to the overlay.
- At most one bounded token-buffer update per frame.
- No unbounded shader loop.
- Correct angular wraparound and deterministic token overflow.

Also report 25% coverage and full-screen reference variants to show scaling. These are comparison workloads, not acceptance configurations. Prefer GPU timestamps. If unavailable, report CPU submission time separately and do not label it GPU execution time.

## 5. Viseme benchmark

The reference workload includes 15 viseme channels per visible speaker. Morph targets, bones, or another representation are acceptable if documented.

Culling must use projected visibility and projected face size, not world distance alone. Scope/binocular zoom must be included in projection. A 12-pixel projected-head threshold is only a configurable starting heuristic.

Measure: no visible speakers; one eligible speaker; eight visible speakers; 32 candidates with most culled; scope zoom causing a previously culled speaker to become eligible; and profile/animation changes while a speaker remains visible.

Report CPU update time, GPU execution time where applicable, evaluated speaker count, and updated channel count. Verify that culling does not leave stale viseme weights visible after a speaker becomes ineligible or disappears. Human readability is outside this performance benchmark.

## 6. End-to-end frame budget

Measure the budgeter, overlay, and visemes independently and together. Do not sum unrelated best-case measurements and call that an end-to-end result.

At 60 Hz the frame interval is 16.667 ms. At 144 Hz it is 6.944 ms. Throughput is nonlinear:

new_fps = 1000 / (1000 / baseline_fps + added_ms)

Adding 0.20 ms to an otherwise unconstrained 60 FPS frame yields approximately 59.29 FPS. Adding 0.20 ms to an otherwise unconstrained 144 FPS frame yields approximately 139.97 FPS, a loss of about 4.03 FPS. Report absolute milliseconds and frame-time distributions; FPS deltas alone are insufficient.

## 7. Hardware and software matrix

Every result must identify CPU model/microarchitecture, core and memory configuration, GPU model/driver/API/shared or dedicated memory, OS, compiler/version/optimization flags, renderer commit, shader source hash, resolution, power/thermal state, and frame pacing/v-sync settings.

Minimum device classes:
1. Legacy integrated GPU, approximately 2014–2017 era with shared system memory. Primary low-end acceptance target.
2. Current integrated GPU.
3. Discrete GPU.

Do not claim decade-old-hardware support based on a newer GPU at reduced resolution. Name the device actually tested. If unavailable, mark legacy acceptance NOT TESTED.

## 8. Measurement procedure

1. Build release configuration and record compiler/flags.
2. Run correctness tests before timing.
3. Warm up for at least 1,000 frames.
4. Collect at least 10,000 measured frames per workload.
5. Repeat each workload in three independent runs.
6. Record median, p95, p99, maximum, and standard deviation where meaningful.
7. Separate CPU event preparation, CPU submission, GPU execution, and end-to-end frame time.
8. Keep resolution, scene, camera, event stream, and power policy fixed across variants.
9. Compare hollow-border geometry, full-screen blended overlay, and framebuffer-sampling post-process separately.
10. Preserve raw machine-readable samples or histograms.

For GPU timing, use API timestamp queries or equivalent hardware timers and account for asynchronous execution. Do not time only command submission. Retrieve query results asynchronously and document query latency; do not force a global GPU stall every frame.

## 9. Correctness and degradation tests

Automated tests must cover angular wraparound; overlapping tokens and deterministic priority ties; all 16 tokens; more than 16 eligible events; missing direction; confidence and occlusion independently; stale expiration and END handling; resize/aspect-ratio/viewport changes; gamut boundaries and monochrome fallback; speaker frustum transitions; projected-size threshold transitions; and zoom transitions.

When the budget is exceeded, the renderer may reduce decorative detail or coalesce redundant noncritical updates. It must not silently discard critical semantic events. Any unavoidable loss must be explicit, deterministic, and observable to the host application.

## 10. Required benchmark report

A valid report includes commit SHA/build configuration; hardware/software inventory; resolution/workload parameters; CPU timing distribution; GPU overlay timing distribution; viseme timing and culling counts; end-to-end frame-time distribution at 60/144 Hz targets; overlay pixel coverage; framebuffer copy/resolve status; correctness result; raw samples or reproducible collection command; and limitations/untested target classes.

Use docs/PERFORMANCE_REPORT_TEMPLATE.md.

## 11. Status language

- TARGET: desired budget, not yet measured.
- MEASURED: result tied to a named device, build, workload, and report.
- PASS: all acceptance criteria for the named target were met.
- NOT TESTED: required hardware or measurement capability was unavailable.
- REGRESSION: a previously passing named configuration no longer meets its threshold.

Never describe the proposed 0.07–0.20 ms total as a verified worst-case cost until end-to-end testing demonstrates it on the stated target hardware.
