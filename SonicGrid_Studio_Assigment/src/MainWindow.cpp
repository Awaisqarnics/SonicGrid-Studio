#include "MainWindow.h"
#include "AudioEngine.h"
#include "AssignmentQA.h"
#include "GridWidget.h"
#include "Presets.h"
#include "Scale.h"
#include "SelfTest.h"
#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSlider>
#include <QStatusBar>
#include <QTextStream>
#include <QVBoxLayout>
#include <QDateTime>
#include <QDialog>
#include <QInputDialog>
#include <QPlainTextEdit>
#include <QFontDatabase>
#include <functional>
#include <sstream>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent), _sequencer(16) {
    setWindowTitle("SonicGrid Studio 2.0");
    _audio = std::make_unique<AudioEngine>(_sequencer);

    _grid = new GridWidget(_sequencer, this);
    QWidget* central = new QWidget(this);
    QVBoxLayout* layout = new QVBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(_grid, 1);
    setCentralWidget(central);

    buildControlBar();
    layout->addWidget(findChild<QWidget*>("controlBar"));
    buildMenus();

    connect(_grid, &GridWidget::aboutToEdit, this, [this] { recordHistory(); });
    connect(_grid, &GridWidget::patternEdited, this, [this] { updateStatus(); });
    applyTheme(0);
    syncUiFromSequencer();
    resize(760, 860);
}

MainWindow::~MainWindow() = default;

QAction* MainWindow::addChoice(QMenu* menu, QActionGroup* group, const QString& text, int value,
                               std::function<void(int)> onChosen) {
    QAction* action = menu->addAction(text);
    action->setCheckable(true);
    action->setData(value);
    group->addAction(action);
    connect(action, &QAction::triggered, this, [onChosen, value] { onChosen(value); });
    return action;
}

void MainWindow::buildControlBar() {
    QWidget* bar = new QWidget(this);
    bar->setObjectName("controlBar");
    QHBoxLayout* row = new QHBoxLayout(bar);
    row->setContentsMargins(16, 10, 16, 10);
    row->setSpacing(12);

    _playButton = new QPushButton("Play", bar);
    _playButton->setFocusPolicy(Qt::NoFocus);
    connect(_playButton, &QPushButton::clicked, this, &MainWindow::togglePlayPause);
    QPushButton* stop = new QPushButton("Stop", bar);
    stop->setFocusPolicy(Qt::NoFocus);
    connect(stop, &QPushButton::clicked, this, &MainWindow::stopPlayback);

    _tempoLabel = new QLabel(bar);
    _tempoSlider = new QSlider(Qt::Horizontal, bar);
    _tempoSlider->setRange(Sequencer::kMinBpm, Sequencer::kMaxBpm);
    _tempoSlider->setFocusPolicy(Qt::NoFocus);
    connect(_tempoSlider, &QSlider::valueChanged, this, [this](int bpm) { setBpm(bpm); });

    _volumeLabel = new QLabel(bar);
    _volumeSlider = new QSlider(Qt::Horizontal, bar);
    _volumeSlider->setRange(0, 100);
    _volumeSlider->setValue(80);
    _volumeSlider->setFocusPolicy(Qt::NoFocus);
    connect(_volumeSlider, &QSlider::valueChanged, this, [this](int v) {
        _sequencer.setVolume(v / 100.0f);
        _volumeLabel->setText(QString("Volume %1%").arg(v));
    });
    _volumeLabel->setText("Volume 80%");

    row->addWidget(_playButton);
    row->addWidget(stop);
    row->addSpacing(12);
    row->addWidget(_tempoLabel);
    row->addWidget(_tempoSlider, 1);
    row->addSpacing(12);
    row->addWidget(_volumeLabel);
    row->addWidget(_volumeSlider, 1);
}

