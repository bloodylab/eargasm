<div align="center">
  <img src="assets/eargasm.png" alt="" width="108" height="108">
  <h1>Eargasm</h1>
  <p><strong>A native music player for your own collection.</strong><br>
  Built in Blood for macOS, Windows and Linux.</p>
  <p>
    <a href="https://github.com/bloodylab/eargasm/actions/workflows/check.yml"><img alt="Native build and CI status" src="https://github.com/bloodylab/eargasm/actions/workflows/check.yml/badge.svg?branch=main"></a>
    <a href="https://github.com/bloodylab/eargasm/releases"><img alt="Latest release" src="https://img.shields.io/github/v/release/bloodylab/eargasm?color=ff305e&amp;labelColor=251921"></a>
    <a href="docs/releases/v0.1.3.md"><img alt="Source 0.1.3" src="https://img.shields.io/badge/source-0.1.3-ff305e?labelColor=251921"></a>
    <a href="https://github.com/anomalyco/blood/releases/tag/v0.0.26"><img alt="Blood 0.0.26" src="https://img.shields.io/badge/Blood-0.0.26-c82046?labelColor=251921"></a>
    <a href="docs/verification.md"><img alt="207 Z3 proofs" src="https://img.shields.io/badge/Z3-207%20proofs-943453?labelColor=251921"></a>
  </p>
  <p>
    <a href="#install"><strong>Get Eargasm</strong></a> &nbsp;·&nbsp;
    <a href="docs/gallery.md">Screenshots</a> &nbsp;·&nbsp;
    <a href="docs/guide.md">Listening guide</a> &nbsp;·&nbsp;
    <a href="#cli">Install the CLI</a> &nbsp;·&nbsp;
    <a href="#build-from-source">Build</a>
  </p>
</div>

[![Eargasm Home with the crimson waveform, three bundled tracks, playback controls and the queue](docs/home.png)](docs/gallery.md)

Drop a folder onto the window, pick a track and press <kbd>F11</kbd>. Eargasm turns the music into a live visual, follows timed lyrics and keeps your queue within reach. Your files, playlists and listening history stay on your computer. Local playback works offline without an account.

<a id="install"></a>
## 📦 Install

**macOS 15+ (Apple Silicon) and Linux (x86-64 or ARM64)** · Run this in your terminal for a fresh install.

```sh
curl -fsSL https://raw.githubusercontent.com/bloodylab/eargasm/main/install.sh | sh
```

The [installer](install.sh) detects your platform, downloads the latest stable archive and verifies its SHA-256 checksum. It installs for your account without `sudo`. Open **Eargasm** in `~/Applications` on macOS or from the app menu on Linux.

