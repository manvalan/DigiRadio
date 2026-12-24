// uses-cert: stamp-file GOLD A1C2-7C6D-AFD7-73F7
/// @file
/// Port to the soft standby of the radio, given by the owner of the services.
#pragma once

#include <cstdint>
#include <expected>

#include "api/port_failure.hpp"

namespace api {

/// Whether the radio plays or waits muted.
enum class PowerState : std::uint8_t { On, Standby };

/// Mutes and wakes the radio. Every method answers within
/// kPortReplyTimeoutMs and never powers the analog section.
// uses-cert: stamp GOLD 0D65-1B06-7D65-5DD6
class IStandbyControl {
public:
    /// Lets the concrete port release its resources.
    virtual ~IStandbyControl() = default;

    /// The state in force, from memory.
    [[nodiscard]] virtual std::expected<PowerState, PortFailure> state()
        const = 0;

    /// Changes the state. Waking with the analog section off is AnalogOff.
    [[nodiscard]] virtual std::expected<void, PortFailure> set(
        PowerState wanted) = 0;
};

}  // namespace api
