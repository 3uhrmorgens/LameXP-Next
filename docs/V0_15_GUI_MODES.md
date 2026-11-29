# v0.15 – Vereinfachte GUI und Experten-Modus

**Entwicklungs- und Teststand. Kein offizielles stabiles Release.**

## Designziel

Alltägliche Konvertierungen sollen mit wenigen Einstellungen möglich sein, ohne die bereits getestete Jobverwaltung, Dateiliste, Fortschrittsanzeige, Ausgabevalidierung und Profile aufzugeben. Standard- und Experten-Modus benutzen **exakt dieselbe Konvertierungsengine**.

## Standardmodus

- Datei hinzufügen oder per Drag & Drop ziehen, Zielformat **MP3, FLAC oder Opus** wählen.
- Qualitätsstufe **Hoch**, **Standard** oder **Platzsparend** wählen; bestehende Parameter werden ohne zusätzliche Encoder implementiert.
- MP3: VBR-Qualitätsstufen 0 / 2 / 5 mit `libmp3lame`. Opus: 192 / 128 / 96 kbit/s. FLAC bleibt verlustfrei, unabhängig von der Qualitätsstufe.
- Kanalzahl und Samplerate werden in den Originalzustand zurückgesetzt (sofern die Encoder-Pipeline keine formatspezifische Anpassung verlangt).
- Dateiliste, Statusfilter, Warteschlangensteuerung und Fortschritt bleiben sichtbar.

## Experten-Modus

- Schalter **Experten-Modus** öffnet einen kompakten, scrollbar angeordneten Einstellungsbereich.
- Alle bisherigen Details bleiben erreichbar: Pfad zur `ffmpeg.exe`, direkter LAME-Betrieb, parallele Jobs, VBR/ABR/CBR, Bitraten, Sampleraten, Kanalmodus, eigene Profile, Metadatenbenennung, Unterordner und Ausgabevorschau.
- Eine Änderung im Experten-Modus wird nicht automatisch durch einen vereinfachten Qualitätswert überschrieben.
- Beim Zurückschalten in den Standardmodus werden die sichtbaren einfachen Qualitätsvorgaben wieder übernommen; diese Änderung erfolgt bewusst beim Moduswechsel.
- Der Experten-Schalter wird in der portablen `LameXPNext.ini` als `ui/expertMode` gespeichert. Die bestehenden `profiles/`-Einträge bleiben unverändert.

## Windows-Praxistest

1. Im Standardmodus WAV-Dateien importieren, **MP3 / Hoch** wählen und konvertieren. Ausgabe prüfen.
2. MP3-Qualität **Standard** und **Platzsparend** testen. Encoder-Parameter und Ausgabevalidierung dürfen keine Regression zeigen.
3. FLAC und Opus über die einfache Qualitätswahl testen. FLAC muss verlustfrei bleiben; Opus ist für die drei Stufen entsprechend eingestellt.
4. **Experten-Modus** aktivieren: bekannte VBR-/CBR-/ABR-, Sampleraten-, Kanal- und Metadatenoptionen müssen erreichbar sein.
5. Ein zuvor gespeichertes Profil laden und eine Konvertierung testen. Danach Programm neu starten und gespeichertes Profil kontrollieren.
6. Während Konvertierungen laufen Modus wechseln und Dateiliste/Statusfilter prüfen. Die Queue und ihre Aufträge dürfen dadurch nicht automatisch abgebrochen werden.
7. Zwischen Modusarten wechseln und nach einem Programmneustart überprüfen, ob der zuletzt verwendete Experten-Schalter erhalten geblieben ist.
8. Bei kleiner Fensterhöhe den scrollbar angeordneten erweiterten Bereich prüfen; Dateiliste und Fortschritt müssen bedienbar bleiben.

## Qualitätssicherung

`SimpleExpertUiTests` ist ein Qt-Offscreen-Test. Er überprüft die Qualitätszuordnungen, Sichtbarkeit der Experteneinstellungen und dass Änderungen im Experten-Modus nicht durch die Standard-Qualitätseinstellungen überschrieben werden. Die bisherigen Dateilisten-, Warteschlangen-, Codec- und Validierungstests bleiben Bestandteil der CI.

## Geplante spätere Erweiterungen

Eine stärker ausdifferenzierte visuelle Überarbeitung, kontextbezogene Hilfen und eine sichere, optionale FFmpeg-/FFprobe-Updateverwaltung folgen in späteren Entwicklungsständen.
