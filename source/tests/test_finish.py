"""Click every finishing combination in a disposable build on a private Windows desktop."""
import argparse
import ctypes as ct
from itertools import product
import os
from pathlib import Path
import sys
import tempfile
import time
import uuid

import gui_desktop
if __name__ == '__main__' and not gui_desktop.current_name().startswith('SkinUiTest-'):
    raise SystemExit(gui_desktop.run([str(Path(__file__).resolve()), *sys.argv[1:]]))

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from installer.package import build_setup, TITLE
from test_windows import USER, VISIBLE, rect, send, text, wait_until

BM_CLICK, BM_GETCHECK = 0x00F5, 0x00F0


def controls(parent):
    h = 0
    while h := USER.FindWindowExW(parent, h, None, None):
        if VISIBLE(h):
            cls = ct.create_unicode_buffer(96)
            USER.GetClassNameW(h, cls, len(cls))
            yield h, cls.value, text(h)
            yield from controls(h)


def wizard_control(kind, prefix):
    h = USER.FindWindowExW(0, 0, 'TWizardForm', None)
    if h and VISIBLE(h) and USER.IsWindowEnabled(h) and TITLE in text(h):
        for control, cls, caption in controls(h):
            if cls == kind and caption.replace('&', '').startswith(prefix):
                return control
    return 0


def button(name):
    def enabled():
        found = wizard_control('TNewButton', name)
        return found if found and USER.IsWindowEnabled(found) else 0
    return wait_until(enabled, 'button ' + name, 16)


def click(control):
    assert USER.IsWindowEnabled(control)
    assert USER.PostMessageW(control, BM_CLICK, 0, 0)


def selected(control):
    return bool(send(control, BM_GETCHECK, 0, 0))


def snapshot(previews, label):
    if previews:
        from PIL import ImageGrab
        time.sleep(.2)
        h = USER.FindWindowExW(0, 0, 'TWizardForm', None)
        assert h and VISIBLE(h)
        ImageGrab.grab(window=h).save(previews / (label + '.png'))


