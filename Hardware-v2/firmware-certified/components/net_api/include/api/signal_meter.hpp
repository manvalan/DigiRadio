// uses-cert: stamp-file GOLD 72FB-0F27-94A2-EBB4
/// @file
/// Port to the signal quality, given by the owner of the radio.
#pragma once

#include <expected>

#include "api/follow_views.hpp"
#include "api/port_failure.hpp"

namespace api {

/// The quality of the signal.
// uses-cert: stamp GOLD 957D-1E36-36DE-7D09
class ISignalMeter {
public:
    /// Lets the concrete port release its resources.
    virtual ~ISignalMeter() = default;

    /// The last measure, from memory and within kPortReplyTimeoutMs: no
    /// command reaches the tuner. AnalogOff with the analog section off.
    [[nodiscard]] virtual std::expected<SignalQualityView, PortFailure>
    quality() const = 0;
};

}  // namespace api
