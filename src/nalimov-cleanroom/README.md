# Nalimov-Tablebases – Clean-Room-Implementierung

Zugriff auf Nalimov-Endspieldatenbanken (Distanz bis Matt, 3–6 Steine, `.nbw.emd`/`.nbb.emd`,
auch geteilte und unkomprimierte Dateien), multithreading-fest und ohne Code aus der
Original-Implementierung von Eugene Nalimov und Andrew Kadatch.

## Wie der Code entstanden ist

Die Arbeit lief in drei getrennten Schritten. Der Clean Room liegt zwischen dem ersten und dem
zweiten Schritt.

### 1. Die Spezifikation – aus dem Spike-Code erzeugt

`spec/nalimov-format.md` und die Referenzdaten (siehe unten) hat **Claude Opus 5.5** aus dem
Nalimov-Code erzeugt, der in Volkers alte Engine Spike eingebaut ist (`egtb.cpp`). Die
Spezifikation beschreibt nur das Format: welche Datei eine Stellung enthält, wie die Dateien
dekodiert werden, wie aus einer Stellung ein Index wird und wie aus dem gespeicherten Wert die
Distanz bis Matt. Wie Dateien geöffnet, gecacht oder zwischen Threads geteilt werden, beschreibt
sie bewusst nicht. Ihr Vokabular folgt Qaplas Bitbase-Code (`Square`, `File`, `Rank`,
Map-Operationen, Index).

Zur Spezifikation gehören Referenzdaten, die mit dem Originalcode erzeugt wurden: Index und Wert
von Stellungen aller Tabellenklassen, einzelne dekodierte Blöcke, Prüfsummen ganzer Dateien.
`spec/tables.csv` (Anhang der Spezifikation, alle 440 Tabellen) liegt hier; die übrigen
Referenzdaten (`spec/reference/`, 31 MB) sind nur im eigenständigen Repository, siehe unten.

### 2. Die Implementierung – nur aus der Spezifikation

Den Code hat danach ebenfalls **Claude Opus 5.5** geschrieben (Claude Code, 2026-12-08), in einer
Sitzung, die ausschließlich die Spezifikation und die Referenzdaten als Grundlage hatte. Die
Vorgabe war ausdrücklich, keinen Nalimov-Code zu holen oder zu lesen; der Zugang zum Original
wurde erst freigegeben, als die Implementierung fertig war und alle Tests bestand. Dieser Stand
ist Commit `bc6e4c9` (2026-12-08 13:14) im Repository `nalimov-cleanroom` (lokal, neben dieser
Arbeitskopie).

Eine Einschränkung gehört zur Ehrlichkeit dazu: Öffentlich verfügbarer Nalimov-Code kann in den
Trainingsdaten des Modells enthalten sein. Herangezogen wurde er nicht, und der Code folgt in
Aufbau und Benennung der Spezifikation und Qapla, nicht dem Original.

### 3. Der Vergleich mit dem Original – als Black Box

Erst nach `bc6e4c9` wurde der Originalcode verwendet (`../Nalimov/legacy/core/tbindex.cpp`, aus
Spikes `egtb.cpp`), und nur über seine C-Schnittstelle als Black Box: gleiche Stellungen in beide
Implementierungen, Index, Werte und Geschwindigkeit verglichen (Commit `bff5300`). Der
Originalcode ist nicht Teil des Repositorys und nicht dieses Verzeichnisses. Die Dateien der
Implementierung sind seit `bc6e4c9` unverändert.

## Was aus Qapla übernommen wurde

| aus Qapla | wofür |
|---|---|
| `bitbase/cluster-cache.h` (ClusterCache) | Vorlage für den gemeinsamen Block-Cache `block-cache.h`: getrennter Datenpool, lock-freies Lesen, Stripe-Locks für Schreiber. Geändert: echter Seqlock mit Versionszähler statt doppelter Key-Prüfung (ABA-Problem, Speicherordnung auf ARM), 8-fach assoziativ mit CLOCK-Ersetzung statt bis zu 100 Proben |
| `src/syzygy/tbprobe.cpp` (TBFile) | Datei-Mapping `filemap.cpp` (mmap bzw. Windows-Mapping) |
| `src/syzygy/tbprobe.h` | Form der Schnittstelle: `TbPosition` mit denselben Piece-Codes, `setPath` mit plattformüblichem Trenner, jedes Verzeichnis wird einmal gelesen |
| `src/syzygy/tablebase.h` | Vorlage für `nalimov-tablebase.h`: UCI-Optionen über `UciOptionProvider` |
| Bitbase-Code (`BitbaseIndex::mapSquare` u. a.) | nur indirekt, als Vokabular der Spezifikation |
| Movegenerator, Syzygy-Schicht | nur in den Tests des eigenständigen Repositorys (FEN, Zufallsstellungen, Retro-Konsistenz, Vergleich mit Syzygy) |

