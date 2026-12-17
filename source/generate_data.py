"""Regenerate the catalog and artwork positions using the Python 3 standard library."""
from pathlib import Path
import json
import re

ROOT = Path(__file__).resolve().parent
LABELS = ['皮肤ID', '皮肤中文名', '英雄', '品质', '价格与兑换', '资料日期', '获取方式', '是否限定', '备注']
DETAIL_LABELS = LABELS[:4] + ['官服稀有度'] + LABELS[4:]
DETAIL_LABELS.append('神话商店历史记录')
ROTATIONS = json.loads((ROOT / 'data/mythic-rotations.json').read_text(encoding='utf8'))

CN_PRICES = json.loads((ROOT / 'data/mythic-cn-prices.json').read_text(encoding='utf8'))

def mythic_exchange(row):
    skin, _, _, _, _, _, access, *_ = row['values']
    record = CN_PRICES.get(skin)
    if record:
        return f"{record['amount']} 神话精萃（{record.get('basis', '国服标价')} · {record['listed']}）"
    if (skin in ROTATIONS or access == '海克斯宝石兑换' or '神话商店' in access
            or re.search(r'神话精[粹萃]兑换', access)):
        return '暂无其他国服轮换记录'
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
    """Keep the primary record intact, even if a later rotation costs more."""
    values = row['values'].copy()
    values[1] = ' '.join(values[1].split())
    return values


def line_key(name):
    return re.sub(r'[\s/\\:：\-_·]', '', name).lower()


def line_table(rows):
    # A shared localized name remains a single search target. Each skin can
    # be in up to two series. The underlying client IDs remain in skins.json.
    names = sorted({line for r in rows for line in r['review']['series']})
    keys = {line_key(s) for s in names}
    if '' in keys or len(names) != len(keys):
        raise ValueError('Ambiguous skin line key')
    return {name: i for i, name in enumerate(names)}


def review_fields(row):
    r = row['review']
    shop = row.get('shopSnapshot') or {}
    if bool(shop.get('listed')) != row['currentShopMatched']:
        raise ValueError('Check snapshot ' + row['values'][0])
    until = shop['displayEnd'][:16] if shop.get('limitedDisplay') else ''
    evidence = row['proof']['售价']
    source = evidence['status']
    price_label = r['priceBasis']
    previous = row.get('previousShopSnapshot') or {}
    if r['priceBasis'] == '精粹折算':
        parts = re.search(r'升级(\d+)，分解(\d+)', evidence['basis'])
        if not parts:
            raise ValueError('Missing loot values for ' + row['values'][0])
        cost, refund = map(int, parts.groups())
        price = int(row['values'][4].partition('点券')[0])
        if cost + 950 != price or refund * 5 != price:
            raise ValueError('Disputed loot conversion for ' + row['values'][0])
        source = f'碎片升级需 {cost:,}，分解得 {refund:,} 精粹'
    elif r['priceBasis'] == '整款售价':
        source = '道聚城整款商品，三形态共用'
    elif r['priceBasis'] == '宝石折算':
        source = '按 2022 年每颗紫色宝石折合 2.5 神话精萃换算'
    elif r['priceBasis'] == '兑换记录' and not row['unresolved'] and '神话精萃' in row['values'][4]:
        basis = evidence['basis']
        if '首发' in basis or '首期' in basis:
            price_label = '首期兑换'
            source = '首期兑换记录，后续轮换单独列价' if row['values'][0] in CN_PRICES else '首期兑换记录'
        elif '轮换表' in basis or '神话商城清单' in basis:
            source = basis
    elif r['priceBasis'] == '历史标价' and previous.get('listed') and previous.get('limitedDisplay'):
        source = f"道聚城 {previous['date']} 原价，{previous['displayEnd'][:10]} 结束展示"
    return [price_label, r['dateBasis'], '、'.join(row['unresolved']),
            r.get('overseasDate', ''), shop.get('date', ''), until, source.replace('；', '，')]


def review_terms(row):
    r = row['review']
    basis, date, pending, _, shop, until, _ = review_fields(row)
    # Series use an exact key in the general search. Partial matches belong
    # in the series directory, where the family name is visible on the tile.
    terms = [basis, date]
    if basis != r['priceBasis']:
        terms.append(r['priceBasis'])
    if pending:
        terms.append('待核实')
    if shop:
        terms.append('道聚城')
    if until:
        terms.append('限时展示')
    if date.startswith('国服'):
        terms.append('国服日期')
    return '|' + '|'.join(terms)


def export_detail(row):
    fields = list(zip(DETAIL_LABELS, detail_values(row), strict=True))
    price, date, pending, overseas, snapshot, end, source = review_fields(row)
    fields.extend([('皮肤系列', '、'.join(s.strip() for s in row['review']['series'])),
                   ('价格依据', price), ('价格资料', source), ('日期依据', date),
                   ('海外参考日期', overseas if date != '海外参考' else ''),
                   ('道聚城商品核对日', snapshot), ('限时展示至', end),
                   ('待核实', pending)])
    return '\r\n'.join(k + '\t' + v for k, v in fields if v)


