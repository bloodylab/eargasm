# Measurements on Apple M5 Pro

macOS 27.3.1, Blood 0.0.25 release build, 1240 × 792 logical window. Each launch of the packaged executable with `--frames` uses the three bundled tracks, draws the animated home screen, skips 45 warm-up frames, then records 240 frame intervals in microseconds. The five launches in each run include warm filesystem caches. Timing starts inside the application after startup of the Blood runtime and worker. The window timestamp is the return from native initialization. The home timestamp follows the first frame submission. Neither is an external measurement of pixels reaching the display.

## Packaged build at 5556210

Each workload ran five times, with 240 measured frame intervals per launch. The first pair ran after the builds completed. The second pair includes concurrent cross-platform compilation and testing. The desktop remained in normal use. These are frame submissions, and the window timing stops when the native window opens. It excludes time before the Blood entry point.

| Workload | Median window init | Median first submission | Submissions per second | Median interval | p95 | p99 |
|---|---:|---:|---:|---:|---:|---:|
| [Animated Home](home-frames.json) | 140.37 ms | 192.27 ms | 115.62 | 8.360 ms | 10.166 ms | 12.479 ms |
| [Scrolling 10,000 rows](scroll-frames.json) | 138.08 ms | 196.49 ms | 107.67 | 8.893 ms | 11.420 ms | 13.375 ms |
| [Home during builds](home-concurrent.json) | 145.10 ms | 249.18 ms | 31.77 | 31.391 ms | 62.547 ms | 75.784 ms |
| [Scrolling during builds](scroll-concurrent.json) | 163.32 ms | 243.36 ms | 45.69 | 10.919 ms | 65.482 ms | 86.488 ms |

The measurements show substantial variation under load. They do not establish cold launch time from the desktop, presentation latency, network performance or a speedup over another application.

## Packaged build at 56d77fa

| Scene | Median window init | Median first submission | Submissions per second | Median interval | p95 | p99 |
|---|---:|---:|---:|---:|---:|---:|
| [Animated Home](home-release.json) | 140.68 ms | 197.38 ms | 116.78 | 8.341 ms | 9.872 ms | 11.803 ms |
| [Scrolling 10,000 rows](scroll-release.json) | 143.58 ms | 203.69 ms | 107.08 | 8.912 ms | 11.636 ms | 14.928 ms |

Each row covers five launches and 1,200 post-warmup intervals. The scrolling workload starts in Library. Its first submission is the library view even though the timing field in both JSON files is named `home_us`.

## Earlier Home samples

| Metric | Earlier package | Earlier sample under load |
|---|---:|---:|
| Median window initialization | 140.61 ms | 279.4 ms |
| Median first home frame | 192.60 ms | 371.3 ms |
| Home animation, 1,200 intervals | 119.27 FPS | 106.8 FPS |
| Median frame interval | 8.335 ms | 8.38 ms |
| 95th percentile frame interval | 8.985 ms | 15.37 ms |
| 99th percentile frame interval | 10.304 ms | 30.01 ms |

Raw samples are in [parity-mac.json](parity-mac.json) and [mac-loaded.json](mac-loaded.json). The earlier run predates the static-view optimization and had heavier competing system activity. The two samples do not isolate the effect of a code change. Frame rates here reflect app submissions, with no scrolling or network requests.

## Scrolling

Run `node scripts/measure.cjs` after packaging on macOS, or pass an executable path as the first argument. The script measures Home, scrolling and Halo and writes raw JSON to `target`. The `--frames --scroll` workload uses 10,000 synthetic rows and the normal library table renderer, advancing 38 logical pixels per frame. An earlier set of five launches produced [1,200 post-warmup samples](scroll-mac.json) at 110.88 FPS, with a median interval of 8.711 ms, p95 of 11.008 ms and p99 of 11.558 ms. These are frame submissions with generated cover art. The workload excludes physical wheel input, network services and reading user artwork from disk.

## Local operations

The device suite measures 30 iterations after one warm-up. The median below averages the two middle samples and p95 uses nearest rank. It uses the actual query and dispatch functions inside a native Blood test binary. The local search scans 10,000 synthetic tracks. The skip sample changes decks and performs the first decoder pump with volume zero. It excludes time until a listener hears audio. See [search samples](search-us.json) and [skip samples](skip-us.json).

