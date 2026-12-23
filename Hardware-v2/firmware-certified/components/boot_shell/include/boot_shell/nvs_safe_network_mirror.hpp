// uses-cert: stamp-file GOLD 543E-97E1-BB34-F99E
/// @file
/// The only writer of the safe Wi-Fi namespace.
#pragma once

#include <expected>

#include "boot/safe_network_mirror.hpp"
#include "boot_shell/esp_nvs_api.hpp"
#include "boot_shell/esp_nvs_text_writer.hpp"

namespace boot_shell {

/// Stores the name and the password of the network as the two strings the
/// safe image reads, with one commit after both. It takes no namespace and
/// no key, erases nothing and keeps no copy of the password.
// uses-cert: stamp GOLD 1353-78AA-FAC2-8120
class NvsSafeNetworkMirror final : public boot::ISafeNetworkMirror {
public:
    /// Writes through the two seams, which must outlive the mirror.
    NvsSafeNetworkMirror(IEspNvsApi& nvs, IEspNvsTextWriter& text) noexcept;

    /// Stores both values; after a failure nothing is committed.
    [[nodiscard]] std::expected<void, boot::MirrorError> store(
        const boot::SafeCopyCredentials& credentials) override;

private:
    [[nodiscard]] std::expected<void, boot::MirrorError> writeBoth(
        NvsSessionId session, const boot::WifiCredentials& network);

    IEspNvsApi& nvs_;
    IEspNvsTextWriter& text_;
};

}  // namespace boot_shell
