// MainWindow - menus, transport controls and status bar around the grid.
#pragma once
#include "History.h"
#include "Sequencer.h"
#include "Theme.h"
#include <QMainWindow>
#include <functional>
#include <memory>

class AudioEngine;
class GridWidget;
class QAction;
class QActionGroup;
class QLabel;
class QMenu;
class QPushButton;
class QSlider;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

    GridWidget* gridWidget() const { return _grid; }

private slots:
    void togglePlayPause();
    void stopPlayback();
    void newPattern();
    void openPattern();
    void savePattern();
    void exportWav();
    void undo();
    void redo();
    void showControls();
    void showAssignmentAnswers();
    void showSelfTests();
    void showAbout();

private:
    void buildMenus();
    void buildControlBar();
    void applyTheme(int index);
    void setGridSize(int size);
    void setBpm(int bpm);
    void changeTranspose(int deltaSemitones);
    void editGrid(const QString& message, const std::function<void()>& change);
    void recordHistory();
    void restoreFrame(const History::Frame& frame, const QString& message);
    void syncUiFromSequencer();
    void updateStatus(const QString& extra = QString());
    QAction* addChoice(QMenu* menu, QActionGroup* group, const QString& text, int value,
                       std::function<void(int)> onChosen);

    Sequencer _sequencer;
    History _history;
    std::unique_ptr<AudioEngine> _audio;
    GridWidget* _grid = nullptr;
    QPushButton* _playButton = nullptr;
    QSlider* _tempoSlider = nullptr;
    QSlider* _volumeSlider = nullptr;
    QLabel* _tempoLabel = nullptr;
    QLabel* _volumeLabel = nullptr;
    QAction* _undoAction = nullptr;
    QAction* _redoAction = nullptr;
    QActionGroup* _instrumentGroup = nullptr;
    QActionGroup* _scaleGroup = nullptr;
    QActionGroup* _sustainGroup = nullptr;
    QActionGroup* _sizeGroup = nullptr;
    QActionGroup* _swingGroup = nullptr;
    QActionGroup* _themeGroup = nullptr;
    int _themeIndex = 0;
    QString _currentFile;
};