def test_finish(stage, folder, previews=None):
    name = folder / '测试 安装程序.exe'
    identity, old_id = (str(uuid.uuid4()).upper() for _ in range(2))
    qa = (folder, identity, old_id, 'SkinAtlas QA ' + uuid.uuid4().hex[:12], False)
    build_setup(stage, name, '1.2', qa=qa)
    desktop = folder / 'Desktop' / (TITLE + '.lnk')
    uninstall = folder / 'App' / 'Uninstall' / 'unins000.exe'
    log_id = 0

    def run(desktop_choice, pin, launch, mode='ok', first=False):
        nonlocal log_id
        log_id += 1
        report = folder / ('wizard-' + str(log_id) + '.log')
        args = [name, '/SP-', '/NORESTART', '/NOCLOSEAPPLICATIONS',
                '/SIMULATEPIN=' + mode, '/LOG=' + str(report)]
        previous = desktop.exists()
        proc = gui_desktop.app(args)
        try:
            if first:
                click(button('下一步'))
                click(button('上一步'))
                click(button('下一步'))
                click(button('安装'))
            else:
                click(button('修复'))
            finish = button('完成')
            wait_until(lambda: wizard_control('TNewCheckBox', '立即打开'), 'finish options')
            labels = ['在桌面', '已固定' if mode == 'already' else '固定到', '立即打开']
            boxes = [wait_until(lambda: wizard_control('TNewCheckBox', label), label) for label in labels]
            send(finish, 0, 0, 0)
            assert desktop.exists() == previous, (mode, previous, desktop.exists())
            expected = (True if first else previous, mode == 'already', False)
            if mode == 'conflict':
                expected = (False, False, False)
            assert tuple(map(selected, boxes)) == expected, (mode, previous, tuple(map(selected, boxes)))
            assert bool(USER.IsWindowEnabled(boxes[1])) == (mode != 'already')
            assert bool(USER.IsWindowEnabled(boxes[0])) == (mode != 'conflict')
            top, mid, low = map(rect, boxes)
            assert top[0] == mid[0] == low[0] and top[3] <= mid[1] and mid[3] <= low[1]
            assert low[3] < rect(finish)[1]
            if first:
                snapshot(previews, 'Setup-Complete')
            elif log_id == 2:
                snapshot(previews, 'Repair-Complete')
            for box, choice in zip(boxes, (desktop_choice, pin, launch)):
                if USER.IsWindowEnabled(box) and selected(box) != choice:
                    click(box)
                    wait_until(lambda: selected(box) == choice, 'checkbox click')
            if pin and not desktop_choice and launch and mode == 'ok':
                snapshot(previews, 'Setup-Options')
            if not desktop_choice and not launch and mode == 'ok':
                snapshot(previews, 'Setup-Menu' if pin else 'Setup-Desktop')
            if mode == 'already':
                snapshot(previews, 'Setup-Already-Pinned')
            click(finish)
            if mode == 'unsupported':
                wait_until(lambda: wizard_control('TNewStaticText', 'Windows 未确认固定'), 'pin help')
                assert not USER.IsWindowEnabled(boxes[1]) and not selected(boxes[1])
                snapshot(previews, 'Setup-Pin-Help')
                click(button('完成'))
            assert proc.wait(20) == 0
            output = report.read_text('utf-8-sig', errors='replace')
            assert 'Start menu --status result ' in output
            if mode == 'slow':
                assert 'Start menu --status result 3' in output
            assert output.count('QA: received explicit Start pin choice') == int(pin and mode != 'already')
            assert output.count('QA: received explicit launch choice') == int(launch)
            if mode == 'conflict':
                assert desktop.read_bytes() == b'unrelated shortcut'
            else:
                assert desktop.is_file() == desktop_choice
            assert (folder / 'Menu' / (TITLE + '.lnk')).is_file()
        finally:
            if proc.poll() is None:
                # Only the installer started in this isolated worker occupies this desktop.
                h = USER.FindWindowExW(0, 0, 'TWizardForm', None)
                if h and TITLE in text(h):
                    done = wizard_control('TNewButton', '完成')
                    if done:
                        click(done)
                        time.sleep(.45)
                        done = wizard_control('TNewButton', '完成')
                        if done and proc.poll() is None:
                            click(done)
                    else:
                        USER.PostMessageW(h, 0x10, 0, 0)
                proc.wait(12)

    try:
        run(True, False, False, first=True)
        for combination in product((False, True), repeat=3):
            run(*combination)
        print('PASS first install, back button, repair, 8 choices and remembered desktop preference')
        run(True, True, True, 'unsupported')
        run(True, False, False, 'slow')
        print('PASS stalled shell check is time-limited and does not block Finish')
        run(False, True, False, 'already')
        assert not desktop.exists()
        desktop.write_bytes(b'unrelated shortcut')
        run(False, False, False, 'conflict')
        print('PASS inline pin guidance, existing pin preserved and unrelated desktop link untouched')
    finally:
        if uninstall.is_file():
            result = gui_desktop.app([uninstall, '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART'])
            assert result.wait(30) == 0
            wait_until(lambda: not uninstall.exists(), 'test uninstaller exit')
    assert desktop.read_bytes() == b'unrelated shortcut'
    print('PASS uninstall retained an unrelated desktop link. No real pin or launch action was run.')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('layout', type=Path)
    parser.add_argument('--previews', type=Path, help='save PNGs of the completion page into a new folder')
    args = parser.parse_args()
    if (not __debug__ or ct.windll.shell32.IsUserAnAdmin()
            or gui_desktop.current_name() != os.environ.get('SKIN_UI_DESKTOP')):
        raise SystemExit('Run as a non-elevated user with assertions on the private desktop.')
    if args.previews:
        args.previews.mkdir()
    with tempfile.TemporaryDirectory(prefix='AtlasTest-') as temp:
        test_finish(args.layout.resolve(strict=True), Path(temp).resolve(strict=True), args.previews)


if __name__ == '__main__':
    main()
