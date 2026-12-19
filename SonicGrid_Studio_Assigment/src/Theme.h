// Theme - the color schemes available from the View menu.
#pragma once
#include <QColor>
#include <QString>
#include <vector>

struct Theme {
    QString name;
    QColor background;
    QColor panel;
    QColor tileOff;
    QColor tileOn;
    QColor playhead;
    QColor text;
    QColor accent;

    static const std::vector<Theme>& all();
    QString styleSheet() const;   // Qt stylesheet for the whole window
};
