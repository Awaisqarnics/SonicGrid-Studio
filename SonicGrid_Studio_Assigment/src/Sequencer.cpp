#include "Sequencer.h"
#include "Scale.h"
#include <algorithm>
#include <cmath>
#include <random>
#include <sstream>
#include <stdexcept>

namespace {
const double kPluckAmplitude = 0.12;
const double kOutputGain = 1.6;

int clampInt(int v, int lo, int hi) { return std::max(lo, std::min(hi, v)); }
}  // namespace

// ---------------------------------------------------------------- text format

std::string patternToText(const PatternData& p) {
    std::ostringstream out;
    out << "SonicGrid 1\n"
        << "size " << p.size << "\n"
        << "scale " << p.scale << "\n"
        << "bpm " << p.bpm << "\n"
        << "instrument " << p.instrument << "\n"
        << "sustain " << p.sustain << "\n"
        << "swing " << p.swing << "\n"
        << "transpose " << p.transpose << "\n";
    for (int r = 0; r < p.size; r++) {
        out << "row ";
        for (int c = 0; c < p.size; c++) out << (p.cells[r * p.size + c] ? '1' : '0');
        out << "\n";
    }
    return out.str();
}

bool patternFromText(const std::string& text, PatternData& out, std::string* error) {
    auto fail = [&](const std::string& why) {
        if (error) *error = why;
        return false;
    };
    std::istringstream in(text);
    std::string line;
    if (!std::getline(in, line) || line.rfind("SonicGrid", 0) != 0) {
        return fail("This is not a SonicGrid pattern file.");
    }

    PatternData result;
    std::vector<std::string> rows;
    while (std::getline(in, line)) {
        std::istringstream fields(line);
        std::string key;
        if (!(fields >> key)) continue;
        if (key == "row") {
            std::string bits;
            fields >> bits;
            rows.push_back(bits);
            continue;
        }
        int value = 0;
        if (!(fields >> value)) return fail("Bad value for '" + key + "'.");
        if (key == "size") result.size = value;
        else if (key == "scale") result.scale = value;
        else if (key == "bpm") result.bpm = value;
        else if (key == "instrument") result.instrument = value;
        else if (key == "sustain") result.sustain = value;
        else if (key == "swing") result.swing = value;
        else if (key == "transpose") result.transpose = value;
    }

    if (result.size < Sequencer::kMinSize || result.size > Sequencer::kMaxSize) {
        return fail("Grid size is out of range.");
    }
    if (static_cast<int>(rows.size()) != result.size) return fail("Wrong number of rows.");
    result.cells.assign(static_cast<size_t>(result.size) * result.size, 0);
    for (int r = 0; r < result.size; r++) {
        if (static_cast<int>(rows[r].size()) != result.size) return fail("A row has the wrong length.");
        for (int c = 0; c < result.size; c++) {
            if (rows[r][c] != '0' && rows[r][c] != '1') return fail("Rows may only contain 0 and 1.");
            result.cells[r * result.size + c] = (rows[r][c] == '1');
        }
    }
    result.scale = clampInt(result.scale, 0, Scale::Count - 1);
    result.bpm = clampInt(result.bpm, Sequencer::kMinBpm, Sequencer::kMaxBpm);
    result.instrument = clampInt(result.instrument, 0, 2);
    result.sustain = clampInt(result.sustain, 0, 2);
    result.swing = clampInt(result.swing, 0, 3);
    result.transpose = clampInt(result.transpose, -12, 12);
    out = result;
    return true;
}

// ------------------------------------------------------------------ Sequencer

Sequencer::Sequencer(int gridSize) {
    if (gridSize < kMinSize || gridSize > kMaxSize) {
        throw std::invalid_argument("Sequencer grid size out of range");
    }
    _size = gridSize;
    _cells.assign(static_cast<size_t>(_size) * _size, 0);
    rebuildVoicesLocked();
    recomputeTimingLocked();
}

void Sequencer::rebuildVoicesLocked() {
    _voices.clear();
    for (int row = 0; row < _size; row++) {
        _voices.emplace_back(frequencyForRowLocked(row), kSampleRate);
    }
}

double Sequencer::frequencyForRowLocked(int row) const {
    return Scale::frequencyForRow(_scale, row) * std::pow(2.0, _transpose / 12.0);
}

int Sequencer::stepLengthLocked(int column) const {
    // Swing lengthens even-numbered steps and shortens odd ones by the same
    // amount, so every pair of steps still lasts exactly two normal steps.
    static const double amount[4] = {0.0, 0.12, 0.22, 0.33};
    const double a = amount[clampInt(_swing, 0, 3)];
    const double factor = (column % 2 == 0) ? 1.0 + a : 1.0 - a;
    return std::max(1, static_cast<int>(std::lround(_samplesPerStep * factor)));
}

