# Design

## Goals

* one native executable per platform, no runtime, no web view;
* the original script and assets stay the source of truth;
* data-driven: a writer edits a text file, `F5` reloads it;
* deterministic rendering so CI can capture frames headlessly.

## Layers

```
main.cpp
  App           window, renderer, 1920×1080 virtual target, input mapping
  Assets        asset root discovery, texture cache, stb_image
  TextRenderer  TTF fonts, measurement, wrapping, typewriter
  Audio         miniaudio engine, music cross-fade, one-shots
  Stage         backgrounds, character layers, effects
  Vm            script interpreter and dialogue state
  Game          screens, saves, settings, input routing
  Program       parse → instructions + diagnostics (also used by vncc)
```

## Frame

1. `App::pump` polls SDL events into a `Frame` struct (mouse mapped to the
   1920×1080 canvas, one key per frame).
2. `Game::update` advances the VM, audio fades, stage animations; menu actions
   requested by the previous frame are applied.
3. `App::begin_frame` binds the 1920×1080 render target; `Game::draw` paints;
   `App::end_frame` letterboxes it into the window and presents.

Because the scene is always rendered into the same target, `--shot` produces
byte-identical frames on every platform at the same VM state.

## Script execution

`Program` is a flat instruction array with resolved jump targets. `Vm` keeps the
program counter, flags, good points and the typing state. `@choosing` pauses the
interpreter until `choose()` jumps to the resolved `@choose` branch.

Two passes resolve control flow:

1. collect labels and detect duplicates;
2. resolve `@jump` (named or "next label"), `@if` (to the matching `@else`) and
   `@choosing` (scan forward to the next `@choosing`, remembering `@choose k`).

## Rendering

* 1920×1080 RGBA target, linear filtering, straight alpha.
* Backgrounds: cover-fit with a small overscan to hide shake offsets; a stack of
  up to three layers cross-fades over 0.35 s.
* Character: pose and face are separate 720×1280 layers scaled to 1080 px height
  and drawn bottom-aligned, matching Unity's `preserveAspect` layout.
* Text: white on the original skewed panel; the name plate is the original white
  tab with dark text.
* Effects: white flash, vignette overlay, amnesia fade, CPU confetti, sine shake.

## Save format

`save.json` (in `SDL_GetPrefPath("RedmoonGames", "Locked-VN-2027")`):

```json
{
  "version": 1,
  "lang": "ru",
  "pc": 1234,
  "segment": 0,
  "good": 4,
  "flags": { "Glass": true, "Date": true },
  "bg": "corridor",
  "pose": "2d",
  "expr": "shy_d",
  "music": "Scarry_Dream",
  "endings": [1],
  "achievements": ["Achievement_1_0"]
}
```

`settings.json` stores music/sfx volume, text speed (characters per second),
language and fullscreen.

## Testing

* `vz_tests` — parser and VM invariants (no SDL needed).
* `vncc_ru` / `vncc_en` — both scripts parse with 0 errors and all assets resolve.
* `replay_ru` / `replay_en` — headless playthrough to the credits, always picking
  the first available option (macOS: needs a window server).
* `--shot` — deterministic screenshots for the README and visual review.
