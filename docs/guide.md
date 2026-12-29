# Eargasm listening guide

[Install the player](../README.md#install) · [Capabilities and limits](coverage.md) · [Architecture](../ARCHITECTURE.md)

## Start listening

The app includes three short original instrumentals. Use **Add music**, drag a folder onto the window, or launch with file paths. Manage the bundled **Eargasm Originals** source under **Settings → General → Music sources**. If your library is empty, choose **Music sources** on Home. **Enable** restores the three songs offline, even if an older version removed them. **Disable** hides them and stops playback if a demo is playing. Imported music keeps playing. Settings also has reduced motion, playback speed, crossfade, sound presets, excluded tracks and a sleep timer.

Select a song anywhere on its row to play it. The heart and three-dot menu have independent actions. Pinned tracks appear first on Home in the default sort order. Right-click a track or use the three dots to browse its artist, album or genre. Use the same menu for queue actions, playlists, ratings, exclusion and pins. Drag the six dots to move a queue entry. The preview shows its new position. Hold near the top or bottom to scroll. Release outside the list or press Escape to cancel. Hover over an upcoming track to reveal a separate remove button beside its grip.

The Back arrow stays to the left of Search, including on **Keyboard shortcuts**. In Now Playing it sits beside the centered **Visuals**, **Lyrics** and **Queue** tabs. Back returns to the previous view, including its scroll position. The smaller arrows beside page numbers only change pages within a view.

When you disable the bundled source, Eargasm saves the demo ratings and likes. It restores demo entries to a queue, history or playlist if the remaining entries are unchanged. Edits take precedence. An older version that already removed those details cannot supply them.

**Editing and search.** Playlist names, smart rules, EQ presets, scheduled pauses and custom proxies each have a dedicated dialog. Use Enter to save a text edit or Escape to cancel. Choose **Delete** in the confirmation dialog to remove a playlist. Quick Actions has a separate filter and keeps your current music search intact.

**Fullscreen on Mac.** Use the green button, **View → Enter Full Screen**, Control–Command–F or F. Exit full screen before switching to the mini player. The player remembers your regular window size.

The player sits between the full-height navigation and Queue or Lyrics panels. When space is tight, Shuffle and Repeat move to either end of the timeline. Now Playing keeps its compact bar.

### Now Playing

Click the cover in the player or press **F11**. Choose **Queue** to reorder the upcoming tracks, **Lyrics** to follow the words, or **Visuals** to put the cover front and center. The queue summary includes the total duration of the upcoming tracks when every duration is known. Press **S** to cycle through all seven layouts. Click the cover in the player again to return.

Click the sliders button in the upper right to preview changes while listening. In **Settings → Appearance → Now Playing**, select a tile and click **Open stage**.

- **Crimson Tide** lifts a 3D landscape from recent audio. A reflective valley runs toward the album cover. **Aurora** draws curtains of light. **Bloodstream** adds moving particles.
- **Halo**, **Eclipse** and **Resonance** surround the artwork with a spectrum, a corona or ripples. **Silk II** draws ribbons.
- **Vinyl Studio** spins with the playback clock. Click an adjacent jacket to change tracks when space permits. **Artwork** keeps the cover still. **Typography** follows timed lyrics and falls back to the title.

Change the composition, background, intensity and speed below the previews. Drop a local JPG or PNG onto the stage or its settings to set a picture. The profile stores its path. Cinema uses a matching local video. Escape dismisses the live picker.

![Visualizer and progress choices at the minimum window size](visual-settings.png)

Choose the progress style separately. **Pulse** highlights a stationary ECG pattern on the portion you’ve heard. Its spacing is decorative. **Line** stays flat. **Spectrum** follows the eight audio bands. Hover for a time preview, drag to scrub and release to seek once. Pausing freezes the motion. Scrubbing and reduced motion give you a flat line.

### Lyrics and cover art

Place a UTF-8 lyric file beside a track with the same base name and the extension `.lrc`. Click a line to seek. Shift-click two lines to copy the range. Enhanced LRC word timestamps work, and matching `.latin.lrc` or `.translation.lrc` files can add a second line.

Place `cover.gif`, `cover.jpg`, `cover.png`, `folder.gif`, `folder.jpg` or `front.jpg` beside an album before importing it. Animated GIF covers run during playback with full motion. The first frame displays when paused or using reduced motion. Animation is limited to 1024 pixels per side, 120 frames, 8 MiB compressed and 64 MiB decoded. Larger valid GIFs can fall back to a still image.

### Keyboard and terminal

To run `eargasm` from any folder, open **Settings → Desktop → Command line (eargasm) → Install in PATH**. On macOS, drag Eargasm to Applications and open that copy first. Open a new terminal and try `eargasm --version`. If another command takes precedence, check `command -v eargasm` or `where.exe eargasm` on Windows.

- macOS and Linux install a launcher at `~/.local/bin/eargasm`. If the app cannot see that directory on PATH, it appends a marked PATH line to `~/.zshrc` for zsh or `~/.bashrc` for Bash. For other shells, custom startup files or a login shell that skips these files, add `~/.local/bin` to PATH yourself.
- If the Linux desktop installer already linked this copy, the row shows **Already linked**. Keep `~/.local/bin` on PATH for the desktop entry. The app preserves this link.
- Windows adds the folder containing `eargasm.exe` to your user PATH through `%EargasmCliDirectory%`. Restart the terminal application to pick up the change.
- Choose **Remove CLI** before moving or deleting the app. Eargasm checks that the launcher or PATH entry belongs to this copy. If you edited the launcher or added lines after the shell snippet, review those changes manually. Removal leaves the player and library in place.

See the [command reference](commands.md) for all 62 commands, JSON examples, page names, queue positions and shell completion.

| Shortcut | Action |
|---|---|
| Space, M | Play or pause, mute |
| Left / Right | Seek ten seconds, or 0.1 seconds with Shift |
| Ctrl + Left / Right | Previous or next track |
| Ctrl + Up / Down | Volume |
| Ctrl + K / O | Search or add folder |
| Ctrl + A | Select all text in the active field. Type or paste to replace it, or press Backspace to clear it. |
| Ctrl + 1 through 4 | Home, search, library, discover |
| Ctrl + L / Y / M | Queue, lyrics, mini player |
| Ctrl + Shift + P | Quick actions |
| F11, S, B, F | Now playing, switch stage, switch backdrop, toggle fullscreen |
| F1 | Edit up to two shortcuts per action |

Drag to select part of a field, double-click a word or triple-click to select the whole line. Hold Shift while clicking or using the arrow keys to extend the selection. Account keys and tokens stay masked, with Copy and Cut disabled.

Command also works as Ctrl on macOS. The player remembers the queue and position and waits for play on launch. Your library lives under `~/.eargasm` or the Windows user profile. Set `EARGASM_HOME` to choose another directory. Closing the window stops the app by default. **Settings → Desktop** can enable background playback, notifications and sleep inhibition. Use **Show Eargasm** in the tray or pass `--show` to restore the window. A second invocation controls the open window for that profile.

```sh
./eargasm --status
./eargasm --follow
./eargasm --pause
./eargasm --mute
./eargasm --timer 30
./eargasm --stop-at 23:30
./eargasm --play "Vermilion"
./eargasm --queue "Afterimage"
./eargasm --play-pause
./eargasm --next
./eargasm --previous
./eargasm --seek 0:12
./eargasm --volume +5
./eargasm --like on
./eargasm --shuffle off
./eargasm --repeat all
./eargasm --show
```

## Organize and personalize

In **Library**, open an album, artist, genre or playlist in place. Press Space over its cover to toggle the track list. To group playlists, enter a name such as `Road/Friday`. Drag a column heading onto another heading in the wide song table to reorder columns. Click a heading to sort. Eargasm saves the column order.

Choose **Smart rule** in a playlist to set filters, order and a track limit. Click **Save** or press Enter. Escape cancels the draft. Clearing the rule restores the manual track list. The text field accepts up to 255 UTF-8 bytes. For example, `liked genre:jazz unheard:30 order:random limit:25` picks up to 25 liked jazz tracks that you have never played or last heard at least 30 days ago. The mix changes each day.

| Control | Rule text |
|---|---|
| Combine | Require all conditions by default. Add `any` for alternatives. Repeated words in a field stay together. |
| Text | `title:rain artist:blue album:light genre:jazz` |
| Flags | `liked clean explicit blocked unplayed never` |
| Year, seconds and plays | `year:2024 since:1990 until:2024 shortest:60 longest:240 plays:2 maxplays:10 stars:4` |
| Days | `older:30 within:7 unheard:90 added:14`. Older requires a recorded listen. Added requires a recorded import date. |
| Source | `source:local`, `source:jellyfin`, `source:subsonic` or `source:podcast` |
| Sort | Use `order:` with `title`, `added`, `plays`, `heard`, `unheard`, `stars`, `newest` or `random`. The default is library order. |
| Limit | `limit:25` applies after sorting. |

To merge a legacy JSON library, quit Eargasm and run `eargasm --import-library /path/to/old/library.json`. Use the executable inside the app bundle on macOS. The importer leaves the source untouched. It reads existing absolute local paths, matches catalog entries by a unique title and artist, and merges likes, play counts and named playlists, including folders and compatible smart rules. Import files requiring conversion first. Existing queues, history and same-name playlists win. The importer counts unmatched songs and unsupported rules as skipped. An unsupported rule skips its whole playlist. Exit code 2 means invalid input and 3 means the profile is busy or unavailable.

**Settings → General** offers a sleep timer and **Stop at…** for the next local time in HH:MM format. Set `--timer 0` to cancel. Enable **Watch imported folders** under **Music sources** to scan about once per minute. It adds new tracks, refreshes changed files and marks unavailable tracks as missing. Reconnecting a drive restores them. A rename keeps its history and ratings when the file has a unique identity and is rediscovered in the same scan. FFmpeg-generated audio and cover copies live under `decoded` in your profile. Keep the originals and avoid deleting this folder while the library uses those copies.

**Settings → Appearance** controls the glass, motion and backdrop strength. The interface uses the system font throughout. On macOS, Reduce Transparency takes priority over the glass switch. Drag unused space in the toolbar or sidebar to move the window.

Open **Settings → Sound → Equalizer**. Drag a point or select a frequency and use the minus and plus buttons for 0.5 dB steps within ±12 dB. Hold **Hold to compare** to hear the opposite bypass state. Choose **Save preset**, enter a name and press Enter. The current curve follows the selected output.

**Settings → Appearance → Liquid Glass** adjusts transparency and blur. The Album color theme blends cover colors over 900 ms. Reduced motion and battery mode switch immediately.

**Settings → Sound → Transition** cycles through gapless, fixed crossfades, adaptive mixing and beat-aware transitions. With FFmpeg installed, the last two modes analyze short local samples from both songs. If beat confidence is low, the player uses their energy instead. Speed and pitch are independent. **Volume leveling** honors ReplayGain tags. For untagged tracks, FFmpeg can measure integrated loudness against a −18 LUFS target with sample peak headroom. If the full scan exceeds two seconds, the player falls back to sampled levels. **Headphone calibration** lets you compare the saved correction with bypass and adjust balance and five frequency bands.

For a local video, place a matching MP4 or WebM beside the audio track, for example `Song.mp4` beside `Song.flac`. Press F11, then S to cycle to the video stage. The optional libmpv 2 library must be installed separately in a supported system location or placed next to the executable on Windows. The player decodes the video without its audio and follows the original track clock. The animated stage remains available without libmpv.

**Settings → Sound → Audio output** lets you select a device. Each explicitly selected device has its own bass, treble, room, effect and ReplayGain settings. System default shares one profile across whichever physical devices the OS selects. If a selected device goes away, choose a new output to resume.

**Discover → Statistics** shows the last 7, 30 or 365 days. The year view shows a daily calendar. Hover for details or click a date to keep its statistics visible. Counters start with this version, use UTC dates and track elapsed playback time independent of seeks or speed. The summary of all plays still includes older tracks.

With Eargasm closed, import and export local UTF-8 playlists using the commands below. Imports resolve relative paths beside the playlist and preserve duplicates. URLs and missing files are skipped. Add formats requiring conversion through the app first. Export skips YouTube Music streams, evaluates smart rules at the time of export and refuses to replace an existing file.

```sh
eargasm --import-m3u /music/Road.m3u8
eargasm --export-m3u Road /music/Saved.m3u8
```

Select **Settings → Appearance → Theme** to switch between Blood, Daylight, Amber, Iris, Jade and Album color. Album color samples the current cover. Choose **Custom** in the same grid. Drag the rainbow slider to choose a hue, then move across the field for saturation and up or down for brightness. The preview shows the controls, exact hex value and RGB channels. Dark accents are lightened on controls for readability. **Apply** saves the theme. **Cancel**, Back and Escape discard the preview. Choosing a preset keeps your saved custom color.

![Seven themes with previews of playback controls](themes.png)

![Choosing a custom hue and checking the preview before applying](colors.png)

On the first changed save of each session the previous validated library is archived. Up to seven snapshots are kept. For recovery, quit the app, preserve the current `library.json` separately and copy a chosen `backups/library-N.json` to `library.json`. The highest number is newest. These snapshots contain library metadata, playlists and settings. Audio files are separate.

## Optional connections

Use **Settings → Desktop → Accounts** to choose a service. Enter the server address first. Changing it clears the token field. Press Tab to switch fields, paste a token and choose **This session** to try it without saving credentials. Use the storage option to keep the account after quitting. Select **Remove** and confirm to disconnect a saved account.

| Platform | Saved credentials |
|---|---|
| macOS | Keychain, with a marker in your profile |
| Windows | Credential Manager, with a marker in your profile |
| Linux | A private file with mode `0600` in your profile. The file is unencrypted. |

An environment override replaces the entire service configuration at launch. A partial override can disable that service. Remove the override and restart to edit the account here. Keep profiles and diagnostic output private.

![Account editor with empty fields](accounts.png)

### Catalog and podcasts

**Cider is optional.** With no Cider configuration, the app does not contact it. For Apple Music library search and playback control in a running local Cider instance, set `EARGASM_CIDER_PORT` and, if required, `EARGASM_CIDER_TOKEN`. Cider manages its own playback and queue.

Click in Search or the country filter to place the cursor. Drag to select text, double-click a word or triple-click the whole field. Shift-click or Shift+Left/Right extends the selection. Type or paste to replace just the selection.

Search works locally as you type. Select a catalog category to send your query to YouTube Music, or **Podcasts** to search Apple Podcasts. Click the country flag beside **Top 50** to search 68 chart countries or enter a two-letter code. The chart uses Apple storefronts. Choose an album, artist or playlist to see the track list. **More** appends the next available page, preserving duplicates and scroll position. **Retry** repeats a failed page. Back or Escape restores the search results at the same scroll position. **Open** takes you to the provider.

For a YouTube Music song, choose **Play** to start streaming or **Queue** to play it later. The player shows **Buffering…** while it waits for audio. You can pause, seek and skip with the usual controls. A seek requests audio at the new position. If the stream address expires, Eargasm tries once to refresh it and continue.

Eargasm saves the public video ID and track details in your library. The audio stays in memory, so replay needs a connection. Eargasm can still use a playable copy saved by an earlier version. The first request reads up to 64 KiB. Eargasm then requests about eight seconds at a time, usually 32–128 KiB. It keeps the opening bytes and four recent chunks in memory for seeking. When you jump outside the buffer, the first new request reads at most 64 KiB. It supports sources up to 8 GiB in size and 24 hours in length.

Streaming requires FFmpeg and curl 8.3 or later. Eargasm first asks YouTube for a public stream. A sign-in requirement sends the request to [yt-dlp](https://github.com/yt-dlp/yt-dlp) with browser cookies. Other failures try yt-dlp without cookies first. The extractor can use Deno to run player scripts. It checks Chrome first, then Safari, Brave, Edge, Firefox and Chromium if a cookie store is missing. Eargasm keeps cookies and temporary stream addresses out of the library and logs. A rejected address lets the player try the remaining sources. Availability depends on YouTube and your connection.

**Play local** uses a unique local artist and title match. If a stream fails before the first audio arrives, Eargasm can search your connected Jellyfin or OpenSubsonic libraries for an exact match and save that copy for playback. An unavailable song reached during automatic playback can be skipped. Explicit Play shows the error and keeps the selected song. **Top 50** entries use local and connected libraries only.

**Play matches** replaces the queue with available local matches in result order, skipping excluded songs. Podcast episodes match a unique title and the show name in the album or artist field. Choose **Subscribe** beside a podcast to save it locally. Select its title to list episodes. **Play** and **Queue** prefer a local match. For an eligible publisher enclosure, they download and validate the episode before playback. Eargasm keeps a separate playback position for each downloaded episode. **Resume** continues from that position. Finishing an episode clears its bookmark. Use only episodes you have permission to save. This requires HTTPS, curl 8.3 or later and ffprobe. The download limit is 100 MiB. AAC, M4A and Opus need FFmpeg for conversion. **Open** takes you to the publisher’s listing. **Discover → Following → By artist** looks up one artist at a time in the Apple catalog. **Release feed** asks Apple for up to five followed artist names per batch, merges results by release date and retains the latest 250 entries. Leaving the feed stops additional requests. These features depend on curl and on catalog availability in the selected country.

**Find on LRCLIB** appears in an empty lyrics panel for eligible tracks. It sends a normalized title and artist on request, matches duration when known and caches the result under `lyrics` in your profile. Local sidecars take priority. Plain lyrics scroll manually. Greek, Russian, kana and Hangul reading aids use approximate letter mappings, without a dictionary.

### Private listening and queue recovery

**Settings → General → Private listening session** suspends history, play counts, calendar totals and new ListenBrainz or server scrobbles. The active song stays private until you start another track. The setting resets on restart. The queue, resume position and saved files still persist. Requests already sent cannot be recalled.

After replacing or clearing the queue, click **Undo** beside the queue count to recover the previous order, song, position and pause state. A later edit, a change to bundled music or a privacy change clears this one-step snapshot.

### Listening history and proxy

**ListenBrainz** is off by default. Entering a token in Accounts or launching with `EARGASM_LISTENBRAINZ_TOKEN` enables reporting of title, artist, album and duration for eligible tracks, plus a timestamp for completed listens. Tracks of at least 30 seconds qualify after half their duration or four minutes, whichever is shorter. Up to 500 pending listens persist under `listens-<token digest>.json` in the profile. Remove the account or unset the variable and restart to stop submissions. Remove that queue file with the app closed if you want to discard pending listens.

**Settings → Desktop → Network proxy** selects the launch environment, a direct route or a custom HTTP, HTTPS, SOCKS5 or SOCKS5H endpoint. The custom address must include a port and cannot include credentials. Localhost connections bypass the proxy.

### Connected libraries

The app makes no automatic catalog requests on startup. For a library you control, use Accounts or these launch variables. Use a URL without a trailing slash. HTTPS and loopback HTTP with an explicit port are supported.

| Service | Base URL variable | Credential variable |
|---|---|---|
| Jellyfin | `EARGASM_JELLYFIN` | `EARGASM_JELLYFIN_TOKEN` |
| Navidrome or another OpenSubsonic server supporting API keys | `EARGASM_SUBSONIC` | `EARGASM_SUBSONIC_KEY` |

Open search, enter a term and choose **Servers** or Ctrl+Enter. Select a result to play its existing offline copy or save an MP3 and play it when ready. Choose **Queue** to add it to the queue after saving or **Save** for offline access only. A newer playback request takes precedence over a delayed download. The server must support MP3 output. The worker passes the selected key to curl in its process environment. Keep them out of terminal history and shared development profiles. Subsonic places its API key in the server request URL, so review server logging. Both connections were tested against loopback fixtures.

Open **Settings → Desktop → Server playlists** and select a server to browse its playlists. Choose **Create playlist**, or open one and choose **Append tracks**. Select a local playlist and review the matching and skipped counts. Only saved tracks from the selected server qualify. Confirm once to send the request. A write accepts up to 500 matches, subject to request size limits. If the result is uncertain, refresh the server list before retrying to avoid duplicate tracks.

![Server playlist with per-track playback and queue actions](server-lists.png)

Set `EARGASM_SERVER_SCROBBLE=1` to report qualifying plays to the original Jellyfin or OpenSubsonic server. Reporting uses the same listening threshold as ListenBrainz. It is independent, best-effort and disabled by default. The stored media ID is bound to the provider and a digest of its base URL. Save older downloads again to record that association. **Save** always requests a fresh copy.

## Software updates

In packaged builds from 0.1.2 onward, choose **Check for Updates** from the app menu or open **Settings → Desktop → Software updates**. Automatic checks run daily on a normal launch. Disable them on that panel to use manual checks only. Automatic checks skip custom profiles and command-line launches. A check contacts GitHub for the latest update manifest and verifies its signature. If you have 0.1.1 or earlier, quit Eargasm and install the new version manually.

**Install & Restart** downloads the archive for your platform and verifies its size, digest and signed version. Leave the app open during preparation. The helper replaces a writable installation after exit and starts the new version. Run the installed app outside the Mac disk image and retain the original folder name for a portable installation. If installation fails, keep your profile and replace the app using the appropriate package.

## Build from source

Packaging also requires Go 1.24 or newer. The Windows wizard uses Inno Setup 6.6 or newer in the 6.x series.

Packaging also requires Node.js and Go 1.24 or newer. Use Blood 0.0.26, Clang 16 or newer, Git, an authenticated GitHub CLI and Z3. The setup scripts verify raylib 6.2 release checksums and compile its audio module from the pinned source revision with FLAC enabled. The native window requires OpenGL 3.3. Install FFmpeg for tags via ffprobe, embedded artwork, extra codecs and device tests. For the optional YouTube Music extractor, install yt-dlp with its challenge scripts and Deno. The macOS app checks standard Homebrew paths as well as PATH.

On Linux, use a glibc system with X11 or XWayland. Install the GL and X11 development packages and Zenity for folder selection. On Debian 13 these include `libgl-dev libx11-dev libxrandr2 libxinerama1 libxcursor1 libxi6 libglib2.0-dev pkg-config libasound2t64 zenity libgtk-3-0t64 libpangocairo-1.0-0`. On macOS use Xcode's command line tools. To package the DMG, install Python 3.11+ with venv. Set `PYTHON` to its executable if needed. Packaging installs hash-pinned tools into a temporary environment and checks the signed app on a read-only mount. Both the DMG and ZIP land in `dist/`.

```sh
scripts/setup
scripts/check
target/eargasm
scripts/dev
```

The development watcher uses `target/dev` for state and an isolated compiler store. A successful build requests an orderly restart after playback pauses. Errors keep the last executable open. Close the window or create `target/stop` to stop the watcher. To control this session, set `EARGASM_HOME="$PWD/target/dev"` for your command.

On Windows, use an x64 Developer PowerShell with LLVM, lld-link, the Windows SDK and MSVC build tools. Run `./scripts/setup.ps1`, `blood check`, `blood lint`, `blood test --skip-tag device,loopback,catalog` and `blood build -o eargasm.exe`. Keep the executable next to the assets folder.

```sh
scripts/check --device    # display, audio device, FFmpeg with libopus, curl 8.3+, Node.js and Bloodshot 0.1.1
scripts/check-window-macos  # packaged app, Screen Recording and Accessibility
scripts/loopback          # local HTTP fixtures, curl 8.3+, FFmpeg with libopus, ffprobe and Node.js
scripts/check-mpris       # Linux private D-Bus, ALSA null PCM and Xvfb
scripts/check-linux-session  # Linux desktop service fixtures
scripts/package           # package the host release on macOS or Linux
```

## Credits

The icon atlas uses Lucide variants. The offline flag atlas uses [Twemoji 17.0.3](https://github.com/jdecked/twemoji/tree/v17.0.3) graphics under [CC BY 4.0](../assets/Twemoji-LICENSE.txt). Regenerate it with `node scripts/flag-atlas.cjs /path/to/twemoji` and @resvg/resvg-js 2.6.2. The fonts include static instances of Google Sans Flex. On Linux and Windows, a subset of DejaVu Sans provides fallback Arabic and Hebrew glyphs when the host lacks them. The licenses and attribution files for artwork, Lucide, Google Sans Flex, DejaVu Sans and raylib are in [assets](../assets/). The shader and Blood player are new implementations. The three demo excerpts were produced from one original Sound generation, then trimmed, faded and mastered.
