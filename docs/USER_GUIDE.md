# AnalogSynth User Guide

A complete reference for every section of the synthesizer.

## UI Layout

```
┌──────────────────────────────────────────────────────────┐
│  ANALOG SYNTH          [< Preset Name >]    Master Vol   │  Header
├──────────────────────────────────────────────────────────┤
│  OSC A      │  OSC B      │  OSC C      │  Waveform     │  Top Row
├─────────────┴──────┬──────┴─────────────┴───────────────┤
│  Filter            │  Mixer    │  Poly Mod               │  Mid Row
├────────────────────┴──────────┴─────────────────────────┤
│  [ ENV ]  [ LFO ]  [ FX ]  [ GLOBAL ]                   │  Tabbed
├──────────────────────────────────────────────────────────┤
│  Pitch │ Mod │ Oct │        MIDI Keyboard                │  Bottom
└──────────────────────────────────────────────────────────┘
```

---

## Oscillators

Three identical oscillators (OSC A, OSC B, OSC C), each with:

| Control | Range | Description |
|---------|-------|-------------|
| Waveform | Saw, Pulse, Triangle, Square | Waveform selection |
| Octave | -2 to +2 | Octave transpose |
| Semi | -12 to +12 st | Semitone transpose |
| Fine | -100 to +100 ct | Fine tuning in cents |
| PW | 5% - 95% | Pulse width (affects Pulse waveform) |
| Level | 0 - 1 | Oscillator output level |

**Hard Sync** (OSC B only): When enabled, Osc1 resets Osc2's phase at each Osc1 cycle, creating harmonically rich timbres. Sweep Osc2's pitch for classic sync sounds.

**Default**: OSC A is a Saw at 80% level. OSC B and C are off (level 0).

## Sub Oscillator

A dedicated low-frequency oscillator that tracks the main pitch.

| Control | Options | Default |
|---------|---------|---------|
| Waveform | Sine, Triangle, Square, Pulse | Triangle |
| Octave | -1 Oct, -2 Oct | -1 Oct |
| Level | 0 - 1 | 0 (off) |

## Noise

White noise generator with a single **Level** control (0-1, default off).

## Mixer

Controls the level balance of all five sound sources before the filter:

- **OSC 1**, **OSC 2**, **OSC 3** — Main oscillator levels
- **SUB** — Sub oscillator level
- **NOISE** — Noise generator level

The mixer applies tanh soft clipping to the sum, preventing harsh digital peaks.

---

## Filter

### Low-Pass Filter

Five classic analog filter models, each with a different character:

| Type | Inspiration | Character |
|------|------------|-----------|
| **Ladder** | Moog | Warm, fat, classic. Self-oscillates at high resonance |
| **Diode** | Roland TB-303 diode ladder | Gritty asymmetric saturation, squelchy |
| **Sequential** | Oberheim/Sequential SVF | Clean, musical resonance across full range |
| **Acid** | TB-303 | Sharp resonance peak, aggressive, bass-heavy |
| **MS20** | Korg MS-20 | Gritty, saturates rather than self-oscillates |

| Control | Range | Default | Description |
|---------|-------|---------|-------------|
| Type | 5 choices | Ladder | Filter model selection |
| Slope | 12dB, 24dB | 24dB | Filter rolloff slope |
| Cutoff | 20 Hz - 20 kHz | 8000 Hz | Filter cutoff frequency |
| Resonance | 0 - 1 | 0 | Resonance / feedback amount |
| Env Amount | -1 to +1 | 0.3 | Filter envelope modulation depth (bipolar) |
| Key Follow | 0 - 1 | 0 | Cutoff tracks keyboard pitch |
| Drive | 1.0 - 5.0 | 1.0 | Pre-filter saturation |

### High-Pass Filter

A transparent 12dB/oct state-variable HPF for removing low-frequency content.

| Control | Range | Default |
|---------|-------|---------|
| HPF Cutoff | 20 Hz - 20 kHz | 20 Hz |

---

## Envelopes

Two independent ADSR envelope generators with velocity sensitivity.

### Filter Envelope

Modulates the low-pass filter cutoff. The **Env Amount** control on the filter section determines how much (and in which direction) this envelope affects the cutoff.

| Control | Range | Default |
|---------|-------|---------|
| Attack | 1 ms - 10 s | 10 ms |
| Decay | 1 ms - 10 s | 300 ms |
| Sustain | 0 - 1 | 0.5 |
| Release | 1 ms - 10 s | 500 ms |
| Velocity | 0 - 1 | 0.5 |

