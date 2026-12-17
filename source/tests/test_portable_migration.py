"""Exercise v1.1 retirement with disposable copies, a private desktop and a test-only bin."""
import argparse
from contextlib import contextmanager
import ctypes as ct
import os
from pathlib import Path
import shutil
import sys
import tempfile
import time
import uuid

import gui_desktop
if __name__ == '__main__' and not gui_desktop.current_name().startswith('SkinUiTest-'):
    raise SystemExit(gui_desktop.run([str(Path(__file__).resolve()), *sys.argv[1:]]))

from test_finish import button, click, controls, snapshot, wizard_control
from test_windows import USER, find_window, make_profile, point, send, wait_until
from installer.package import build_setup, digest, PAYLOAD
from test_lifecycle import entry

RELEASE_NAME = 'LOL-Skin-Information-Searching_v1.1.exe'
RELEASE_SHA = '3ecb90531bf95789db9342fffc3a71d241e7ee2d3e33db9d9fc753bebdaefe1f'


def cancel():
    click(button('取消'))
    dialog = wait_until(lambda: USER.FindWindowExW(0, 0, 'TTaskDialogForm', '退出安装程序'), 'cancel')
    yes = wait_until(lambda: next((h for h, cls, label in controls(dialog)
                                  if cls == 'TNewButton' and label.startswith('是')), None), 'yes')
    click(yes)


