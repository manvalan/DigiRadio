// uses-cert: stamp-file GOLD 8311-F123-F67D-9619
/// @file
/// Configuration of the access point of this board.
#pragma once

#include <expected>

#include "boot/board_ap_secret.hpp"
#include "core/ids.hpp"
#include "setup_ap/ap_config.hpp"

namespace setup_ap {

/// Name from the board address, passphrase from the board record. Without a
/// usable passphrase (missing, broken or unreadable) there is no
/// configuration, so no access point: it is never opened without one.
// uses-cert: stamp GOLD 932F-E98B-B066-5470
class BoardApConfig final : public IApConfigSource {
public:
    /// Reads the passphrase from the store, which must outlive this object;
    /// the address is the one printed on the label.
    BoardApConfig(const boot::IBoardApSecret& secret,
                  const core::MacAddress& mac) noexcept;

    /// The configuration, reading the passphrase now.
    [[nodiscard]] std::expected<ApConfig, ApError> config() const override;

private:
    const boot::IBoardApSecret& secret_;
    core::MacAddress mac_;
};

}  // namespace setup_ap
