"""Verify all six files, compare an install with the stage and test damaged copies only."""
import argparse
import shutil
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile

import gui_desktop
if __name__ == '__main__' and not gui_desktop.current_name().startswith('SkinUiTest-'):
    raise SystemExit(gui_desktop.run([str(Path(__file__).resolve()), *sys.argv[1:]]))

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from generate_data import catalog_record, detail_values, line_table, review_fields, series_record
from installer.catalog import FILES, digest
from installer.package import PAYLOAD


def check_catalog(layout):
    data = (layout / FILES[0]).read_bytes()
    magic, count, lines, stride, line_bytes, tables, length = struct.unpack_from('<8s6I', data)
    rows = json.loads((ROOT / 'data' / 'skins.json').read_bytes())
    series = line_table(rows)
    assert (magic, count, lines, stride, line_bytes) == (b'ATLAS01\0', len(rows), len(series), 128, 12)
    assert tables == lines * line_bytes + count * (stride + 32)
    assert len(data) == 32 + tables + length
    pool = data[32 + tables:]
    words, used = {}, 0
    for word in pool.decode('utf-16le').split('\0')[:-1]:
        words[used] = word
        used += len(word.encode('utf-16le')) // 2 + 1
    assert used * 2 == length
    offset = 32
    for name in series:
        refs = struct.unpack_from('<3I', data, offset)
        assert [words[i] for i in refs] == series_record(name)
        offset += line_bytes
    for row in rows:
        indexes = struct.unpack_from('<32I', data, offset)
        expected = catalog_record(row) + detail_values(row) + review_fields(row)
        assert [words[i] for i in indexes[:30]] == expected, row['values'][0]
        assert [i-1 for i in indexes[30:] if i] == [series[n] for n in row['review']['series']]
        offset += stride
    # Check the JPEG digest per ID independently of image sharing.
    index = (ROOT / 'splash_index.h').read_text(encoding='utf8')
    locations = re.findall(r'\{(\d+),(\d+),(\d+),\d+,\d+\}', index)
    assert len(locations) == count
    seen = set()
    with (ROOT / 'data' / 'skin-splashes.bin').open('rb') as originals, (layout / FILES[2]).open('rb') as packed:
        for key, start, size in locations:
            originals.seek(int(start))
            image = originals.read(int(size))
            thumbprint = hashlib.sha256(image).digest()
            assert data[offset:offset+32] == thumbprint, key
            offset += 32
            if thumbprint not in seen:
                assert packed.read(len(image)) == image, key
                seen.add(thumbprint)
        assert not packed.read(1)
    assert digest(layout / FILES[1]) == digest(ROOT / 'data' / 'champion-portraits.png')
    assert digest(layout / FILES[3]) == digest(ROOT / 'data' / 'gallery-colors.bin')
    print(f'PASS {count} rows, {count * 30} strings, {lines} series, {len(seen)} distinct JPEGs')


def check_damage(layout, scratch):
    """Check only copies created inside this temporary directory."""
    assert layout.parent == scratch and layout.name == '中文目录 with spaces'
    env = dict(os.environ, LOCALAPPDATA=str(scratch / 'test-profile'), LOL_SKIN_SEARCH_OFFLINE='1')

    def check_exit(expected):
        app = gui_desktop.app([str(layout / 'SkinAtlas.exe'), '--verify-install'], env=env)
        try:
            code = app.wait(15)
        except subprocess.TimeoutExpired:
            app.terminate()
            app.wait()
            raise
        assert code == expected, (code, expected)
    check_exit(0)
    for number, relative in enumerate(FILES, 10):
        file = layout / relative
        location = file.stat().st_size // 2
        with file.open('r+b') as stream:
            stream.seek(location)
            original = stream.read(1)
            stream.seek(location)
            stream.write(bytes([original[0] ^ 1]))
        check_exit(number)
        with file.open('r+b') as stream:
            stream.seek(location)
            stream.write(original)
        spare = file.with_suffix('.test-hidden')
        file.replace(spare)
        check_exit(number)
        spare.replace(file)
    check_exit(0)
    assert not Path(env['LOCALAPPDATA']).exists()
    print('PASS missing and damaged catalog, portraits, artwork and gallery samples, no profile side effects')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('layout', type=Path, help='path to the six staged or installed app files')
    parser.add_argument('--compare', type=Path, help='check against a separately built or installed copy')
    args = parser.parse_args()
    origin = args.layout.resolve(strict=True)
    for name in PAYLOAD:
        assert (origin / name).is_file(), name
    check_catalog(origin)
    expected = re.search(r'#define APP_VERSION "([0-9.]+)"', (ROOT / 'update_config.h').read_text('utf8'))[1]
    helptext = (origin / 'Help' / 'Guide.html').read_text('utf8')
    assert f'v{expected}_Setup.exe' in helptext and '@VERSION@' not in helptext
    if args.compare:
        for name in PAYLOAD:
            assert digest(args.compare / name) == digest(origin / name), name
        print('PASS all six files match')
    with tempfile.TemporaryDirectory(prefix='atlas-layout-check-') as tmp:
        scratch = Path(tmp)
        layout = scratch / '中文目录 with spaces'
        for name in PAYLOAD:
            path = layout / name
            path.parent.mkdir(exist_ok=True, parents=True)
            shutil.copyfile(origin / name, path)
        check_damage(layout, scratch)


if __name__ == '__main__':
    main()
