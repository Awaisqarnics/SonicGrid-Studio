#include "History.h"

void History::push(const Frame& before) {
    _undo.push_back(before);
    if (_undo.size() > _limit) _undo.erase(_undo.begin());   // forget the oldest edit
    _redo.clear();
}

bool History::undo(const Frame& current, Frame& restored) {
    if (_undo.empty()) return false;
    restored = _undo.back();
    _undo.pop_back();
    _redo.push_back(current);
    return true;
}

bool History::redo(const Frame& current, Frame& restored) {
    if (_redo.empty()) return false;
    restored = _redo.back();
    _redo.pop_back();
    _undo.push_back(current);
    return true;
}

void History::clear() {
    _undo.clear();
    _redo.clear();
}
