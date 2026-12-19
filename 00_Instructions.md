# PO_App – Anweisungen

> Dieses Dokument enthält die Anweisungen für die Entwicklung der PO_App.
> Die Abschnitte unten dienen als Vorlage – ersetze die Platzhalter durch deine Inhalte.

---

## 1. Ziel der heutigen Session

Beschreibe hier, was in der aktuellen Session umgesetzt werden soll.

2026.12.15-A [ ] CRUD (Create, Update, Delete)
	Findings:
		- Dialog 'Entwickler bearbeiten'->'Arbeitspensum' : Die Daten Von, Bis, Pensum sind erst OK - Update ersichtlich, müssten aber gleich nach dessen Eingabe angezeigt werden
			→ behoben 2026-12-15: Spaltenbreiten richten sich jetzt nach den Eingabefeldern (Datum, Pensum), neue Zeilen sind sofort lesbar
		- [] Entwickler hat Namen und Vornamen
			→ behoben

---

## 2. Projektübersicht

### 2.1 Zweck der Applikation

Die soll einem PO (Productowner) helfen, die vorhandenen Kapazitäten der Entwickler auf Stories zu verteilen. Die Stories werden wärend der Sprints abgearbeitet.
Die Zeit hat ein finales Ziel, einen PR (Production-Release) und sie wird in Sprints aufgeteilt.
Bis zum PR müssen verschiedene Features implementiert werden. Pro Feature gibt es einen Epic.

### 2.2 Technologie / Rahmenbedingungen

Die Technology ist irelevant. Die Applikation soll als executable (*.exe) auf einem Windows 11 PC lauffähig sein.
Keine Netzwerkzugriffe.
Daten sind in einem json File zu speichern, unverschlüsselt.

### 2.3 Ordnerstruktur

```text
PO_App/
├── 00_Instructions.md
├── build.ps1        # Build + Deployment
├── src/             # Quellcode (C++ / Qt, CMake)
├── build/           # Build-Zwischendateien (generiert)
├── bin/             # Lauffähige PO_App.exe (generiert)
└── docs/
```

---

## 3. Anforderungen

### 3.1 Funktionale Anforderungen

0. Menubaum wiefolgt (vertikal statt horizontal)
	Datei
	|	+ Neu
	|	+ Öffnen
	|-------------------------
	|	+ Speichern
	|	+ Speichern unter...
	|-------------------------
	|	+ Beenden
	Data
		+ Entwickler
			+ Aktive
			+ Inaktive

1. Ich will Entwickler erfassen können.
   Pro Entwickler sind die folgenden Eingaben erfolderlich:
	- Namen, Vornamen
	- mehrere Arbeitspensen in [%], welche jeweils für eine bestimmte Zeit gültig ist
		Wird auf ein bestehendes Arbeitspensum ein neues erfasst, so ist das Start-Datum des neuen Pensums gleich dem End-Datum des vorgänger Pensums + 1Tag
	- Wochentage, an welchen er nicht für das Projekt tätig ist, halbe Wochentage sind möglich, mittels Checkboxes einstellbar
	- Liste mit den Ferien jeweils von bis, auch Tageweise
	- Perioden, wo der Entwickler an einem anderen Projekt arbeitet
	- ein Entwickler kann aktive oder inaktiv sein (setzen auf aktiv oder inaktive, siehe unten)
	
  Die erfassten Entwickler sollen im Hauptfenster nicht sichtbar sein.
  Es gibt eine Liste mit den aktiven und eine Liste mit den inaktiven Entwicklern.
  Ein oder mehrere Entwickler können mittels Checkbox angewählt werden.
  [Update] Ist ein Entwickler angewählt, so öffenet sich über den Button 'Update' der Dialog, wo seine Daten angepasst werden können. Sind mehrere Entwickler angewählt, so wird der 'Update' Button deaktiviert.
  [Delete] Ist 1...n Entwickler angewählt, so können diese über den Button 'Remove' komplett aus dem System entfernt werden (1 mal nachfragen vor dem Löschen, nicht für jeden Entwickler).
  [Activate / Deactivate] Ist 1...n Entwickler in der entsprechende Liste angewählt, so können mittels der Buttons 'Deactivate' / 'Active' dessen Aktiv-Status angepasst werden.


