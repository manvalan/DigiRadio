// uses-cert: stamp-file GOLD C35E-5AEA-F9B1-D6EF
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

// uses-cert: stamp GOLD 3C6E-3D26-5988-C9A6
std::expected<void, DspError> writeCurves(
    SafeloadWriter& writer, IAdauBus& bus, CompressorProfile profile)
{
    std::expected<void, DspError> done{};
    for (const CompressorTable& table : kCompressorTables) {
        const Words words = wordsFor(profile, table);
        done = done.and_then([&writer, &table, &words] {
            return writeTable(writer, table.first, words);
        }).and_then([&bus, &table, &words] {
            return verifyTable(bus, table.first, words);
        });
    }
    return done;
}

// uses-cert: stamp GOLD 2E87-2DF3-0523-0E50
std::expected<void, DspError> Compressor::load(CompressorProfile profile)
{
    return silent_.run([this, profile] {
        return writeCurves(writer_, bus_, profile);
    });
}

}  // namespace dsp
