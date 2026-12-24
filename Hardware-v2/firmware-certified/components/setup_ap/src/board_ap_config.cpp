// uses-cert: stamp-file GOLD ED07-59B8-A5BF-AFE1
/// @file
/// Composes the configuration of the board.

#include "setup_ap/board_ap_config.hpp"

#include <utility>

namespace setup_ap {

// uses-cert: stamp GOLD DC88-44EC-AF77-8D2C
BoardApConfig::BoardApConfig(const boot::IBoardApSecret& secret,
                             const core::MacAddress& mac) noexcept
    : secret_(secret), mac_(mac)
{
}

// uses-cert: stamp GOLD 73CB-FE86-BF04-7335
std::expected<ApConfig, ApError> BoardApConfig::config() const
{
    const auto stored = secret_.read();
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
