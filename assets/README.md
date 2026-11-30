# Assets

The visual novel art, audio and scripts come from the original Unity project
[`redmoongames/locked2018`](https://github.com/redmoongames/locked2018) and are
released under **CC0 1.0** (see `../LICENSE-ASSETS`). The Montserrat fonts are
distributed under the [SIL Open Font License](fonts/Montserrat-OFL.txt).
The public checkout includes the project's original mansion art. Some older
studies use optional local art packs listed in the [exploration notes](../docs/exploration_comparison.md).

```
art/bg/                16 backgrounds, resized to 1920x1080 (JPEG q3)
art/hoshi/poses/       16 body poses, 720x1280 PNG
art/hoshi/expressions/ 40 facial overlays, 720x1280 PNG
art/ui/                textbox panels, menu art, vignette
audio/music/           17 tracks (mp3)
audio/sfx/             17 clips (mp3/wav)
fonts/                 Montserrat Regular + Black
script/                TestScript-RU.txt, TestScript-ENG.txt (verbatim)
exploration/           rooms, tilesets, sprites and palettes for mansion exploration
```

Backgrounds were converted with:

```bash
ffmpeg -i in.png -vf "scale=1920:1080:force_original_aspect_ratio=increase,crop=1920:1080" -q:v 3 out.jpg
```

The scripts are byte-identical to the Unity `TextAsset` files, including their
historical typos. See `../docs/PORTING.md` for the list of known issues and the
missing-clip aliases implemented in `src/vn/asset_aliases.h`.
