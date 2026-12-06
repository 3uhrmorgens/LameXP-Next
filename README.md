# LameXP Next

**Portabler Audio-Konverter für Windows 10/11 (x64) – Entwicklungsprojekt auf Basis von C++20 und Qt 6.**

> **Aktueller Stand: v0.15 (Testversion).** Ein Windows-x64-Build und erste Konvertierungen wurden erfolgreich getestet. Die Anwendung ist noch keine abschließend getestete oder als offizielles Release freigegebene Version.

LameXP Next ist ein Modernisierungs- und Fork-Projekt, das sich am ursprünglichen [LameXP Release_421](https://sourceforge.net/p/lamexp/code/ci/Release_421/tree/) orientiert. Der Originalquellcode und MUtilities wurden noch **nicht vollständig portiert**. LameXP Next befindet sich daher weiterhin in Entwicklung.

## Funktionen (v0.15)

- Konvertierung zwischen mehreren Audioformaten, derzeit insbesondere **WAV, FLAC, MP3 und Opus**
- **Portables Windows-x64-Paket** mit Qt-Laufzeitkomponenten und FFmpeg/FFprobe
- Automatische Erkennung von `codecs/ffmpeg.exe` neben der Anwendung; manueller Codec-Pfad bleibt möglich
- MP3 über FFmpegs `libmp3lame`; optionaler direkter LAME-Modus erfordert separat `lame.exe`
- Begrenzte parallele Konvertierungsjobs
- Asynchrone Metadatenanalyse mit Cache
- Automatische Ausgabe-Dateinamen und optionale Unterordner aus Metadaten (z. B. `{artist}/{year} - {album}`)
- Metadaten-/Coverübernahme je nach Quell- und Zielformat
- Drag & Drop aus dem Windows-Explorer
- Prüfung auf Audiospuren mit verständlicher Ablehnung von Dateien ohne Audiospur (z. B. JPG)
- Einstellbare MP3-Modi VBR, ABR und CBR, Opus-Zielbitrate sowie Mono-/Stereo-Ausgabe
- Wählbare Samplerate für MP3 und FLAC (Original, 32 / 44,1 / 48 kHz); bei Opus wird die Samplerate vom Encoder festgelegt
- Vordefinierte und eigene portable Konvertierungsprofile; eigene Profile liegen in `LameXPNext.ini` im Programmverzeichnis
- Automatische Vergabe konfliktfreier Ausgabedateinamen (`Datei (2).mp3`, `Datei (3).mp3`) ohne Überschreiben vorhandener Dateien, auch bei deaktivierter Metadatenbenennung
- Dezente Statussymbole und Ergebnishinweise für einzelne Konvertierungen
- Fortschrittsbalken je Datei und für den gesamten Stapel (bei unbekannter Quelldauer ohne erfundene Prozentwerte)
- Asynchrone FFprobe-Prüfung der erzeugten Audiodatei auf Audio-Codec, Kanalzahl und Samplerate vor dem finalen Speichern
- Direkt entpackbares GitHub-Actions-ZIP mit Anwendung und Codecs, ohne zusätzliches Innen-ZIP
- Warteschlange pausieren/fortsetzen, ohne bereits laufende Konvertierungen zu unterbrechen
- Ausgewählte wartende Aufträge gezielt entfernen, ohne andere Aufträge abzubrechen
- Fehlgeschlagene Aufträge mit den ursprünglichen Einstellungen erneut starten; Fehlerdetails mit Hinweisen anzeigen
- Statusfilter für die Dateiliste (Alle, Wartend, Aktiv, Erfolgreich, Fehlgeschlagen, Abgebrochen) mit Live-Zähler
- Sichtbare Dateien gemeinsam markieren und abgeschlossene Listeneinträge ohne Löschen der Audiodateien entfernen
- Stapelzusammenfassung mit getrennten Erfolgs-, Fehler- und Abbruchzahlen
- Easy-Mode mit verständlichen Qualitätsstufen für MP3 und Opus; bei FLAC entfällt die wirkungslose Qualitätswahl
- Experten-Modus mit aufklappbaren Bereichen für Audio, Metadaten/Dateinamen sowie Encoder/Leistung; bestehende Profile bleiben verfügbar
- Überarbeitete, in drei Arbeitsschritte gegliederte Oberfläche und eigenes Windows-Programmicon für EXE, Fenster und Taskleiste

### Tatsächlich überprüft

Ein GitHub-Actions-Workflow hat bereits erfolgreich eine Windows-x64-Anwendung mit MSVC 2022/Qt 6 gebaut, gestartet und die Core-Tests ausgeführt. In einem Anwender-Praxistest wurden **WAV → FLAC, MP3 und Opus**, **FLAC → MP3**, die **metadatenbasierte Benennung der Ausgabedateien**, **Drag & Drop**, **JPG-Ablehnung**, die Auswahl von **MP3-Qualität und Opus-Bitrate** sowie die **Mono-/Stereo-Ausgabe** erfolgreich geprüft. Für **v0.10** wurden außerdem **MP3-CBR/ABR**, **Sampleratenauswahl** und das **Speichern sowie erneute Laden eigener Konvertierungsprofile** erfolgreich im Windows-Praxistest überprüft. Der v0.10-Pull-Request-Workflow hat erfolgreich gebaut und die automatisierten Tests bestanden. Für **v0.11** sind außerdem die **automatische Konfliktumbenennung**, die **Verarbeitung mehrerer gleichnamiger Quelldateien** ohne Überschreiben sowie die **Statusanzeige** im Windows-Praxistest bestätigt; die GitHub-Builds und Core-Tests waren ebenfalls erfolgreich.

Für **v0.12** wurden die korrigierte Dateiliste, die Fortschrittsanzeige und das direkt entpackbare ZIP im Windows-Praxistest geprüft. Sechs erzeugte MP3-Ausgaben wurden als erfolgreich abgeschlossen angezeigt und ließen sich abspielen. Ein gezielter Fehlerfall mit absichtlich beschädigter Ausgabedatei war zu diesem Zeitpunkt noch nicht im Anwender-Praxistest geprüft.

Für **v0.13** wurden Warteschlangenpause und Fortsetzung mit laufenden Konvertierungen, gezieltes Entfernen markierter wartender Dateien, verständliche Fehlerdetails beim Umbenennen einer Quelldatei sowie ein anschließender erfolgreicher Wiederholungsversuch im Windows-Praxistest bestätigt. Die zugehörigen Windows- und Linux-CI-Workflows für PR #9 waren erfolgreich.

Für **v0.14** wurden Statusfilter, »Sichtbare auswählen«, das sichere Entfernen abgeschlossener Listeneinträge bei erhaltenen Ausgabedateien und die Stapelzusammenfassung im Windows-Praxistest bestätigt. Windows- und Linux-CI einschließlich des neuen Qt-Offscreen-Tests waren erfolgreich. Die Änderungen wurden mit [PR #10](https://github.com/3uhrmorgens/LameXP-Next/pull/10) in `main` übernommen.

Für **v0.15** wurden Easy- und Experten-Modus, die FLAC-spezifische Ausblendung der Qualitätswahl, die aufklappbaren Gruppen sowie das neue Windows-Programmicon im Praxistest bestätigt. Die schrittweise neu strukturierte GUI einschließlich größerer Abschnittsüberschriften, richtig positioniertem ersten Titel und besser lesbarem Untertitel wurde ebenfalls visuell abgenommen. Der abschließende Build und die automatisierten Windows-/Linux-Tests für [PR #11](https://github.com/3uhrmorgens/LameXP-Next/pull/11) waren erfolgreich; der PR ist in `main` übernommen.

Das ist **keine** vollständige Regressionstest-Abdeckung und keine Garantie für sämtliche Formate, Dateien und Systeme.

## Download / Testen

- [GitHub Actions – Windows-Testbuilds](https://github.com/3uhrmorgens/LameXP-Next/actions)
- [Builds und Quellcode](https://github.com/3uhrmorgens/LameXP-Next)
- [Entwicklung und Pull Requests](https://github.com/3uhrmorgens/LameXP-Next/pulls)

Unter **Actions** einen erfolgreich abgeschlossenen Build öffnen und im Abschnitt **Artifacts** das Windows-Paket herunterladen, sofern ein solches Artefakt vorhanden ist. Für das Herunterladen von Actions-Artefakten kann eine GitHub-Anmeldung erforderlich sein. Der Upload-Schritt stellt die Dateien direkt als einzelnes GitHub-Artefakt-ZIP bereit, ohne ein zweites ZIP im Inneren.

Das ZIP auf einem Windows-10/11-x64-System entpacken und `LameXPNext.exe` starten. Der geplante Paketaufbau enthält `codecs/ffmpeg.exe` und `codecs/ffprobe.exe`. **Nicht aus Quellcode-Snapshots eine funktionsfähige EXE ableiten**; dafür den entsprechenden Build verwenden.

## In Entwicklung

- Weitere End-to-End-Regressionstests für komplexe Fehlerfälle, insbesondere temporäre Ausgabedateien
- Erweiterte automatische GUI-End-to-End-Tests unter Windows
- Weitere Prüfung von Sonderfällen bei Codecs, Metadaten, Profilen und Fehlerbehandlung

Die getesteten Funktionen aus [Pull Request #2](https://github.com/3uhrmorgens/LameXP-Next/pull/2), [Pull Request #3](https://github.com/3uhrmorgens/LameXP-Next/pull/3) und [Pull Request #4](https://github.com/3uhrmorgens/LameXP-Next/pull/4) sowie [Pull Request #7](https://github.com/3uhrmorgens/LameXP-Next/pull/7), [#8](https://github.com/3uhrmorgens/LameXP-Next/pull/8) und [#9](https://github.com/3uhrmorgens/LameXP-Next/pull/9) sowie [#10](https://github.com/3uhrmorgens/LameXP-Next/pull/10) und [#11](https://github.com/3uhrmorgens/LameXP-Next/pull/11) wurden in `main` übernommen. Die Encoder-Parameter werden zusätzlich mit einem FFprobe-basierten Integrationstest geprüft.

## Entwicklung / Architektur

- C++20, Qt 6 Widgets, CMake, MSVC 2022
- FFmpeg/FFprobe als externe Codec- bzw. Analyseprogramme
- Separate Planungs-/Adapter-Klassen und eine QProcess-Jobverwaltung
- PCM-Pipeline mit Streaming für den optionalen direkten LAME-Weg
- Automatisierte Windows- und Linux-Tests mit GitHub Actions

### Core-Tests unter Linux

```sh
cmake --preset linux-core
cmake --build --preset linux-core
ctest --preset linux-core --output-on-failure
python3 tests/SmokePipeline.py
python3 tests/SmokeMetadata.py
python3 tests/SmokeStreaming.py
python3 tests/SmokeEncodingParameters.py
python3 tests/SmokeOutputValidation.py
```

Die externen Audio-Smoke-Tests benötigen FFmpeg, FFprobe und ggf. LAME auf dem Testsystem.

## Status, Lizenzen und Herkunft

**Entwicklungssoftware – keine offizielle stabile Veröffentlichung.** Vor öffentlicher Binärdistribution sind insbesondere die Original-LameXP-Lizenzbedingungen sowie die konkreten Lizenz- und Quellcodepflichten von **Qt, FFmpeg, LAME und weiteren Drittanbieterkomponenten** zu prüfen und zu dokumentieren. Nicht jede Codec-Binärdatei darf ohne weitere Bedingungen weiterverteilt werden.

Weitere Informationen: [Portable v0.9](docs/PORTABLE_0.9.md) · [Encoder-Profile v0.10](docs/ENCODER_PROFILES.md) · [Zuverlässigkeit v0.11](docs/V0_11_RELIABILITY.md) · [Fortschritt & Ausgabevalidierung v0.12](docs/V0_12_PROGRESS_VALIDATION.md) · [Warteschlange v0.13](docs/V0_13_QUEUE_CONTROLS.md) · [Dateiliste v0.14](docs/V0_14_FILE_LIST.md) · [GUI-Modi v0.15](docs/V0_15_GUI_MODES.md) · [GUI-Leitlinien](docs/GUI_DESIGN_GUIDELINES.md) · [Import und Build](docs/IMPORT_AND_BUILD.md).

---
*Die README wird mit bestätigten Entwicklungsständen aktualisiert. Noch nicht freigegebene Features werden getrennt ausgewiesen.*