| Operation | Median | p95 |
|---|---:|---:|
| Local search | 1.405 ms | 1.614 ms |
| Local skip | 3.287 ms | 7.513 ms |

## Mixer checks

A muted device test overlaps two constant-amplitude signals with bass and room processing enabled. It holds the incoming deck at zero volume while the first deck continues. The maximum adjacent-sample step during overlap was 0.000003 at a peak of 0.415. A second test switches between opposite polarities, changes gain, then stops the decoder. Its largest step was 0.001953 at a peak of 0.500. These synthetic tests cover two specific discontinuities. They cannot certify the absence of audible artifacts on every output.

## Idle with the default motion setting

With playback stopped on Home, motion enabled and volume at zero, the app settled for 14 seconds. At e138ce7, the [idle sample](idle-release.samples) had a median resident size of 93.7 MiB. CPU time increased by 40 ms over about four seconds. The one-second sampling interval and 10 ms CPU clock precision limit this estimate.

In the earlier preview, [five one-second samples](default-motion-idle.samples) showed 92.6 MiB median resident memory. Cumulative CPU time increased by 20 ms over about four seconds, approximately 0.5% of one core. This change is just two ticks at the precision of the sampler.

## Energy and memory on the earlier preview

The reduced-motion test starts the packaged app with volume zero. After settling, five samples of macOS `ps` capture PID, cumulative process CPU time, resident KiB and recent CPU at one-second intervals. Approximate CPU below uses the change in cumulative CPU time divided by the four-second span, expressed as a fraction of one logical core. Time resolution is only 10 ms. The two runs are short and sensitive to other activity.

| Mode | CPU before | CPU after | Median RSS after |
|---|---:|---:|---:|
| Reduced motion, paused | 2.75% | 0.25% | 98.1 MiB |
| Reduced motion, muted playback | 37.5% | 1.25% | 100.4 MiB |

See [idle before](idle.samples), [idle after](idle.after), [playing before](playing.samples) and [playing after](playing.after). The earlier default animated mode submitted frames continuously while visible. The current build lets paused scenes rest after four seconds without interaction. Playback keeps the animation running.

## Picture and audio validation

Bloodshot analyzed 120 fixed-clock hero frames at 60 FPS. [Picture QA](picture.json) found zero flash violations, zero warnings and zero single-frame pops in that sample. The decoded MP3 checks passed for [Vermilion](audio0.json), [Static Bloom](audio1.json) and [Afterimage](audio2.json). This is a sample of one stage and the shipped files.

## Halo rendering at fad87c2

The `--frames --halo` workload feeds deterministic envelope values into the production visual response and renders the solo stage at 1240 × 792 logical points. It excludes decoding and the audio device. Each variant ran three times for 240 samples each after 45 warm-up frames. The run order was updated, baseline, baseline, updated, updated, baseline. The [baseline](halo-baseline.json) used the first local Halo prototype with a fixed ring phase and two full-window glass snapshots. The [updated version](halo-frames.json) uses an adaptive envelope, moving folds and one snapshot. Both builds were paced against the same display. Background load varies, so these results do not isolate GPU time.

| Build | Submissions per second | Median interval | p95 | p99 |
|---|---:|---:|---:|---:|
| Prototype | 119.12 | 8.330 ms | 8.593 ms | 11.819 ms |
| Updated | 119.29 | 8.331 ms | 8.665 ms | 9.456 ms |

[Halo picture QA](halo-picture.json) covers the central 628 × 628 region for 120 frames at a fixed 60 Hz. Bloodshot reported zero flash warnings, violations and abrupt frame changes for this fixture. Actual audio, artwork and refresh rates vary.


## Control alignment

The [pixel test results](controls.txt) include 228 checks in the Mac app captures and 204 per platform in Linux ARM64, Linux x86-64 and Wine. These include repeated controls across different sizes, individual icons, sidebar labels, and menu insets. The General panel was checked at 1240 × 792 and 840 × 590 logical pixels. The test measures visible ink with the rounded edge excluded. Its button tolerances are 1.5 logical pixels horizontally and 1.25 vertically. The Mac device gate runs the test against 34 captures covering dark and light palettes, the new service dialogs and title sharpness on Retina.

