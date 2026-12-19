#include "Theme.h"

const std::vector<Theme>& Theme::all() {
    static const std::vector<Theme> themes = {
        {"Aurora Glass", QColor("#0E1A1F"), QColor("#16282F"), QColor("#1B3A44"),
         QColor("#5CF2C0"), QColor("#FFD166"), QColor("#CFEDEA"), QColor("#5CF2C0")},
        {"Neon Dusk", QColor("#150B2E"), QColor("#231247"), QColor("#2E1B57"),
         QColor("#FF4FD8"), QColor("#35F0FF"), QColor("#D9CCFF"), QColor("#FF4FD8")},
        {"Paper Light", QColor("#F3EFE6"), QColor("#E4DED0"), QColor("#D3CBB9"),
         QColor("#E4572E"), QColor("#2E4057"), QColor("#2B2B2B"), QColor("#E4572E")},
    };
    return themes;
}

QString Theme::styleSheet() const {
    const QString bg = background.name(), pn = panel.name(), fg = text.name(), ac = accent.name(),
                  off = tileOff.name();
    return QString(
        "QMainWindow, QDialog, QMessageBox { background: %1; color: %3; }"
        "QWidget#controlBar { background: %2; border-top: 1px solid %5; }"
        "QLabel { color: %3; }"
        "QMenuBar { background: %2; color: %3; }"
        "QMenuBar::item:selected { background: %4; color: %1; }"
        "QMenu { background: %2; color: %3; border: 1px solid %5; }"
        "QMenu::item:selected { background: %4; color: %1; }"
        "QMenu::separator { height: 1px; background: %5; margin: 4px 8px; }"
        "QStatusBar { background: %2; color: %3; }"
        "QPushButton { background: %5; color: %3; border: none; border-radius: 6px; padding: 7px 18px; font-weight: bold; }"
        "QPushButton:hover { background: %4; color: %1; }"
        "QSlider::groove:horizontal { height: 6px; background: %5; border-radius: 3px; }"
        "QSlider::sub-page:horizontal { background: %4; border-radius: 3px; }"
        "QSlider::handle:horizontal { background: %3; width: 16px; margin: -6px 0; border-radius: 8px; }"
        "QPlainTextEdit { background: %1; color: %3; }")
        .arg(bg, pn, fg, ac, off);
}
