#include "StringVoice.h"
#include <cmath>
#include <stdexcept>

StringVoice::StringVoice(double frequency, int sampleRate) {
    if (!(frequency > 0.0)) {
        throw std::invalid_argument("StringVoice frequency must be positive");
    }
    // Rounding down, as the algorithm's description specifies.
    const int length = static_cast<int>(sampleRate / frequency);
    if (length < 2) {
        throw std::invalid_argument("StringVoice buffer needs at least two samples");
    }
    _buffer.assign(static_cast<size_t>(length), 0.0);
}

double StringVoice::nextNoise() {
    // Small xorshift generator: cheap, allocation-free and safe for the audio thread.
    _noiseState ^= _noiseState << 13;
    _noiseState ^= _noiseState >> 17;
    _noiseState ^= _noiseState << 5;
    return (static_cast<double>(_noiseState) / 4294967295.0) * 2.0 - 1.0;
}

void StringVoice::pluck(Excitation shape, double amplitude) {
    const int n = length();
    for (int i = 0; i < n; i++) {
        switch (shape) {
        case Excitation::Square:
            _buffer[i] = (i < n / 2) ? +amplitude : -amplitude;
            break;
        case Excitation::Smooth:
            _buffer[i] = amplitude * std::sin(2.0 * M_PI * i / n);
            break;
        case Excitation::Noise:
            _buffer[i] = amplitude * nextNoise();
            break;
        }
    }
    _cursor = 0;
}

void StringVoice::silence() {
    for (double& v : _buffer) v = 0.0;
    _cursor = 0;
}

double StringVoice::nextSample(double decay) {
    const double result = _buffer[_cursor];
    const int next = (_cursor + 1) % length();
    _buffer[_cursor] = decay * (_buffer[_cursor] + _buffer[next]) / 2.0;
    _cursor = next;
    return result;
}
