# Performance benchmark report

## Identification
- Date:
- Repository commit:
- Build type / compiler / flags:
- Renderer and shader revision:
- Test operator:

## Hardware and software
- CPU:
- GPU:
- GPU driver / graphics API:
- RAM and memory configuration:
- OS:
- Display resolution:
- Power / thermal conditions:

## Workload
- Input events:
- Output tokens:
- Active sectors:
- Candidate / visible speakers:
- Viseme channels per speaker:
- Overlay pixel coverage:
- Scene and camera configuration:

## Results

| Measurement | Median | p95 | p99 | Maximum | Samples |
|---|---:|---:|---:|---:|---:|
| CPU budgeter (ms) | | | | | |
| CPU render submission (ms) | | | | | |
| GPU peripheral overlay (ms) | | | | | |
| Viseme CPU update (ms) | | | | | |
| Viseme GPU work (ms) | | | | | |
| End-to-end added frame time (ms) | | | | | |
| Full frame time (ms) | | | | | |

## Renderer implementation checks
- Hollow border/perimeter geometry:
- Measured overlay pixel coverage:
- Full-screen framebuffer copy/resolve attributable to overlay:
- Scene color-buffer sampling:
- Token buffer size and layout:
- Maximum shader loop count:
- Angular wraparound verified:
- Allocation count in frame path:

## Correctness and degradation
- Conformance tests:
- Overflow behavior:
- Critical-event preservation:
- Stale event / END behavior:
- Monochrome and color-remapping checks:
- Resize / aspect ratio checks:
- Viseme culling and zoom checks:

## Comparison variants
- Hollow border:
- Full-screen blended overlay:
- Framebuffer-sampling post-process:

## Status
- Legacy integrated GPU acceptance: PASS / FAIL / NOT TESTED
- Current integrated GPU: PASS / FAIL / NOT TESTED
- Discrete GPU: PASS / FAIL / NOT TESTED

## Reproduction
- Exact command:
- Raw sample location or attached artifact:
- Known limitations:
- Follow-up work:
