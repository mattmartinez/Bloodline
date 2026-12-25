# Bloodline TODO

## Next

- [ ] Let the body grow through the whole history. A folder sprouts with its first file, thickens as files arrive, and withers when they are deleted. The window needs a way to redraw only the folders a commit touches so playback stays fast.
- [ ] Load every commit instead of the latest 100. Group commits in the waveform when they no longer fit, and add a speed that plays the whole history in 30 seconds.
- [ ] Decide what a dot means. Small folders get extra dots today, so this repository shows 224 folder dots for 12 files in subfolders. The proposal is one dot for each real file, although small repositories then look barer.
- [ ] Export a clip with `--film out.mp4`, encoded by `ffmpeg`, without opening a window.
- [ ] Click a folder to go inside it. The folder becomes the heart, and its subfolders become the arteries.
- [ ] Show the file, last commit, and author when the pointer is over any dot. Only lit dots respond today.
- [ ] Search for a file with `/`, and play its history.

## Any time

- [ ] Add a live mode. Files glow as they are saved, and the heart beats on each commit. Blood's `watch` package reports a file made inside a new folder only as the folder, so Bloodline has to list new folders itself.
- [ ] Show many repositories as one body, with an artery for each. Skip linked worktrees, filter by author, and take a date range so that it can show a year in review.
- [ ] Ship a GitHub Action that keeps an animated README image fresh. Before that, load SDL3 only when a window opens, because Ubuntu 24.04 has no SDL3 package. The Action needs `fetch-depth: 0`, because the default checkout holds one commit.

## All Blood

- [ ] Replace libpng with `png_encode` from Blood's `image` package.
- [ ] Replace FreeType with a font renderer in Blood. [Vial](https://github.com/mattmartinez/Vial) already draws these two fonts.
- [ ] Replace SDL3 with Vial's window code. That code has no X11 support and no normal macOS window yet.
