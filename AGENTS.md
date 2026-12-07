# Ozz_Folio — notes for coding agents

Fork of [omacom/folio](https://github.com/omacom/folio), Omarchy's file manager.
This fork exists to add **Total Commander-style file name colours**: colour a
file's name by its type, its age, or a name pattern, from a config file the user
edits, with rule order deciding what wins.

Read [docs/colors-plan.md](docs/colors-plan.md) before touching colour code. It
has the full spec, the default rules, and the performance post-mortem from the
first attempt on Omafile. The tested JS reference implementation and its tests
are in [docs/reference/](docs/reference/).

## Build, test, run

```bash
bin/build        # cmake + ninja/make, output build/folio
bin/test         # builds, then ctest offscreen
./build/folio ~/Music
```

Folio is C++17 and Qt 6 (Quick, QuickControls2, DBus, Concurrent). Do not add
runtime dependencies. The installed stock app is `folio` 0.8.4 at
`/usr/bin/folio`; `SUPER + SHIFT + F` launches that, not this build. Run
`./build/folio` while developing, and do not install over `/usr/bin/folio`
until the feature is stable.

## Where things are

- `src/foldermodel.h` / `src/foldermodel.cpp` — one folder as a
  `QAbstractListModel`. Listing runs on a `QThreadPool`; the `Entry` struct
  carries `name`, `path`, `isDir`, `size`, `modified`, `mime`, `extension`,
  `kind`. Add a colour field here and a `NameColorRole`, and compute it in the
  listing thread, not in QML.
  - `FolderModel::list()` around line 969 is the single listing entry point.
  - `entryFromStat()` around line 649 builds an `Entry`; `collect`/search
    around lines 1180–1210 is the other place entries are built.
  - `data()` around line 181 returns roles; `roleNames()` around line 203.
- `src/FileRow.qml` — the name `FolioText` (around line 174) colours a row in
  the list and column views.
- `src/FileTile.qml` — the name text in the grid (`tile.name`).
- `src/theme.h` / `src/theme.cpp` — palette the QML uses (`theme.foreground`,
  `theme.accent`, `theme.background`, …). Reuse its contrast logic for the
  "adapt to theme" option if possible.
- `src/main.cpp` — registers `FolderModel` and sets `theme`, `backend`,
  `places`, `plugins` as context properties. A `ColorRules` singleton belongs
  beside them.
- Settings today are `~/.config/folio/folio.conf` via `QSettings`. The colour
  rules should live in `~/.config/folio/colors.json` and be watched with
  `QFileSystemWatcher`, like `Theme` watches theme files.

## Performance rules (learned the hard way)

The first implementation on Omafile computed the colour inside every QML
delegate and inside a property binding. Folder opens went from instant to
roughly half a second, despite the matcher itself taking milliseconds.

- Never compute a colour in a QML delegate, a `readonly property` binding, or
  on every repaint. Precompute once per entry when the folder is listed.
- Keep the matcher cheap: `*.ext` becomes a suffix/dot-position lookup, not a
  regex. Complex masks get one compiled regex per mask, cached at config load.
- Evaluate age rules at listing time. No background timer that re-colours the
  view. A folder refresh is enough; note the trade-off in the UI/docs.
- If rules are reloaded, swap an immutable rules snapshot and emit
  `dataChanged(..., {NameColorRole})` for the rows; do not walk QML bindings.
- `docs/reference/omafile-colors.test.js` has a benchmark and parity tests to
  port to C++ (suffix fast path must match the general glob path).

## Conventions

- Commit messages follow history: `Add …`, `Fix …`, `Keep …`, sentence case,
  no prefix for features; the fork may use `fix:`/`chore:` sparingly.
- Add a QtTest in `tests/` for parser, priority, age, glob parity, and a large
  folder guard (e.g. 5,000 names under a few milliseconds).
- Keep the three view modes, the chooser mode, preview windows and the portal
  working: they all share `FolderModel`.
- The UI is keyboard-first; any new command needs a key and a help entry.

## Current state (handoff)

- Fork: `wonderrozz-coder/Ozz_Folio`, local `/home/ozz/MyAI/Ozz_Folio`,
  `origin` = the fork, branch `main`, tracking `origin/main`.
- Baseline is green: `bin/build` produces `build/folio`, and `bin/test` passes
  all 7 suites (≈45 s offscreen). Docs pushed at `0d1a5ee` (2026-12-07).
- Upstream sync:
  ```bash
  git remote add upstream https://github.com/omacom/folio.git
  git fetch upstream && git rebase upstream/main
  ```
- The previous attempt lives in `/home/ozz/Work/Ozzfile` (a fork of
  `chr0nzz/omarchy-omafile`, an Omarchy Quickshell plugin). It is **abandoned
  for now**; keep it only as a reference. Its working matcher is copied to
  `docs/reference/omafile-Colors.js`.
- The machine runs Omarchy 4.6, Hyprland, Folio 0.8.4 from the `folio` package.
  `SUPER + SHIFT + F` opens stock Folio; Ozzfile is a separate panel app.
- Cleanup left over from the Omafile detour (only if the user asks): disable
  the `ozz.omafile` plugin, remove its symlink
  `~/.config/omarchy/plugins/ozz.omafile`, and drop the stale
  `{"id": "xyzlab.omafile"}` entry from `~/.config/omarchy/shell.json`.

## Next steps

1. ~~Get `bin/build` and `bin/test` green on this fork.~~ Done (2026-12-07).
2. Port the matcher to `src/colors.{h,cpp}`: JSON parse, defaults, suffix fast
   path, compiled regex fallback, age, priority, contrast adaptation.
3. Add `NameColorRole` and compute it in the listing thread; delegates read it.
4. Add a "File colours" action that opens `~/.config/folio/colors.json` (and a
   help entry), then a small editor only if the user wants one.
5. Test on `~/Music`, `~/Downloads` and a 5,000-file folder against stock
   `folio`; folder open must stay instant.