**Homebrew on macOS and Linux** · The [BloodyLab tap](https://github.com/bloodylab/homebrew-tap) installs the player, links the `eargasm` CLI and includes FFmpeg and yt-dlp as dependencies.

```sh
brew install bloodylab/tap/eargasm
```

Open **Eargasm** in Applications on macOS or run `eargasm` in a Linux desktop session. To update a Homebrew installation, run `brew upgrade --cask bloodylab/tap/eargasm`.

**Windows and manual downloads** · [Latest release](https://github.com/bloodylab/eargasm/releases/latest) · [What’s new in 0.1.3](docs/releases/v0.1.3.md)

| Platform | Archive | Start listening |
| --- | --- | --- |
| 🍎 macOS 15+ · Apple Silicon | [**Mac DMG**](https://github.com/bloodylab/eargasm/releases/latest/download/Eargasm-macos-arm64.dmg) · [ZIP](https://github.com/bloodylab/eargasm/releases/latest/download/Eargasm-macos-arm64.zip) | Open the DMG, drag **Eargasm** to **Applications**, eject the disk and launch the installed copy. |
| 🪟 Windows · x64 | [**Windows Setup**](https://github.com/bloodylab/eargasm/releases/latest/download/Eargasm-windows-x86_64-setup.exe) · [Portable ZIP](https://github.com/bloodylab/eargasm/releases/latest/download/Eargasm-windows-x86_64.zip) | Run Setup for your account, or extract the whole ZIP and open **Eargasm.exe**. |
| 🐧 Linux · x86-64 | [`Eargasm-linux-x86_64.tar.gz`](https://github.com/bloodylab/eargasm/releases/latest/download/Eargasm-linux-x86_64.tar.gz) | Extract and run `./eargasm` in the folder, or run `./install` for a per-user desktop entry. |
| 🐧 Linux · ARM64 | [`Eargasm-linux-arm64.tar.gz`](https://github.com/bloodylab/eargasm/releases/latest/download/Eargasm-linux-arm64.tar.gz) | Use the same steps on an AArch64 system. |

For a development build, sign in to GitHub, open a successful [Native checks run](https://github.com/bloodylab/eargasm/actions/workflows/check.yml?query=branch%3Amain+is%3Asuccess) and download the `eargasm-*` artifact for your platform.

**Updates** · Open **Settings → Desktop → Software updates**. Packaged builds check daily. Choose **Install & Restart** when you’re ready. You can turn off automatic checks and check manually at any time. The updater verifies a signed release manifest and the archive digest before installation.

**Code signing.** macOS builds are ad hoc signed and unnotarized. Windows builds are unsigned. If your system blocks a download, you can [build locally](#build-from-source).

<details>
<summary>Verify a download and check system requirements</summary>

Compare the archive digest with `SHA256SUMS` from the same release or the **checksums** artifact from the same workflow run.

| System | Command |
| --- | --- |
| macOS | `shasum -a 256 Eargasm-macos-arm64.dmg` |
| Windows PowerShell | `Get-FileHash .\Eargasm-windows-x86_64-setup.exe -Algorithm SHA256` |
| Linux | `sha256sum Eargasm-linux-*.tar.gz` |

The renderer requires OpenGL 3.3. Linux packages support glibc 2.39 or later with X11 or XWayland, including Ubuntu 24.04 and Debian 13. Zenity enables the folder chooser. Dragging files works without it.

Install FFmpeg and ffprobe for metadata, embedded covers, additional codecs and audio analysis. Local video needs libmpv 2. Connected services use curl 8.3 or later. [YouTube Music streaming](docs/guide.md#catalog-and-podcasts) also needs FFmpeg and can use yt-dlp with Deno.

</details>

## 🎧 Make it yours

The three included tracks let you try the player immediately. Manage them under **Settings → General → Music sources**.

| 🎚️ Tune each output | 🪄 Build a smart playlist |
| --- | --- |
| [![Ten-band equalizer with a custom curve and a selected frequency](docs/eq.png)](docs/eq.png) | [![Smart playlist matching liked tracks with at least four stars](docs/smart.png)](docs/smart.png) |
| Drag the EQ curve, calibrate each ear and hold to compare. Save a separate preset for your headphones and speakers. | Bring back favorites you haven’t heard in a month. Combine ratings, genres, play counts and time since last listen. |
| **💿 Spin a record** | **🌊 Follow the sound** |
| [![Vinyl Studio with a record sliding out from the album sleeve](docs/record.png)](docs/record.png) | [![Crimson Tide with a cover suspended above a 3D landscape](docs/tide.png)](docs/tide.png) |
| Click the cover or press <kbd>F11</kbd> for Now Playing. Press <kbd>S</kbd> to cycle layouts and drag the queue grips to change what plays next. | Choose from ten scenes, including Halo, Vinyl Studio and Crimson Tide. Set the intensity, switch to reduced motion or keep just the artwork. |

[Explore the full gallery →](docs/gallery.md)

- **Playback** · MP3, FLAC, WAV and Ogg Vorbis play directly. Choose gapless transitions, a fixed crossfade or a mix guided by beat and energy analysis. Adjust pitch and speed independently.
- **Queue** · Undo a replacement or a clear to return to the previous song and position. Turn on private listening in General settings to pause history, play counts and scrobbling.
- **Library** · Watch folders, sort and rearrange columns, group playlists, import or export M3U files and restore one of seven recent snapshots.
- **Lyrics** · Follow line and word timestamps in LRC files, add a translation sidecar, click a line to seek or Shift-click to copy a range. Online lookup is opt-in.
- **Appearance** · Pick a palette, choose a custom color or follow the album artwork. Adjust glass and blur, choose a mini-player shape and switch the timeline between Pulse, Line and Spectrum.
- **Desktop** · Use media keys, editable shortcuts, a sleep timer and optional background playback. Linux also supports MPRIS.

## 🌍 Beyond your folders

Search YouTube Music or open a playlist in **Discover**. Choose **Play** to stream a song or **Queue** to add it for later. Eargasm buffers audio in memory and needs a connection for replay. **Play local** uses a matching file on your computer.

Streaming requires FFmpeg and curl 8.3 or later. If YouTube requests sign-in, Eargasm can use yt-dlp with cookies from your browser. [Streaming requirements and privacy](docs/guide.md#catalog-and-podcasts)

Browse charts for 68 countries, new releases, podcasts and artists you follow. Podcast episodes download before playback and remember their own position.

Connect **Jellyfin** or **OpenSubsonic** in **Settings → Desktop → Accounts**. Save music locally, browse remote playlists and preview matches before confirming changes. ListenBrainz reporting and control of a separate local Cider session are optional.

[Connections and privacy](docs/guide.md#optional-connections) · [Feature coverage and limits](docs/coverage.md)

<a id="cli"></a>
## ⌨️ Install the CLI

1. Open Eargasm from its permanent location. On Mac, use the copy in **Applications**.
2. Go to **Settings → Desktop → Command line (eargasm)** and select **Install in PATH**.
3. Restart your terminal and run `eargasm --version`. In Windows PowerShell, use `eargasm --version | Out-String`.

On Linux, **Already linked** means the desktop installer created the command. Keep `~/.local/bin` on PATH.

This setting applies to your account. On macOS and Linux, Eargasm creates `~/.local/bin/eargasm` and can add that directory to your zsh or Bash startup file. On Windows, it adds the app folder to your user PATH. Choose **Remove CLI** in the same row before moving the app. [Shell setup and troubleshooting](docs/guide.md#keyboard-and-terminal)

<details>
<summary>Find the CLI setting</summary>

![Desktop settings with Install in PATH on the Command line row](docs/cli-install.png)

</details>

With the player open, try these commands with the bundled tracks.

```sh
eargasm find First Light --limit 5
eargasm play-search --kind album First Light
eargasm queue-next Static Bloom
eargasm now-playing
eargasm timer 30
```

[All 62 commands](docs/commands.md) include JSON queries, live playback updates and shell completions. The reference also covers the macOS app path and Windows PowerShell.

<a id="build-from-source"></a>
## 🛠️ Build from source

Install [Blood 0.0.26](https://github.com/anomalyco/blood/releases/tag/v0.0.26), Clang 16+, Git and an authenticated GitHub CLI. The macOS and Linux checks use Z3. Packaging requires Node.js and Go 1.24 or newer for the separate update helper. Building the Mac installer also requires Python 3.11+ with venv and the Xcode command line tools. See the [build guide](docs/guide.md#build-from-source) for platform packages and device tests.

```sh
gh repo clone bloodylab/eargasm
cd eargasm
```

**macOS and Linux**

```sh
scripts/setup
scripts/check
scripts/package
target/eargasm
```

Use `scripts/dev` for an isolated development profile and automatic rebuilds.

**Windows** · Open an x64 Developer PowerShell with LLVM, lld-link, the Windows SDK and MSVC build tools.

```powershell
./scripts/setup.ps1
blood check
blood lint --dead --entry eargasm.main
blood test --skip-tag device,loopback,catalog
blood build -o eargasm.exe
./eargasm.exe
```

## 🧪 Builds and verification

[GitHub Actions](.github/workflows/check.yml) builds four packages on GitHub-hosted runners. Pushing a tag that matches the package version starts a release. The workflow checks the version, archives and SHA-256 digests before publishing the downloads.

The [verification suite](docs/verification.md) checks 207 properties across 35 Z3 models, including queue reordering, seek bounds and layout spacing. Device tests exercise rendering and playback separately.

[Architecture](ARCHITECTURE.md) · [Measurements](perf/README.md) · [Contributor guide](AGENTS.md) · [Credits and asset licenses](docs/guide.md#credits)
