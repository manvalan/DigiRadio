// uses-cert: stamp-file GOLD 1801-3C0E-6B59-1EB5
/// @file
/// Composes the configuration of the board.

#include "setup_ap/board_ap_config.hpp"

#include <utility>

namespace setup_ap {

// uses-cert: stamp GOLD 2537-0050-7633-5704
BoardApConfig::BoardApConfig(const boot::IBoardApSecret& secret,
                             const core::MacAddress& mac) noexcept
    : secret_(secret), mac_(mac)
{
}

// uses-cert: stamp GOLD B7FA-2836-F770-3B20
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
