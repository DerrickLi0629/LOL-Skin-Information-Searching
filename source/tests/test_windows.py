"""Exercise the Windows app on a non-interactive, private desktop.

The test never switches the active desktop and never uses an existing profile.

python tests/test_windows.py
python tests/test_windows.py --frames  # Pillow with ImageGrab.grab(window=...) support
"""
import argparse
from contextlib import contextmanager
import ctypes as ct
from ctypes import wintypes as wt
import json
import math
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import time
import sys

import gui_desktop

if __name__ == "__main__" and not gui_desktop.current_name().startswith("SkinUiTest-"):
    raise SystemExit(gui_desktop.run([str(Path(__file__).resolve()), *sys.argv[1:]]))

ROOT = Path(__file__).resolve().parents[1]
EXE = ROOT.parent / "Portable" / "LOL-Skin-Information-Searching_v1.2.exe"
USER = ct.windll.user32
USER.SetProcessDpiAwarenessContext(ct.c_void_p(-4))
send = USER.SendMessageW
send.restype = ct.c_ssize_t
send.argtypes = [wt.HWND, wt.UINT, wt.WPARAM, wt.LPARAM]
WM_COMMAND, WM_KEYDOWN = 0x111, 0x100
MOVE, DOWN, UP = 0x200, 0x201, 0x202
LVM_COUNT, LVM_WIDTH = 0x1004, 0x101D
VISIBLE = USER.IsWindowVisible


def wait_until(predicate, label, timeout=6):
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        value = predicate()
        if value:
            return value
        time.sleep(0.025)
    raise AssertionError("Timed out waiting for " + label)


def find_window(pid, cls):
    h = 0
    while h := USER.FindWindowExW(0, h, cls, None):
        owner = wt.DWORD()
        USER.GetWindowThreadProcessId(h, ct.byref(owner))
        if pid == owner.value and VISIBLE(h):
            return h
    return None


def point(x, y):
    return (x & 0xFFFF) | ((y & 0xFFFF) << 16)


def rect(h):
    result = wt.RECT()
    assert USER.GetWindowRect(h, ct.byref(result))
    return result.left, result.top, result.right, result.bottom


def text(h):
    buf = ct.create_unicode_buffer(1024)
    send(h, 0xD, len(buf), ct.addressof(buf))
    return buf.value


def make_profile(root, with_collection=True):
    base = root / "LOL-Skin-Information-Searching"
    base.mkdir()
    (base / "settings.ini").write_text(
        "[Updates]\nRepository=\n[Interface]\nDarkMode=1\nListShare=560\n", encoding="ascii")
    if not with_collection:
        return
    rows = json.loads((ROOT / "data/skins.json").read_bytes())
    ids = sorted({int(row["values"][0]) for row in rows[::3]} | {267069, 83059})
    header = struct.pack("<128s256sQI", b"demo", "演示收藏".encode("utf-16le"),
                         int((time.time() + 11644473600) * 10**7), len(ids))
    (base / "demo.skins-v1").write_bytes(header + struct.pack(f"<{len(ids)}I", *ids))


