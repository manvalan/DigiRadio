// uses-cert: stamp-file GOLD 7E77-A03D-6A47-6609
/// @file
/// Where the composition reads the Wi-Fi station address of the board.
#pragma once

#include <optional>

#include "net_shell/mdns_constants.hpp"

namespace composition {

/// Reads the factory address of the Wi-Fi station.
// uses-cert: stamp GOLD 5980-847C-CBDD-592A
class IStaMac {
public:
    /// Lets the concrete reader release its resources.
    virtual ~IStaMac() = default;

    /// The address, or nothing when the chip does not give it.
    [[nodiscard]] virtual std::optional<net_shell::MacAddress> read()
        const = 0;
};

/// Reads the address from the eFuse of the chip.
// uses-cert: stamp GOLD AADA-25BC-557B-96D2
class IdfStaMac final : public IStaMac {
public:
    [[nodiscard]] std::optional<net_shell::MacAddress> read() const override;
};

}  // namespace composition