### Amp Envelope

Controls the volume contour of each note.

| Control | Range | Default |
|---------|-------|---------|
| Attack | 1 ms - 10 s | 5 ms |
| Decay | 1 ms - 10 s | 300 ms |
| Sustain | 0 - 1 | 0.8 |
| Release | 1 ms - 10 s | 300 ms |
| Velocity | 0 - 1 | 0.5 |

Both envelopes use exponential curves for natural-sounding dynamics. The **Velocity** control scales envelope depth by MIDI velocity (0 = no velocity response, 1 = full velocity sensitivity).

---

## LFO

A single LFO with five waveform shapes routed to four destinations.

| Control | Range | Default |
|---------|-------|---------|
| Shape | Triangle, Saw, Square, Random (S&H), Sine | Triangle |
| Rate | 0.01 - 30 Hz | 2 Hz |
| Sync | On/Off | Off |
| Sync Div | 1/32, 1/16T, 1/16, 1/8T, 1/8, 1/4T, 1/4, 1/2, 1 Bar, 2 Bars, 4 Bars | 1/4 |
| Key Sync | On/Off | Off |

**Destinations** (bipolar, -1 to +1):

| Destination | Effect |
|-------------|--------|
| Osc Freq | Vibrato — pitch modulation of all oscillators |
| Osc Shape | Pulse width modulation (PWM) |
| Filter | Filter cutoff wobble |
| Amp | Tremolo — amplitude modulation |

When **Sync** is enabled, the LFO rate locks to the DAW tempo at the selected division. **Key Sync** resets the LFO phase on each new note.

---

## Poly Mod

Prophet-6 style per-voice modulation with two sources and five destinations each.

### Sources

- **Filter Envelope** — The current filter envelope level
- **OSC 2** — The raw audio output of Oscillator 2 (enables FM, ring mod-like effects)

### Destinations (unipolar, 0 to 1)

| Destination | Effect |
|-------------|--------|
| Freq | Modulates Osc1 frequency (FM synthesis / pitch modulation) |
| Shape | Modulates Osc1 waveform crossfade |
| PW | Modulates Osc1 pulse width |
| LPF | Modulates low-pass filter cutoff |
| HPF | Modulates high-pass filter cutoff |

Poly Mod is applied per-voice, so each voice gets its own modulation based on its own envelope and Osc2 output. This is what enables the metallic, bell-like FM tones and complex filter animation heard in presets like "05 - FM Metallic".

---

## Effects

Four serial effects processed in fixed order. Each effect has an enable toggle.

### 1. Distortion

| Control | Range | Default |
|---------|-------|---------|
| Drive | 1 - 20 | 1 |
| Tone | 0 - 1 | 0.5 |
| Mix | 0 - 1 | 1.0 |

Soft-clipping distortion (tanh saturation) with a tone control that sweeps a low-pass filter from 200 Hz to 10 kHz.

### 2. Chorus / Flanger

| Control | Range | Default |
|---------|-------|---------|
| Rate | 0.1 - 5 Hz | 1 Hz |
| Depth | 0 - 1 | 0.5 |
| Mix | 0 - 1 | 0.5 |
| Flanger | On/Off | Off |

Stereo modulated delay with 90-degree LFO offset between channels. Toggle **Flanger** mode for shorter delay times and comb-filtering effects.

### 3. Delay

| Control | Range | Default |
|---------|-------|---------|
| Time | 1 - 2000 ms | 400 ms |
| Feedback | 0 - 0.95 | 0.4 |
| Mix | 0 - 1 | 0.3 |
| Ping-Pong | On/Off | Off |
| BBD | On/Off | Off |

Stereo delay with Lagrange interpolation. **Ping-Pong** mode bounces repeats between left and right channels. **BBD** mode emulates analog bucket-brigade delays by adding a 3 kHz low-pass filter in the feedback path, progressively darkening each repeat.

### 4. Reverb

| Control | Range | Default |
|---------|-------|---------|
| Type | Room, Hall, Plate, Spring | Room |
| Size | 0 - 1 | 0.5 |
| Damping | 0 - 1 | 0.5 |
| Mix | 0 - 1 | 0.2 |

Four reverb algorithms with independent size and damping controls. Each type maps the Size and Damping knobs to different internal ranges for appropriate behavior.

---

## Arpeggiator

Tempo-synced arpeggiator with automatic DAW tempo detection.

