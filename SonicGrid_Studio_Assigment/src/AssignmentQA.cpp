#include "AssignmentQA.h"
#include "StringVoice.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace {

std::string dump(const StringVoice& voice) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(5) << "[";
    for (size_t i = 0; i < voice.buffer().size(); i++) {
        if (i) out << ", ";
        out << std::showpos << voice.buffer()[i];
    }
    out << "]";
    return out.str();
}

double peak(const StringVoice& voice) {
    double best = 0;
    for (double v : voice.buffer()) best = std::max(best, std::fabs(v));
    return best;
}

}  // namespace

std::string AssignmentQA::liveAnswers() {
    std::ostringstream out;
    out << std::fixed << std::setprecision(5);

    StringVoice fresh(1000, 8000);
    out << "Milestone One - Q1\n"
        << "Sample rate 8000 Hz, string frequency 1000 Hz.\n"
        << "  Array length = 8000 / 1000 = " << fresh.length() << "\n"
        << "  New string:        " << dump(fresh) << "\n";
    StringVoice plucked(1000, 8000);
    plucked.pluck();
    out << "  After pluck():     " << dump(plucked) << "\n\n";

    out << "Milestone One - Q2\n"
        << "Four calls to nextSample() on the plucked string. Each call replaces the sample it\n"
        << "returns with 0.995 * (current + next) / 2.\n";
    for (int i = 1; i <= 4; i++) {
        const double returned = plucked.nextSample();
        out << "  call " << i << " returned " << std::showpos << returned << std::noshowpos
            << "  ->  " << dump(plucked) << "\n";
    }
    out << "  Entries 0-2 average two +0.05 values; entry 3 averages +0.05 and -0.05, giving 0.\n\n";

    StringVoice quiet(1000, 8000);
    quiet.pluck();
    StringVoice loud(1000, 8000);
    loud.pluck(StringVoice::Excitation::Square, 0.25);
    out << "Milestone One - Q3\n"
        << "Plucking with +/-0.25 instead of +/-0.05:\n"
        << "  Buffer length is still " << loud.length() << " (so the pitch is unchanged)\n"
        << "  Peak amplitude " << peak(loud) << " versus " << peak(quiet)
        << " -> " << peak(loud) / 0.05 << " times louder, same shape and tone.\n"
        << "  Warning: four such strings sounding together can reach +/-1.0 and clip;\n"
        << "  SonicGrid's soft limiter (tanh) keeps the output smooth.\n\n";

    out << "Why 20 strings in the handout?\n"
        << "  20 rows x 0.05 = 1.00, the largest sample the sound card accepts, so the handout's\n"
        << "  default pluck amplitude cannot clip even with every light in one column lit.\n\n";

    out << "Timing questions\n"
        << "  The first call to nextSample() plays column 0 because the countdown starts at 0.\n"
        << "  After that, a new column plays every step: 44100 * 60 / (BPM * 4) samples.\n"
        << "  At 120 BPM that is 5513 samples, about 0.125 seconds per column.\n";
    return out.str();
}
