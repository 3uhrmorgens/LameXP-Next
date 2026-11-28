# v0.11 – sichere Zielnamen und Statusanzeige (Entwicklung)

## Festgelegte Bedienung

- Wenn eine Ausgabedatei bereits existiert, hängt LameXP Next automatisch ` (2)`, ` (3)` usw. an den Dateinamen an.
- **Nie bewusst überschreiben**: Die bestehende Datei und die Quelldatei bleiben erhalten.
- Diese Regel gilt auch ohne automatische Benennung anhand von Metadaten.
- Ein weiterer Konflikt kann entstehen, während mehrere Konvertierungen laufen. Vor dem letzten Umbenennen wird deshalb nochmals geprüft und gegebenenfalls ein freier Name gewählt.
- Die bisherige Oberfläche bleibt weitgehend erhalten: kleine Statussymbole für laufende, erfolgreiche und fehlgeschlagene Dateien sowie ein Hinweistext mit dem tatsächlichen Zieldateinamen.

## Bitte in der Windows-Testfassung prüfen

1. Eine WAV-Datei zu MP3 konvertieren und denselben Auftrag wiederholen. Erwartet: `Titel.mp3` und `Titel (2).mp3`.
2. Automatische Metadaten-Benennung deaktivieren und mit gleichnamigen Eingaben erneut konvertieren. Es darf kein vorhandenes Ziel überschrieben werden.
3. Zwei gleichnamige Quelldateien aus verschiedenen Ordnern in einem Batch konvertieren. Beide Ziele müssen erhalten bleiben.
4. Prüfen, ob die Statussymbole und Tooltip-Texte nach Erfolg bzw. Fehler korrekt erscheinen.
5. Den Abbruch während einer laufenden Konvertierung testen. Originaldateien dürfen nicht verändert werden.

## Bekannte Grenzen und nächste Stufe

- **Noch keine** Prüfung der erzeugten Stagedatei mit FFprobe vor dem endgültigen Übernehmen. Das ist ein weiterer v0.11-Arbeitsschritt.
- Statussymbole sind keine prozentualen Fortschrittsanzeigen. Eine echte Fortschrittsanzeige benötigt robuste Auswertung von FFmpeg-`-progress` und verlässliche Quell-Zeitinformationen.
- Keine Einzeljob-Pause oder Wiederaufnahme in dieser Änderung; für v0.12 vorgesehen.
- Ausgabevalidierung, Crash-/Speicherplatztests, schreibgeschützte Ziele und lange Unicode-Pfade müssen noch separat getestet werden.

**Status:** Entwicklungs-Pull-Request; nicht vor grüner CI und Windows-Praxistest nach `main` übernehmen.
