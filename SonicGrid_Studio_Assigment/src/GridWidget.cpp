#include "GridWidget.h"
#include "Scale.h"
#include "Sequencer.h"
#include <QMouseEvent>
#include <QPainter>
#include <QTimer>
#include <algorithm>

GridWidget::GridWidget(Sequencer& sequencer, QWidget* parent)
    : QWidget(parent), _sequencer(sequencer), _theme(Theme::all().front()) {
    setMinimumSize(minimumSizeHint());
    // Repaint ~33 times a second so the playhead glides across the grid.
    QTimer* refresh = new QTimer(this);
    connect(refresh, &QTimer::timeout, this, [this] { if (_playing) update(); });
    refresh->start(30);
}

void GridWidget::setTheme(const Theme& theme) {
    _theme = theme;
    update();
}

void GridWidget::setPlaying(bool playing) {
    _playing = playing;
    update();
}

void GridWidget::setShowNoteNames(bool show) {
    _showNoteNames = show;
    update();
}

QRectF GridWidget::gridRect() const {
    const double margin = 18.0;
    const double labelStrip = _showNoteNames ? 40.0 : 0.0;   // room for the note names on the left
    const double availableW = width() - 2 * margin - labelStrip;
    const double side = std::max(0.0, std::min(availableW, height() - 2 * margin));
    return QRectF(margin + labelStrip + (availableW - side) / 2.0, (height() - side) / 2.0, side, side);
}

bool GridWidget::cellAt(const QPoint& pos, int& row, int& col) const {
    const QRectF area = gridRect();
    if (!area.contains(pos)) return false;
    const int n = _sequencer.gridSize();
    const double cell = area.width() / n;
    col = static_cast<int>((pos.x() - area.left()) / cell);
    row = static_cast<int>((pos.y() - area.top()) / cell);
    return row >= 0 && col >= 0 && row < n && col < n;
}

void GridWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), _theme.background);

    const QRectF area = gridRect();
    const int n = _sequencer.gridSize();
    const std::vector<char> cells = _sequencer.cells();
    const int playCol = _playing ? _sequencer.currentColumn() : -1;
    const double cell = area.width() / n;
    const double gap = std::max(1.5, cell * 0.10);
    const double radius = cell * 0.22;

    // Soft band behind the active column.
    if (playCol >= 0) {
        QColor band = _theme.playhead;
        band.setAlpha(40);
        p.setPen(Qt::NoPen);
        p.setBrush(band);
        p.drawRoundedRect(QRectF(area.left() + playCol * cell, area.top(), cell, area.height()), radius, radius);
    }

    p.setPen(Qt::NoPen);
    for (int r = 0; r < n; r++) {
        for (int c = 0; c < n; c++) {
            QColor color = cells[r * n + c] ? _theme.tileOn : _theme.tileOff;
            if (c == playCol) color = color.lighter(cells[r * n + c] ? 125 : 115);
            p.setBrush(color);
            p.drawRoundedRect(QRectF(area.left() + c * cell + gap, area.top() + r * cell + gap,
                                     cell - 2 * gap, cell - 2 * gap), radius, radius);
        }
    }

    if (_showNoteNames && cell >= 16) {
        QFont font = p.font();
        font.setPixelSize(static_cast<int>(std::min(13.0, cell * 0.5)));
        p.setFont(font);
        p.setPen(_theme.text);
        for (int r = 0; r < n; r++) {
            const QString label = QString::fromStdString(Scale::noteName(_sequencer.midiNoteForRow(r)));
            p.drawText(QRectF(area.left() - 40.0, area.top() + r * cell, 34.0, cell),
                       Qt::AlignRight | Qt::AlignVCenter, label);
        }
    }

    if (playCol >= 0) {
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(_theme.playhead, 2.0));
        p.drawRoundedRect(QRectF(area.left() + playCol * cell + 1, area.top() + 1,
                                 cell - 2, area.height() - 2), radius, radius);
    }
}

void GridWidget::mousePressEvent(QMouseEvent* event) {
    int row, col;
    if (event->button() != Qt::LeftButton || !cellAt(event->pos(), row, col)) return;
    emit aboutToEdit();   // lets the window save an undo step first
    // The press toggles the light; the drag then paints with the state it chose.
    _dragValue = _sequencer.pressCell(row, col) == 1;
    _dragging = true;
    update();
    emit patternEdited();
}

void GridWidget::mouseMoveEvent(QMouseEvent* event) {
    int row, col;
    if (!_dragging || !cellAt(event->pos(), row, col)) return;
    _sequencer.dragCell(row, col, _dragValue);
    update();
    emit patternEdited();
}

void GridWidget::mouseReleaseEvent(QMouseEvent*) {
    _dragging = false;
}
