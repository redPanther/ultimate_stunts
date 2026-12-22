# Ultimate Stunts

Ein 3D-Rennspiel mit Loopings, Sprungschanzen und Streckeneditor, ein Remake
des DOS-Klassikers *Stunts* (1990).

Dieses Repository setzt das Originalprojekt von CJP und anderen fort
([SourceForge](https://sourceforge.net/projects/ultimatestunts/), letzter Stand
0.7.8, SVN r300 vom Januar 2017). Ziel ist, das Spiel auf heutigen Systemen
lauffähig zu halten, zu modernisieren und weiterzuentwickeln.

## Bauen (Ubuntu/Debian)

```bash
sudo apt install build-essential cmake pkg-config gettext \
  libsdl2-dev libsdl2-image-dev libgl-dev \
  libopenal-dev libalut-dev libvorbis-dev
```

```bash
cmake -S . -B build
cmake --build build -j
```

Ohne `libvorbis-dev` baut das Spiel ebenfalls, dann aber ohne Musik.

## Starten

Aus dem Projektverzeichnis:

```bash
./build/bin/ustunts
```

| Programm | Zweck |
|---|---|
| `ustunts` | das Spiel |
| `ustuntstrackedit` | Streckeneditor |
| `ustunts3dedit` | Editor für 3D-Modelle (Kommandozeile) |
| `ustuntsserver` | Server für Netzwerkspiele |
| `ustuntsai` | leerer Platzhalter, war als KI-Client gedacht |

## Spielen

- **Schnelles Rennen:** Strecke, Auto, Gegner, Tageszeit und Wetter wählen und losfahren.
- **Meisterschaft:** drei Pokale mit Punktewertung gegen fünf Gegner.
- **Geisterauto:** Die eigene Bestfahrt auf jeder Strecke fährt durchsichtig mit
  (gespeichert als `tracks/*.ghost` im Speicherordner; Regenrennen getrennt).

## Steuerung

| | Tastatur (Spieler 1) | Gamepad |
|---|---|---|
| Gas, Bremse / rückwärts | Pfeil hoch, runter | RT, LT |
| Lenken | Pfeil links, rechts | linker Stick oder Steuerkreuz |
| Zurück auf die Strecke | Rücktaste | B |
| Hoch-, herunterschalten | `;`, `/` | RB, LB |
| Kamera wechseln | rechte Umschalttaste | Y |
| Hupe | Eingabetaste | X |
| Pause, Rennen beenden | P, Esc | Start, Back |

Alles lässt sich unter „Einstellungen – Steuerung“ ändern.

## Tests

```bash
ctest --test-dir build -j
```

Der Code ist C++20 und lässt sich mit GCC und Clang ohne Warnungen übersetzen. Auf
GitHub gelten Warnungen als Fehler; lokal geht das mit `-DWARNINGS_AS_ERRORS=ON`.

Die Tests lassen den Computergegner ohne Fenster und im Zeitraffer fahren: über
jede Strecke und mit jedem Auto. GitHub führt sie bei jedem Push aus, einmal
normal und einmal mit Speicherprüfung (ASan/UBSan).

## Aufbau

| Ordner | Inhalt |
|---|---|
| `shared/` | Grundlagen: Dateien, Mathematik, Konfiguration |
| `simulation/` | Fahrphysik, Kollision, Spielregeln, Netzwerk |
| `graphics/` | OpenGL-Renderer und Menüoberfläche |
| `ultimatestunts/`, `trackedit/`, `stunts3dedit/`, `stuntsserver/`, `stuntsai/` | die Programme |
| `data/` | Autos, Strecken, Texturen, Klänge, Übersetzungen |
| `doc/` | Originaldokumentation |

Das alte Autotools-System (`configure.ac`, `Makefile.am`) liegt nur noch als
Referenz bei. Es kennt SDL2 nicht, gebaut wird mit CMake.

## Lizenz

GPL Version 2, siehe [LICENSE](LICENSE). Herkunft der Spieldaten, soweit
bekannt: [data/licenses.txt](data/licenses.txt).
