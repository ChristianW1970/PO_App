# PO_App – Anweisungen

> Dieses Dokument enthält die Anweisungen für die Entwicklung der PO_App.
> Die Abschnitte unten dienen als Vorlage – ersetze die Platzhalter durch deine Inhalte.

---

## 1. Ziel der heutigen Session

Beschreibe hier, was in der aktuellen Session umgesetzt werden soll.
2026.12.19-A [] Entwickler ohne Wochentagen, an welchen sie arbeiten
		→ umgesetzt 2026-12-19, zusammen mit den Anforderungen 0.1 bis 4 aus Kapitel 3.1
	Findings 2026.12.19-A1:
		- Werden die Fachbereiche direkt aus dem Dialgo für den Entwickler erstellt, dann ist der Dialog Data => 'Fachbereiche (für alle Projekte) leer
			Auch nach Restart sind keine Fachbereicher sichtbar
			<FIXED> 2026-12-19: Apply/Enter speichern in jedem Dialog sofort in die Datei, auch wenn der äussere Dialog danach mit Cancel geschlossen wird
		- Aus dem Dialog 'Production-Release' heraus müssen
			- neue Features erstellt werden können
			- neue Sprints erstellt werden können
			<FIXED> 2026-12-19: Buttons 'Neues Feature...' und 'Neuer Sprint...'
		- Dialog 'Story erstellen'
			- Entwickler sind leer
			- Fachbereich sind leer
			<FIXED> 2026-12-19: gleiche Ursache, Entwickler und Fachbereiche waren nie gespeichert
		- nach einem Restart sind alle Entwicker verschwunden
			<FIXED> 2026-12-19: gleiche Ursache
	Findings/Changes 2026.12.19-A2
		- Entwickler sind unabhängig vom Projekt
			<FIXED> 2026-12-19: eigene Datei entwickler.json; Entwickler aus bestehenden Projekten werden beim Öffnen übernommen
		- Epic kriegt einen Namen
			<FIXED> 2026-12-19
		- Anpassungen aus Kapitel 3.1: Sortieren per Kopfzelle, Spalten der Dialoge 'Aktive/Inaktive Entwickler' und 'Stories', Status der Story
			<FIXED> 2026-12-19
	Findings/Changes 2026.12.19-A3
		- Status Entwickler um 'Ausgeschieden' erweitert
			<FIXED> 2026-12-19: Menüpunkt, Liste und Button 'Ausgeschieden'; Entwickler können nicht mehr gelöscht werden
	Findings/Changes 2026.12.19-A4
		Entwickler_Status sind Projekt_unabhängig
			<FIXED> 2026-12-19: Status liegt beim Entwickler in entwickler.json, gilt also für alle Projekte
		Story_Status sind Projekt_unabhängig
			<FIXED> 2026-12-19: Liste für alle Projekte, bearbeitbar über Data => 'Story-Status' (Alt+3); Vorgabe gemäss Kapitel 3.1
		Dialog 'Story bearbeiten' gemäss Kapitel 3.1
			<FIXED> 2026-12-19: neue Reihenfolge; Entwickler werden nach Fachbereich gefiltert

2026.12.15-A [ ] CRUD (Create, Update, Delete)
	Findings:
		- Dialog 'Entwickler bearbeiten'->'Arbeitspensum' : Die Daten Von, Bis, Pensum sind erst OK - Update ersichtlich, müssten aber gleich nach dessen Eingabe angezeigt werden
			<FIXED> 2026-12-15: Spaltenbreiten richten sich jetzt nach den Eingabefeldern (Datum, Pensum), neue Zeilen sind sofort lesbar
		- [] Entwickler hat Namen und Vornamen
			<FIXED>

---

## 2. Projektübersicht

### 2.1 Zweck der Applikation

Sie soll einem Product_Owner (PO)) unterstützen, die Realisierung verschiedener Features inner halb einer verfügbaren Zeit durch die vorhandenen Entwickler zu planen.
Dies soll für verschiedene Produkte gemacht werden können.

### 2.2 Technologie / Rahmenbedingungen

Die Technology ist irelevant. Die Applikation soll als executable (*.exe) auf einem Windows 11 PC lauffähig sein.
Keine Netzwerkzugriffe.
Daten sind in json Files zu speichern, unverschlüsselt.

### 2.3 Ordnerstruktur

