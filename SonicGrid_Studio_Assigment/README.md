# SonicGrid Studio 2.0

A step-sequencer music studio written in C++17 with Qt Widgets and Qt Multimedia.
Paint lights on a grid; a sweep plays each column left to right. Every row is a
plucked string simulated with the Karplus-Strong algorithm, so the sound is
synthesized from scratch with no audio files.

## Run it in Qt Creator

1. Install Qt 6 (Desktop kit) with the **Qt Multimedia** module.
2. **File > Open File or Project...** and choose `SonicGrid.pro`.
3. Select a Desktop Qt 6 kit and press **Ctrl+R** to build and run.

No other library is needed. To check the engine without opening the window, run the
program with `--selftest`; it prints the result of 38 checks and exits.

## Using the grid

Click a light to toggle it. Click and drag to paint many lights with the same state the
first click chose. Rows are pitch (top is highest) and columns are time (left plays
first). Lights in one column sound together.

## What's new in 2.0

- **Undo / Redo** for every edit: strokes, clear, randomize, flips, patterns and grid resizes.
- **Swing** timing: even steps are lengthened and odd steps shortened, so a pair of steps still lasts exactly two normal steps.
- **Transpose** the whole pattern up or down by semitones (up to one octave either way).
- **Flip** the pattern in time or in pitch, plus five **ready-made patterns**.
- **Note names** (C4, F#5, ...) beside each row, following the current scale and transposition.
- **Assignment Q&A** window that answers the handout's questions by running the real engine.
- WAV export asks how many loops to render and keeps swing timing exact.
- 38 self-tests (up from 25).

## Menus

| Menu | Items |
|------|-------|
| **File** | New Pattern, Open Pattern..., Save Pattern..., Export as WAV..., Exit |
| **Edit** | Undo (Ctrl+Z), Redo, Clear Grid (Del), Randomize (Ctrl+R), Invert Lights (Ctrl+I), Shift Left / Right, Flip Horizontal (reverse in time), Flip Vertical (upside-down melody), Patterns: Diagonal Rise, Diagonal Fall, Checkerboard, Zigzag, Frame |
| **Playback** | Play / Pause (Space), Stop (Esc), Tempo presets (80 / 120 / 160 / 200 BPM), Swing: Straight, Light, Medium, Heavy |
| **Sound** | Instrument (Plucked String, Soft Harp, Noisy Guitar), Scale (Major / Minor Pentatonic, Major, Natural Minor, Blues, Chromatic), Sustain (Short, Medium, Long), Transpose (+/- semitone, +/- octave, reset; limit one octave), Grid Size (8, 12, 16, 20, 24) |
| **View** | Show Note Names (N), Theme: Aurora Glass, Neon Dusk, Paper Light |
| **Help** | Controls, Assignment Questions and Answers (computed live), Run Self-Tests, About |

The bottom bar has Play/Pause, Stop, a tempo slider (40-240 BPM) and a volume slider.
Patterns save as small text files (`.sgp`), and **Export as WAV** renders two loops of the
current pattern to a standard audio file.

## How it is built

| File | Role |
|------|------|
| `src/StringVoice.*` | One Karplus-Strong string: ring buffer, pluck, nextSample |
| `src/Scale.*` | Scale tables and the row-to-pitch mapping |
| `src/Sequencer.*` | The grid (one row-major array), per-row strings, timing, mixing, file format |
| `src/AudioEngine.*` | Feeds the sequencer's samples to the sound card with `QAudioSink` |
| `src/GridWidget.*` | Draws the tiles and playhead, handles click and drag |
| `src/MainWindow.*` | Menus, control bar, status bar, file dialogs, WAV export |
| `src/Theme.*` | The three color themes |
| `src/History.*` | Undo / redo stack |
| `src/Presets.*` | The five ready-made patterns |
| `src/AssignmentQA.*` | Computes the handout's Milestone One answers from the real engine |
| `src/SelfTest.*` | The 38 built-in checks |

Design notes: the pattern is edited on the GUI thread while the audio thread renders, so every
`Sequencer` method locks one mutex. Volume uses an atomic value. The mixed signal goes through
`tanh` as a soft limiter, so a full grid never clips harshly.

## Testing status

Built and tested with Qt 6.4 on Linux: all 38 self-tests pass, and the menu actions, mouse
drag, undo/redo and theme switching were exercised in a headless run. Audio playback itself could not
be heard in that environment (no sound device), so check sound on your own machine.
