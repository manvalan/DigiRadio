// uses-cert: stamp-file GOLD F407-EE6E-56C0-058A
/// @file
/// Port of the passphrase written on the board before it leaves the bench.
#pragma once

#include <optional>

#include "setup_ap/ap_passphrase.hpp"

namespace setup_ap {

/// Stands for boot::IBoardApSecret (request B-2) until boot declares it.
// uses-cert: stamp GOLD 6292-6CC2-1931-7F49
class IBoardApSecret {
public:
    /// Lets the concrete store release its resources.
    virtual ~IBoardApSecret() = default;

    /// The stored passphrase; none when the board was never prepared or the
    /// record cannot be read.
    [[nodiscard]] virtual std::optional<ApSecret> secret() const = 0;
};

}  // namespace setup_ap
