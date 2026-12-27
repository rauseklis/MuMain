#!/usr/bin/env python3
"""Puts the quest items into the client's data, and writes the server's list of them.

The items are numbered in the order of the catalogue from FIRST_NUMBER in item group 14.

Usage: python install.py <server items.json> [sheet folder]
The skins are read from the client's own src/bin/Data.
"""
import json
import re
import sys
from pathlib import Path

import catalogue
import designs

CLIENT = Path(__file__).resolve().parents[2]
DATA = CLIENT / "src/bin/Data"
FIRST_NUMBER = 200

def block(text, indent="    "):
    return "\n".join(indent + line for line in text.splitlines())


def write_entries(path, entries):
    """Replaces the entries from FIRST_NUMBER on at the end of an item file, keeping its format."""
    text = path.read_bytes().decode("utf-8")
    newline = "\r\n" if "\r\n" in text else "\n"
    text = text.replace("\r\n", "\n")
    end = text.rindex("\n  ]\n}")
    first = re.search(r'\n    \{\n      "number": %d,' % FIRST_NUMBER, text)
    head = text[:first.start()].rstrip(",") if first else text[:end]
    body = ",\n".join(entries)
    text = f"{head},\n{body}{text[end:]}"
    json.loads(text)
    path.write_bytes(text.replace("\n", newline).encode("utf-8"))


def name_entry(number, name):
    quoted = json.dumps(name, ensure_ascii=False)
    return block(f'''{{
  "number": {number},
  "name": {{
    "en": {quoted},
    "es": {quoted},
    "pt": {quoted}
  }},
  "width": 1,
  "height": 1,
  "tradable": false,
  "storable": false,
  "personalShopSellable": false,
  "repairable": false
}}''')


def model_entry(number, name):
    return block(f'''{{
  "number": {number},
  "file": "Data/Item/{designs.file_name(name)}.bmd",
  "textureFolders": ["Item"],
  "inventory": {{
    "anchor": [0.5, 0.9],
    "scale": 0.0021
  }},
  "ground": {{
    "rotation": [0, 0, 45]
  }}
}}''')


def main(server_items, sheets):
    items = catalogue.items()
    designs.build(DATA, DATA / "Item", sheets)
    numbered = [(FIRST_NUMBER + i, monster, name) for i, (_, monster, name, _) in enumerate(items)]
    write_entries(DATA / "Items/Group14_Potion.json", [name_entry(n, name) for n, _, name in numbered])
    write_entries(DATA / "Items/Models/Group14_Potion.json", [model_entry(n, name) for n, _, name in numbered])
    lines = [f'  {{ "Number": {n}, "Monster": {monster}, "Name": {json.dumps(name)} }}' for n, monster, name in numbered]
    server_items.write_text("[\n" + ",\n".join(lines) + "\n]\n", encoding="utf-8", newline="\n")
    print(len(numbered), "items installed,", numbered[0][0], "to", numbered[-1][0])


if __name__ == "__main__":
    main(Path(sys.argv[1]), Path(sys.argv[2]) if len(sys.argv) > 2 else None)
