#include "AudioEngine.h"
#include "Sequencer.h"
#include <QAudioDevice>
#include <QAudioFormat>
#include <QAudioSink>
#include <QIODevice>
#include <QMediaDevices>

namespace {

// Hands the sound card whatever the Sequencer renders next.
class SequencerDevice : public QIODevice {
public:
    SequencerDevice(Sequencer& sequencer, int channels, QObject* parent)
        : QIODevice(parent), _sequencer(sequencer), _channels(channels) {}

    bool isSequential() const override { return true; }
    qint64 bytesAvailable() const override { return 1 << 20; }

protected:
    qint64 readData(char* data, qint64 maxSize) override {
        const int frameBytes = static_cast<int>(sizeof(int16_t)) * _channels;
        const int frames = static_cast<int>(maxSize / frameBytes);
        _sequencer.render(reinterpret_cast<int16_t*>(data), frames, _channels);
        return static_cast<qint64>(frames) * frameBytes;
    }
    qint64 writeData(const char*, qint64) override { return -1; }

private:
    Sequencer& _sequencer;
    int _channels;
};

}  // namespace

AudioEngine::AudioEngine(Sequencer& sequencer, QObject* parent)
    : QObject(parent), _sequencer(sequencer) {
    const QAudioDevice output = QMediaDevices::defaultAudioOutput();
    if (output.isNull()) return;   // no speakers: the app still works, just silently

    QAudioFormat format;
    format.setSampleRate(Sequencer::kSampleRate);
    format.setChannelCount(1);
    format.setSampleFormat(QAudioFormat::Int16);
    if (!output.isFormatSupported(format)) {
        format.setChannelCount(2);
        if (!output.isFormatSupported(format)) return;
    }

    _sink = new QAudioSink(output, format, this);
    _sink->setBufferSize(Sequencer::kSampleRate / 10 * 2 * format.channelCount());
    _device = new SequencerDevice(sequencer, format.channelCount(), this);
    _device->open(QIODevice::ReadOnly);
}

AudioEngine::~AudioEngine() {
    if (_sink) _sink->stop();
}

void AudioEngine::play() {
    if (!_sink) return;
    if (!_started) {
        _sink->start(_device);
        _started = true;
    } else {
        _sink->resume();
    }
    _playing = true;
}

void AudioEngine::pause() {
    if (_sink && _playing) _sink->suspend();
    _playing = false;
}

void AudioEngine::stop() {
    if (_sink && _started) {
        _sink->stop();
        _started = false;
    }
    _playing = false;
    _sequencer.rewind();
}
