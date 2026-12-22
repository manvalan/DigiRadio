// uses-cert: stamp-file GOLD 4957-5420-AC18-1D68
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
// uses-cert: stamp GOLD 93F8-5668-564B-7623
struct AfSettingsNow {
    AfFollow follow{AfFollow::Disabled};
    DabReturnInterval back{};

    [[nodiscard]] bool operator==(const AfSettingsNow&) const noexcept =
        default;
};

/// What a request changes; an empty member stays.
// uses-cert: stamp GOLD 6954-4EE6-671A-9BB1
struct AfChange {
    std::optional<AfFollow> follow{};
    std::optional<DabReturnInterval> back{};
};

/// Whether FM stands in for a DAB programme.
enum class FallbackState : std::uint8_t { OnOrigin, OnFmFallback };

/// Counters of the searches since boot.
// uses-cert: stamp GOLD AE3E-0EFD-7A62-4D7C
struct AfCounters {
    std::uint32_t hunts{0};
    std::uint32_t switches{0};
    std::uint32_t dabHunts{0};
    std::uint32_t dabSwitches{0};
    std::uint32_t dabReturns{0};
};

/// Everything that is read.
// uses-cert: stamp GOLD E75F-F416-2340-9BE9
struct AfStats {
    AfCounters counters{};
    std::optional<FmHop> last{};
    FallbackState fallback{FallbackState::OnOrigin};
};

/// Where the settings survive a restart.
// uses-cert: stamp GOLD 12DA-30EE-8823-1896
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
