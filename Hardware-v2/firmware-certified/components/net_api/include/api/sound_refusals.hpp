// uses-cert: stamp-file GOLD 1940-C495-E02D-7F7C
/// @file
/// Why a request of the v6 sound routes is refused, and how a body that
/// cannot be taken says so.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <string_view>
#include <utility>
#include <variant>

#include "api/api_error.hpp"
#include "api/port_failure.hpp"
#include "dsp/mixer_types.hpp"

namespace api {

/// A request that was understood and cannot be carried out: answered 409
/// {"error":name}.
enum class SoundRefusal : std::uint8_t {
    FixedLevel,
    NoMute,
    OutOfRange,
    AnalogOff,
    Busy,
    /// An output other than the optical one was to be switched off.
    AlwaysOn,
    /// The two channels of a strip differ.
    UnpairedLevels,
    /// No such scene, or nothing saved there.
    UnknownScene,
    /// No such preset, or nothing saved there.
    UnknownPreset,
    /// A factory scene or preset cannot be changed.
    ReadOnly,
    BadName,
    UnstableFilter,
    TooManyStages,
    /// The DSP did not take a write; what played before stays.
    WriteFailed,
    /// What was to be saved was not.
    StoreFailed,
    /// The request opens an input that may not be used, one value for each
    /// input: see unavailableInputOf.
    RadioUnavailable,
    BluetoothUnavailable,
    Esp32Unavailable,
    /// The sound is held and the request would open or raise it: answered
    /// as every route does, see heldFailureOf.
    HeldStopping,
    HeldSleepFade,
    HeldDspDownload,
    HeldOta,
    HeldRestart,
    HeldStandby,
};

static_assert(std::to_underlying(PortFailure::HeldStandby)
                      - std::to_underlying(PortFailure::HeldStopping)
                  == std::to_underlying(SoundRefusal::HeldStandby)
                      - std::to_underlying(SoundRefusal::HeldStopping),
              "every held failure needs its refusal");

/// The refusal of a held sound, when the failure is one.
// uses-cert: stamp GOLD 009F-D9BF-2A39-0F9C
[[nodiscard]] constexpr std::optional<SoundRefusal> soundRefusalOf(
    PortFailure failure) noexcept
{
    if (failure < PortFailure::HeldStopping) {
        return std::nullopt;
    }
    return static_cast<SoundRefusal>(
        std::to_underlying(SoundRefusal::HeldStopping)
        + std::to_underlying(failure)
        - std::to_underlying(PortFailure::HeldStopping));
}

/// The failure every route answers a held sound with, when the refusal is
/// one.
// uses-cert: stamp GOLD 984C-E3CB-D7F9-7861
[[nodiscard]] constexpr std::optional<PortFailure> heldFailureOf(
    SoundRefusal refusal) noexcept
{
    if (refusal < SoundRefusal::HeldStopping) {
        return std::nullopt;
    }
    return static_cast<PortFailure>(
        std::to_underlying(PortFailure::HeldStopping)
        + std::to_underlying(refusal)
        - std::to_underlying(SoundRefusal::HeldStopping));
}

static_assert(std::to_underlying(dsp::MixerInput::Esp32)
                      - std::to_underlying(dsp::MixerInput::Radio)
                  == std::to_underlying(SoundRefusal::Esp32Unavailable)
                      - std::to_underlying(SoundRefusal::RadioUnavailable),
              "every input needs its refusal");

/// The refusal of a request that opens that input.
// uses-cert: stamp GOLD 7955-637D-9BAA-07A9
[[nodiscard]] constexpr SoundRefusal unavailableRefusalOf(
    dsp::MixerInput input) noexcept
{
    return static_cast<SoundRefusal>(
        std::to_underlying(SoundRefusal::RadioUnavailable)
        + std::to_underlying(input));
}

/// The input that may not be used, when the refusal names one.
// uses-cert: stamp GOLD BFAE-600E-636B-A1E4
[[nodiscard]] constexpr std::optional<dsp::MixerInput> unavailableInputOf(
    SoundRefusal refusal) noexcept
{
    if (refusal < SoundRefusal::RadioUnavailable
        || refusal > SoundRefusal::Esp32Unavailable) {
        return std::nullopt;
    }
    return static_cast<dsp::MixerInput>(
        std::to_underlying(refusal)
        - std::to_underlying(SoundRefusal::RadioUnavailable));
}

/// The name of the refusal in the body of the answer.
[[nodiscard]] std::string_view nameOf(SoundRefusal refusal);

/// ApiError is a body that cannot be read (400), SoundRefusal one that asks
/// for what cannot be done (409).
using BodyFailure = std::variant<ApiError, SoundRefusal>;

/// What parsing a body of these routes gives.
template <typename Command>
using Parsed = std::expected<Command, BodyFailure>;

}  // namespace api
