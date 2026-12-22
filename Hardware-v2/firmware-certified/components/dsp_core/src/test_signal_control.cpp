// uses-cert: stamp-file GOLD 75CF-8E5D-005B-0D28
/// @file
/// Speaker test: programme, tone or pink noise.

#include "dsp/test_signal_control.hpp"

#include <cstdint>

#include "dsp/audio_constants.hpp"
#include "dsp/fixed_point.hpp"
#include "dsp/path_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 046F-568C-9709-DD6D
std::expected<void, DspError> TestSignalControl::select(TestSignal signal)
{
    return runSources(signal).and_then([this, signal] {
        return writer_.writeWord(addressOf(kCellTestSelect),
            static_cast<std::int32_t>(signal));
    });
}

/// The tone has its gain only while selected, the noise likewise.
// uses-cert: stamp GOLD 956D-4C2D-C03F-3D00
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
