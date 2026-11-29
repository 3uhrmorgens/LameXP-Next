# v0.14 – Filterbare Dateiliste und Stapelübersicht

**Entwicklungsfassung. Kein offizielles Release; erst nach Windows-Praxistest in main übernehmen.**

## Neue Funktionen

- **Statusfilter** über der Dateiliste: Alle, Wartend (einschließlich noch nicht gestarteter Dateien), Aktiv, Erfolgreich, Fehlgeschlagen und Abgebrochen. Die Filterung ändert keine aktiven Jobs.
- **Statuszählung** zeigt jederzeit die Anzahl aller Dateien, bereit/wartend, aktiv, erfolgreich, fehlgeschlagen und abgebrochen.
- **Sichtbare auswählen** markiert nur die derzeit sichtbaren Einträge. Das unterstützt die vorhandenen Aktionen zum gezielten Entfernen wartender Jobs, zum Wiederholen fehlgeschlagener Jobs und zum Anzeigen von Fehlerdetails.
- **Abgeschlossene aus Liste entfernen** entfernt erfolgreiche und abgebrochene Einträge nur nach Ende der laufenden Warteschlange. Die bereits erzeugten Dateien bleiben unverändert auf der Festplatte. Fehlgeschlagene Einträge bleiben für Fehlerdetails und Wiederholung erhalten.
- **Stapelübersicht** unter dem Gesamtfortschritt zeigt Erfolge, Fehlversuche, Abbrüche und abgeschlossene Aufträge. Auch fehlgeschlagene/abgebrochene Aufträge zählen als abgeschlossen, nicht automatisch als erfolgreich.

## Windows-Testplan

1. 6–10 WAVs hinzufügen. Filter wechseln und darauf achten, dass bei **Wartend** noch nicht gestartete Dateien angezeigt werden; **Alle** zeigt alles.
2. Mit einem parallelen Job starten und pausieren. Die Filter **Aktiv** und **Wartend** prüfen. Nach Fortsetzen müssen unveränderte Ergebnisse entstehen.
3. Nur die sichtbaren wartenden Dateien auswählen, **Ausgewählte Wartende entfernen**. Nicht sichtbare/andere wartende Dateien dürfen nicht entfernt werden.
4. Stapel bis zum Ende laufen lassen: Anzahl **Erfolgreich** und die Stapelübersicht mit der Anzahl der tatsächlich überprüften Ausgabedateien vergleichen.
5. Per absichtlich umbenannter Quelldatei einen Fehler provozieren. Im Filter **Fehlgeschlagen** auswählen und über **Fehlerdetails** prüfen; danach die Datei rückbenennen und **Fehlgeschlagene wiederholen** testen.
6. Sobald keine Konvertierung mehr läuft, **Abgeschlossene aus Liste entfernen**. Dateien im Ausgabeordner dürfen nicht gelöscht werden; Fehler müssen für Wiederholung erhalten bleiben.
7. Bei laufendem Stapel **Liste leeren** oder **Abgeschlossene aus Liste entfernen** versuchen: die Software muss das gefährliche Entfernen verweigern.
8. Filterwechsel während des Stapels dürfen keine laufenden Aufträge abbrechen.

## Architektur

Die Statusanzeige verwendet bereits bestehende `Qt::UserRole`-Zustände in der `QListWidget`-Liste; pro Datei bleibt der zugehörige Job in der Warteschlange unabhängig vom sichtbaren Filter. Der Qt-Offscreen-Test `FileListUiTests` prüft Filter, Auswahl und sicheres Löschen abgeschlossener Listeneinträge. Bestehende Codec- und Queue-Tests bleiben erhalten.

## Vorerst nicht Bestandteil von v0.14

Keine neue Encoder-Oberfläche und kein Experten-Modus (geplant für v0.15), keine automatische FFmpeg-Aktualisierung (spätere Version), keine Änderungen an den Codecs.
