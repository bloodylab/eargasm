<div align="center">
  <img src="assets/eargasm.png" width="96" height="96" alt="">
  <h1>Eargasm</h1>
  <p>A native music player for macOS, Windows and Linux, written in Blood.</p>
  <p><a href="#install">Install</a> · <a href="docs/guide.md">Listening guide</a> · <a href="docs/commands.md">Commands</a> · <a href="docs/coverage.md">Feature coverage</a> · <a href="docs/verification.md">Verification</a> · <a href="perf/README.md">Measurements</a> · <a href="ARCHITECTURE.md">Architecture</a></p>
</div>

![Eargasm Home in Blood with an audio-reactive backdrop, the local library and a three-song queue](docs/home.png)

Drop a folder onto the window and pick a track. Eargasm keeps your library, playlists and listening history on your computer. The player runs without a browser or an account. It remembers your queue and playback position, then waits for you to press play.

## Install

Choose the archive for your machine from a tagged release or a completed **Native checks** workflow. For a workflow build, unpack the GitHub artifact first. Each package includes the player, artwork, shaders, fonts and three short original tracks.

| System | Archive | How to run |
|---|---|---|
| macOS 15 or later, Apple Silicon | `Eargasm-macos-arm64.zip` | Unzip, move **Eargasm.app** to Applications and open it. |
| Windows x64 | `Eargasm-windows-x86_64.zip` | Extract the whole directory and launch **Eargasm.exe**. Keep the adjacent `assets` directory. |
| Linux x86-64 | `Eargasm-linux-x86_64.tar.gz` | Extract the archive and run `./eargasm` inside the extracted folder. |
| Linux ARM64 | `Eargasm-linux-arm64.tar.gz` | Use the same steps on an AArch64 system. |

These are preview builds. The Mac app is ad hoc signed and unnotarized. Windows builds are unsigned. If your system blocks a downloaded build, you can [build from source](#build-from-source). Compare the archive’s SHA-256 digest with the entry in the release’s `SHA256SUMS` before installing.

- **macOS** — Run `shasum -a 256 Eargasm-macos-arm64.zip`.
- **Windows** — Run `Get-FileHash .\Eargasm-windows-x86_64.zip -Algorithm SHA256` in PowerShell.
- **Linux** — Run `sha256sum Eargasm-linux-*.tar.gz`. Use a recent glibc distribution with X11 or XWayland. For a desktop entry and a command in `~/.local/bin`, run `./install` from the extracted folder. This installs for your user only.

The renderer needs OpenGL 3.3. On Linux, install Zenity for the folder chooser. Dragging files works without it. FFmpeg and ffprobe add metadata, embedded covers, extra audio codecs and audio analysis. Optional local video uses libmpv 2. Connected services use curl 8.3 or later.

## Inside the player

| Discover music | Shape a playlist |
|---|---|
| ![Discover showing local listening shortcuts and mood filters](docs/discover.png) | ![Smart playlist editor matching liked tracks with four stars or more](docs/smart.png) |
| Browse charts for 68 countries, new releases, moods, podcasts and artists you follow. | Combine ratings, genres, years, play counts and time since last listen. Choose a sort order and a limit. |
| **Tune your headphones** | **Open the stage** |
| ![Headphone calibration with a balance control and A/B listening](docs/calibration.png) | ![Now Playing with a vinyl sleeve, the queue and ECG progress](docs/record-queue.png) |
| Calibrate headphones, drag a ten-band EQ curve and save named presets. Hold to compare the sound on each output. | Press **F11** for Now Playing and **S** to change layouts. Switch between visuals, synchronized lyrics and the queue without leaving the stage. |

![Crimson Tide with a cover above sound-driven hills and a reflective valley](docs/tide.png)

- **Now Playing** has ten scenes. Open the sliders to try Crimson Tide’s 3D terrain, turn the cover into a vinyl sleeve or follow lyrics in Typography. Adjust motion, intensity and background independently. Choose a Pulse, Line or Spectrum timeline. Hover for a time preview or drag to seek.
- **Playback** supports MP3, FLAC, WAV and Ogg Vorbis directly. Choose gapless transitions, a fixed crossfade or a mix guided by energy and beat analysis. Adjust pitch and speed independently.
- **Library** includes an optional offline demo collection and supports watched folders, draggable queue entries, album and artist views, configurable song columns, M3U import and export, grouped playlists and seven rotating library snapshots.
- **Lyrics** follow line and word timestamps in LRC files. Click to seek, Shift-click to copy a range, or add a translation sidecar. Online lyric lookup is opt-in.
- **Appearance** includes dark and light palettes, a custom RGB picker, album accents, animated covers, refractive glass, a synchronized Like pulse and subtle hover and press feedback, four mini-player shapes, seasonal particles and reduced motion.
- **Desktop controls** include native menus, editable shortcuts, media controls, a sleep timer, optional background playback and [62 terminal commands](docs/commands.md) with JSON queries and shell completions. Linux adds MPRIS.
- **Listening history** includes a daily calendar, recent plays, favorites and optional ListenBrainz reporting.

## Connect a library

Open **Settings → Desktop → Accounts** to connect Jellyfin or an OpenSubsonic server with an API key. Play or queue a track after saving a local copy. Browse server playlists, preview which tracks match and confirm creates or appends. Cider is optional for controlling a separate local Apple Music session.

Catalog search retrieves metadata. **Play local** plays a unique library match. **Open** hands external playback to the provider. Eligible podcast episodes download before playback and remember their own positions. See [connections and privacy](docs/guide.md#optional-connections) for credential storage, reporting, proxy settings and service limits.

## Build from source

Install Blood 0.0.25, Clang 16 or later, Git, an authenticated GitHub CLI and Z3. The [build guide](docs/guide.md#build-from-source) lists platform packages and device checks. Run these commands from the repository root.

**macOS and Linux**

```sh
scripts/setup
scripts/check
scripts/package
target/eargasm
```

**Windows** requires an x64 Developer PowerShell with LLVM, lld-link, the Windows SDK and MSVC build tools.

```powershell
./scripts/setup.ps1
blood check
blood lint --dead --entry eargasm.main
blood test --skip-tag device,loopback,catalog
blood build -o eargasm.exe
./eargasm.exe
```

For development on macOS and Linux, `scripts/dev` uses an isolated profile and restarts a successful build when playback pauses. The [GitHub-hosted workflow](.github/workflows/check.yml) builds four packages on pushes and pull requests. A matching version tag publishes the validated archives and their checksums.

[Shortcuts and CLI](docs/guide.md#keyboard-and-terminal) · [Screenshots](docs/gallery.md) · [Verification scope](docs/coverage.md#proof-boundaries) · [Credits and asset licenses](docs/guide.md#credits)
