// uses-cert: stamp-file GOLD B1BB-654B-41F4-3DB7
/// @file
/// When the optical transmitter may be touched: supply, update and core.
#pragma once

#include <optional>

#include "dsp/analog_power.hpp"
#include "dsp/bridge_ports.hpp"
#include "dsp/core_probe_port.hpp"
#include "dsp/toslink_power.hpp"

namespace dsp {

/// Refuses with the analog supply off, during a firmware update and with the
/// core not running. A download is not told here: the task that owns the bus
/// carries out no command then.
// uses-cert: stamp GOLD D00D-58B6-D5B9-C928
class ChipToslinkConditions final : public mixer::IToslinkConditions {
public:
    /// All must outlive this object.
    // uses-cert: stamp GOLD D630-D712-A48D-6E72
    ChipToslinkConditions(const IAnalogPower& power, const ICoreProbe& probe,
                          const IUpdateActivity& update) noexcept
        : power_(power), probe_(probe), update_(update) {}

    /// The supply is asked first: without it the bus is not used.
    [[nodiscard]] std::optional<mixer::ToslinkRefusal> refusal()
        const override;

private:
    const IAnalogPower& power_;
    const ICoreProbe& probe_;
    const IUpdateActivity& update_;
};

}  // namespace dsp
