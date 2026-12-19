// StringVoice - one vibrating string simulated with the Karplus-Strong algorithm.
//
// A ring buffer holds one cycle of the wave (sampleRate / frequency samples).
// Plucking fills the buffer with an "excitation" burst. Every call to
// nextSample() returns the sample under the cursor and replaces it with
// decay * (current + next) / 2, a tiny low-pass filter that makes the note
// ring and then fade away like a real string.
#pragma once
#include <cstdint>
#include <vector>

class StringVoice {
public:
    enum class Excitation { Square, Smooth, Noise };

    // Throws std::invalid_argument for a non-positive frequency or when the
    // buffer would hold fewer than two samples.
    explicit StringVoice(double frequency = 440.0, int sampleRate = 44100);

    void pluck(Excitation shape = Excitation::Square, double amplitude = 0.05);
    void silence();
    double nextSample(double decay = 0.995);

    int length() const { return static_cast<int>(_buffer.size()); }
    int cursor() const { return _cursor; }
    const std::vector<double>& buffer() const { return _buffer; }

private:
    double nextNoise();

    std::vector<double> _buffer;
    int _cursor = 0;
    uint32_t _noiseState = 0x12345678u;
};