### 3.2 Nicht-funktionale Anforderungen

Dialoge um Entwickler, Stories etc. soll über einen Menubar gemacht werden. Jedes Menu-Item soll über einen Shortcut erreicht werden.

#### 3.2.1 Detailstufe (Header 4)

Text auf vierter Gliederungsebene.

##### Header 5

Text auf fünfter Gliederungsebene.

###### Header 6

Text auf sechster Gliederungsebene.

---

## 4. Vorgaben für Claude

> **Wichtig:** Hier stehen Regeln, die bei jeder Session gelten sollen.

- Code schreiben und kompilieren/ausführen (bei jeder Session soll ein lauffähiges Executable erstell werden, welches durch Doppelcklich startet)
- Kommentare auf Englisch

---

## 5. Notizen & Entscheidungen

| Datum      | Entscheidung | Begründung |
|------------|--------------|------------|
| 2026-12-15 | Qt 6.11.1 Widgets (C++17), MinGW 13.1, CMake/Ninja | Kein .NET SDK installiert, Qt-Toolchain vorhanden; liefert native .exe |
| 2026-12-15 | Build via `build.ps1` → lauffähige `bin\PO_App.exe` (inkl. Qt-DLLs via windeployqt) | Start per Doppelklick ohne installiertes Qt |
| 2026-12-15 | Daten standardmässig in `Dokumente\PO_App\po_app_data.json`, zuletzt verwendete Datei wird gemerkt | Lokal, unverschlüsselt, keine Netzwerkzugriffe |
| 2026-12-15 | Menü gemäss 3.1 Punkt 0. Shortcuts: Ctrl+N/O/S, Ctrl+Shift+S, Ctrl+Q, Ctrl+Shift+A (Aktive), Ctrl+Shift+I (Inaktive) | Jedes Menu-Item per Shortcut erreichbar |
| 2026-12-15 | Neue Entwickler über Button „Neu…“ im Fenster *Aktive* (Alt+N), nicht über ein eigenes Menu-Item | Menübaum enthält keinen Punkt „Neu“ für Entwickler; neue Entwickler sind aktiv |
| 2026-12-15 | Buttons in den Listen per Alt-Taste: Alt+U Update, Alt+R Remove, Alt+D/Alt+A Deactivate/Activate; Doppelklick auf Zeile = Update | Bedienung per Tastatur |
| 2026-12-15 | Feld `active` im JSON; ältere Dateien ohne dieses Feld → alle aktiv | Kompatibilität mit bestehenden Daten |
| 2026-12-15 | Name und Vorname getrennt (`lastName`, `firstName` im JSON), beide Pflicht; Listen sortiert nach Name, dann Vorname | Anforderung 3.1 Punkt 1; altes Feld `name` wird als Name übernommen, Vorname im Dialog nachtragen |
| 2026-12-15 | Nur Pensen werden verkettet (neuer Start = Ende Vorgänger + 1 Tag); neue Ferien / andere Projekte starten heute | Anforderung 3.1 Punkt 1 |
| 2026-12-15 | Arbeitspensen dürfen sich nicht überschneiden; neue Entwickler haben Sa/So standardmässig frei | Eindeutiges Pensum pro Tag |

---

## Anhang: Formatierungs-Spickzettel

**Fett**, *kursiv*, ***fett und kursiv***, ~~durchgestrichen~~, `Inline-Code`

[Link-Text](https://example.com)

> Zitat / Hinweisblock

```cpp
// Codeblock mit Syntax-Highlighting
int main() { return 0; }
```

- Aufzählung
  - Eingerückte Aufzählung

1. Nummerierte Liste
2. Zweiter Punkt

- [ ] Offene Checkbox
- [x] Erledigte Checkbox

---
