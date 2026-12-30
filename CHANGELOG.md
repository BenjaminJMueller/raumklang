# Änderungen

Jeder neue Stand erscheint als Version 0.1.N, die Einträge sind deshalb nach Datum geordnet.

## Unveröffentlicht

- Szenen nach dem Entfernen oder Duplizieren einer Quelle: Eine gespeicherte Szene findet ihre Quellen jetzt über eine feste Kennung statt über die Reihenfolge. Bisher bekamen die folgenden Quellen beim Abruf Position, Pegel und Eingang einer anderen Quelle. Ältere Projekte werden beim Laden übernommen.
- Dokumentation neu gefasst: kürzere README, dazu ein Handbuch und eine Beschreibung der Technik auf Deutsch und Englisch.

## 21. Dezember 2026

- Die Einführung ist neu gestaltet, mit drei Seiten statt fünf und einer bewegten Szene. Nach dem Update erscheint sie einmal von selbst.
- *Raumklang Quelle* hat Bewegungsvorlagen, synchron zum Songtempo: Kreis, Wirbel, Acht, Pendel, Auf und ab und Zufall. Dauer, Weite und Richtung sind einstellbar und automatisierbar.
- Die App öffnet mit der Ansicht „Oben“.
- Unter macOS haben Projektdateien (.raumklang) ein eigenes Symbol und öffnen sich per Doppelklick.
- Das Fenster „Neue Version verfügbar“ listet wieder, was neu ist.
- Das App-Symbol unter „Über Raumklang“ erscheint deckend.

## 18. Dezember 2026

- *Raumklang Quelle* öffnet mit der Ansicht „Oben“. Bestehende Instanzen behalten ihre Ansicht.
- Unter macOS startet Raumklang nach einem Update wieder von selbst und bringt die neuen Plugins mit.

## 16. Dezember 2026

- Aufnahme in der App: Der rote Knopf oben rechts schreibt die Lautsprechersignale als WAV mit 32 Bit Gleitkomma, als Mehrkanal-Datei oder als Monodateien. Bei Kopfhörer-Ausgabe entsteht eine Stereodatei.
- ASIO4ALL bringt die App nicht mehr zum Absturz.
- ASIO-Treiber werden nur einmal geöffnet, der Treiber eines echten Interfaces hat Vorrang. Einen Treiber, der die App beim Öffnen beendet hat, öffnet sie nicht von selbst wieder.
- Läuft eine Azimut-Automation hinten über ±180°, springt die Quelle nicht mehr quer durch die Front.
- Für die Fehlersuche gibt es die Protokolle Audio.log und Absturz.log.

## 14. Dezember 2026

- Jedes Thema der Hilfe beginnt mit einer Grafik.
- Unter macOS bleibt nach einem Update keine alte Version im Programme-Ordner zurück.
- Die App sucht bei jedem Start nach einer neuen Version statt höchstens alle 20 Stunden.

## 12. Dezember 2026

- Hilfe in der App mit acht Themen, zu öffnen über das Fragezeichen oder F1.
- Zwei Kunstköpfe sind enthalten: Neumann KU 100 (TH Köln) und KEMAR (MIT Media Lab).
- Die Erklärungen hinter den (i)-Symbolen sind kürzer.
- Das Repository heißt jetzt Raumklang.

## 9. Dezember 2026

- Der Doppler-Effekt knackt nicht mehr.
- Stumm und Solo der Lautsprecher blenden immer 10 ms, auch bei kleinen Puffern.
- SOFA-Dateien lassen sich auf das Fenster ziehen, die letzten sechs stehen zur Wahl. Liegt die Datei neben dem Projekt, wird sie auch auf einem anderen Rechner gefunden.

## 2. Dezember 2026

- ASIO unter Windows: Mehrkanal-Interfaces zeigen jeden Kanal einzeln, mit den Kanalnamen des Treibers.
- Setup für Windows, das App und VST3-Plugins installiert.
- Download für Linux mit App, VST3-Plugins und `install.sh`.
- Der Subwoofer wird über einen Sub-Send je Quelle gespeist, unabhängig vom Panning. Trennfrequenz und Sub-Pegel sind einstellbar.
- Bassmanagement mit Hochpass für die Hauptlautsprecher, standardmäßig aus.
- Das Fenster passt unter Windows auch bei 125 oder 150 % Skalierung auf den Bildschirm und merkt sich Position und Größe.
- „Über Raumklang“ zeigt Version und Build-Nummer.

