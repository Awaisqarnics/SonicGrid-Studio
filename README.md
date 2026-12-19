# SonicGrid Studio

**A step-sequencer music app where every sound is synthesized from scratch.**
Paint lights on a grid, press play, and a moving playhead turns them into melodies played by
simulated plucked strings. Built with C++17, Qt Widgets and Qt Multimedia, with no audio files
and no external audio libraries.

<p align="center">
  <img src="docs/images/theme-aurora-glass.png" width="30%" alt="Aurora Glass theme">
  <img src="docs/images/theme-neon-dusk.png" width="30%" alt="Neon Dusk theme">
  <img src="docs/images/theme-paper-light.png" width="30%" alt="Paper Light theme">
</p>

SonicGrid started from the Tone Matrix programming assignment (Stanford CS106B and Nifty
Assignments 2026), itself inspired by [Audiotool's Tone Matrix](https://tonematrix.audiotool.com/),
and grew into a full application with menus, file saving, undo and more.

---

## Features

- **Karplus-Strong string synthesis.** Each row is a vibrating string simulated with a ring buffer.
- **Click and drag to paint** lights; the drag uses the state chosen by the first click.
- **6 musical scales:** Major and Minor Pentatonic, Major, Natural Minor, Blues, Chromatic.
- **3 instruments** (Plucked String, Soft Harp, Noisy Guitar) and **3 sustain lengths**.
- **Tempo** from 40 to 240 BPM, plus **swing** timing (light, medium, heavy).
- **Transpose** up or down by semitones, up to one octave either way.
- **Undo and redo** for every edit, including a whole drag stroke and grid resizes.
- **Edit tools:** randomize, invert, shift, flip in time or pitch, and five ready-made patterns.
- **Grid sizes** from 8 x 8 to 24 x 24, with the overlapping lights kept when you resize.
- **Note names** (C5, F#4, ...) beside each row.
- **Save and load patterns** as small text files, and **export to WAV**.
- **3 color themes:** Aurora Glass, Neon Dusk, Paper Light.
- **38 built-in self-tests** you can run from the Help menu or the command line.

## Getting started

### Requirements

- Qt 6 (Desktop kit) with the **Qt Multimedia** module
- A C++17 compiler (MinGW, MSVC, GCC or Clang)

### Build and run with Qt Creator

1. Open `SonicGrid.pro` with **File > Open File or Project...**
2. Select a Desktop Qt 6 kit.
3. Press **Ctrl+R** to build and run.

### Build from the command line

```bash
mkdir build && cd build
qmake6 ../SonicGrid.pro
make            # use mingw32-make or nmake on Windows
./SonicGrid
```

### Run the tests

```bash
./SonicGrid --selftest
```

This prints one PASS or FAIL line per check, and the exit code is 0 only when every check passes.
You can also use **Help > Run Self-Tests** inside the app.

## Using the app

Click a light to toggle it, or click and drag to paint many at once. Rows are pitch (the top
row is the highest note) and columns are time (the left column plays first). Lights in the same
column sound together.

| Menu | What is inside |
|------|----------------|
| **File** | New, Open and Save pattern, Export as WAV, Exit |
| **Edit** | Undo, Redo, Clear, Randomize, Invert, Shift, Flip, Patterns |
| **Playback** | Play / Pause, Stop, Tempo presets, Swing |
| **Sound** | Instrument, Scale, Sustain, Transpose, Grid Size |
| **View** | Show Note Names, Theme |
| **Help** | Controls, Assignment Questions and Answers, Self-Tests, About |

### Keyboard shortcuts

| Key | Action | Key | Action |
|-----|--------|-----|--------|
| Space | Play / Pause | Ctrl+Z | Undo |
| Esc | Stop | Ctrl+Shift+Z | Redo |
| Delete | Clear grid | Ctrl+R | Randomize |
| Ctrl+I | Invert lights | Ctrl+Left / Right | Shift pattern |
| N | Show / hide note names | Ctrl+Up / Down | Transpose one semitone |

## How it works

**The string.** A string at frequency *f* uses a buffer of `sampleRate / f` samples. Plucking
fills it with +0.05 and -0.05. Each time a sample is read, it is replaced by
`0.995 x (current + next) / 2`. This tiny low-pass filter smooths the wave and makes it fade,
which is what gives the note its plucked-string character.

**The grid.** The lights are stored in one row-major array, so the light in row *r*, column *c*
is at index `n * r + c`. Every step of the sweep plucks the strings of the lit lights in the
current column, and all strings are added into one output sample.

**The sound card.** Qt asks for audio in small blocks. `AudioEngine` hands each request to
`Sequencer::render`, which mixes every string and passes the result through a `tanh` soft limiter so
a busy grid never clips harshly.

## Project layout

```
SonicGrid/
├── SonicGrid.pro            Qt project file
├── src/
│   ├── StringVoice.*        one Karplus-Strong string
│   ├── Scale.*              scales, pitches and note names
│   ├── Sequencer.*          grid, timing, swing, mixing, file format
│   ├── AudioEngine.*        Qt audio output
│   ├── GridWidget.*         drawing and mouse input
│   ├── MainWindow.*         menus, controls, dialogs, WAV export
│   ├── History.*            undo and redo
│   ├── Presets.*            ready-made patterns
│   ├── Theme.*              color themes
│   ├── AssignmentQA.*       computes the handout's answers from the real code
│   ├── SelfTest.*           the 38 built-in checks
│   └── main.cpp
└── docs/
    ├── ASSIGNMENT_MAPPING.md   how the app covers the assignment
    ├── CHANGELOG.md
    └── images/                 screenshots
```

## Design notes

- The window edits the pattern while the audio thread plays it, so every `Sequencer` method
  locks one mutex. Volume uses an atomic value.
- Strings are rebuilt or retuned inside the same lock, so retuning never races with playback.
- Swing lengthens even steps and shortens odd ones by the same amount, so a pair of steps always
  lasts exactly two normal steps.
- Pattern files are plain text and start with `SonicGrid 1`. Older files still open, because newer
  settings such as `swing` and `transpose` are optional.

## Testing status

Developed and tested with Qt 6.4 on Linux. All 38 self-tests pass, and the menus, mouse drag, undo
and theme switching were exercised in an automated headless run. Playback was not listened to in that
environment, so please report any audio problems on other platforms by opening an issue.

## Acknowledgements

- The Tone Matrix assignment by Stanford CS106B and Nifty Assignments, and the original
  [Tone Matrix by André Michelle](https://tonematrix.audiotool.com/).
- The Karplus-Strong algorithm by Kevin Karplus and Alex Strong (1983).
