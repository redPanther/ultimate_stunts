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

## Sprache

Beim ersten Start fragt das Spiel, ob es Deutsch oder Englisch sein soll. Später lässt
sich das unter „Einstellungen – Spiel“ jederzeit umstellen, auch ohne Neustart.
Französisch, Niederländisch, Ungarisch und Portugiesisch sind nur teilweise übersetzt.

Neue Texte im Code stehen auf Englisch in `_("...")`. `python3 tools/translations.py`
überträgt sie nach `po/`; nach dem Übersetzen in `po/de.po` das Skript noch einmal
starten. Ein Test achtet darauf, dass Deutsch vollständig ist.

## Spielen

- **Schnelles Rennen:** Strecke, Auto, Gegner, Tageszeit und Wetter wählen und losfahren,
  entweder um die beste Zeit oder um **Stunt-Punkte** auf Zeit.
- **Karriere:** mit 10 000 $ anfangen, Autos kaufen, reparieren und tunen, Preisgeld
  gewinnen und durch vier Ligen aufsteigen. Schäden bleiben, bis sie bezahlt sind.
- **Meisterschaft:** vier Pokale mit Punktewertung gegen fünf Gegner. Eine laufende
  Meisterschaft wird gespeichert.
- **Zufallsstrecken:** unter „Strecke auswählen“. Ein Computerfahrer testet jede neue
  Strecke, bevor sie angeboten wird.
- **Streckeneditor:** ebenfalls dort, mit Probefahrt auf Knopfdruck (T).
- **Geisterauto:** Die eigene Bestfahrt auf jeder Strecke fährt durchsichtig mit
  (gespeichert im Speicherordner; getrennt nach Fahrverhalten und Regen).

### Fahrverhalten

Unter „Einstellungen – Spiel“ gibt es vier Stufen, jede mit eigenen Bestzeiten:

| Stufe | |
|---|---|
| Klassisch | wie in älteren Versionen, die Autos rutschen fast nie |
| Arcade | viel Haftung, leichte Drifts |
| Sport (Standard) | realistische Reifen mit Fahrhilfen |
| Simulation | keine Fahrhilfen |

Driften: einlenken und kurz die Handbremse ziehen. Erde, Eis und Gras haben jeweils
eigene Haftung.

### Stunts

Punkte gibt es für Sprünge, Loopings, Korkenzieher, Wandfahrten, Drifts und Drehungen
in der Luft. Mehrere Stunts kurz nacheinander zählen als Kombination bis zu fünffach.
Eine schlechte Landung gibt keine Punkte. Drehen in der Luft: Handbremse halten und
lenken (Fassrolle) oder Gas und Bremse benutzen (Überschlag). Nur im klassischen
Fahrverhalten geht das nicht.

## Steuerung

| | Tastatur (Spieler 1) | Gamepad |
|---|---|---|
| Gas, Bremse / rückwärts | Pfeil hoch, runter | RT, LT |
| Lenken | Pfeil links, rechts | linker Stick oder Steuerkreuz |
| Handbremse, in der Luft: Drehen | Leertaste | A |
| Zurück auf die Strecke | Rücktaste | B |
| Hoch-, herunterschalten | `;`, `/` | RB, LB |
| Kamera wechseln | rechte Umschalttaste | Y |
| Hupe | Eingabetaste | X |
| Pause, Rennen beenden | P, Esc | Start, Back |

Alles lässt sich unter „Einstellungen – Steuerung“ ändern.

Im Streckeneditor: Pfeiltasten oder Klick zum Bewegen, Eingabetaste oder zweiter Klick
zum Setzen, R zum Drehen, Tab für das nächste Teil, Entf zum Löschen, Mausrad zum Zoomen.
Mit dem Gamepad: A setzen, X drehen, Y nächstes Teil, Back rückgängig, Start Probefahrt,
rechter Stick Kamera.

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