class App:
    def __init__(self, process):
        self.process = process
        self.window = wait_until(
            lambda: find_window(process.pid, "LoLSkinQueryOfflineV1"), "app window", 12)
        assert text(self.window).endswith(" v1.2"), text(self.window)
        self.query = USER.GetDlgItem(self.window, 101)
        self.list = USER.GetDlgItem(self.window, 102)
        self.gallery = USER.GetDlgItem(self.window, 152)
        self.detail = USER.FindWindowExW(self.window, 0, "LoLSkinDetailsTable", None)
        self.divider = USER.FindWindowExW(self.window, 0, "LoLSkinPaneDivider", None)
        self.leaders = [USER.GetDlgItem(self.detail, 130 + i) for i in range(3)]
        self.cards = [USER.GetDlgItem(self.detail, 140 + i) for i in range(4)]
        assert all([self.query, self.list, self.gallery, self.detail, self.divider, *self.cards, *self.leaders])
        self.scale = USER.GetDpiForWindow(self.window) / 96
        self.resize(1414, 894)

    def px(self, n):
        return round(n * self.scale)

    def resize(self, width, height):
        assert USER.SetWindowPos(self.window, 0, 16, 16, self.px(width), self.px(height), 0x14)
        time.sleep(0.1)

    def command(self, command):
        send(self.window, WM_COMMAND, command, 0)

    def count(self):
        return send(self.list, LVM_COUNT, 0, 0)

    def click_row(self, index):
        pos = point(self.px(78), self.px(56 + index * 41))
        USER.PostMessageW(self.list, DOWN, 1, pos)
        USER.PostMessageW(self.list, UP, 0, pos)

    def search(self, query, count):
        buf = ct.create_unicode_buffer(query)
        send(self.query, 0xC, 0, ct.addressof(buf))
        wait_until(lambda: self.count() == count, f"{query!r} row count {count}")

    def page(self, label):
        page = wait_until(lambda: USER.GetDlgItem(self.window, 300), label)
        wait_until(lambda: VISIBLE(page), label + " visible")
        assert USER.GetParent(page) == self.window
        assert not find_window(self.process.pid, "#32770"), "unexpected external dialog"
        return page

    def check_review(self):
        def control(id_):
            return USER.GetDlgItem(self.window, id_)

        def press(id_):
            button = control(id_)
            assert VISIBLE(button) and USER.IsWindowEnabled(button), id_
            send(button, 0xF5, 0, 0)

        def detail(id_):
            self.search(str(id_), 2)
            wait_until(lambda: f"皮肤ID\t{id_}\r\n" in text(self.detail), f"detail {id_}")

        def shown(index, n):
            assert text(control(index)).endswith(f"，{n} 款"), (index, text(control(index)))

        wait_until(lambda: self.count() == 173, "unfiltered directory")
        press(117)
        for i, n in enumerate([1977, 762, 4, 226, 1750, 275, 842]):
            shown(260 + i, n)
        press(262)
        assert self.count() == 8 and "限时展示" in text(control(117))
        shown(200, 4)
        shown(204, 3)
        shown(205, 1)
        shown(211, 2)
        press(211)
        assert self.count() == 4
        shown(200, 2)
        press(205)
        assert self.count() == 0
        shown(210, 1)
        shown(211, 0)
        shown(212, 1)
        press(220)
        assert self.count() == 173
        press(266)
        shown(200, 842)
        self.command(111)
        shown(200, 661)
        self.command(110)
        shown(200, 842)
        if not VISIBLE(control(220)):
            press(117)
        press(220)
        press(117)

        first, second, note = [USER.GetDlgItem(self.detail, i) for i in (250, 251, 252)]
        detail(1008)
        assert "精粹折算" in text(self.detail) and "国服奖池" in text(note)
        assert VISIBLE(first) and not VISIBLE(second)
        send(note, 0xF5, 0, 0)
        assert "收起" in text(note)
        send(self.detail, 0x115, 7, 0)
        self.resize(986, 621)
        self.resize(1414, 894)
        assert "收起" in text(note)
        send(note, 0xF5, 0, 0)
        assert "待核实" in text(note)
        detail(37046)
        table = text(self.detail)
        assert "价格与兑换\t125神话精萃" in table and "150 神话精萃" in table and "2026-09-24" in table
        detail(86043)
        assert not VISIBLE(first) and not VISIBLE(second) and VISIBLE(note)
        detail(56007)
        assert VISIBLE(first) and VISIBLE(second)
        assert {"查看「永恒之森」系列", "查看「魔女」系列"} == {text(first), text(second)}
        for b in (first, second):
            name = text(b).split("「")[1].split("」")[0]
            send(b, 0xF5, 0, 0)
            assert text(self.query) == "#" + name and self.count() > 2
            detail(56007)
        self.command(103)
        print("PASS source filters, cross-counts, reset, separate tabs, evidence, reruns and dual membership")

    def check_line_index(self, with_collection):
        self.resize(1414, 894)
        self.command(249)
        page = self.page("系列图鉴")

        def button(i):
            return USER.GetDlgItem(page, i)

        def press(i):
            h = button(i)
            assert VISIBLE(h) and USER.IsWindowEnabled(h), i
            send(h, 0xF5, 0, 0)

        def search(value, summary):
            buf = ct.create_unicode_buffer(value)
            send(button(500), 0xC, 0, ct.addressof(buf))
            wait_until(lambda: summary in text(page), "series " + value + " / " + text(page))

        assert "225 个系列，1971 款皮肤" in text(page)
        assert "另有 6 款暂无系列" in text(page)
        assert bool(VISIBLE(button(502))) == with_collection
        opening = text(button(510))
        assert "冬季仙境" in opening and "16 款" in opening
        press(507)
        assert "第 2 /" in text(page)
        send(page, WM_KEYDOWN, 33, 0)
        assert text(button(510)) == opening
        self.resize(640, 580)
        l, t, r, b = rect(page)
        pos = point((r-l)//2, b-t-self.px(13))
        send(page, MOVE, 0, pos)
        send(page, DOWN, 1, pos)
        send(page, UP, 0, pos)
        assert "第 1 /" not in text(page)
        for i in (504, 505, 503):
            press(i)
            assert "第 1 /" in text(page)
        assert text(button(510)) == opening
        self.resize(1414, 894)
        # The series page must not replace the cards on every IME edit.
        entry = button(500)
        send(entry, 0x10D, 0, 0)
        search("娜美", "225 个系列，1971 款皮肤")
        assert text(button(510)) == opening
        send(entry, 0x10E, 0, 0)
        wait_until(lambda: "14 个系列，15 款皮肤" in text(page), "committed IME query")
        search("86043", "0 个系列，0 款皮肤，第 0 / 0 页")
        assert not VISIBLE(button(510))
        search("56007", "2 个系列，1 款皮肤")
        assert VISIBLE(button(511)) and not VISIBLE(button(512))
        search("＃Ｋ／ＤＡ", "1 个系列，25 款皮肤")
        assert text(button(510)).startswith("K/DA，")
        press(501)
        assert not text(button(500)) and not VISIBLE(button(501))
        if with_collection:
            press(502)
            assert "已开启" in text(button(502))
            press(502)
            assert "已关闭" in text(button(502))
        search("２６７０６９", "1 个系列，1 款皮肤")
        assert text(button(510)) == opening
        press(510)
        wait_until(lambda: not USER.IsWindow(page), "series result")
        assert text(self.query) == "#冬季仙境" and self.count() == 32
        assert "皮肤ID\t267069\r\n" in text(self.detail)
        assert "国服上线" in text(self.detail) and "2026-12-31 23:59" in text(self.detail)
        self.command(249)
        page = self.page("restore series search")
        assert text(button(500)) == "２６７０６９"
        send(page, WM_KEYDOWN, 27, 0)
        wait_until(lambda: not USER.IsWindow(page), "return to series results")
        assert text(self.query) == "#冬季仙境" and "虎鲸姬" in text(self.detail)
        print("PASS series search, paging, sorting, progress bar, cover, selection, Escape, profile =", with_collection)

    def check_back_clicks(self):
        def click(h, double=False, drag=False):
            assert h and VISIBLE(h) and USER.IsWindowEnabled(h), (h, text(h))
            l, t, r, b = rect(h)
            pos = point((r-l)//2, (b-t)//2)
            send(h, 0x203 if double else DOWN, 1, pos)
            if drag:
                pos = point(-10, -10)
                send(h, MOVE, 1, pos)
            send(h, UP, 0, pos)

        def button(control):
            return USER.GetDlgItem(self.window, control)

        def back(page=None):
            h = USER.GetDlgItem(page, 350) if page else button(158)
            assert rect(h) == origin, (rect(h), origin)
            click(h)

        self.resize(1420, 930)
        origin = rect(button(158))
        assert origin[2]-origin[0] == origin[3]-origin[1] == self.px(44)
        assert not USER.IsWindowEnabled(button(158))
        click(button(111))
        assert text(button(158)) == "返回皮肤图鉴"
        back()
        assert not USER.IsWindowEnabled(button(158))
        # A tab can restore a hero that was selected before the switch.
        # Back must undo the switch before going up one level in that tab.
        self.click_row(0)
        wait_until(lambda: self.count() == 192, "open first hero for history")
        wait_until(lambda: "安妮" in text(self.detail), "first hero")
        hero = text(self.detail)
        click(button(111))
        self.search("267069", 2)
        wait_until(lambda: "267069" in text(self.detail), "owned skin")
        owned = text(self.detail)
        click(button(110))
        assert text(self.detail) == hero and text(button(158)) == "返回我的皮肤"
        back()
        assert text(self.query) == "267069" and text(self.detail) == owned
        back()
        assert text(self.detail) == hero and text(button(158)) == "返回图鉴概览"
        back()
        assert not USER.IsWindowEnabled(button(158))
        self.search("267069", 2)
        wait_until(lambda: "267069" in text(self.detail), "original skin")
        before = (text(self.query), text(self.detail), self.count())
        click(button(249))
        page = self.page("open series via mouse")

        def series(i):
            return USER.GetDlgItem(page, i)

        def wheel(delta, expected):
            send(page, 0x20A, point(0, delta), 0)
            assert f"第 {expected} /" in text(page), (delta, text(page))

        click(series(502))  # switch to the owned shelf from the full catalog
        click(series(505))  # sort by name
        time.sleep(.35)
        for step, expected in enumerate((2, 3, 4)):
            click(series(507), double=step == 1)
            assert f"第 {expected} /" in text(page), text(page)
        click(series(506), double=True, drag=True)
        assert "第 4 /" in text(page)
        for step, expected in enumerate((3, 2, 1)):
            click(series(506), double=step == 1)
            assert f"第 {expected} /" in text(page), text(page)
        wheel(-40, 1)
        wheel(-40, 1)
        wheel(-40, 2)
        wheel(-360, 5)
        wheel(120, 4)
        for i in range(3):
            wheel(120, 3)
            wheel(-120, 4)
        time.sleep(.7)
        title = text(page)
        target = text(series(511))
        assert "已开启" in text(series(502))
        click(series(511))
        wait_until(lambda: not USER.IsWindow(page), "chosen series")
        assert text(button(158)) == "返回系列图鉴"
        assert text(self.query) == "#" + "".join(target.split("，")[0].split())
        result = (text(self.query), text(self.detail), self.count())
        click(button(126))
        art = self.page("artwork via mouse")
        assert "原画预览" in text(art)
        click(USER.GetDlgItem(art, 356))
        art_back = USER.GetDlgItem(art, 350)
        wait_until(lambda: not VISIBLE(art_back), "hide artwork toolbar")
        send(art, MOVE, 0, point(self.px(32), self.px(32)))
        wait_until(lambda: VISIBLE(art_back) and rect(art_back) == origin, "mouse reveals back button")
        back(art)
        wait_until(lambda: not USER.IsWindow(art), "back from art")
        assert result == (text(self.query), text(self.detail), self.count())
        back()
        page = self.page("back to previous series and sort")
        assert title == text(page) and text(series(511)) == target
        assert "已开启" in text(series(502))
        back(page)
        wait_until(lambda: not USER.IsWindow(page), "back from series")
        assert before == (text(self.query), text(self.detail), self.count())
        print("PASS fixed back button, double clicks, wheel fractions, rapid turns, art, series bookmark and original search")

    def check_secondary_pages(self):
        for command, title in ((106, "键盘快捷键"), (107, "更新设置")):
            self.command(command)
            page = self.page(title)
            assert title in text(page)
            self.resize(640, 580)
            if command == 106:
                USER.PostMessageW(page, WM_KEYDOWN, 0x70, 1 << 30)
                time.sleep(0.08)
                assert USER.IsWindow(page), "held F1 closed help"
            if command == 107:
                entry = USER.GetDlgItem(page, 301)
                save = USER.GetDlgItem(page, 302)

                def set_entry(value):
                    field = ct.create_unicode_buffer(value)
                    send(entry, 0xC, 0, ct.addressof(field))
                    assert text(entry) == value

                assert text(entry) == "" and not USER.IsWindowEnabled(save)
                for value in ("invalid path", "https://github.com/", "/"):
                    set_entry(value)
                    assert not USER.IsWindowEnabled(save)
                    send(save, 0xF5, 0, 0)
                    assert text(entry) == value
                # Only the disposable, explicitly offline test profile is modified.
                set_entry(" https://github.com/Example/demo.git/ ")
                if USER.GetDlgItem(page, 306):  # installed edition
                    local = USER.GetDlgItem(page, 306)
                    check = USER.GetDlgItem(page, 310)
                    back = USER.GetDlgItem(page, 350)
                    send(local, 0xF5, 0, 0)
                    assert not VISIBLE(entry) and not VISIBLE(save)
                    assert all(VISIBLE(USER.GetDlgItem(page, i)) for i in range(305, 311))
                    for w, h in [(620, 420), (640, 580), (1414, 894)]:
                        self.resize(w, h)
                        rects = [rect(USER.GetDlgItem(page, i)) for i in (350, *range(305, 311))]
                        for index, (l, t, r, b) in enumerate(rects):
                            assert l < r and t < b
                            assert all(r <= x or right <= l or b <= y or bottom <= t
                                       for x, y, right, bottom in rects[index+1:])
                    send(check, 0xF5, 0, 0)
                    wait_until(lambda: "均通过校验" in text(page), "offline resource verification", 15)
                    assert USER.IsWindowEnabled(check) and text(check) == "重新检查"
                    send(check, 0xF5, 0, 0)
                    send(back, 0xF5, 0, 0)
                    assert VISIBLE(entry) and not VISIBLE(check)
                    assert text(entry) == " https://github.com/Example/demo.git/ "
                    self.resize(640, 580)
                    print("PASS local file pane, verification, compact controls and unsaved settings")
                assert text(save) == "保存并检查" and USER.IsWindowEnabled(save)
                USER.PostMessageW(entry, WM_KEYDOWN, 13, 0)
                wait_until(lambda: text(entry) == "Example/demo", "save repository with Enter")
                assert text(save) == "立即检查"
                set_entry("/")
                assert not USER.IsWindowEnabled(save)
                set_entry(" ")
                assert text(save) == "暂停检查" and USER.IsWindowEnabled(save)
                send(save, 0xF5, 0, 0)
                assert text(entry) == "" and not USER.IsWindowEnabled(save)
                assert not find_window(self.process.pid, "#32770")
            USER.PostMessageW(page, WM_KEYDOWN, 27, 0)
            wait_until(lambda: not USER.IsWindow(page), "return from " + title)
            self.resize(1414, 894)
        print("PASS in-window shortcuts, draft validation, save/pause, resize, Escape")

    def check_catalog(self):
        wait_until(lambda: self.count() == 173, "hero directory")
        self.click_row(0)
        wait_until(lambda: self.count() == 192, "expanded Annie")
        time.sleep(0.32)
        first = text(self.cards[0])
        assert first and "安妮" in first
        forward = USER.GetDlgItem(self.detail, 145)
        back = USER.GetDlgItem(self.detail, 144)
        assert VISIBLE(forward) and VISIBLE(back)
        send(back, 0xF5, 0, 0)
        wait_until(lambda: text(self.cards[0]) != first, "last page")
        assert not VISIBLE(self.cards[3])
        send(forward, 0xF5, 0, 0)
        wait_until(lambda: text(self.cards[0]) == first, "first page")
        self.click_row(0)
        wait_until(lambda: self.count() == 173, "collapsed Annie")
        send(self.cards[0], 0xF5, 0, 0)
        wait_until(lambda: self.count() == 192 and first in text(self.detail),
                   "open skin from a collapsed hero")
        self.command(103)
        for card in self.cards:
            wait_until(lambda: VISIBLE(card), "patch card")
            name = text(card)
            assert name
            send(card, 0xF5, 0, 0)  # BM_CLICK
            wait_until(lambda: name in text(self.detail), name)
            assert text(self.query) == "26.24" and self.count() == 8
            self.command(103)
        self.search("26.24", 8)
        selected = text(self.detail)
        USER.PostMessageW(self.window, WM_COMMAND, 128, 0)
        preview = self.page("art preview")
        try:
            first_title = text(preview)
            assert "1 / 4" in first_title
            previous = USER.GetDlgItem(preview, 351)
            next_button = USER.GetDlgItem(preview, 352)
            assert previous and next_button
            info = USER.GetDlgItem(preview, 357)
            strip = USER.GetDlgItem(preview, 360)
            placement = rect(strip)
            assert info and VISIBLE(info) and "展开" in text(info)
            USER.PostMessageW(preview, WM_KEYDOWN, ord("I"), 0)
            wait_until(lambda: "收起" in text(info), "toggle viewer facts")
            USER.PostMessageW(preview, WM_KEYDOWN, ord("I"), 1 << 30)
            time.sleep(0.27)
            assert "8900点券" in text(info) and rect(strip) == placement
            USER.PostMessageW(previous, WM_KEYDOWN, 37, 0)
            wait_until(lambda: "4 / 4" in text(preview), "Left wrapping to last picture")
            send(next_button, 0xF5, 0, 0)
            wait_until(lambda: text(preview) == first_title, "Next wrapping to first picture")
            send(USER.GetDlgItem(preview, 363), 0xF5, 0, 0)
            wait_until(lambda: "4 / 4" in text(preview), "jump to fourth thumbnail")
            send(USER.GetDlgItem(preview, 361), 0xF5, 0, 0)
            wait_until(lambda: "发放日待核实" in text(info), "Riven reward timing")
            assert "排位奖励" in text(info) and rect(strip) == placement
            USER.PostMessageW(preview, WM_KEYDOWN, ord("F"), 0)
            wait_until(lambda: not VISIBLE(info), "pure art hides the facts")
            USER.PostMessageW(preview, WM_KEYDOWN, ord("F"), 0)
            wait_until(lambda: VISIBLE(info) and rect(strip) == placement, "restore the filmstrip")
            assert "发放日待核实" in text(info)
            send(info, 0xF5, 0, 0)
            assert "展开" in text(info)
            time.sleep(0.24)
            fit = USER.GetDlgItem(preview, 354)
            send(USER.GetDlgItem(preview, 355), 0xF5, 0, 0)
            assert text(fit) == "125%"
            send(preview, DOWN, 1, point(580, 500))
            send(preview, MOVE, 1, point(340, 460))
            send(preview, UP, 0, point(340, 460))
            USER.PostMessageW(preview, WM_KEYDOWN, ord("0"), 0)
            wait_until(lambda: text(fit) == "100%", "fit image")
            assert text(self.detail) == selected and text(self.query) == "26.24"
        finally:
            USER.PostMessageW(preview, 0x10, 0, 0)
            wait_until(lambda: not USER.IsWindow(preview), "gallery closed")
        assert text(self.detail) == selected
        self.search("冰雪节 2026", 6)
        self.search("267069", 2)
        assert "虎鲸姬" in text(self.detail) and "8900点券" in text(self.detail)
        self.resize(966, 600)
        send(self.detail, WM_KEYDOWN, 35, 0)  # End
        wait_until(lambda: USER.GetScrollPos(self.detail, 1) > 0, "scrolled notes")
        time.sleep(0.3)
        previous = USER.GetScrollPos(self.detail, 1)
        self.command(126)
        dialog = self.page("art viewer")
        try:
            assert "虎鲸姬" in text(dialog)
            USER.PostMessageW(dialog, WM_KEYDOWN, 27, 0)
            wait_until(lambda: not USER.IsWindow(dialog), "Escape")
        finally:
            if USER.IsWindow(dialog):
                USER.PostMessageW(dialog, 0x10, 0, 0)
        assert previous == USER.GetScrollPos(self.detail, 1)
        send(self.detail, WM_KEYDOWN, 36, 0)
        wait_until(lambda: USER.GetScrollPos(self.detail, 1) == 0, "Home")
        self.resize(1414, 894)
        self.command(103)
        self.command(117)
        self.command(204)
        self.command(212)
        assert "未拥有" in text(USER.GetDlgItem(self.window, 117))
        self.command(129)  # direct patch shortcut clears conflicting catalog filters
        assert text(self.query) == "26.24" and self.count() == 8
        assert "虎鲸姬" in text(self.detail)
        self.command(103)
        self.command(220)
        self.command(117)
        self.resize(648, 600)
        assert not VISIBLE(self.divider)
        self.command(119)
        assert VISIBLE(self.detail) and not VISIBLE(self.list)
        self.command(120)
        assert VISIBLE(self.list) and not VISIBLE(self.detail)
        self.resize(1414, 894)
        print("PASS hero groups, 4 patch cards, search, preview, filters, compact view")

    def check_art_tools(self):
        self.search("26.24", 8)
        before = text(self.query), text(self.detail), USER.GetScrollPos(self.detail, 1)
        self.command(128)
        page = self.page("art tools")
        mode, fit, thumb = (USER.GetDlgItem(page, i) for i in (356, 354, 360))
        assert all(VISIBLE(h) for h in (mode, fit, thumb))

        def key(code):
            send(page, WM_KEYDOWN, code, 0)

        key(35)
        assert "4 / 4" in text(page)
        key(36)
        assert "1 / 4" in text(page)
        key(33)
        assert "4 / 4" in text(page)
        key(34)
        assert "1 / 4" in text(page)
        for _ in range(4):
            key(0x6B)  # numeric keypad +
        assert text(fit) == "200%"
        time.sleep(.28)
        key(ord("M"))
        time.sleep(.19)
        # In the thumbnail, a click moves the viewport and retains zoom.
        # A click on the main image would have reset zoom to 100%.
        bounds = wt.RECT()
        assert USER.GetClientRect(page, ct.byref(bounds))
        pos = point(bounds.right - self.px(53), bounds.bottom - self.px(112))
        send(page, DOWN, 1, pos)
        send(page, UP, 0, pos)
        assert text(fit) == "200%"
        send(page, DOWN, 1, pos)
        send(page, MOVE, 1, point(self.px(32), self.px(36)))
        send(page, 0x1F, 0, 0)  # WM_CANCELMODE must release the inset
        send(mode, 0xF5, 0, 0)
        # The main toolbar and the thumbnail strip finish in two layout batches.
        # Observe both before sending the key to reverse this transition.
        wait_until(lambda: not any(VISIBLE(h) for h in (mode, fit, thumb)), "pure art")
        assert VISIBLE(page)
        assert text(fit) == "200%"
        key(9)  # Tab restores the controls
        wait_until(lambda: all(VISIBLE(h) for h in (mode, fit, thumb)), "restored toolbar")
        time.sleep(.28)
        assert text(fit) == "200%"
        key(0x60)  # numeric keypad 0
        assert text(fit) == "100%"
        key(ord("F"))
        wait_until(lambda: not any(VISIBLE(h) for h in (mode, fit, thumb)), "pure art via F")
        key(39)
        assert "2 / 4" in text(page)
        key(27)
        wait_until(lambda: not USER.IsWindow(page), "Escape from pure art")
        assert before == (text(self.query), text(self.detail), USER.GetScrollPos(self.detail, 1))
        self.command(103)
        print("PASS art shortcuts, navigating the inset, capture cancellation, "
              "pure art and return to unchanged search")

    def check_related_art(self):
        def covers():
            buttons = [USER.GetDlgItem(self.window, 230 + i) for i in range(12)]
            return [h for h in buttons if VISIBLE(h)]

        def open_cover(h):
            before = text(self.query), text(self.detail), self.count()
            name = text(h).split(" · ")[-1]
            send(h, 0xF5, 0, 0)
            page = self.page("other skin artwork")
            assert "其他皮肤原画" in text(page) and name in text(page)
            send(page, WM_KEYDOWN, 35, 0)
            send(page, WM_KEYDOWN, 36, 0)
            send(page, WM_KEYDOWN, 27, 0)
            assert not USER.IsWindow(page)
            assert before == (text(self.query), text(self.detail), self.count())

        self.search("267069", 2)
        wait_until(covers, "related artwork")
        assert "虎鲸姬" in text(self.detail)
        first = text(covers()[0])
        entries = []
        for _ in range(14):
            entries.extend(text(h) for h in covers())
            self.command(243)
            if text(covers()[0]) == first:
                break
        assert len(entries) == len(set(entries)) == 14
        assert all("虎鲸姬" not in t for t in entries)
        self.command(242)
        assert text(covers()[0]) != first
        open_cover(covers()[-1])
        self.command(128)
        main_art = self.page("exact search preview")
        assert "1 / 1" in text(main_art) and "虎鲸姬" in text(main_art)
        send(main_art, WM_KEYDOWN, 27, 0)
        self.command(151)
        wait_until(covers, "other skins in gallery mode")
        assert "1 / 1" in text(self.gallery)
        open_cover(covers()[0])
        self.command(150)
        self.command(117)
        self.command(204)
        self.command(211)
        wait_until(covers, "other owned T3 skins")
        open_cover(covers()[0])
        self.command(212)
        assert self.count() == 0 and not covers()
        self.command(220)
        self.command(117)
        self.resize(648, 600)
        wait_until(covers, "compact artwork")
        open_cover(covers()[0])
        self.command(119)
        assert not covers() and VISIBLE(self.detail)
        self.command(120)
        self.resize(1414, 894)
        self.search("26.24", 8)
        assert not covers()
        self.command(103)
        print("PASS separate same-hero artwork, exact result unchanged, "
              "ownership and tier filters, compact and full results")

    def check_page_restore(self):
        self.resize(950, 600)
        send(self.detail, WM_KEYDOWN, 35, 0)  # End
        wait_until(lambda: USER.GetScrollPos(self.detail, 1) > 0, "scrolled overview")
        time.sleep(0.3)
        previous = USER.GetScrollPos(self.detail, 1)
        self.command(111)
        self.search("267069", 2)  # the fixture owns Nami
        self.command(127)  # results overview
        summary = text(self.detail)
        assert "当前结果" in summary
        self.command(110)
        assert USER.GetScrollPos(self.detail, 1) == previous
        self.command(111)
        assert text(self.detail) == summary
        self.command(103)
        self.command(110)
        self.resize(1414, 894)
        print("PASS overview scroll and explicit query overview survive tab changes")

    def check_overview_return(self):
        link = USER.GetDlgItem(self.window, 157)
        self.command(103)
        assert not VISIBLE(link)
        send(self.cards[1], 0xF5, 0, 0)
        assert "图鉴概览" in text(link) and VISIBLE(link)
        send(link, 0xF5, 0, 0)
        assert not text(self.query) and not VISIBLE(link)
        self.click_row(0)
        wait_until(lambda: self.count() == 192, "open first hero")
        time.sleep(0.32)
        send(USER.GetDlgItem(self.detail, 144), 0xF5, 0, 0)
        last_page = [text(h) for h in self.cards if VISIBLE(h)]
        assert len(last_page) == 3
        send(self.cards[1], 0xF5, 0, 0)
        assert last_page[1] in text(self.detail)
        assert "英雄概览" in text(link)
        send(link, 0xF5, 0, 0)
        assert [text(h) for h in self.cards if VISIBLE(h)] == last_page
        assert "图鉴概览" in text(link)
        USER.PostMessageW(self.detail, 0x104, 37, 0x20000001)  # Alt+Left
        wait_until(lambda: not VISIBLE(link), "catalog overview")
        self.search("李青", 20)
        selected = text(self.detail)
        assert "结果概览" in text(link)
        send(link, 0xF5, 0, 0)
        assert text(self.query) == "李青" and text(self.cards[0]) in selected
        assert "当前结果" in text(self.detail)
        self.command(103)
        print("PASS overview link, last page restored, Alt+Left and preserved search")

    def check_detail_steps(self):
        self.resize(1310, 1010)
        self.command(103)
        link = USER.GetDlgItem(self.window, 157)
        prev, following = [USER.GetDlgItem(self.detail, n) for n in (146, 147)]
        assert prev and following and not VISIBLE(prev) and not VISIBLE(following)
        # Follow a featured card, cycle the entire patch, then reverse
        # using the keyboard without moving focus back to the list.
        send(self.cards[0], 0xF5, 0, 0)
        initial = text(self.detail)
        assert "虎鲸姬" in initial
        seen = set()
        for _ in range(4):
            assert VISIBLE(prev) and VISIBLE(following)
            assert text(prev) != text(following)
            name = text(following).split(" · ", 1)[1]
            send(following, DOWN, 1, point(8, 8))
            send(following, UP, 0, point(8, 8))
            wait_until(lambda: name in text(self.detail), "open adjacent result")
            seen.add(text(self.detail))
            assert text(self.query) == "26.24" and "图鉴概览" in text(link)
        assert len(seen) == 4 and text(self.detail) == initial
        USER.PostMessageW(following, WM_KEYDOWN, 37, 0)
        wait_until(lambda: text(self.detail) != initial, "previous skin")
        USER.PostMessageW(following, WM_KEYDOWN, 39, 0)
        wait_until(lambda: text(self.detail) == initial, "next skin")
        send(link, 0xF5, 0, 0)
        assert not text(self.query) and not VISIBLE(prev) and not VISIBLE(following)
        self.search("娜美", 16)
        first = text(self.detail)
        for i in range(15):
            send(following, 0xF5, 0, 0)
            assert text(self.query) == "娜美" and "娜美" in text(self.detail)
            assert (text(self.detail) == first) == (i == 14)
        self.search("267069", 2)
        assert not VISIBLE(prev) and not VISIBLE(following)
        self.command(103)
        self.resize(1414, 894)
        print("PASS adjacent detail buttons, arrow keys, query boundaries and patch return")

    def check_overview_keys(self):
        self.resize(1300, 826)
        self.command(110)
        self.command(103)
        split = rect(self.divider)
        first, _, below, last = self.cards
        bars = [USER.GetDlgItem(self.detail, 170+i) for i in range(6)]

        def focused(h):
            return send(h, 0xF2, 0, 0) & 8  # BM_GETSTATE / BST_FOCUS

        def focus_card():
            # Acquire keyboard focus without opening the card.
            send(first, DOWN, 1, point(self.px(7), self.px(7)))
            send(first, 0x1F, 0, 0)  # WM_CANCELMODE
            assert focused(first)

        def move(h, key, target):
            USER.PostMessageW(h, WM_KEYDOWN, key, 0)
            wait_until(lambda: focused(target), f"overview keyboard navigation {key}")
            assert VISIBLE(target)

        focus_card()
        move(first, 40, below)
        move(below, 39, last)
        move(last, 40, bars[0])
        move(bars[0], 35, bars[-1])
        for _ in range(3):
            USER.PostMessageW(bars[-1], WM_KEYDOWN, 40, 0)
        time.sleep(0.08)
        assert focused(bars[-1]) and rect(self.divider) == split
        self.click_row(0)
        wait_until(lambda: self.count() == 192, "open Annie for keyboard navigation")
        time.sleep(0.3)
        focus_card()
        start = text(first)
        move(first, 35, below)
        assert not VISIBLE(last) and text(first) != start
        move(below, 36, first)
        assert VISIBLE(last) and text(first) == start
        USER.PostMessageW(first, WM_KEYDOWN, 34, 0)
        wait_until(lambda: text(first) != start, "next overview page")
        USER.PostMessageW(first, WM_KEYDOWN, 33, 0)
        wait_until(lambda: text(first) == start, "previous overview page")
        assert focused(first) and rect(self.divider) == split
        self.command(103)
        self.resize(1414, 894)
        print("PASS overview arrows, quality bar boundaries, Home/End and page navigation")

    def check_chart(self):
        self.command(110)
        self.command(103)
        bars = [USER.GetDlgItem(self.detail, 170+i) for i in range(6)]
        assert all(map(VISIBLE, bars))
        assert "筛选 T0" in text(bars[0]) and "6 款" in text(bars[0])
        send(bars[0], 0xF5, 0, 0)
        assert list(map(bool, map(VISIBLE, bars))) == [True, False, False, False, False, False]
        assert "取消筛选" in text(bars[0]) and "6 款" in text(self.detail)
        send(bars[0], 0xF5, 0, 0)
        assert all(map(VISIBLE, bars)) and self.count() == 173
        self.click_row(0)
        wait_until(lambda: self.count() == 192, "hero chart")
        time.sleep(0.32)
        initial = text(self.detail)
        assert "安妮" in initial
        send(bars[3], 0xF5, 0, 0)
        assert "安妮" in text(self.detail) and "10 款" in text(self.detail)
        assert "T3" in text(USER.GetDlgItem(self.window, 117))
        send(bars[3], 0xF5, 0, 0)
        assert initial == text(self.detail)
        self.command(103)
        print("PASS interactive quality bars, clear tier and preserve hero overview")

    def check_series(self):
        self.command(110)
        self.command(103)
        self.resize(1440, 1070)
        actions = [USER.GetDlgItem(self.detail, i) for i in range(180, 188)]
        more = USER.GetDlgItem(self.detail, 188)
        assert all(actions) and VISIBLE(actions[0]) and VISIBLE(more)
        assert "灵魂莲华" in text(actions[0]) and "35 款" in text(actions[0])
        assert not USER.GetWindowLongW(self.detail, -16) & 0x00200000
        assert rect(self.cards[0])[2] > rect(self.cards[1])[2]
        seen = set()
        for _ in range(12):
            shown = [text(h) for h in actions if VISIBLE(h)]
            assert shown and len(set(shown)) == len(shown)
            seen.update(shown)
            send(more, 0xF5, 0, 0)
        assert len(seen) == 12
        send(actions[0], 0xF5, 0, 0)
        assert text(self.query) == "灵魂莲华" and "35 款皮肤" in text(self.detail)
        assert not any(map(VISIBLE, actions))
        self.command(103)
        self.resize(1140, 640)
        assert not VISIBLE(more) and not any(map(VISIBLE, actions))
        self.resize(1440, 1070)
        self.command(111)
        self.command(103)
        assert VISIBLE(actions[0]) and "11 / 35 款" in text(actions[0])
        send(actions[0], 0xF5, 0, 0)
        assert text(self.query) == "灵魂莲华" and "11 款皮肤" in text(self.detail)
        self.command(103)
        self.command(110)
        self.resize(1414, 894)
        print("PASS featured banner and 12 illustrated queries, catalog and owned results")

    def check_empty_search(self):
        self.command(110)
        first = USER.GetDlgItem(self.window, 160)
        action = USER.GetDlgItem(self.window, 118)
        self.search("虎景姬", 0)
        assert text(self.query) == "虎景姬"
        assert VISIBLE(first) and "虎鲸姬" in text(first)
        send(first, 0xF5, 0, 0)
        assert text(self.query) == "虎鲸姬" and self.count() == 2
        self.search("26706888", 0)
        assert text(self.query) == "26706888"
        assert all("267069" not in text(USER.GetDlgItem(self.window, i)) for i in range(160, 163))
        self.search("26.24", 8)
        assert text(USER.GetDlgItem(self.window, 204)) == "T3，4 款"
        assert text(USER.GetDlgItem(self.window, 200)) == "全部，4 款"
        self.command(201)  # T0
        assert text(USER.GetDlgItem(self.window, 210)) == "全部，0 款"
        assert not self.count() and VISIBLE(first) and "T3" in text(first)
        assert "4 款" in text(first)
        send(first, 0xF5, 0, 0)
        assert self.count() == 8 and text(self.query) == "26.24"
        self.command(220)  # Reset filters
        self.command(211)  # Owned
        assert text(USER.GetDlgItem(self.window, 204)) == "T3，2 款"
        assert text(USER.GetDlgItem(self.window, 212)) == "未拥有，2 款"
        self.command(220)
        self.command(111)
        self.search("92073", 0)  # not owned in the test profile
        assert VISIBLE(action) and text(action) == "在图鉴中查找"
        self.command(118)
        assert text(self.query) == "92073" and "锐雯" in text(self.detail)
        self.command(103)
        self.command(111)
        self.command(103)
        self.command(110)
        print("PASS manual spelling suggestions, exact IDs, filter recovery, collection to catalog")

    def check_welcome(self):
        self.search("267069", 2)
        self.command(111)
        action = USER.GetDlgItem(self.window, 118)
        source = USER.GetDlgItem(self.window, 108)
        assert VISIBLE(action) and text(action) == "浏览图鉴"
        assert not any(map(VISIBLE, (self.query, self.list, self.detail, self.gallery)))
        self.resize(648, 600)
        self.command(115)
        self.command(112)
        assert VISIBLE(action) and VISIBLE(source)
        self.command(108)  # child process is explicitly offline
        wait_until(lambda: "重试" in text(source), "offline import retry")
        assert not find_window(self.process.pid, "#32770")
        self.command(118)
        assert VISIBLE(self.list) and text(self.query) == "267069"
        self.resize(1414, 894)
        assert "虎鲸姬" in text(self.detail)
        print("PASS first visit, offline import retry, compact layout and return to catalog")

    def check_gallery(self):
        self.command(110)
        self.command(103)
        self.command(151)
        g = self.gallery

        def exclusive(use_grid=True):
            assert bool(VISIBLE(g)) == use_grid
            assert bool(VISIBLE(self.list)) != use_grid

        def choose(key, target):
            USER.PostMessageW(g, WM_KEYDOWN, key, 0)
            wait_until(lambda: target in text(g), "gallery " + target)

        def click_first():
            pos = point(self.px(68), self.px(65))
            USER.PostMessageW(g, DOWN, 1, pos)
            USER.PostMessageW(g, UP, 0, pos)

        exclusive()
        assert "1977" in text(g)
        down, reset, up = (USER.GetDlgItem(self.window, i) for i in range(154, 157))
        assert all(VISIBLE(button) for button in (down, reset, up))
        send(down, 0xF5, 0, 0)
        assert not USER.IsWindowEnabled(down) and "紧凑" in text(reset)
        for _ in range(3):
            send(up, 0xF5, 0, 0)
        assert not USER.IsWindowEnabled(up) and "特大" in text(reset)
        send(reset, 0xF5, 0, 0)
        assert USER.IsWindowEnabled(down) and USER.IsWindowEnabled(up)
        assert "· 标准" in text(reset)
        click_first()
        wait_until(lambda: "哥特萝莉" in text(g), "first poster")
        assert "哥特萝莉" in text(self.detail)
        choose(39, "2 / 1977")  # Right
        assert "小红帽" in text(self.detail)
        USER.PostMessageW(g, WM_KEYDOWN, 13, 0)
        page = self.page("preview from gallery")
        assert "2 / 1977" in text(page)
        strip = [USER.GetDlgItem(page, 360 + i) for i in range(9)]
        strip = [h for h in strip if h and VISIBLE(h)]
        assert len(strip) >= 3
        original = [text(h) for h in strip]
        send(strip[-1], 0xF5, 0, 0)
        assert f"{len(strip)} / 1977" in text(page)
        assert [text(h) for h in strip] == original
        send(strip[1], 0xF5, 0, 0)
        assert "2 / 1977" in text(page) and [text(h) for h in strip] == original
        for _ in range(20):
            send(page, WM_KEYDOWN, 35, 0)
            assert "1977 / 1977" in text(page)
            send(page, WM_KEYDOWN, 36, 0)
        assert [text(h) for h in strip] == original
        USER.PostMessageW(page, WM_KEYDOWN, 39, 0)
        USER.PostMessageW(page, WM_KEYDOWN, 39, 0)
        wait_until(lambda: "3 / 1977" in text(page), "next gallery image")
        USER.PostMessageW(page, WM_KEYDOWN, 27, 0)
        wait_until(lambda: not USER.IsWindow(page), "return to gallery")
        assert "2 / 1977" in text(g)
        choose(35, "1977 / 1977")  # End
        wait_until(lambda: USER.GetScrollPos(g, 1) > 0, "last gallery row")
        time.sleep(0.22)
        tail = USER.GetScrollPos(g, 1)
        selected = text(self.detail)
        self.command(150)
        exclusive(False)
        assert text(self.detail) == selected and self.count() > 173
        self.command(153)  # the same command as Ctrl+G
        exclusive()
        assert "1977 / 1977" in text(g)
        self.command(111)
        exclusive(False)  # collection has an independent preference
        self.command(151)
        exclusive()
        self.command(110)
        exclusive()
        assert text(self.detail) == selected and USER.GetScrollPos(g, 1) == tail
        choose(36, "1 / 1977")
        wait_until(lambda: USER.GetScrollPos(g, 1) == 0, "gallery Home")
        # Successive Ctrl+wheel events at the same pointer position must
        # keep tracking the original card when the column count changes.
        for _ in range(8):
            send(g, 0x115, 3, 0)
        time.sleep(0.26)
        start = USER.GetScrollPos(g, 1)
        assert start > 0
        l, t, r, b = rect(g)
        here = point(l + self.px(72), (t+b)//2)
        for step in (120, 120, -120, -120):
            send(g, 0x20A, point(8, step), here)
        assert abs(USER.GetScrollPos(g, 1)-start) <= 1
        self.command(129)
        assert "虎鲸姬" in text(g) and "虎鲸姬" in text(self.detail)
        self.resize(1374, 867)
        l, t, r, b = rect(g)
        # The date and acquisition lines belong to the artwork above.
        pos = point((r-l)*3//4, (b-t)//2-self.px(24))
        send(g, DOWN, 1, pos)
        send(g, UP, 0, pos)
        wait_until(lambda: "锐雯" in text(self.detail), "select by gallery date")
        assert "2 / 4" in text(g) and not USER.GetWindowLongW(g, -16) & 0x00200000
        self.search("冰雪节 2026", 6)
        l, t, r, b = rect(g)
        pos = point((r-l)*3//4, (b-t)*3//4)
        send(g, DOWN, 1, pos)
        send(g, UP, 0, pos)
        wait_until(lambda: "3 / 3" in text(g), "select full width final result")
        assert "虎鲸姬" in text(self.detail)
        self.resize(1414, 894)
        self.search("不存在的皮肤名称", 0)
        assert not VISIBLE(g) and not VISIBLE(self.list)
        self.command(103)
        exclusive()
        self.resize(648, 600)
        click_first()
        wait_until(lambda: VISIBLE(self.detail), "compact gallery selection")
        assert not VISIBLE(g) and "哥特萝莉" in text(self.detail)
        self.command(120)
        exclusive()
        self.resize(1414, 894)
        self.command(150)
        self.command(103)
        self.command(111)
        exclusive()
        self.command(150)
        self.command(103)
        self.command(110)
        print(f"PASS gallery density, navigation, full preview, scroll to {tail}px, "
              "independent tabs, empty results, compact return")

    def check_cards(self):
        # Capture only this test window. Sample every card, including while it changes shape.
        from PIL import ImageGrab
        image = ImageGrab.grab(window=self.window)
        origin = wt.POINT()
        USER.ClientToScreen(self.window, ct.byref(origin))
        for hero in self.leaders:
            l, t, r, b = rect(hero)
            area = image.crop((l - origin.x, t - origin.y, r - origin.x, b - origin.y))
            histogram = area.convert("L").histogram()
            pixels = area.width * area.height
            assert sum(histogram[236:]) < pixels * 0.1, "white hero card"
            assert max(histogram) < pixels * 0.98, "blank hero card"

    def check_overview_width(self):
        # At 356 logical pixels an existing scrollbar would force the
        # narrower layout, even when two columns fit without the bar.
        self.command(110)
        self.command(103)
        self.resize(1400, 807)
        h = self.divider
        x, y = self.px(7), self.px(97)
        original = rect(h)[0]
        send(h, DOWN, 1, point(x, y))

        def move_to(width):
            l, _, r, _ = rect(self.detail)
            send(h, MOVE, 1, point(x + r - l - self.px(width), y))
            return (rect(self.cards[0])[1] == rect(self.cards[1])[1],
                    bool(USER.GetWindowLongW(self.detail, -16) & 0x00200000))

        assert move_to(356) == (True, False)
        assert move_to(322) == (False, True)
        assert move_to(356) == (True, False)
        send(h, 0x1F, 0, 0)
        assert rect(h)[0] == original
        self.resize(1414, 894)
        print("PASS identical overview after narrowing and widening the pane")

    def check_workspace_return(self):
        """A returning frame may show either page, but never half of each.

        Use sparse actual client pixels where the two settled states differ.
        No screen coordinates, frame-rate assumption or fixed theme colors.
        """
        from PIL import Image, ImageGrab

        def sample():
            image = ImageGrab.grab(window=self.window)
            thumb = image.resize((144, 90), Image.Resampling.NEAREST).convert("L")
            return thumb.tobytes()

        self.command(151)
        self.command(129)
        wait_until(lambda: VISIBLE(self.gallery) and "267069" in text(self.detail), "gallery result")
        time.sleep(0.5)
        total = 0
        for cmd in (128, 106, 128):
            self.command(cmd)
            page = self.page("workspace")
            time.sleep(0.36)
            before = sample()
            USER.PostMessageW(page, WM_KEYDOWN, 27, 0)
            frames = [sample() for _ in range(10)]
            wait_until(lambda: not USER.IsWindow(page), "return from workspace")
            time.sleep(0.2)
            after = sample()
            different = [i for i, (x, y) in enumerate(zip(before, after)) if abs(x - y) > 36]
            assert len(different) > 150, "page capture did not change"
            for f in frames:
                old = sum(abs(f[i] - before[i]) < 4 for i in different)
                new = sum(abs(f[i] - after[i]) < 4 for i in different)
                assert min(old, new) < len(different) * .12, (
                    f"partial workspace return, old={old}, new={new}, changed={len(different)}")
                total += 1
            assert text(self.query) == "26.24" and "267069" in text(self.detail)
        self.command(150)
        self.command(103)
        print(f"PASS intact frames returning from artwork and help, {total} samples")

    def check_divider(self, frames):
        self.command(111)
        wait_until(lambda: all(VISIBLE(h) for h in self.leaders), "collection overview")
        h = self.divider
        l, t, r, b = rect(h)
        x, y = (r - l) // 2, (b - t) // 2
        original = l + x
        send(h, DOWN, 1, point(x, y))
        send(h, MOVE, 1, point(x + self.px(90), y))
        assert rect(h)[0] != l
        send(h, WM_KEYDOWN, 27, 0)
        assert rect(h)[0] == l
        error, layouts = 0, set()
        send(h, DOWN, 1, point(x, y))
        for i in range(148):
            target = original - self.px(230 * math.sin(i * math.pi * 6 / 148))
            send(h, MOVE, 1, point(target - rect(h)[0], y))
            error = max(error, abs(rect(h)[0] + x - target))
            assert not USER.GetWindowLongW(self.list, -16) & 0x00100000, "horizontal scrollbar"
            _, top, _, bottom = rect(self.leaders[0])
            layouts.add(bottom - top < self.px(70))
            if frames:
                self.check_cards()
        # Release at a position for which there has been no mousemove.
        target = original + self.px(48)
        send(h, UP, 0, point(target - rect(h)[0], y))
        released = abs(rect(h)[0] + x - target)
        assert error <= 1 and released <= 1 and len(layouts) == 2
        assert send(self.list, LVM_WIDTH, 2, 0) > 0
        send(h, WM_KEYDOWN, 36, 0)
        assert rect(h)[0] == l
        print(f"PASS 148 moves, max error {error}px, release {released}px, "
              f"Escape, Home, both layouts, sampled cards {444 if frames else 0}")


@contextmanager
def isolated_app(exe, with_collection):
    with tempfile.TemporaryDirectory(prefix="lol-skin-ui-") as folder:
        make_profile(Path(folder), with_collection)
        process = gui_desktop.app([str(exe.resolve())],
                                  env=dict(os.environ, LOCALAPPDATA=folder, LOL_SKIN_SEARCH_OFFLINE="1"))
        try:
            yield App(process)
        finally:
            h = find_window(process.pid, "LoLSkinQueryOfflineV1")
            if h:
                USER.PostMessageW(h, 0x10, 0, 0)
            try:
                code = process.wait(8)
            except subprocess.TimeoutExpired:
                process.terminate()
                process.wait()
                raise
            assert code == 0, f"exit code {code}"


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--frames", action="store_true", help="check page transitions and dark-mode card pixels with Pillow")
    parser.add_argument("--exe", type=Path, default=EXE, help="explicit test executable")
    args = parser.parse_args()
    if not args.exe.is_file():
        raise SystemExit("Build the app first with python build.py or python build.py --mingw")
    with isolated_app(args.exe, True) as app:
        app.check_secondary_pages()
        app.check_catalog()
        app.check_art_tools()
        app.check_related_art()
        app.check_page_restore()
        app.check_chart()
        app.check_series()
        app.check_overview_return()
        app.check_detail_steps()
        app.check_overview_keys()
        app.check_empty_search()
        app.check_gallery()
        app.check_overview_width()
        if args.frames:
            app.check_workspace_return()
        app.check_divider(args.frames)
    with isolated_app(args.exe, True) as app:
        app.check_review()
        app.check_line_index(True)
    with isolated_app(args.exe, True) as app:
        app.check_back_clicks()
    with isolated_app(args.exe, False) as app:
        app.check_welcome()
        app.command(110)
        app.command(103)
        app.check_line_index(False)


if __name__ == "__main__":
    main()
