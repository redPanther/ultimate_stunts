#!/usr/bin/env python3
"""Keeps the translations up to date.

tools/translations.py          collects all texts, and updates po/ and data/lang/
tools/translations.py --check  only checks that all languages are complete and up to date

New texts get into po/*.po without a translation. Fill them in, and run it again.
Besides the source code, the names of the track tiles (data/tiles/*.conf) are used.
Needs xgettext, msgmerge and msgfmt (package gettext).
"""
import glob
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
CATALOGS = {'de': 'de', 'fr_FR': 'fr_FR', 'hu': 'hu', 'nl': 'nl', 'pt_BR': 'pt_BR'}
SOURCES = ('shared', 'simulation', 'graphics', 'trackedit', 'ultimatestunts',
           'stuntsserver', 'stuntsai', 'stunts3dedit')


def run(*command):
    subprocess.run(command, check=True)


def collect(pot):
    files = sorted(f for d in SOURCES for e in ('cpp', 'h') for f in glob.glob(f'{d}/*.{e}'))
    tiles = {}
    for f in sorted(glob.glob('data/tiles/*.conf')):
        with open(f, encoding='latin-1') as conf:
            for line in conf:
                m = re.match(r'text\s*=\s*(.+?)\s*$', line)
                if m: tiles.setdefault(m[1], f)
    # The names of the tiles look like source code for xgettext
    with tempfile.TemporaryDirectory() as tmp:
        names = os.path.join(tmp, 'tiles.cpp')
        with open(names, 'w', encoding='utf-8') as out:
            for text, f in tiles.items():
                out.write('N_("%s");\n' % text.replace('\\', '\\\\').replace('"', '\\"'))
        run('xgettext', '--from-code=UTF-8', '--language=C++', '--keyword=_', '--keyword=N_',
            '--keyword=NN_:1,2', '--no-location', '--sort-output', '--package-name=ultimatestunts',
            '--no-wrap', '-o', pot, *files, names)
    with open(pot, encoding='utf-8') as f: text = f.read()
    text = re.sub(r'"POT-Creation-Date:.*\n', '', text).replace('charset=CHARSET', 'charset=UTF-8')
    with open(pot, 'w', encoding='utf-8') as f: f.write(text)


def missing(po):
    """Texts without a usable translation"""
    out = subprocess.run(['msgattrib', '--no-obsolete', '--no-wrap', po, '--untranslated'],
                         check=True, capture_output=True, text=True).stdout
    out += subprocess.run(['msgattrib', '--no-obsolete', '--no-wrap', po, '--only-fuzzy'],
                          check=True, capture_output=True, text=True).stdout
    return [m for m in re.findall(r'^msgid "(.+)"$', out, re.M)]


def main():
    os.chdir(ROOT)
    os.environ['LC_ALL'] = 'C.UTF-8'
    check = '--check' in sys.argv[1:]
    with tempfile.TemporaryDirectory() as tmp:
        pot = os.path.join(tmp, 'new.pot') if check else 'po/ultimatestunts.pot'
        collect(pot)
        if check:
            # The compiled files must belong to the texts
            texts = lambda f: subprocess.run(['msgunfmt', '--no-wrap', '--sort-output', f], check=True, capture_output=True).stdout
            bad = False
            for name, folder in CATALOGS.items():
                po = os.path.join(tmp, name + '.po')
                run('msgmerge', '--quiet', '--no-fuzzy-matching', '--no-wrap', '-o', po, f'po/{name}.po', pot)
                run('msgfmt', '-c', '-o', os.devnull, po)
                for text in missing(po):
                    bad = True
                    print(f'no translation in {name}.po:', text)
                mo = os.path.join(tmp, name + '.mo')
                run('msgfmt', '-o', mo, f'po/{name}.po')
                if texts(mo) != texts(f'data/lang/{folder}/LC_MESSAGES/ultimatestunts.mo'):
                    bad = True
                    print(f'data/lang/{folder} is not up to date: run tools/translations.py')
            sys.exit(1 if bad else 0)
        for po, folder in CATALOGS.items():
            run('msgmerge', '--quiet', '--update', '--backup=none', '--no-fuzzy-matching', '--no-wrap',
                '--sort-output', f'po/{po}.po', pot)
            for mo in (f'po/{po}.gmo', f'data/lang/{folder}/LC_MESSAGES/ultimatestunts.mo'):
                run('msgfmt', '-o', mo, f'po/{po}.po')
        for po in CATALOGS:
            for text in missing(f'po/{po}.po'): print(f'no translation in {po}.po:', text)


if __name__ == '__main__':
    main()