Build `4dee097` adds a separate progress fixture. It simulates 16 frames at 120 Hz with 30 Hz audio updates on a 336-point bar for a 28-second track. The tip, gray rail and hover handle advanced on all 15 steps for Pulse, Line and Spectrum at both 2× density on macOS and 1× on Linux and Wine. The [raw measurements](controls.txt) give travel and step ranges in logical points. This verifies subpixel rendering under a controlled clock. It does not measure live frame pacing.

The nine additional [native window checks](../scripts/check-window-macos) use macOS window captures because the GPU framebuffer omits native buttons. At window widths of 1240, 920 and 1140 points the close, minimize and zoom centers were within one point of the intended positions. [Two consecutive resize sequences](native-controls.txt) passed, including the switch to a collapsed sidebar and back. The script runs a temporary profile, resizes only that window and needs Accessibility and Screen Recording permission.

For the large white title, the pixel test measures the strongest green-channel transition per horizontal scanline and takes the median. On the original 2× home capture the value was 85 out of 255. Rendering at physical resolution produced 236 on Home and 211 on Now Playing. The test requires at least 160 for this specific fixture. It does not measure every font or fallback script.

## List scrolling on December 29, 2026

Apple M5 Pro, macOS 27.3.1, Blood 0.0.26 release builds, 1240 × 792 logical window with the queue open. The [raw measurements](list-scroll.json) compare 3b843e2 with the scroll changes in this revision. The baseline catalog run adds only the offline fixture and its argument handling to 3b843e2. Each workload advances 38 points per frame for three launches, discarding 45 warm-up frames per launch. The table pools 720 intervals per cell, with nearest-rank percentiles.

| Workload | Build | Submissions/s | Median | p95 | p99 |
|---|---|---:|---:|---:|---:|
| Library, 10,000 rows | Baseline | 60.00 | 16.666 ms | 18.303 ms | 18.574 ms |
| Library, 10,000 rows | Updated | 120.02 | 8.335 ms | 8.557 ms | 8.845 ms |
| Catalog playlist, 5,000 rows | Baseline | 60.00 | 16.666 ms | 18.309 ms | 18.632 ms |
| Catalog playlist, 5,000 rows | Updated | 120.01 | 8.333 ms | 8.576 ms | 8.773 ms |

Run the release executable with `--frames --scroll` for the library or `--frames --catalog` for the playlist. Both modes simulate the scroll offset without contacting a service. The new macOS pacing ceiling accounts for the higher submission rate. The measurements include frame pacing and exclude physical display timing, gesture latency, network traffic and cold artwork decoding. They cannot establish a change in CPU or GPU cost per frame.

## YouTube stream startup on December 29, 2026

Apple M5 Pro, macOS 27.3.1, Blood 0.0.26 native device tests, yt-dlp 2026.12.12, Deno 2.9.10, FFmpeg 9.1 and curl 8.14.1. Each run dispatched playlist Play on the same short public speech clip through the Chrome fallback with a fresh app profile. A muted Core Audio probe detected nonzero output after the playhead passed 20 ms. Times below are cumulative milliseconds from Play in instrumented test builds. Network and extractor caches could vary across runs.

| Build | Public check starts | Browser starts | Address ready | First range starts | First range ready | Decoder starts | PCM ready | Mixer |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 8452d69, public extractor first, 256 KiB | 88 | 2367 | 6091 | 6102 | 6836 | 6846 | 6909 | 7000 |
| Public player first, 64 KiB | 110 | 562 | 5106 | 5123 | 5683 | 5694 | 5736 | 5821 |
| Same, skip unused manifests and translations | 106 | 490 | 4099 | 4109 | 4545 | 4553 | 4604 | 4687 |
| Same, second run | 94 | 541 | 4453 | 4463 | 4941 | 4950 | 4986 | 5074 |

In the last run a seek to one second at 5084 ms reached the probe at 5197 ms. The sample is too small to attribute all the variation to any one change or predict latency on another connection. The synthetic eight-hour fixture separately exercises long seeks.

Using the same machine and toolchain with the four-range cache, the loopback test served a 75,465,079-byte, 29,557-second M4A tone. The first request covered bytes 0–65,535. Decoding the first two minutes used nine further 32 KiB requests, through byte 360,447. Seeking back to 105 seconds made no new request. The jump to 14,000 seconds read bytes 35,757,030–35,789,797. Seeking again to 14,001 seconds made no new request. The last jump to 29,553 seconds read bytes 75,453,579–75,465,078. These are media payload ranges from one local run, excluding HTTP overhead.
