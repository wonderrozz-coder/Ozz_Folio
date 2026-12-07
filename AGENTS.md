# Ozz_Folio — notes for coding agents

Fork of [omacom/folio](https://github.com/omacom/folio), Omarchy's file manager.
This fork exists to add **my own file name colour rules**: colour a
file's name by its type, its age, or a name pattern, from a config file the user
edits, with rule order deciding what wins.

Read [docs/colors-plan.md](docs/colors-plan.md) before touching colour code. It
has the full spec, the default rules, and the performance post-mortem from the
first attempt on Omafile. The tested JS reference implementation and its tests
are in [docs/reference/](docs/reference/). The user-facing format and examples
are in [docs/colors.md](docs/colors.md).

## Build, test, run

```bash
bin/build        # cmake + ninja/make, output build/folio
bin/test         # builds, then ctest offscreen
./build/folio ~/Music
bin/install-local # ~/.local/bin/folio-ozz + "Files (Ozz)" launcher entry
bin/set-default   # also answer as `folio`, default folders and D-Bus services
```

`bin/install-local` never touches `/usr/bin/folio` or the system
`folio.desktop`. The fork sets its desktop file name to `folio-ozz`, so the
launcher, window and icon are distinct from stock Files; `Terminal=false` keeps
it a normal window.

`bin/set-default` asks for `sudo` once to link `/usr/local/bin/folio` to the
installed build, then sets `inode/directory` and writes user D-Bus service
files for `FileManager1` and the file chooser. `/usr/local/bin` comes before
`/usr/bin`, so `omarchy-launch-files` (`SUPER + SHIFT + F`) and stock
`folio.desktop` now launch this build while `/usr/bin/folio` stays untouched for
package updates.

Folio is C++17 and Qt 6 (Quick, QuickControls2, DBus, Concurrent). Do not add
runtime dependencies. The stock app is `folio` 0.8.4 at `/usr/bin/folio`. Run
`./build/folio` while developing.

## Where things are

- `src/colors.h` / `src/colors.cpp` — the matcher and the `Colors` singleton:
  JSON parser, defaults, suffix fast path, compiled regex fallback, age,
  priority, theme contrast adaptation, `QFileSystemWatcher` reload,
  `openConfig()`, and the writable `enabled` toggle.
- `src/fileicons.h` / `src/fileicons.cpp` — the Yazi icon tables, generated:
  folders by name, then exact file names, then extensions, with a plain sheet
  and folder fallback. `FileIcons::forEntry()` is pure and thread-safe.
- `src/foldermodel.h` / `src/foldermodel.cpp` — one folder as a
  `QAbstractListModel`. Listing runs on a `QThreadPool`; the `Entry` struct
  carries `name`, `path`, `isDir`, `isLink`, `size`, `modified`, `mime`,
  `extension`, `kind`, `nameColor`, `iconGlyph`, and `iconColor`.
  `applyDecorations()` runs in the listing thread; `NameColorRole`,
  `IconGlyphRole`, and `IconColorRole` expose it. `setEntries()` recolours
  cached listings and `recolor()` handles a config/theme change.
  - `FolderModel::list()` is the single listing entry point.
  - `entryFromStat()` builds an `Entry`; search and recent-file collection are
    the other places entries are built.
  - `data()` returns roles; `roleNames()` maps `nameColor`.
- `src/FileRow.qml` — the name `FolioText` colours a row in the list and
  column views: `row.nameColor.a > 0 ? row.nameColor : theme.foreground`.
- `src/FileTile.qml` — the name text in the grid, same rule.
- `src/ViewButtons.qml` — the palette button calls `colors.openConfig()`.
- `src/theme.h` / `src/theme.cpp` — palette the QML uses (`theme.foreground`,
  `theme.accent`, `theme.background`, …). `NamePalette` maps foreground,
  background, accent, urgent (red) and muted (secondary foreground).
- `src/main.cpp` — registers `FolderModel` and sets `theme`, `colors`,
  `backend`, `places`, `plugins` as context properties.
- The colour rules live in `~/.config/folio/colors.json`, written with defaults
  on first start and watched with `QFileSystemWatcher`.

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
  all suites (≈45 s offscreen). Docs pushed at `0d1a5ee` (2026-12-07).
- Colours are implemented: `src/colors.*`, `NameColorRole`, delegate bindings,
  palette button, `docs/colors.md`, and 21 matcher tests in
  `tests/test_colors.cpp`. Age rules cover folders; `bin/install-local` puts the
  fork at `~/.local/bin/folio-ozz` with a "Files (Ozz)" launcher entry.
- Icons: `src/fileicons.*` from Yazi's tables, `IconGlyphRole` and
  `IconColorRole`, a delegate `Text` in the Nerd Font, and a
  `tests/test_fileicons.cpp` lookup suite. The palette button now opens a menu
  with colour and icon switches plus "Edit colours file…". The icon switch is
  `Main.qml`'s persisted `showIcons`; the colour switch is `Colors::enabled`,
  written back into `colors.json`.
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
2. ~~Port the matcher to `src/colors.{h,cpp}`.~~ Done, with
   `tests/test_colors.cpp` (21 tests: parser, priority, age, BGR, masks,
   adaptation, config path, reload and the enable toggle).
3. ~~Add `NameColorRole` and compute it in the listing thread; delegates read
   it.~~ Done, including recolour on config/theme change.
4. ~~Add a "File colours" action that opens `~/.config/folio/colors.json`.~~
   Done as the palette button in `ViewButtons.qml`; no in-app editor.
5. Visual check on `~/Music`, `~/Downloads` and a 5,000-file folder against
   stock `folio`; folder open must stay instant. Check config reload while
   switching themes.
6. ~~Optional: help-overlay entry or a key binding for the palette button, and a
   small status if `colors.json` fails to parse.~~ Done: **Ctrl + Alt + C** and
   a help entry; `Colors::error` is exposed but still not shown in the UI.
7. ~~Register the fork as a launcher application.~~ Done:
   `bin/install-local` installs `folio-ozz` and "Files (Ozz)" with
   `Terminal=false`; it never replaces stock Folio.
