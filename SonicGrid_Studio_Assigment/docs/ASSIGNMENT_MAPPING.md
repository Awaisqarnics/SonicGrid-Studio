# How SonicGrid covers the Tone Matrix assignment

Sources: the Nifty Stanford 2026 page, the CS106B (1272) Assignment 5 page, and Audiotool's Tone Matrix.
SonicGrid is a standalone Qt program. It does **not** use the Stanford CS106 library or its
`SimpleTest` framework, so it is not a drop-in replacement for an autograded course submission.
It implements the same ideas in its own structure.

| Assignment idea | Where it lives in SonicGrid |
|-----------------|-----------------------------|
| String simulation: buffer of `sampleRate / frequency` samples, rounded down | `StringVoice` constructor |
| Error for non-positive frequency or fewer than 2 samples | `StringVoice` constructor (throws) |
| Pluck: first half +0.05, second half -0.05, cursor reset to 0 | `StringVoice::pluck` (Square) |
| nextSample: read, average with next, times 0.995, advance, wrap | `StringVoice::nextSample` |
| Grid stored as one row-major 1D array (`index = row * size + col`) | `Sequencer::_cells` |
| Click toggles a light; drag paints with the last press's state | `pressCell`, `dragCell`, `GridWidget` |
| One instrument per row; lower rows are lower pitch | `Sequencer::_voices`, `Scale` |
| Sweep plucks the lit rows of a column on the first call and every step after | `Sequencer::nextSampleLocked` |
| Sum all strings into one sample | `Sequencer::nextSampleLocked` |
| `resize`: keep overlapping lights and strings, new ones off, restart the sweep | `Sequencer::resize` |
| Error for an invalid size | `Sequencer::resize` (throws) |
| Draw each light as a square in an on or off color | `GridWidget::paintEvent` |
| Write your own tests | `SelfTest.cpp` (run via Help > Run Self-Tests or `--selftest`) |
| Optional extensions: tempo, scales, highlighted column, other sounds, interfaces | Tempo, swing, 6 scales, transpose, playhead, 3 instruments, menus, themes, undo/redo, patterns, flips, note names, file save/load, WAV export |

Differences from the course version: step length follows the tempo setting (the course uses a
fixed 8,192 samples); the strings use a double-precision `std::vector` rather than raw arrays;
and the grid size is limited to 4-24.

## Answers to the Milestone One questions

The same answers appear, computed by the real code, in **Help > Assignment Questions and Answers**.

**Q1.** Sample rate 8,000 Hz and a 1,000 Hz string give 8 samples. New string: eight zeros.
After a pluck: four +0.05 then four -0.05.

**Q2.** After four `nextSample` calls the buffer is
`[0.04975, 0.04975, 0.04975, 0, -0.05, -0.05, -0.05, -0.05]`. Test "String: after 4 samples
the buffer matches the hand calculation" checks exactly this.

**Q3.** Using +/-0.25 changes only the amplitude (5 times larger), not the frequency or the
shape. The note is louder with the same pitch and tone. With 20 strings at 0.25, sums could
exceed +/-1 and clip, which is why SonicGrid adds a soft limiter.

**Why does the first call to nextSample() play column 0?** The countdown to the next step starts
at 0, so the very first call triggers a step. After that a step starts every `samplesPerStep` calls.

**Why 20 strings in the handout?** 20 x 0.05 = 1.0, the largest value a sample may have, so the
default pluck amplitude cannot clip even with a whole column lit.

The Debugger Warm-up questions (Q1-Q4 in the course's `short_answer.txt`) are about the
course's own `Ball` program and need your own debugger run, so they are not part of this app.