| Control | Range | Default |
|---------|-------|---------|
| Enable | On/Off | Off |
| Mode | Up, Down, Up/Down, Random, As Played | Up |
| Rate | 1/32, 1/16T, 1/16, 1/8T, 1/8, 1/4T, 1/4, 1/2, 1 Bar | 1/8 |
| Octaves | 1 - 4 | 1 |
| Gate | 10% - 100% | 75% |
| Latch | On/Off | Off |
| BPM | 30 - 300 | 120 |

- **Up**: Plays held notes from lowest to highest
- **Down**: Highest to lowest
- **Up/Down**: Ascending then descending (ping-pong)
- **Random**: Random note selection from held notes
- **As Played**: Plays notes in the order they were pressed

**Latch** mode holds notes in the sequence after you release the keys. Press new keys to replace the latched pattern.

**BPM** is used in Standalone mode only. When running as a plugin, the arpeggiator automatically syncs to the host DAW's tempo.

---

## Global Controls

### Voice Modes

| Mode | Description |
|------|-------------|
| **Poly** | Standard 6-voice polyphony. Oldest voice is stolen when all 6 are active |
| **Mono** | Single voice with last-note priority. Legato playing (overlapping notes) changes pitch without retriggering envelopes |
| **Unison** | All 6 voices play the same note with configurable detune and stereo spread |

### Unison Controls

| Control | Range | Default |
|---------|-------|---------|
| Detune | 0 - 100 ct | 15 ct |
| Spread | 0 - 1 | 1.0 |

Voices are detuned in pairs (±5ct, ±10ct, ±15ct at default) and panned across the stereo field for a wide, thick sound.

### Other Global Controls

| Control | Range | Default | Description |
|---------|-------|---------|-------------|
| Slop | 0 - 1 | 0.2 | Analog imperfection — adds per-voice pitch drift, phase jitter, and component tolerance variation |
| Glide | On/Off | Off | Enable portamento |
| Glide Time | 1 ms - 2 s | 100 ms | Portamento speed |
| Master Tune | 430 - 450 Hz | 440 Hz | Global tuning reference |
| Pitch Bend Range | 1 - 24 st | 2 st | MIDI pitch bend range |
| Master Volume | -60 to +6 dB | 0 dB | Final output level |

---

## Performance Controls

### Pitch Wheel
Spring-loaded pitch bend wheel. Range is set by the **Pitch Bend Range** parameter (default ±2 semitones). Returns to center on release.

### Mod Wheel
Controls additional modulation. Range 0 to 1.

### Keyboard
On-screen MIDI keyboard with octave shift buttons (or press **Z** / **X** keys). Range: C2 to C7, default octave: C4.

---

## Presets

62 factory presets come with the synth. Your own are in
`~/Library/AnalogSynth/Presets/User/` on macOS, one XML file each; **... > Show my preset folder** opens it.

### Browsing Presets

- **Click the preset name** in the header LCD to open the browser: search, categories, favourites, and a hint per preset
- Use the **<** and **>** buttons to cycle through presets
- The LCD shows **" *"** after the name when a setting has changed since loading

### Saving & Sharing Presets

- **SAVE button**: overwrites your current preset, or opens Save As for a factory preset
- **... menu**: Save as (name and category), import, export the current settings or all your presets to one file, copy and paste settings, start settings for new instances, reset all settings
- **Right-click a preset in the browser** to rename, delete or export it. Deleted presets go to the trash
- **Drag preset files or folders onto the window** to import them. Nothing of yours is overwritten: a preset with a name you already use gets a number, unless it is the same sound

Importing and exporting never change the sound that is playing. A preset leaves Master Tune and the standalone tempo alone.

### Factory Presets

#### Bass (10)

| Preset | What it is for |
|---|---|
| Warm Bass | Round and simple. Cutoff sets how much it talks. |
| Finger Bass | Plucked like a bass guitar. Play softly for a darker tone. |
| Picked Rock Bass | Bright attack and some grit, to sit under two guitars. Dist Mix sets the dirt. |
| Deep Sub | Almost a sine. Put it under a guitar riff or a thin bass. |
| Reese Bass | Two detuned saws that beat against each other. Hold long notes. |
| Acid Line | Overlap notes to slide. Turn Cutoff and Resonance while it plays. |
| Square Acid | The hollow version of Acid Line, with an echo in time. |
| Funk Clav Bass | Short, nasal and bouncy. Good for jams with a tight kick. |
| Growl Bass | A driven MS-20 style filter. The mod wheel opens it. |
| Pedal Drone | One low note for a jam to stand on. Slow movement, long release. |

