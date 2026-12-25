# NAM Player – Gitarren-Modeler (VST3 + Standalone, Windows & Mac)

Kompletter Neuaufbau des „master.03 Gitarre“-Projekts mit JUCE 8: native Oberfläche (keine Web-UI mehr), neue Röhren-Amp-DSP, Box-Simulation, 21 Effekt-Blöcke, NAM 1 + 2, eigene IRs, externe VST3-Effekte als Block, Stimmgerät und Behringer-FCB1010-Steuerung.

---

## 1. So bekommst du die fertigen Programme

Ich kann in meiner Umgebung keine Windows-/Mac-Programme erzeugen (kein Visual Studio/Xcode). Der Code ist fertig, gebaut wird an einer von zwei Stellen:

### Weg A – automatisch über GitHub (empfohlen, kostenlos, nichts installieren)
1. Auf <https://github.com> anmelden → **New repository** → z. B. `dtm-titan-amp` (privat geht auch).
2. **„uploading an existing file“** → den *Inhalt* dieses Ordners hineinziehen (inkl. des versteckten Ordners `.github`) → **Commit**.
   *Tipp:* Wenn der Browser `.github` nicht mitnimmt: GitHub Desktop benutzen oder `git push`.
3. Reiter **Actions** öffnen → der Lauf „Build NAM Player“ startet von selbst (ca. 15–25 Minuten).
4. Danach im Lauf unten unter **Artifacts** herunterladen:
   - `NAM-Player-Windows` → `NAM Player.vst3`, `NAM Player.exe`, `install_windows.bat`
   - `NAM-Player-macOS` → `NAM Player.vst3`, `NAM Player.app`, `install_macos.sh` (Universal: Apple Silicon + Intel)

Der Windows-Build lädt automatisch das Steinberg-ASIO-SDK; klappt das, unterstützt die Standalone-App **ASIO** (steht in `build-info.txt`).