void MainWindow::buildMenus() {
    // ------------------------------------------------------------------ File
    QMenu* file = menuBar()->addMenu("&File");
    QAction* newAct = file->addAction("&New Pattern", QKeySequence::New, this, &MainWindow::newPattern);
    file->addAction("&Open Pattern...", QKeySequence::Open, this, &MainWindow::openPattern);
    file->addAction("&Save Pattern...", QKeySequence::Save, this, &MainWindow::savePattern);
    file->addSeparator();
    file->addAction("&Export as WAV...", this, &MainWindow::exportWav);
    file->addSeparator();
    file->addAction("E&xit", QKeySequence::Quit, qApp, &QApplication::quit);
    Q_UNUSED(newAct);

    // ------------------------------------------------------------------ Edit
    QMenu* edit = menuBar()->addMenu("&Edit");
    _undoAction = edit->addAction("&Undo", QKeySequence::Undo, this, &MainWindow::undo);
    _redoAction = edit->addAction("&Redo", QKeySequence::Redo, this, &MainWindow::redo);
    edit->addSeparator();
    edit->addAction("&Clear Grid", QKeySequence(Qt::Key_Delete), this, [this] {
        editGrid("Grid cleared", [this] { _sequencer.clear(); }); });
    edit->addAction("&Randomize", QKeySequence("Ctrl+R"), this, [this] {
        editGrid("Random pattern", [this] {
            _sequencer.randomize(static_cast<unsigned>(QDateTime::currentMSecsSinceEpoch())); }); });
    edit->addAction("&Invert Lights", QKeySequence("Ctrl+I"), this, [this] {
        editGrid("Lights inverted", [this] { _sequencer.invert(); }); });
    edit->addSeparator();
    edit->addAction("Shift &Left", QKeySequence("Ctrl+Left"), this, [this] {
        editGrid("Pattern shifted left", [this] { _sequencer.shiftColumns(-1); }); });
    edit->addAction("Shift &Right", QKeySequence("Ctrl+Right"), this, [this] {
        editGrid("Pattern shifted right", [this] { _sequencer.shiftColumns(+1); }); });
    edit->addAction("Flip &Horizontal (reverse in time)", this, [this] {
        editGrid("Pattern reversed in time", [this] { _sequencer.flipHorizontal(); }); });
    edit->addAction("Flip &Vertical (upside-down melody)", this, [this] {
        editGrid("Pattern flipped upside down", [this] { _sequencer.flipVertical(); }); });
    edit->addSeparator();
    QMenu* patterns = edit->addMenu("&Patterns");
    for (int i = 0; i < Presets::Count; i++) {
        patterns->addAction(Presets::name(i), this, [this, i] {
            editGrid(QString("Pattern: %1").arg(Presets::name(i)),
                     [this, i] { Presets::apply(_sequencer, i); });
        });
    }

    // -------------------------------------------------------------- Playback
    QMenu* playback = menuBar()->addMenu("&Playback");
    playback->addAction("&Play / Pause", QKeySequence(Qt::Key_Space), this, &MainWindow::togglePlayPause);
    playback->addAction("&Stop", QKeySequence(Qt::Key_Escape), this, &MainWindow::stopPlayback);
    playback->addSeparator();
    QMenu* tempo = playback->addMenu("&Tempo");
    const struct { const char* label; int bpm; } presets[] = {
        {"Slow (80 BPM)", 80}, {"Medium (120 BPM)", 120}, {"Fast (160 BPM)", 160}, {"Turbo (200 BPM)", 200}};
    for (const auto& preset : presets) {
        const int bpm = preset.bpm;
        tempo->addAction(preset.label, this, [this, bpm] { _tempoSlider->setValue(bpm); });
    }
    QMenu* swing = playback->addMenu("S&wing");
    _swingGroup = new QActionGroup(this);
    const char* swings[] = {"Straight", "Light", "Medium", "Heavy"};
    for (int i = 0; i < 4; i++) {
        addChoice(swing, _swingGroup, swings[i], i, [this](int v) { _sequencer.setSwing(v); updateStatus(); });
    }

    // ----------------------------------------------------------------- Sound
    QMenu* sound = menuBar()->addMenu("&Sound");

    QMenu* instrument = sound->addMenu("&Instrument");
    _instrumentGroup = new QActionGroup(this);
    const char* instruments[] = {"Plucked String", "Soft Harp", "Noisy Guitar"};
    for (int i = 0; i < 3; i++) {
        addChoice(instrument, _instrumentGroup, instruments[i], i, [this](int v) {
            _sequencer.setInstrument(v); updateStatus(); });
    }

    QMenu* scale = sound->addMenu("&Scale");
    _scaleGroup = new QActionGroup(this);
    for (int i = 0; i < Scale::Count; i++) {
        addChoice(scale, _scaleGroup, Scale::name(i), i, [this](int v) {
            _sequencer.setScale(v); updateStatus(); });
    }

    QMenu* sustain = sound->addMenu("S&ustain");
    _sustainGroup = new QActionGroup(this);
    const char* sustains[] = {"Short", "Medium", "Long"};
    for (int i = 0; i < 3; i++) {
        addChoice(sustain, _sustainGroup, sustains[i], i, [this](int v) {
            _sequencer.setSustain(v); updateStatus(); });
    }

    QMenu* transpose = sound->addMenu("&Transpose");
    transpose->addAction("Up one semitone", QKeySequence("Ctrl+Up"), this, [this] { changeTranspose(+1); });
    transpose->addAction("Down one semitone", QKeySequence("Ctrl+Down"), this, [this] { changeTranspose(-1); });
    transpose->addAction("Up an octave", this, [this] { changeTranspose(+12); });
    transpose->addAction("Down an octave", this, [this] { changeTranspose(-12); });
    transpose->addAction("Reset to original pitch", this, [this] { changeTranspose(-1000); });

    QMenu* size = sound->addMenu("&Grid Size");
    _sizeGroup = new QActionGroup(this);
    for (int n : {8, 12, 16, 20, 24}) {
        addChoice(size, _sizeGroup, QString("%1 x %1").arg(n), n, [this](int v) { setGridSize(v); });
    }

    // ------------------------------------------------------------------ View
    QMenu* view = menuBar()->addMenu("&View");
    QAction* noteNames = view->addAction("Show &Note Names");
    noteNames->setCheckable(true);
    noteNames->setShortcut(QKeySequence("N"));
    connect(noteNames, &QAction::toggled, this, [this](bool on) { _grid->setShowNoteNames(on); });
    view->addSeparator();
    QMenu* themes = view->addMenu("&Theme");
    _themeGroup = new QActionGroup(this);
    for (size_t i = 0; i < Theme::all().size(); i++) {
        addChoice(themes, _themeGroup, Theme::all()[i].name, static_cast<int>(i),
                  [this](int v) { applyTheme(v); });
    }

    // ------------------------------------------------------------------ Help
    QMenu* help = menuBar()->addMenu("&Help");
    help->addAction("&Controls", QKeySequence::HelpContents, this, &MainWindow::showControls);
    help->addAction("&Assignment Questions and Answers", this, &MainWindow::showAssignmentAnswers);
    help->addAction("Run &Self-Tests", this, &MainWindow::showSelfTests);
    help->addSeparator();
    help->addAction("&About SonicGrid", this, &MainWindow::showAbout);
}

