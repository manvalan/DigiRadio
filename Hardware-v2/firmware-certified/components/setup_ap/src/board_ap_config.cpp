// uses-cert: stamp-file GOLD 74CE-390A-ED7F-542C
/// @file
/// Composes the configuration of the board.

#include "setup_ap/board_ap_config.hpp"

#include <utility>

namespace setup_ap {

// uses-cert: stamp GOLD 652D-FCF8-75A9-C123
BoardApConfig::BoardApConfig(const IBoardApSecret& secret,
                             const core::MacAddress& mac) noexcept
    : secret_(secret), mac_(mac)
{
}

// uses-cert: stamp GOLD 3072-9313-6A1B-E5A9
std::expected<ApConfig, ApError> BoardApConfig::config() const
{
    const std::optional<ApSecret> stored = secret_.secret();
    if (!stored) {
        return std::unexpected(ApError::NoSecret);
    }
    auto passphrase = ApPassphrase::make(stored->view());
    if (!passphrase) {
        return std::unexpected(ApError::NoSecret);
    }
    return ApConfig{ApSsid::forBoard(mac_), std::move(*passphrase)};
}

}  // namespace setup_ap
