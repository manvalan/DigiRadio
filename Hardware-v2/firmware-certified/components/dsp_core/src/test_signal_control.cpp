// uses-cert: stamp-file GOLD 0981-0248-81EA-4DF9
/// @file
/// Speaker test: programme, tone or pink noise.

#include "dsp/test_signal_control.hpp"

#include <cstdint>

#include "dsp/audio_constants.hpp"
#include "dsp/fixed_point.hpp"
#include "dsp/path_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 3F5B-FDAA-666E-DCFA
std::expected<void, DspError> TestSignalControl::select(TestSignal signal)
{
    return runSources(signal).and_then([this, signal] {
        return writer_.writeWord(addressOf(kCellTestSelect),
            static_cast<std::int32_t>(signal));
    });
}

/// The tone has its gain only while selected, the noise likewise.
// uses-cert: stamp GOLD 4A27-864E-1805-8E30
std::expected<void, DspError> TestSignalControl::runSources(
    TestSignal signal)
{
    const auto noise =
        signal == TestSignal::Pink ? kMuteOpen : kMuteClosed;
    return gainDbToFixed824(kTestToneDb)
        .and_then([this, signal](std::int32_t tone) {
            return writer_.writeWord(addressOf(kCellTestToneGain),
                signal == TestSignal::Tone ? tone : kMuteClosed);
        })
        .and_then([this, noise] {
            return writer_.writeWord(addressOf(kCellTestNoiseSwitch), noise);
        });
}

}  // namespace dsp
