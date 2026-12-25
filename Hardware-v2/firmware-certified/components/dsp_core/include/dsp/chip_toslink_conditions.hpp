// uses-cert: stamp-file GOLD D11C-5130-A85D-1B23
/// @file
/// When the optical transmitter may be touched, from supply and core.
#pragma once

#include <optional>

#include "dsp/analog_power.hpp"
#include "dsp/core_probe_port.hpp"
#include "dsp/toslink_power.hpp"

namespace dsp {

/// Refuses with the analog supply off and with the core not running. A
/// download or an update in course is not told here: the task that owns the
/// bus carries out no command then.
// uses-cert: stamp GOLD 5238-8F53-2C54-3DA8
class ChipToslinkConditions final : public mixer::IToslinkConditions {
public:
    /// Both must outlive this object.
    // uses-cert: stamp GOLD 91AE-35D3-B59B-7B1A
    ChipToslinkConditions(const IAnalogPower& power,
                          const ICoreProbe& probe) noexcept
        : power_(power), probe_(probe) {}

    /// The supply is asked first: without it the bus is not used.
    [[nodiscard]] std::optional<mixer::ToslinkRefusal> refusal()
        const override;

private:
    const IAnalogPower& power_;
    const ICoreProbe& probe_;
};

}  // namespace dsp
