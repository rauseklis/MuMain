"""Writes the texts of a generated quest chapter into the client quest files.

Usage: python export_chapter.py <chapter-texts.json> <Data/Local folder>

The client files are XOR obfuscated with the key FC CF AB, restarting for every record
(QuestProgress.bmd: 41 bytes) and, in the word files, separately for each header and text.
Word ids from 30000 on belong to this export; everything below stays untouched.
"""
import json
import os
import struct
import sys

KEY = bytes([0xFC, 0xCF, 0xAB])
RECORD_SIZE = 41
FIRST_WORD_ID = 30000
FIRST_CHAPTER_GROUP = 100
WORD_FILES = (("Eng", "QuestWords_eng.bmd"), ("Por", "QuestWords_por.bmd"), ("Spn", "QuestWords_spn.bmd"))
ACCEPT_TEXT = "I accept your quest. (Accept)"
REFUSE_TEXT = "Not now. (Refuse)"


def _xor(data):
    return bytes(c ^ KEY[i % 3] for i, c in enumerate(data))


def read_words(path):
    """Returns the word file as {id: text}, in file order."""
    data = open(path, "rb").read()
    words = {}
    pos = 0
    while pos + 6 <= len(data):
        index, length = struct.unpack("<ih", _xor(data[pos:pos + 6]))
        pos += 6
        words[index] = _xor(data[pos:pos + length]).rstrip(b"\0").decode("utf-8", errors="surrogateescape")
        pos += length
    return words


def _write_words(path, words):
    out = bytearray()
    for index, text in words.items():
        body = text.encode("utf-8", errors="surrogateescape") + b"\0"
        out += _xor(struct.pack("<ih", index, len(body)))
        out += _xor(body)
    open(path, "wb").write(out)


def _read_records(path):
    data = open(path, "rb").read()
    return [_xor(data[i:i + RECORD_SIZE]) for i in range(0, len(data) - RECORD_SIZE + 1, RECORD_SIZE)]


def _record(group, number, npc=0, player=0, answers=(0, 0, 0, 0, 0), subject=0, summary=0):
    return struct.pack("<IB9i", (group << 16) | number, 0, npc, player, *answers, subject, summary)


def export_chapter(texts_json, local_dir):
    """Writes all quests of the file into the client files and returns the number of records written."""
    quests = json.load(open(texts_json, encoding="utf-8"))
    word_sets = []
    records = []
    for i, quest in enumerate(quests):
        base = FIRST_WORD_ID + (i * 10)
        ids = [base + k for k in range(8)]
        word_sets.append(dict(zip(ids, (
            quest["Offer"], "Tell me more.", ACCEPT_TEXT, REFUSE_TEXT,
            quest["Refuse"], quest["Task"], quest["Title"], quest["Summary"]))))
        offer, more, accept, refuse, cancel, task, title, summary = ids
        group, number = quest["Group"], quest["Number"]
        records.append(_record(group, number - 1, offer, more, (accept, refuse, 0, 0, 0), title, summary))
        records.append(_record(group, number, task, 0, (0, 0, 0, 0, 0), title, summary))
        records.append(_record(group, number + 1, cancel, 0, (0, 0, 0, 0, 0), title, 0))

    for folder, name in WORD_FILES:
        path = os.path.join(local_dir, folder, name)
        words = {k: v for k, v in read_words(path).items() if k < FIRST_WORD_ID}
        for word_set in word_sets:
            words.update(word_set)
        _write_words(path, words)

    progress = os.path.join(local_dir, "QuestProgress.bmd")
    kept = [r for r in _read_records(progress) if (struct.unpack("<I", r[:4])[0] >> 16) < FIRST_CHAPTER_GROUP]
    with open(progress, "wb") as f:
        for record in kept + records:
            f.write(_xor(record))
    return len(records)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    print("records written:", export_chapter(sys.argv[1], sys.argv[2]))
