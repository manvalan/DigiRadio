// uses-cert: stamp-file GOLD F084-F42B-9332-0DE3
/// @file
/// The shared members of the crystal bodies.

#include "crystal_json.hpp"

#include "api/json_keys.hpp"
#include "json_bounded.hpp"

namespace api {

// uses-cert: stamp GOLD 6A80-9DDE-DDDA-DA45
std::expected<core::Frequency<core::kHz>, ApiError> fmStationOf(
    const JsonObject& body, std::string_view name)
{
    return integerWithin(body, name, kFmKhzRange)
        .transform([](std::int64_t khz) {
            return core::Frequency<core::kHz>{
                static_cast<core::Frequency<core::kHz>::Rep>(khz)};
        });
}

// uses-cert: stamp GOLD 72A5-68D5-14EF-0D4E
void addCrystalChange(JsonBuilder& body, const CrystalChange& change)
{
    body.addUnsigned(keys::kIbias, change.bias.value().value());
    body.addUnsigned(keys::kCtun, change.trim.value().value());
    body.addSigned(keys::kXtalFreqHz, change.frequency.value().value());
}

}  // namespace api