def detail_values(row):
    values = catalog_values(row)
    code = row['officialRarity']['code']
    rarity = RARITY_LABELS[code] if code else '未收录稀有度'
    return values[:4] + [rarity] + values[4:] + [mythic_exchange(row)]

def champion_titles(rows):
    """Recover the Chinese title already present in the normalized search key.

    Older keys with a custom prefix are skipped. Publish a caption only if
    every standard key for this champion agrees, independent of row order.
    """
    titles = {}
    for row in rows:
        code, skin, champion = row['values'][:3]
        group = titles.setdefault(int(code) // 1000, set())
        prefix = re.sub(r'[\s/\\:：\-_·]', '', code + skin + champion).lower()
        key = row['search']
        if key.startswith(prefix):
            match = re.match(r'[\u4e00-\u9fff]+(?=[a-z])', key[len(prefix):])
            if match:
                group.add(match.group())
    return {key: next(iter(values)) for key, values in titles.items() if len(values) == 1}


def focus_table(rows):
    """Keep hand-set points attached to IDs even after reordering the catalog."""
    points = json.loads((ROOT / 'data/art-focus.json').read_text(encoding='utf8'))
    keys = [row['values'][0] for row in rows]
    if set(keys) != set(points):
        raise ValueError(f'Check artwork locations for skin IDs {sorted(set(keys) ^ set(points))}')
    yield 'typedef struct { unsigned char x,y,emphasis; } SplashPoint;'
    yield 'static inline SplashPoint skinFocus(int index) {'
    yield ' static const SplashPoint focus[SKIN_COUNT] = {'
    for key in keys:
        xy = points[key]
        if not (isinstance(xy, list) and len(xy) in (2, 3) and
                all(type(p) is int and 0 <= p <= 100 for p in xy[:2]) and
                (len(xy) == 2 or type(xy[2]) is int and 100 <= xy[2] <= 200)):
            raise ValueError(f'Check x, y and optional zoom percentages for skin {key}')
        zoom = xy[2] if len(xy) == 3 else 100
        yield f'  {{{xy[0]},{xy[1]},{zoom}}},'
    yield ' };'
    yield ' if((unsigned)index>=SKIN_COUNT) return (SplashPoint){50,39,100};'
    yield ' return focus[index];'
    yield '}'


def catalog_record(row):
    """The in-memory search fields for both portable and installed builds."""
    values = catalog_values(row)
    search = re.sub(r't[0-5]$', '', row['search']) + values[3].lower()
    if mythic_exchange(row):
        search += '|神话商城兑换神话商店神话精粹神话精萃'
        if values[0] in CN_PRICES:
            search += '|' + mythic_exchange(row)
    return values + [search + review_terms(row), export_detail(row), row['source']]


def series_record(name):
    return [name.strip(), line_key(name), '#' + ''.join(name.split())]


def generate():
    rows = json.loads((ROOT / 'data/skins.json').read_text(encoding='utf-8'))
    assert len(rows) == len({r['values'][0] for r in rows}) == 1977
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
    snapshots = {r['shopSnapshot']['date'] for r in rows if r['currentShopMatched']}
    if len(snapshots) != 1:
        raise ValueError('A single shop snapshot is required')
    lines.append('#define STORE_SNAPSHOT_DAY ' + lit(next(iter(snapshots))))
    series = line_table(rows)
    lines.append('static const SkinLine skinLines[] = {')
    for name in series:
        lines.append(' {' + ','.join(map(lit, series_record(name))) + '},')
    lines.extend(['};', f'enum {{ SKIN_LINE_COUNT = {len(series)} }};'])
    lines.append('static Skin skins[] = {')
    for i, row in enumerate(rows):
        record = catalog_record(row)
        line_entries = ['skinLines+' + str(series[name]) for name in row['review']['series']]
        if len(line_entries) > 2:
            raise ValueError('More than two memberships: ' + record[0])
        refs = ','.join((line_entries + ['NULL', 'NULL'])[:2])
        review = '{' + ','.join(map(lit, review_fields(row))) + ',{' + refs + '}}'
        fields = ','.join(map(lit, record))
        lines.append('{' + fields + ',info_' + str(i) + ',' + review + '},')
    lines.extend(['};', f'enum {{ SKIN_COUNT = {len(rows)} }};'])
    lines.extend(focus_table(rows))
    lines.append('static inline const wchar_t *championTitle(unsigned heroId) {')
    lines.append(' switch(heroId) {')
    for key, title in sorted(champion_titles(rows).items()):
        lines.append(f' case {key}: return {lit(title)};')
    lines.extend([' default: return L"";', ' }', '}'])
    (ROOT / 'skins_data.h').write_text('\n'.join(lines) + '\n', encoding='utf-8')
    return rows

if __name__ == '__main__':
    generate()
    print('Generated skins_data.h')