```text
PO_App/
├── 00_Instructions.md
├── build.ps1        # Build + Tests + Deployment
├── src/             # Quellcode (C++ / Qt, CMake)
│   ├── model/       # Daten und JSON-Dateien, ohne Oberfläche
│   ├── ui/          # Hauptfenster und Dialoge
│   └── tests/       # Automatische Tests
├── build/           # Build-Zwischendateien (generiert)
├── bin/             # Lauffähige PO_App.exe (generiert)
└── docs/
```

---

## 3. Anforderungen

### 3.1 Funktionale Anforderungen

0.1 Menubaum wiefolgt (vertikal statt horizontal, Shortcuts in {}, {###} explizit kein Shortcut erstellt werden)
	Datei
	|	+ Neues Projekt erstellen	{###}
	|	+ Projekt öffnen 			{Alt + o}
	|-------------------------
	|	+ Projekt speichern 		{Ctrl + s}
	|	+ Projekt speichern unter...{Ctrl + Alt + s}
	|-------------------------
	|	+ Programm beenden 			{Alt + F4}
	Data
	|	+ Entwickler
	|	|	+ Aktive 				{Alt + e + a}
	|	|	+ Inaktive  			{Alt + e + i}
	|	|	+ Ausgeschieden			{###}
	|	+ Epic/Features
	|	|	+ erstellen  			{Alt + f + c}
	|	|	+ update				{Alt + f + u}
	|	+ Sprint
	|	|	+ erstellen				{Alt + s + c}
	|	|	+ update				{Alt + s + u}
	|	+ Story
	|	|	+ erstellen				{Alt + 1}
	|	|	+ update				{Alt + 2}
	|	+ Production-Release
	|	|	+ erstellen				{###}
	|	|	+ update				{###}

0.2 Algemeine Anforderungen
	Dialog:
		Ein Dialog muss immer die folgenden Buttons haben:
			- Apply : vorzeitiges Speichern der gemachten Änderungen
			- Cancel : die Änderungen, nach dem letzten Apply, werden verworfen und der Dialog geschlossen
			- Enter : die Änderungen werden gespeichert und der Dialog geschlossen
			
	Tabellen
		Sortieren : Click auf die Kopfzelle sortiert auf- oder absteigend
	
1. Entwickler
	Der Entwickler realisiert die Features für ein Produkt. Er hat eine gewisse Kapazität. Die Einheit für Kapazität ist [Tag]
	Ebenso hat der Entwickler ein oder mehrere Fachbereiche, in welchen er besonders viel Knowhow hat.
	Entwickler sind Projekt_unabhängig
	Attribute
		- Namen, Vornamen
		- mehrere Arbeitspensen in [%], welche jeweils für eine bestimmte Zeit gültig ist
			Wird auf ein bestehendes Arbeitspensum ein neues erfasst, so ist das Start-Datum des neuen Pensums gleich dem End-Datum des vorgänger Pensums + 1Tag
		- Liste mit den Ferien jeweils von bis, auch Tageweise
		- Perioden, wo der Entwickler an einem anderen Projekt arbeitet
		- Entwickler_Status {Aktive, Inaktive, Ausgeschieden} Ist er im Status 'Ausgeschieden', so kann er bei keiner Story mehr ausgewählt werden
			Entwickler_Status ist Projekt_unabhängig
	
	Dialoge 'Aktive Entwickler' und 'Inaktive Entwickler'
		Reihenfolge der Tabelle
			1) Vornamen + Nachnamen
			2) Fachbereiche (tabelarische Liste in der Zelle, pro Fachbereich eine Zeile)
			3) Pensum
			4) Andere Projekte (tabelarische Liste in der Zelle, pro anderem Projekt eine Zeile)
			5) Ferien (tabelarische Liste in der Zelle, pro anderem Ferieneintrag eine Zeile)
	
  Die erfassten Entwickler sollen im Hauptfenster nicht sichtbar sein.
  Es gibt eine Liste mit den aktiven und eine Liste mit den inaktiven Entwicklern.
  Ein oder mehrere Entwickler können mittels Checkbox angewählt werden.
  [Update] Ist ein Entwickler angewählt, so öffenet sich über den Button 'Update' der Dialog, wo seine Daten angepasst werden können. Sind mehrere Entwickler angewählt, so wird der 'Update' Button deaktiviert.
  [Delete] Ein Entwickler kann niemals gelöscht werden
  [Activate / Deactivate / Retiered] Ist 1...n Entwickler in der entsprechende Liste angewählt, so können mittels der Buttons 'Deactivate' / 'Active' / 'Ausgeschieden' dessen Status angepasst werden.
  
2. Epic, Feature und Story
	Ein PO hat die Verantwortung, dass das Produkt verschiedene Features hat.
	Ein Feature ist gleichbedeutend wie ein Epic. Aus Produktsicht spricht man Feature, aus Sicht des Aufwandes spricht man von Epic.
	Ein Epic hat einen zu definierenden Aufwand. Die Einheit für den Aufwand ist Storypoint. Ein Storypoint entspricht einem Tag.
	Der Aufwand, um ein Feature zu realisieren, wird in verschieden Stories aufgeteilt
	Da ein Feature durch Stories realisiert wird, muss aus dem Dialog 'Epic erstellen' der Dialog zum erstellen einer Story aufgerufen werden können.
	Diese Story gehört dann automatische zum entsprechenden Epic.
	Epic/Feature
		Attribute
			- Namen
			- Beschreibung
			- geschätzter Totalaufwand und das Feature zu realisieren
			- Stories um das Feature zu realisieren
		Action
			- Neue Story erstellen
			
		Dialog 'Epic/Feature erstellen'
			- Total Aufwand aller Stories
			- Rest : Geschätzer Totalaufwand - Total Aufwand aller Stories

	Story
		Attribute
			- Name
			- Beschreibung
			- Aufwand in Storypoints um die Story zu erledigen, ganze Zahl
			- Story_Status
			- Sprint, für welchen sie geplant ist (sie sollte innerhalb dieses Sprints auch wieder beendet werden)
			- Entwickler, welcher für sie verantwortlich ist
			- Epic, zu welchem sie gehört
	
		Dialog 'Stories'
			Reihenfolge Tabelle
				1. Sprint
				2. Epic
				3. Name
				4. Status
				5. geschätzter Aufwand
				6. Fachbereich
				7. Entwickler
		Dialog 'Story bearbeiten'
			- Aufwand
			- Status
			- Epic
			- Sprint
			- Fachbereich
			- Entwickler (listet nur die Entwickler, welche über diese Fachbereiche verfügen, wie die Story verlangt)
			
	Story_Status	{Initial - Rejected - Ready - In Progress - Tested - Approved}
		Story_Status ist Projekt_unabhängig
		
3. Production_Release, Sprint, Sprintreview
	Der Production_Release (PR) ist der Meilenstein, wo eine neue Version eines Produktes in Produktion geht.
	Bei einem PR hat das Produkt zusätzliche Features.
	Die Zeit bis zum PR wird in Sprints aufgeteilt.
	Das Sprintreview schliesst eine Sprint ab. Es ist per default Bestandteil eines Sprints und hat einen Aufwand von 1 Tag.
	Production_Release
		Attribute
			- Datum
			- Features
		Actions
			- Sprints erstellen
			- Features erstellen
			
	Sprint
		Attribute
			- Nummer
			- Stories, welche abzuschliessen sind
				Story auswählen und öffnen via DoubleClick
		Action
			- Story erstellen

	Sprintreview
		Attribute
			- Sprint, welchen sie abschliessen
			- Datum
			- Aufwand : in der Regel 1 Tag, muss aber angepasst werden können
		
4. Fachbereich
	Um eine Story zu realsieren ist Knowhow in einem bestimmten Fachbereich notwendig.
	Die Fachbereiche sind in einer List zu speichern. Diese Liste ist unabhängig von einem bestimmten Projekt zu führen.
	Attribute
		- Namen
		- Beschreibung
		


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
| 2026-12-15 | Neue Entwickler über Button „Neu…“ im Fenster *Aktive* (Alt+N), nicht über ein eigenes Menu-Item | Menübaum enthält keinen Punkt „Neu“ für Entwickler; neue Entwickler sind aktiv |
| 2026-12-15 | Buttons in den Listen per Alt-Taste: Alt+U Update, Alt+R Remove, Alt+D/Alt+T Deactivate/Activate; Doppelklick auf Zeile = Update | Bedienung per Tastatur |
| 2026-12-15 | Feld `active` im JSON; ältere Dateien ohne dieses Feld → alle aktiv | Kompatibilität mit bestehenden Daten |
| 2026-12-15 | Name und Vorname getrennt (`lastName`, `firstName` im JSON), beide Pflicht; Listen sortiert nach Name, dann Vorname | Anforderung 3.1 Punkt 1; altes Feld `name` wird als Name übernommen, Vorname im Dialog nachtragen |
| 2026-12-15 | Nur Pensen werden verkettet (neuer Start = Ende Vorgänger + 1 Tag); neue Ferien / andere Projekte starten heute | Anforderung 3.1 Punkt 1 |
| 2026-12-15 | Arbeitspensen dürfen sich nicht überschneiden | Eindeutiges Pensum pro Tag |
| 2026-12-19 | Freie Wochentage entfernt; alte Dateien bleiben lesbar, die Angaben verschwinden beim nächsten Speichern | Ziel 2026.12.19-A |
| 2026-12-19 | Shortcuts gemäss 0.1. Fachbereiche zusätzlich unter *Data* (Alt+B) | Im Menübaum nicht enthalten, aber gemäss 3.2 über das Menü erreichbar |
| 2026-12-19 | Apply/Enter speichern sofort in die Projektdatei. Cancel verwirft nur die Eingaben des eigenen Dialogs seit dem letzten Apply | Anforderung 0.2; in Unterdialogen Gespeichertes ging sonst verloren |
| 2026-12-19 | „Neue Story…“ in einem neuen Epic oder Sprint speichert zuerst das Epic bzw. den Sprint | Die Story braucht ein gespeichertes Epic bzw. einen gespeicherten Sprint |
| 2026-12-19 | Mehrere Production-Releases pro Projekt; ein dort erstelltes Feature gehört automatisch dazu | Menü hat für den PR „erstellen“ und „update“ |
| 2026-12-19 | Story: Name ist Pflicht, Beschreibung optional, Fachbereich zusätzlich (optional) | Fachbereich folgt aus 3.1 Punkt 4 und den Findings |
| 2026-12-19 | Dateiformat Version 4. Ältere Projekte werden beim Öffnen umgewandelt, vorher entsteht eine Kopie `*.v1.bak` bis `*.v3.bak`. Fehlt bei Epic oder Story der Name, wird es die erste Zeile der Beschreibung; Story-Aufwand wird aufgerundet | Bestehende Projekte bleiben nutzbar |
| 2026-12-19 | Entwickler in `Dokumente\PO_App\entwickler.json`. Beim Übernehmen aus alten Projekten gilt gleicher Name + Vorname als dieselbe Person | Entwickler sind unabhängig vom Projekt; keine Duplikate |
| 2026-12-19 | Entwicklerlisten zeigen nur den Vornamen; bei gleichen Vornamen zusätzlich den Nachnamen | Anforderung 3.1 Punkt 1, Einträge bleiben unterscheidbar |
| 2026-12-19 | Ausgeschiedene Entwickler bleiben bei ihren bisherigen Stories eingetragen und können reaktiviert werden; neu auswählbar sind nur aktive | Entwickler werden nie gelöscht; Fehlklick lässt sich korrigieren |
| 2026-12-19 | Story ohne Fachbereich: alle aktiven Entwickler wählbar. Bereits gespeicherte, nicht passende Entwickler bleiben mit Hinweis „(Fachbereich fehlt)“ stehen, bis der Fachbereich geändert wird | Bearbeiten einer Story entfernt den Entwickler nicht stillschweigend |
| 2026-12-19 | Epic: Name ist Pflicht, Beschreibung optional. Neue Stories haben den Status „Initial“ | Wie bei der Story |
| 2026-12-19 | Tabellen sind anfangs nach der ersten Spalte sortiert; leere Werte zuerst, Status in fachlicher Reihenfolge | Anforderung 0.2 |
| 2026-12-19 | Beim Löschen von Epic oder Sprint bleiben die Stories ohne Zuordnung erhalten | Kein unbeabsichtigter Datenverlust |
| 2026-12-19 | Fachbereiche in `Dokumente\PO_App\fachbereiche.json`, werden bei Apply/Enter sofort gespeichert | Liste ist unabhängig vom Projekt |
| 2026-12-19 | Story-Status unter *Data* (Alt+3) bearbeitbar, gespeichert in `Dokumente\PO_App\story_status.json` (entsteht bei der ersten Änderung). Reihenfolge über die Position; neue Stories beginnen mit Position 1 | Story_Status ist projektunabhängig |
| 2026-12-19 | Wird ein Story-Status gelöscht, erhalten die Stories des offenen Projekts den ersten verbleibenden Status; andere Projekte zeigen „(unbekannt)“. Ein Status bleibt immer bestehen | Nur das offene Projekt ist geladen; eine Story hat immer einen Status |
| 2026-12-19 | Code getrennt in `model`, `ui` und `tests`; `build.ps1` bricht ab, wenn ein Test fehlschlägt | Die App wird weiter wachsen |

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
