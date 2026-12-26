// uses-cert: stamp-file GOLD 6583-0186-AB2B-B5B3
/// @file
/// One word for the two cells of a stereo parameter.

#include "dsp/cell_pair.hpp"

#include <algorithm>
#include <array>

#include "dsp/safeload.hpp"
#include "dsp/strip_writer_constants.hpp"

namespace dsp::mixer {

// uses-cert: stamp GOLD 5073-7587-C108-0D60
std::expected<void, DspError> writePair(
    SafeloadWriter& writer, const StereoCells& cells, ParamWord word)
{
    const auto [lower, upper] = std::minmax(cells.left, cells.right);
    if (upper - lower != 1) {
        return writer.writeStereo(cells, word.value());
    }
    const std::array words{word.value(), word.value()};
    return planSafeload(lower, words).and_then(
        [&writer](const SafeloadPlan& plan) { return writer.apply(plan); });
}

// uses-cert: stamp GOLD 7004-9A65-3535-3BD5
std::expected<void, DspError> writeMute(SafeloadWriter& writer,
    IDspDelay& delay, const StereoCells& cells, MuteState state)
{
    if (state == MuteState::Passing) {
        return writePair(writer, cells, ParamWord{kMuteOpen});
    }
    return writePair(writer, cells, ParamWord{kMuteClosed})
        .transform([&delay] { delay.waitMs(kStripMuteSlewMs); });
}

}  // namespace dsp::mixer
