// uses-cert: stamp-file GOLD CFB0-2D6E-AB84-2687
/// @file
/// Bodies and answers of the routes of POWER_UP and of the DAB injection of
/// the trial image.

#include "api/trial_boot_codec.hpp"

#include <array>
#include <cstdint>

#include "api/json_builder.hpp"
#include "api/json_reader.hpp"
#include "api/trial_constants.hpp"

namespace api {

namespace {

/// One injection and its name.
// uses-cert: stamp GOLD C164-4E5F-1B31-6D8A
struct InjectionName {
    /// The injection.
    TrialInjectionMode mode;
    /// Its name in the bodies.
    std::string_view name;
};

/// Every injection.
constexpr std::array<InjectionName, kTrialInjectionModes> kInjectionNames{{
    {TrialInjectionMode::Automatic, kTrialModeAuto},
    {TrialInjectionMode::Low, kTrialModeLow},
    {TrialInjectionMode::High, kTrialModeHigh},
}};

/// Reads the byte of a member into value, which stays empty when the
/// member is absent; false when the member is not a byte.
// uses-cert: stamp GOLD 979C-FA6F-A910-ABC9
bool readByte(const JsonObject& object, std::string_view name,
              std::optional<std::uint8_t>& value)
{
    const auto number = object.integer(name);
    if (!number) {
        return number.error() == ApiError::MissingField;
    }
    if (*number < 0 || *number > kLargestByte) {
        return false;
    }
    value = static_cast<std::uint8_t>(*number);
    return true;
}

/// Adds the member when the value is set.
// uses-cert: stamp GOLD 18B6-BEED-5632-E198
void addByte(JsonBuilder& object, std::string_view name,
             std::optional<std::uint8_t> value)
{
    if (value) {
        object.addUnsigned(name, *value);
    }
}

/// The values that are set, each as a member.
// uses-cert: stamp GOLD C637-9EE7-07CF-D6F7
JsonBuilder valuesObject(const TrialPowerUpValues& values)
{
    JsonBuilder object;
    addByte(object, kTrialIbias, values.ibias);
    addByte(object, kTrialIbiasRun, values.ibiasRun);
    addByte(object, kTrialCtun, values.ctun);
    addByte(object, kTrialTrSize, values.trSize);
    addByte(object, kTrialArg9, values.arg9);
    return object;
}

/// The values dropped by a failed boot and why it failed.
// uses-cert: stamp GOLD 697B-4B82-5144-85F4
JsonBuilder failureObject(const TrialPowerUpFailure& failure)
{
    JsonBuilder object;
    object.addObject(kTrialDiscarded, valuesObject(failure.discarded));
    object.addText(kTrialError, failure.error);
    return object;
}

/// The injection of a name; nothing for an unknown one.
// uses-cert: stamp GOLD A594-8218-6418-057B
std::optional<TrialInjectionMode> modeNamed(std::string_view name)
{
    for (const InjectionName& known : kInjectionNames) {
        if (name == known.name) {
            return known.mode;
        }
    }
    return std::nullopt;
}

}  // namespace

// uses-cert: stamp GOLD 1E18-B7FF-F2EF-092C
std::optional<TrialPowerUpValues> parseTrialPowerUp(std::string_view body)
{
    const auto object = JsonReader::parse(body);
    TrialPowerUpValues values;
    const bool read = object &&
                      readByte(*object, kTrialIbias, values.ibias) &&
                      readByte(*object, kTrialIbiasRun, values.ibiasRun) &&
                      readByte(*object, kTrialCtun, values.ctun) &&
                      readByte(*object, kTrialTrSize, values.trSize) &&
                      readByte(*object, kTrialArg9, values.arg9);
    if (!read) {
        return std::nullopt;
    }
    return values;
}

// uses-cert: stamp GOLD 3F1C-1C80-A4F3-CE7E
std::optional<TrialInjectionMode> parseTrialInjection(std::string_view body)
{
    const auto object = JsonReader::parse(body);
    if (!object) {
        return std::nullopt;
    }
    const auto name = object->text(kTrialMode);
    return name ? modeNamed(*name) : std::nullopt;
}

// uses-cert: stamp GOLD 832A-B5E7-3572-50FC
std::string serializeTrialPowerUp(const TrialPowerUpView& view)
{
    JsonBuilder object;
    object.addObject(kTrialFactoryName, valuesObject(view.factory));
    object.addObject(kTrialNext, valuesObject(view.next));
    object.addObject(kTrialPending, valuesObject(view.pending));
    if (view.fallback) {
        object.addObject(kTrialFallbackName, failureObject(*view.fallback));
    } else {
        object.addNull(kTrialFallbackName);
    }
    object.addText(kTrialApplies, kTrialNextPowerOn);
    return object.str();
}

// uses-cert: stamp GOLD B5E4-7C52-9F73-B9E6
std::string serializeTrialInjection(TrialInjectionMode mode)
{
    JsonBuilder object;
    for (const InjectionName& known : kInjectionNames) {
        if (known.mode == mode) {
            object.addText(kTrialMode, known.name);
        }
    }
    return object.str();
}

}  // namespace api
