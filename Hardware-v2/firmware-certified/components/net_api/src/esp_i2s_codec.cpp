// uses-cert: stamp-file GOLD 7468-FD8F-F5AC-EA7D
/// @file
/// The ESP32 I2S option bodies.
#include "api/esp_i2s_codec.hpp"

#include "api/esp_i2s_constants.hpp"
#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/json_reader.hpp"
#include "dsp/i2s_option.hpp"

namespace api {
namespace {

/// The consent an object carries.
// uses-cert: stamp GOLD FE89-3F84-9EEB-EB38
EspI2sConsent consentIn(const JsonObject& body)
{
    const auto word = body.text(keys::kConfirm);
    const bool given = word && *word == kEspI2sOnWord;
    return given ? EspI2sConsent::Given : EspI2sConsent::Missing;
}

/// The word for what the store holds.
// uses-cert: stamp GOLD 0B97-2580-E541-D062
std::string_view storedText(const dsp::StoredEspI2s& stored)
{
    if (!stored) {
        return kStoredUnreadable;
    }
    if (!*stored) {
        return kStoredAbsent;
    }
    return dsp::toText(**stored);
}

/// The word for a restart need.
// uses-cert: stamp GOLD E426-BFE0-AF55-8452
std::string_view restartText(RestartNeed restart)
{
    return restart == RestartNeed::Needed ? kRestartNeeded
                                          : kRestartNotNeeded;
}

}  // namespace

// uses-cert: stamp GOLD 2C8B-EBD6-4377-534C
std::expected<EspI2sConsent, ApiError> parseEspI2sConsent(
    std::string_view body)
{
    if (body.empty()) {
        return EspI2sConsent::Missing;
    }
    return JsonReader::parse(body).transform(consentIn);
}

// uses-cert: stamp GOLD D983-A377-EA1A-F60A
std::string serializeEspI2s(const EspI2sView& view)
{
    const auto next = dsp::resolveEspI2sSetting(view.stored).value;
    const RestartNeed restart = next == view.applied.value
                                    ? RestartNeed::NotNeeded
                                    : RestartNeed::Needed;
    JsonBuilder body;
    body.addText(keys::kApplied, dsp::toText(view.applied.value));
    body.addText(keys::kOrigin, dsp::toText(view.applied.origin));
    body.addText(keys::kStored, storedText(view.stored));
    body.addText(keys::kRestart, restartText(restart));
    return body.str();
}

// uses-cert: stamp GOLD FAF6-42DA-266A-629C
std::string serializeEspI2sStored(RestartNeed restart)
{
    JsonBuilder body;
    body.addText(keys::kStatus, tokens::kStored);
    body.addText(keys::kRestart, restartText(restart));
    return body.str();
}

}  // namespace api
