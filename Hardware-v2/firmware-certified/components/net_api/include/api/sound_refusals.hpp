// uses-cert: stamp-file GOLD F06B-4D7F-2B44-B4CD
/// @file
/// Why a request of the v6 sound routes is refused, and how a body that
/// cannot be taken says so.
#pragma once

#include <cstdint>
#include <expected>
#include <string_view>
#include <variant>

#include "api/api_error.hpp"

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
    /// The speaker was to go above its ceiling.
    AboveCeiling,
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
};

/// The name of the refusal in the body of the answer.
[[nodiscard]] std::string_view nameOf(SoundRefusal refusal);

/// ApiError is a body that cannot be read (400), SoundRefusal one that asks
/// for what cannot be done (409).
using BodyFailure = std::variant<ApiError, SoundRefusal>;

/// What parsing a body of these routes gives.
template <typename Command>
using Parsed = std::expected<Command, BodyFailure>;

}  // namespace api
