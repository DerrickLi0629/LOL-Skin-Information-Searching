"""Exercise disposable, unprivileged EXE builds without opening a visible wizard."""
import argparse
import ctypes as ct
import os
from pathlib import Path
import sys
import tempfile
import time
import uuid
import winreg

import gui_desktop
if __name__ == '__main__' and not gui_desktop.current_name().startswith('SkinUiTest-'):
    raise SystemExit(gui_desktop.run([str(Path(__file__).resolve()), *sys.argv[1:]]))

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from installer.package import build_setup, digest, PAYLOAD, TITLE


def entry(key):
    try:
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER, key, 0, winreg.KEY_READ | winreg.KEY_WOW64_64KEY) as h:
            return {name: winreg.QueryValueEx(h, name)[0] for name in
                    ('DisplayName', 'DisplayVersion', 'InstallLocation', 'UninstallString')}
    except FileNotFoundError:
        return None


def exercise(stage, scratch):
    setup = scratch / '测试 安装程序.exe'
    upgrade = scratch / '测试 更新.exe'
    identity = str(uuid.uuid4()).upper()
    key = 'SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\{' + identity + '}_is1'
    options = (scratch, identity, str(uuid.uuid4()), 'SkinAtlas QA ' + uuid.uuid4().hex[:12], False)
    app = scratch / 'App'
    desktop = scratch / 'Desktop' / (TITLE + '.lnk')
    menu = scratch / 'Menu' / (TITLE + '.lnk')
    remove = menu.with_name('卸载' + menu.name)
    uninstaller = app / 'Uninstall' / 'unins000.exe'
    data = app / 'Data' / 'Catalog.bin'
    if entry(key) is not None or any(scratch.iterdir()):
        raise RuntimeError('A fresh disposable test identity is required')
    build_setup(stage, setup, '1.2', qa=options)
    build_setup(stage, upgrade, '1.3', qa=options)

    def run(file, label, *args, blocked=False):
        if file not in (setup, upgrade, uninstaller) or not file.resolve(strict=True).is_relative_to(scratch):
            raise ValueError('Refusing to start a non-test installer')
        report = scratch / (label + '.log')
        command = [file, '/SP-', '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART',
                   '/NOCLOSEAPPLICATIONS', '/NORESTARTAPPLICATIONS', '/LOG=' + str(report), *args]
        code = gui_desktop.app(command).wait(45)
        if (code != 0) != blocked:
            tail = report.read_text('utf-8-sig', errors='replace')[-1500:] if report.exists() else ''
            raise AssertionError(f'{label}: exit {code}\n{tail}')
        return report.read_text('utf-8-sig', errors='replace') if report.exists() else ''

    def validate(version, shortcut):
        info = entry(key)
        assert info and info['DisplayName'] == TITLE and info['DisplayVersion'] == version
        assert Path(info['InstallLocation']) == app
        assert Path(info['UninstallString'].strip('"')) == uninstaller and uninstaller.is_file()
        assert menu.is_file() and remove.is_file() and desktop.is_file() == shortcut
        for item in PAYLOAD:
            assert digest(app / item) == digest(stage / item), item

    def uninstall():
        run(uninstaller, 'uninstall')
        until = time.monotonic() + 15
        while uninstaller.exists() and time.monotonic() < until:
            time.sleep(.1)
        assert not uninstaller.exists() and entry(key) is None
        assert not any((app / name).exists() for name in PAYLOAD)
        assert not any(path.exists() for path in (desktop, menu, remove))

    marker = app / '个人文件.txt'
    unrelated = b'unrelated file in test directory'
    try:
        app.mkdir()
        marker.write_bytes(unrelated)
        data.parent.mkdir()
        data.write_bytes(unrelated)
        run(setup, 'occupied', blocked=True)
        assert entry(key) is None and data.read_bytes() == unrelated and not uninstaller.exists()
        data.rename(scratch / 'saved.bin')
        for i, path in enumerate((desktop, menu, remove)):
            path.parent.mkdir(exist_ok=True)
            path.write_bytes(unrelated)
            run(setup, 'conflict-' + str(i), '/TASKS=desktopicon', blocked=True)
            assert entry(key) is None and path.read_bytes() == unrelated
            path.rename(scratch / ('saved-' + str(i) + '.lnk'))
        print('PASS existing file and shortcut conflicts leave unrelated content untouched')
        fresh = run(setup, 'fresh', '/TASKS=""')
        assert 'Start menu --status' not in fresh and 'QA: received explicit' not in fresh
        validate('1.2', False)
        with data.open('rb'):
            run(setup, 'busy', blocked=True)
        validate('1.2', False)
        print('PASS new installation, no desktop link, locked file rejected')
        data.write_bytes(b'test damage')
        (app / 'Assets' / 'Champions.png').rename(scratch / 'held.png')
        run(setup, 'repair')
        validate('1.2', False)
        run(setup, 'enable', '/TASKS=desktopicon')
        validate('1.2', True)
        run(setup, 'disable', '/TASKS=""')
        validate('1.2', False)
        print('PASS repair of damaged and missing files, desktop selection retained and reversible')
        run(upgrade, 'newer')
        validate('1.3', False)
        run(setup, 'older', blocked=True)
        validate('1.3', False)
        print('PASS upgrade, remembered settings and blocked downgrade')
    finally:
        if uninstaller.is_file():
            uninstall()
    assert marker.read_bytes() == unrelated
    print('PASS uninstall removes application and registration, keeps unrelated test file')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('layout', type=Path)
    args = parser.parse_args()
    if (not __debug__ or ct.windll.shell32.IsUserAnAdmin()
            or gui_desktop.current_name() != os.environ.get('SKIN_UI_DESKTOP')):
        raise SystemExit('Run with assertions as a non-elevated user on the private test desktop.')
    with tempfile.TemporaryDirectory(prefix='AtlasTest-') as folder:
        exercise(args.layout.resolve(strict=True), Path(folder).resolve(strict=True))


if __name__ == '__main__':
    main()
