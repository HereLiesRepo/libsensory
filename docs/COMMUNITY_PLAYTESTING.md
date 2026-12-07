# Community playtesting and contributions

The objective is to test whether semantic events can be learned and recognized through alternative sensory renderings, including visual grammars for information commonly conveyed through spatial audio.

Deaf and hard-of-hearing players must be collaborators in the design and interpretation of results, not merely a final test group. Include players with varied hearing histories and communication preferences. Do not assume a single experience represents everyone.

## Suggested test cycle

1. **Co-design the task.** Choose a concrete game scenario with players. Define what information matters, what counts as detection, and what response is expected.
2. **Establish a baseline.** Test the existing game cues and the proposed sensory rendering separately. Record task conditions.
3. **Test learnability.** Give participants a consistent introduction, then measure performance across repeated trials. Do not invent a universal learning period from one small test.
4. **Test transfer.** Change the game, scene, or renderer while keeping the event grammar stable. Measure whether learning transfers.
5. **Test failure modes.** Include monochrome output, reduced display area, clutter, simultaneous events, occlusion, uncertainty, and low-priority event aggregation.
6. **Publish limitations.** Report participant count and relevant task conditions. Separate observed results from hypotheses.

Useful outcome measures include detection accuracy, reaction-time distributions, false-positive rate, missed-event rate, task completion, subjective workload, and performance at different eccentricities. These are task measurements, not direct measurements of neurological capacity.

## Privacy and consent

- Testing must work without telemetry.
- Recording or sharing results requires explicit, informed opt-in.
- Collect the minimum data needed for the stated question.
- Prefer aggregate task metrics over event-by-event histories.
- Do not collect raw audio, video, chat, precise location, account identifiers, or persistent device identifiers by default.
- Explain retention, access, and deletion before collecting anything.
- Participants can stop or withdraw without losing access to the software.
- Do not infer deafness, disability, or medical status from performance data.

## Community channels

Reddit and other public communities can help recruit volunteers, review designs, and discuss results. A post or comment is not consent to collect usage data. Do not scrape personal posts or silently turn community activity into a research dataset. Link to a clear project page with the task, privacy terms, and an independent way to contribute feedback.

## Developer contributions

Game makers can contribute adapters, synthetic replay cases, and examples. Every adapter should state:

- source event and class mapping;
- coordinate frame and units;
- event lifecycle and stale timeout;
- how confidence and occlusion are represented;
- which details are omitted or approximated;
- tested platforms and device limits.

The core project does not require a commercial service, paid SDK, or centralized account.
