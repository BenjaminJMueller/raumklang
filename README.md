# Raumklang

Sprache: Deutsch, [English](README.en.md)

Raumklang verteilt Klangquellen im Raum auf beliebig aufgestellte Lautsprecher oder binaural auf Kopfhörer. Es ist eine freie App für macOS, Windows und Linux mit zwei Plugins für die DAW. Die App spricht das Audio-Interface direkt an, virtuelle Audiogeräte und andere Routing-Programme sind nicht nötig.

[Neueste Version herunterladen](https://github.com/BenjaminJMueller/Raumklang/releases/latest) für macOS (.dmg), Windows (Setup) und Linux (.tar.gz), dazu die [Hinweise zur Installation](#installation).

![Raumklang, Schritt Lautsprecher: Ring aus acht Lautsprechern mit drei Quellen](docs/screenshots/01-lautsprecher.png)

Raumklang ist eine frühe Version (0.1) und [mit KI entwickelt](#mit-ki-entwickelt). Im Einsatz erprobt ist es mit zwölf Lautsprechern im Ring. Was noch fehlt, steht unter [Grenzen](#grenzen).

## Was Raumklang kann

- Aufbauten von Stereo bis 7.1.4, Ring, Kuppel, Würfel und Donut als Vorlage, oder bis zu 128 frei platzierte Lautsprecher, auch ohne zentralen Hörplatz
- Aufbauten aus CSV-Tabellen und IEM-Layouts, maßstäblicher Grundriss unter der Ansicht
- Bis zu 64 Quellen aus Eingängen des Audio-Interfaces, DAW-Spuren, Audiodateien und Testsignalen
- Panning mit VBAP, DBAP oder Ambisonics 3. Ordnung, passend zum Aufbau gewählt
- Parametrischer EQ je Quelle, je Lautsprecher und für alle Lautsprecher gemeinsam
- Hall mit fünf Raumtypen und getrennter Nachhallzeit für Tiefen, Mitten und Höhen
- Lautsprecher einmessen mit einem Messmikrofon, Positionen auch mit dem LiDAR-Sensor eines iPhones
- Kopfhörer-Wiedergabe mit Kopfmodell, zwei mitgelieferten Kunstköpfen (Neumann KU 100, KEMAR) oder eigenen SOFA-Dateien
- Bewegungsmuster, Doppler-Effekt und Richtwirkung je Quelle
- Szenen mit Überblendzeit
- Subwoofer mit Bassmanagement, 3D-Kompressor und Limiter
- Aufnahme der Lautsprechersignale als WAV
- Oberfläche auf Deutsch und Englisch

<p>
  <img src="docs/screenshots/02-quellen.png" width="49%" alt="Schritt Quellen mit Position, Klang und Bewegung einer Quelle">
  <img src="docs/screenshots/03-raum.png" width="49%" alt="Schritt Raum mit der Nachhallzeit über der Frequenz">
</p>

## Erste Schritte

1. Unter *Lautsprecher* eine Vorlage wählen oder Lautsprecher frei setzen.
2. Unter *Quellen* Quellen hinzufügen und in der Ansicht an ihren Platz ziehen.
3. Unter *Raum* den Hall einstellen.
4. Unter *Ausgabe* das Audiogerät wählen, oder Kopfhörer, wenn gerade keine Lautsprecher da sind.

Beim ersten Start bietet Raumklang eine Demo an, die auch über Kopfhörer funktioniert. Die Hilfe öffnet sich mit F1. Alles Weitere steht im [Handbuch](docs/HANDBUCH.md).

## In der DAW

*Raumklang Quelle* kommt auf jede Spur, die im Raum erklingen soll. Läuft die App, erscheint die Spur dort von selbst und spielt über deren Audio-Interface. Das geht mit bis zu 32 Spuren in jeder DAW, die VST3 oder AU lädt, auch ohne Mehrkanal-Spuren. Position und Klang lassen sich in der DAW automatisieren.

*Raumklang Return* holt die Lautsprechersignale der App zurück in die DAW, etwa für einen Bounce.

DAW und App müssen mit derselben Abtastrate laufen. Mehr dazu im [Handbuch](docs/HANDBUCH.md#in-der-daw), auch zu Stumm und Solo in Logic Pro.

## Installation

### macOS

Ab macOS 11, Apple Silicon und Intel. `Raumklang-<Version>-mac.dmg` öffnen und *Raumklang.app* in *Programme* ziehen. Die Plugins (AU und VST3) installiert die App beim ersten Start selbst.

Raumklang ist noch nicht von Apple beglaubigt. Beim ersten Start deshalb *Systemeinstellungen → Datenschutz & Sicherheit → Dennoch öffnen* wählen, bis macOS 14 genügt ein Rechtsklick auf die App und *Öffnen*.

### Windows

Ab Windows 10, 64 Bit. `Raumklang-<Version>-Windows-Setup.exe` starten. Das Setup installiert App und VST3-Plugins und fragt dafür nach Administratorrechten. Meldet Windows „Der Computer wurde durch Windows geschützt“, auf *Weitere Informationen → Trotzdem ausführen* klicken.

Mehrkanal-Interfaces unter *Ausgabe → Treiber* mit ASIO öffnen, dann ist jeder Kanal einzeln verfügbar.

### Linux

x86_64, ab Ubuntu 24.04, Debian 13 oder Fedora 40. `Raumklang-<Version>-Linux-x86_64.tar.gz` entpacken und im Ordner `./install.sh` ausführen, ohne Administratorrechte. Die VST3-Plugins kommen nach `~/.vst3`.

### Updates

Auf macOS und Windows sucht Raumklang bei jedem Start nach einer neuen Version und installiert sie nach Rückfrage, samt Plugins. Unter Linux die neue Version herunterladen und `install.sh` erneut ausführen.

## Grenzen

- Ohne laufende App gibt *Raumklang Quelle* einen Kanal pro Lautsprecher aus. Das geht nur in DAWs mit Mehrkanal-Spuren und bis 64 Lautsprecher.
- Stumm und Solo der DAW wirken nicht auf Spuren, die über die App laufen. Das Plugin hat dafür eigene, automatisierbare Tasten.
- Es gibt noch keine OSC-Fernsteuerung, keine Ambisonics-Eingänge, kein Head-Tracking und keinen EQ-Vorschlag aus der Einmessung.
- Die iPhone-App ist noch nicht auf einem echten Gerät erprobt und muss mit Xcode selbst installiert werden.

Was geplant ist, steht in der [Roadmap](docs/ROADMAP.md), was sich geändert hat, in den [Änderungen](CHANGELOG.md).

## Hintergrund

Raumklang ist in der Lehre entstanden. In Seminaren und Installationen wechseln die Aufbauten von Projekt zu Projekt: ein Ring im Seminarraum, eine Kuppel, Lautsprecher um eine Mittelsäule. Studierende arbeiten dort auf ihren eigenen Rechnern, oft zum ersten Mal mit mehr als zwei Kanälen. Eine Sitzung soll mit Klang im Raum beginnen, nicht mit dem Einrichten von Treibern und virtuellen Audiogeräten. Und sie soll nicht abstürzen, auch nicht bei Gerätewechseln oder fehlerhaften Plugins.

## Mit KI entwickelt

Programmcode, Tests und Dokumentation hat [Claude Code](https://claude.com/claude-code) geschrieben, ein KI-Programmierwerkzeug von Anthropic. Von mir kommen die Idee, die Anforderungen aus der Lehre, die Vorgaben zur technischen Umsetzung, die Gestaltung der Bedienung und die Hörtests an echten Aufbauten.

Panning, Hall und Kopfhörer-Wiedergabe folgen veröffentlichten Verfahren. Jede Änderung durchläuft automatische Tests auf macOS, Windows und Linux. Beides ist unter [Technik](docs/TECHNIK.md) beschrieben. Beiträge der KI sind in der Versionsgeschichte als Co-Autor gekennzeichnet.

Wer einen Fehler findet oder eine Formel anders kennt, schreibt am besten ein [Issue](https://github.com/BenjaminJMueller/Raumklang/issues).

## Dokumente

| | |
|---|---|
| [Handbuch](docs/HANDBUCH.md) | Bedienung, Einmessen, Plugins, Fehlersuche |
| [Technik](docs/TECHNIK.md) | Verfahren, Tests, Selbst bauen, Literatur |
| [Raumklang Messen](ios/README.md) | iPhone-App zum Einmessen |
| [Roadmap](docs/ROADMAP.md) | Geplante Funktionen |
| [Änderungen](CHANGELOG.md) | Was neu ist |

## Lizenz

Raumklang steht unter der [GNU AGPLv3](LICENSE.md) und baut auf [JUCE](https://juce.com) auf. Weitere Bestandteile und ihre Lizenzen stehen in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