## 30. November 2026

- Jeder Lautsprecher hat M und S in der Seitenleiste.
- Wird das Audio-Interface ab- und wieder angesteckt, öffnet die App es von selbst neu.

## 28. November 2026

- Neue Bewegungsmuster in der App: Acht, Pendel, Spirale, Auf und ab und Zufällig.
- Spuren aus der DAW setzen bei hoher Last nicht mehr aus, die App vergrößert ihren Puffer bei Bedarf.
- App Nap bremst die App unter macOS nicht mehr. Ist das Fenster verdeckt, ruhen die Animationen.
- Ein langer Nachhall zeigt mehr und langsamere Teilchen als ein kurzer.
- Die App ersetzt sich beim Update auf dem Mac selbst, bevor sie sich beendet.

## 22. bis 26. November 2026

Oberfläche

- Neue Raumansicht in App und Plugins: von oben, von vorne, geteilt oder in 3D. Lautsprecher erscheinen in 3D als Boxen mit Abstrahlkegel.
- Schallteilchen zeigen, wie viel Energie jeder Lautsprecher von einer Quelle bekommt. Der Hall hat eine eigene Farbe.
- Neue Seitenleiste mit M und S je Quelle und dem Master mit Pegelanzeige und Gain Reduction.
- Erklärungen hinter jeder Überschrift mit (i).
- Menüleiste unter macOS mit Tastenkürzeln.
- Systemschrift unter macOS und Windows.
- Nach dem Ruhezustand zeichnet sich das Fenster vollständig neu.

Klang und Ausgabe

- Kopfhörer mit gemessenen HRTFs aus SOFA-Dateien (AES69).
- Neuer Modus *Kopfhörer, frei*, bei dem die Quellen unabhängig vom Layout um den Kopf erklingen.
- Das Kopfmodell unterscheidet vorne, hinten, oben und unten deutlicher.
- 3D-Kompressor für alle Lautsprecher gemeinsam, Limiter mit einstellbarem Ceiling und Release.
- Der Hall ist dichter und hat getrennte Nachhallzeiten für Tiefen, Mitten und Höhen, dazu die Raumtypen Studio, Kammer, Saal, Kirche und Platte.
- Richtwirkung, Ausrichtung und Doppler-Effekt je Quelle.
- Lautsprecher lassen sich während der Wiedergabe ohne Aussetzer verschieben.
- Jeder Lautsprecher lässt sich auf einen beliebigen Ausgang legen.

Einmessen

- Einmessen mit Mikrofon: Laufzeit und Pegel, mit 4 bis 12 Messpunkten auch die Positionen.
- iPhone-App *Raumklang Messen* für Position und Ausrichtung mit LiDAR.

Szenen

- Den ganzen Mix speichern und mit Überblendzeit abrufen.

DAW

- DAW-Spuren lassen sich in der App bewegen und einstellen, die DAW nimmt die Werte als Automation auf.
- *Raumklang Quelle* hat eigene, automatisierbare Tasten M und S.
- *Raumklang Return* zeigt alle Spuren und meldet, wenn die DAW das Plugin nicht aufruft.
- Beim Anhalten der DAW blendet die App aus, statt abzuschneiden.
- *Raumklang Raum* entfällt, den Raum gibt es nur noch in der App.
- Unter macOS installiert die App die Plugins beim ersten Start selbst.

Updates

- Der Update-Dialog zeigt Änderungen, Fortschritt und Fehler.
- macOS fragt nicht mehr nach jedem Ruhezustand nach dem Mikrofon.

## 0.1.0 – 18. November 2026

Erste Version.

- Vorlagen Stereo, Quadrofonie, 5.1, 7.1.4, Ring, Kuppel, Würfel und Donut, Lautsprecher frei platzierbar
- Panning mit VBAP, DBAP und Ambisonics 3. Ordnung
- Hall, Kopfhörer-Vorschau, Lautsprechertest und Limiter
- Plugins *Raumklang Quelle* und *Raumklang Raum* (VST3, AU)
- Rückgängig, automatisches Sichern, Deutsch und Englisch