def exercise(folder, stage, source, previews):
    exe = folder / 'migration-test.exe'
    identity = str(uuid.uuid4()).upper()
    qa = (folder, identity, str(uuid.uuid4()), 'SkinAtlas QA ' + uuid.uuid4().hex[:12], False)
    key = 'SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\{' + identity + '}_is1'
    assert not any(folder.iterdir()) and entry(key) is None
    build_setup(stage, exe, '1.2', qa=qa)
    app = folder / 'App'
    un = app / 'Uninstall' / 'unins000.exe'
    old = folder / 'Downloads' / RELEASE_NAME
    second = folder / 'Desktop' / RELEASE_NAME
    unrelated = folder / RELEASE_NAME
    profile = folder / 'Example'
    profile.mkdir()
    make_profile(profile)
    env = dict(os.environ, LOCALAPPDATA=str(profile), LOL_SKIN_SEARCH_OFFLINE='1')
    data_before = {p: digest(p) for p in profile.rglob('*') if p.is_file()}
    for name in (old, second):
        name.parent.mkdir()
    unrelated.write_bytes(b'other program')
    args = [exe, '/NORESTART', '/SP-', '/NOCLOSEAPPLICATIONS', '/NORESTARTAPPLICATIONS']

    @contextmanager
    def wizard(repair=False):
        proc = gui_desktop.app(args, env=env)
        try:
            if not repair:
                click(button('下一步'))
            action = button('修复' if repair else '安装')
            yield proc, action
        finally:
            if proc.poll() is None:
                done = wizard_control('TNewButton', '完成')
                if done:
                    click(done)
                elif wizard_control('TNewButton', '取消'):
                    cancel()
                proc.wait(25)

    def successful(proc, action, result=None):
        click(action)
        done = button('完成')
        if result:
            wait_until(lambda: wizard_control('TNewStaticText', result), 'migration result')
        if result and result.startswith('已将'):
            snapshot(previews, 'V11-Complete')
        click(done)
        assert proc.wait(25) == 0
        assert all(digest(app / item) == digest(stage / item) for item in PAYLOAD)
        assert entry(key)['DisplayVersion'] == '1.2'

    def retired(path):
        return Path(str(path) + '.recycled')

    try:
        with wizard() as (proc, _):
            assert not wizard_control('TNewCheckListBox', '')
            snapshot(previews, 'Setup-Ready')
            cancel()
            assert proc.wait(15) == 2
        assert not un.exists() and unrelated.read_bytes() == b'other program'
        print('PASS unrelated file ignored and cancellation creates no installation')

        shutil.copyfile(source, old)
        with wizard() as (proc, action):
            wait_until(lambda: wizard_control('TNewCheckListBox', ''), 'verified old program')
            snapshot(previews, 'V11-Ready')
            with old.open('r+b') as f:
                original = f.read(1)
                f.seek(0)
                f.write(bytes([original[0] ^ 1]))
            click(action)
            wait_until(lambda: wizard_control('TNewStaticText', '旧版文件已变化'), 'changed after selection')
            assert not un.exists() and old.exists()
            cancel()
            assert proc.wait(15) == 2
        print('PASS a one-byte change blocks migration and leaves the changed file intact')

        shutil.copyfile(source, old)
        blocker = app / 'Data' / 'Catalog.bin'
        blocker.parent.mkdir(parents=True)
        blocker.write_bytes(b'conflict')
        quiet = args + ['/VERYSILENT', '/SUPPRESSMSGBOXES']
        assert gui_desktop.app(quiet, env=env).wait(35) != 0
        assert digest(old).hex() == RELEASE_SHA and not un.exists() and entry(key) is None
        blocker.rename(folder / 'unrelated.bin')
        print('PASS rejected installation leaves the original portable file intact')

        shutil.copyfile(source, second)
        with wizard() as (proc, _):
            choices = wait_until(lambda: wizard_control('TNewCheckListBox', ''), 'portable choices')
            wait_until(lambda: send(choices, 0x18B, 0, 0) == 2, 'two verified files')
            # Leave the Desktop copy unchecked, including after Back and Next.
            pos = point(14, 15)
            send(choices, 0x201, 1, pos)
            send(choices, 0x202, 0, pos)
            snapshot(previews, 'V11-Selection')
            click(button('上一步'))
            click(button('下一步'))
            successful(proc, button('安装'), '已将 1 个')
        assert not old.exists() and digest(retired(old)).hex() == RELEASE_SHA
        assert digest(second).hex() == RELEASE_SHA and not retired(second).exists()
        print('PASS installation verified, only the selected release moved, opt-out survived Back')

        assert gui_desktop.app(quiet, env=env).wait(35) == 0
        assert digest(second).hex() == RELEASE_SHA
        retired(second).write_bytes(b'occupied')
        with wizard(True) as (proc, action):
            successful(proc, action, '有 v1.1 文件未移入')
        assert digest(second).hex() == RELEASE_SHA and retired(second).read_bytes() == b'occupied'
        retired(second).rename(folder / 'occupied.bin')
        with wizard(True) as (proc, action):
            successful(proc, action, '已将 1 个')
        assert not second.exists() and digest(retired(second)).hex() == RELEASE_SHA
        assert unrelated.read_bytes() == b'other program'
        assert all(digest(p) == before for p, before in data_before.items())
        print('PASS silent repair keeps v1.1, failed recycle preserves both files, retry and profile checks pass')
    finally:
        if un.is_file():
            uninstall = gui_desktop.app([un, '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART'], env=env)
            assert uninstall.wait(30) == 0
            wait_until(lambda: not un.exists(), 'uninstall')
        assert entry(key) is None


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('layout', type=Path)
    parser.add_argument('portable', type=Path, help='original public v1.1 release, read-only input')
    parser.add_argument('--previews', type=Path)
    args = parser.parse_args()
    if (not __debug__ or ct.windll.shell32.IsUserAnAdmin()
            or gui_desktop.current_name() != os.environ.get('SKIN_UI_DESKTOP')):
        raise SystemExit('Requires a non-elevated test desktop with assertions.')
    if digest(args.portable).hex() != RELEASE_SHA:
        raise SystemExit('Expected the unmodified v1.1 release file.')
    if args.previews:
        args.previews.mkdir()
    with tempfile.TemporaryDirectory(prefix='AtlasTest-') as root:
        exercise(Path(root).resolve(), args.layout.resolve(), args.portable, args.previews)
    assert digest(args.portable).hex() == RELEASE_SHA
