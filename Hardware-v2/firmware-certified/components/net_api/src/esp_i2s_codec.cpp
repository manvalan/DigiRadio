// uses-cert: stamp-file GOLD 84EB-1B58-F35F-9C9F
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
// uses-cert: stamp GOLD 1963-9670-669A-E6CA
EspI2sConsent consentIn(const JsonObject& body)
{
    const auto word = body.text(keys::kConfirm);
    const bool given = word && *word == kEspI2sOnWord;
    return given ? EspI2sConsent::Given : EspI2sConsent::Missing;
}

/// The word for what the store holds.
// uses-cert: stamp GOLD 0A21-4963-7FF9-131D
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
// uses-cert: stamp GOLD 4691-CEB3-53EF-0B67
std::string_view restartText(RestartNeed restart)
{
    return restart == RestartNeed::Needed ? kRestartNeeded
                                          : kRestartNotNeeded;
}

}  // namespace

// uses-cert: stamp GOLD 9A7F-DC0C-004F-B776
std::expected<EspI2sConsent, ApiError> parseEspI2sConsent(
    std::string_view body)
{
    if (body.empty()) {
        return EspI2sConsent::Missing;
    }
    return JsonReader::parse(body).transform(consentIn);
}

// uses-cert: stamp GOLD E38A-4E14-4A22-64B4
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

// uses-cert: stamp GOLD 748A-A7E6-203F-3ED8
std::string serializeEspI2sStored(RestartNeed restart)
{
    JsonBuilder body;
    body.addText(keys::kStatus, tokens::kStored);
    body.addText(keys::kRestart, restartText(restart));
    return body.str();
}

}  // namespace api
