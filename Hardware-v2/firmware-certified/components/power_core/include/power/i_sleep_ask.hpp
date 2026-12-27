// uses-cert: stamp-file GOLD 513B-C940-1CA6-6792
/// @file
/// The long press asking the light sleep (tasto-lungo-sonno.md, P2).
#pragma once

#include <expected>

#include "core/point.hpp"
#include "power/sleep_types.hpp"

namespace power {

/// Who owns the sleep, as the button sees it: the button asks, the owner
/// announces the sleep or says why not and keeps the answer for health.
// uses-cert: stamp GOLD 18E5-CC06-80C0-2E5F
class ISleepAsk {
public:
    /// Implementations are released through this interface.
    virtual ~ISleepAsk() = default;

    /// The long press at that time: announces the sleep, or says why not.
    [[nodiscard]] virtual std::expected<void, SleepRefusal> ask(
        core::Instant<core::ms> now) = 0;
};

}  // namespace power
