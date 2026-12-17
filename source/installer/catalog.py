"""Installed assets. Data consists entirely of bounded offsets, never code or pointers."""
import hashlib
import json
import re
import shutil
import struct

from generate_data import (ROOT, DETAIL_LABELS, catalog_record, champion_titles,
                           detail_values, focus_table, line_table, review_fields, series_record)

# Header, localized lines, skin rows, JPEG hashes in splash-index order, string pool.
HEADER = struct.Struct('<8s6I')
LINE = struct.Struct('<3I')
ROW = struct.Struct('<32I')
MAGIC = b'ATLAS01\0'
FILES = ('Data/Catalog.bin', 'Assets/Champions.png', 'Assets/Splash.pack', 'Assets/Gallery.bin')


def write_catalog(rows, work, layout):
    series = line_table(rows)
    offsets, pool, entries = {}, bytearray(), bytearray()

    def string(value):
        if '\0' in value:
            raise ValueError('A catalog field contains a null character')
        if value not in offsets:
            offsets[value] = len(pool) // 2
            pool.extend(value.encode('utf-16le') + b'\0\0')
        return offsets[value]

    for name in series:
        entries.extend(LINE.pack(*map(string, series_record(name))))
    for row in rows:
        fields = catalog_record(row) + detail_values(row) + review_fields(row)
        # Zero is null; a real series number is one-based.
        refs = [1 + series[s] for s in row['review']['series']]
        if len(fields) != 30 or len(refs) > 2:
            raise ValueError('Wrong catalog record layout')
        entries.extend(ROW.pack(*map(string, fields), *(refs + [0] * (2 - len(refs)))))

    index = (work / 'packed_splash_index.h').read_text(encoding='ascii')
    art = re.findall(r'\{(\d+),(\d+),(\d+),\d+,\d+\}', index)
    if [int(a[0]) for a in art] != sorted(int(row['values'][0]) for row in rows):
        raise ValueError('Artwork IDs must match the installed catalog')
    with (layout / FILES[2]).open('rb') as f:
        for _, offset, size in art:
            f.seek(int(offset))
            data = f.read(int(size))
            if len(data) != int(size):
                raise ValueError('Short read in artwork pack')
            entries.extend(hashlib.sha256(data).digest())
    header = HEADER.pack(MAGIC, len(rows), len(series), ROW.size, LINE.size, len(entries), len(pool))
    (layout / FILES[0]).write_bytes(header + entries + pool)


def digest(path):
    h = hashlib.sha256()
    with path.open('rb') as f:
        for block in iter(lambda: f.read(1024 * 1024), b''):
            h.update(block)
    return h.digest()


def prepare_assets(rows, work, layout):
    (layout / 'Data').mkdir(parents=True)
    (layout / 'Assets').mkdir()
    (work / 'packed.bin').replace(layout / FILES[2])
    for name, dest in [('champion-portraits.png', FILES[1]), ('gallery-colors.bin', FILES[3])]:
        shutil.copyfile(ROOT / 'data' / name, layout / dest)
    write_catalog(rows, work, layout)

    # Only layout constants, fixed UI labels and crop geometry are compiled.
    # Localized skin and series strings remain in the mapped catalog.
    def literal(text):
        return 'L' + json.dumps(text, ensure_ascii=False)
    day, = {r['shopSnapshot']['date'] for r in rows if r['currentShopMatched']}
    meta = ['#pragma once',
            f'enum {{ SKIN_COUNT={len(rows)}, SKIN_LINE_COUNT={len(line_table(rows))}, '
            f'DETAIL_COUNT={len(DETAIL_LABELS)} }};',
            'extern Skin skins[SKIN_COUNT];',
            'extern SkinLine skinLines[SKIN_LINE_COUNT];',
            '#ifndef ATLAS_READER',
            '#define STORE_SNAPSHOT_DAY ' + literal(day),
            'static const wchar_t *const detailLabels[] = {' + ','.join(map(literal, DETAIL_LABELS)) + '};',
            *focus_table(rows),
            'static inline const wchar_t *championTitle(unsigned heroId) {',
            ' switch(heroId) {']
    for key, title in sorted(champion_titles(rows).items()):
        meta.append(f' case {key}: return {literal(title)};')
    meta += [' default: return L"";', ' }', '}', '#endif']
    (work / 'catalog_layout.h').write_text('\n'.join(meta) + '\n', encoding='utf-8')
    assets = []
    for file in FILES:
        path = layout / file
        checksum = ','.join(str(v) for v in digest(path))
        label = literal(file.replace('/', '\\'))
        assets.append('{' + label + ',' + str(path.stat().st_size) + ',{' + checksum + '}},')
    (work / 'asset_manifest.h').write_text('\n'.join(assets) + '\n', encoding='utf-8')