## Dateien

| Datei | Inhalt |
|---|---|
| `nalimov.h` | Schnittstelle: `setPath`, `probe`, `release`, `maxCardinality`, `setCacheSize`, `cacheStats` |
| `nalimov-tablebase.h` | Engine-Seite: die UCI-Optionen `NalimovPath` und `NalimovCache` |
| `tables.*`, `registry.inc` | Register der 440 Tabellen, Material → Tabelle und Orientierung (Spec 2) |
| `index.*` | Indexberechnung aller Klassen T21 … T42 inkl. en passant (Spec 4) |
| `table-file.*` | EMD-Container, kanonischer Huffman, Kopien, Blockoffsets; unkomprimierte Dateien (Spec 3) |
| `block-cache.h` | gemeinsamer Cache dekodierter 8-KB-Blöcke |
| `filemap.*` | Read-only-Mapping einer Datei |
| `nalimov.cpp` | Verzeichnis-Scan (alle Schreibweisen aus Spec 2.5), Öffnen beim ersten Zugriff, Probe, Werte (Spec 5) |
| `nalimov-internal.h` | Einzelschritte der Probe (Tabelle, Index, gespeicherter Eintrag), für Tests |
| `spec/nalimov-format.md`, `spec/tables.csv` | die Spezifikation und ihr Tabellenanhang |
| `tools/gen-registry.py` | erzeugt `registry.inc` aus `spec/tables.csv` |

`registry.inc` neu erzeugen (vom Repository-Wurzelverzeichnis aus):

```
python3 src/nalimov-cleanroom/tools/gen-registry.py src/nalimov-cleanroom/spec/tables.csv src/nalimov-cleanroom/registry.inc
```

Gegenüber dem eigenständigen Repository ist nur ein Include-Pfad geändert (`nalimov.h` statt
`nalimov/nalimov.h`); `nalimov-tablebase.h` ist neu. **Nicht** kopiert wurden die Tests
(`test/refcheck.cpp`, `test/tbcheck.cpp`, `compare/compare-original.cpp`): Sie haben je ein eigenes
`main`, und das Makefile übersetzt jede `.cpp`-Datei unter dem Repository. Ebenfalls nicht kopiert
sind die Referenzdaten (`spec/reference/`). Tests, Referenzdaten und das CMake-Projekt bleiben in
`nalimov-cleanroom`.

## Schnittstelle und Threads

```cpp
QaplaNalimov::setPath("tb/3-4-5:tb/6");          // ';' unter Windows
QaplaNalimov::TbPosition pos{ ... };              // Steine in beliebiger Reihenfolge, epSquare aus der FEN
QaplaNalimov::ProbeResult r = QaplaNalimov::probe(pos);
// r.status == Ok: r.outcome Win/Draw/Loss, r.plies = Halbzüge bis Matt (Win ungerade, Loss gerade)
```

- `probe` darf von beliebig vielen Threads gleichzeitig aufgerufen werden. `setPath`, `release`
  und `setCacheSize` nicht, solange eine Probe läuft (wie bei Qaplas Syzygy-Schicht).
- Dateien werden beim ersten Zugriff gemappt (Double-Checked Locking mit Mutex pro Datei); danach
  ist jeder Zugriff lesend auf unveränderliche Daten.
- Dekodierte Blöcke liegen in einem gemeinsamen Cache (Standard 64 MB). Lesen ist lock-frei, nur
  das Einfügen sperrt einen von 256 Stripes. Ein Miss dekodiert in einen thread-lokalen Puffer.
  Cachegröße 0: jeder Zugriff dekodiert nur bis zum benötigten Eintrag.
- Ein übergebenes en-passant-Feld wird nur verwendet, wenn wirklich ein Bauer der Seite am Zug
  schlagen kann (Spec 4.10).
