// uses-cert: stamp-file GOLD 16EC-FFAD-6833-8ED4
/// @file
/// Keeps the MAX17048 configured for this board and its alert line free.
#pragma once

#include "platform/platform_error.hpp"
#include "core/id.hpp"
#include "power/gauge_constants.hpp"
#include "power/max17048.hpp"

namespace power {

/// Looks after a gauge that answered: it writes the board configuration in
/// the first round, after RI and whenever CONFIG no longer reads as written;
/// it clears pending alerts, so that ALRT stops holding PWR_ALERT low and
/// leaves the line to the charger's INT; it reads CRATE. It runs in the
/// power task and does nothing to a gauge that is not there.
// uses-cert: stamp GOLD 2FB7-D74B-4AFE-B9D3
class GaugeKeeper {
public:
    /// Family of the counts of rounds since the last write.
    // uses-cert: stamp GOLD FEE2-6D23-9F42-4A0E
    struct RoundTag {
        /// Width of the count.
        using Rep = std::uint32_t;
    };
    /// Rounds since the gauge was last configured or cleared.
    using Rounds = core::Id<RoundTag>;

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

    /// Whether a write may happen now: a gauge that refused its setup and
    /// alerts that keep coming wait kGaugeRestRounds.
    [[nodiscard]] bool rested() const noexcept;

    /// Writes the configuration and starts the rest.
    void configureNow();

    /// CRATE, or nothing when it cannot be read.
    [[nodiscard]] std::optional<ChargeRate> rateNow();

    Max17048& gauge_;
    GaugeSetup setup_{GaugeSetup::Unknown};
    GaugeService last_{};
    Rounds rounds_{kGaugeRestRounds};
};

}  // namespace power
