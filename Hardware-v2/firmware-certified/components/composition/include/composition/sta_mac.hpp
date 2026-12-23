// uses-cert: stamp-file GOLD BF48-EC8D-EB3A-02FF
/// @file
/// Where the composition reads the Wi-Fi station address of the board.
#pragma once

#include <optional>

#include "net_shell/mdns_constants.hpp"

namespace composition {

/// Reads the factory address of the Wi-Fi station.
// uses-cert: stamp GOLD 60D9-352C-CC44-BD42
class IStaMac {
public:
    /// Lets the concrete reader release its resources.
    virtual ~IStaMac() = default;

    /// The address, or nothing when the chip does not give it.
    [[nodiscard]] virtual std::optional<net_shell::MacAddress> read()
        const = 0;
};

/// Reads the address from the eFuse of the chip.
// uses-cert: stamp GOLD 653B-D690-25E7-2B35
class IdfStaMac final : public IStaMac {
public:
    [[nodiscard]] std::optional<net_shell::MacAddress> read() const override;
};

}  // namespace composition