void MainWindow::applyTheme(int index) {
    _themeIndex = index;
    const Theme& theme = Theme::all()[index];
    qApp->setStyleSheet(theme.styleSheet());
    _grid->setTheme(theme);
    for (QAction* action : _themeGroup->actions()) action->setChecked(action->data().toInt() == index);
}

void MainWindow::syncUiFromSequencer() {
    auto check = [](QActionGroup* group, int value) {
        for (QAction* action : group->actions()) action->setChecked(action->data().toInt() == value);
    };
    check(_instrumentGroup, _sequencer.instrument());
    check(_scaleGroup, _sequencer.scale());
    check(_sustainGroup, _sequencer.sustain());
    check(_sizeGroup, _sequencer.gridSize());
    check(_swingGroup, _sequencer.swing());
    check(_themeGroup, _themeIndex);

    _tempoSlider->blockSignals(true);
    _tempoSlider->setValue(_sequencer.bpm());
    _tempoSlider->blockSignals(false);
    _tempoLabel->setText(QString("Tempo %1 BPM").arg(_sequencer.bpm()));
    _grid->update();
    updateStatus();
}

void MainWindow::updateStatus(const QString& extra) {
    QString text = QString("%1  •  %2 BPM  •  %3  •  %4 x %4  •  %5 lights on")
                       .arg(_audio->isPlaying() ? "Playing" : "Stopped")
                       .arg(_sequencer.bpm())
                       .arg(Scale::name(_sequencer.scale()))
                       .arg(_sequencer.gridSize())
                       .arg(_sequencer.litCount());
    if (_sequencer.transpose() != 0) {
        text += QString("  •  Transpose %1%2").arg(_sequencer.transpose() > 0 ? "+" : "").arg(_sequencer.transpose());
    }
    if (_sequencer.swing() != 0) text += "  •  Swing on";
    if (_undoAction) {
        _undoAction->setEnabled(_history.canUndo());
        _redoAction->setEnabled(_history.canRedo());
    }
    if (!_audio->available()) text += "  •  No audio output device found";
    if (!extra.isEmpty()) text = extra + "  —  " + text;
    statusBar()->showMessage(text);
}

