# Changelog

## Unreleased

The body now grows and shrinks with the repository.

### Growth

- A folder sprouts with its first file, thickens as files arrive, and withers when they are deleted. Its artery is widest when the folder holds the most files it ever does.
- Growth follows the pulse of the commit out from the heart. Scrubbing the waveform shows the finished body at once.
- Each small dot in a folder is one file. Before, small folders had extra dots, so this repository showed 224 folder dots for 12 files in subfolders.
- A new file lights up when growth reaches it. A deleted file shows an empty ring until the next commit.
- Files from before the first loaded commit are there from the start. The latest commit always shows the files in its tree.
- A deleted folder has an artery while its files exist, unless 13 folders that still exist need one.
- The folder tooltip counts the files at the current commit. Before, it always counted the latest ones.
- The demo does not grow, because its snapshot does not say which files a commit adds or deletes.

### Speed

- A commit redraws only the parts of the body that it changes.
- Glow and shadow are drawn four pixels at a time. On a synthetic repository with 3,699 files at 2560 by 1632 pixels, a typical frame drops from 13.5 to 7.3 milliseconds, and the first picture from 371 to 184 milliseconds.
- The first frame of a commit takes a little longer, because it also changes the body. In the same test it goes from 19 to 21 milliseconds. A commit that changes several folders takes up to 77 milliseconds, and starting over after the last commit takes about 170.

### Building

- `package.blood` names Blood 0.0.20, so Blood 0.0.21 and 0.0.22 hand over to it. Before, they refused to check or build Bloodline. Blood 0.0.23 and 0.0.24 still refuse unless `BLOOD_TOOLCHAIN=0.0.20` is set.

## v0.1.1

This release fixes wrong pictures, slow frames, and ignored command-line mistakes.

### Behavior changes

- `bloodline` without a path opens the repository in the current folder. It shows the demo only outside a repository, and `--demo` always shows it.
- Bare repositories and `.git` directories open directly by their own path, even when placed inside another repository.
- A path that does not exist, is not in a repository, or has no commits prints the reason and exits with status 1. Before, Bloodline showed the demo or the repository around the path.
- An unknown option, a missing value, or an out-of-range value prints the reason and exits with status 2. Before, Bloodline ignored it or silently clamped `--commit`.

### Pictures

- An empty commit lights nothing. Before, it lit files all over the repository.
- The oldest commit of a shallow clone lights nothing, because its parent is missing. Before, it lit every file.
- Root files light up on the rim of the heart. Before, a commit that touched only root files lit nothing.
- The heart pulses for files in folders without an artery. These are deleted folders and folders after the 13 busiest.
- Deleted folders no longer take an artery, and folders that hold only submodules keep their artery.
- Every file in a commit lights up. Before, Bloodline stopped at 32. The lights and pointer reach shrink on bigger commits, and folder labels stay clickable.
- Names and subjects in Greek, Cyrillic, Vietnamese, Chinese, Japanese, and Korean show when a system font has them. Before, they showed as question marks. Emoji without a font are left out.
- Long owner, repository, branch, and author names end in an ellipsis instead of running out of the window.
- Author icons hash the full email address so people who share a mail host get distinct icons, while one person keeps one icon across several names. Names follow `.mailmap`, including `.mailmap` in the `HEAD` tree of bare repositories.
- The file tooltip closes when the commit changes. Before, it named a file from the next commit.
- The commit hash links to the host of the `origin` remote, normalizing SSH host aliases and `ssh.` subdomains. Without a web page, it is not a link. Before, every link went to GitHub.

### Speed

- Playback redraws the glow of lit arteries once per commit instead of on every frame. On a synthetic 1,024-file commit across 13 arteries at 2560 by 1440 pixels, steady frame time drops from 235 to 404 milliseconds down to 21 to 43 milliseconds. The first frame of a new commit takes up to 125 milliseconds.
- Resizing stretches the current picture and rebuilds it once, after the size settles.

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
