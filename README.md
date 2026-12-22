# SwellChop - VST3 für FL Studio (Windows)

Findet Pausen in Vocals und füllt sie mit **Riser**, **Stutter** oder **LFO**-Effekten.
Nur VST3, kein Standalone.

## 1. Bauen mit GitHub (kein Visual Studio nötig)

1. Auf github.com einloggen, **New repository** -> Name `SwellChop` -> **Private** -> Create.
2. Den ZIP-Inhalt entpacken. Im Ordner `SwellChop` liegen `CMakeLists.txt`, `Source`, `README.md` und der **versteckte** Ordner `.github`.
   (Windows Explorer: Ansicht -> Anzeigen -> Ausgeblendete Elemente.)
3. Im Repository **Add file -> Upload files**: ALLES hineinziehen, auch `.github`. Falls `.github` beim Ziehen fehlt: **Add file -> Create new file**, Dateiname `.github/workflows/main.yml` eintippen und den Inhalt der Datei einfügen. Dann **Commit changes**.
4. Reiter **Actions**: der Workflow "Build SwellChop" läuft (ca. 10-15 Minuten, beim ersten Mal lädt er JUCE).
5. Wenn der Lauf grün ist: anklicken, unten bei **Artifacts** `SwellChop-VST3-Windows` herunterladen und entpacken.
6. Den Ordner `SwellChop.vst3` nach `C:\Program Files\Common Files\VST3` kopieren.
7. FL Studio: **Options -> Manage plugins -> Find installed plugins** (Verify plugins), danach SwellChop in der Liste (Effekte) auf einen Mixer-Slot laden.

## 2. Bedienung

1. **Vocal laden**: WAV/MP3 auf die Wellenform ziehen oder **LOAD**. Oder **CAPTURE** klicken und in FL abspielen - die Aufnahme stoppt nach spätestens 20 s (oder mit STOP).
   Dateien über 20 s: es erscheint ein Dialog, in dem du einen 20-s-Ausschnitt wählst.
2. Die Wellenform zeigt immer 10 s (mit Scrollbalken, Mausrad scrollt). Kürzere Clips stehen links.
3. **Pausen** werden automatisch erkannt (nur zwischen Wörtern). THRESHOLD (oder AUTO) und MIN PAUSE steuern die Erkennung. Jede Pause hat einen Button mit Startzeit, Länge in Sekunden und in Takten (BPM vom Host). Klick springt dorthin.
4. Effekt wählen (**RISER / STUTTER / LFO**). Das Ergebnis wird automatisch im Hintergrund gerendert (unterer Wellenform-Bereich).
   - Riser: Quelle = Wort NACH der Pause, umgekehrter Hall, endet exakt am Wortanfang.
   - Stutter: Quelle = Ende VOR der Pause, wiederholt. CHAIN schickt das Ergebnis zusätzlich durch den Riser.
   - LFO: Ziel Filter/Volume/Pan/Pitch, Formen Sine/Tri/Saw/Square/Draw, Rate synchron oder frei, Rate Rise.
   - QUELLE-Knopf oder der Griff am Rand der Quelle in der Wellenform ändert die Quelllänge. FIT TO PAUSE passt die Effektlänge an die Pause an.
   - Zusatz: Phone, Chorus, Tremolo, Reverb, Pulse (Gate).
5. **PLAY WORD** spielt die Quelle, **PREVIEW** das Ergebnis (LOOP optional). Beim Abspielen wird der Eingang stumm geschaltet.
6. **DRAG WAV**: Ergebnis (24 Bit WAV) in die FL-Playlist ziehen. Der Dateiname enthält die Pausenposition. **SAVE WAV** speichert, **ALLE PAUSEN RENDERN** erzeugt für jede Pause eine Datei.
7. Vocal, Pausen und alle Einstellungen werden im FL-Projekt gespeichert.

## 3. Aufbau des Codes
`Source/Common.h` (Parameter-IDs, Hilfsfunktionen), `Source/Engine/` (PauseDetector, RiserEngine, StutterEngine, LfoEngine, FX, Renderer), `Source/PluginProcessor.*` (Capture, Hintergrund-Rendering, State), `Source/UI/` und `Source/PluginEditor.*` (Oberfläche).

## 4. Lokal mit Visual Studio (optional)
`cmake -B build -G "Visual Studio 17 2022" && cmake --build build --config Release` (JUCE wird automatisch geladen).
