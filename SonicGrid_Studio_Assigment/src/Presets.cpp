#include "Presets.h"
#include "Sequencer.h"

namespace Presets {

const char* name(int id) {
    static const char* names[Count] = {"Diagonal Rise", "Diagonal Fall", "Checkerboard", "Zigzag", "Frame"};
    return (id >= 0 && id < Count) ? names[id] : "Unknown";
}

std::vector<char> build(int id, int n) {
    std::vector<char> cells(static_cast<size_t>(n) * n, 0);
    auto set = [&](int r, int c) {
        if (r >= 0 && r < n && c >= 0 && c < n) cells[r * n + c] = 1;
    };
    for (int c = 0; c < n; c++) {
        switch (id) {
        case DiagonalRise: set(n - 1 - c, c); break;         // melody climbing left to right
        case DiagonalFall: set(c, c); break;                  // melody falling left to right
        case Checkerboard:
            for (int r = 0; r < n; r++) if ((r + c) % 2 == 0) set(r, c);
            break;
        case Zigzag: {                                         // triangle wave, period 8 columns
            const int t = c % 8;
            const int height = (t <= 4) ? t : 8 - t;
            set(n / 2 - height, c);
            break;
        }
        case Frame:
            for (int r = 0; r < n; r++) {
                if (r == 0 || r == n - 1 || c == 0 || c == n - 1) set(r, c);
            }
            break;
        }
    }
    return cells;
}

void apply(Sequencer& sequencer, int id) {
    sequencer.setCells(sequencer.gridSize(), build(id, sequencer.gridSize()));
}

}  // namespace Presets
