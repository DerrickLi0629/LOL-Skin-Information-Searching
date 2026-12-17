"""Build Windows x64 Setup.exe, a test layout, or the optional portable app."""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

from generate_data import generate
from installer.catalog import prepare_assets

ROOT = Path(__file__).resolve().parent

LIBRARIES = 'comctl32 gdi32 d2d1 shell32 winhttp ole32 uuid iphlpapi crypt32 dwmapi uxtheme windowscodecs advapi32'.split()


def mingw_environment(directory):
    # Keep GCC's intermediate assembly and object files on the same
    # relative path as its inputs, even for a non-ASCII Windows profile.
    relative = str(Path(directory).relative_to(ROOT))
    return dict(os.environ, TEMP=relative, TMP=relative, TMPDIR=relative)


def mingw_compiler(directory):
    # Some MinGW distributions append a second application manifest at link time.
    specs = subprocess.check_output(['gcc', '-dumpspecs'], text=True, creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0))
    specs_file = Path(directory) / 'app.specs'
    specs_file.write_text(specs.replace('%:if-exists(default-manifest.o%s)', ''), encoding='ascii')
    # Avoid time-dependent PE headers so the same toolchain can verify a rebuild.
    # Compiler arguments are resolved from ROOT. Local MinGW tools may
    # interpret an absolute path in a different Windows code page.
    # Emit intermediate files beside the relative output. Otherwise GCC
    # expands the temporary name to a Unicode path before running as.exe.
    return ['gcc', '-save-temps=obj', '-specs=' + str(specs_file.relative_to(ROOT)), '-Wl,--no-insert-timestamp']


def pack_artwork(directory):
    """Write one copy of each exact JPEG and a matching private build index.

    Shared art keeps one row per skin. Its ID still selects the appropriate
    focus point and color sample. The source pack remains append-only.
    """
    index = (ROOT / 'splash_index.h').read_text(encoding='utf-8')
    rows = re.findall(r'\{(\d+),(\d+),(\d+),(\d+),(\d+)\}', index)
    if not rows or len(rows) + 1 != index.count('{'):
        raise ValueError('Unrecognized splash index')
    # Bytes keys give an exact equality check, even if their hashes collide.
    positions = {}
    header = ['static const Splash splashes[]={']
    last = 0
    with (ROOT / 'data/skin-splashes.bin').open('rb') as source, (directory / 'packed.bin').open('wb') as output:
        for row in rows:
            key, offset, length, width, height = map(int, row)
            if key <= last or min(length, width, height) <= 0:
                raise ValueError(f'Invalid splash index entry for {key}')
            last = key
            source.seek(offset)
            data = source.read(length)
            if len(data) != length or not data.startswith(b'\xff\xd8') or not data.endswith(b'\xff\xd9'):
                raise ValueError(f'Invalid JPEG range for skin {key}')
            if data not in positions:
                positions[data] = output.tell()
                output.write(data)
            header.append(f'    {{{key},{positions[data]},{length},{width},{height}}},')
    header.append('};')
    (directory / 'packed_splash_index.h').write_text('\n'.join(header) + '\n', encoding='ascii')
    return len(rows), len(positions)