#### Lead (8)

| Preset | What it is for |
|---|---|
| Pulse Lead | Clear lead with an echo. It stays out of the way of the vocals. |
| Sync Lead | Tearing sound: the third envelope sweeps the synced oscillator. |
| Screamer | Loud, resonant and driven, to trade solos with a guitar. |
| Whistle Glide | Soft and vocal. Overlap notes to slide between them. |
| Fat Unison | Six voices on one note. Lower Unison Detune for a tighter sound. |
| Acid Lead | A wide, squelching stack. Resonance decides how rude it gets. |
| Video Game Hero | Square wave and quick vibrato, like an old console. |
| Harmony Fifths | Every note brings its fifth. For riffs that answer the guitars. |

#### Keys (8)

| Preset | What it is for |
|---|---|
| Electric Piano | Mellow keys that brighten when you play harder. |
| Dreamy Keys | Soft chords with chorus and room around them. |
| Funky Clav | Percussive and dry. Play short chords between the snare hits. |
| Rock Organ | Drawbars and a little overdrive. The filter envelope is off, so it holds steady. |
| Church Organ | Full and slow, for the serious part of a silly song. |
| Synth Brass | Big stabs and swells. Shorten the attack for faster parts. |
| Stadium Stabs | Bright 80s chords with a wide echo. |
| Toy Piano | Small and slightly out of tune. Made for comedy bits. |

#### Pads & Strings (9)

| Preset | What it is for |
|---|---|
| Classic Saw Pad | Warm bed for a chorus. Cutoff makes room for guitars and vocals. |
| Ethereal Pad | Slow and airy. Leave space around it. |
| PWM Strings | Pulse waves whose width keeps moving, as in early string machines. |
| Analog Strings | A string section for ballads. Play in octaves for more size. |
| Triple Osc Pad | Three different waves in three octaves. Rich, so play few notes. |
| Dark Choir | Low, vowel-like voices. Good for horror and fake drama. |
| Glass Shimmer | High and clear, for the top of an arrangement. |
| Pulsing Pad | The filter opens and closes on every eighth note, in time with the song. |
| Jam Bed | Stays behind the band: soft, wide and without highs or deep lows. |

#### Plucks & Bells (6)

| Preset | What it is for |
|---|---|
| Pluck | Short and clean with a bouncing echo. |
| Muted Guitar | Palm-muted picking. Double a guitar part with it. |
| Bell | FM bell: oscillator 2 bends oscillator 1. Osc 2 Semitone changes the metal. |
| FM Metallic | Hard and clangy. The filter closes after the hit. |
| Kalimba | Soft wooden plucks. Works as a loop under talking. |
| Music Box | Tiny and sweet. The higher you play, the better. |

#### Arps & Rhythm (6)

| Preset | What it is for |
|---|---|
| Running Sixteenths | Hold a chord. Follows the tempo of the song. |
| Ambient Arp | Random notes over three octaves with a long tail. Hold a chord and wait. |
| Octave Bass Run | Turns one held bass note into a disco line. |
| Synthwave Drive | Bass in steady sixteenths. Play roots and let it run. |
| Trance Gate | Chords chopped in sixteenths by the LFO. Hold them. |
| Up and Down | A gentle eighth-note pattern that leaves room for a singer. |

#### Drums (5)

| Preset | What it is for |
|---|---|
| Analog Kick | Play around C2. The amount of Env 3 sets the click. |
| Analog Snare | Tone and noise. Layer it under an acoustic or e-drum snare. |
| Tom Drop | Falling toms. Play a run downwards for the fill. |
| Closed Hat | A short burst of noise. Raise the amp decay for an open hat. |
| Cowbell | You asked for more of it. |

#### Comedy & Effects (10)

| Preset | What it is for |
|---|---|
| Rubber Ducky | Squeaks and quacks. Short notes, high up. |
| Sad Trombone | Play four falling notes and hold the last one. |
| UFO Landing | Hold a note. The mod wheel brings it closer. |
| Robot Talk | Random filter jumps on every sixteenth. Hold one low note. |
| Boing | A spring on every key. |
| Laser | Pew. Play fast. |
| Wind | Noise through a wandering filter. Good behind a spoken intro. |
| Riser | Hold for eight seconds before the drop, then let go. |
| Resonant Sweep | One long filter sweep per note. The filter decay sets its length. |
| Sci-Fi Sweep | Pitch and filter rise together, then fall back. |
