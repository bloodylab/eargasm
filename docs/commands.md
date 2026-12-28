# Eargasm from the terminal

Open **Settings → Desktop → Command line (eargasm) → Install in PATH**, restart your terminal and run `eargasm --version`. [Setup and removal](guide.md#keyboard-and-terminal) The examples below use `eargasm` on your PATH. On macOS, the installed executable is `/Applications/Eargasm.app/Contents/MacOS/Eargasm`.

On Windows, run `.\Eargasm.exe` from the extracted directory. Windows treats it as a GUI application, so use an explicit pipe or redirect output for console commands in both cmd and PowerShell. In cmd, run `.\Eargasm.exe status | more`. In PowerShell, run `.\Eargasm.exe status | ConvertFrom-Json` to inspect the status fields.

```sh
eargasm help queue
eargasm find First Light --limit 5
eargasm play-search --kind album First Light
eargasm queue-next Static Bloom
eargasm queue-list
eargasm seek -- -15
eargasm volume 40
eargasm timer 30
```

These examples use the included tracks. Play and queue commands act on the local library. A new window stays in the foreground until you close it. Open the app first when using controls from a script. Each invocation uses the profile selected by `EARGASM_HOME`.

## Read results

Library and queue queries use the saved profile while the window is closed and the current in-memory state while it is open. They never start playback. Use `status` to see whether a window exists. An active window returns a JSON object with the transport state after a successful control. Use `now-playing` for a status snapshot without local artwork paths. The optional `--raw` spelling also returns JSON. `follow` emits one JSON object per line, including changes in position, until interrupted.

```sh
eargasm find Static | jq '.items[] | {id,title,artist}'
eargasm queue-list | jq '.items[] | select(.current)'
eargasm commands | jq -r '.[] | select(.group == "Sound") | .usage'
```

- **Pagination** — Replace `[PAGE]` with `--limit N`, `--offset N` or both. The default limit is 50, the maximum is 100 and offsets start at zero. Each page contains `total`, `limit`, `offset` and `items`.
- **IDs** — Track, playlist and device IDs start at 1. Refresh IDs after editing the library or changing devices. Queue positions also start at 1. Two occurrences of the same track have distinct positions. The current occurrence can move but cannot be removed.
- **Times** — `seek 15` moves forward 15 seconds. `seek-to 15` jumps to 15 seconds. The older `--seek 15` is absolute, and `--seek +15` and `--seek -15` are relative. Other verbs accept the equivalent `--verb` form.
- **Pages** — Choose `home`, `search`, `library`, `discover`, `liked`, `history`, `pinned`, `settings`, `playing`, `keys`, `top`, `unplayed`, `rated`, `blocked`, `stats` or `followed`.
- **Files** — Pass paths directly, or use `eargasm -- ./play` for a filename that matches a command. Imports resolve against the caller's working directory. Close the window before M3U or legacy library transfers.
- **Failures** — Exit 0 means success. Invalid input or an unavailable selection normally returns 2. A busy profile, read error or missing reply returns 3. If a command times out, check the current state before repeating an edit.

## Shell completion

Print a script with `eargasm completion bash`, `zsh`, `fish` or `powershell`. Inspect the script, then load it in your shell. For example, in zsh with completion enabled, use `source <(eargasm completion zsh)`. Completion suggests command names. It does not read library contents.

## Command index

Use `eargasm help FILTER` to search by group, usage or description. Use `eargasm commands` for the machine-readable list.

<!-- commands:start -->

### Playback

| Command | Behavior |
|---|---|
| `play [WORDS...]` | Resume or play the first matching track. |
| `play-id ID` | Play a library track by ID. |
| `play-search [--kind song/artist/album/playlist] WORDS...` | Play every match in order. |
| `play-pause` | Toggle playback. |
| `pause` | Pause playback. |
| `stop` | Stop playback and reset the position. |
| `next` | Advance to the next track. |
| `previous` | Go back to the previous track. |
| `seek SECONDS` | Skip by seconds. Use a negative number to rewind. |
| `seek-by SECONDS` | Skip forward or backward by seconds. |
| `seek-to TIME` | Jump to seconds or M:SS. |
| `shuffle [on/off]` | Set shuffle or toggle it. |
| `repeat [off/all/one]` | Set repeat or cycle it. Also accepts context and track. |
| `speed PERCENT` | Set playback speed from 50 to 200. |
| `timer MINUTES` | Pause in 1 to 1440 minutes. Use 0 to cancel. |
| `stop-at HH:MM` | Pause at the next local time on a 24-hour clock. |

### Sound

| Command | Behavior |
|---|---|
| `volume N` | Set volume from 0 to 100 or use +N or -N. |
| `volume-up [N]` | Raise volume by N points. Default 5. |
| `volume-down [N]` | Lower volume by N points. Default 5. |
| `mute [on/off]` | Set mute or toggle it. |
| `devices [--raw]` | List output IDs and the selected device in an open window. |
| `output ID` | Switch to an output from devices. ID 1 uses the system default. |

### Queue

| Command | Behavior |
|---|---|
| `queue-list [PAGE]` | Show positions and the current entry. |
| `queue WORDS...` | Append the first matching track. |
| `queue-id ID` | Append a library track by ID. |
| `queue-next WORDS...` | Insert the first match after the current track. |
| `queue-jump POSITION` | Play a queue entry. |
| `queue-move FROM TO` | Move a queue entry to a new position. |
| `queue-remove POSITION` | Remove a non-current entry. |
| `queue-clear` | Keep only the current track. |

### Library

| Command | Behavior |
|---|---|
| `library [PAGE]` | Browse the library in import order. |
| `find WORDS... [PAGE]` | Search title, artist, album, genre and year. |
| `track ID` | Inspect one library track. |
| `playlists [PAGE]` | List playlist IDs, names and smart flags. |
| `playlist ID [PAGE]` | Read the tracks in a playlist. |
| `history [PAGE]` | Show recent plays, newest first. |
| `liked [PAGE]` | List liked tracks. |
| `pinned [PAGE]` | List pinned tracks. |
| `top [PAGE]` | Rank played tracks by play count. |
| `unplayed [PAGE]` | Find tracks with no plays. |
| `rated [PAGE]` | List tracks rated four or five stars. |
| `blocked [PAGE]` | List excluded tracks. |
| `followed [PAGE]` | List tracks by followed artists. |
| `stats` | Summarize the library and listening time. |
| `like [on/off]` | Set or toggle the current track’s like. |
| `pin [on/off]` | Set or toggle the current track’s pin. |
| `rate STARS` | Give the current track 1 to 5 stars. Use 0 to clear. |

### Window

| Command | Behavior |
|---|---|
| `show` | Bring the main window forward. |
| `mini [on/off]` | Set or toggle the mini player. |
| `page NAME` | Navigate to a page. See help page for names. |
| `search WORDS...` | Show a local search without starting playback. |
| `open PATH...` | Import files or folders in the window. |

### Exchange

| Command | Behavior |
|---|---|
| `import-m3u PATH` | Import a local playlist while the app is closed. |
| `export-m3u NAME PATH` | Write a new playlist file while the app is closed. |
| `import-library PATH` | Merge a legacy library while the app is closed. |

### Automation

| Command | Behavior |
|---|---|
| `status` | Read playback state as JSON, including local artwork paths. |
| `now-playing [--raw]` | Read playback state without artwork paths. |
| `follow` | Print a JSON line on each playback change until interrupted. |
| `help [FILTER]` | Search commands by name, group or description. |
| `commands` | Print the command reference as JSON. |
| `completion SHELL` | Print completions for bash, zsh, fish or powershell. |
| `version` | Show the application version. |

<!-- commands:end -->