def gallery_colors(compiler, directory, refresh, env=None):
    """Use packaged color samples by default. Only data maintainers need WIC."""
    path = ROOT / 'data/gallery-colors.bin'
    if refresh:
        helper = directory / 'colors.exe'
        subprocess.run([*compiler, '-std=c11', '-O2', '-Wall', '-Wextra', '-static',
                        'tools/gallery_colors.c', '-lgdi32', '-lole32', '-luuid', '-lwindowscodecs',
                        '-o', helper.relative_to(ROOT)], cwd=ROOT, env=env, check=True)
        # Use a relative ASCII name in the helper even in a Unicode checkout.
        output = directory / 'gallery-colors.bin'
        subprocess.run([helper, output.relative_to(ROOT)], cwd=ROOT, check=True)
    else:
        output = path
    index = (ROOT / 'splash_index.h').read_text(encoding='utf-8')
    ids = [int(value) for value in re.findall(r'\{(\d+),\d+,\d+,\d+,\d+\}', index)]
    data = output.read_bytes()
    stride = 4 + 24 * 14 * 3
    samples = [int.from_bytes(data[i:i + 4], 'little') for i in range(0, len(data), stride)]
    if not ids or samples != ids or len(data) != len(ids) * stride:
        raise ValueError('Color samples and splash index disagree. Rebuild with --refresh-colors on Windows.')
    if refresh:
        output.replace(path)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--mingw', action='store_true', help='use gcc and windres from MinGW-w64')
    parser.add_argument('--refresh-colors', action='store_true',
                        help='regenerate the gallery color table after changing the splash pack (Windows)')
    kind = parser.add_mutually_exclusive_group()
    kind.add_argument('--layout', type=Path, help='write an installed layout to a new staging directory')
    kind.add_argument('--setup', action='store_true', help='build the Inno Setup EXE (default on Windows)')
    kind.add_argument('--portable', action='store_true', help='build the optional single-file edition')
    args = parser.parse_args()
    if not (args.layout or args.portable or args.setup):
        args.setup = os.name == 'nt'
    if args.setup and os.name != 'nt':
        parser.error('--setup requires Windows and Inno Setup 7')
    if args.setup:
        from installer.package import compiler_path, build_setup
        iscc = compiler_path()
    if args.layout and args.layout.exists():
        parser.error('Use an empty, new path for --layout')
    installed = bool(args.setup or args.layout)
    if args.refresh_colors and os.name != 'nt':
        parser.error('--refresh-colors requires Windows Imaging Component')
    rows = generate()
    config = (ROOT / 'update_config.h').read_text(encoding='utf-8')
    version = re.search(r'#define APP_VERSION "([0-9.]+)"', config).group(1)
    resource_version = re.search(r'#define APP_VERSION_RESOURCE "([0-9.]+)"', config).group(1)
    if (not re.fullmatch(r'\d+\.\d+(?:\.\d+)?', version)
            or version + '.0' * (3 - version.count('.')) != resource_version
            or f'#define APP_VERSION_W L"{version}"' not in config
            or '#define APP_VERSION_NUMERIC ' + resource_version.replace('.', ',') not in config):
        raise ValueError('Version entries in update_config.h disagree')
    manifest = ROOT / 'app.manifest'
    manifest.write_text(re.sub(r'(<assemblyIdentity version=")[0-9.]+', lambda m: m.group(1) + resource_version,
                               manifest.read_text(encoding='utf-8')), encoding='utf-8')
    output = ROOT.parent / 'Portable' / f'LOL-Skin-Information-Searching_v{version}.exe'
    if installed:
        output = ROOT.parent / f'LOL-Skin-Information-Searching_v{version}_Setup.exe'
    with tempfile.TemporaryDirectory(dir=ROOT) as tmp:
        zig = os.environ.get('ZIG', 'zig')
        compiler = mingw_compiler(tmp) if args.mingw else [zig, 'cc', '-target', 'x86_64-windows-gnu']
        directory = Path(tmp)
        env = mingw_environment(directory) if args.mingw else None
        gallery_colors(compiler, directory, args.refresh_colors, env)
        total, unique = pack_artwork(directory)
        print(f'Artwork: {total} skins, {unique} distinct JPEGs')
        # Keep the resource path relative to the working directory. Both
        # resource compilers can then handle a non-ASCII checkout path.
        script = directory / 'packed.rc'
        defines = f'#define LOL_SPLASH_PACK "{directory.name}/packed.bin"\n'
        sources = ['main.c', 'collection.c']
        binary = directory / output.name
        if installed:
            layout = directory / 'layout'
            prepare_assets(rows, directory, layout)
            defines = '#define LOL_INSTALLED 1\n'
            sources.append('runtime/library.c')
            compiler.append('-DLOL_INSTALLED')
            binary = directory / 'SkinAtlas.exe'
        script.write_text(defines + '#include "../app.rc"\n', encoding='ascii')
        relative = directory.relative_to(ROOT)
        if args.mingw:
            resource = relative / 'app.o'
            subprocess.run(['windres', '-c', '65001', '-i', script.relative_to(ROOT), '-o', resource],
                           cwd=ROOT, env=env, check=True)
        else:
            resource = relative / 'app.res'
            subprocess.run([zig, 'rc', '/fo', resource, script.relative_to(ROOT)], cwd=ROOT, check=True)
        subprocess.run([*compiler, '-DLOL_COMPACT_ART', '-I', directory.name,
                        '-municode', '-O2', '-Wall', '-Wextra', '-static', '-s',
                        '-Wl,--subsystem,windows', *sources, resource,
                        *['-l' + name for name in LIBRARIES], '-o', binary.relative_to(ROOT)],
                       cwd=ROOT, env=env, check=True)
        if installed:
            # MinGW puts -save-temps intermediates next to the linker output.
            # Only the linked executable belongs in the installation layout.
            binary = binary.replace(layout / binary.name)
            (layout / 'Help').mkdir()
            handbook = (ROOT / 'installer' / 'Guide.html').read_text(encoding='utf-8')
            (layout / 'Help' / 'Guide.html').write_text(
                handbook.replace('@VERSION@', version), encoding='utf-8')
            if os.name == 'nt':
                subprocess.run([binary, '--verify-install'], cwd=directory, check=True,
                               creationflags=subprocess.CREATE_NO_WINDOW)
            if args.layout:
                shutil.copytree(layout, args.layout)
                print('Staged:', args.layout)
                return
            build_setup(layout, directory / output.name, version, iscc=iscc,
                        start_compiler=None if args.mingw else compiler)
        # A failure in any step must leave the last good package intact.
        output.parent.mkdir(exist_ok=True)
        (directory / output.name).replace(output)
    print('Built:', output)


if __name__ == '__main__':
    main()
