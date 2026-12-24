// uses-cert: stamp-file GOLD 6307-2511-70D0-3F2D
/// @file
/// What the user sets and reads of service following.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "radio/dab_return.hpp"
#include "radio/follow_types.hpp"

namespace radio {

/// Whether the radio follows the programme by itself; off by default.
enum class AfFollow : std::uint8_t { Disabled, Enabled };

/// Why the settings could not be kept.
enum class AfStoreError : std::uint8_t { Unavailable, WriteFailed };

/// The settings in force.
// uses-cert: stamp GOLD 5619-292A-6BD9-D331
struct AfSettingsNow {
    AfFollow follow{AfFollow::Disabled};
    DabReturnInterval back{};

    [[nodiscard]] bool operator==(const AfSettingsNow&) const noexcept =
        default;
};

/// What a request changes; an empty member stays.
// uses-cert: stamp GOLD B163-A3BA-42CB-23F0
struct AfChange {
    std::optional<AfFollow> follow{};
    std::optional<DabReturnInterval> back{};
};

/// Whether FM stands in for a DAB programme.
enum class FallbackState : std::uint8_t { OnOrigin, OnFmFallback };

/// Counters of the searches since boot.
// uses-cert: stamp GOLD 21A2-396D-751A-DEA6
struct AfCounters {
    std::uint32_t hunts{0};
    std::uint32_t switches{0};
    std::uint32_t dabHunts{0};
    std::uint32_t dabSwitches{0};
    std::uint32_t dabReturns{0};
};

/// Everything that is read.
// uses-cert: stamp GOLD 92A5-5C82-83C9-4D40
struct AfStats {
    AfCounters counters{};
    std::optional<FmHop> last{};
    FallbackState fallback{FallbackState::OnOrigin};
};

/// Where the settings survive a restart.
// uses-cert: stamp GOLD CFBD-23B0-2907-180D
class IAfSettingsStore {
public:
    virtual ~IAfSettingsStore() = default;

    /// The stored settings; empty when none can be read.
    [[nodiscard]] virtual std::optional<AfSettingsNow> load() const = 0;

    /// Stores them.
    [[nodiscard]] virtual std::expected<void, AfStoreError> save(
        const AfSettingsNow& settings) = 0;
};

}  // namespace radio
