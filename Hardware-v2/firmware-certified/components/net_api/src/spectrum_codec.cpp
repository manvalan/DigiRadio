// uses-cert: stamp-file GOLD 1CE4-8275-BB56-FAA0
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
// uses-cert: stamp GOLD 7BE6-4EBE-53ED-A5D0
void addLevel(JsonBuilder& object, std::string_view name,
              const std::optional<core::Level<Unit>>& level)
{
    if (level) {
        object.addSigned(name, level->value());
    }
}

/// One point of the sweep.
// uses-cert: stamp GOLD C56A-D581-843C-6B54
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

// uses-cert: stamp GOLD A3B4-68CA-8C65-E274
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

// uses-cert: stamp GOLD 66A9-A127-1E63-1ED5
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
