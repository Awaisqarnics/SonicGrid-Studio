// Scale - the musical scales the grid can play, and how a grid row maps to a pitch.
#pragma once
#include <string>
#include <vector>

namespace Scale {

enum Id { MajorPentatonic = 0, MinorPentatonic, Major, NaturalMinor, Blues, Chromatic, Count };

const char* name(int id);
const std::vector<int>& intervals(int id);   // semitone offsets within one octave, ascending

// Row 0 is the highest note; each row further down steps one scale degree lower.
// The pitch of a row does not depend on the grid size, so resizing keeps notes stable.
int midiNoteForRow(int scaleId, int row);
double frequencyForRow(int scaleId, int row);
double frequencyForMidi(int midiNote);
std::string noteName(int midiNote);   // e.g. 60 -> "C4", 61 -> "C#4"

}  // namespace Scale
