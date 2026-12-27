// uses-cert: stamp-file GOLD 74FA-94D7-5278-F5C5
/// @file
/// Queries, bodies and answers of the routes of the trial image.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "api/trial_control.hpp"

namespace api {

/// A number of 16 bits written "0x" and hexadecimal, or decimal; nothing
/// when it is not one or does not fit.
[[nodiscard]] std::optional<std::uint16_t> parseTrialNumber(
    std::string_view text) noexcept;

/// The address of the query "addr=..."; nothing without a good one.
[[nodiscard]] std::optional<std::uint16_t> parseTrialQueryAddress(
    std::string_view query) noexcept;

/// The body {"addr": a, "value": v}, each a number or a text as
/// parseTrialNumber reads it; nothing when either is missing or wrong.
[[nodiscard]] std::optional<TrialProperty> parseTrialWrite(
    std::string_view body);

/// {"addr":a,"value":v,"hex":"0x...."}.
[[nodiscard]] std::string serializeTrialProperty(
    const TrialProperty& property);

/// The property and "band":"fm"|"dab".
[[nodiscard]] std::string serializeTrialWrite(const TrialWrite& write);

/// {"rssi_q8":q,"rssi_dbuv":d}.
[[nodiscard]] std::string serializeTrialRssi(std::int16_t q8);

/// {"fallback":b,"fm":[...],"dab":[...]}.
[[nodiscard]] std::string serializeTrialState(const PropertyTrialState& state);

/// {"dab":{...}} or {"fm":{...}}, every field of the signal.
[[nodiscard]] std::string serializeTrialSignal(const TrialSignal& signal);

}  // namespace api
