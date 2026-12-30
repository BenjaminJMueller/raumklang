# Handbuch

Sprache: Deutsch, [English](HANDBUCH.en.md)

Die App ist in vier Schritte gegliedert: Lautsprecher, Quellen, Raum und Ausgabe. Eine Kurzfassung steht auch in der App unter *Hilfe* (?) oder mit F1. Hinter jeder Überschrift mit (i) steht eine Erklärung.

- [Lautsprecher](#lautsprecher)
- [Quellen](#quellen)
- [Raum](#raum)
- [Ausgabe](#ausgabe)
- [Szenen und Projekte](#szenen-und-projekte)
- [Lautsprecher einmessen](#lautsprecher-einmessen)
- [In der DAW](#in-der-daw)
- [Fehlersuche](#fehlersuche)

## Lautsprecher

Eine Vorlage wählen (Stereo, Quadrofonie, 5.1, 7.1.4, Ring, Kuppel, Würfel, Donut) oder die Lautsprecher in der Ansicht frei ziehen. Der Donut besteht aus einem Innenring, der nach außen strahlt, und einem Außenring, der nach innen strahlt. Das Publikum steht dazwischen.

Abstand und Azimut gelten vom Hörplatz aus. 0° ist vorne, positive Winkel liegen links. Für jeden Lautsprecher lassen sich außerdem Name, Ausgang, Ausrichtung, Pegel und Verzögerung einstellen. Umbenennen, Duplizieren, Abschalten, Entfernen und die Markierung als Subwoofer stehen in der Seitenleiste unter ⋯ oder im Rechtsklick-Menü.

Unter *Lautsprecherliste* liest Raumklang Tabellen als CSV und Layouts der IEM-Plugins (JSON), auch per Drag-and-drop. Die Tabelle hat eine Zeile je Lautsprecher und Überschriften für Name, x, y, z oder Azimut, Elevation, Abstand. Der Nullpunkt ist der Hörplatz auf Ohrhöhe, x zeigt nach rechts, y nach vorne, z nach oben. Ohne Angabe gelten Meter, sonst zählt die Einheit in der Überschrift, etwa `x (mm)`. *Liste sichern* schreibt den Aufbau als CSV, die Datei eignet sich auch als Vorlage.

Unter *Grundriss* liegt ein Bild (PNG oder JPEG) unter der Ansicht von oben. Für den Maßstab wählt man *Maßstab festlegen*, zieht eine bekannte Strecke im Bild nach und gibt ihre Länge ein. *Seitlich*, *Nach vorne* und *Drehung* bringen das Bild an seinen Platz. Liegt die Bilddatei im Ordner des Projekts, findet Raumklang sie auch auf einem anderen Rechner.

M und S schalten einzelne Lautsprecher stumm oder solo. Das Panning ändert sich dabei nicht.

Raumklang prüft den Aufbau und wählt das Panning-Verfahren. Stehen die Lautsprecher unterschiedlich weit weg, gleicht *Laufzeit und Pegel ausgleichen* das anhand der Abstände im Layout aus.

## Quellen

Eine Quelle ist ein Eingang des Audio-Interfaces, eine DAW-Spur, eine Audiodatei oder ein Testsignal (rosa Rauschen, Sinuston, Klicks). Sie lässt sich in der Ansicht ziehen oder über Azimut, Elevation und Abstand setzen. Ein Doppelklick auf einen Regler setzt ihn zurück, ein Doppelklick auf den Wert erlaubt die Eingabe.

Zum Klang gehören Pegel, Breite, Hall-Send, Sub-Send und Distanzeffekt. Der EQ einer Quelle hat sechs Bänder und wirkt auch auf Hall-Send und Sub-Send. Band 1 ist als Hochpass vorbereitet. Unter *Abstrahlverhalten* bekommt die Quelle eine Richtwirkung und eine Ausrichtung. Zeigt sie vom Hörplatz weg, wird der Direktschall leiser und dumpfer.

Audiodateien (WAV, AIFF, FLAC, Ogg, MP3) spielt Raumklang ohne DAW. Dateien im Fenster ablegen oder unter *Eingang* „Audiodatei …“ wählen. Beim Ablegen entsteht je Kanal eine Quelle. Alle Dateien starten gemeinsam und bleiben aufs Sample zusammen. Wiedergabe und Stopp liegen oben neben der Aufnahme, die Leertaste startet und pausiert. Mit *Schleife* läuft eine Datei endlos, sonst einmal. *Beim Öffnen abspielen* startet die Wiedergabe mit dem Projekt, etwa für Installationen. Das Projekt speichert den Ort der Dateien, nicht deren Inhalt. Liegen sie im selben Ordner wie das Projekt, findet Raumklang sie auch auf einem anderen Rechner.

Unter *Bewegung* läuft die Quelle von selbst: Kreisbahn, Acht, Pendel, Spirale, Auf und ab oder Zufällig. Jedes Muster beginnt an der aktuellen Position. Der Doppler-Effekt ist je Quelle zuschaltbar.

## Raum

Alle Quellen teilen sich einen Hall. Wie viel eine Quelle dorthin abgibt, regelt ihr Hall-Send. Raumtypen sind Studio, Kammer, Saal, Kirche und Platte.

Die Nachhallzeit für Tiefen, Mitten und Höhen lässt sich direkt in der Kurve ziehen. Dazu kommen Raumgröße, Pre-Delay und die Anteile von frühen Reflexionen, Cluster und Nachhall. Der Zeitverlauf darunter zeigt, wie der Hall nach dem Direktschall einsetzt.

## Ausgabe

Hier stehen Audiogerät, Abtastrate, Puffer und das Routing der Lautsprecher auf die Ausgänge. *Lautsprecher einzeln anspielen* hilft beim Prüfen der Verkabelung. Wird das Audio-Interface ab- und wieder angesteckt, öffnet die App es von selbst neu.

*Hören über* bestimmt, wohin Raumklang spielt. *Lautsprecher* gibt jeden Lautsprecher über seinen Ausgang am Audio-Interface aus. *Kopfhörer, Anlage* bildet die eingerichteten Lautsprecher binaural nach, jeden aus seiner Richtung. So lässt sich ein Mix ohne die Anlage vorbereiten. *Kopfhörer, frei* rechnet die Quellen direkt binaural um den Kopf, unabhängig vom Layout.

Unter *HRTF* steht die Wahl zwischen dem eingebauten Kopfmodell, den Kunstköpfen KU 100 und KEMAR und einer eigenen SOFA-Datei. Die Datei lässt sich auch auf das Fenster ziehen. Liegt sie im selben Ordner wie das Projekt, findet Raumklang sie auch auf einem anderen Rechner.

Ein parametrischer EQ mit sechs Bändern steht je Lautsprecher im Schritt *Lautsprecher* und für alle Lautsprecher gemeinsam hier. Beide wirken nur bei der Ausgabe über Lautsprecher. Punkte in der Kurve lassen sich ziehen, ein Doppelklick schaltet ein Band ein oder aus. Als Filter stehen Glocke, Low Shelf, High Shelf, Hochpass und Tiefpass zur Wahl.

Der 3D-Kompressor regelt alle Lautsprecher gemeinsam, damit die räumliche Abbildung erhalten bleibt. Danach begrenzt der Limiter jeden Ausgang.

Ein Subwoofer bekommt nur Signal von Quellen, deren Sub-Send aufgezogen ist. Trennfrequenz (40 bis 200 Hz) und Sub-Pegel stehen hier. Mit *Bassmanagement* bekommen die Hauptlautsprecher einen Hochpass, der Bass kommt dann nur aus dem Subwoofer.

Der rote Knopf oben rechts nimmt die Lautsprechersignale nach Kompressor und Limiter auf, als WAV mit 32 Bit Gleitkomma. Unter *Aufnahme* stehen eine Mehrkanal-Datei oder eine Monodatei je Lautsprecher zur Wahl. Bei Kopfhörer-Ausgabe entsteht eine Stereodatei.

## Szenen und Projekte

Eine Szene speichert den Mix: Position, Pegel, Breite und Hall-Send jeder Quelle, die Positionen der DAW-Spuren und den Raum. Ein Klick auf eine Szene blendet in der eingestellten Zeit dorthin. *Aktualisieren* überschreibt die aktive Szene, Umbenennen, Überblendzeit und Löschen stehen im Rechtsklick-Menü.

Projekte werden automatisch gesichert, alle Schritte lassen sich mit ⌘Z oder Strg+Z rückgängig machen. Unter macOS öffnen sich Projektdateien (`.raumklang`) per Doppelklick.

## Lautsprecher einmessen

Beide Wege enden in einer Vorschau. Die bisherige Position ist gestrichelt, die gemessene ausgefüllt. *Übernehmen* schreibt das Ergebnis ins Layout, *Rückgängig* nimmt es zurück.

<p>
  <img src="screenshots/04-einmessen.png" width="49%" alt="Einmessen mit Mikrofon, Messpunkte in der Draufsicht">
  <img src="screenshots/05-einmessen-ergebnis.png" width="49%" alt="Ergebnis der Messung mit alter und neuer Position">
</p>

### Mit Mikrofon

Im Schritt *Lautsprecher* unter *Einmessen* auf *Mit Mikrofon einmessen* klicken. Gebraucht wird ein Messmikrofon mit Kugelcharakteristik auf Ohrhöhe. Jeder Lautsprecher spielt nacheinander einen Sweep.

*Schnell* gleicht mit einem Messpunkt Laufzeit und Pegel an. *Mit Positionen* bestimmt mit 4 bis 12 Messpunkten (Standard 8) auch, wo die Lautsprecher stehen. Raumklang zeigt, wo das Mikrofon als Nächstes hin muss, und rechnet die Latenz des Audio-Interfaces heraus.

Vertauschte Kabel, stumme Lautsprecher und ein übersteuerter Eingang werden gemeldet. Die Ausrichtung der Lautsprecher misst dieses Verfahren nicht.

In der Simulation eines Rings mit 3 m Radius liegen die Positionen bei 8 Messpunkten im Mittel 4 cm daneben, höchstens etwa 15 cm. Bei 5 Punkten ist es etwa doppelt so viel. Ein mit Zollstock oder Laser gemessener Abstand macht es genauer. Raumklang zeigt die Genauigkeit für jeden Lautsprecher an.

### Mit dem iPhone

*Raumklang Messen* läuft auf iPhones und iPads mit LiDAR und erfasst Position und Ausrichtung. Nacheinander auf den Hörplatz, die Richtung „vorne“ und jeden Lautsprecher zielen und jeweils *Setzen* tippen. Die Datei per AirDrop, Mail oder Cloud auf den Rechner schicken und auf das Raumklang-Fenster ziehen. Installation und Einzelheiten stehen in der [Anleitung zur iPhone-App](../ios/README.md).

Laufzeit und Pegel misst das iPhone nicht. Dafür danach mit dem Mikrofon im Modus *Schnell* messen.

## In der DAW

### Raumklang Quelle

Das Plugin kommt auf jede Spur, die im Raum erklingen soll. Läuft die App, erscheint die Spur dort unter *Aus der DAW* und spielt über das Audio-Interface der App. Die Spur in der DAW bleibt dabei still. Bis zu 32 Spuren gleichzeitig sind möglich.

Position, Breite, Pegel, Hall-Send, Sub-Send, Stumm und Solo sind automatisierbar. Änderungen in der App nimmt die DAW als Automation auf.

Unter *Bewegung* bietet das Plugin Kreis, Wirbel, Acht, Pendel, Auf und ab und Zufall, synchron zum Songtempo. Einstellbar sind die Dauer einer Runde (1/4 bis 32 Takte), die Weite und die Richtung. Weil die Bewegung nur von der Songposition abhängt, klingt ein Bounce wie die Wiedergabe.

Ohne laufende App gibt das Plugin einen Kanal pro Lautsprecher aus. Die Spur braucht dann so viele Kanäle wie das Layout Lautsprecher.

### Raumklang Return

Das Plugin holt die Lautsprechersignale der App in die DAW, zum Aufnehmen und für Bounces in Echtzeit. In Logic passt für zwölf Lautsprecher ein Aux in 7.1.4. Bei mehr Lautsprechern übernehmen weitere Spuren den Rest. Für eine einfache Aufnahme genügt der Aufnahmeknopf der App.

### Stumm und Solo

Die Stumm- und Solo-Tasten der DAW erreichen das Plugin nicht. *Raumklang Quelle* hat deshalb oben im Fenster eigene Tasten M und S.

In Logic Pro gibt es einen zweiten Weg: Unter *Einstellungen → Audio → Allgemein* die Option für Stumm und Solo der Spuren auf *CPU-sparend (langsame Reaktion)* stellen. Logic spielt stummgeschaltete Spuren dann gar nicht erst ab, und die App bekommt von ihnen kein Signal.

### Gemeinsames Layout

App und Plugins verwenden dasselbe Lautsprecher-Setup. Ein Layout aus der App steht sofort in der DAW bereit. Das DAW-Projekt speichert es mit.

## Fehlersuche

- In der DAW fehlen die Plugins: *Hilfe → Plugins installieren* wählen (macOS) oder das Setup erneut ausführen (Windows), danach die DAW neu starten.
- Eine DAW-Spur ist in der App nicht zu hören: Abtastrate von DAW und App vergleichen und im Plugin prüfen, ob *Ziel* auf *Automatisch* oder *An die App* steht.
- Unter Windows erscheinen nur Stereopaare: unter *Ausgabe → Treiber* ASIO wählen.
- Das Einmessen bekommt auf dem Mac kein Signal: unter *Systemeinstellungen → Datenschutz & Sicherheit → Mikrofon* den Zugriff für Raumklang erlauben.
- macOS öffnet die App nicht: im Terminal `xattr -dr com.apple.quarantine "/Applications/Raumklang.app"` ausführen.

Für ein [Issue](https://github.com/BenjaminJMueller/Raumklang/issues) helfen die Protokolle `Audio.log`, `Absturz.log` und `Update.log`. Sie liegen im Datenordner der App:

| System | Ordner |
|---|---|
| macOS | `~/Library/Application Support/Raumklang` |
| Windows | `%APPDATA%\Raumklang` |
| Linux | `~/.config/Raumklang` |
