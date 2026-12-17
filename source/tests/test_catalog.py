"""Offline checks for patch 26.24 and the packed artwork. Run with python tests/test_catalog.py."""
from collections import Counter, defaultdict
from datetime import date
import io
import json
import re
import sys
import tempfile
import unittest
from pathlib import Path

try:
    from PIL import Image
except ImportError:
    Image = None

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from build import pack_artwork
from generate_data import catalog_values, detail_values, export_detail, line_table, CN_PRICES

DATA = ROOT / "data"
ROWS = json.loads((DATA / "skins.json").read_bytes())
BY_ID = {int(row["values"][0]): row for row in ROWS}
SNOW = {83059: "圣诞老公公 约里克", 106038: "丑毛衣大赛冠军 沃利贝尔", 267069: "虎鲸姬 娜美"}


class CatalogTests(unittest.TestCase):
    def test_patch(self):
        self.assertEqual(len(BY_ID), len(ROWS))
        self.assertEqual(len(ROWS), 1977)
        self.assertEqual(len({r["values"][2] for r in ROWS}), 173)
        self.assertEqual({k for k, r in BY_ID.items() if "26.24" in r["search"]}, {*SNOW, 92073})
        for key, name in SNOW.items():
            row = BY_ID[key]
            self.assertEqual(row["values"][1], name)
            self.assertEqual(row["values"][4:8], ["8900点券", "2026-12-10", "国服商城限时直售", "是"])
            self.assertIn("2026-12-31 23:59", row["values"][8])
            self.assertIn("冰雪节", row["search"])
            self.assertEqual(row["officialRarity"]["code"], "kEpic")
            self.assertFalse(row["unresolved"])
        ranked = BY_ID[92073]["values"]
        self.assertEqual(ranked[1], "胜利女神 锐雯")
        self.assertEqual(ranked[4], "无独立售价")
        self.assertIn("排位", ranked[6])
        self.assertIn("发放日待核实", ranked[5])
        self.assertIn("15 场排位赛", ranked[8])
        self.assertIn("2027-01-06 23:00", ranked[8])
        self.assertIn("实际发放日期", BY_ID[92073]["unresolved"])
        blitz = BY_ID[53076]["values"]
        self.assertIn("150000蓝色精萃", blitz[4])
        self.assertIn("2027-01-06 23:59", blitz[8])

    def test_metadata_and_dates(self):
        dates, missing, parents = Counter(), set(), set()
        for key, row in BY_ID.items():
            review = row["review"]
            basis = review["dateBasis"]
            dates[basis] += 1
            day = row["values"][5]
            self.assertTrue(review["dateSources"], key)
            self.assertTrue(all(u.startswith("https://") for u in review["dateSources"]), key)
            if key != 92073:
                self.assertEqual(date.fromisoformat(day).isoformat(), day, key)
            if "overseasDate" in review:
                date.fromisoformat(review["overseasDate"])
            else:
                missing.add(key)
            if basis == "海外参考":
                self.assertEqual(review["overseasDate"], day, key)
            if review.get("seriesParent"):
                parent = BY_ID[int(review["seriesParent"])]
                self.assertEqual(row["officialRarity"]["code"], parent["officialRarity"]["code"])
                self.assertEqual(review["seriesIds"], parent["review"]["seriesIds"])
                parents.add(key)
            self.assertEqual(row["officialRarity"]["code"] is None, key == 86043, key)
            self.assertTrue(row["search"].endswith(row["values"][3].lower()), key)
            self.assertEqual(row["values"][7] == "待核实", "限定状态" in row["unresolved"], key)
        self.assertEqual(dates["海外参考"], 1750)
        self.assertEqual(sum(v for k, v in dates.items() if k.startswith("国服")), 226)
        self.assertEqual(dates["发放待核"], 1)
        self.assertEqual(missing, {18080, *SNOW, 92073})
        self.assertEqual(len(parents), 5)
        self.assertEqual(sum(bool(row["unresolved"]) for row in ROWS), 842)

    def test_series(self):
        linked = defaultdict(set)
        for key, row in BY_ID.items():
            r = row["review"]
            for name, code in zip(r["series"], r["seriesIds"], strict=True):
                linked[name].add(code)
            self.assertLessEqual(len(r["series"]), 2, key)
        self.assertEqual(len(line_table(ROWS)), 225)
        self.assertEqual(len(set.union(*linked.values())), 226)
        self.assertEqual({k for k, ids in linked.items() if len(ids) > 1}, {"水晶圣骑"})
        self.assertEqual(sum(bool(r["review"]["series"]) for r in ROWS), 1971)
        self.assertEqual(set(BY_ID[56007]["review"]["series"]), {"永恒之森", "魔女"})

    def test_store_snapshot(self):
        listings, timed = defaultdict(set), set()
        for key, row in BY_ID.items():
            snap = row.get("shopSnapshot")
            self.assertEqual(bool(snap), row["currentShopMatched"], key)
            if not snap:
                continue
            self.assertTrue(snap["listed"], key)
            self.assertEqual(snap["date"], "2026-12-15")
            self.assertTrue(row["values"][4].startswith(str(snap["originalPrice"]) + "点券"), key)
            self.assertRegex(snap["productUrl"], r"^https://daoju\.qq\.com/lol/item/\d+\.shtml$")
            listings[snap["productUrl"]].add(key)
            if snap["limitedDisplay"]:
                timed.add(key)
                self.assertEqual(snap["displayEnd"][:16], "2026-12-31 23:59")
        self.assertEqual(timed, {*SNOW, 92003})
        self.assertEqual(len(listings), 760)
        self.assertEqual([ids for ids in listings.values() if len(ids) != 1], [{147001, 147002, 147003}])
        previous = [r["previousShopSnapshot"] for r in ROWS if r.get("previousShopSnapshot")]
        expired = [p for p in previous if p["listed"]]
        self.assertEqual(len(expired), 69)
        self.assertTrue(all(p["limitedDisplay"] and p["displayEnd"][:10] == "2026-11-23" for p in expired))
        self.assertEqual(sum(p.get("previousCatalogMatch") is True and p["listed"] is None
                             for p in previous), 95)
        self.assertEqual(BY_ID[92003]["values"][4], "8900点券")
        self.assertEqual(BY_ID[201033]["values"][4], "9900点券")

    def test_record_and_rerun_costs(self):
        self.assertEqual(len(CN_PRICES), 73)
        for key, row in BY_ID.items():
            primary = row["values"][4]
            self.assertEqual(catalog_values(row)[4], primary)
            self.assertEqual(detail_values(row)[5], primary)
            copied = export_detail(row)
            pairs = [part.split("\t") for part in copied.split("\r\n")]
            fields = dict(pairs)
            self.assertEqual(len(fields), len(pairs))
            self.assertEqual(fields["价格与兑换"], primary)
            self.assertEqual(fields["日期依据"], row["review"]["dateBasis"])
            self.assertEqual(fields.get("皮肤系列", ""), "、".join(n.strip() for n in row["review"]["series"]))
            self.assertEqual(fields.get("待核实", ""), "、".join(row["unresolved"]))
            if "待核" in primary:
                self.assertTrue(row["unresolved"], key)
            if str(key) in CN_PRICES:
                record = CN_PRICES[str(key)]
                self.assertIn(record["listed"], detail_values(row)[10])
                self.assertIn(str(record["amount"]) + " 神话精萃", detail_values(row)[10])
        self.assertIn("升级需 16,950，分解得 3,580", export_detail(BY_ID[1008]))
        self.assertIn("首期兑换记录", export_detail(BY_ID[37046]))
        self.assertEqual(detail_values(BY_ID[37046])[5], "125神话精萃")
        self.assertIn("150 神话精萃", detail_values(BY_ID[37046])[10])
        self.assertIn("2026-09-24", detail_values(BY_ID[37046])[10])
        self.assertEqual(BY_ID[888021]["values"][4], "125神话精萃")
        self.assertEqual(BY_ID[22065]["values"][4:6], ["100神话精萃", "2023-12-08"])

    def test_directory_titles(self):
        header = (ROOT / "skins_data.h").read_text(encoding="utf8")
        titles = dict(re.findall(r'case (\d+): return L"([^"]+)";', header))
        self.assertEqual({int(hero) for hero in titles}, {skin // 1000 for skin in BY_ID})
        self.assertEqual(titles["64"], "盲僧")
        self.assertEqual(titles["267"], "唤潮鲛姬")
        for code, title in titles.items():
            self.assertTrue(any(title in row["search"] for key, row in BY_ID.items()
                                if key // 1000 == int(code)))

    def test_patch_gallery(self):
        gallery = (ROOT / "patch_view.h").read_text(encoding="utf8")
        cards = re.findall(r"\{(\d+),(\d+),(\d+)\}", gallery)
        self.assertEqual(len(cards), 4)
        self.assertEqual({int(card[0]) for card in cards}, {*SNOW, 92073})
        for _, x, y in cards:
            self.assertTrue(0 <= int(x) <= 100 and 0 <= int(y) <= 100)

    def test_art_positions(self):
        def unique(pairs):
            self.assertEqual(len(pairs), len(dict(pairs)), 'Duplicate art ID')
            return dict(pairs)

        data = json.loads((DATA / "art-focus.json").read_bytes(), object_pairs_hook=unique)
        self.assertEqual(set(data), {row["values"][0] for row in ROWS})
        table = (ROOT / "skins_data.h").read_text(encoding="utf8")
        table = table.split("SplashPoint focus[SKIN_COUNT] = {", 1)[1].split("};", 1)[0]
        embedded = re.findall(r"\{(\d+),(\d+),(\d+)\}", table)
        self.assertEqual(len(embedded), len(ROWS))
        for row, entry in zip(ROWS, embedded, strict=True):
            key = row["values"][0]
            point = data[key]
            self.assertIn(len(point), (2, 3), key)
            self.assertTrue(all(type(value) is int for value in point), key)
            self.assertTrue(all(0 <= xy <= 100 for xy in point[:2]), key)
            if len(point) == 3:
                self.assertTrue(100 <= point[2] <= 200, key)
            self.assertEqual(list(map(int, entry)), (point + [100])[:3], key)

    def test_gallery_color_index(self):
        data = (DATA / "gallery-colors.bin").read_bytes()
        stride = 4 + 24 * 14 * 3
        self.assertEqual(len(data), len(BY_ID) * stride)
        for i, key in enumerate(sorted(BY_ID)):
            row = data[i * stride:(i + 1) * stride]
            self.assertEqual(int.from_bytes(row[:4], "little"), key)
            self.assertGreater(len(set(row[4:])), 4, key)

    def test_shared_artwork(self):
        """All source records must still resolve to the exact same JPEG."""
        def records(path):
            values = re.findall(r'\{(\d+),(\d+),(\d+),(\d+),(\d+)\}', path.read_text(encoding='utf8'))
            return [tuple(map(int, row)) for row in values]

        original = records(ROOT / "splash_index.h")
        with tempfile.TemporaryDirectory() as scratch:
            folder = Path(scratch)
            count, unique = pack_artwork(folder)
            packed = records(folder / "packed_splash_index.h")
            self.assertEqual(count, len(BY_ID))
            self.assertEqual(len(packed), count)
            self.assertEqual(unique, len({r[1] for r in packed}))
            self.assertLess(unique, count)
            seen = {}
            with (DATA / "skin-splashes.bin").open("rb") as src, (folder / "packed.bin").open("rb") as dst:
                for before, after in zip(original, packed, strict=True):
                    key, offset, length, width, height = before
                    self.assertEqual((key, length, width, height), (after[0], *after[2:]))
                    src.seek(offset)
                    dst.seek(after[1])
                    self.assertEqual(src.read(length), dst.read(length), key)
                    self.assertEqual(seen.setdefault(after[1], after[2:]), after[2:])
                self.assertEqual(sum(entry[0] for entry in seen.values()), dst.seek(0, 2))

    def test_splash_pack(self):
        sources = json.loads((DATA / "splash-sources.json").read_bytes())
        index = (ROOT / "splash_index.h").read_text(encoding="utf8")
        rows = re.findall(r"\{(\d+),(\d+),(\d+),(\d+),(\d+)\}", index)
        self.assertEqual([int(r[0]) for r in rows], sorted(BY_ID))
        self.assertEqual(set(map(int, sources)), set(BY_ID))
        with (DATA / "skin-splashes.bin").open("rb") as src:
            # The lookup table is sorted by ID. Later releases append bytes to the pack.
            for row in sorted(rows, key=lambda r: int(r[1])):
                key, offset, length, width, height = map(int, row)
                self.assertEqual(offset, src.tell(), key)
                self.assertGreater(width, 0, key)
                self.assertGreater(height, 0, key)
                jpeg = src.read(length)
                self.assertEqual(len(jpeg), length, key)
                self.assertEqual(jpeg[:2], b"\xff\xd8", key)
                self.assertEqual(jpeg[-2:], b"\xff\xd9", key)
                if Image is not None:
                    with Image.open(io.BytesIO(jpeg)) as image:
                        self.assertEqual(image.size, (width, height), key)
                        image.load()
            self.assertFalse(src.read(1))


if __name__ == "__main__":
    unittest.main()
