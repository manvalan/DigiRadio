// uses-cert: stamp-file GOLD 637F-A4B7-70B6-DCEE
/// @file
/// Configuration of the access point of this board.
#pragma once

#include <expected>

#include "core/ids.hpp"
#include "setup_ap/ap_config.hpp"
#include "setup_ap/board_ap_secret.hpp"

namespace setup_ap {

/// Name from the board address, passphrase from the board record. Without a
/// usable passphrase there is no configuration, so no access point: it is
/// never opened without one.
// uses-cert: stamp GOLD 2710-A7BF-1DBE-B857
class BoardApConfig final : public IApConfigSource {
public:
    /// Reads the passphrase from the store, which must outlive this object;
    /// the address is the one printed on the label.
    BoardApConfig(const IBoardApSecret& secret,
                  const core::MacAddress& mac) noexcept;

    /// The configuration, reading the passphrase now.
    [[nodiscard]] std::expected<ApConfig, ApError> config() const override;

private:
    const IBoardApSecret& secret_;
    core::MacAddress mac_;
};

}  // namespace setup_ap
