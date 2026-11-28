# v0.12 – Fortschrittsanzeige und Ausgabevalidierung

**Entwicklungsstand:** Noch nicht auf `main` übernommen. Für einen echten Windows-Praxistest müssen zuerst Windows- und Linux-CI erfolgreich abschließen.

## Fortschritt

- FFmpeg schreibt Fortschrittswerte via `-progress pipe:2`; LameXP Next liest `out_time_us` und vergleicht die verarbeitete Zeit mit der von FFprobe ermittelten Quelldauer.
- Die vorhandene Dateiliste enthält rechts je Datei einen schmalen Fortschrittsbalken. Ein zusätzlicher Balken zeigt den Fortschritt über den Stapel.
- 98–100 % sind für die Prüfung und die sichere Übernahme des Ausgabeergebnisses reserviert.
- Wenn die Quelle keine verlässliche Dauer hat, ist der Fortschrittsbalken ausdrücklich **unbestimmt**, statt falsche Prozentwerte anzuzeigen.
- Im optionalen nativen LAME-Pfad wird der Fortschritt über die FFmpeg-Dekodierungs-/Remux-Stufen abgeleitet; der LAME-Encoder selbst liefert keine entsprechende Prozentanzeige.

## Ausgabevalidierung

- Der Encoder schreibt weiterhin in eine versteckte temporäre Datei im Zielordner; die Quelldatei wird nicht verändert.
- Nach erfolgreichem Encoder-Prozess öffnet FFprobe **asynchron** die temporäre Ausgabedatei.
- Geprüft werden: Vorhandensein einer Audiospur, erwarteter Codec (MP3, FLAC oder Opus), positive Kanalzahl, gültige Samplerate und – falls vorgegeben – die ausgewählte Kanalzahl/Samplerate.
- Nur ein erfolgreich validiertes Ergebnis erhält den endgültigen Dateinamen. Die konfliktfreie, nicht überschreibende Namensvergabe aus v0.11 bleibt erhalten.
- Schlägt die Prüfung fehl oder läuft FFprobe in ein 15-Sekunden-Zeitlimit, meldet der Job einen Fehler; die temporäre Datei wird entfernt. Fehlermeldungen werden pro Datei angezeigt.
- Diese Prüfung ist **keine** vollständige Dekodierung sämtlicher Samples und erkennt nicht zwangsläufig jede teilweise beschädigte oder klanglich fehlerhafte Datei.

## Prüfliste für Windows

1. Eine längere WAV- oder FLAC-Datei nach MP3/FLAC/Opus konvertieren: sichtbarer Fortschrittsbalken je Datei und für den Stapel.
2. Eine gemischte Liste mit parallelen Jobs testen: unabhängig laufende Balken, Gesamtergebnis.
3. Auf die Phase **Prüfung …** achten, danach erscheint **Fertig ✓**.
4. Datei vor dem Start in einen Ausgabeordner mit vorhandener gleichnamiger Datei speichern: vorhandene Ausgabe bleibt unberührt; neuer Name erhält ` (2)`.
5. Optional den `ffprobe.exe`-Pfad vor dem Start absichtlich ungültig machen. Dann soll die Anwendung das Problem erklären und **kein** ungeprüftes Ergebnis freigeben.
6. Abbrechen bei mehreren laufenden Dateien: keine temporären Artefakte und keine veränderten Quelldateien.

## Offene Verbesserungen

- Automatisierte Qt-End-to-End-Tests inklusive Abbruch und absichtlich beschädigter Ausgabedateien.
- Bei Dateien ohne Dauer bleibt Prozentanzeige unbestimmt.
- Eine spätere tiefergehende Validierung kann eine vollständige FFmpeg-Dekodierung sowie optionalen Vergleich von Dauer und Metadaten ergänzen.
