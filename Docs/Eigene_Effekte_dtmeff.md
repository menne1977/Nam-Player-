# Eigene Effekte für DTM Titan Amp (`.dtmeff`)

Mit einer `.dtmeff`-Datei baust du dir einen eigenen Effekt **ohne Programmieren und ohne Update**:
Datei in den Ordner legen, im Programm den Block **„Eigener Effekt“** einsetzen, Effekt auswählen – fertig.

## 1. Wo liegen die Dateien?

- **Windows:** `Dokumente\DTM Titan Amp\Effekte`
- **Mac:** `Dokumente/DTM Titan Amp/Effekte`

Im Block „Eigener Effekt“ → **„Effekt laden …“** → *Ordner „Effekte“ öffnen* bringt dich direkt dorthin.
Beim ersten Start liegen dort Beispiele und die **Vorlage – Mein Effekt.dtmeff**. Neue Beispiele aus Updates
kommen automatisch dazu; deine eigenen oder geänderten Dateien werden nie überschrieben.

Der Effekt wird **im Preset mitgespeichert** – ein Preset klingt also auch auf einem anderen Rechner, auf dem die Datei fehlt.

## 2. Aufbau einer Datei

Eine `.dtmeff` ist eine Textdatei (JSON). Am einfachsten: **Vorlage kopieren, umbenennen, Werte ändern.**
Zum Bearbeiten reicht der Windows-Editor oder VS Code.

```json
{
  "dtmeff": 1,
  "name": "Mein Booster",
  "author": "Dein Name",
  "category": "Drive",
  "description": "Kurzer Text, erscheint unter dem Blocknamen",
  "params": [ ... bis zu 8 Regler ... ],
  "chain":  [ ... bis zu 24 Bausteine, laufen von oben nach unten ... ]
}
```

| Eintrag | Pflicht | Bedeutung |
|---|---|---|
| `"dtmeff": 1` | ja | Kennzeichen und Format-Version |
| `name` | ja | Name des Effekts |
| `author`, `category`, `description` | nein | Infos für die Anzeige |
| `params` | nein | Regler auf der Oberfläche (max. 8) |
| `chain` | ja | Die Bausteine (max. 24) |

Zusätzlich hat jeder eigene Effekt automatisch die Regler **Mix** (trocken/bearbeitet) und **Ausgang**.

Ein `"comment": "…"` darf in jedem Regler und Baustein stehen – er wird ignoriert und dient nur als Notiz.

## 3. Regler (`params`)

```json
{ "id": "drive", "name": "Drive", "min": 0, "max": 10, "default": 5 }
```

| Feld | Bedeutung |
|---|---|
| `id` | Kurzname für Formeln: Buchstaben, Ziffern, `_` (nicht `exp1`, `exp2`, `bpm`, `pi`) |
| `name` | Beschriftung am Regler |
| `min`, `max`, `default` | Bereich und Startwert |
| `unit` | Einheit für die Anzeige, z. B. `"dB"`, `"Hz"`, `"ms"`, `"%"` |
| `decimals` | Nachkommastellen in der Anzeige |
| `log: true` | Logarithmischer Regler (für Frequenzen/Zeiten), `min` muss > 0 sein |

**Auswahlschalter:** `{ "id": "farbe", "name": "Charakter", "choices": ["Weich", "Mittig", "Hell"], "default": 1 }` → Wert 0, 1, 2 …
**Ein/Aus-Schalter:** `{ "id": "boost", "name": "Boost", "type": "switch", "default": false }` → Wert 0 oder 1

Regler lassen sich wie alle anderen per **MIDI-Learn** (FCB1010) steuern.

## 4. Werte und Formeln

Jeder Zahlenwert eines Bausteins darf eine **feste Zahl** oder eine **Formel in Anführungszeichen** sein:

```json
"freq": 800
"freq": "logmap(tone, 0, 10, 800, 6000)"
"drive": "6 + drive * 3.6"
```

**In Formeln verfügbar:**
- die `id` jedes Reglers
- `exp1`, `exp2` – Expression-Pedale (0 … 1), z. B. das Pedal am FCB1010
- `bpm` – Tempo (Metronom bzw. DAW)
- `pi`
- Rechenzeichen `+ - * / ^` und Klammern

