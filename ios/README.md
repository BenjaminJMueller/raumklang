# Raumklang Messen (iPhone, iPad)

Die App misst, wo die Lautsprecher stehen und wohin sie zeigen, und gibt das Ergebnis als Datei (`.raumklang-messung`) an Raumklang weiter. Sie ist noch nicht auf einem echten Gerät erprobt.

Am genauesten ist ein Gerät mit LiDAR: iPhone 12 Pro oder neuer aus der Pro-Reihe, iPad Pro ab 2020. Ohne LiDAR läuft die App auch, misst aber ungenauer. Vorausgesetzt wird iOS 16.

## Ablauf

1. Mit dem Kreuz auf den Boden am Hörplatz zielen und *Setzen* tippen. Die Ohrhöhe lässt sich einstellen (Standard 1,20 m).
2. Auf einen Punkt in der Richtung zielen, die in Raumklang „vorne“ ist, und *Setzen* tippen.
3. Nacheinander mittig auf die Front jedes Lautsprechers zielen und *Setzen* tippen, in der Reihenfolge der Ausgänge. Die Ausrichtung ergibt sich aus der Fläche der Front.
4. *Fertig* tippen und die Datei per AirDrop, Mail oder Dateien-App auf den Rechner schicken. Dort auf das Raumklang-Fenster ziehen oder unter *Lautsprecher* *iPhone-Messung laden* wählen.

Laufzeit und Pegel misst die App nicht. Dafür danach in Raumklang *Mit Mikrofon einmessen* im Modus *Schnell* verwenden, siehe [Handbuch](../docs/HANDBUCH.md#lautsprecher-einmessen).

## Installieren

Die App ist nicht im App Store. Zum Installieren braucht es einen Mac mit Xcode und eine kostenlose Apple-ID.

```sh
brew install xcodegen
cd ios/RaumklangMessen
xcodegen
open RaumklangMessen.xcodeproj
```

In Xcode unter *Signing & Capabilities* das eigene Team wählen, das iPhone anschließen und *Run* klicken. Mit einer kostenlosen Apple-ID läuft die App 7 Tage, danach muss sie neu aufgespielt werden.

## Für Entwickler

Eine Web-App scheidet aus, weil Safari auf iPhone und iPad kein WebXR bietet. Eine Webseite kommt dort weder an den LiDAR-Sensor noch an die Raumerfassung von ARKit.

`SurveyKit` enthält Dateiformat und Koordinaten ohne ARKit und lässt sich auf dem Mac testen:

```sh
swift test --package-path ios/SurveyKit
```

Die Datei ist JSON mit `"format": "raumklang-survey"`, `"version": 1` und `"frame": "raumklang"`. Die Achsen zeigen mit x nach rechts, y nach vorne und z nach oben, der Ursprung liegt auf Ohrhöhe am Hörplatz, Einheit ist Meter. Jeder Lautsprecher hat `name`, `position` [x, y, z], `aim` (Einheitsvektor) und `confidence` (0 bis 1).
