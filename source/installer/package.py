"""Compile a single native offline EXE using the staged application and Inno Setup 7."""
from pathlib import Path
import os
import re
import shutil
import struct
import subprocess
import tempfile

from .catalog import FILES, ROOT, digest

PAYLOAD = ('SkinAtlas.exe', *FILES, 'Help/Guide.html')
APP_ID = '5B4C469A-1EAB-4643-98B6-54E426F6260B'
OLD_PRODUCT = '3E67FEEC-93E6-570C-94F5-51A62330E760'
TITLE = '英雄联盟皮肤图鉴'
DIRECTORY = 'LOL Skin Information Searching'


def compiler_path():
    explicit = os.environ.get('ISCC')
    if explicit:
        return Path(explicit.strip('"')).resolve(strict=True)
    for env in ('ProgramFiles', 'ProgramFiles(x86)', 'LOCALAPPDATA'):
        root = os.environ.get(env)
        if root:
            folder = Path(root) / ('Programs' if env == 'LOCALAPPDATA' else '')
            candidate = folder / 'Inno Setup 7' / 'ISCC.exe'
            if candidate.is_file():
                return candidate
    command = shutil.which('ISCC.exe')
    if command:
        return Path(command).resolve(strict=True)
    raise FileNotFoundError('Install Inno Setup 7 with Simplified Chinese or point ISCC to ISCC.exe')


def header_icon():
    """Reuse an unmodified PNG frame packed inside the app's existing multi-size icon."""
    data = (ROOT / 'app.ico').read_bytes()
    reserved, kind, count = struct.unpack_from('<HHH', data)
    if reserved == 0 and kind == 1:
        for index in range(count):
            width, height, _, _, _, _, size, offset = struct.unpack_from('<BBBBHHII', data, 6 + index * 16)
            if (width, height) == (128, 128):
                png = data[offset:offset + size]
                if png.startswith(b'\x89PNG\r\n\x1a\n') and len(png) == size:
                    return png
    raise ValueError('Missing 128px wizard icon')


def compile_start_tool(folder, compiler, installed_exe, test_root=None):
    """Build the per-user shell helper. Bind cleanup to this exact new executable."""
    tool = folder / 'SkinAtlasStart.exe'
    for name in ('start_menu.c', 'migrate_v11.h'):
        shutil.copyfile(ROOT / 'installer' / name, folder / name)
    binding = '#define NEW_EXE_SHA256 "' + digest(installed_exe).hex() + '"\n'
    if test_root is not None:
        import json
        binding += '#define TEST_SCOPE L' + json.dumps(str(test_root), ensure_ascii=False) + '\n'
    (folder / 'binding.h').write_text(binding, encoding='utf-8')
    command = [*(compiler or ['gcc']), '-std=c11', '-O2', '-municode', '-mwindows', '-static',
               '-s', '-Wall', '-Wextra']
    if not compiler:
        # Keep intermediary names relative even if the checkout path uses a
        # different code page than MinGW's assembler.
        command.extend(('-save-temps=obj', '-Wl,--no-insert-timestamp'))
    if test_root is not None:
        command.append('-DATLAS_TEST_ONLY')
    env = dict(os.environ, TEMP='.', TMP='.', TMPDIR='.')
    job = subprocess.run([*command, 'start_menu.c', '-lole32', '-lshell32', '-luser32',
                          '-luuid', '-lbcrypt', '-ladvapi32', '-o', tool.name], cwd=folder, env=env,
                         creationflags=subprocess.CREATE_NO_WINDOW, capture_output=True)
    if job.returncode or not tool.is_file():
        raise RuntimeError('Start menu check could not be built:\n' +
                           (job.stdout + job.stderr).decode('utf-8', 'replace')[-1600:])
    return tool


def build_setup(layout, output, version, *, iscc=None, qa=None, start_compiler=None):
    """QA identities only exist in a separate non-elevating test build."""
    layout, output = Path(layout).resolve(strict=True), Path(output).resolve()
    if output.exists() or output.suffix.lower() != '.exe':
        raise ValueError('A new EXE destination is required')
    files = {p.relative_to(layout).as_posix() for p in layout.rglob('*') if p.is_file()}
    if files != set(PAYLOAD):
        raise ValueError(f'Unexpected layout: {files ^ set(PAYLOAD)}')
    if not re.fullmatch(r'\d+\.\d+(?:\.\d+)?', version):
        raise ValueError('Use a numeric display version')
    numeric = version + '.0' * (3 - version.count('.'))
    defs = {
        'AtlasVersion': version,
        'AtlasNumeric': numeric,
        'AtlasDir': str(layout),
        'AtlasIcon': str(ROOT / 'app.ico'),
        'AtlasId': APP_ID,
        'PreviousMSI': OLD_PRODUCT,
        'PreviousHash': 'd120d5321fc587d2b5b97b55925f2777f4986c9f4f25aaa70ddb6b63434d39f0',
    }
    if qa is not None:
        import uuid
        if output.stem == f'LOL-Skin-Information-Searching_v{version}_Setup':
            raise ValueError('Use a unique test filename')
        test_root, app_id, prior_id, prior_name, fault = qa
        test_root = Path(test_root).resolve(strict=True)
        if (not test_root.name.startswith('AtlasTest-') or not test_root.is_dir()
                or not test_root.is_relative_to(Path(tempfile.gettempdir()).resolve())
                or not re.fullmatch(r'SkinAtlas QA [0-9a-f]{12}', prior_name)
                or str(uuid.UUID(app_id)).upper() in (APP_ID, OLD_PRODUCT)
                or str(uuid.UUID(prior_id)).upper() in (APP_ID, OLD_PRODUCT)):
            raise ValueError('Invalid disposable identity')
        defs.update(AtlasTest=str(test_root), AtlasId=str(uuid.UUID(app_id)).upper(),
                    PreviousMSI=str(uuid.UUID(prior_id)).upper(), TestOldName=prior_name)
        sample = test_root / 'Previous package.msi'
        defs['PreviousHash'] = digest(sample).hex() if sample.exists() else '0' * 64
        if fault:
            defs['TestRollback'] = '1'
    with tempfile.TemporaryDirectory(prefix='wizard-', dir=output.parent) as td:
        folder = Path(td)
        badge = folder / 'badge.png'
        badge.write_bytes(header_icon())
        defs['AtlasBadge'] = str(badge)
        start_tool = compile_start_tool(folder, start_compiler, layout / PAYLOAD[0],
                                        test_root if qa is not None else None)
        defs['StartTool'] = str(start_tool)
        defs['StartToolHash'] = digest(start_tool).hex()
        for number, relative in enumerate(PAYLOAD):
            defs[f'FileHash{number}'] = digest(layout / relative).hex()
        ordered = [f'/D{key}={val}' for key, val in defs.items()]
        run = subprocess.run([str(iscc or compiler_path()), '/Qp', '/O' + str(folder), '/F' + output.stem,
                              *ordered, str(ROOT / 'installer' / 'setup.iss')],
                             cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW, capture_output=True)
        artifact = folder / output.name
        if run.returncode or not artifact.is_file():
            message = (run.stdout + run.stderr).decode('utf-8', 'replace')
            raise RuntimeError(f'Inno Setup failed ({run.returncode})\n{message[-2200:]}')
        with artifact.open('rb') as stream:
            if stream.read(2) != b'MZ':
                raise RuntimeError('Invalid executable')
        artifact.replace(output)
    return output
