// uses-cert: stamp-file GOLD 21A2-854B-5C75-259F
/// @file
/// Safeload of a parameter longer than one safeload.

#include "dsp/table_write.hpp"

#include <algorithm>
#include <cstddef>

#include "dsp/dsp_constants.hpp"
#include "dsp/safeload.hpp"

namespace dsp {

// uses-cert: stamp GOLD 8414-9635-590F-2D33
std::expected<void, DspError> writeTable(SafeloadWriter& writer,
    CellAddress first, std::span<const std::int32_t> words)
{
    std::expected<void, DspError> done{};
    for (std::size_t at = 0; done && at < words.size();
         at += kSafeloadMaxWords) {
        const auto part = words.subspan(
            at, std::min(kSafeloadMaxWords, words.size() - at));
        const auto target =
            static_cast<std::uint16_t>(addressOf(first) + at);
        done = planSafeload(target, part).and_then(
            [&writer](const SafeloadPlan& plan) {
                return writer.apply(plan);
            });
    }
    return done;
}

}  // namespace dsp
