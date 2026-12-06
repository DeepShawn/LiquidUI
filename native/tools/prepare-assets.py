"""Embed the showcase catalogue, wallpapers and Geist fonts in the native library.

The catalogue (assets/showcase.json) is written by extract-showcase.mjs from the
built Web React showcase: every page's blocks, in order, and each example's source.
"""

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

catalogue = json.loads((native / "assets/showcase.json").read_text(encoding="utf-8"))
pages = catalogue["pages"]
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

faces = [("regular", "geist", 400), ("medium", "geist", 500), ("semibold", "geist", 650), ("monospace", "geist-mono", 400), ("bold", "geist", 600)]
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

# Sugar-high's token kinds, in the order of Code in assets.hpp.
kinds = ["plain", "space", "sign", "string", "entity", "property", "identifier", "jsxliterals", "class", "keyword", "comment", "break"]
counter = iter(range(1 << 30))

def string(value):
    return literal(value) if value is not None else "nullptr"

def spans(items, code=False):
    """Emit an array of Spans and return its name and length."""
    if not items:
        return "nullptr", 0
    name = f"spans{next(counter)}"
    rows = []
    for item in items:
        if code:
            rows.append("{" + literal(item[0]) + ", " + str(kinds.index(item[1])) + ", nullptr}")
        else:
            rows.append("{" + literal(item[0]) + ", " + str(item[1]) + ", " + string(item[2] if len(item) > 2 else None) + "}")
    out.append(f"const Span {name}[] = {{" + ", ".join(rows) + "};\n")
    return name, len(items)

def lines(groups, code=False):
    if not groups:
        return "nullptr", 0
    made = [spans(group, code) for group in groups]
    name = f"lines{next(counter)}"
    out.append(f"const Line {name}[] = {{" + ", ".join(f"{{{a}, {b}}}" for a, b in made) + "};\n")
    return name, len(groups)

def cell(parts):
    inline, note = [], []
    for part in parts:
        if "code" in part: inline.append([part["code"], 1])
        elif "text" in part: inline.append([part["text"], 0])
        else: note.extend(part["p"])
    a, b = spans(inline)
    c, d = spans(note)
    return f"{{{a}, {b}, {c}, {d}}}"

for index, page in enumerate(pages):
    for example in page["examples"]:
        if example["id"] not in snippets:
            raise SystemExit("Native example has no implementation: " + example["id"])
    if page["examples"]:
        rows = []
        for example in page["examples"]:
            key = example["id"]
            scene = pictures.index(example["scene"]) if example["scene"] in pictures else 4
            excluded = sum(1 << pictures.index(w) for w in example.get("without", []))
            source = "\n".join("".join(text for text, _ in line) for line in example["code"])
            code, count = lines(example["code"], True)
            rows.append("  {" + ", ".join([
                literal(key), literal(source), code, str(count), str(scene), str(example["height"]), str(excluded),
                "true" if example.get("bleed") else "false",
            ]) + "},\n")
        out.append(f"const Example examples{index}[] = {{\n" + "".join(rows) + "};\n")
    blocks = []
    for block in page["blocks"]:
        kind, text, body, cells, columns, number = "", "nullptr", ("nullptr", 0), "nullptr", 0, 0
        if "h2" in block: kind, text = "Heading", literal(block["h2"])
        elif "h3" in block: kind, text = "Subheading", literal(block["h3"])
        elif "p" in block: kind, body = "Paragraph", lines([block["p"]])
        elif "ul" in block: kind, body = "List", lines(block["ul"])
        elif "code" in block:
            kind, body = ("Plain" if block.get("plain") else "Code"), lines(block["code"], True)
            text = literal("\n".join("".join(t for t, _ in line) for line in block["code"]))
        elif "settings" in block: kind = "Settings"
        elif "preview" in block: kind, number = "Preview", block["preview"]
        elif "table" in block:
            table = block["table"]
            kind, columns = "Table", len(table["head"])
            heads = [spans([[head, 0]]) for head in table["head"]]
            made = [f"{{{a}, {b}, nullptr, 0}}" for a, b in heads]
            for row in table["rows"]:
                made += [cell(parts) for parts in row]
            cells = f"cells{next(counter)}"
            out.append(f"const Cell {cells}[] = {{" + ", ".join(made) + "};\n")
            body = ("nullptr", len(table["rows"]))
        else:
            raise SystemExit("Unknown block in " + page["path"])
        blocks.append(f"{{Block::{kind}, {text}, {body[0]}, {body[1]}, {cells}, {columns}, {number}}}")
    out.append(f"const Section blocks{index}[] = {{\n  " + ",\n  ".join(blocks) + "\n};\n")

out.append("const Page pages[] = {\n")
for index, page in enumerate(pages):
    examples = f"examples{index}" if page["examples"] else "nullptr"
    before, after = page["pager"]
    out.append("  {" + ", ".join([
        *(literal(page[k]) for k in ("path", "title", "lead")),
        examples, str(len(page["examples"])), f"blocks{index}", str(len(page["blocks"])), str(page["section"]),
        str(before["page"] if before else -1), str(after["page"] if after else -1),
        literal(before["label"] if before else ""), literal(after["label"] if after else ""),
    ]) + "},\n")
out.append("};\nconst int pageCount = sizeof(pages) / sizeof(pages[0]);\n")
out.append("const char* const sections[] = {" + ", ".join(map(literal, catalogue["sections"])) + "};\n")
out.append("const int sectionCount = sizeof(sections) / sizeof(sections[0]);\n")
out.append("const char* const version = " + literal(catalogue["version"]) + ";\n}\n")
args.output.parent.mkdir(parents=True, exist_ok=True)
args.output.write_text("".join(out), encoding="utf-8")