### Weg B – selbst bauen
- **Windows:** Visual Studio 2022 (Community, Workload „Desktopentwicklung mit C++“), CMake und Git installieren → `Scripts\build_windows.bat` doppelklicken.
  Für ASIO vorher das ASIO-SDK von Steinberg nach `asiosdk\` entpacken (so dass `asiosdk\common\iasiodrv.h` existiert).
- **Mac:** Xcode oder `xcode-select --install`, dazu `brew install cmake` → `Scripts/build_macos.sh` im Terminal starten.

JUCE wird beim ersten Bauen automatisch von GitHub geladen (Internet nötig).

## 2. Installieren
- **Windows:** `install_windows.bat` per Rechtsklick **als Administrator** ausführen → kopiert nach `C:\Program Files\Common Files\VST3`. Die `.exe` kannst du hinlegen, wo du willst.
- **Mac:** `bash install_macos.sh` → VST3 nach `~/Library/Audio/Plug-Ins/VST3`, App nach `~/Programme`. Das Skript entfernt auch die Download-Sperre (unsignierte App). Beim ersten Start Mikrofon-/Audioeingang erlauben.

## 3. Erste Schritte
1. **Standalone:** oben links **OPTIONS → Audio/MIDI Settings** → Interface wählen (Windows: ASIO bzw. „Windows Audio (Low Latency)“), Puffer 64–128 Samples, Eingang = Gitarrenkanal. Unter *Active MIDI inputs* das FCB1010-Interface anhaken. „Mute audio input“ ist bewusst **aus**.
2. **Eingangspegel:** Oben „IN“ so drehen, dass die IN-Anzeige bei hartem Anschlag gelb wird (nicht rot). Ist deine Gitarre im rechten Interface-Kanal: im Einstellungsfenster „Eingangskanal“ auf **Links / 1**, **Rechts / 2** oder **Summe** (beide zusammen) stellen. In der Standalone-App zeigt der Audio-Dialog die Ein- und Ausgänge jetzt einzeln (z. B. MOTU M2: Eingang 1 und 2 getrennt).
3. Preset wählen (Pfeile oder Klick auf den Namen) – die Werkspresets decken Clean bis Metal ab.

## 4. Bedienung
- **Signalkette (oben):** 12 Plätze. Klick = auswählen, **Doppelklick oder LED = an/aus**, **Ziehen = verschieben**, **Rechtsklick** = ersetzen, kopieren/einfügen, entfernen, MIDI-Learn für Fußschalter. Leerer Platz: auf **+** klicken.
- **Block-Editor (unten):** Regler ziehen oder Mausrad; **Doppelklick = Standardwert**; **Rechtsklick = MIDI-Learn**. Rechts je nach Block: Klangregelungs-Kurve (Amp), Box-Frequenzgang, EQ-Kurve, Pickup-Resonanz, Dioden-Kennlinie.
- **Presets:** „Speichern als“ legt eigene Presets in `Dokumente/NAM Player/Presets` ab. Werkspresets bleiben unverändert.

### Blöcke
| Gruppe | Blöcke |
|---|---|
| Amp | Silver Clean, Tweed 59, Brit Plexi, Brit 800, Class-A 30, US Lead, Modern Hi-Gain, Modern Rect – Regler Gain/Bass/Middle/Treble/Presence/Depth/Master/Sag/Bias, Bright, Endröhren EL34/6L6/EL84/KT88/6V6, **Bloom** (Ton schwillt nach dem Anschlag an), **Leistung** (Volle Leistung … 0,5 W: Endstufen-Sättigung bei kleiner Lautstärke) |
| Box | 7 Lautsprecherboxen × 4 Mikrofone, Position (Kalotte→Rand), Abstand, Raum – oder **eigene IR (WAV)** |
| **Bass-Amp** | SVT-Typ (Röhre), B-15-Typ (Flip-Top), Super-Bass (Brit-Röhre), Class-D Clean, Transistor mit Kontur, Bass-Drive mit Clean-Blend, Preamp-DI – Gain, Clean-Blend + Frequenz, Bass/Mitten (5 Frequenzen)/Höhen, Kontur, Ultra Lo/Hi, Kompressor, Master, Sag – siehe 4e |
| **Bass-Box** | 8x10, 4x10 mit Horn, 2x10, 1x15 Flip-Top, 2x15, 2x12 Neo, 1x12 × 5 Bass-Mikros, Hochtöner-Pegel, **DI-Anteil** |
| **Ton-Abgleich-EQ** | wird vom Ton-Abgleich erzeugt (Abschnitt 4f), Stärke 0–150 % |
| **Box: 2 Chassis** | Eine Box mit **zwei verschiedenen Lautsprechern** (16 Chassis-Typen), je eigenes Mikrofon (8 Typen), Position und Abstand, Mischung, Laufzeit, Phase – siehe Abschnitt 4d |
| NAM | NAM Pedal, NAM Amp, NAM Cab/Full-Rig (.nam: WaveNet Standard/Lite/Feather/Nano, LSTM, **A2 = NAM 2**; auch WAV-IR). Andere Abtastrate → automatisches Resampling |
| Drive | Screamer, Transparent (Klon-Art), Blues Drive, Ratte, Distortion+, Metal – **Dioden** (Si 1N4148, Ge 1N34A, LED rot/blau, MOSFET, Schottky, asym. Si/Ge, keine), **Diodenanzahl**, **Clipping-Ort** (Rückkopplung/Masse/beides), **Gain-Poti-Wert, Serienwiderstand**, Bass vor dem Clipping, Clean-Mix, 9/18 V |
| **Metal Zone (MT-2-Art)** | Nach der Schaltungsanalyse des BOSS MT-2: Mittenhöcker vor der Gain-Stufe (×2…×252), Siliziumdioden, Gyrator-Filter, Low/High ±15 dB, durchstimmbare Mitten 200 Hz–5 kHz |
| **Fat Rat** | RAT-Schaltung mit Clipping-Wahl (Silizium oder MOSFET/Germanium) und **Fat-Schalter** (Bass-Boost + Höhen-Schnitt) |
| **Pedal-Werkstatt** | Eigenen Verzerrer bauen, siehe Abschnitt 4c |
| Fuzz/Boost | Vintage Ge, Silizium, Sustain (Muff-Art), Octave · Clean/Treble/Mid/Röhren-Boost |
| Dynamik | Noise Gate, Kompressor (optisch, Studio-VCA, Sustainer) |
| Filter | Wah (Expression/Auto/LFO/manuell), Parametrischer EQ, 7-Band-Grafik-EQ, Volume-Pedal |
| **Pickup & Kabel** | Induktivität, Spulenwiderstand, Pickup-Kapazität, **Kabellänge** und pF/m, Volume-/Tone-Poti, Tone-Kondensator, Poti-Wert, Eingangsimpedanz, Buffer. Wirkt *relativ* zu deinem echten Aufbau (3 m Kabel, Potis auf 10) – Grundeinstellung klingt neutral |
| Modulation | Chorus/Vibrato/Dimension, Flanger, Phaser (4–12 Stufen) / Uni-Vibe, Tremolo/Harmonisch/Auto-Pan, Rotary |
| **Pitch / Synth** | **Octaver** (analog, −1/−2 Oktaven + Oktave hoch), **Pitch-Shifter** (±24 Halbtöne), **Harmonist** (zweistimmig, tonartgenau in Dur/Moll), Detune/Doppler, **Ring-Modulator** |
| **Spezial** | **Slow Gear** (Violinen-Einblendung), **Akustik-Simulator** (Dreadnought, Jumbo, Konzert, Nylon), **Humanizer/Talk-Wah** (Vokalfilter A-E-I-O-U per LFO/Anschlag/Pedal) |
| Zeit | Delay (Digital, Analog-BBD, Tape, Ping-Pong, **Reverse**; Tempo-Sync, Ducking), Hall (Raum, Halle, Plate, Feder, **Shimmer**) – Ausklang läuft beim Ausschalten weiter |
| **Extern** | **Beliebiges VST3-Plugin (Mac: auch AU) als Block** – so kannst du eigene Effekte laden; „Plugin-Fenster“ öffnet dessen Oberfläche, Zustand wird im Preset gespeichert |

## 4b. Backing-Tracks & YouTube (Knopf „Backing / YouTube“)
- Öffnet ein eigenes, frei verschieb- und vergrößerbares Fenster neben dem Amp.
- **Eigene Tracks** (MP3, WAV, FLAC, OGG, AIFF; Mac zusätzlich M4A): „Track laden …“, Play/Pause, Stop, Schleife, Lautstärke-Regler, Positionsleiste zum Springen. Läuft über dein Audio-Interface, zusammen mit der Gitarre – perfekt synchron, funktioniert auch mit ASIO.
- **YouTube:** Link einfügen (auch youtu.be-/Shorts-Links) oder einfach einen Suchbegriff wie „blues backing track A“ eintippen → „Laden“. Das Video läuft direkt im Fenster (Windows über WebView2, Mac über WebKit). „Im Browser“ öffnet dieselbe Seite im normalen Browser.
- **Ton von YouTube** kommt über die normale System-Wiedergabe (nicht durch den Amp). Bei ASIO unter Windows: im Treiber-Panel des Interfaces die gleichzeitige Windows-Wiedergabe erlauben – oder in den Audio-Einstellungen „Windows Audio“ statt ASIO wählen.
- Falls beim Windows-Bauen das WebView2-Paket nicht geladen werden konnte, öffnet „Laden“ YouTube automatisch im normalen Browser.

## 4c. Pedal-Werkstatt – eigenen Verzerrer bauen
Ein Block, in dem du die Schaltung zusammenstellst; jedes Bauteil verändert den Klang so wie im echten Pedal:
- **Op-Amp:** JRC4558 (Tube-Screamer-Charakter), LM308 (langsam, RAT-typisch rau), TL072 (modern, offen), µA741 (Distortion+), diskret/schnell. Gain-Bandbreite und Slew-Rate werden simuliert.
- **Vorstufe:** keine, Si-Transistor, Ge-Transistor, JFET, MOSFET – jeweils mit eigener (asymmetrischer) Sättigung.
- **Clipping in der Rückkopplung** (weich) und **gegen Masse** (hart), jeweils mit Element (Silizium, Germanium, LED rot, LED blau, MOSFET, Schottky, Si/Ge asymmetrisch, keine) und **Anzahl 1–3** in Serie; **Asymmetrisch** fügt auf einer Seite eine Diode hinzu (mehr gerade Obertöne).
- **Widerstände/Kondensatoren:** Gain-Poti (10 kΩ–2 MΩ), Serienwiderstand vor den Masse-Dioden, Rückkopplungs-Kondensator (glättet die Höhen im Clipping), Eingangs-Kondensator (wie viel Bass in die Verzerrung geht).
- **Klangregelung:** TS-Tone, RAT-Filter, Big-Muff-Tonestack, Baxandall oder keine; **Versorgung** 9–18 V (mehr Headroom).
- Rechts zeigt die Kennlinie, wie hart die gewählten Dioden begrenzen. Eigene Kreationen mit „Speichern als“ sichern.

## 4d. Box mit zwei verschiedenen Chassis (Block „Box: 2 Chassis“)
Wie bei echten Mix-Boxen (z. B. 2x12 mit einem V30 und einem Greenback, oder Fender-Combos mit zwei verschiedenen Jensens). Zu finden im Block-Menü unter **Box** → „2 Chassis: …“ oder über die Presets „Mix-Box …“.
- **Chassis A / B** (16 Typen, klanglich angelehnt an): Vintage 30, Greenback G12M, Creamback G12M-65, Creamback G12H-75, G12T-75, G12-65, Alnico Blue, Alnico Gold, Jensen P12Q, P12R, C12K, Eminence Cannabis Rex, Texas Heat, EVM12L, WGS Veteran 30, JBL D120. Grundlage: Resonanzfrequenz, Frequenzbereich und Wirkungsgrad aus den Hersteller-Datenblättern (z. B. V30: Fs 75 Hz, 70–5000 Hz, 100 dB; G12M: Fs 75 Hz, 98 dB; Cannabis Rex: Fs 96 Hz, 101,7 dB, 80–4500 Hz) plus der vom Hersteller beschriebene Klangcharakter (Präsenzspitzen, Hochtonabfall). Der lautere Lautsprecher setzt sich in der Mischung – wie in echt – etwas durch.
- **Gehäuse:** 1x12 offen, 2x12 offen (lockerer Bass), 2x12 geschlossen, 4x12 geschlossen, 4x12 schräg.
- **Mikro A / B** (8 Typen): Dynamisch 57, 421, e906 (Präsenz bei ~4 kHz, Bassabsenkung), Bändchen 121 (warm, dunkel), Bändchen M160, Kondensator 414, Großmembran 87, RE20 (sehr neutral). Je Mikro: Position Kalotte→Rand und Abstand 1–30 cm (Nahbesprechungseffekt).
- **Mischung A↔B** (gleiche Lautheit über den ganzen Weg), **Laufzeit B** 0–1,5 ms (Mikro B weiter weg → Kammfilter, „Phasing“ wie beim Zwei-Mikrofon-Recording), **Phase B drehen**, Raum, Tief-/Hochschnitt, Pegel.
- Tipp: Mischung 0 % bzw. 100 % = nur ein Lautsprecher – so kannst du die Chassis direkt vergleichen. Hörbeispiel 24 spielt nacheinander: nur V30 → nur Greenback → Mischung → V30 + EVM12L.
- Hinweis: Das sind Modelle nach Datenblatt und Herstellerbeschreibung, keine Messungen der echten Lautsprecher. Für eine originalgetreue Box lädst du eine echte IR (Block „Box“, Quelle IR-Datei).

## 4e. Bass
Alles, was es für Gitarre gibt, funktioniert auch mit Bass – dazu gibt es eigene Bass-Blöcke und 7 Presets („Bass: …“).
- **Bass-Amp** (7 Typen): SVT-Typ (Röhre, kräftig), B-15-Typ (warm, Motown), Super-Bass-Typ (Brit-Röhre, Rock-Zerre), Class-D Clean (modern, neutral), Transistor mit Kontur (Funk/Slap), Bass-Drive (Darkglass-Art: verzerrte Höhen, **sauberer Tiefbass über die Frequenzweiche dazugemischt**), Preamp-DI (SansAmp-Art mit Speaker-Simulation).
- Regler: Gain/Drive, **Clean-Blend** + Blend-Frequenz (der Bass bleibt fett, auch wenn verzerrt wird), Bass, Mitten mit 5 wählbaren Frequenzen (220 Hz – 3 kHz), Höhen, **Kontur** (Mitten-Scoop für Slap), **Ultra Lo/Ultra Hi**, eingebauter **Kompressor**, Master, Sag.
- **Bass-Box:** 8x10, 4x10 mit Horn, 2x10, 1x15 Flip-Top, 2x15, 2x12 Neo mit Horn, 1x12 Combo; Mikrofone 52 (Bassdrum-Typ), RE20-Typ, 421, 47-FET-Typ, 57; Hochtöner-Pegel; **DI-Anteil** (wie im Studio: Mikro + DI gemischt).
- Effekte für Bass im Block-Menü: Bass-Kompressor, Overdrive bzw. Fuzz mit Clean-Mix, Hüllkurvenfilter (Envelope), Octaver, Chorus.
- **Stimmgerät** erkennt jetzt auch tiefe Bass-Saiten bis zum tiefen H (31 Hz) – getestet mit H0, E1, A1.
- Hinweis zu den Hörbeispielen 25–31: Ich habe keinen echten Bass hier, deshalb kommt das Bass-Signal aus einer synthetischen Saiten-Simulation (32 = trocken). Mit deinem echten Bass klingt es natürlicher.

## 4f. Ton-Abgleich – Sound aus einem Musikstück nachbauen (Knopf „Ton-Abgleich“)
Ähnlich wie „Tone Match“ bei großen Modelern: das Programm hört sich ein Stück an, vergleicht es mit deinem eigenen Spiel und baut eine passende Kette.
1. **Referenz:** „Musikstück laden …“ (MP3, WAV, FLAC, OGG …), „Backing-Track nehmen“ (den Track aus dem Backing-Fenster) oder „Vom Eingang aufnehmen“ (30 s). In die Wellenform klicken, um den **Ausschnitt** zu wählen (5–30 s) – am besten eine Stelle, an der das Instrument deutlich zu hören ist (Intro, Riff, Solo, wenig Gesang). „Ausschnitt anhören“ spielt ihn ab.
2. **Gitarre oder Bass** wählen. Verzerrung „automatisch“ oder selbst vorgeben (clean / angezerrt / stark) – beim Bass im vollen Mix hilft die Vorgabe sehr.
3. **„Mein Spiel aufnehmen (12 s)“:** etwas Ähnliches spielen wie im Stück. Aufgenommen wird dein trockenes Signal – welcher Sound gerade eingestellt ist, ist egal.
4. **„Analysieren & Sound bauen“** (10–60 s je nach Rechner) → Bericht mit Amp, Gain, Box, Verzerrungsgrad und Übereinstimmung, dazu die Kurven. **„Sound übernehmen“** ersetzt die Kette, danach mit „Speichern als“ sichern.

Was dabei passiert:
- **Instrument aus dem Mix holen:** Kanalwahl automatisch – breit gemischte Gitarren über das Seitensignal (L−R), der Bass über „Mitte ohne Seiten“ (seitliche Gitarren werden herausgerechnet). Schlagzeug wird mit einer Harmonisch/Perkussiv-Trennung (Medianfilter im Spektrogramm) entfernt.
- **Merkmale:** Langzeitspektrum in 1/6-Oktaven und die spektrale Flachheit als Maß für den Verzerrungsgrad.
- **Suche:** Deine Aufnahme wird durch alle Amp-Modelle in mehreren Gain-Stufen gerechnet (Gitarre 8×6, Bass 7×4), jede Box wird dazu gerechnet; das ähnlichste Ergebnis gewinnt, das Gain wird fein nachgeregelt.
- **Ton-Abgleich-EQ:** Der verbleibende Unterschied landet geglättet (±10 dB, Bass ±8 dB) in einem eigenen EQ-Block – mit dem Regler „Stärke“ kannst du ihn abschwächen oder übertreiben.

Ehrlich gesagt:
- **YouTube direkt geht nicht:** Videos sind kopiergeschützt und das Mitschneiden verbieten die Nutzungsbedingungen. Weg: den Ton über den Loopback deines Interfaces oder ein Kabel (Handy/PC → Eingang) hereingeben und „Vom Eingang aufnehmen“ – oder eine eigene Audiodatei (gekaufter Song, eigene Aufnahme) laden.
- Es ist eine **Annäherung**, kein Klon. Sehr gut klappt es mit freistehenden Gitarren/Bass-Stellen und breit gemischten Doppelgitarren. Effekte wie Hall, Delay und Chorus im Original lassen die Verzerrung stärker erscheinen. Bei Bass im dichten Mix stören Gitarren und Bassdrum – dort die Verzerrung selbst vorgeben.
- Getestet mit Test-Mixen aus bekannten Einstellungen (Schlagzeug + Bass + Gitarre): Der Hi-Gain-Sound wurde genau als „Modern Hi-Gain, Gain 6, 4x12 V30“ wiedererkannt, der Plexi-Crunch als Brit-Plexi/Brit-800 mit Greenback-Box. Hörbeispiel 33: erst der Test-Mix, dann das Ergebnis mit einer anderen Stelle meines Spiels.

## 5. Behringer FCB1010
Anschluss über ein USB-MIDI-Interface (FCB1010 hat nur DIN-MIDI). Werkseinstellung im Plugin (**MIDI**-Knopf oben rechts):
- **Expression A → CC 27 → „Expression 1“** (steuert Wah-Blöcke), **Expression B → CC 7 → „Expression 2“** (steuert Volume-Blöcke). Andere CCs am FCB? Einfach per MIDI-Learn neu zuordnen.
- **Fußschalter mit Program Change** → Preset-Nummer (Liste im Preset-Menü zeigt „PC 00 …“). Falls dein FCB ab 1 zählt: „PC 1 = erstes Preset“ wählen.
- **Stompbox-Modus:** Rechtsklick auf einen Block → „MIDI-Learn: An/Aus per Fußschalter“ → Schalter am FCB drücken. Jeder Druck schaltet um.
- Auch jeder Regler, das Stimmgerät („Stimmgerät“-Parameter) usw. lässt sich so zuordnen. Die Zuordnungen werden mit dem Plugin-Zustand gespeichert.

## 6. Klang – was neu ist
- Vorstufe: echte Trioden-Kennlinie (asymmetrisch, Gitterstrom mit Arbeitspunktverschiebung, Polaritätsumkehr je Stufe), Kathoden-Teilüberbrückung, Miller-Tiefpässe, 4-fach Oversampling.
- **Klangregelnetzwerk** schaltungsgenau (Fender/Marshall-TMB nach Yeh/Smith, mit Bauteilwerten je Modell).
- Endstufe mit Phasendreher, Push-Pull-Begrenzung, Bias/Übernahmeverzerrung, Netzteil-Sag, **Gegenkopplung mit Presence/Depth** und reaktiver Lautsprecherlast.
- Box: minimalphasige Impulsantworten aus Lautsprecher-, Membranaufbruch- und Mikrofonmodellen.
- Verzerrer lösen die Diodengleichung (Shockley) pro Sample – Diodentyp und Widerstände ändern den Klang wirklich.
- Abgleich: Pegel und Frequenzgang wurden gegen die Marshall-1987X-NAM-Aufnahme aus deinem alten `DSP_MESSLAB` gemessen. In `Docs/Hoerbeispiele` liegen Beispiele aus deiner trockenen Testaufnahme.

## 7. Aus dem alten Projekt übernommen
NAM-Core 0.6 (identisch mit dem aktuellen Original), die Effekt-/Parameterliste aus `DTM_GERAETE_EFFEKTE_UND_FUNKTIONEN.md` als Vorlage für die Blöcke, die NAM-Referenz und die Testaufnahme „Dry Guitar.wav“ für den Klangabgleich. Die Web-Oberfläche und die alte DSP wurden ersetzt.

## 8. Ehrliche Hinweise
- Ich konnte in meiner Umgebung nicht hören, nur messen und testen. Abgestimmt ist nach Messungen und einer echten Amp-Aufnahme – dein Ohr entscheidet. Sag mir, was dir gefällt/nicht gefällt, dann justiere ich gezielt.
- Gebaut und getestet wurde hier unter Linux (Plugin, Standalone-Fenster, 24 automatische Funktionstests inkl. Zustand, MIDI, NAM, Bass-Stimmgerät und Ton-Abgleich). Windows- und Mac-Build laufen über GitHub Actions bzw. die Skripte; auf echter Windows-/Mac-Hardware selbst ausprobieren konnte ich nicht.
- Mac-App ist nicht notarisiert (ad-hoc signiert) → `install_macos.sh` benutzen.
- Latenz: Amp/Box arbeiten ohne zusätzliche Latenz; externe Plugins können eigene Latenz mitbringen.

## 9. Ordnerstruktur
```
Source/            Code (Core = Kette/Presets/MIDI, DSP = Effekte, UI = Oberfläche)
ThirdParty/NAM/    Neural Amp Modeler Core (MIT-Lizenz)
Resources/Fonts/   Barlow-Schriften (SIL Open Font License)
Scripts/           Bau- und Installationsskripte
Tools/             Offline-Renderer + Selbsttest (für Entwicklung)
Docs/              Hörbeispiele, Screenshots
.github/workflows  automatischer Windows-/Mac-Build
```
Lizenzhinweis: JUCE 8 (AGPLv3 oder JUCE-Lizenz – für private Nutzung unproblematisch), VST3-SDK über JUCE, NAM-Core MIT, Schriften OFL.

## Version 1.5 – Neue Funktionen

### Studio-Finish (Dry/Wet)
Effekt, der das Signal wie fertig abgemischt klingen lässt (Tiefen-Filter, Mitten-Politur, Glue-Kompression, Sättigung, Begrenzer).
- **Mix**: 0 % = trocken (unverändert), 100 % = nur das bearbeitete Signal.
- **Charakter**: Clean (fertig), Crunch (Rock-Mix), Lead (Mix).
- Präsenz, Wärme, Glue, Lautheit, Luft als Regler (0–10).
- Presets: "Studio-Finish: Clean / Crunch / Lead / 50 % Dry/Wet".
- Hinweis: Das ist eine Veredelungskette, kein Ersatz für eine richtige Abmischung.

### Tonabnehmer (Pickup-Varianten)
Unter den Pickup-Einstellungen: Vintage-Humbucker (PAF), Hot-Humbucker, Aktiv (gepuffert), Bass Split-Coil.

### Werkzeuge-Menü (Kopfzeile)
- **Metronom**: BPM 30–300, Lautstärke, Klick mit Betonung auf der 1, Tap-Tempo; Anzeige mit Blinkkreis, Taktlampen (2–8 Schläge pro Takt, die Eins in Grün), Pendel und Tempobegriff.
- **Version 1.6.5**: Interne Boxen an echten Impulsantworten abgeglichen (4x12 V30, 4x12 Greenback, 4x12 Modern V30, 2x12 offen, 1x12 Tweed, 2x12 Blue Alnico und Bass-8x10): wärmere Tiefmitten, weichere Präsenz, natürlicherer Höhenabfall. Neuer Block „Modern Preamp“ (Lila G3-Art / Rot G4-Art) nach Schaltplan mit Aggression-Schalter. Verzerrer: Auswahl „Anschlag“ A (wie bisher), B (heller), C (rauer Anschlag).
- **Version 1.9.0**: Klang an echten Verstärkern, Boxen und Pedalen geprüft und korrigiert. **Fehler behoben:** Der Schutzbegrenzer am Ausgang hatte einen Sprung (hartes Kratzen bei lauten Sounds), Verzerrer ließen Gleichspannung durch, der Screamer war durch ein falsch berechnetes Filter zu hell, „Transparent (Klon-Art)“ wurde nach lauten Tönen stumm, Chorus und Phaser waren beim Einschalten 3 dB lauter. **Verstärker:** JCM800 Master und H&K Deluxe neu an Aufnahmen der echten Verstärker abgeglichen (Klangverlauf, Dynamik, gerade Obertöne, Akkord-Mischtöne); neues Modell **Clean Plattform** (an einem echten Twin Reverb abgeglichen, bleibt sauber, Verzerrung nur über Pedale) mit den Presets „Pedal-Plattform Clean“, „+ Screamer“ und „+ Titan Zerre“. **Box:** Nahfeld-Reflexionen und Gehäuse-Nachklang wie bei echten 4x12-Aufnahmen (Kerben im Frequenzgang, längeres Ausklingen). **Eigene Effekte:** 47 neue .dtmeff-Beispiele (u. a. Wellenfalter, Freeze, Sub-Oktave, Doom-Trauer, Bruch im Weltall, Plek-Kraft, Box-Näherung).
- **Version 1.8.0**: Gitarre/Bass-Trennung: Knöpfe „Gitarre trennen“ und „Bass trennen“ legen feste Trennkurven je Spur in den Speicher (Platz-Weiche, Eingang A/B). Gitarre: tiefes E bleibt, 800 Hz–1 kHz zurück, Glanz ab 7 kHz. Bass: Low Cut 42 Hz, Resonanz 180–200 Hz abgesenkt, Tiefpass ab 6 kHz. Neuer Verzerrer **Titan Zerre** (eigene Klangrichtung, trocken, ohne Hall): Tiefen-Schnitt und Mitten-Anhebung vor dem Clipping, drei Bänder mit eigener Härte, Härte folgt dem Anschlag, bis zu fünf Verzerrungsstufen, Plek-Kratzen, Endstufen-Sag, Lautsprecher-Resonanz, Ausgangs-Anhebung. Presets Death Metal 1–10, Amp-Charakter, Box (Studio) sowie Mesa-Stil und Dual-Stil (Annäherungen). Neuer fester Lautsprecher-Band-Filter am Ende der Kette (Schalter Band in der Kopfzeile). Spuren: Aufnahme bis 10 Minuten, Wellenform je Spur, umbenennbar (Spur 1–3). Platz-Weiche: Kurve je Spur speichern, Eingang A und B bekommen je eine Kurve, live gleichzeitig. Amp-Varianten H&K Deluxe und JCM 2203 im Typ-Menü. Metronom: Smiley und Kopfnicker-Duo.
- **Version 1.7.0**: Modern Preamp an Captures des echten Amps abgeglichen (Frequenzgang, Endstufen-Sättigung, Pegel) mit neuen Schaltern Bright und Fat. Neu: Fenster „Spuren & Platz-Assistent“ (Werkzeuge): drei Aufnahme-Spuren (Gitarre 1, Gitarre 2, Bass) mit eigener Eingangswahl Links/Rechts/Summe, Overdub, Laden/Speichern als WAV, Latenzausgleich. Der Platz-Assistent misst beim gemeinsamen Spielen, wo sich zwei Spuren verdecken, berechnet je Spur eine feste Korrekturkurve plus Pegelabgleich, setzt sie als Ton-Abgleich-EQ in die Kette und speichert/lädt sie als Profil-Datei (.dtmplatz). Metronom: Smiley-Mund symmetrisch, zwei neue Anzeigen „Kopfnicker-Duo“ (gemeinsam oder versetzt, Tempo und Stärke einstellbar). Neuer Block „Lautsprecher-Band“ (70 Hz bis 6 kHz, Grenzen und Flankensteilheit einstellbar). Neues Amp-Modell „H&K Deluxe“ (in Abgleich). JCM800 Master an Captures einer 2203 abgeglichen (neue Presets JCM 2203 Crunch/Rhythm/Lead). Presets H&K Clean/Crunch/Lead.
- **Version 1.6.4**: Neuer Regler „Dichte“ im Amp-Block (0 = wie bisher): Parallel-Kompression am Amp-Ausgang für mehr Sustain und einen gleichmäßigeren, kompakteren Ton bei gleicher Lautstärke. Für mehr Höhen wie bei einer Box mit Mikrofon im Cab-Block die Höhenblende auf etwa 8500 Hz stellen; zum Straffen vor einem verzerrten Amp im Verzerrer „Tiefen vor Clipping“ erhöhen.
- **Version 1.6.3**: Verzerrer mit den Schaltungsanalysen von ElectroSmash abgeglichen: Ratte mit Verstärkung 0 bis 67 dB und LM308-Anstiegsbegrenzung, Distortion+ mit mitwanderndem Hochpass (bis 720 Hz) und 741-Anstiegsbegrenzung, Transparent (Klon-Art) mit Verstärkung bis 40 dB und Clean-Anteil, der mit dem Gain sinkt (Fehler behoben: bei Drive 0 ohne Clean-Mix kam kein Ton).
- **Version 1.6.2**: Sag-Regler im Amp mit größerem Bereich (bis 4 wie bisher, darüber deutlich mehr Netzteil-Einbruch, längere Erholung, Pegel bleibt gleich). Verzerrer überarbeitet: Drive-Regler steiler, Ratte mit voller Verstärkung wie im Original, härteres Op-Amp-Clipping (mehr obere Obertöne), hellere Tonregler, Ausgang +3 dB.
- **Version 1.6.1**: „Pegel einmessen“ misst den Interface-Pegel selbst: Lautsprecher aus, Kabel vom Ausgang L in den Gitarreneingang, Lautstärke am Interface voll, „Testton ausgeben“ und dann „Pegel messen“. Der Ausgangspegel des Interfaces ist einstellbar (MOTU M2: +16 dBu).
- **Version 1.6.0**: NAM-Block zeigt die Infos aus der Datei (Name, Gerät, Typ, Ersteller, Aufnahmepegel). Bei Full-Rig-Modellen schaltet sich der Cab-Block automatisch ab. Neuer Schalter „Pegel aus Modell“: Der Eingang wird an den Aufnahmepegel des Modells angepasst; dafür im Fenster „Pegel einmessen“ den Interface-Pegel bei 0 dBFS eintragen (Standard 12 dBu, wird in `Dokumente/NAM Player/einstellungen.xml` gespeichert).
- **Version 1.5.9**: Neues Amp-Modell „Club Solid Metal“ (Mittenloch bei 1,6 kHz, kräftige Tiefmitten) mit Voreinstellung „Club Solid Metal (Death)“ – dazu in der Box die Höhenblende auf etwa 8500 Hz stellen. Neue Voreinstellung „Modern Rect Metal (V-EQ)“ für den klassischen Boogie-Metal-Sound.
- **Version 1.5.8**: Neues Amp-Modell „Club Solid“ (Transistor-Combo-Charakter, Frequenzgang an einem echten Club-Combo am Line-Out abgeglichen; Voreinstellungen Clean, Crunch, Lead). NAM-Block: Pfeile für vorheriges/nächstes Modell im selben Ordner.
- **Version 1.5.7**: Metronom: Pendel als Gitarre am Balken mit nachschwingendem, wackelndem Männchen; im Menü wählbar: aus, Läufer (vor und zurück), hüpfender Ball, nickender Smiley, tanzende Note.
- **Version 1.5.6**: NAM 2-Modelle (SlimmableContainer, z. B. neue Mesa-Boogie-Aufnahmen) laden jetzt auch unter Windows.
- **Version 1.5.5**: NAM-Modelle werden jetzt unabhängig vom Dateipfad eingelesen; schlägt das Laden fehl, bleibt die Fehlermeldung im Block sichtbar und steht zusätzlich in `Dokumente/NAM Player/nam-log.txt`.
- **Version 1.5.4**: Gain-Regler der Amp-Modelle 3, 5–9 läuft gleichmäßig von sauber bis Monster (Gain 10 unverändert); macOS ab 11 (Big Sur) bis aktuell.
- **Pegel einmessen**: Pegelanzeige des Interface-Eingangs (vor Eingangsregler) mit Zonen Grün/Gelb/Rot, Spitzenwert-Anzeige, Testton zum Prüfen des Ausgangs.

### Stimmgerät mit allen Stimmungen
Auswahl im Stimmgerät: Gitarre Standard E, Halbton/Ganzton tiefer, Drop D/C/B/A, Bariton B, Open G/D, DADGAD, Bass 4/5/6 (inkl. tiefer Stimmungen), chromatisch oder nur E-Referenz.
Die Anzeige zeigt die nächste Saite der gewählten Stimmung und die Cent-Abweichung.

### Selbsttest
`dtm_render --selftest` umfasst jetzt 17 Prüfungen (Studio-Finish, Stimmungen, Metronom, Pickup-Varianten). Alle bestehen.

### Neue Verstärker: JCM800 Standard Lead und JCM800 Master Volume
Zwei Modelle im Verstärker-Modell nach dem Marshall-JCM800-Vorverstärker (Lead-Serie, 50 W/100 W):
- **JCM800 Standard**: Kanal wie beim Standard-Lead (1987, 1959) mit Lautstärke zwischen den Stufen.
- **JCM800 Master**: Vorstufe mit Master-Regler (Master Volume), wie bei 2203/2204.
Die Werte stammen aus dem Schaltplan. Der Klang ist eine Annäherung, die noch mit echten Aufnahmen verglichen werden sollte.
Presets: "Amp: JCM800 Standard Lead", "Amp: JCM800 Master Volume".

## Version 1.5.1 – Klang und Windows-Build

- **Verstärker mit 8-facher Überabtastung** (vorher 4-fach): Hi-Gain-Sounds erzeugen deutlich weniger Spiegelfrequenzen (gemessen 10–20 dB weniger), die Verzerrung klingt weicher und weniger „sandig“.
- **Miller-Tiefpass an den Röhrengittern** (Brit 800, US Lead, Modern Hi-Gain, Modern Rect, JCM800 Master): Höhen werden wie im echten Amp *vor* der nächsten Clipping-Stufe gedämpft.
- **Teilweise überbrückte Kathode** in der zweiten Stufe von Modern Hi-Gain und US Lead: Tiefmitten werden vor dem Clipping abgesenkt – straffer, weniger Matsch.
- **ASIO wird automatisch aktiviert**, sobald das Steinberg-ASIO-SDK gefunden wird (Ordner mit `common\iasiodrv.h` in `C:\ASIO-SDK`, auf dem Desktop, neben dem Projekt oder in `asiosdk\`). Beim Konfigurieren steht dann „ASIO: AKTIV“.
- **Windows-Build-Fixes:** Visual Studio 2026 wird unterstützt (`build_windows.bat` wählt automatisch die neueste Version), Kompilierfehler C2144 in JUCE (`small`-Makro) und D8016 im Debug-Build behoben.

## Version 1.5.2 – Amp-Modelle an echten Verstärkern abgeglichen

Gemessen wurde mit NAM-Aufnahmen echter Amps – **nur als Messgerät**, im Programm steckt kein NAM. Dasselbe trockene Signal lief durch die Aufnahme und durch unser Modell; verglichen wurden Frequenzgang, Kompression, Obertöne und Dynamik (Werkzeug: `Tools/Abgleich`).

- **Modern Rect** (Referenz: Mesa Dual Rectifier, ohne Box): Das Loch bei 100 Hz und der Bauch bei 200–250 Hz („Matsch“) sind weg, dazu mehr Biss bei 4–5 kHz. Klangabweichung zur Referenz von 1,35 auf 0,78 dB gesenkt.
- **Brit Plexi** (Referenz: Marshall 1959 Super Lead, ohne Box): deutlich weniger Bass, kräftigere Mitten, runderes Clipping – wie beim echten Plexi. Abweichung im Gitarrenspektrum halbiert. Lautstärke der Plexi-Presets bleibt gleich.
- **JCM800 Standard/Master** (Referenz: JCM800 2203): weicheres Clipping der Vorstufe.
- Hinweis: Ob die Referenz-Amps an einer echten Lautsprecherlast oder an einem Widerstand aufgenommen wurden, ist unbekannt. Die Korrekturen sind deshalb bewusst nur teilweise übernommen.

## Version 1.5.3 – Eigene Effekte (`.dtmeff`)

Eigene Effekte ohne Programmieren und ohne Update: eine Textdatei mit bis zu 8 Reglern und bis zu 24 Bausteinen
(Filter, Verzerrer-Kennlinien, Kompressor, Gate, Delay, Modulation, Auto-Wah, Pitch, Bitcrusher), Werte als Zahl oder Formel
(auch mit Expression-Pedal und Tempo). Dateien liegen in `Dokumente\NAM Player\Effekte`, geladen werden sie im Block **„Eigener Effekt“**.

- **Anleitung:** [`Docs/Eigene_Effekte_dtmeff.md`](Docs/Eigene_Effekte_dtmeff.md)
- **Neu:** *Vorlage – Mein Effekt.dtmeff* als Startpunkt (alle Reglerarten, kommentiert)
- Neue Beispiele aus Updates landen automatisch im Effekte-Ordner; eigene oder geänderte Dateien werden nie überschrieben
- Regler eigener Effekte zeigen jetzt ihre echten Werte (z. B. „2.50 kHz“ statt „0.54“)
- Selbsttest prüft alle mitgelieferten Effekte und die Fehlermeldungen

## Split-Rack – Modus, Blend und sauberer Klang
Im Reiter **SPLIT-RACK (3x NAM)** oben:
- **Modus**
  - **Frei (Matrix):** wie bisher – jede Spur mit „von Eingang“ und „von Spur …“ frei verdrahten.
  - **Parallel:** alle eingeschalteten Spuren bekommen die Gitarre direkt, alle hörbaren Spuren werden gemischt (zwei oder drei Amps gleichzeitig).
  - **Reihe A→B→C:** die eingeschalteten Spuren hintereinander (z. B. Pedal-NAM in A, Amp-NAM in B). Zu hören ist die letzte Spur mit ihrem Mixer.
  In Parallel und Reihe sind die Sende-Regler ausgegraut, die Skizze zeigt die echte Verdrahtung.
- **Blend A ↔ B:** Mitte = A und B voll, nach links nur A, nach rechts nur B – mit gleichbleibender Lautheit beim Überblenden. Gut per Expression-Pedal (Rechtsklick → MIDI-Learn).
- **Auto-Pegel:** senkt im Parallel-Modus die Summe ab, damit zwei/drei Amps zusammen nicht übersteuern.

Für Klang und Spielgefühl (läuft automatisch):
- Alle Pegel-, Panorama-, Sende- und Blend-Regler werden geglättet – kein Knacksen beim Drehen oder Automatisieren.
- „Spur an/aus“ und das Laden eines neuen NAM-Modells werden weich überblendet statt hart geschaltet.
- **Laufzeit-Ausgleich:** Braucht ein Modell Resampling (andere Abtastrate als das Interface), ist es ein paar Samples später dran. Die anderen Spuren werden passend verzögert, damit parallele Amps nicht hohl oder phasig klingen. Ohne Resampling gibt es keine zusätzliche Latenz.
- Alte Presets klingen genau wie vorher (Standard: Modus „Frei“, Blend Mitte).

## VST-Erweiterung (zusätzliche Effekte)
Block „Externes Plugin (VST3/AU)“ einsetzen → „Plugin laden …“ → „Plugins suchen / verwalten …“.
Dort „Options… → Scan for new or updated VST3 plug-ins“ wählen. Die gefundenen Effekte stehen danach,
nach Hersteller sortiert, im Menü „Plugin laden …“ und lassen sich mit < > durchschalten.
Die Liste wird in `plugins.xml` im NAM-Player-Ordner gespeichert. Stürzt ein Plugin beim Suchen ab,
wird es beim nächsten Suchen übersprungen.

## Downloads
GitHub → Actions → letzter Lauf → Artifacts:
- `NAM-Player-Windows-Standalone` / `NAM-Player-macOS-Standalone` – nur das eigenständige Programm
- `NAM-Player-Windows-VST3` / `NAM-Player-macOS-VST3` – nur das Plugin für die DAW
- `…-Komplett` – beides

## Neu: Steckfeld, Pegel, Ansicht, Farben, Startbild
- **Split-Rack → Steckfeld:** Kabel mit der Maus von einer rechten Buchse (Eingang oder NAM-Ausgang) auf ein NAM-Modul oder den Ausgang ziehen.
  Kabel anklicken = Menge/Pegel ändern oder abziehen. Modul anklicken = an/aus, NAM laden, Clip zurücksetzen. „Vorlagen ▾“ = fertige Verkabelungen.
- **Pegelanzeigen:** jedes NAM zeigt EIN (vor dem Modell), NAM (nach dem Modell) und AUS (nach Box und Mixer), dazu Eingang und Ausgang gesamt. Rot = über 0 dB.
- **Ansicht · Farben ▾** (rechts über dem Editor): Größe Voll / 125 % / 100 % / 85 % / 75 % / Halb, Farben per RGB, Startbild an/aus oder eigenes Bild.
- **< >** schaltet jetzt bei allen Effekten durch die Auswahl derselben Art.
- Airwindows-Hall und -Delay starten jetzt mit 30 % Effektanteil statt 100 % (klang vorher wie Verzögerung).

## TONE3000 (Amps, Effekte, IRs laden)

Oben rechts der Knopf **TONE3000**: Töne suchen (Beliebt, Neu, Favoriten, Eigene, Schon geladen), mit Bild ansehen, **Speichern**, **Laden in …** (NAM 1/2/3, Block, IR-Box) und **Löschen** (Modell oder ganzer Ton). Gespeichertes liegt in `Dokumente/NAM Player/NAM/TONE3000` bzw. `…/IRs/TONE3000` und geht auch offline („Gespeichert“).
Einmalig: Schlüssel (Client-ID) auf tone3000.com/api holen, eintragen, „Anmelden“ – der Code wird im Browser bestätigt. Es wird kein Passwort im Programm gespeichert.

## Designs (Aussehen)

Menü **ANSICHT · FARBEN → Design**: 5 eingebaute Designs (Titan Orange, Studio Blau, Matrix Grün, Rot Metal, Violett Nacht), eigene Designs aus einer Datei laden oder das aktuelle speichern.
Eine Design-Datei (`.dtmskin`) ist eine kleine Textdatei. Du kannst sie von einer anderen KI schreiben lassen – gib ihr dieses Beispiel (dunkle Hintergründe, helle Schrift):

```json
{ "name": "Mein Design", "accent": "#ff8a3d", "background": "#0f1114", "text": "#e8ebef",
  "laneA": "#ff8a3d", "laneB": "#4c9bef", "laneC": "#5ccf72" }
