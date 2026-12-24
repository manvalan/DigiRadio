// uses-cert: stamp-file GOLD E951-87D6-7DF1-1B6F
/// @file
/// Keeps the MAX17048 configured for this board and its alert line free.
#pragma once

#include "platform/platform_error.hpp"
#include "power/max17048.hpp"

namespace power {

/// Looks after a gauge that answered: it writes the board configuration in
/// the first round, after RI and whenever CONFIG no longer reads as written;
/// it clears pending alerts, so that ALRT stops holding PWR_ALERT low and
/// leaves the line to the charger's INT; it reads CRATE. It runs in the
/// power task and does nothing to a gauge that is not there.
// uses-cert: stamp GOLD 5AA4-DDDA-9B81-ED0D
class GaugeKeeper {
public:
    /// Looks after this gauge, without talking to it yet.
    // uses-cert: stamp GOLD 371C-7182-50C9-5330
    explicit GaugeKeeper(Max17048& gauge) noexcept : gauge_{gauge} {}

    /// The gauge as Max17048::read() reads it.
    [[nodiscard]] platform::PlatformResult<GaugeReading> read();

    /// One round of care of a gauge that read Present.
    void service();

    /// The gauge is absent or unreadable: next time it is configured anew.
    void forget() noexcept;

    /// What the last round of care did and read.
    [[nodiscard]] const GaugeService& last() const noexcept;

private:
    /// Configures the gauge when it needs it, else clears pending alerts.
    void keepSetup(const GaugeFlags& found);

    /// Whether the configuration must be written in this round.
    [[nodiscard]] bool needsSetup(const GaugeFlags& found) const noexcept;

    /// CRATE, or nothing when it cannot be read.
    [[nodiscard]] std::optional<ChargeRate> rateNow();

    Max17048& gauge_;
    GaugeSetup setup_{GaugeSetup::Unknown};
    GaugeService last_{};
};

}  // namespace power
