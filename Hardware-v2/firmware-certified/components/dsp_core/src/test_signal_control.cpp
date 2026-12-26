// uses-cert: stamp-file GOLD 7B82-8432-35FA-9A1D
/// @file
/// Speaker test: programme, tone or pink noise.

#include "dsp/test_signal_control.hpp"

#include <cstdint>

#include "dsp/audio_constants.hpp"
#include "dsp/fixed_point.hpp"
#include "dsp/path_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD FDB9-2DCA-081E-70C4
std::expected<void, DspError> TestSignalControl::select(TestSignal signal)
{
    return runSources(signal).and_then([this, signal] {
        return writer_.writeWord(addressOf(v6::kCellTestSelect),
            static_cast<std::int32_t>(signal));
    });
}

/// The tone has its gain only while selected, the noise likewise.
// uses-cert: stamp GOLD 4C70-FF2E-D980-BA47
std::expected<void, DspError> TestSignalControl::runSources(
    TestSignal signal)
{
    const auto noise =
        signal == TestSignal::Pink ? kMuteOpen : kMuteClosed;
    return gainDbToFixed824(kTestToneDb)
        .and_then([this, signal](std::int32_t tone) {
            return writer_.writeWord(addressOf(v6::kCellTestToneGain),
                signal == TestSignal::Tone ? tone : kMuteClosed);
        })
        .and_then([this, noise] {
            return writer_.writeWord(addressOf(v6::kCellTestNoiseSwitch),
            noise);
        });
}

}  // namespace dsp
