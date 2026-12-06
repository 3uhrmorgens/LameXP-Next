# Changelog

Alle Versionen vor der ersten stabilen Veröffentlichung sind **Entwicklungs- und Teststände**. Änderungen werden erst nach erfolgreichem Build und – soweit relevant – Praxistest als bestätigt beschrieben.

## v0.15 – Überarbeitete GUI, Easy-/Experten-Modus und App-Icon (in `main` übernommen)

- Easy-Mode mit den Stufen Hoch, Standard und Platzsparend für MP3 und Opus; die wirkungslose Qualitätswahl bei FLAC wird ausgeblendet.
- Experten-Modus mit drei aufklappbaren Bereichen: Audio, Metadaten & Dateinamen sowie Encoder & Leistung; Encoder-Pfade, alle bisherigen Optionen und gespeicherte Profile bleiben erreichbar.
- Neues funktionales Audiokonverter-Icon in der Windows-EXE, Fenstertitelleiste und Taskleiste.
- Oberfläche in die Arbeitsabschnitte Dateien auswählen, Ausgabe & Qualität und Konvertierung & Fortschritt gegliedert; auffälligere, halbfette Bereichstitel und dezente Schrittnummern.
- Abschluss-Feinschliff: Überschrift des ersten Bereichs oberhalb der Aktionen/Filter platziert und Kontrast des Untertitels verbessert.
- Automatisierte Qt-GUI-Tests und Windows/Linux-CI für den abschließenden Entwicklungsstand erfolgreich.
- Windows-Praxistest und abschließender Sichttest bestätigt; [Pull Request #11](https://github.com/3uhrmorgens/LameXP-Next/pull/11) in `main` übernommen.

## v0.14 – Filterbare Dateiliste und Stapelübersicht (in `main` übernommen)

- Statusfilter für alle, wartende, aktive, erfolgreiche, fehlgeschlagene und abgebrochene Dateien samt Live-Zähler.
- Nur sichtbare Einträge auswählen und erfolgreiche/abgebrochene Listeneinträge sicher entfernen, ohne Audiodateien auf der Festplatte zu löschen.
- Übersichtliche Stapelzusammenfassung mit getrennten Erfolg-, Fehler- und Abbruchzahlen.
- Neuer automatisierter Qt-Offscreen-Test für Filter, Auswahl und Bereinigung; Windows- und Linux-CI für PR #10 erfolgreich.
- Im Windows-Praxistest bestätigt: Statusfilter, »Sichtbare auswählen«, sichere Bereinigung und korrekte Stapelzusammenfassung.
- [Pull Request #10](https://github.com/3uhrmorgens/LameXP-Next/pull/10) erfolgreich in `main` übernommen.

## v0.13 – Warteschlangensteuerung und Fehlerbehandlung (in `main` übernommen)

- Warteschlange pausieren und fortsetzen, ohne bereits gestartete Encoder- und FFprobe-Prozesse zu unterbrechen.
- Markierte wartende Aufträge gezielt entfernen; andere wartende und laufende Aufträge bleiben erhalten.
- Fehlerdetails mit technischen Informationen und verständlichen Prüfungshinweisen.
- Fehlgeschlagene Konvertierungen mit unveränderten Encoder-Einstellungen wiederholen; vorhandene Ausgabedateien werden durch konfliktfreie Namensvergabe geschützt.
- Regressionstest `QueueControlTests` und erfolgreiche Windows-/Linux-CI für den integrierten v0.13-Stand.
- Windows-Praxistest bestätigt: Pause/Fortsetzen, laufende Konvertierungen beenden, selektives Entfernen, absichtlich fehlende WAV-Datei mit Fehlerdetails und erfolgreiche Wiederholung nach Rückumbenennung.
- [Pull Request #9](https://github.com/3uhrmorgens/LameXP-Next/pull/9) erfolgreich in `main` übernommen.

## v0.12 – Fortschrittsanzeige und Ausgabevalidierung (in `main` übernommen)

- Datei- und Stapelfortschritt anhand FFmpeg-Fortschrittsinformationen und von FFprobe ermittelter Quelldauer; unbestimmte Anzeige ohne verlässliche Dauer.
- Asynchrone Prüfung temporärer Ausgabedateien mit FFprobe auf Audiospur, Codec, Kanäle und Samplerate vor dem endgültigen Speichern.
- Darstellungsfehler durch überlagerte Pfadtexte in der Dateiliste behoben.
- Einfach entpackbares GitHub-Actions-Artefakt ohne verschachtelte ZIP-Datei ([PR #6](https://github.com/3uhrmorgens/LameXP-Next/pull/6)).
- Windows-Praxistest: Dateidarstellung, Fortschrittsanzeige und ZIP-Struktur korrekt; sechs MP3-Dateien erfolgreich abgeschlossen und abspielbar.
- Zusammengeführter Build aus ZIP-Fix und v0.12-Funktionen erfolgreich in Windows/Linux CI; [PR #7](https://github.com/3uhrmorgens/LameXP-Next/pull/7) in `main` übernommen.
- Dauerhaft lesbare Anzeige »Konvertiert und geprüft ✓« sowie negative FFprobe-Regressionstests mit [PR #8](https://github.com/3uhrmorgens/LameXP-Next/pull/8) ergänzt und im Windows-Praxistest bestätigt. Ein vollständiger End-to-End-Test mit absichtlich zerstörter temporärer Ausgabe steht weiterhin aus.

## v0.11 – Sichere Dateikonflikte und Statusanzeige (in `main` übernommen)

- Automatische Namensvergabe `Datei (2).mp3`, `Datei (3).mp3` usw. bei Konflikten; auch ohne Metadaten-basierte Benennung.
- Erneute Zielkonflikt-Prüfung vor dem endgültigen Speichern, unter Berücksichtigung wartender und laufender Konvertierungen.
- Dezente Dateistatus-Symbole sowie Hinweise auf Erfolg, Fehler und tatsächlich verwendeten Ausgabepfad.
- Windows-Praxistest bestätigt: bestehende Ziele bleiben erhalten, gleichnamige Quelldateien werden verarbeitet, Statusanzeige funktioniert.
- Windows- und Linux-CI des Entwicklungsstands erfolgreich; [Pull Request #4](https://github.com/3uhrmorgens/LameXP-Next/pull/4) in `main` zusammengeführt.
- Offen für kommende Versionen: vollständige FFprobe-Prüfung der Stagedatei und echte Fortschrittswerte.

## v0.10 – Erweiterte Encoder-Steuerung (in `main` übernommen)

- MP3-VBR/ABR/CBR-Modus mit auswählbarer Bitrate bzw. Qualitätsstufe.
- Wählbare Ausgangs-Samplerate für MP3/FLAC; Opus-Samplerate wird passend vom Encoder bestimmt.
- Vordefinierte und benutzerdefinierte Konvertierungsprofile, portable Speicherung in `LameXPNext.ini`.
- Erfolgreicher Windows-Praxistest: MP3-CBR/ABR, Sampleraten sowie das Speichern und erneute Laden eigener Profile.
- Automatisierte FFmpeg-/FFprobe-Integrationstests für tatsächliche Codec-, Sampleraten-, Kanal- und ausgewählte Bitratenparameter; erfolgreich im v0.10-PR-Workflow.
- [Pull Request #3](https://github.com/3uhrmorgens/LameXP-Next/pull/3) wurde nach erfolgreichem CI-Lauf zusammengeführt.

## v0.9 – Portable Windows-x64-Teststand

- GitHub-Actions-Build unter Windows mit Qt 6 und MSVC 2022 bestätigt.
- Portable Paketierung mit FFmpeg und FFprobe vorbereitet und erfolgreich in CI getestet.
- Automatische Suche nach `codecs/ffmpeg.exe`.
- Windows-Praxistests: WAV → FLAC, MP3, Opus; FLAC → MP3; metadatenbasierte Benennung erfolgreich.
- GitHub-Actions-Upload-Pfad für das portable ZIP im Entwicklungsbranch korrigiert und in `main` übernommen.

## v0.9.1 – Bedienungsverbesserungen (in `main` übernommen)

- Drag & Drop aus dem Explorer; im Windows-Praxistest bestätigt.
- FFprobe-Prüfung auf Audiospuren; JPG-Ablehnung mit verständlicher Fehlermeldung getestet.
- MP3-VBR-Qualitätswahl, Opus-Zielbitrate sowie Mono-/Stereo-Ausgabe: Bedienung und Mono-/Stereo-Konvertierung im Praxistest bestätigt.
- [Pull Request #2](https://github.com/3uhrmorgens/LameXP-Next/pull/2) wurde in `main` zusammengeführt.

## In Entwicklung

- Ausführlichere automatische GUI-End-to-End-Tests auf Windows.
- Zusätzliche Regressionstests, Fehlerbehandlung und Kompatibilitätsprüfungen.

## Frühere Prototypen v0.1–v0.8

- C++20-/Qt-6-/CMake-Grundgerüst, separate Codec-Planung und Konvertierungsjobs.
- Direkter LAME-Pfad mit PCM-Streaming, Metadatenübernahme sowie Dateinamen-/Ordnerregeln.
- Asynchrone FFprobe-Metadatenanalyse mit Cache.
- Erster erfolgreich ausgeführter Windows-x64-Build in v0.8.

Die frühe Entwicklung ist teilweise nur durch Quellcode-Prototypen und Testläufe dokumentiert; frühere Versionsnummern sind keine offiziellen Releases.
