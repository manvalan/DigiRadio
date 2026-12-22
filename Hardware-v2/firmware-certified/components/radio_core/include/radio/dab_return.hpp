// uses-cert: stamp-file GOLD F8F5-CB75-403B-9409
/// @file
/// When to try the DAB programme again, once FM has taken its place.
#pragma once

#include <cstdint>
#include <optional>

#include "core/point.hpp"
#include "radio/dab_channel.hpp"
#include "radio/dab_ids.hpp"
#include "radio/follow_constants.hpp"
#include "radio/radio_error.hpp"
#include "radio/rds_values.hpp"

namespace radio {

/// Minutes between two tries, 0 to 120; zero is never.
// uses-cert: stamp GOLD BA87-44C9-0C3A-8959
class DabReturnInterval {
public:
    /// The default.
    DabReturnInterval() noexcept = default;

    /// BadArgument above 120.
    [[nodiscard]] static RadioResult<DabReturnInterval> make(
        std::uint32_t minutes) noexcept;

    /// The minutes.
    [[nodiscard]] std::uint16_t minutes() const noexcept;

    /// The time between two tries.
    [[nodiscard]] core::Delay<core::ms> period() const noexcept;

    [[nodiscard]] bool operator==(const DabReturnInterval&) const noexcept =
        default;

private:
    explicit DabReturnInterval(std::uint16_t minutes) noexcept;

    std::uint16_t minutes_ = kDabReturnDefaultMinutes;
};

/// The DAB programme left, and the PI that stands for it on FM.
// uses-cert: stamp GOLD 1A48-A844-74D6-7F7C
struct DabReturnTarget {
    DabChannel channel;
    DabServiceId service{0};
    RdsProgramId viaPi;
};

/// Keeps the target and says when it is due.
// uses-cert: stamp GOLD 1C87-4BB1-8D4B-4B01
class DabReturnPolicy {
public:
    /// The programme was left now.
    void arm(const DabReturnTarget& target,
             core::Instant<core::ms> now) noexcept;

    /// No return any more.
    void cancel() noexcept;

    /// The target, while one is kept.
    [[nodiscard]] std::optional<DabReturnTarget> target() const noexcept;

    /// The target when the interval has passed since the last try.
    [[nodiscard]] std::optional<DabReturnTarget> due(
        core::Instant<core::ms> now,
        DabReturnInterval interval) const noexcept;

    /// A try was made now.
    void tried(core::Instant<core::ms> now) noexcept;

private:
    std::optional<DabReturnTarget> target_{};
    core::Instant<core::ms> lastTry_{core::Delay<core::ms>{0}};
};

}  // namespace radio
