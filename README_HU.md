# KASSADIN – VOICE OF THE VOID (fejlesztői csomag)

Ez a csomag a VST3 plugin **forrásprojektje**, nem kész, tesztelt Windows bináris.

## Változások (hibajavítás)
- CMake: statikus VC++ runtime (/MT), hogy ne kelljen a VC++ Redistributable.
- Reverb: dry szint 1.0, wet az aktivációval skálázva (nincs hangerőugrás).

## Mit tartalmaz?
- JUCE 8 / CMake alapú VST3 projekt
- 9 paraméter, VST3 automatizálással és projektállapot-mentéssel
- hangerőfüggő, simított effektaktiválás
- pitch, torzítás, szélesség, echo és reverb feldolgozás
- két élő szintmérő
- önálló, karakter nélküli, lila Void grafikus felület

## Fontos minőségi megjegyzés
Ez az első fejlesztői prototípus. A pitch-shifter egy egyszerű, két késleltetőfejes granular megoldás, ezért beszéd közben artefaktumokat okozhat. A hangminőség és a késleltetés még mérendő és finomítandó. A csomag nem tekinthető kiadási minőségű vagy FL Studio-ban tesztelt pluginnek.

## Fordítás Windows 11-en
Szükséges:
- Visual Studio 2022 (Desktop development with C++)
- CMake
- Git
- internetkapcsolat az első konfiguráláskor (JUCE letöltéséhez)

A `build_windows.ps1` futtatása PowerShellből konfigurálja és fordítja a VST3-at. A kimenet a `build/KassadinVoiceOfTheVoid_artefacts/Release/VST3/` mappában lesz.

## FL Studio
A VST3-at a szokásos VST3 könyvtárba kell telepíteni, majd FL Studio-ban Plugin Manager > Find installed plugins. A mikrofon bemenetet az FL Studio audio inputján keresztül kell a pluginra vezetni.

## Jelenlegi korlátok
A jelen csomag nem tartalmaz Windowsra lefordított `.vst3`-at vagy telepítőt. A fordítás, pluginvalidálás, FL Studio teszt és Discord loopback ellenőrzés még szükséges.
