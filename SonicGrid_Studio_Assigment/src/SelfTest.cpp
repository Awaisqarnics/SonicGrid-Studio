#include "SelfTest.h"
#include "Scale.h"
#include "AssignmentQA.h"
#include "History.h"
#include "Presets.h"
#include "Sequencer.h"
#include "StringVoice.h"
#include <cmath>
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct Check {
    std::string name;
    std::function<bool()> run;
};

bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }

bool throwsInvalid(const std::function<void()>& fn) {
    try { fn(); } catch (const std::invalid_argument&) { return true; }
    return false;
}

std::vector<Check> buildChecks() {
    std::vector<Check> checks;

    checks.push_back({"String: buffer length is sampleRate / frequency, rounded down, all zero", [] {
        StringVoice v(1000, 8000);
        for (double s : v.buffer()) if (s != 0.0) return false;
        return v.length() == 8 && v.cursor() == 0 && StringVoice(3, 10).length() == 3;
    }});
    checks.push_back({"String: bad frequencies and tiny buffers are rejected", [] {
        return throwsInvalid([] { StringVoice v(0, 44100); }) &&
               throwsInvalid([] { StringVoice v(-5, 44100); }) &&
               throwsInvalid([] { StringVoice v(44100, 44100); }) &&   // buffer of 1 sample
               !throwsInvalid([] { StringVoice v(22050, 44100); });    // buffer of 2 samples is allowed
    }});
    checks.push_back({"String: pluck fills +0.05 / -0.05 halves and resets the cursor", [] {
        StringVoice v(1000, 8000);
        v.nextSample();
        v.pluck();
        const auto& b = v.buffer();
        return v.cursor() == 0 && near(b[0], 0.05) && near(b[3], 0.05) &&
               near(b[4], -0.05) && near(b[7], -0.05);
    }});
    checks.push_back({"String: after 4 samples the buffer matches the hand calculation", [] {
        StringVoice v(1000, 8000);
        v.pluck();
        for (int i = 0; i < 4; i++) v.nextSample();
        const auto& b = v.buffer();
        return near(b[0], 0.04975) && near(b[1], 0.04975) && near(b[2], 0.04975) &&
               near(b[3], 0.0) && near(b[4], -0.05) && near(b[7], -0.05);
    }});
    checks.push_back({"String: an unplucked string is silent but the cursor still moves", [] {
        StringVoice v(1, 10);
        for (int i = 0; i < 4; i++) if (v.nextSample() != 0.0) return false;
        return v.cursor() == 4;
    }});
    checks.push_back({"String: the sound dies away over time", [] {
        StringVoice v(440, 44100);
        v.pluck();
        double early = 0, late = 0;
        for (int i = 0; i < 2000; i++) early = std::max(early, std::fabs(v.nextSample()));
        for (int i = 0; i < 80000; i++) v.nextSample();
        for (int i = 0; i < 2000; i++) late = std::max(late, std::fabs(v.nextSample()));
        return late < early * 0.2;
    }});

    checks.push_back({"Scale: pentatonic rows step 0, -3, -5, -8, -10 semitones, then an octave down", [] {
        const int top = Scale::midiNoteForRow(Scale::MajorPentatonic, 0);
        return Scale::midiNoteForRow(0, 1) == top - 3 && Scale::midiNoteForRow(0, 2) == top - 5 &&
               Scale::midiNoteForRow(0, 3) == top - 8 && Scale::midiNoteForRow(0, 4) == top - 10 &&
               Scale::midiNoteForRow(0, 5) == top - 12;
    }});
    checks.push_back({"Scale: lower rows are always lower in pitch, for every scale", [] {
        for (int s = 0; s < Scale::Count; s++)
            for (int r = 1; r < 24; r++)
                if (Scale::frequencyForRow(s, r) >= Scale::frequencyForRow(s, r - 1)) return false;
        return true;
    }});
    checks.push_back({"Scale: every row of every scale fits in a string buffer", [] {
        for (int s = 0; s < Scale::Count; s++)
            for (int r = 0; r < 24; r++)
                if (Sequencer::kSampleRate / Scale::frequencyForRow(s, r) < 2) return false;
        return true;
    }});

    checks.push_back({"Grid: a new grid is all off and lights live at row * size + column", [] {
        Sequencer s(6);
        if (s.litCount() != 0) return false;
        s.pressCell(2, 3);
        return s.cells()[2 * 6 + 3] == 1 && s.litCount() == 1;
    }});
    checks.push_back({"Grid: pressing twice toggles on then off", [] {
        Sequencer s(5);
        return s.pressCell(1, 1) == 1 && s.pressCell(1, 1) == 0;
    }});
    checks.push_back({"Grid: dragging paints with the state chosen by the last press", [] {
        Sequencer s(5);
        const bool paint = s.pressCell(0, 0) == 1;
        s.dragCell(0, 1, paint); s.dragCell(0, 2, paint);
        const bool onOk = s.cell(0, 1) && s.cell(0, 2);
        const bool erase = s.pressCell(0, 1) == 1;   // pressing an on light turns it off
        s.dragCell(0, 2, erase);
        return onOk && !erase && !s.cell(0, 2);
    }});
    checks.push_back({"Grid: clicks outside the grid are ignored", [] {
        Sequencer s(4);
        return s.pressCell(-1, 0) == -1 && s.pressCell(0, 4) == -1 && !s.dragCell(9, 9, true) &&
               s.litCount() == 0;
    }});
    checks.push_back({"Grid: resize keeps overlapping lights and turns new ones off", [] {
        Sequencer s(4);
        s.pressCell(0, 0); s.pressCell(3, 3); s.pressCell(1, 2);
        s.resize(6);
        if (!(s.cell(0, 0) && s.cell(3, 3) && s.cell(1, 2) && s.litCount() == 3)) return false;
        s.resize(4);
        return s.cell(3, 3) && s.litCount() == 3 && throwsInvalid([&] { s.resize(0); }) &&
               throwsInvalid([&] { s.resize(99); });
    }});
    checks.push_back({"Grid: resize shrinking discards lights outside the new size", [] {
        Sequencer s(8);
        s.pressCell(7, 7); s.pressCell(2, 2);
        s.resize(4);
        return s.litCount() == 1 && s.cell(2, 2);
    }});
    checks.push_back({"Grid: shift rotates columns and wraps around", [] {
        Sequencer s(4);
        s.pressCell(0, 3);
        s.shiftColumns(1);
        const bool wrapped = s.cell(0, 0) && s.litCount() == 1;
        s.shiftColumns(-1);
        return wrapped && s.cell(0, 3);
    }});
    checks.push_back({"Grid: invert and clear", [] {
        Sequencer s(4);
        s.invert();
        const bool full = s.litCount() == 16;
        s.clear();
        return full && s.litCount() == 0;
    }});

    checks.push_back({"Timing: BPM sets the step length (120 BPM = 5513 samples)", [] {
        Sequencer s(4);
        s.setBpm(120);
        return s.samplesPerStep() == 5513;
    }});
    checks.push_back({"Timing: the first sample plays column 0 and columns advance every step", [] {
        Sequencer s(4);
        s.setBpm(240);
        const int step = s.samplesPerStep();
        s.nextSample();
        if (s.currentColumn() != 0) return false;
        for (int i = 1; i < step; i++) s.nextSample();
        if (s.currentColumn() != 0) return false;   // still inside step 0
        s.nextSample();                              // the step-th call after the first
        return s.currentColumn() == 1;
    }});
    checks.push_back({"Timing: the sweep wraps back to column 0 after the last column", [] {
        Sequencer s(4);
        s.setBpm(240);
        const int step = s.samplesPerStep();
        for (int i = 0; i < 4 * step + 1; i++) s.nextSample();
        return s.currentColumn() == 0;
    }});
    checks.push_back({"Timing: resize restarts the sweep at column 0", [] {
        Sequencer s(4);
        s.setBpm(240);
        for (int i = 0; i < 3 * s.samplesPerStep(); i++) s.nextSample();
        s.resize(8);
        s.nextSample();
        return s.currentColumn() == 0;
    }});

    checks.push_back({"Sound: an empty grid is silent and a lit light makes sound", [] {
        Sequencer s(4);
        double quiet = 0;
        for (int i = 0; i < 3000; i++) quiet += std::fabs(s.nextSample());
        s.rewind();
        s.pressCell(0, 0);
        double loud = 0;
        for (int i = 0; i < 3000; i++) loud += std::fabs(s.nextSample());
        return quiet == 0.0 && loud > 0.1;
    }});
    checks.push_back({"Sound: output stays within 16-bit range even with every light on", [] {
        Sequencer s(24);
        s.invert();
        s.setVolume(1.0f);
        std::vector<int16_t> out(20000);
        s.render(out.data(), 20000, 1);
        for (int16_t v : out) if (v > 32000 || v < -32000) return false;
        return true;
    }});

    checks.push_back({"Files: a pattern survives save and load exactly", [] {
        Sequencer s(8);
        s.pressCell(1, 2); s.pressCell(7, 0); s.setBpm(150); s.setScale(Scale::Blues);
        s.setInstrument(2); s.setSustain(0);
        PatternData loaded;
        if (!patternFromText(patternToText(s.snapshot()), loaded)) return false;
        const PatternData original = s.snapshot();
        return loaded.size == original.size && loaded.cells == original.cells &&
               loaded.bpm == 150 && loaded.scale == Scale::Blues && loaded.instrument == 2 &&
               loaded.sustain == 0;
    }});
    checks.push_back({"Files: damaged pattern files are rejected with a message", [] {
        PatternData p;
        std::string error;
        return !patternFromText("hello", p, &error) && !error.empty() &&
               !patternFromText("SonicGrid 1\nsize 4\nrow 0000\n", p, &error);
    }});

    // ---------------------------------------------------------------- version 2.0 features
    checks.push_back({"Swing: straight steps are equal; swung pairs still last two normal steps", [] {
        Sequencer s(8);
        s.setBpm(120);
        const int normal = s.samplesPerStep();
        if (s.stepLengthForColumn(0) != normal || s.stepLengthForColumn(1) != normal) return false;
        for (int mode = 1; mode <= 3; mode++) {
            s.setSwing(mode);
            const int a = s.stepLengthForColumn(0), b = s.stepLengthForColumn(1);
            if (!(a > normal && b < normal && std::abs(a + b - 2 * normal) <= 1)) return false;
        }
        return true;
    }});
    checks.push_back({"Swing: playback uses the swung length for the first step", [] {
        Sequencer s(8);
        s.setBpm(240);
        s.setSwing(3);
        const int first = s.stepLengthForColumn(0);
        s.nextSample();                                   // plays column 0
        for (int i = 1; i < first; i++) s.nextSample();
        if (s.currentColumn() != 0) return false;
        s.nextSample();
        return s.currentColumn() == 1;
    }});
    checks.push_back({"Transpose: shifts every row's note and is limited to one octave either way", [] {
        Sequencer s(8);
        const int base = s.midiNoteForRow(0);
        s.setTranspose(5);
        const bool up = s.midiNoteForRow(0) == base + 5;
        s.setTranspose(99);
        const bool clampedUp = s.transpose() == 12;
        s.setTranspose(-99);
        return up && clampedUp && s.transpose() == -12 && s.midiNoteForRow(0) == base - 12;
    }});
    checks.push_back({"Transpose: a full grid still builds at the extremes for every scale", [] {
        for (int scale = 0; scale < Scale::Count; scale++) {
            Sequencer s(24);
            s.setScale(scale);
            s.setTranspose(12);
            s.setTranspose(-12);
        }
        return true;
    }});
    checks.push_back({"Flip: horizontal mirrors time, vertical mirrors pitch, twice is identity", [] {
        Sequencer s(6);
        s.pressCell(0, 0); s.pressCell(2, 1);
        const std::vector<char> original = s.cells();
        s.flipHorizontal();
        if (!(s.cell(0, 5) && s.cell(2, 4) && s.litCount() == 2)) return false;
        s.flipHorizontal();
        s.flipVertical();
        if (!(s.cell(5, 0) && s.cell(3, 1) && s.litCount() == 2)) return false;
        s.flipVertical();
        return s.cells() == original;
    }});
    checks.push_back({"setCells: replaces the grid, resizes if needed, rejects bad input", [] {
        Sequencer s(4);
        std::vector<char> big(36, 0);
        big[7] = 1;
        s.setCells(6, big);
        return s.gridSize() == 6 && s.cell(1, 1) && s.litCount() == 1 &&
               throwsInvalid([&] { s.setCells(6, std::vector<char>(5, 0)); });
    }});
    checks.push_back({"History: undo and redo walk back and forth through edits", [] {
        History h;
        History::Frame a{4, std::vector<char>(16, 0)}, b = a, c = a, restored;
        b.cells[0] = 1; c.cells[0] = 1; c.cells[1] = 1;
        h.push(a);                       // edit 1: a -> b
        h.push(b);                       // edit 2: b -> c
        if (!h.undo(c, restored) || restored.cells != b.cells) return false;
        if (!h.undo(b, restored) || restored.cells != a.cells) return false;
        if (h.undo(a, restored)) return false;                      // nothing left
        if (!h.redo(a, restored) || restored.cells != b.cells) return false;
        return h.canUndo() && h.canRedo();
    }});
    checks.push_back({"History: a new edit clears redo, and old steps are forgotten past the limit", [] {
        History h(3);
        History::Frame f{4, std::vector<char>(16, 0)}, out;
        h.push(f); h.push(f);
        h.undo(f, out);
        if (!h.canRedo()) return false;
        h.push(f);
        if (h.canRedo()) return false;
        h.push(f); h.push(f); h.push(f);
        int steps = 0;
        while (h.undo(f, out)) steps++;
        return steps == 3;
    }});
    checks.push_back({"Presets: every preset lights notes inside every grid size", [] {
        for (int id = 0; id < Presets::Count; id++) {
            for (int n = Sequencer::kMinSize; n <= Sequencer::kMaxSize; n++) {
                const std::vector<char> cells = Presets::build(id, n);
                if (cells.size() != static_cast<size_t>(n) * n) return false;
                int lit = 0;
                for (char v : cells) lit += v;
                if (lit == 0) return false;
            }
        }
        return true;
    }});
    checks.push_back({"Presets: diagonal, checkerboard and frame have the expected shape", [] {
        const int n = 8;
        const std::vector<char> rise = Presets::build(Presets::DiagonalRise, n);
        const std::vector<char> board = Presets::build(Presets::Checkerboard, n);
        const std::vector<char> frame = Presets::build(Presets::Frame, n);
        int boardLit = 0, frameLit = 0;
        for (char v : board) boardLit += v;
        for (char v : frame) frameLit += v;
        return rise[(n - 1) * n + 0] && rise[0 * n + (n - 1)] && boardLit == n * n / 2 &&
               frameLit == 4 * n - 4;
    }});
    checks.push_back({"Notes: MIDI numbers are named correctly", [] {
        return Scale::noteName(60) == "C4" && Scale::noteName(61) == "C#4" &&
               Scale::noteName(69) == "A4" && Scale::noteName(84) == "C6";
    }});
    checks.push_back({"Files: swing and transpose are saved; older files without them still load", [] {
        Sequencer s(4);
        s.setSwing(2); s.setTranspose(-7);
        PatternData loaded;
        if (!patternFromText(patternToText(s.snapshot()), loaded)) return false;
        if (loaded.swing != 2 || loaded.transpose != -7) return false;
        PatternData old;
        const std::string legacy = "SonicGrid 1\nsize 4\nrow 0000\nrow 0000\nrow 0000\nrow 0000\n";
        return patternFromText(legacy, old) && old.swing == 0 && old.transpose == 0;
    }});
    checks.push_back({"Q&A: the live answers contain the hand-calculated values", [] {
        const std::string text = AssignmentQA::liveAnswers();
        return text.find("0.04975") != std::string::npos && text.find("length = 8000 / 1000 = 8") != std::string::npos &&
               text.find("5.00000 times louder") != std::string::npos;
    }});

    return checks;
}

}  // namespace

int SelfTest::runAll(std::ostream& out) {
    int failures = 0;
    const std::vector<Check> checks = buildChecks();
    for (const Check& check : checks) {
        bool ok = false;
        try { ok = check.run(); } catch (...) { ok = false; }
        out << (ok ? "PASS  " : "FAIL  ") << check.name << "\n";
        if (!ok) failures++;
    }
    out << "\n" << (checks.size() - failures) << " of " << checks.size() << " checks passed.\n";
    return failures;
}
