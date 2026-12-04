#!/usr/bin/env python3
"""Report translation coverage for the English text shipped with the game."""

import argparse
from collections import Counter, defaultdict
import json
from pathlib import Path
import re
import sys


ROOT = Path(__file__).resolve().parents[1]
CPP_TEXT = re.compile(r'\bsource_text\s*\(\s*("(?:\\.|[^"\\])*")\s*\)')
MAP_TEXT = {"floor_name", "display_name", "prompt", "message", "success_message", "title", "label"}
PLACEHOLDER = re.compile(r"\{[0-9]\}")
CYRILLIC = re.compile(r"[\u0400-\u052f]")


def read_json(path):
    def unique_keys(pairs):
        result = dict(pairs)
        if len(result) != len(pairs):
            duplicates = [key for key, count in Counter(key for key, _ in pairs).items() if count > 1]
            raise ValueError(f"{path}: duplicate keys {', '.join(map(repr, duplicates))}")
        return result

    return json.loads(path.read_text(encoding="utf-8"), object_pairs_hook=unique_keys)


def map_text(layer, obj):
    if obj.get("type", obj.get("class")) == "stairs" or layer == "signs":
        yield obj["name"]
    for prop in obj.get("properties", []):
        name, value = prop["name"], prop["value"]
        if name in MAP_TEXT:
            yield value
        elif name == "dialogue" or (
            name.startswith("dialogue_") and isinstance(value, str) and value.lstrip().startswith("[")
        ):
            for line in json.loads(value):
                yield line["text"]
                yield line.get("speaker", "")


def story_text(section, entry):
    if section == "notes":
        yield entry["title"]
        yield entry["text"]
        return
    yield entry["speaker"]
    for line in entry["lines"]:
        if isinstance(line, dict):
            yield line["text"]
            yield line.get("speaker", "")
        elif isinstance(line, list):
            yield from line
        else:
            yield line
    for option in entry.get("options", []):
        yield option["text"]


def collect_sources():
    sources = defaultdict(set)

    def add(source, location):
        if source.strip():
            sources[source].add(location)

    for path in sorted((ROOT / "Src").rglob("*")):
        if path.suffix not in {".cpp", ".h"}:
            continue
        content = path.read_text(encoding="utf-8")
        for match in CPP_TEXT.finditer(content):
            line = content.count("\n", 0, match.start()) + 1
            add(json.loads(match[1]), f"{path.relative_to(ROOT)}:{line}")

    story_paths = [
        *ROOT.glob("Assets/Mansion/Story/*.json"),
        *ROOT.glob("Assets/Visual-Novel/Scenes/*.json"),
    ]
    for path in sorted(story_paths):
        for section, entries in read_json(path).items():
            for name, entry in entries.items():
                for source in story_text(section, entry):
                    add(source, f"{path.relative_to(ROOT)} ({section}.{name})")

    for path in sorted((ROOT / "Assets/Mansion/Maps").glob("*.tmj")):
        data = read_json(path)
        file = path.relative_to(ROOT)
        for source in map_text("", data):
            add(source, str(file))
        for layer in data["layers"]:
            for obj in layer.get("objects", []):
                for source in map_text(layer["name"], obj):
                    add(source, f"{file} ({layer['name']}, object {obj['id']})")
    return sources


def translation_status(source, catalog):
    if source not in catalog:
        return "missing"
    value = catalog[source]
    if value is None or (isinstance(value, str) and not value.strip()):
        return "missing"
    if not isinstance(value, str):
        return "invalid value"
    if Counter(PLACEHOLDER.findall(source)) != Counter(PLACEHOLDER.findall(value)):
        return "invalid placeholders"
    return "translated"


def main():
    header = (ROOT / "Src/Engine/localization.h").read_text(encoding="utf-8")
    languages = [code for code in re.findall(r'Language\{"([^"]+)"', header) if code != "en"]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--lang", action="append", choices=languages, help="check only this language (repeatable)")
    parser.add_argument("--all", action="store_true", help="show the status of every source phrase")
    args = parser.parse_args()
    languages = list(dict.fromkeys(args.lang or languages))
    sources = collect_sources()
    if not sources:
        raise ValueError("No source phrases found")

    statuses = {}
    failed = False
    print(f"en: {len(sources)} source phrases")
    for code in languages:
        path = ROOT / "Assets/Locales" / f"{code}.json"
        catalog = read_json(path) if path.exists() else {}
        if not isinstance(catalog, dict):
            raise ValueError(f"{path}: expected an object mapping source phrases to translations")
        statuses[code] = {source: translation_status(source, catalog) for source in sources}
        counts = Counter(statuses[code].values())
        translated = counts.pop("translated", 0)
        details = "".join(f", {count} {status}" for status, count in sorted(counts.items()))
        print(f"{code}: {translated}/{len(sources)} translated{details}")
        failed |= translated != len(sources)

    for source, locations in sorted(sources.items()):
        states = {code: statuses[code][source] for code in languages}
        english = not CYRILLIC.search(source)
        if not english or args.all or any(status != "translated" for status in states.values()):
            where = sorted(locations)
            extra = f" (+{len(where) - 1} more)" if len(where) > 1 else ""
            detail = ", ".join(f"{code} {status}" for code, status in states.items()
                               if args.all or status != "translated")
            if not english:
                detail = ", ".join(part for part in ("en contains Cyrillic", detail) if part)
                failed = True
            print(f"{where[0]}{extra}: {source!r} [{detail}]")
    return int(failed)


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, KeyError) as error:
        sys.exit(str(error))
