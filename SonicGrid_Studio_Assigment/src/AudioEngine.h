// AudioEngine - connects the Sequencer to the computer's speakers.
//
// Qt pulls audio from a QIODevice whenever the sound card needs more samples;
// that device simply asks the Sequencer to render the next block.
#pragma once
#include <QObject>
#include <memory>

class QAudioSink;
class QIODevice;
class Sequencer;

class AudioEngine : public QObject {
    Q_OBJECT
public:
    explicit AudioEngine(Sequencer& sequencer, QObject* parent = nullptr);
    ~AudioEngine() override;

    bool available() const { return _sink != nullptr; }
    bool isPlaying() const { return _playing; }

    void play();     // start, or resume after pause
    void pause();    // keeps the sweep position
    void stop();     // silences the strings and returns the sweep to column 0

private:
    Sequencer& _sequencer;
    QAudioSink* _sink = nullptr;
    QIODevice* _device = nullptr;
    bool _playing = false;
    bool _started = false;
};