void MainWindow::setBpm(int bpm) {
    _sequencer.setBpm(bpm);
    _tempoLabel->setText(QString("Tempo %1 BPM").arg(bpm));
    updateStatus();
}

void MainWindow::setGridSize(int size) {
    recordHistory();
    _sequencer.resize(size);
    syncUiFromSequencer();
    updateStatus("Grid resized");
}

void MainWindow::changeTranspose(int deltaSemitones) {
    // A very large negative delta means "reset".
    const int target = (deltaSemitones <= -100) ? 0 : _sequencer.transpose() + deltaSemitones;
    _sequencer.setTranspose(target);
    _grid->update();
    updateStatus("Transposed");
}

// ------------------------------------------------------------------ undo / redo

void MainWindow::recordHistory() {
    _history.push({_sequencer.gridSize(), _sequencer.cells()});
    updateStatus();
}

void MainWindow::editGrid(const QString& message, const std::function<void()>& change) {
    recordHistory();
    change();
    _grid->update();
    updateStatus(message);
}

void MainWindow::restoreFrame(const History::Frame& frame, const QString& message) {
    _sequencer.setCells(frame.size, frame.cells);
    syncUiFromSequencer();
    updateStatus(message);
}

void MainWindow::undo() {
    History::Frame previous;
    if (_history.undo({_sequencer.gridSize(), _sequencer.cells()}, previous)) restoreFrame(previous, "Undo");
    else updateStatus("Nothing to undo");
}

void MainWindow::redo() {
    History::Frame next;
    if (_history.redo({_sequencer.gridSize(), _sequencer.cells()}, next)) restoreFrame(next, "Redo");
    else updateStatus("Nothing to redo");
}

void MainWindow::togglePlayPause() {
    if (_audio->isPlaying()) {
        _audio->pause();
        _playButton->setText("Play");
    } else {
        _audio->play();
        _playButton->setText("Pause");
    }
    _grid->setPlaying(_audio->isPlaying());
    updateStatus();
}

void MainWindow::stopPlayback() {
    _audio->stop();
    _playButton->setText("Play");
    _grid->setPlaying(false);
    updateStatus();
}

void MainWindow::newPattern() {
    stopPlayback();
    editGrid("New pattern", [this] { _sequencer.clear(); });
    _currentFile.clear();
}

void MainWindow::savePattern() {
    const QString path = QFileDialog::getSaveFileName(this, "Save Pattern", _currentFile,
                                                      "SonicGrid patterns (*.sgp)");
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Save failed", "Could not write to " + path);
        return;
    }
    file.write(patternToText(_sequencer.snapshot()).c_str());
    _currentFile = path;
    updateStatus("Saved " + path);
}

void MainWindow::openPattern() {
    const QString path = QFileDialog::getOpenFileName(this, "Open Pattern", _currentFile,
                                                      "SonicGrid patterns (*.sgp)");
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Open failed", "Could not read " + path);
        return;
    }
    PatternData pattern;
    std::string error;
    if (!patternFromText(file.readAll().toStdString(), pattern, &error)) {
        QMessageBox::warning(this, "Open failed", QString::fromStdString(error));
        return;
    }
    stopPlayback();
    _sequencer.apply(pattern);
    _history.clear();            // old undo steps belong to the previous pattern
    _currentFile = path;
    syncUiFromSequencer();
    updateStatus("Opened " + path);
}

