#include "Scale.h"
#include <cmath>

namespace Scale {

static const int kTopMidiNote = 84;   // C6: the note played by the top row

const char* name(int id) {
    static const char* names[Count] = {
        "Major Pentatonic", "Minor Pentatonic", "Major", "Natural Minor", "Blues", "Chromatic"};
    return (id >= 0 && id < Count) ? names[id] : "Unknown";
}

const std::vector<int>& intervals(int id) {
    static const std::vector<int> all[Count] = {
        {0, 2, 4, 7, 9},
        {0, 3, 5, 7, 10},
        {0, 2, 4, 5, 7, 9, 11},
        {0, 2, 3, 5, 7, 8, 10},
        {0, 3, 5, 6, 7, 10},
        {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}};
    return all[(id >= 0 && id < Count) ? id : 0];
}

int midiNoteForRow(int scaleId, int row) {
    const std::vector<int>& I = intervals(scaleId);
    const int len = static_cast<int>(I.size());
    const int octave = row / len;
    const int index = row % len;
    // Going down from the top note: index 0 is the root itself, otherwise the
    // note that sits (12 - I[len - index]) semitones below it.
    const int drop = (index == 0) ? 0 : 12 - I[len - index];
    return kTopMidiNote - 12 * octave - drop;
}

double frequencyForMidi(int midiNote) {
    return 440.0 * std::pow(2.0, (midiNote - 69) / 12.0);
}

std::string noteName(int midiNote) {
    static const char* names[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    const int octave = midiNote / 12 - 1;
    return std::string(names[((midiNote % 12) + 12) % 12]) + std::to_string(octave);
}

double frequencyForRow(int scaleId, int row) {
    return frequencyForMidi(midiNoteForRow(scaleId, row));
}

}  // namespace Scale
