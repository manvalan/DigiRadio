// uses-cert: stamp-file GOLD 5AB7-2B2D-255C-AAFD
/// @file
/// Curves of the four-band compressor.

#include "dsp/compressor.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

#include "dsp/cell_read.hpp"
#include "dsp/compressor_constants.hpp"
#include "dsp/table_write.hpp"

namespace dsp {

namespace {

using Words = std::array<std::int32_t, kCompressorCurveV1.size()>;

/// Passes only when every cell from `first` holds its word.
// uses-cert: stamp GOLD C9BB-8D4C-4758-0E05
std::expected<void, DspError> verifyTable(
    IAdauBus& bus, CellAddress first, const Words& words)
{
    for (std::size_t at = 0; at < words.size(); ++at) {
        const auto cell =
            static_cast<std::uint16_t>(addressOf(first) + at);
        const auto held = readCellWord(bus, cell);
        if (!held) {
            return std::unexpected(held.error());
        }
        if (*held != words[at]) {
            return std::unexpected(DspError::Unhealthy);
        }
    }
    return {};
}

/// The words this profile puts in a table.
// uses-cert: stamp GOLD E19C-2BEF-EDE5-1E23
Words wordsFor(CompressorProfile profile, const CompressorTable& table)
{
    const CurveWords& curve = profile == CompressorProfile::Factory
        ? kCompressorCurveV1
        : table.shipped;
    Words words{};
    std::ranges::transform(curve, words.begin(),
        [](ParamWord word) { return word.value(); });
    return words;
}

}  // namespace

// uses-cert: stamp GOLD EE4D-2520-C078-8CEA
std::expected<void, DspError> Compressor::load(CompressorProfile profile)
{
    return silent_.run([this, profile] {
        std::expected<void, DspError> done{};
        for (const CompressorTable& table : kCompressorTables) {
            const Words words = wordsFor(profile, table);
            done = done.and_then([this, &table, &words] {
                return writeTable(writer_, table.first, words);
            }).and_then([this, &table, &words] {
                return verifyTable(bus_, table.first, words);
            });
        }
        return done;
    });
}

}  // namespace dsp
