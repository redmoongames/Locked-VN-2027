# Script format

The game consumes the same text files the Unity build used:
`assets/script/TestScript-RU.txt` and `TestScript-ENG.txt`.

## Lines

```
// comment
Name :: Text
 :: Narration without a speaker
@command arguments
```

Empty lines and lines starting with `//` are ignored. A UTF-8 BOM is stripped.
Tabs are reported as warnings (the old parser broke on them).

### Dialogue

`Name :: Text` — the part before `::` is a speaker alias, the rest is the line.
`&&` splits a line into click-through segments:

```
 :: Если, конечно, он не сумасшедший. && А я поехал.
```

The first click completes the typing animation, the next click reveals the
following segment and appends it to the same text box.

Speaker aliases (case-insensitive): `plr`, `pl`, `mks` → Макс/Maks;
`hsi`, `hs` → Хоши/Hoshi; `rmg` → Редмун-тян/Redmoon; `br` → Бармен/Bartender;
`???` → `???`. Unknown aliases are shown verbatim.

## Commands

| Command | Meaning |
|---|---|
| `@bg <name>` | background from `art/bg/<name>.jpg|png`, cross-faded |
| `@show <who> <pose> <expression>` | show Hoshi: pose from `art/hoshi/poses`, face from `.../expressions`; `none` for no face |
| `@hide <who>` | hide the character |
| `@music <track>` | looped track from `audio/music`, 2 s fade-in |
| `@sound <clip>` | one-shot sound from `audio/sfx` |
| `@effect <kind> [param]` | `confetty`, `shake`, `transition fashion|viniette|amnesia|amnesia_off` |
| `@choosing <n> <t1..tn> <label1..labeln>` | show n buttons; `ti` is the minimum good-point score (use `0` for always available) |
| `@choose <k>` | start of branch k; a choice jumps here |
| `@jump [label]` | jump to `@metka label`; without a label jumps to the next `@metka` |
| `@metka [label]` | label |
| `@if <FLAG>` … `@else` | branch on a flag set by `@addflag` |
| `@addflag <FLAG>` | set a flag (`Glass`, `Key`, `Help`, `Date` in the original) |
| `@addgoodpoint` | +1 to the good-point score |
| `@theend <n>` / `@theend<n>` | unlock ending n (1..3) |
| `@achievement <id>` | unlock a local achievement |
| `@hint <k> <text>` | override the label of choice button k |
| `@stop` | legacy, no-op (warning) |
| `@Animation …` | legacy Unity animation, no-op (warning) |

Choice flow:

```
@choosing 2 0 0 Да Нет
@choose 1
@addflag Date
@jump
@choose 2
@jump
@metka
```

## Validation

`vncc script.txt --assets assets` reports:

* unknown commands, malformed arguments, missing `::`;
* jumps to unknown labels, `@if` without `@else`, duplicate labels;
* `@choosing` without a matching `@choose k` (and vice versa);
* references to missing backgrounds, poses, expressions, music and sounds.

The same parser runs at start-up; errors are printed to the log, warnings are
shown in the menu footer (`0 errors / 3 warnings`).

## Notes

* Names in `@choosing` labels use `_` for spaces; the UI replaces them.
* `@choosing` thresholds are compared with the good-point score; the option is
  disabled when `score < threshold`.
* The parser is intentionally lenient with the English translation's typos
  (`mks:`, `hsi,`, narration without a separator) and reports them as warnings.
