# File name colours

Folio can colour a file's **name** the way Total Commander does: by type, by
age, and by name pattern. Rules live in one file you edit:

```
~/.config/folio/colors.json
```

The file is created with the default rules on first start. The palette button
in the view buttons opens it in your editor, and so does **Ctrl + Alt + C**.
Changes are picked up as soon as you save; no restart is needed. The same
button also recreates the file if you delete it.

## How a colour is chosen

Rules are checked in order, and **the last matching rule wins**. That is what
makes the time layers work: type rules come first, the 24 hour, 20 minute and
5 minute rules come last, so a recent source file shows the 5 minute colour
while an older one keeps its type colour.

A rule can limit itself:

- `kind` — `any` (default), `file`, `dir`, `link`
- `newerThan` / `olderThan` — an age like `30s`, `5m`, `20m`, `1h`, `1d`,
  `1w`, or a compound like `1h30m`. A bare number means minutes.
- `match` — space-separated glob masks. Matching ignores case. `*` matches
  everything, `?` one character, `[abc]` a set, `[!abc]` the opposite, and a
  mask without wildcards matches that exact name. `+*` matches the names some
  file managers prefix with a plus.

`newerThan` and `olderThan` can be combined: a rule with both only matches
inside that window. Age rules apply to files and folders alike unless the rule
says `"kind": "file"`. Entries with no readable modification time are skipped
by a rule that has an age condition.

If your `colors.json` was created before age rules covered folders, remove
`"kind": "file"` from those rules.

## Colours

- `#rgb`, `#rrggbb` — a literal colour
- `#rrggbbaa` — a literal colour with alpha, CSS byte order
- a Total Commander BGR number, such as `7339887`
- `accent`, `urgent`, `muted`, `foreground` — follow the current theme

With `"adapt": true` (the default), a literal colour that is hard to read on
the current background is blended toward the theme's text colour. Theme
colours are used as they are, because the theme already guarantees contrast.
Set `"adapt": false` to see the exact colours you wrote.

The whole file can be switched off with `"enabled": false` without deleting
your rules.

## Smallest useful example

```json
{
  "enabled": true,
  "adapt": true,
  "rules": [
    { "label": "Folders", "kind": "dir", "match": "*", "color": "accent" },
    { "label": "Images", "match": "*.jpg *.jpeg *.png *.webp *.svg", "color": "#f76cdb" },
    { "label": "Today", "kind": "file", "match": "*", "newerThan": "1d", "color": "#5f7590" },
    { "label": "Last five minutes", "kind": "file", "match": "*", "newerThan": "5m", "color": "#36a3ff" }
  ]
}
```

Rules whose colour is missing or not understood, or whose age cannot be
parsed, are ignored. If the file is not valid JSON the previous good rules
stay in effect while you fix it.

## Why it stays fast

The colour is not computed in the QML delegate or in a binding. It is resolved
once per entry in the listing thread, stored in the entry, and exposed as the
`nameColor` role; the delegate only reads it. `*.ext` masks take a suffix
lookup at each dot in the name. Only masks that really need globbing get a
compiled regular expression, made once when the file is loaded. Age is
evaluated against the time the folder was listed, so there is no timer
recolouring the view in the background; reopen or refresh the folder to move
files between the age layers.

See [colors-plan.md](colors-plan.md) for the full design and the performance
post-mortem.
