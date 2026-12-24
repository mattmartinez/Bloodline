# Changelog

## v0.1.0

Initial release of Bloodline, a Git repository circulatory visualizer written in Blood 0.0.20.

### Highlights

- Renders the living circulatory repository map in pure Blood (`raster.blood`, `render_chrome.blood`, `layout.blood`, and `player.blood`) with a baked static plate, organic tapered arteries, 15,000 ambient red dust particles, golden-angle file clusters, a translucent granular ruby core, and a warm white drop.
- Animates a 1.65-second heartbeat ripple, drifting vessel sparks, 3.15-second commit pulses with glowing file rings, a 7x7 deterministic pixel identicon, and a scrubbable 100-bar heartbeat waveform.
- Loads commits, tree diffs, branch references, and tracked file counts from any local Git repository natively through Blood's first-party `git` package (`repo.blood`), and includes the embedded `anomalyco/blood` 100-commit showcase snapshot (`demo_data.blood`).
- Preserves desktop, compact, and phone responsive layouts using bundled Anton and OpenMono Kinky fonts rendered through FreeType.
- Supports interactive SDL3 desktop playback (directory click-to-jump with live pulse replay, right-click directory pinning, heart shockwave toggle, active file path tooltips, touched-files popover, GitHub commit link launch, mouse wheel stepping, and keyboard controls) and headless PNG export through `--render`.

### Release tarballs

- `bloodline-v0.1.0-linux-x86_64.tar.gz` for x86_64 Linux.
- `bloodline-v0.1.0-linux-arm64.tar.gz` for arm64 Linux.
- `bloodline-v0.1.0-macos-arm64.tar.gz` for Apple Silicon macOS.
