// uses-cert: stamp-file GOLD D808-55F7-7132-7936
/// @file
/// Port through which each part of the firmware reports its own check.
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string_view>

#include "diag/diag_checks.hpp"

namespace diag {

/// What happened to one check. NotRun is the first value and the default.
enum class Outcome { NotRun, Passed, Failed };

/// The reading of one check: a plain value that owns its text.
// uses-cert: stamp GOLD D80D-F9F2-7ABB-BF5F
struct Reading {
    /// What happened.
    Outcome outcome = Outcome::NotRun;
    /// ASCII words about the reading, NUL-terminated.
    std::array<char, kDetailSize> detail{};
    /// Uptime at which the reading was taken; empty when there was none.
    std::optional<std::uint32_t> takenAtMs{};
};

/// Builds a reading; a detail that does not fit is cut to kDetailSize - 1
/// characters, so that it stays NUL-terminated.
[[nodiscard]] Reading makeReading(
    Outcome outcome, std::string_view detail,
    std::optional<std::uint32_t> takenAtMs = std::nullopt) noexcept;

/// One check of one peripheral.
///
/// read() is a query on values the implementer has cached: it changes
/// nothing and never reaches a bus or a device in the caller's task. It is
/// called from the confirm task and from the HTTP server, so it must be
/// safe to call while the owner of the peripheral updates the cache.
// uses-cert: stamp GOLD 7127-5F80-A7BC-FF98
class IDiagCheck {
public:
    /// Lets the concrete check release its resources.
    virtual ~IDiagCheck() = default;

    /// The last reading the implementer took.
    [[nodiscard]] virtual Reading read() const = 0;
};

}  // namespace diag
