// uses-cert: stamp-file GOLD EDD4-9D9B-C837-A0B2
/// @file
/// The sweep bodies of the app contract.

#include "api/spectrum_codec.hpp"

#include <array>
#include <cstddef>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/json_reader.hpp"
#include "band_tokens.hpp"
#include "json_optional.hpp"

namespace api {

namespace {

/// The word of each state, in the order of SpectrumState.
constexpr std::array kStateWords{tokens::kSweepIdle, tokens::kSweepRunning,
                                 tokens::kSweepDone, tokens::kSweepFailed};

/// Adds a level when it was measured.
template <typename Unit>
// uses-cert: stamp GOLD 21EC-63BA-9A3C-5D2E
void addLevel(JsonBuilder& object, std::string_view name,
              const std::optional<core::Level<Unit>>& level)
{
    if (level) {
        object.addSigned(name, level->value());
    }
}

/// One point of the sweep.
// uses-cert: stamp GOLD B5B5-29E8-E4FB-81A6
JsonBuilder pointOf(const SpectrumPoint& point)
{
    JsonBuilder object;
    object.addSigned(keys::kFreqKhz, point.frequency.value());
    addFilled(object, keys::kChannel, point.channel);
    addLevel(object, keys::kRssiDbuv, point.level);
    addLevel(object, keys::kSnrDb, point.snr);
    addLevel(object, keys::kCnrDb, point.cnr);
    if (point.ficQuality) {
        object.addSigned(keys::kFicQuality, point.ficQuality->value());
    }
    return object;
}

}  // namespace

// uses-cert: stamp GOLD AE04-B944-A992-7778
std::expected<TunerBand, ApiError> parseSpectrumRequest(std::string_view body)
{
    const auto object = JsonReader::parse(body);
    if (!object) {
        return std::unexpected(object.error());
    }
    const auto token = object->text(keys::kBand);
    if (!token) {
        return std::unexpected(token.error());
    }
    const auto band = bandOfToken(*token);
    if (!band) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return *band;
}

// uses-cert: stamp GOLD 067C-683A-5740-E806
std::string serializeSpectrum(const SpectrumView& sweep)
{
    JsonArrayBuilder points;
    for (const SpectrumPoint& point : sweep.points) {
        points.addObject(pointOf(point));
    }
    JsonBuilder body;
    body.addText(keys::kState,
                 kStateWords.at(static_cast<std::size_t>(sweep.state)));
    body.addText(keys::kBand, tokenOfBand(sweep.band));
    body.addSigned(keys::kProgress, sweep.progress.value());
    body.addArray(keys::kPoints, points);
    return body.str();
}

}  // namespace api