void MainWindow::exportWav() {
    const QString path = QFileDialog::getSaveFileName(this, "Export WAV", QString(), "WAV audio (*.wav)");
    if (path.isEmpty()) return;

    // Render offline from a snapshot so the live pattern is untouched.
    const PatternData pattern = _sequencer.snapshot();
    Sequencer offline(pattern.size);
    offline.apply(pattern);
    offline.setVolume(_sequencer.volume());
    bool accepted = false;
    const int loops = QInputDialog::getInt(this, "Export WAV", "How many times should the pattern loop?",
                                           2, 1, 16, 1, &accepted);
    if (!accepted) return;
    // Add up the exact length of every step (swing makes steps unequal), plus one second of ring-out.
    int frames = Sequencer::kSampleRate;
    for (int loop = 0; loop < loops; loop++) {
        for (int col = 0; col < pattern.size; col++) frames += offline.stepLengthForColumn(col);
    }
    std::vector<int16_t> samples(static_cast<size_t>(frames));
    offline.render(samples.data(), frames, 1);

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, "Export failed", "Could not write to " + path);
        return;
    }
    auto put32 = [&](quint32 v) { file.write(reinterpret_cast<const char*>(&v), 4); };
    auto put16 = [&](quint16 v) { file.write(reinterpret_cast<const char*>(&v), 2); };
    const quint32 dataBytes = static_cast<quint32>(samples.size() * 2);
    file.write("RIFF"); put32(36 + dataBytes); file.write("WAVEfmt "); put32(16);
    put16(1); put16(1); put32(Sequencer::kSampleRate); put32(Sequencer::kSampleRate * 2);
    put16(2); put16(16);
    file.write("data"); put32(dataBytes);
    file.write(reinterpret_cast<const char*>(samples.data()), dataBytes);
    updateStatus("Exported " + path);
}

void MainWindow::showControls() {
    QMessageBox::information(this, "Controls",
        "Click a light to turn it on or off.\n"
        "Click and drag to paint many lights with the same state.\n\n"
        "Space  –  Play / Pause\n"
        "Esc  –  Stop and return to the first column\n"
        "Delete  –  Clear the grid\n"
        "Ctrl+R  –  Random pattern\n"
        "Ctrl+I  –  Invert lights\n"
        "Ctrl+Left / Right  –  Shift the pattern\n"
        "Ctrl+Z / Ctrl+Shift+Z  –  Undo / Redo\n"
        "Ctrl+Up / Down  –  Transpose by a semitone\n"
        "N  –  Show or hide note names\n\n"
        "Rows are pitches (top = highest). Columns are time (left plays first).\n"
        "Lights in the same column sound together.");
}

void MainWindow::showAssignmentAnswers() {
    QDialog dialog(this);
    dialog.setWindowTitle("Assignment Questions and Answers (computed live)");
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    QPlainTextEdit* text = new QPlainTextEdit(&dialog);
    text->setReadOnly(true);
    text->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    text->setPlainText(QString::fromStdString(AssignmentQA::liveAnswers()));
    layout->addWidget(text);
    dialog.resize(820, 600);
    dialog.exec();
}

void MainWindow::showSelfTests() {
    std::ostringstream report;
    const int failures = SelfTest::runAll(report);
    QMessageBox box(failures == 0 ? QMessageBox::Information : QMessageBox::Warning,
                    "Self-Tests", QString::fromStdString(report.str()), QMessageBox::Ok, this);
    box.exec();
}

void MainWindow::showAbout() {
    QMessageBox::about(this, "About SonicGrid Studio",
        "<b>SonicGrid Studio 2.0</b><br>A step-sequencer music studio.<br><br>"
        "Each row is a plucked string simulated with the Karplus-Strong algorithm; "
        "each light is a note at one moment in time.<br><br>"
        "Inspired by André Michelle's Tone Matrix.");
}
