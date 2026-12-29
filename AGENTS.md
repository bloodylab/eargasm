# Working on Eargasm

## Start here

Read [the architecture](ARCHITECTURE.md) and [coverage notes](docs/coverage.md) before changing behavior. Check the current diff and preserve unrelated edits. Use the configured Git author, short conventional commits and descriptive branch names. Leave tool and assistant attribution out of commits and branch names. Use the authenticated `gh` CLI for GitHub operations. Prefix shell commands with `rtk` when available.

## Build and run

- Match the Blood version in `package.blood`. Run `scripts/setup` on macOS or Linux, or `./scripts/setup.ps1` in an x64 Developer PowerShell. Rerun after changing any native source compiled by setup.
- Use `scripts/dev` for iterative changes. Use a disposable `EARGASM_HOME` for manual tests. Never use a personal profile for fixtures, screenshots, imports or migrations.
- Keep generated binaries, toolchains, vendored libraries and test output in ignored directories. Keep third-party licenses with the packaged assets.

## Change boundaries

- Preserve the batch dependencies in `package.blood`. Keep pure data and algorithms in `src/core`, platform effects and services in `src/host`, layout and hit testing in `src/ui`, dispatch and session lifetime in `src/app`, and regression tests and models in `src/verify`.
- Keep Blood sources and host translation units under 750 lines. Split by responsibility. Follow `blood-lint.json` and fix diagnostics at the source.
- Keep rendering, texture ownership and transport commands on the main thread. Run filesystem scans and service requests on bounded workers. Check request ownership before applying results. Never coalesce writes.
- Use shared material, caption and segment helpers. Test the 840 × 590 minimum, expanded sidebar, queue, light appearance and reduced motion. Reserve content geometry while loading. Display an empty result only after the request finishes.
- Validate profile changes and migrations against older saves. Keep credentials outside library JSON, argv, logs and captures. Use synthetic data for service tests. Preserve explicit confirmation before modifying a remote playlist.

## Verification

Run `scripts/check` on macOS or Linux. It gates compiler checks, lint, dead code, native warnings, isolated tests, Z3 obligations and a release build. For a clean test run use `BLOOD_NO_VERDICT_CACHE=1 scripts/check`. See [the build guide](docs/guide.md#build-from-source) for Windows commands.

| Change | Additional checks |
|---|---|
| Playback, layout, graphics, interaction | `scripts/check-pcm-sanitizers` for audio changes. Run `scripts/check --device` with FFmpeg, Bloodshot, audio output and a display. Inspect the original PNGs in `target`. |
| macOS window chrome | Package first, then run `scripts/check-window-macos` with Screen Recording and Accessibility access. For active edge drags, use its `--live-resize` option on an attended desktop with the pointer free. |
| Provider or downloader | `scripts/loopback` with Node.js, curl and ffprobe. Use fixtures for all writes. |
| Linux desktop | `scripts/check-mpris` and `scripts/check-linux-session` under Linux. |
| Invariant or algorithm | Pair production tests with the matching SMT model. Register exact proof and example counts in `src/verify/proofs.txt`. Run `scripts/check-prover` and `scripts/prove`. Document scope in `docs/verification.md`. |
| CLI | Build first and run `node scripts/check-cli.cjs --live`. Regenerate the command index with `node scripts/check-cli.cjs --write-reference` when the registry changes. |
| Distribution | Run `actionlint`, package the native build and run `scripts/check-release` on a directory holding both installers, the shell script and all four archives. Run `scripts/check-install`, `go -C packaging/updater test ./...` and `go -C packaging/updater vet ./...`. Packaging needs Go 1.24 or newer. Keep the signing seed in the restricted GitHub environment. |

Refresh gallery images from `target/eargasm --capture --controls` using the fixture library. Keep the full resolution and meaningful alt text. Record hardware, workload, build and raw samples for performance claims.

## Distribution

Use GitHub-hosted runners exclusively. Keep workflow permissions read-only except for the tag publication job. Pin action revisions and verify dependency digests. A push of a matching `vMAJOR.MINOR.PATCH` tag publishes a release. Update the package version, macOS bundle metadata, service user agents and README badges together. Write the release notes in `docs/releases/vMAJOR.MINOR.PATCH.md`. Run `node scripts/check-docs.cjs` to check local links, screenshots and badge values. Only tag or publish when explicitly requested.