```

### Eigene Grafiken (auch von anderen KIs)
Unter **Design** gibt es jetzt **„Vorlage für andere KI / Grafikprogramm erstellen …“**. Das legt den Ordner
`Dokumente/NAM Player/Designs/Vorlage fuer KI` an mit `design.dtmskin`, Platzhalter-Bildern in den richtigen Größen,
einem Bildschirmfoto der aktuellen Oberfläche und `ANLEITUNG-FUER-KI.txt`. Diese Anleitung plus Bildschirmfoto einer
anderen KI geben, die neuen Bilder mit gleichem Namen in den Ordner legen, dann `design.dtmskin` laden.
Nach dem Ändern der Bilder: **„Design neu laden“**. **„Grafiken entfernen“** behält nur die Farben.

| Bild | Größe | Wo |
|---|---|---|
| hintergrund.png | 1280 x 920 | ganzes Fenster |
| kopfleiste.png | 1280 x 64 | oberste Leiste |
| kette.png | 1280 x 230 | Signalkette |
| bedienfeld.png | 1280 x 596 | Regler-Bereich |
| regler.png | 256 x 256 | Drehregler, Zeiger nach oben (wird gedreht) |
| logo.png | ca. 380 x 110 | Logo oben links |

Jedes Bild ist freiwillig. `"deckkraft"` (0 bis 1) legt fest, wie stark die Flächen über den Bildern abgedunkelt werden.

## Version 1.9 – Prüfung und Verbesserungen
- **VST-Fenster:** Nach dem Laden eines Plugins öffnet sich jetzt sofort die echte Oberfläche des Plugins.
  Im Block gibt es dafür außerdem den großen Knopf **„VST-Fenster öffnen“**. Beim Wechsel des Plugins schließt das alte Fenster.
- **Fenstergröße:** Das Programm startet immer mit 100 % (passt es nicht auf den Bildschirm, so groß wie möglich).
  Unter **Ansicht → Größe → Beim Start** auch „Zuletzt gewählte Größe“ oder „Bildschirm ausfüllen“.
- **TONE3000:** Suche ohne Suchbegriff zeigt alles. Neue Filter wie auf der Webseite: Art (Full Rig, Amp, Pedal, Outboard,
  Box/IR, Raum, Experimentell), Sortierung (passend, beliebt, neueste, älteste, meiste Downloads), Größe (Standard, Lite,
  Feather, Nano), NAM/IR, nur geprüfte Ersteller, kalibriert, Ersteller-Name.
- **Hall:** Raum, Halle und Plate klingen dichter und nicht mehr blechern (Allpass in jeder Rückkopplung, längerer Raum,
  6 frühe Reflexionen statt 2).
- **Verzerrer:** Schalter „Fat“ wirkt jetzt bei allen Schaltungen (vorher nur Fat Rat).
- **Studio-Finish:** Regler „Luft“ wirkt stärker (±5 dB ab 6,5 kHz statt ±3 dB ab 9 kHz).
- **Fehler behoben:** Airwindows „Punchy Guitar“ gab ungültige Werte aus (Stille/Krach).
- **Regler-Prüfung** (`Tools/effcheck.cpp`, nur Entwicklung): misst bei jedem Effekt, ob jeder Regler hörbar etwas ändert,
  und mit `--hall` wie „metallisch“ die Hall-Typen klingen.

## Version 2.0 – Dual-Kanal, TONE3000-Ordner, Hilfetexte

- **Dual-Kanal** (Leiste unter der Kette): „DUAL-KANAL“ einschalten. Eingang A (links) läuft durch Kanal A, Eingang B (rechts) durch Kanal B – jeder Kanal hat eigene Kette, Split-Rack, Presets und Einstellungen. Mit „KANAL A / KANAL B“ wählst du, welchen du bearbeitest. „CROSS / PEGEL“: Cross mischt die Eingänge (0 = getrennt, 1 = beide hören die Summe), Pegel je Kanal, Ausgang „Summe“ oder „A links / B rechts“.
- Beide Kanäle werden mit dem Projekt gespeichert. Host-Automation und MIDI gelten für Kanal A.
- **TONE3000-Ordner**: gespeichert wird jetzt in `TONE3000 / Gitarre oder Bass / Art (Verstärker, Pedale, Full Rig, Boxen …) / Titel`. Bass wird am Namen erkannt, per „Ablage“ unten lässt sich Gitarre/Bass fest wählen. Ältere Ordner werden weiter gefunden.
- **Hilfetexte**: Maus auf einen Knopf, Regler oder ein Feld halten zeigt, was er macht.
- Fenster (TONE3000, Spuren, Backing, VST) kommen per Klick nach vorn, VST-Fenster sind nicht mehr „immer oben“.

## Version 2.1 – Abhör-Korrektur, Auto-Klang, IR-Pegel

- **Abhör-Korrektur** (Werkzeuge → Abhör-Korrektur): gleicht den Ausgang an Box oder Kopfhörer an – JBL 104, beyerdynamic DT 880, Blackstar ID:Core 10, Studio-Monitor, Kopfhörer allgemein, Laptop. Stärke 100/75/50 %. Die Kurven sind Schätzwerte, keine Messungen.
- **Auto-Klang** (Werkzeuge → Auto-Klang): 10 Sekunden normal spielen, das Programm vergleicht das Spektrum mit einer CD-ähnlichen Zielkurve und stellt einen 8-Band-Ausgleich (max. ±6 dB) ein. An/Aus und Zurücksetzen im selben Menü; wird mit dem Projekt gespeichert.
- **IR-Loader**: jede Box wird beim Laden automatisch auf gleiche Lautstärke gebracht (vorher wurden Boxen sehr leise).

## Version 2.2 – Automatischer Pegel und Doppel-Spur

- **Pegel einmessen** (Werkzeuge): neu „Automatischer Pegel (alle Modelle)“ – Aus / bei Modellen mit Pegelangabe / bei allen (ohne Angabe +12 dBu), dazu „Interface-Vorlage“ mit typischen dBu-Werten (Richtwerte; genau misst „Pegel messen“).
- **Doppel-Spur** (Werkzeuge → Doppel-Spur): macht aus einer gespielten Gitarre eine breite Stereo-Spur wie zweimal eingespielt (zwei leicht verzögerte, minimal verstimmte Kopien links/rechts). An/Aus, Breite 40/70/100 %, Verzögerung 8/12/18 ms. Im Dual-Betrieb mit „A links / B rechts“ ist sie aus.
- Abtastrate: Modelle laufen intern mit ihrer Trainingsrate (meist 48 kHz, automatisch umgerechnet), IRs werden beim Laden auf die Programmrate gebracht – das war schon eingebaut.

## Version 2.3 – Rig-Profile (Amp + Box als eigene Datei)
- **Werkzeuge → Rig-Profile → „Aktuelles Rig als Profil speichern“**: der aktuelle Sound (Amp-Modelle, Boxen/IRs, Effekte, alle Regler, Split-Rack) wird als **eine** Datei `.dtmrig` gespeichert.
- Die benutzten `.nam`-Modelle, IR-WAVs und eigenen Effekte werden **mit eingepackt**. Das Profil klingt auch auf einem anderen Rechner, ohne dass die Originaldateien da sind.
- **„Rig-Profil laden“** packt die Dateien nach `Dokumente/NAM Player/Rigs/<Name>/` aus und stellt den Sound her. „Ordner Rigs öffnen“ zeigt den Ablageort.
- Dateien, die beim Speichern nicht mehr vorhanden sind, werden gemeldet und nicht mitgespeichert.

## Version 2.4 – Regler-Set, Hilfetexte an/aus
- **NAM Regler-Set** (neuer Baustein, Kategorie NAM): mehrere `.nam`-Modelle desselben Geräts in einer Datei `.dtmset`. Ein Regler (0–10) blendet zwischen den zwei benachbarten Stufen; nur diese zwei werden gerechnet. Eingang, Ausgang, EQ und Pegel-Schalter gelten für alle Stufen.
- **Erstellen:** Werkzeuge → Rig-Profile → „Regler-Set erstellen“, mehrere `.nam` wählen. Steht am Dateinamen-Ende eine Zahl (Gain5, Drive 7.5), wird sie als Stufe benutzt, sonst werden die Modelle nach Namen gleichmäßig verteilt. Die Modelle werden in die Datei eingepackt (max. 12 Stufen).
- **Laden:** Baustein „NAM Regler-Set“ einfügen und die `.dtmset` laden. Der Regler lässt sich per MIDI-Learn oder Expression-Pedal steuern.
- **Hilfetexte** beim Überfahren mit der Maus: Werkzeuge → „Hilfetexte beim Überfahren mit der Maus (an/aus)“. Die Einstellung bleibt gespeichert.

## Version 2.5 – Doppel-Spur mit Drehknöpfen
- Werkzeuge → „Doppel-Spur …“ öffnet ein kleines Fenster mit An/Aus und zwei Drehknöpfen: **Breite 0–100 %** und **Verzögerung 0–100 ms** (links 0,75×, rechts 1,15× des eingestellten Werts).
- Bei 0 ms fast mono, ab etwa 40 ms als Echo hörbar. Reglerbewegungen werden weich nachgezogen.

## Version 2.6 – Schwanken-Knopf, gemessene Abhör-Kurven
- **Doppel-Spur:** dritter Drehknopf **Schwanken 0–100 %**. Bei 0 % (neue Voreinstellung) steht der Klang still, höhere Werte lassen die Kopien leicht in der Tonhöhe schwanken.
- **Abhör-Korrektur:** neu **beyerdynamic DT 770 Pro**. DT 770 Pro, DT 880 und JBL 104 benutzen jetzt gemessene Kurven statt Schätzwerten. Die Lautstärke wird dabei automatisch abgesenkt, damit nichts übersteuert.
  - DT 770 Pro / DT 880: Messung oratory1990, Filter aus AutoEq (MIT-Lizenz, Copyright (c) 2018-2022 Jaakko Pasanen).
  - JBL 104: Messung Audio Science Review, Filter von spinorama.org (Pierre Aubert).
  - Blackstar, allgemeine Profile und Laptop bleiben Schätzwerte.
- **Behoben:** Der Testton beim Pegel-Einmessen läuft nicht mehr durch Doppel-Spur, Auto-Klang, Abhör-Korrektur und Dual-Betrieb (die Messung war dadurch falsch).
- **Behoben:** Auto-Klang kann den Ausgang nicht mehr hart übersteuern.

## Version 2.7 – Vier-Ecken-Feld, mehr IR-Formate, kein verspäteter Klang
- **Vier-Ecken-Feld:** Im IR-Loader der Knopf „VIER-ECKEN-FELD“, im Split-Rack „4 ECKEN“ je Spur. Die vier Boxen liegen in den Ecken, ein Punkt mischt sie stufenlos. Je Box: Laden, vor/zurück, aktiv an/aus, Lautstärke, „Nur diese Box“. Leere und ausgeschaltete Boxen zählen nicht mit. „Vier-Ecken-Mischung“ lässt sich an- und ausschalten.
- **Vorlauf entfernen** (Werkzeuge, an/aus, ab Werk an): Stille oder Rauschen vor dem Einsatz der Impulsantwort wird weggeschnitten. Vorher klang die Box dadurch verspätet. Umschalten wirkt sofort auf alle geladenen Boxen.
- **IR-Formate:** WAV, AIF/AIFF/AIFC, FLAC, OGG. Dateien mit anderer Endung (.irs, .sdir, .wir, .ir) werden geladen, wenn innen normales Audio steckt.
- **Nicht möglich:** geschlossene Hersteller-Formate (Kemper .kipr/.krig, Two Notes .tur, Fractal .syx, ToneX .txp/.txm, Helix .hlx/.hls, Boss .tsl). Dort bitte als WAV exportieren, soweit der Hersteller das anbietet.
