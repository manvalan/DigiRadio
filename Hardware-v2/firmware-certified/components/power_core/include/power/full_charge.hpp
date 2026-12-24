// uses-cert: stamp-file GOLD D4A5-22A3-7521-C3DB
/// @file
/// The charge the gauge reads when the charger ends a charge: what the app
/// shows as 100 %, and the port that stores it.
#pragma once

#include <optional>

#include "platform/platform_error.hpp"
#include "power/charge_decision.hpp"
#include "power/charger_status.hpp"
#include "power/max17048.hpp"

namespace power {

/// A charge at the end of a charge that is plausible as full: within
/// kFullMarkLowest and kFullMarkHighest.
// uses-cert: stamp GOLD 0119-984A-658B-9CFE
class FullCharge {
public:
    /// The value, or nothing outside the plausible window.
    [[nodiscard]] static std::optional<FullCharge> make(
        StateOfCharge soc) noexcept;

    /// The charge in SOC steps.
    // uses-cert: stamp GOLD 9DEF-2BAA-D3B2-C481
    [[nodiscard]] StateOfCharge soc() const noexcept { return soc_; }

    /// Same charge.
    [[nodiscard]] bool operator==(const FullCharge&) const noexcept = default;

private:
    /// Only make() builds one.
    // uses-cert: stamp GOLD 7859-176F-937B-494B
    explicit FullCharge(StateOfCharge soc) noexcept : soc_{soc} {}

    StateOfCharge soc_;
};

/// What one round tells the full mark.
// uses-cert: stamp GOLD 63AD-0209-2786-37AF
struct FullMarkInputs {
    /// CHRG_STAT and VBUS_STAT of REG0B.
    ChargerStatus status;
    /// The charge of this round, the one the level rule follows; nothing
    /// without a gauge reading.
    std::optional<StateOfCharge> freshCharge;
    /// CHG_CONFIG as the keeper left it in this round.
    ChargeState charge;
};

/// Keeps the full charge across restarts.
// uses-cert: stamp GOLD 4C4F-DABB-64E0-34FD
class IFullChargeStore {
public:
    /// Lets the concrete store release its resources.
    virtual ~IFullChargeStore() = default;

    /// The stored value; nothing when none, unreadable or implausible.
    [[nodiscard]] virtual std::optional<FullCharge> load() = 0;

    /// Stores the value.
    [[nodiscard]] virtual platform::PlatformStatus save(FullCharge full) = 0;
};

}  // namespace power
