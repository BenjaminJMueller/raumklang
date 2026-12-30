# Roadmap

Stabilität geht vor neuen Funktionen. Eine Funktion gilt erst als fertig, wenn ihre Tests auf macOS, Windows und Linux laufen. Termine gibt es nicht, Vorschläge und Fehler gern als [Issue](https://github.com/BenjaminJMueller/Raumklang/issues).

## In Arbeit

- Stumm und Solo der Spuren aus Logic Pro in der App übernehmen (Mackie Control). Der Test in Logic steht noch aus.

## Geplant

Steuerung und Anschluss

- OSC-Fernsteuerung für Position, Pegel und Breite, kompatibel zu ADM-OSC
- Ambisonics-Eingänge (1. bis 3. Ordnung), Ambisonics als Ausgang und Aufnahme
- Stereo-Mischung als eigene Ausgabe und als zusätzliche Aufnahme

Quellen und Panning

- Direktausgänge: eine Quelle unverändert auf einen bestimmten Lautsprecher
- Panning-Verfahren je Quelle wählbar
- Breite getrennt nach horizontal und vertikal
- Bis 256 Lautsprecher und Quellen

Lautsprecher und Raum

- Lautsprechergruppen, gemeinsam verschieben und drehen
- EQ je Lautsprecher aus der Einmessung vorschlagen
- Mehrere Hall-Zonen, frühe Reflexionen abhängig von der Quellposition

Kopfhörer

- Interpolation zwischen den gemessenen HRTF-Richtungen
- Head-Tracking

## Vor Version 1.0

- App und Plugins für macOS signiert und notarisiert, Setup für Windows signiert
- *Raumklang Messen* auf echten Geräten erprobt
- Beispiele für gängige Aufbauten im Handbuch
- Erprobung an weiteren Mehrkanal-Aufbauten

Was schon umgesetzt ist, steht in den [Änderungen](../CHANGELOG.md).
