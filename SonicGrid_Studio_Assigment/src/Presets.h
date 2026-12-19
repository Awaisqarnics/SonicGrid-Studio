// Presets - ready-made patterns for the Edit > Patterns menu.
#pragma once
#include <vector>

class Sequencer;

namespace Presets {
enum Id { DiagonalRise = 0, DiagonalFall, Checkerboard, Zigzag, Frame, Count };

const char* name(int id);
// Builds the preset for a grid of the given size (row-major, 0 or 1).
std::vector<char> build(int id, int size);
void apply(Sequencer& sequencer, int id);
}
