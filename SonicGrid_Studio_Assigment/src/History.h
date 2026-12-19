// History - undo / redo for grid edits.
//
// Before every change the window pushes the grid as it was; undo() swaps the
// current grid for the last pushed one and remembers the current grid so redo()
// can bring it back. Pushing a new edit clears the redo list, as in any editor.
#pragma once
#include <cstddef>
#include <vector>

class History {
public:
    struct Frame {
        int size = 0;
        std::vector<char> cells;
    };

    explicit History(size_t limit = 100) : _limit(limit) {}

    void push(const Frame& before);
    bool canUndo() const { return !_undo.empty(); }
    bool canRedo() const { return !_redo.empty(); }
    bool undo(const Frame& current, Frame& restored);
    bool redo(const Frame& current, Frame& restored);
    void clear();

private:
    size_t _limit;
    std::vector<Frame> _undo;
    std::vector<Frame> _redo;
};
