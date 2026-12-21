// uses-cert: stamp-file GOLD 6B95-7CB4-867B-42B1
/// @file
/// Ports through which the rest of the radio asks for the sound.
#pragma once

#include <expected>

#include "svc/source_ports.hpp"

namespace svc {

/// Silences the radio for a while and brings it back.
// uses-cert: stamp GOLD B084-2AE9-0D3B-128A
class IStandby {
public:
    /// Lets the concrete standby release its resources.
    virtual ~IStandby() = default;

    /// Shuts the output until leave.
    [[nodiscard]] virtual std::expected<void, SourceError> enter() = 0;

    /// Ends standby; nothing happens when not in it.
    [[nodiscard]] virtual std::expected<void, SourceError> leave() = 0;
};

}  // namespace svc
