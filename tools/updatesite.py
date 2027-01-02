#!/usr/bin/env python3
"""Puts the links to the packages on the website. Used by tools/publishsite.sh.

usage: tools/updatesite.py WEBSITE PACKAGES VERSION
       tools/updatesite.py WEBSITE PACKAGES --preview COMMIT

WEBSITE is a checkout of the branch gh-pages: the part between <!-- downloads --> and
<!-- /downloads --> of its download pages is written again, or the one between <!-- preview --> and
<!-- /preview -->. PACKAGES is a folder with all files; only their sizes are used.
"""
import datetime
import os
import sys

URL = "https://github.com/redPanther/ultimate_stunts/releases/download/%s/"

# after UltimateStunts- or UltimateStunts-dev-
FILES = [
    ("linux-x86_64.AppImage", "Linux"),
    ("windows-x64-setup.exe", "Windows (Installer)"),
    ("windows-x64.zip", "Windows (Portable)"),
    ("freebsd15-amd64.pkg", "FreeBSD"),
    ("macos-apple.dmg", "macOS (Apple M)"),
    ("macos-intel.dmg", "macOS (Intel)"),
]

# page: decimal point, titles, text for a release candidate, title of the preview, format of dates, text for the preview, and a hint for every file
PAGES = {
    "download.html": (".", "Stable version %s", "Release candidate %s",
        "It has everything that version {number} will have, and only gets bug fixes until then. Please try it, and tell what goes wrong <a href=\"https://github.com/redPanther/ultimate_stunts/issues\">on GitHub</a>. The last stable version is <a href=\"https://github.com/redPanther/ultimate_stunts/releases/latest\">there</a>, too.", "Dev preview", "%Y-%m-%d",
        "The newest state of the development, from {date} (<a href=\"{url}\">{commit}</a>). It is replaced after every change that passes all tests, but nobody has played it for a long time. The versions for macOS come later than the others, and can be older. It uses the same settings and results as the other version.", [
        "Make the file executable and start it. For Ubuntu 22.04, Debian 12 and newer systems.",
        "Installs the game with entries in the start menu. For Windows 10 and newer. Windows warns you, because the program has no paid certificate: choose “More info”, “Run anyway”.",
        "Without an installation: unpack it and start <code>ustunts.exe</code>. The same warning appears.",
        "For FreeBSD 15. Install it as root with <code>pkg install ./</code> and the name of the file; the libraries come with it. Then start <code>ustunts</code>.",
        "For macOS 13.3 or newer. Move the game to Applications. At the first start macOS refuses: allow it in System Settings, “Privacy &amp; Security”.",
        "For Macs with an Intel processor and macOS 13.3 or newer. The first start works like described above.",
    ]),
    "de/download.html": (",", "Stabile Version %s", "Release Candidate %s",
        "Darin ist schon alles, was Version {number} haben wird; bis dahin gibt es nur noch Fehlerkorrekturen. Probier sie aus und melde <a href=\"https://github.com/redPanther/ultimate_stunts/issues\">auf GitHub</a>, was nicht klappt. Dort gibt es auch die <a href=\"https://github.com/redPanther/ultimate_stunts/releases/latest\">letzte stabile Version</a>.", "Dev-Preview", "%d.%m.%Y",
        "Der neueste Stand der Entwicklung, vom {date} (<a href=\"{url}\">{commit}</a>). Er wird nach jeder Änderung ersetzt, die alle Tests besteht, aber noch hat ihn niemand lange gespielt. Die Versionen für macOS kommen später als die anderen und können älter sein. Einstellungen und Ergebnisse sind dieselben wie bei der anderen Version.", [
        "Datei ausführbar machen und starten. Für Ubuntu 22.04, Debian 12 und neuere Systeme.",
        "Installiert das Spiel mit Einträgen im Startmenü. Ab Windows 10. Windows warnt, weil das Programm kein bezahltes Zertifikat hat: „Weitere Informationen“, „Trotzdem ausführen“.",
        "Ohne Installation: entpacken und <code>ustunts.exe</code> starten. Es kommt dieselbe Warnung.",
        "Für FreeBSD 15. Als root mit <code>pkg install ./</code> und dem Dateinamen installieren, die Bibliotheken kommen mit. Danach <code>ustunts</code> starten.",
        "Ab macOS 13.3. Das Spiel in den Ordner Programme ziehen. Beim ersten Start weigert sich macOS: In den Systemeinstellungen unter „Datenschutz &amp; Sicherheit“ erlauben.",
        "Für Macs mit Intel-Prozessor ab macOS 13.3. Der erste Start geht wie oben beschrieben.",
    ]),
}


def main():
    website, packages, version = sys.argv[1:4]
    preview = version == "--preview"
    commit = sys.argv[4] if preview else ""
    mark = "preview" if preview else "downloads"
    begin, end = f"<!-- {mark} -->", f"<!-- /{mark} -->"
    prefix = "UltimateStunts-dev-" if preview else "UltimateStunts-"
    url = URL % ("dev-preview" if preview else "v" + version)
    # A release has all files. In a preview, some can still be missing.
    sizes = {name: os.path.getsize(os.path.join(packages, prefix + name)) for name, _ in FILES
             if not preview or os.path.exists(os.path.join(packages, prefix + name))}

    # First check all pages, so that nothing is changed if one doesn't fit
    texts = {}
    pages = {}
    for page, content in PAGES.items():
        # The website of version 1.0 has only one page
        if not os.path.exists(os.path.join(website, page)): page = page.replace("download", "index")
        pages[page] = content
        with open(os.path.join(website, page), encoding="utf-8") as f:
            texts[page] = f.read()
        if texts[page].count(begin) != 1 or texts[page].count(end) != 1:
            sys.exit(f"{page} has no place for the {mark}")

    for page, (point, title, candidate_title, candidate_text, preview_title, date, preview_text, hints) in pages.items():
        candidate = not preview and "-" in version
        if candidate: title = candidate_title
        lines = [begin, f"  <h3>{preview_title if preview else title % version}</h3>"]
        if candidate: lines.append(f"  <p>{candidate_text.format(number=version.split('-')[0])}</p>")
        if preview:
            text = preview_text.format(date=datetime.date.today().strftime(date), commit=commit[:7],
                                       url="https://github.com/redPanther/ultimate_stunts/commit/" + commit)
            lines.append(f"  <p>{text}</p>")
        lines.append('  <ul class="downloads">')
        for (name, label), hint in zip(FILES, hints):
            if name not in sizes: continue
            size = f"{sizes[name] / 1e6:.1f}".replace(".", point)
            button = "button plain" if preview else "button"
            lines.append(f'    <li><a class="{button}" href="{url}{prefix}{name}">{label}</a> <span>{size} MB. {hint}</span></li>')
        lines += ["  </ul>", f'  <p><a href="{url}SHA256SUMS">SHA256SUMS</a></p>', "  "]
        text = texts[page]
        text = text[:text.index(begin)] + "\n".join(lines) + text[text.index(end):]
        with open(os.path.join(website, page), "w", encoding="utf-8") as f:
            f.write(text)


if __name__ == "__main__":
    main()