void Sequencer::recomputeTimingLocked() {
    // Each column is a sixteenth note: four columns per beat.
    const double samples = kSampleRate * 60.0 / (static_cast<double>(_bpm) * 4.0);
    _samplesPerStep = std::max(1, static_cast<int>(std::lround(samples)));
    _samplesUntilNext = std::min(_samplesUntilNext, _samplesPerStep * 2);
}

StringVoice::Excitation Sequencer::excitationLocked() const {
    switch (_instrument) {
    case 1: return StringVoice::Excitation::Smooth;
    case 2: return StringVoice::Excitation::Noise;
    default: return StringVoice::Excitation::Square;
    }
}

double Sequencer::decayLocked() const {
    static const double decays[3] = {0.990, 0.995, 0.998};
    return decays[clampInt(_sustain, 0, 2)];
}

int Sequencer::gridSize() const {
    std::lock_guard<std::mutex> lock(_mutex);
    return _size;
}

bool Sequencer::cell(int row, int col) const {
    std::lock_guard<std::mutex> lock(_mutex);
    if (row < 0 || col < 0 || row >= _size || col >= _size) return false;
    return _cells[row * _size + col] != 0;
}

std::vector<char> Sequencer::cells() const {
    std::lock_guard<std::mutex> lock(_mutex);
    return _cells;
}

int Sequencer::pressCell(int row, int col) {
    std::lock_guard<std::mutex> lock(_mutex);
    if (row < 0 || col < 0 || row >= _size || col >= _size) return -1;
    char& light = _cells[row * _size + col];
    light = !light;
    return light;
}

bool Sequencer::dragCell(int row, int col, bool value) {
    std::lock_guard<std::mutex> lock(_mutex);
    if (row < 0 || col < 0 || row >= _size || col >= _size) return false;
    _cells[row * _size + col] = value;
    return true;
}

void Sequencer::clear() {
    std::lock_guard<std::mutex> lock(_mutex);
    std::fill(_cells.begin(), _cells.end(), 0);
}

void Sequencer::resize(int newSize) {
    if (newSize < kMinSize || newSize > kMaxSize) {
        throw std::invalid_argument("Grid size must be between 4 and 24");
    }
    std::lock_guard<std::mutex> lock(_mutex);

    // Lights present in both grids keep their state; new lights start off.
    // Source and destination indices differ because the row length changes.
    std::vector<char> resized(static_cast<size_t>(newSize) * newSize, 0);
    const int keep = std::min(_size, newSize);
    for (int r = 0; r < keep; r++) {
        for (int c = 0; c < keep; c++) resized[r * newSize + c] = _cells[r * _size + c];
    }

    // Existing strings are kept for the rows that survive; new rows get fresh ones.
    std::vector<StringVoice> voices;
    for (int row = 0; row < newSize; row++) {
        if (row < _size) voices.push_back(std::move(_voices[row]));
        else voices.emplace_back(frequencyForRowLocked(row), kSampleRate);
    }

    _cells = std::move(resized);
    _voices = std::move(voices);
    _size = newSize;

    // The sweep restarts, and the next sample triggers column 0.
    _column = 0;
    _samplesUntilNext = 0;
    _visibleColumn.store(0);
}

void Sequencer::randomize(unsigned seed, double density) {
    std::lock_guard<std::mutex> lock(_mutex);
    std::mt19937 rng(seed);
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    for (char& light : _cells) light = dist(rng) < density;
}

void Sequencer::invert() {
    std::lock_guard<std::mutex> lock(_mutex);
    for (char& light : _cells) light = !light;
}

void Sequencer::shiftColumns(int amount) {
    std::lock_guard<std::mutex> lock(_mutex);
    std::vector<char> shifted(_cells.size(), 0);
    for (int r = 0; r < _size; r++) {
        for (int c = 0; c < _size; c++) {
            const int target = ((c + amount) % _size + _size) % _size;
            shifted[r * _size + target] = _cells[r * _size + c];
        }
    }
    _cells = std::move(shifted);
}

void Sequencer::flipHorizontal() {
    std::lock_guard<std::mutex> lock(_mutex);
    for (int r = 0; r < _size; r++) std::reverse(_cells.begin() + r * _size, _cells.begin() + (r + 1) * _size);
}

void Sequencer::flipVertical() {
    std::lock_guard<std::mutex> lock(_mutex);
    for (int r = 0; r < _size / 2; r++) {
        std::swap_ranges(_cells.begin() + r * _size, _cells.begin() + (r + 1) * _size,
                         _cells.begin() + (_size - 1 - r) * _size);
    }
}

void Sequencer::setCells(int size, const std::vector<char>& cells) {
    if (size < kMinSize || size > kMaxSize || cells.size() != static_cast<size_t>(size) * size) {
        throw std::invalid_argument("setCells: size and cell count do not match");
    }
    if (size != gridSize()) resize(size);
    std::lock_guard<std::mutex> lock(_mutex);
    _cells = cells;
}

