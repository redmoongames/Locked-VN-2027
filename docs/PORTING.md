# Porting log: Unity → C++

This document records what the Unity project (`redmoongames/locked2018`) did, how
that behaviour was reproduced in C++/SDL3, and what is deliberately different.

## Source inventory

| Unity asset | Size / count | Used by the port |
|---|---|---|
| `Assets/Resources/TestScript-RU.txt` | 993 dialogue lines, 1330 instructions | yes, `assets/script/` |
| `Assets/Resources/TestScript-ENG.txt` | 992 lines | yes (has data typos, see below) |
| `Sprites/Backgounds` | 16 backgrounds, up to 4250×2390 | re-encoded to 1920×1080 JPEG |
| `Sprites/Hoshi/Poses` | 16 poses, 720×1280 | copied as PNG |
| `Sprites/Hoshi/Expressions` | 40 face overlays, 720×1280 | copied as PNG |
| `Resources/Music` | 17 tracks (mp3) | copied as mp3 (miniaudio decodes them) |
| `Resources/Sounds` | 17 clips (mp3/wav) | copied |
| `Resources/Fonts` | Montserrat Regular, Segoe UI SemiBold | Montserrat Regular + Black |
| `Images/UI` | textbox panels, menu art | 4 files extracted |

## Class mapping

| Unity (C#) | This repository |
|---|---|
| `ScriptParser` | `vn::Program` (parser) + `vz::Vm` (interpreter) |
| `DialogueSystem` | `vz::Vm` typing state + `vz::TextRenderer` |
| `Character`, `CharacterManager` | `vz::Stage` (pose + expression layers) |
| `Background` | `vz::Stage::set_background` (cross-fade stack) |
| `EffectManager` | `vz::Stage::play_effect` (flash, vignette, amnesia, confetti, shake) |
| `SaveLoad` + `PlayerPrefs` | `save.json` in `SDL_GetPrefPath` |
| `SettingsManager` + `LocalizationUI` | `Game::Settings` + `settings.json` |
| `MainMenu` | `Game::draw_menu` |
| `SteamAchievements` | local achievement list (Steam optional, not shipped) |
| Unity `Animator` show/hide animations | alpha fade in `Stage` |
| Unity `ParticleSystem` confetti | CPU particles in `Stage` |

## Behaviour that was preserved

* Script DSL and the original text files, unchanged (byte for byte in `assets/script`).
* `&&` inside a line: first click completes the sentence, the next one continues it
  and appends the text to the same box (the old `additive` mode).
* Speaker aliases and name colours (`plr`/`mks` → Макс, `hsi` → Хоши, `rmg` →
  Редмун-тян, `br` → Бармен).
* Choice gating by "good points": an option is disabled when its threshold is
  higher than the accumulated score.
* `@if` / `@else` / `@jump` / `@metka` semantics, including the legacy "jump to
  the next label" form.
* Music fades in over ~2 s when a track starts.
* Autosave: the old build saved every 5th line into `PlayerPrefs`; the port saves
  on every choice, every 20 lines, on pause and on quit.
* Background cross-fade, character fade, shake, confetti.

## Deliberate differences

* **Engine**: SDL3 renderer, 1920×1080 virtual canvas with letterboxing, HiDPI
  aware; no Unity runtime.
* **Text**: FreeType via SDL3_ttf, word wrap, 15–150 characters/second setting.
* **Saves**: readable JSON instead of `BinaryFormatter` blobs; old saves are not
  imported.
* **Steam**: the public repository cannot ship the Steamworks SDK. Achievements
  are stored locally; a `-DVZ_STEAM=ON` integration can be added later behind a
  local SDK path.
* **Effects**: the "fashion" transition is a white flash, "viniette" uses the
  original overlay texture, "amnesia" is a fade to black. Frame-accurate parity
  with the Unity Animator controllers was not attempted.
* **Audio**: miniaudio instead of Unity AudioSource; same files, same 2 s fade-in.

## Script data issues found in the original

These existed in the Unity project as well; the old parser logged them and kept
going.

* `@theend1`, `@theend2`, `@theend3` are written without a space — supported.
* `@stop` (2×) and `@Animation start` are not implemented in the old parser either;
  they are warnings and no-ops.
* `@show Hoshi emotion vHappy` refers to a pose that does not exist; the port keeps
  the previous pose and applies the expression, exactly like Unity did.
* Missing clips, mapped in `src/vn/asset_aliases.h`:
  `Fast-Step`→`Fast_Step`, `hoshitheme`→`Hoshi`, `fobiatheme`→`Bar_Glitched`,
  `Fobia`/`scary`/`scarry`→`Scarry_Dream`, `Saghoria`→`Void`, `bar`→`Bar`.
* The English script has six malformed lines (narration without `::`, `mks:`,
  `hsi,`, a stray token in one `@choosing`). The parser accepts them with a warning
  so the translation stays playable; the text was not edited.

## Asset pipeline (reproducible)

```bash
git clone --filter=blob:none --no-checkout https://github.com/redmoongames/locked2018 .upstream
cd .upstream && git sparse-checkout init --no-cone
git sparse-checkout set 'Assets/Resources/Sprites/**' 'Assets/Resources/Music/**' \
  'Assets/Resources/Sounds/**' 'Assets/Resources/Fonts/**' \
  'Assets/Resources/TestScript-*.txt' 'Assets/Images/UI/**' 'Assets/Images/Transitions/**'
git checkout master
```

Backgrounds are resized with `ffmpeg -vf "scale=1920:1080:force_original_aspect_ratio=increase,crop=1920:1080"`;
everything else is copied as-is.

## Roadmap

1. Backlog / history window, auto mode, skip-read.
2. Save slots with thumbnails (the format already stores the scene).
3. Steam achievements behind an optional, user-supplied Steamworks SDK.
4. Gallery for the 3 endings.
5. 4:3 and 16:10 window handling beyond letterboxing.
6. Actual platform testing: Windows and Linux builds are compiled in CI but have
   not been played yet.
