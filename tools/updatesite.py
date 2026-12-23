#!/usr/bin/env python3
"""Puts the links to the packages of a release on the website. Used by .github/workflows/release.yml.

usage: tools/updatesite.py WEBSITE PACKAGES VERSION

WEBSITE is a checkout of the branch gh-pages: the part between <!-- downloads --> and
<!-- /downloads --> of its pages is written again. PACKAGES is a folder with all files; only
their sizes are used.
"""
import os
import sys

URL = "https://github.com/redPanther/ultimate_stunts/releases/download/v%s/"

FILES = [
    ("UltimateStunts-linux-x86_64.AppImage", "Linux"),
    ("UltimateStunts-windows-x64.zip", "Windows"),
    ("UltimateStunts-macos-apple.dmg", "macOS (Apple M)"),
    ("UltimateStunts-macos-intel.dmg", "macOS (Intel)"),
]

# page: decimal point, title, and a hint for every file
PAGES = {
    "index.html": (".", "Version %s", [
        "Make the file executable and start it. For Ubuntu 22.04, Debian 12 and newer systems.",
        "Unpack it and start <code>ustunts.exe</code>. Windows warns you, because the program has no paid certificate: choose “More info”, “Run anyway”.",
        "For macOS 15 or newer. Move the game to Applications. At the first start macOS refuses: allow it in System Settings, “Privacy &amp; Security”.",
        "For Macs with an Intel processor and macOS 15 or newer. The first start works like described above.",
    ]),
    "de/index.html": (",", "Version %s", [
        "Datei ausführbar machen und starten. Für Ubuntu 22.04, Debian 12 und neuere Systeme.",
        "Entpacken und <code>ustunts.exe</code> starten. Windows warnt, weil das Programm kein bezahltes Zertifikat hat: „Weitere Informationen“, „Trotzdem ausführen“.",
        "Ab macOS 15. Das Spiel in den Ordner Programme ziehen. Beim ersten Start weigert sich macOS: In den Systemeinstellungen unter „Datenschutz &amp; Sicherheit“ erlauben.",
        "Für Macs mit Intel-Prozessor ab macOS 15. Der erste Start geht wie oben beschrieben.",
    ]),
}
BEGIN, END = "<!-- downloads -->", "<!-- /downloads -->"


def main():
    website, packages, version = sys.argv[1:]
    sizes = {}
    for name, _ in FILES:
        sizes[name] = os.path.getsize(os.path.join(packages, name))

    # First check all pages, so that nothing is changed if one doesn't fit
    texts = {}
    for page in PAGES:
        with open(os.path.join(website, page), encoding="utf-8") as f:
            texts[page] = f.read()
        if texts[page].count(BEGIN) != 1 or texts[page].count(END) != 1:
            sys.exit(f"{page} has no place for the downloads")

    path = URL % version
    for page, (point, title, hints) in PAGES.items():
        lines = [BEGIN, f"  <h3>{title % version}</h3>", '  <ul class="downloads">']
        for (name, label), hint in zip(FILES, hints):
            size = f"{sizes[name] / 1e6:.1f}".replace(".", point)
            lines.append(f'    <li><a class="button" href="{path}{name}">{label}</a> <span>{size} MB. {hint}</span></li>')
        lines += ["  </ul>", f'  <p><a href="{path}SHA256SUMS">SHA256SUMS</a></p>', "  "]
        text = texts[page]
        text = text[:text.index(BEGIN)] + "\n".join(lines) + text[text.index(END):]
        with open(os.path.join(website, page), "w", encoding="utf-8") as f:
            f.write(text)


if __name__ == "__main__":
    main()
