# Bloodline

Bloodline visualizes a Git repository as a living circulatory system in [Blood](https://github.com/anomalyco/blood).

![Bloodline desktop view showing commit 61 of anomalyco/blood](docs/screenshot.png)

A warm white drop anchors a translucent ruby core at the center of the frame. Glowing crimson arteries sweep outward into nested file clusters while commit pulses travel from the heart to the touched files. A scrubbable heartbeat waveform drives playback across commit history.

## Features

- Renders the complete circulatory scene, organic tapered arteries, drifting particles, glowing file rings, identicons, and heartbeat waveform in pure Blood (`raster.blood`, `render_chrome.blood`, `layout.blood`, and `player.blood`).
- Reads any local Git repository natively through Blood's first-party `git` package (`repo.blood`) with no external `git` subprocess calls.
- Includes the embedded `anomalyco/blood` 100-commit showcase snapshot (`demo_data.blood`) as the default view.
- Preserves desktop, compact, and phone responsive layouts with bundled Anton and OpenMono Kinky fonts rendered via FreeType.
- Supports live interactive playback in an SDL3 desktop window and headless PNG export through `--render`.

## Requirements

- [Blood](https://github.com/anomalyco/blood) 0.0.20 and Clang 16 or newer
- SDL3, FreeType, and libpng development libraries

## Build and test

	export PATH="$HOME/.blood/bin:$PATH"
	blood pkg fetch
	blood check --all-errors
	blood test
	blood build --release -o ./bloodline

### Prebuilt releases

Tagged [GitHub Releases](https://github.com/mattmartinez/Bloodline/releases) publish `linux-x86_64`, `linux-arm64`, and `macos-arm64` tarballs with `SHA256SUMS.txt`. Each tarball includes the `bloodline` binary and the bundled Anton and OpenMono Kinky fonts under `assets/fonts/`.

	mkdir -p ~/.local/share/bloodline ~/.local/bin
	tar -xzf bloodline-v0.1.0-linux-x86_64.tar.gz --strip-components=1 -C ~/.local/share/bloodline
	ln -sf ~/.local/share/bloodline/bloodline ~/.local/bin/bloodline

## Usage

Launch the interactive desktop player with the built-in `anomalyco/blood` snapshot.

	./bloodline

Visualize any local Git repository.

	./bloodline /path/to/your/repo

Render a single frame headlessly to PNG at desktop, compact, or phone dimensions.

	./bloodline --demo --paused --commit 61 --progress 0.19 --width 1280 --height 816 --scale 2 --render desktop.png
	./bloodline --demo --paused --commit 61 --progress 0.19 --width 728 --height 486 --scale 2 --render compact.png
	./bloodline --demo --paused --commit 61 --progress 0.19 --width 390 --height 500 --scale 2 --render phone.png

## Controls

- `Space` or clicking the heart toggles play and pause.
- `Left`, `Right`, or the mouse wheel steps to the previous or next commit.
- Clicking a directory pill or cluster jumps to the next commit touching that directory and fires a live pulse from the heart.
- Right-clicking a directory pill or cluster pins playback and stepping to that directory.
- Hovering a directory shows its file and commit counts; hovering a lit file dot shows its exact path.
- Clicking a lit file dot or the commit subject toggles a touched-files list above the bottom bar.
- Clicking the red commit hash opens that commit on GitHub.
- Clicking or dragging the heartbeat waveform scrubs through history.
- `F` toggles fullscreen, and `Escape` dismisses overlays or exits fullscreen.

## Project layout

- `main.blood` parses command-line flags, loads fonts and repositories, and runs the SDL3 loop or PNG renderer.
- `model.blood` defines repository datasets, vascular clusters, and responsive metrics.
- `demo_data.blood` stores the `anomalyco/blood` 100-commit snapshot and directory file counts.
- `repo.blood` loads commits, diffs, branch refs, and tracked file counts from local Git repositories via Blood's `git` package.
- `layout.blood` computes responsive desktop, compact, and phone geometry and organic river curves.
- `raster.blood` bakes the static circulatory plate and provides anti-aliased disk, glow, tapered vessel, rounded rectangle, ruby sphere, and teardrop primitives.
- `render_chrome.blood` draws the animated pulse, drifting sparks, directory pills, typography, identicon, controls, waveform, and hover tooltip.
- `player.blood` implements the playback clock, hit testing, scrubbing, rate cycling, and keyboard controls.
- `host.blood` and `host/host.c` provide thin SDL3 windowing, FreeType glyph rendering, and libpng export bindings.
- `bloodline_tests.blood` tests random number determinism, curve generation, UTC formatting, responsive breakpoints, identicons, and player interaction.

## License

MIT. Bundled Anton and OpenMono Kinky fonts are licensed under the SIL Open Font License 1.1 (`assets/fonts/Anton-OFL.txt` and `assets/fonts/OpenMono-OFL.txt`).
