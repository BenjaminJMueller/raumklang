# Technik

Sprache: Deutsch, [English](TECHNIK.en.md)

Wie Raumklang rechnet, wie es getestet wird und wie man es selbst baut. Zur Bedienung siehe [Handbuch](HANDBUCH.md).

## Verfahren

Drei Panning-Verfahren mit automatischer Auswahl:

- *VBAP* (Pulkki 1997) für Layouts, die den Hörplatz umschließen. 2D oder 3D wird selbst erkannt. Für unvollständige Kuppeln werden virtuelle Lautsprecher ergänzt, deren Anteil auf die Nachbarn verteilt wird. Breite über MDAP.
- *DBAP* (Lossius 2009) für Layouts ohne zentralen Hörplatz, erweitert um die Ausrichtung der Lautsprecher. Ein Lautsprecher, der von der Quelle wegzeigt, trägt weniger bei. Damit funktioniert der Donut: Innenring nach außen, Außenring nach innen, das Publikum dazwischen.
- *Ambisonics* bis 3. Ordnung (ACN/SN3D) mit AllRAD-Decoder und max-rE-Gewichtung.

Wird ein Lautsprecher während der Wiedergabe verschoben, gleiten Pegel, Laufzeit und Panning auf die neuen Werte, ohne Blende und ohne die Verzögerungsleitungen zu leeren. Nur wenn sich der Aufbau selbst ändert (Zahl der Lautsprecher, Verfahren), blendet die Engine kurz um.

## Hall

Frühe Reflexionen (8 Abgriffe) und ein dichter Reflexions-Cluster (16 Abgriffe), danach ein Feedback Delay Network mit 16 Leitungen, Hadamard-Rückkopplung, Eingangsdiffusion und frequenzabhängiger Dämpfung (getrennte Nachhallzeit unterhalb von 250 Hz). Jede Rückkopplungsschleife hat einen eigenen Allpass, und die Leitungen werden langsam moduliert, damit die Fahne früh dicht ist und auch bei leisen Signalanteilen nicht flattert. Jeder Lautsprecher bekommt eine eigene, dekorrelierte Mischung.

## Kopfhörer

Zwei Wege stehen zur Wahl. Das eingebaute Kopfmodell ist das Strukturmodell nach Brown und Duda: interauraler Laufzeitunterschied, Kopfschatten und Ohrmuschel-Echos, die von Richtung und Höhe abhängen, dazu eine sanfte Höhenabsenkung von hinten. Es braucht keine Messdaten.

