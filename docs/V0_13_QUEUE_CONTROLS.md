# v0.13 – Warteschlange, Fehlerdetails und gezieltes Wiederholen

**Entwicklungsversion, noch nicht auf `main` freigegeben.**

## Neue Bedienung

- **Warteschlange pausieren / fortsetzen:** Stoppt ausschließlich den Start **neuer** Jobs; bereits laufende Konvertierungen und die nachgelagerte FFprobe-Prüfung laufen weiter. Der Button zeigt den aktuellen Zustand und die Anzahl wartender/aktiver Aufträge.
- **Ausgewählte Wartende entfernen:** Markierte, noch nicht gestartete Jobs werden aus der Warteschlange entfernt; bereits aktive Jobs bleiben unberührt. **Alle abbrechen** funktioniert weiter wie bisher.
- **Fehlerdetails:** Markierte fehlgeschlagene Jobs zeigen verständliche Hinweise und die ursprüngliche technische Fehlermeldung im aufklappbaren Detailbereich.
- **Fehlgeschlagene wiederholen:** Markierte Fehlversuche werden nach Ende des laufenden Stapels mit ihren ursprünglichen Codec- und Profileinstellungen erneut eingereiht. Vorhandene Ziele werden nicht überschrieben; bei Konflikten wird ein neuer Suffixname vergeben.
- Abgebrochene/entfernte Aufgaben werden nicht als echte Codec-Fehler zum Wiederholen angeboten.

## Sicherheit und Grenzen

- Pausieren bedeutet **nicht** eine Unterbrechung von FFmpeg im laufenden Job.
- Wiederholen ist erst zulässig, wenn keine Jobs mehr laufen oder warten. Einstellungen des ursprünglichen Konvertierungsversuchs werden aus dem aktuellen Programmspeicher übernommen, nicht als dauerhafte Fehlerhistorie gespeichert.
- Weitere größere Fehlerbehandlung/GUI-End-to-End-Tests sind separat nötig; dieser Stand ist keine stabile Veröffentlichung.

## Testplan Windows

1. Einige große WAV-Dateien hinzufügen, maximal einen parallelen Job wählen. Konvertierung starten und **Warteschlange pausieren**: der erste läuft zu Ende; weitere bleiben wartend. Mit **fortsetzen** laufen sie weiter.
2. Bei pausierter Warteschlange zwei wartende Einträge markieren und **Ausgewählte Wartende entfernen** wählen. Die anderen Aufträge bleiben erhalten.
3. Einen nachvollziehbaren Fehler provozieren (z.B. Zielordnerzugriff nach Start entziehen), danach betroffenen Eintrag markieren und **Fehlerdetails** öffnen; verständlichen Hinweis und technischen Detailtext prüfen.
4. Nach dem Ende des Stapels den fehlgeschlagenen Eintrag markieren und **Fehlgeschlagene wiederholen** drücken. Prüfen, dass die gewählten Audioeinstellungen unverändert bleiben.
5. Falls zwischen zwei Versuchen eine Ausgabedatei mit demselben Namen existiert, muss die Wiederholung einen freien Dateinamen verwenden, statt vorhandene Ausgaben zu überschreiben.
6. Reguläre Konvertierung, Fortschritt und dauerhafte Anzeige **Konvertiert und geprüft ✓** erneut prüfen.

## CI-Abdeckung

`QueueControlTests` prüft Pausieren ohne Starten neuer Prozesse, gezieltes Entfernen wartender Aufträge, erneutes Einreihen sowie die Ablehnung doppelter Zielpfade. Die bestehenden Codec-/Validierungstests laufen weiterhin.
