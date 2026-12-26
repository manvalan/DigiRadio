// uses-cert: stamp-file GOLD FB5A-5EFF-5CA7-66CB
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

using Words = std::array<std::int32_t, v6::kCompressorCurveV1.size()>;

/// Passes only when every cell from `first` holds its word.
// uses-cert: stamp GOLD 5298-FCB3-2B82-9000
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
// uses-cert: stamp GOLD 70FC-94E9-42E6-3AB6
Words wordsFor(CompressorProfile profile, const CompressorTable& table)
{
    const CurveWords& curve = profile == CompressorProfile::Factory
        ? v6::kCompressorCurveV1
        : table.shipped;
    Words words{};
    std::ranges::transform(curve, words.begin(),
        [](ParamWord word) { return word.value(); });
    return words;
}

}  // namespace

// uses-cert: stamp GOLD 8E5A-5E12-60F2-0FBD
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

// uses-cert: stamp GOLD 8E04-52D0-BE36-F951
std::expected<void, DspError> Compressor::load(CompressorProfile profile)
{
    return silent_.run([this, profile] {
        return writeCurves(writer_, bus_, profile);
    });
}

}  // namespace dsp