Mit einer SOFA-Datei (AES69, Konvention SimpleFreeFieldHRIR) rechnet Raumklang mit gemessenen Kopfübertragungsfunktionen, etwa eines Kunstkopfs oder des eigenen Kopfes. Jeder Lautsprecher, real oder virtuell, wird mit der Impulsantwort der nächstgelegenen gemessenen Richtung für beide Ohren gefaltet. Die Faltung arbeitet blockweise im Frequenzbereich (gleichmäßig partitioniert, Overlap-Save) und verzögert den Kopfhörer um 64 Samples. Andere Abtastraten der Datei werden beim Laden umgerechnet. Die Datei liest [libmysofa](https://github.com/hoene/libmysofa). Zwei Datensätze sind in der App enthalten: der Neumann KU 100 der TH Köln (Benjamin Bernschütz, 2702 Richtungen) und der KEMAR des MIT Media Lab (Bill Gardner und Keith Martin, 710 Richtungen).

Im Modus *Kopfhörer, frei* laufen die Quellen über 19 virtuelle Richtungen um den Kopf.

## Abstrahlverhalten und Doppler-Effekt

Jede Quelle hat eine Richtwirkung und eine Ausrichtung. Zeigt sie vom Hörplatz weg, wird der Direktschall leiser (bis 12 dB) und dumpfer, der Hall-Send bleibt gleich. Der Doppler-Effekt ist je Quelle zuschaltbar: Die Quelle wird um die Schalllaufzeit ihres Abstands verzögert, sodass sich bei Bewegung die Tonhöhe ändert, höchstens um 10 %.

## Ausgangsstufe

Vor dem Limiter liegt ein 3D-Kompressor. Er misst den lautesten Ausgang und senkt alle Lautsprecher um denselben Betrag ab, so bleibt die räumliche Abbildung stehen. Danach begrenzt ein Limiter jeden Ausgang auf die eingestellte Ceiling.

## EQ

Quellen, einzelne Lautsprecher und alle Lautsprecher gemeinsam haben je sechs Bänder als State Variable Filter mit doppelter Genauigkeit. Änderungen laufen über 10 ms an die neuen Koeffizienten, deshalb knackt es beim Ziehen und Umschalten nicht. Der EQ einer Quelle liegt vor Panning, Hall-Send und Sub-Send, der EQ der Lautsprecher vor Verzögerung, Pegel und Kompressor.

## Subwoofer und Bassmanagement

Jede Quelle speist den Subwoofer über ihren Sub-Send (Standard −∞). Position und Abstand der Quelle haben darauf keinen Einfluss. Der Subwoofer bekommt einen Tiefpass an der Trennfrequenz (40 bis 200 Hz, Standard 80 Hz, Linkwitz-Riley 4. Ordnung). Ohne Bassmanagement (Standard) laufen die Hauptlautsprecher im Vollbereich und der Subwoofer ergänzt sie. Eingeschaltet bekommen die Hauptlautsprecher den passenden Hochpass, dann kommt der Bass nur aus dem Subwoofer.

## Visualisierung

Zwischen jeder klingenden Quelle und ihren Lautsprechern leuchten kleine Schallteilchen. Ihre Dichte zeigt, wie viel Energie jeder Lautsprecher von der Quelle bekommt, abhängig von Verstärkung und Pegel. Der Hall erscheint in eigener Farbe als weicher Schleier, der von den Quellen zu den Lautsprechern zieht.

## Stabilität

Der Audio-Thread reserviert keinen Speicher, sperrt nichts und wartet auf nichts. Layoutwechsel werden außerhalb des Audio-Threads vorbereitet und ohne Unterbrechung übernommen. Alle Eingaben (auch NaN und Unendlich aus fehlerhaften Plugins) werden abgefangen. Projektdateien werden atomar geschrieben und beim Laden vollständig geprüft. SOFA-Dateien werden außerhalb des Audio-Threads geladen und geprüft; eine unbrauchbare Datei ergibt eine Meldung, bis dahin spielt das Kopfmodell.

## Tests

Bei jedem Pull Request und jedem Stand auf `main` laufen in der CI:

- Unit-Tests für Geometrie, alle Panning-Verfahren, Hall, Kopfhörer-Wiedergabe (Kopfmodell und Faltung mit gemessenen HRTFs) und Engine
- ein Test, der prüft, dass der Audio-Thread keinen Speicher reserviert oder freigibt
- Stresstests mit gleichzeitigem Audio- und Bedien-Thread, zufälligen Layouts, Blockgrößen, Abtastraten und unsinnigen Werten
- dieselben Tests unter AddressSanitizer und UndefinedBehaviorSanitizer, die Tests mit mehreren Threads auch unter ThreadSanitizer
- 5 Minuten Fuzzing der Engine mit libFuzzer
- Tests der Projektdatei und von SOFA-Dateien mit beschädigten und manipulierten Daten
- ein Host-Stresstest beider Plugins (Kanalzahlen, Automation aus einem zweiten Thread, beschädigte Zustände, Editoren)
- [pluginval](https://github.com/Tracktion/pluginval) mit Strenge 10 auf macOS, Windows und Linux, dazu `auval` für die Audio Units

Dazu kommen Hörtests an echten Aufbauten, zuletzt mit zwölf Lautsprechern im Ring.

## Selbst bauen

Voraussetzungen: CMake 3.22 oder neuer, ein C++20-Compiler (Xcode 15, Visual Studio 2022, GCC 12 oder Clang 15). JUCE und libmysofa werden beim Konfigurieren automatisch geladen.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release
```

Unter Linux braucht JUCE einige Entwicklungspakete. Die Liste für Ubuntu 24.04 steht als `LINUX_DEPS` in [`.github/workflows/ci.yml`](../.github/workflows/ci.yml).

Nur die Engine mit Tests, ohne JUCE: `-DRK_BUILD_APP=OFF -DRK_BUILD_PLUGINS=OFF`. Mit Sanitizern: `-DRK_SANITIZE=address,undefined` oder `-DRK_SANITIZE=thread`.

Mit der Umgebungsvariable `RAUMKLANG_TESTRAUM=1` startet die App mit einem simulierten Raum und Mikrofon. Damit lässt sich das Einmessen ohne Lautsprecher ausprobieren.

Ordner:

| Ordner | Inhalt |
|---|---|
| `core/` | Engine ohne Abhängigkeiten: Layouts, Panning, Hall, Kopfhörer-Wiedergabe, Ausgangsstufe |
| `shared/` | Oberfläche und Projektdatei, gemeinsam für App und Plugins |
| `app/` | Standalone-App |
| `plugins/` | *Raumklang Quelle* und *Raumklang Return* |
| `tests/` | Unit-, Stress- und Fuzz-Tests der Engine |
| `ios/` | iPhone-App *Raumklang Messen* |
| `packaging/` | Installer, Symbole und Signatur |

## Literatur

- V. Pulkki: *Virtual Sound Source Positioning Using Vector Base Amplitude Panning*. J. Audio Eng. Soc. 45(6), 1997 (VBAP)
- V. Pulkki: *Uniform Spreading of Amplitude Panned Virtual Sources*. IEEE WASPAA, 1999 (MDAP)
- T. Lossius, P. Baltazar, T. de la Hogue: *DBAP – Distance-Based Amplitude Panning*. ICMC, 2009
- F. Zotter, M. Frank: *All-Round Ambisonic Panning and Decoding*. J. Audio Eng. Soc. 60(10), 2012 (AllRAD)
- J. Daniel: *Représentation de champs acoustiques, application à la transmission et à la reproduction de scènes sonores complexes dans un contexte multimédia*. Dissertation, Université Paris 6, 2001 (max-rE)
- J.-M. Jot, A. Chaigne: *Digital Delay Networks for Designing Artificial Reverberators*. 90th AES Convention, 1991 (FDN)
- C. P. Brown, R. O. Duda: *A Structural Model for Binaural Sound Synthesis*. IEEE Trans. Speech and Audio Processing 6(5), 1998
- AES69-2022: *AES standard for file exchange, Spatial acoustic data file format* (SOFA)
