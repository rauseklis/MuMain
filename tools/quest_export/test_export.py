"""Tests for export_chapter: the client quest files written from the generated chapter."""
import json
import os
import struct
import tempfile
import unittest

import export_chapter as ex

KEY = bytes([0xFC, 0xCF, 0xAB])


def xor(data):
    return bytes(c ^ KEY[i % 3] for i, c in enumerate(data))


def make_words(entries):
    out = bytearray()
    for index, text in entries:
        body = text.encode("utf-8") + b"\0"
        out += xor(struct.pack("<ih", index, len(body)))
        out += xor(body)
    return bytes(out)


def make_record(group, number):
    return xor(struct.pack("<IB9i", (group << 16) | number, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0))


QUESTS = [
    {"Id": "c001-story-01", "Group": 100, "Number": 1, "Title": "The First Omen", "Offer": "Offer one", "Task": "Task one", "Refuse": "Refuse one", "Summary": "Summary one"},
    {"Id": "c001-story-02", "Group": 100, "Number": 4, "Title": "Ash on the Wind", "Offer": "Offer two", "Task": "Task two", "Refuse": "Refuse two", "Summary": "Summary two"},
]


class ExportTest(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.mkdtemp()
        os.makedirs(os.path.join(self.dir, "Eng"))
        os.makedirs(os.path.join(self.dir, "Por"))
        os.makedirs(os.path.join(self.dir, "Spn"))
        for sub, name in (("Eng", "QuestWords_eng.bmd"), ("Por", "QuestWords_por.bmd"), ("Spn", "QuestWords_spn.bmd")):
            with open(os.path.join(self.dir, sub, name), "wb") as f:
                f.write(make_words([(1, "hello"), (22000, "Frozen")]))
        with open(os.path.join(self.dir, "QuestProgress.bmd"), "wb") as f:
            f.write(make_record(30, 0))
        self.texts = os.path.join(self.dir, "texts.json")
        with open(self.texts, "w", encoding="utf-8") as f:
            json.dump(QUESTS, f)

    def records(self):
        data = open(os.path.join(self.dir, "QuestProgress.bmd"), "rb").read()
        return [struct.unpack("<I", xor(data[i:i + 4])[:4])[0] for i in range(0, len(data), 41)]

    def test_writes_three_records_per_quest(self):
        written = ex.export_chapter(self.texts, self.dir)

        self.assertEqual(written, 6)
        keys = self.records()
        self.assertEqual(len(keys), 7)
        self.assertEqual(keys[1:], [(100 << 16) | n for n in (0, 1, 2, 3, 4, 5)])

    def test_the_story_chain_replaces_the_older_chapters(self):
        with open(os.path.join(self.dir, "QuestProgress.bmd"), "ab") as f:
            f.write(make_record(100, 1) + make_record(101, 1))
        with open(self.texts, "w", encoding="utf-8") as f:
            json.dump([dict(QUESTS[0], Group=102)], f)

        ex.export_chapter(self.texts, self.dir)

        self.assertEqual(self.records()[1:], [(102 << 16) | n for n in (0, 1, 2)])

    def test_is_idempotent(self):
        ex.export_chapter(self.texts, self.dir)
        first = {p: open(os.path.join(self.dir, p), "rb").read() for p in ("QuestProgress.bmd", "Eng/QuestWords_eng.bmd")}

        ex.export_chapter(self.texts, self.dir)

        for p, data in first.items():
            self.assertEqual(open(os.path.join(self.dir, p), "rb").read(), data, p)

    def test_no_text_id_collides_with_existing_ones(self):
        ex.export_chapter(self.texts, self.dir)

        words = ex.read_words(os.path.join(self.dir, "Eng", "QuestWords_eng.bmd"))
        self.assertEqual(words[1], "hello")
        self.assertEqual(words[22000], "Frozen")
        new_ids = [i for i in words if i not in (1, 22000)]
        self.assertEqual(len(new_ids), 16)
        self.assertTrue(all(i >= 30000 for i in new_ids))
        self.assertEqual(words[30000], "Offer one")


if __name__ == "__main__":
    unittest.main()
