"""Embed the showcase catalogue, wallpapers and Geist fonts in the native library."""

import argparse
import io
import json
import re
from pathlib import Path

from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont
from PIL import Image

parser = argparse.ArgumentParser()
parser.add_argument("output", type=Path)
args = parser.parse_args()
native = Path(__file__).resolve().parents[1]
repo = native.parent

def literal(value):
    return json.dumps(value, ensure_ascii=False)

def array(name, data):
    lines = (",".join(map(str, data[pos:pos + 32])) for pos in range(0, len(data), 32))
    return "const unsigned char " + name + "[] = {\n" + ",\n".join(lines) + "\n};\n"

pages = json.loads((native / "assets/showcase.json").read_text(encoding="utf-8"))
demos = (native / "core/demos.cpp").read_text(encoding="utf-8")
snippets = {}
for match in re.finditer(r"^\s*// Example: ([a-z0-9 ,\-]+)\n(.*?)^\s*// End example", demos, re.M | re.S):
    for name in match[1].split(", "):
        snippets[name] = match[2].rstrip().replace("      ", "", 1)

out = ['#include "assets.hpp"\n\nnamespace liquidui {\n']
pictures = ["ventura", "sonoma", "ipad", "sky"]
for name in pictures:
    with Image.open(repo / "site/src/backdrops" / (name + ".webp")) as wallpaper:
        image = wallpaper.convert("RGB")
        buffer = io.BytesIO()
        image.save(buffer, format="PNG")
        out.append(array(name, buffer.getvalue()))
out.append("const Blob wallpapers[] = {" + ", ".join(f"{{{n}, sizeof({n})}}" for n in pictures) + "};\n")

faces = [("regular", "geist", 400), ("medium", "geist", 500), ("semibold", "geist", 650), ("monospace", "geist-mono", 400)]
for name, family, weight in faces:
    with TTFont(native / "assets/fonts" / (family + ".woff2")) as variable:
        font = instantiateVariableFont(variable, {"wght": weight}, inplace=True)
        font.flavor = None
        buffer = io.BytesIO()
        font.save(buffer)
        out.append(array(name, buffer.getvalue()))
out.append("const Blob fonts[] = {" + ", ".join(f"{{{n}, sizeof({n})}}" for n, _, _ in faces) + "};\n")

glyphs = json.loads((native / "assets/icons.json").read_text(encoding="utf-8"))
for filename, name in [("icons.png", "atlas"), ("wordmark-light.png", "wordmarkLight"), ("wordmark-dark.png", "wordmarkDark")]:
    out.append(array(name, (native / "assets" / filename).read_bytes()))
out.append("const Blob glyphAtlas{atlas, sizeof(atlas)};\n")
out.append("const Blob wordmarks[] = {{wordmarkLight, sizeof(wordmarkLight)}, {wordmarkDark, sizeof(wordmarkDark)}};\n")
out.append("const char* const glyphNames[] = {" + ", ".join(map(literal, glyphs["names"])) + "};\n")
out.append("const int glyphCount = sizeof(glyphNames) / sizeof(glyphNames[0]);\n")
out.append("const char* const pageGlyphs[] = {" + ", ".join(literal(glyphs["routes"].get(page["path"], "book")) for page in pages) + "};\n")

for index, page in enumerate(pages):
    if page["examples"]:
        out.append(f"const Example examples{index}[] = {{\n")
        for example in page["examples"]:
            key = example["id"]
            if key not in snippets:
                raise SystemExit(f"Native example has no implementation: {key}")
            scene = pictures.index(example["scene"]) if example["scene"] in pictures else 4
            excluded = sum(1 << pictures.index(w) for w in example.get("without", []))
            out.append("  {" + ", ".join([
                literal(key), literal(example.get("title", "")), literal(example.get("lead", "")),
                literal(snippets[key]), str(scene), str(example["height"]), str(excluded),
                "true" if example.get("bleed") else "false",
            ]) + "},\n")
        out.append("};\n")
    if page.get("props"):
        out.append(f"const Property props{index}[] = {{\n")
        for prop in page["props"]:
            out.append("  {" + ", ".join(literal(prop[k]) for k in ("name", "type", "description")) + "},\n")
        out.append("};\n")

out.append("const Page pages[] = {\n")
for index, page in enumerate(pages):
    examples = f"examples{index}" if page["examples"] else "nullptr"
    properties = f"props{index}" if page.get("props") else "nullptr"
    out.append("  {" + ", ".join([
        *(literal(page[k]) for k in ("path", "title", "lead")),
        examples, str(len(page["examples"])), properties, str(len(page.get("props", []))),
    ]) + "},\n")
out.append("};\nconst int pageCount = sizeof(pages) / sizeof(pages[0]);\n}\n")
args.output.parent.mkdir(parents=True, exist_ok=True)
args.output.write_text("".join(out), encoding="utf-8")