| Funktion | Bedeutung |
|---|---|
| `map(x, a, b, c, d)` | x von Bereich a…b linear auf c…d umrechnen |
| `logmap(x, a, b, c, d)` | wie map, aber logarithmisch (für Frequenzen, Zeiten) |
| `db(x)` | dB in Faktor (z. B. `db(-6)` = 0,5) |
| `min(a,b)`, `max(a,b)`, `clamp(x,lo,hi)` | Begrenzen |
| `pow(a,b)`, `exp`, `log`, `log10`, `sqrt`, `abs`, `sin`, `cos` | Mathe |

Beispiel Delay im Takt: `"time": "60000 / bpm * 0.75"` (punktierte Achtel).

## 5. Bausteine (`chain`)

Jeder Baustein hat einen `"type"`. Fehlende Werte nehmen den Standard (in Klammern).

| Typ | Unterart | Werte |
|---|---|---|
| `gain` | – | `db` (0) |
| `filter` | `"mode"`: `lowpass`, `highpass`, `bandpass`, `notch`, `peak`, `lowshelf`, `highshelf` | `freq` Hz (1000), `q` (0,707), `db` (0, nur peak/shelf) |
| `shaper` | `"curve"`: `soft`, `hard`, `tube`, `diode`, `fuzz`, `fold`, `rectify` | `drive` dB (12), `bias` −1…1 (0), `output` dB (−6) |
| `compressor` | – | `threshold` dB (−24), `ratio` (4), `attack` ms (5), `release` ms (120), `makeup` dB (0) |
| `gate` | – | `threshold` dB (−60), `release` ms (80) |
| `delay` | – | `time` ms (350, max. 2500), `feedback` 0…0,98 (0,35), `mix` (0,3), `tone` Hz (6000) |
| `modulation` | `"kind"`: `tremolo`, `vibrato`, `chorus`, `flanger`; `"wave"`: `sine`, `triangle`, `square` | `rate` Hz (1), `depth` 0…1 (0,5), `mix` 0…1, `feedback` −0,95…0,95 |
| `autowah` | `"mode"`: `lowpass`, `bandpass` | `min` Hz (350), `max` Hz (2200), `q` (4), `sensitivity` 0…1 (0,5), `attack` ms (4), `release` ms (120) |
| `pitch` | – | `semitones` −24…24 (12), `mix` 0…1 (0,5) |
| `crush` | – | `bits` 1…24 (8), `downsample` (1) |

**Kennlinien des `shaper`** (läuft intern mit 4-facher Überabtastung):
- `soft` – weich, wie ein Röhren-Overdrive · `hard` – harte Begrenzung (Distortion)
- `tube` – asymmetrisch mit geraden Obertönen · `diode` – Dioden-Clipping (Tube-Screamer-artig)
- `fuzz` – asymmetrisch, kratzig · `fold` – Wavefolder (Synth-artig) · `rectify` – Gleichrichter (Oktave hoch)

## 6. Rezepte

**Overdrive (Tube-Screamer-Prinzip):** Hochpass ~700 Hz → Mitten-Glocke → `shaper diode` → Tiefpass (Tone) → Lowshelf zurück
(siehe *Green Overdrive.dtmeff*).

**Wah am Expression-Pedal:** `filter` `bandpass` mit `"freq": "logmap(exp1, 0, 1, 400, 2200)"`, `q` ~5
(siehe *Pedal-Wah (Expression).dtmeff*).

**Tempo-Delay:** `delay` mit `"time": "60000 / bpm"` und `tone` 3000 Hz für einen dunklen Bandecho-Klang.

## 7. Wenn etwas nicht stimmt

Fehler werden beim Laden **auf Deutsch mit Stelle** angezeigt, z. B.
*„Baustein 3 (filter): "mode" 'lowpas' unbekannt (möglich: lowpass, highpass, …)“*.
Datei korrigieren, speichern, im Block erneut laden.

Sicherheit: Der Ausgang wird immer begrenzt; ungültige Rechenergebnisse werden stummgeschaltet – ein Tippfehler kann also nicht deine Boxen oder Ohren gefährden.