int Sequencer::litCount() const {
    std::lock_guard<std::mutex> lock(_mutex);
    return static_cast<int>(std::count(_cells.begin(), _cells.end(), 1));
}

void Sequencer::setScale(int scaleId) {
    std::lock_guard<std::mutex> lock(_mutex);
    _scale = clampInt(scaleId, 0, Scale::Count - 1);
    rebuildVoicesLocked();
}

void Sequencer::setBpm(int bpm) {
    std::lock_guard<std::mutex> lock(_mutex);
    _bpm = clampInt(bpm, kMinBpm, kMaxBpm);
    recomputeTimingLocked();
}

void Sequencer::setInstrument(int id) {
    std::lock_guard<std::mutex> lock(_mutex);
    _instrument = clampInt(id, 0, 2);
}

void Sequencer::setSustain(int id) {
    std::lock_guard<std::mutex> lock(_mutex);
    _sustain = clampInt(id, 0, 2);
}

void Sequencer::setSwing(int id) {
    std::lock_guard<std::mutex> lock(_mutex);
    _swing = clampInt(id, 0, 3);
}

void Sequencer::setTranspose(int semitones) {
    std::lock_guard<std::mutex> lock(_mutex);
    _transpose = clampInt(semitones, -12, 12);
    rebuildVoicesLocked();
}

void Sequencer::setVolume(float volume01) {
    _volume.store(std::max(0.0f, std::min(1.0f, volume01)));
}

int Sequencer::scale() const { std::lock_guard<std::mutex> l(_mutex); return _scale; }
int Sequencer::bpm() const { std::lock_guard<std::mutex> l(_mutex); return _bpm; }
int Sequencer::instrument() const { std::lock_guard<std::mutex> l(_mutex); return _instrument; }
int Sequencer::sustain() const { std::lock_guard<std::mutex> l(_mutex); return _sustain; }
int Sequencer::swing() const { std::lock_guard<std::mutex> l(_mutex); return _swing; }
int Sequencer::transpose() const { std::lock_guard<std::mutex> l(_mutex); return _transpose; }
int Sequencer::stepLengthForColumn(int column) const { std::lock_guard<std::mutex> l(_mutex); return stepLengthLocked(column); }
int Sequencer::midiNoteForRow(int row) const { std::lock_guard<std::mutex> l(_mutex); return Scale::midiNoteForRow(_scale, row) + _transpose; }
int Sequencer::samplesPerStep() const { std::lock_guard<std::mutex> l(_mutex); return _samplesPerStep; }

void Sequencer::rewind() {
    std::lock_guard<std::mutex> lock(_mutex);
    _column = 0;
    _samplesUntilNext = 0;
    _visibleColumn.store(0);
    for (StringVoice& voice : _voices) voice.silence();
}

double Sequencer::nextSampleLocked() {
    if (_samplesUntilNext <= 0) {
        // Time for a new step: pluck every lit string in the current column.
        for (int row = 0; row < _size; row++) {
            if (_cells[row * _size + _column]) _voices[row].pluck(excitationLocked(), kPluckAmplitude);
        }
        _visibleColumn.store(_column);
        _samplesUntilNext = stepLengthLocked(_column);
        _column = (_column + 1) % _size;
    }
    _samplesUntilNext--;

    const double decay = decayLocked();
    double mix = 0.0;
    for (StringVoice& voice : _voices) mix += voice.nextSample(decay);
    return mix;
}

double Sequencer::nextSample() {
    std::lock_guard<std::mutex> lock(_mutex);
    return nextSampleLocked();
}

void Sequencer::render(int16_t* out, int frames, int channels) {
    std::lock_guard<std::mutex> lock(_mutex);
    const double gain = kOutputGain * _volume.load();
    for (int i = 0; i < frames; i++) {
        // tanh gives a soft limiter so busy patterns never clip harshly.
        const double shaped = std::tanh(nextSampleLocked() * gain);
        const int16_t value = static_cast<int16_t>(shaped * 32000.0);
        for (int ch = 0; ch < channels; ch++) out[i * channels + ch] = value;
    }
}

PatternData Sequencer::snapshot() const {
    std::lock_guard<std::mutex> lock(_mutex);
    PatternData p;
    p.size = _size;
    p.cells = _cells;
    p.scale = _scale;
    p.bpm = _bpm;
    p.instrument = _instrument;
    p.sustain = _sustain;
    p.swing = _swing;
    p.transpose = _transpose;
    return p;
}

void Sequencer::apply(const PatternData& p) {
    std::lock_guard<std::mutex> lock(_mutex);
    _size = p.size;
    _cells = p.cells;
    _scale = p.scale;
    _bpm = p.bpm;
    _instrument = p.instrument;
    _sustain = p.sustain;
    _swing = p.swing;
    _transpose = p.transpose;
    rebuildVoicesLocked();
    _samplesUntilNext = 0;
    recomputeTimingLocked();
    _column = 0;
    _visibleColumn.store(0);
}
