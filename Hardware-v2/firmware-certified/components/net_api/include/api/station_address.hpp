// uses-cert: stamp-file GOLD A0F0-91B8-CCF9-BC9A
/// @file
/// Port to the address of the station on the home network.
#pragma once

#include <expected>
#include <optional>

#include "api/port_failure.hpp"
#include "core/ids.hpp"

namespace api {

/// The address of the board. A read changes nothing.
// uses-cert: stamp GOLD B6A3-2568-CE00-71DB
class IStationAddress {
public:
    /// Lets the concrete port release its resources.
    virtual ~IStationAddress() = default;

    /// The IPv4 address of the station, nothing while it has none.
    [[nodiscard]] virtual std::expected<std::optional<core::Ipv4Address>,
                                        PortFailure>
    address() const = 0;
};

}  // namespace api
