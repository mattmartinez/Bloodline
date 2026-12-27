# Bloodline

Bloodline visualizes a Git repository as a living circulatory system in [Blood](https://github.com/anomalyco/blood).

![Bloodline desktop view showing commit 61 of anomalyco/blood](docs/screenshot.png)

A warm white drop anchors a translucent ruby core at the center of the frame. Glowing crimson arteries sweep outward into nested file clusters while commit pulses travel from the heart to the touched files. A scrubbable heartbeat waveform drives playback across commit history.

## Features

- Renders the complete circulatory scene, organic tapered arteries, drifting particles, glowing file rings, identicons, and heartbeat waveform in pure Blood (`raster.blood`, `body.blood`, `render_chrome.blood`, `layout.blood`, and `player.blood`).
- Reads any local Git repository natively through Blood's first-party `git` package (`repo.blood`) with no external `git` subprocess calls.
- Grows with the history. A folder sprouts with its first file, thickens as files arrive, and withers when they are deleted. Growth follows the pulse of the commit out from the heart.
- Shows each file in a folder as one small dot. The larger knots join the vessels and do not stand for files.
- Lights every file a commit touches, and marks a deleted file with an empty ring. Root files light up on the rim of the heart. The heart also pulses for folders without an artery, because only the 13 busiest folders get one.
- Includes the embedded `anomalyco/blood` 100-commit showcase snapshot (`demo_data.blood`) as a demo. The demo does not grow, because the snapshot does not say which files a commit adds or deletes.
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

The binary needs SDL3, FreeType, and libpng. The Linux builds also need glibc 2.34 or newer. Install the libraries first, even if you only use `--render`.

| System | Command |
|---|---|
| Arch | `sudo pacman -S --needed sdl3 freetype2 libpng` |
| Debian 13, Ubuntu 26.04 | `sudo apt install libsdl3-0 libfreetype6 libpng16-16t64` |
| Fedora | `sudo dnf install SDL3 freetype libpng` |
| macOS | `brew install sdl3 freetype libpng` |

Ubuntu 24.04 has no SDL3 package. Build [SDL3](https://github.com/libsdl-org/SDL) from source there.

	mkdir -p ~/.local/share/bloodline ~/.local/bin
	tar -xzf bloodline-*-linux-x86_64.tar.gz --strip-components=1 -C ~/.local/share/bloodline
	ln -sf ~/.local/share/bloodline/bloodline ~/.local/bin/bloodline

## Usage

Open the repository in the current folder.

	bloodline

Open another repository.

	bloodline /path/to/your/repo

Open the built-in `anomalyco/blood` snapshot. Bloodline also shows it when the current folder is not in a repository.

	bloodline --demo

Bloodline shows the latest 100 commits. Files from older commits are there from the start. Author names follow `.mailmap`, and each author's icon comes from the email address. Characters that the bundled font lacks come from common system fonts, such as DejaVu Sans Mono, Liberation Mono, and Noto Sans CJK.

Render a single frame headlessly to PNG at desktop, compact, or phone dimensions.

	bloodline --demo --paused --commit 61 --progress 0.19 --width 1280 --height 816 --scale 2 --render desktop.png
	bloodline --demo --paused --commit 61 --progress 0.19 --width 728 --height 486 --scale 2 --render compact.png
	bloodline --demo --paused --commit 61 --progress 0.19 --width 390 --height 500 --scale 2 --render phone.png

## Controls

- `Space` or clicking the heart toggles play and pause.
- `Left`, `Right`, or the mouse wheel steps to the previous or next commit.
- Clicking a directory pill or cluster jumps to the next commit touching that directory and fires a live pulse from the heart.
- Right-clicking a directory pill or cluster pins playback and stepping to that directory.
- Hovering a directory shows how many files it holds at the current commit and how many commits touch it. Hovering a lit file dot shows its exact path.
- Clicking a lit file dot or the commit subject toggles a touched-files list above the bottom bar.
- Clicking the red commit hash opens that commit's web page, when the `origin` remote has one.
- Clicking or dragging the heartbeat waveform scrubs through history.
- `F` toggles fullscreen, and `Escape` dismisses overlays or exits fullscreen.

## Project layout

- `main.blood` parses command-line flags, loads fonts and repositories, and runs the SDL3 loop or PNG renderer.
- `model.blood` defines repository datasets, vascular clusters, and responsive metrics.
- `demo_data.blood` stores the `anomalyco/blood` 100-commit snapshot and directory file counts.
- `repo.blood` loads commits, diffs, branch refs, and tracked files from local Git repositories via Blood's `git` package.
- `growth.blood` works out which files exist after each commit and gives each one a dot.
- `layout.blood` computes responsive desktop, compact, and phone geometry and organic river curves.
- `body.blood` shapes and draws the body, and redraws only the parts that a commit changes.
- `raster.blood` provides anti-aliased disk, glow, tapered vessel, rounded rectangle, ruby sphere, and teardrop primitives.
- `render_chrome.blood` draws the lit arteries, the animated pulse, drifting sparks, directory pills, typography, identicon, controls, waveform, and hover tooltip.
- `player.blood` implements the playback clock, the spread of growth, hit testing, scrubbing, rate cycling, and keyboard controls.
- `host.blood` and `host/host.c` provide thin SDL3 windowing, FreeType glyph rendering, and libpng export bindings.
- `bloodline_tests.blood` tests random number determinism, curve generation, UTC formatting, responsive breakpoints, identicons, commit lights, command-line errors, and player interaction.
- `growth_tests.blood` tests that the body follows the files of each commit and that a partial redraw matches a full one.
- `repo_tests.blood` tests the repository loader against repositories made by the `git` command.

## License

MIT. Bundled Anton and OpenMono Kinky fonts are licensed under the SIL Open Font License 1.1 (`assets/fonts/Anton-OFL.txt` and `assets/fonts/OpenMono-OFL.txt`).
