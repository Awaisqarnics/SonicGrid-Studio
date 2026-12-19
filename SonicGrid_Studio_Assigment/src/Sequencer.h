// Sequencer - the heart of SonicGrid.
//
// It owns a square grid of lights (stored as ONE row-major array: the light in
// row r, column c is at index r * size + c) and one StringVoice per row. A
// sweep moves left to right; every step it plucks the voices of all lit cells
// in the current column. nextSample() mixes every string into one audio sample.
//
// Thread safety: the GUI thread edits the pattern while the audio thread
// renders. All public methods lock an internal mutex, so they are safe to call
// from either thread.
#pragma once
#include "StringVoice.h"
#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

struct PatternData {
    int size = 16;
    std::vector<char> cells;     // size * size entries, row-major, 0 or 1
    int scale = 0;               // Scale::Id
    int bpm = 120;
    int instrument = 0;          // 0 = String, 1 = Harp, 2 = Guitar
    int sustain = 1;             // 0 = short, 1 = medium, 2 = long
    int swing = 0;               // 0 = none, 1 = light, 2 = medium, 3 = heavy
    int transpose = 0;           // semitones, -12 .. +12
};

std::string patternToText(const PatternData& pattern);
bool patternFromText(const std::string& text, PatternData& out, std::string* error = nullptr);

class Sequencer {
public:
    static constexpr int kMinSize = 4;
    static constexpr int kMaxSize = 24;
    static constexpr int kMinBpm = 40;
    static constexpr int kMaxBpm = 240;
    static constexpr int kSampleRate = 44100;

    explicit Sequencer(int gridSize = 16);

    // ----- grid editing -----
    int gridSize() const;
    bool cell(int row, int col) const;
    std::vector<char> cells() const;                 // copy of the whole grid
    int pressCell(int row, int col);                 // toggles; returns new state, or -1 if outside
    bool dragCell(int row, int col, bool value);     // paints; false if outside
    void clear();
    void resize(int newSize);                        // throws std::invalid_argument if out of range
    void randomize(unsigned seed, double density = 0.18);
    void invert();
    void shiftColumns(int amount);                   // rotates the pattern left (<0) or right (>0)
    void flipHorizontal();                           // mirrors time: last column becomes first
    void flipVertical();                             // mirrors pitch: top row becomes bottom row
    void setCells(int size, const std::vector<char>& cells);   // replaces the grid (resizes if needed)
    int litCount() const;

    // ----- sound settings -----
    void setScale(int scaleId);
    void setBpm(int bpm);
    void setInstrument(int id);
    void setSustain(int id);
    void setSwing(int id);
    void setTranspose(int semitones);                // clamped to -12 .. +12
    void setVolume(float volume01);
    int scale() const;
    int bpm() const;
    int instrument() const;
    int sustain() const;
    int swing() const;
    int transpose() const;
    float volume() const { return _volume.load(); }

    // ----- transport -----
    void rewind();                                   // back to column 0, strings silenced
    int currentColumn() const { return _visibleColumn.load(); }
    int samplesPerStep() const;                      // length of an un-swung step
    int stepLengthForColumn(int column) const;       // includes swing
    int midiNoteForRow(int row) const;               // includes transpose

    // ----- audio -----
    // Fills `frames` frames of 16-bit audio, copying each sample to `channels` channels.
    void render(int16_t* out, int frames, int channels);
    double nextSample();                             // one mixed sample (locks the mutex)

    // ----- whole-pattern access -----
    PatternData snapshot() const;
    void apply(const PatternData& pattern);

private:
    double nextSampleLocked();
    void rebuildVoicesLocked();
    void recomputeTimingLocked();
    StringVoice::Excitation excitationLocked() const;
    double decayLocked() const;
    double frequencyForRowLocked(int row) const;
    int stepLengthLocked(int column) const;

    mutable std::mutex _mutex;
    int _size;
    std::vector<char> _cells;
    std::vector<StringVoice> _voices;
    int _scale = 0;
    int _bpm = 120;
    int _instrument = 0;
    int _sustain = 1;
    int _swing = 0;
    int _transpose = 0;
    int _samplesPerStep = 0;
    int _samplesUntilNext = 0;
    int _column = 0;
    std::atomic<int> _visibleColumn{0};
    std::atomic<float> _volume{0.8f};
};
