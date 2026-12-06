# GUI-Leitlinien für LameXP Next (ab v0.15)

Ziel: Einsteiger sollen häufige Aufgaben ohne Erklärung erledigen können; erfahrene Anwender behalten die volle Kontrolle. Leitlinien orientieren sich an Microsoft Windows App Design, Qt Widgets Accessibility/High-DPI, WCAG 2.2 als freiwilligem Qualitätsmaßstab und Forschung zu komplexen Anwendungen von Nielsen Norman Group.

## Verbindliche Designprinzipien für unsere Weiterentwicklung

1. **Eine Hauptaufgabe pro Ansicht:** Quellen auswählen → Ausgabeformat/Qualität → Zielordner → Konvertieren. Dateiliste und Fortschritt sind dauerhaft auffindbar; nebensächliche Optionen nicht im Vordergrund.
2. **Kontext statt irrelevanter Kontrolle:** Im Easy-Mode bei FLAC keine Qualitätswahl; MP3 und Opus zeigen sie. Im Experten-Modus nur formatspezifisch sinnvolle Parameter aktivieren. Deaktivierte oder verborgene Optionen dürfen keine unbemerkten Seiteneffekte haben.
3. **Progressive Offenlegung:** Easy-Mode hat maximal die häufig benötigten Parameter; Expertenoptionen in logisch beschrifteten Gruppen statt einer langen undifferenzierten Liste. Mittelfristig „Audio“, „Metadaten/Dateinamen“, „Encoder/Leistung“.
4. **Vorhersehbare Aktionen:** Datei hinzufügen, Konvertieren, Pausieren, Abbrechen und Wiederholen an konsistenten Orten. Potenziell gefährliche Aktionen räumlich trennen und bei Bedarf bestätigen.
5. **Vollständiges Statusfeedback:** Dateistatus nicht ausschließlich über Farbe kommunizieren. Wartend, Läuft, Konvertiert/geprüft, Fehlgeschlagen und Abgebrochen durch Text und Symbole unterscheidbar. Prozentwerte nur bei verlässlicher Messung.
6. **Gute Fehlerbehandlung:** Fehlermeldung verständlich, technische Details auf Wunsch, kein stilles Überschreiben; Wiederholung nach Korrektur der Ursache.
7. **Tastatur und Assistenztechnik:** Tab-Reihenfolge, sichtbarer Fokus, Alt+Beschriftungs-Mnemonics/Shortcuts, zugängliche Namen/Beschreibungen für Qt-Widgets, Screenreader prüfen.
8. **Skalierbarkeit:** Layouts statt fixer Koordinaten; testen bei 100%, 125%, 150%, 200% Windows-Skalierung und kleinem Fenster. Beschriftungen dürfen weder abgeschnitten noch überlagert werden.
9. **Lesbarkeit:** Typografiehierarchie, Abstände und Ausrichtung systematisch; ausreichender Kontrast (WCAG 2.2: normaler Text 4,5:1, großer Text 3:1 als Orientierung) und ausreichend große Klickziele. Keine Information nur in Tooltips verstecken.
10. **Gestaltung vor Implementierung prüfen:** Für jede neue Ansicht kurze Aufgabenfolge, Keyboard-/Screenreader-/High-DPI-Test und Vergleich eines Easy- mit einem Experten-Workflow.

## Layout-Vorschlag für v0.15-Feinschliff / v0.16

- **Kopfbereich:** LameXP Next, Modus-Umschalter, optional Hilfe.
- **Dateibereich:** große Dropzone/Liste mit Statusfiltern und gruppierten Dateikommandos.
- **Konvertierungsbereich:** Ausgabeformat, Qualität nur für MP3/Opus, klarer Zielordner, Hauptaktion „Konvertieren“.
- **Experten-Optionen:** thematische Reiter oder Bereiche: Audio, Metadaten/Benennung, Encoder/Leistung. Technische Parameter nicht mit Dateiaktionen vermischen.
- **Fußbereich:** Warteschlange, Gesamtfortschritt, Ergebniszusammenfassung und verständliche Fehlermeldungen.

## Automatische und manuelle Checks

- Qt-Offscreen-Tests: Qualität bei FLAC unsichtbar, MP3/Opus sichtbar; Qualitätsstufen korrekt; Expertenschalter erhält detaillierte Parameter.
- Regression: v0.14-Filter, Queue v0.13, Ausgabeprüfung v0.12, Profile v0.10.
- Windows-Praxistest: kleine Fensterhöhen, hohe Skalierung, Tastaturnavigation, Quellpfade mit Umlauten und langen Namen.

## Quellen

- Microsoft, Windows App Design Basics: https://learn.microsoft.com/windows/apps/design/basics/
- Microsoft, Layout and Spacing: https://learn.microsoft.com/windows/apps/design/basics/content-basics
- Qt, Accessibility: https://doc.qt.io/qt-6/accessible.html
- Qt, High DPI: https://doc.qt.io/qt-6/highdpi.html
- W3C, WCAG 2.2: https://www.w3.org/TR/WCAG22/
- Nielsen Norman Group, 8 Design Guidelines for Complex Applications: https://www.nngroup.com/articles/complex-application-design/

Die WCAG-Vorgaben sind hier **freiwillige Produktziele**, keine pauschal behaupteten gesetzlichen Anforderungen an dieses Entwicklungsprojekt.
