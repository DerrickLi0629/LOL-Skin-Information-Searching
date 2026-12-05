"""Regenerate the embedded catalog from data/skins.json; Python 3 standard library."""
from pathlib import Path
import json
import re

ROOT = Path(__file__).resolve().parent
LABELS = ['皮肤ID', '皮肤中文名', '英雄', '品质', '国服售价（原价）', '发行日期', '获取方式', '是否限定', '备注']
DETAIL_LABELS = LABELS[:4] + ['官服稀有度'] + LABELS[4:]
DETAIL_LABELS.append('神话商城常规兑换价')
ROTATIONS = json.loads((ROOT / 'data/mythic-rotations.json').read_text(encoding='utf8'))

CN_PRICES = json.loads((ROOT / 'data/mythic-cn-prices.json').read_text(encoding='utf8'))

def mythic_exchange(row):
    skin, _, _, _, _, _, access, *_ = row['values']
    record = CN_PRICES.get(skin)
    if record:
        return f"{record['amount']} 神话精萃（{record.get('basis', '国服标价')} · {record['listed']}）"
    if skin in ROTATIONS or access == '海克斯宝石兑换' or '神话精粹兑换' in access:
        return '国服常规兑换价待核实'
    return ''

RARITY_LABELS = {
    'kNoRarity': '无稀有度标记',
    'kRare': '稀有',
    'kEpic': '史诗',
    'kLegendary': '传说',
    'kMythic': '神话',
    'kUltimate': '终极',
    'kExalted': '圣堂',
    'kTranscendent': '超凡',
}

def catalog_values(row):
    values = row['values'].copy()
    if re.fullmatch(r'\d+神话精[粹萃]', values[4]):
        record = CN_PRICES.get(values[0])
        values[4] = (f"{record['amount']}神话精萃（国服记录 · {record['listed']}）"
                     if record else '神话精萃（常规兑换价待核实）')
    return values

def detail_values(row):
    values = catalog_values(row)
    code = row['officialRarity']['code']
    rarity = RARITY_LABELS[code] if code else '未收录稀有度'
    return values[:4] + [rarity] + values[4:] + [mythic_exchange(row)]

def generate():
    rows = json.loads((ROOT / 'data/skins.json').read_text(encoding='utf-8'))
    assert len(rows) == len({r['values'][0] for r in rows}) == 1973
    assert all(r['values'][0].isascii() and r['values'][0].isdecimal() for r in rows)
    lit = lambda s: 'L' + json.dumps(s, ensure_ascii=False)
    lines = [f'/* {len(rows)} CN skin IDs; evidence and unresolved items: data/skins.json. */',
             'static const wchar_t *const detailLabels[] = {' + ','.join(map(lit, DETAIL_LABELS)) + '};',
             'enum { DETAIL_COUNT = sizeof(detailLabels) / sizeof(detailLabels[0]) };']
    for i, row in enumerate(rows):
        values = catalog_values(row)
        assert len(values) == 9 and re.fullmatch(r'T[0-5]', values[3])
        assert all(isinstance(v, str) and v for v in values)
        lines.append('static const wchar_t *info_' + str(i) + '[] = {' + ','.join(map(lit, detail_values(row))) + '};')
    lines.append('static Skin skins[] = {')
    for i, row in enumerate(rows):
        values = catalog_values(row)
        search = re.sub(r't[0-5]$', '', row['search']) + values[3].lower()
        if mythic_exchange(row):
            search += '神话商城兑换神话精粹神话精萃' + mythic_exchange(row)
        detail = '\r\n'.join(k + '\t' + v for k, v in zip(DETAIL_LABELS, detail_values(row), strict=True) if v)
        lines.append('{' + ','.join(map(lit, values + [search, detail, row['source']])) + ',info_' + str(i) + '},')
    lines.extend(['};', f'enum {{ SKIN_COUNT = {len(rows)} }};'])
    (ROOT / 'skins_data.h').write_text('\n'.join(lines) + '\n', encoding='utf-8')

if __name__ == '__main__':
    generate()
    print('Generated skins_data.h')
