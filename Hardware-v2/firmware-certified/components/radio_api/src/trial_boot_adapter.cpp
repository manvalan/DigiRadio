// uses-cert: stamp-file GOLD C2BC-FB55-17F6-923D
/// @file
/// The POWER_UP and injection port of the HTTP layer over the trial objects
/// of the radio.

#include "radio_api/trial_boot_adapter.hpp"

#include <utility>

#include "radio/radio_error_name.hpp"

namespace radio_api {

namespace {

static_assert(std::to_underlying(api::TrialInjectionMode::Automatic) ==
              std::to_underlying(radio::TuneInjection::Automatic));
static_assert(std::to_underlying(api::TrialInjectionMode::Low) ==
              std::to_underlying(radio::TuneInjection::Low));
static_assert(std::to_underlying(api::TrialInjectionMode::High) ==
              std::to_underlying(radio::TuneInjection::High));

/// The byte of a value of the trial, when it is set.
template <typename Value>
// uses-cert: stamp GOLD 52A2-34AD-4B69-B72F
std::optional<std::uint8_t> byteOf(const std::optional<Value>& value)
{
    return value.transform([](Value set) { return set.value(); });
}

/// Puts the byte given, checked, over the value kept; false when it is out
/// of range.
template <typename Value>
// uses-cert: stamp GOLD 2D35-7233-BB9E-007A
bool overlay(std::optional<Value>& kept, std::optional<std::uint8_t> given)
{
    if (!given) {
        return true;
    }
    const auto checked = Value::make(*given);
    if (checked) {
        kept = *checked;
    }
    return checked.has_value();
}

/// The values a trial sets.
// uses-cert: stamp GOLD 14C7-6105-9567-FAB6
api::TrialPowerUpValues valuesOf(const radio::PowerUpTrial& trial)
{
    return {byteOf(trial.bias), byteOf(trial.runBias), byteOf(trial.trim),
            byteOf(trial.trSize), byteOf(trial.arg9)};
}

/// Every value of a POWER_UP.
// uses-cert: stamp GOLD 5919-AA0E-D895-9261
api::TrialPowerUpValues valuesOf(const radio::PowerUpParams& params)
{
    return {params.bias.value(), params.extras.runBias.value(),
            params.trim.value(), params.extras.trSize.value(),
            params.extras.arg9.value()};
}

/// The fallback as the HTTP layer shows it.
// uses-cert: stamp GOLD C2C8-3886-27A6-E623
api::TrialPowerUpFailure failureOf(const radio::PowerUpFallback& fallback)
{
    return {valuesOf(fallback.discarded),
            radio::radioErrorName(fallback.error)};
}

}  // namespace

// uses-cert: stamp GOLD 3728-9F2C-4460-B772
TrialBootAdapter::TrialBootAdapter(const TrialBootParts& parts) noexcept
    : parts_(parts)
{
}

// uses-cert: stamp GOLD F840-5A81-BBE7-F84F
api::TrialPowerUpView TrialBootAdapter::powerUp() const
{
    const radio::PowerUpTrialState state = parts_.powerUp.state();
    return {valuesOf(parts_.powerUp.factory()),
            valuesOf(parts_.powerUp.powerUp()), valuesOf(state.pending),
            state.fallback.transform(failureOf)};
}

// uses-cert: stamp GOLD 5E29-B9EA-6C97-BE42
std::expected<void, api::TrialPowerUpRefusal> TrialBootAdapter::adopt(
    const api::TrialPowerUpValues& values)
{
    radio::PowerUpTrial trial = parts_.powerUp.state().pending;
    const bool inRange = overlay(trial.bias, values.ibias) &&
                         overlay(trial.runBias, values.ibiasRun) &&
                         overlay(trial.trim, values.ctun) &&
                         overlay(trial.trSize, values.trSize) &&
                         overlay(trial.arg9, values.arg9);
    if (!inRange) {
        return std::unexpected(api::TrialPowerUpRefusal::OutOfRange);
    }
    parts_.powerUp.adopt(trial);
    return {};
}

// uses-cert: stamp GOLD 0E0F-D61D-53A9-140B
api::TrialInjectionMode TrialBootAdapter::injection() const
{
    return static_cast<api::TrialInjectionMode>(
        std::to_underlying(parts_.injection.injection()));
}

// uses-cert: stamp GOLD 31DE-5D69-07B2-4249
void TrialBootAdapter::choose(api::TrialInjectionMode mode)
{
    parts_.injection.choose(
        static_cast<radio::TuneInjection>(std::to_underlying(mode)));
}

// uses-cert: stamp GOLD F772-0B78-654E-B702
void TrialBootAdapter::clear()
{
    parts_.powerUp.clear();
    parts_.injection.choose(radio::TuneInjection::Automatic);
}

}  // namespace radio_api
