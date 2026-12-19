// GridWidget - draws the lights and turns mouse input into pattern edits.
#pragma once
#include "Theme.h"
#include <QWidget>

class Sequencer;

class GridWidget : public QWidget {
    Q_OBJECT
public:
    explicit GridWidget(Sequencer& sequencer, QWidget* parent = nullptr);

    void setTheme(const Theme& theme);
    void setPlaying(bool playing);
    void setShowNoteNames(bool show);

    QSize sizeHint() const override { return QSize(640, 640); }
    QSize minimumSizeHint() const override { return QSize(320, 320); }

signals:
    void aboutToEdit();      // emitted once, right before a click or drag starts changing lights
    void patternEdited();

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    QRectF gridRect() const;
    bool cellAt(const QPoint& pos, int& row, int& col) const;

    Sequencer& _sequencer;
    Theme _theme;
    bool _playing = false;
    bool _dragging = false;
    bool _dragValue = false;
    bool _showNoteNames = false;
};