- Nicht indizierbare Stellungen (Könige benachbart, Bauer auf Reihe 1/8, Seite nicht am Zug im
  Kontaktschach …) liefern `Status::Invalid`, Einträge ohne Wert `Status::Broken`. Fernschach der
  Seite nicht am Zug wird nicht geprüft – solche Stellungen darf man nicht abfragen.

## UCI-Optionen

Die UCI-Spezifikation definiert für Nalimov-Tabellen zwei Optionen; `nalimov-tablebase.h` meldet
sie, eingetragen in `search/boardadapter.h` neben den Syzygy-Optionen:

| Option | Typ | Bedeutung |
|---|---|---|
| `NalimovPath` | string | Verzeichnisse der Tabellen, getrennt durch `;` (so die UCI-Spezifikation, auf allen Systemen; außerhalb Windows wird `;` intern zu `:`). Leer oder `<empty>`: keine Tabellen. |
| `NalimovCache` | spin, Standard 64, 0 … 65536 | Größe des Block-Caches in MB |

Nach dem Setzen des Pfads meldet die Engine z. B.
`info string nalimov tablebases: 152 tables in 309 files, up to 6 pieces`.

Die Suche fragt die Tabellen noch nicht ab; die Optionen laden sie nur.

## Prüfung

Alle Tests laufen im eigenständigen Repository `nalimov-cleanroom` (2026-12-08, Apple M-Serie):

| Test | Umfang | Fehler |
|---|---|---|
| Register und Indexbereiche | 440 Tabellen | 0 |
| Index ohne Tabellendatei (Referenzdaten) | 339.778 Stellungen, alle Klassen, en passant | 0 |
| Werte (gespeicherter Eintrag, 16-Bit-Wert, Ergebnis) | 284.374 Stellungen inkl. 7 kppkp-Sonderfälle | 0 |
| Einzelblöcke | 78.192 Blöcke | 0 |
| ganze Dateien (Prüfsummen) | 309 Dateien, 70,5 GB dekodiert | 0 |
| Retro-Konsistenz (Wert = bester Wert über alle Züge, Qaplas Movegenerator) | 3.027.095 Stellungen, 152 Tabellen | 0 |
| Gewinn/Remis/Verlust gegen Syzygy (Qaplas Syzygy-Schicht) | 3.040.000 Stellungen | 0 |
| Stress (bis 16 Threads, Cache 1 MB … 256 MB) gegen Einzelthread-Werte | > 20 Mio. Probes | 0 |
| ThreadSanitizer | Stress mit 1 MB und 256 MB Cache | keine Meldung |

Vergleich mit dem Original (nach `bc6e4c9`, Black Box):

| Test | Umfang | Abweichungen |
|---|---|---|
| Tabelle, Seitendatei und Index, alle 440 Tabellen | 22 Mio. Stellungen, davon 180.000 mit en passant | 0 |
| Werte aller vorhandenen Tabellen | 3,04 Mio. Stellungen, davon 16.000 mit en passant | 0 |
| die sieben kppkp-Sonderfälle | 14 Stellungen | 0 |

Geschwindigkeit, gleiche Stellungen, je 64 MB Cache, Mikrosekunden pro Probe und Thread:

| Fall | Threads | Original | Clean Room |
|---|---|---|---|
| fast nur Cache-Misses | 1 | 17,4 | 16,4 |
| | 8 | 33,5 | 17,8 |
| fast nur Treffer | 1 | 0,073 | 0,073 |
| | 8 | 5,3 | 0,12 |
| | 16 | 9,6 | 0,14 |

Mit einem Thread sind beide gleich schnell. Mit mehreren Threads bremsen im Original die Locks der
LRU-Listen; die Clean-Room-Version skaliert fast linear.

Einbindung in Qapla: Der EPD-Lauf `test/epd/epd-wmtest-depth.ini` ergibt vor und nach der
Einbindung dieselbe Knotenzahl (113104288).

## Noch nicht geprüft

- Geteilte Tabellen nur an kbbkbp (9 Extents), weil keine weiteren vorliegen.
- Unkomprimierte Dateien und die alternativen Schreibweisen (`_nbw.emd`, `_nbw_emd`, 8.3) nur an
  nachgebauten Dateien (selbst entpackte Tabellen bzw. Symlinks).
