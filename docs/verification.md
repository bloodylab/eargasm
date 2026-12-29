# Verification

The verification suite contains **207 symbolic obligations in 35 models**. Each obligation has a separate satisfiability check for its assumptions. Another 15 positive examples show concrete classes of behavior the models admit. These 222 satisfiable cases are reported separately from the 207 proofs.

## Reproduce the results

Run from the repository root with Z3 available on PATH. The first two commands need only a POSIX shell, standard utilities and Z3. The others require the [build toolchain](guide.md#build-from-source).

```sh
scripts/check-prover
scripts/prove
BLOOD_NO_VERDICT_CACHE=1 scripts/check
scripts/check-pcm-sanitizers
node scripts/check-cli.cjs --live
```

On macOS, package the app and run `scripts/check-window-macos --live-resize` with Screen Recording and Accessibility enabled. Keep the pointer free during the test. It moves the mouse over a disposable window, captures the window while each drag is still active and restores the pointer. The checks measure the 42-point Play disk, sidebar edges, titlebar buttons and frame bounds as the window crosses both layout breakpoints and reaches its minimum size.

[The proof runner](../scripts/prove) checks that every SMT file is registered in the [manifest](../src/verify/proofs.txt). Its columns give the model name, proof count and extra example count. For each obligation, the solver must first accept the assumptions, then find no counterexample after the negation is added. A timeout, unknown verdict, missing result, unexpected answer or solver error fails the run. The runner saves each sequence in `target/<model>.proofs` and the combined output in `target/proofs.txt`.

[Negative tests](../scripts/check-prover) introduce a false theorem, inconsistent premises, an unregistered model and an incorrect count. A fixture also substitutes unknown, timeout and satisfiable answers for a required proof. The checks run on temporary copies.

## What is proved

| Model | Proofs | Properties under the stated assumptions |
|---|---:|---|
| [Bundled tracks](../src/verify/demos.smt2) | 4 | Imported ID round trip for a three-track prefix, filtered queue cursor bounds, occurrence rank and fallback when a playing demo is removed |
| [Scenes](../src/verify/scenes.smt2) | 3 | Picker spacing, 16-bit mesh indices and packing 24 frequency bins |
| [List scrolling](../src/verify/scroll.smt2) | 6 | Position and backlog bounds, strict progress in both directions, immediate settling and visibility of partially scrolled catalog rows |
| [Forward motion](../src/verify/travel.smt2) | 3 | Travel bounds, outward projection and stronger foreground parallax for fixed landmarks. Excludes audio deformation and floating-point rounding. |
| [Album lighting](../src/verify/adaptive.smt2) | 3 | Color interpolation, minimum luma and highlight lift before rounding |
| [Equalizer](../src/verify/equalizer.smt2) | 3 | Monotonic gain ramp, final step and stereo peak limit under ideal arithmetic |
| [Discovery](../src/verify/showcase.smt2) | 3 | Mosaic dimensions, continuity at sticky headers and access to the last row |
| [Episode bookmarks](../src/verify/bookmarks.smt2) | 3 | Independent positions, bounded resume and exact preservation of valid positions |
| [Queue](../src/verify/queue.smt2) | 19 | Navigation, repeat, reorder permutations, insertion, removal, occurrence identity, shuffle displacement, lyric search progress, time and overlap bounds |
| [Transport](../src/verify/transport.smt2) | 6 | Source overlap budget, tempo tolerance, transient alignment, longest eligible beat span and fallback choices |
| [Seek](../src/verify/seek.smt2) | 4 | IEEE binary32 forward and backward deltas, rewind saturation, preservation of in-range targets and a target strictly before EOF for nonempty recordings |
| [Control feedback](../src/verify/feedback.smt2) | 4 | Heart scale limits, endpoints, hover reversal bounds and track-specific expiry under ideal arithmetic |
| [Handoff](../src/verify/handoff.smt2) | 3 | Beat phase, PCM ring indices and ownership of the transition boundary |
| [Gain](../src/verify/dsp.smt2) | 5 | Whole-dB gain bounds, feasibility, optimality and monotonicity under peak and loudness constraints |
| [Outputs](../src/verify/outputs.smt2) | 4 | Profile capacity, destination removal, switching back and unrelated entries |
| [Commands](../src/verify/commands.smt2) | 8 | Unsigned 64-bit page bounds, one-based indices, duplicate queue entries, deadline overflow, expiry and volume saturation |
| [Storage](../src/verify/storage.smt2) | 7 | Backup rotation, interrupted pruning, revision guards, archive ordering and retry behavior |
| [Services](../src/verify/services.smt2) | 5 | Invalidation of stale playback requests, independent queue requests, draft cancellation, confirmation and duplicate submission |
| [Listening reports](../src/verify/listens.smt2) | 4 | Bounded pending reports and protected in-flight batches |
| [Statistics](../src/verify/statistics.smt2) | 3 | Bounds and ordering of timeline points |
| [Calendar](../src/verify/calendar.smt2) | 2 | Calendar indexing and bounds |
| [Layout](../src/verify/layout.smt2) | 14 | Calibration segments and readout clearance, playlist scrolling, restored table offsets, market capacity, focus movement, Back clearance beside Search and centered stage tabs, shortcut spacing, close target margins and separation from Clear |
| [Interactions](../src/verify/interactions.smt2) | 22 | Dialog pointer ownership, masked token window, selection direction, replacement and deletion bounds, preservation on rejected edits, dialog bounds, disjoint actions, cancellation priority, Escape precedence in settings, library and queue visibility, hit testing, separate grip and remove targets, click precedence, drop bounds and agreement between preview and committed order |
| [Window](../src/verify/chrome.smt2) | 13 | Full-height sidebar alignment, playback controls, seek targets and scrub preview clearance, artwork and queue clearance, desktop and mini geometry, window buttons, notification insets and discover controls |
| [Spectrum response](../src/verify/response.smt2) | 6 | Bounded normalization and easing, transient decay in silence, audio-driven phase wrapping and Tide history direction across sample boundaries |
| [Playhead](../src/verify/playhead.smt2) | 4 | Bounded prediction, immediate reset, nondecreasing position at a constant rate and continuous advances before the lead limit |
| [Pulse](../src/verify/pulse.smt2) | 4 | Bounded phase advance, level smoothing without overshoot, pause and reduced motion, and the height of the ECG trace |
| [Loading](../src/verify/loading.smt2) | 3 | Skeleton geometry and spacing |
| [Catalog](../src/verify/catalog.smt2) | 4 | Header and row clearance, stale result tickets, uniqueness across two complete result pages |
| [Streaming](../src/verify/stream.smt2) | 10 | 64 KiB startup and seek bounds, 128 KiB steady range limit, progress without overlapping cached bytes, decoder request clamping, stale replies and pending samples, retained audio seeks, ring capacity and partial PCM writes |
| [Stream recovery](../src/verify/stream_recovery.smt2) | 3 | Decreasing automatic retry budget, explicit and paused playback protection, eligible forward and wrapped queue positions |
| [Privacy](../src/verify/private.smt2) | 5 | Suppression of history and reporting while private and through the rest of the active track |
| [Queue undo](../src/verify/undo.smt2) | 4 | Restoring occurrence order and cursor, invalidation on edits, retry after a failed decoder open |
| [Updates and compact windows](../src/verify/updates.smt2) | 10 | Version ordering, check cadence, explicit installation, staging and recovery conditions, fixed mini geometry |
| [Accent](../src/verify/accent.smt2) | 3 | RGB channel isolation and byte bounds |

## How the models connect to the app

The SMT files are hand-written models. The solver checks the mathematical statements in those files. A separate set of tests calls production functions to catch disagreements between the models and the program.

- [Stream tests](../src/verify/stream_tests.blood) exercise range handling and seeking. [Buffered seek tests](../src/verify/buffered_seek_tests.blood) check when the player can reuse the decoder. The model assumes parsed byte positions, an arbitrary nonnegative size estimate, tickets that never wrap, whole stereo frames and a valid ring snapshot. It excludes HTTP parsing, decoder behavior and thread scheduling.
- [Update tests](../src/verify/update_tests.blood) exercise the production state transitions and process protocol. [Helper tests](../packaging/updater/install_test.go) use temporary directories and a disposable signing key. The model assumes correct signature and digest verdicts, file operations and OS notifications. It does not prove cryptography, process scheduling or AppKit behavior.
- [Catalog tests](../src/verify/catalog_playback_tests.blood) cover ambiguous versions and real loopback requests. [Private listening](../src/verify/private_tests.blood) and [queue undo](../src/verify/undo_tests.blood) exercise the state machine, including the boundary between private and public playback. The model treats decoder availability as an input.
- [YouTube tests](../src/verify/youtube_tests.blood) use synthetic responses to check video IDs, format selection, refusals, resolver output, proxy routing and recognition of earlier offline copies. [Convert tests](../src/verify/convert_tests.blood) check local cache naming and rejection of incomplete output.
- [Recovery tests](../src/verify/stream_recovery_tests.blood) cover automatic advance, duplicates, repeat, shuffle, exclusions, later queue edits, pause and explicit selection. The model assumes the initial queue bound and models one traversal step with abstract path identities and eligibility flags. It excludes decoding and scheduling.
- [Synthetic streams](../scripts/stream-fixture.cjs) exercise real curl and FFmpeg against a loopback server. The tests check playback before a complete transfer, continued decoding across ranges, a seek near the end of an eight-hour AAC recording, Opus completion, alternate providers after rejected media URLs, renewal after an expired range and cancellation of a stalled request. The device test follows playlist Play past a full import queue through the muted native mixer, then pauses, seeks and switches to a local track. These checks do not establish live YouTube availability.
- [Commands](../src/verify/commands_model_tests.blood) exercises every pair of integer volume levels and steps from 0 to 100, every removal and cursor through ten entries with duplicate songs, extreme offsets and timestamps, and seek boundaries. The [live command check](../scripts/check-cli.cjs) uses a disposable profile.
- [Beat selection](../src/verify/transport_model_tests.blood) uses an independent search for the best eligible beat. [Gain tests](../src/verify/dsp_model_tests.blood) enumerate 130,257 pairs of quarter-dB inputs and compare production output with a search over all 37 allowed gains.
- [Offline mixer tests](../src/verify/pcm_tests.c) run with AddressSanitizer and UndefinedBehaviorSanitizer on the macOS and Linux CI jobs. They exercise compiled code using synthetic audio and decoder stubs. Sanitizers detect errors on executed paths.
- [Storage](../src/verify/storage_model_tests.blood) exercises the in-memory filesystem. [Service tests](../src/verify/services_model_tests.blood) use synthetic requests. The separate loopback suite checks HTTP behavior.
- [Feedback tests](../src/verify/feedback_tests.blood) exercise the production clock, redraw requests, rapid Like changes, filtering and reduced motion. The device capture compares animated and resting glyph coverage, glints and button press depth.
- [Source tests](../src/verify/demos_tests.blood) exercise old profiles, save and reload, duplicate queue entries, capacity and playlist edits. The symbolic model assumes the surviving counts are correct. It excludes serialization, decoder state and legacy duplicate paths.
- [Dialog tests](../src/verify/editor_tests.blood) exercise Unicode editing, search preservation, explicit playlist deletion and invalid proxy and timer input. [Search tests](../src/verify/query_tests.blood) cover mouse selection, word boundaries, scrolled text, keyboard extension and replacement. The interaction model covers button geometry and dispatch precedence. Given valid UTF-8 endpoints and a field within its byte limit, it checks that both drag directions select the same range, edits preserve surrounding bytes, and an oversized replacement preserves the selection and text. The model also checks that changing the page action underneath a modal cannot change the foreground result. For printable ASCII tokens, it checks that the caret fits in the masked viewport, the rendered slice stays within 384 bytes and the bullet offsets round-trip. It excludes glyph shaping, pointer delivery and UTF-8 parsing. The [Mac window check](../scripts/check-window-macos) exercises AppKit fullscreen transitions, restored dimensions and button alignment on a real desktop.
- [Geometry](../src/verify/layout_model_tests.blood) exercises desktop widths from 840 through 16,384 points. [Pointer tests](../src/verify/interactions_model_tests.blood) check dispatch with simultaneous events. Device captures and the [pixel checks](../scripts/check-controls.swift) test rendered output independently.

Run `target/eargasm --pictures --halo` and `target/eargasm --pictures --tide` for two deterministic sequences using 24 synthetic envelopes and timed transients. The device gate checks each set of 120 frames for flashes and abrupt changes with Bloodshot. The [motion check](../scripts/check-tide.cjs) measures radial expansion on each bank and requires stronger median expansion in the foreground. The [mixer tests](../src/verify/pcm_tests.c) separately exercise every octave center at three sample rates, stereo cancellation, silence and response at four display rates. The response model treats exponential filter weights as values between zero and one. It excludes sampling, numerical rounding and the visual appearance of the shader.

The [playhead tests](../src/verify/playhead_tests.blood) advance a 30 Hz audio clock against six display rates from 30 to 240 Hz and playback rates from half to double speed. The model uses real arithmetic. It assumes a nondecreasing sample and constant speed for the monotonicity check. Seeks and track changes explicitly reset the clock. The device fixture stacks 16 simulated 120 Hz frames in one screenshot. The [pixel test](../scripts/check-controls.swift) measures the colored tip, remaining rail and handle separately for each style. These checks cover fractional movement independently of display refresh timing.

## Limits

The [playback layout tests](../src/verify/dock_tests.blood) exercise the production clock at 30, 60, 120 and 144 frames per second. The pulse model uses ideal real arithmetic and excludes GPU sampling. The overlap model uses integer milliseconds and the gain model uses real arithmetic. The seek proof assumes finite nonnegative binary32 durations through 864,000 seconds and elapsed time within the recording. The deadline proof assumes the caller and window share the same boot and can compare monotonic nanoseconds across processes via `std.perf.now_ns()` (`CLOCK_UPTIME_RAW` on macOS, `CLOCK_MONOTONIC` on Linux and `QueryPerformanceCounter` on Windows). Request ownership excludes ticket counter wraparound. Archive proofs model observed file revisions and the order of effects. They assume the filesystem honors atomic replacement.

These results do not prove the entire program, third-party codecs, shader execution, native drivers, network services or all possible thread schedules. Run `scripts/check --device` for native audio, animation and screenshot checks. Use `scripts/loopback` for the network fixtures. Recheck assumptions whenever production behavior changes.

The [scroll tests](../src/verify/scroll_tests.blood) exercise fractional input, direction changes, panel ownership, navigation resets and a 5,000-row catalog. The model covers integer movement after quantization for any step between zero and the remaining signed distance. OS event delivery, floating-point accumulation, rendering and actual frame timing are outside the proof.
