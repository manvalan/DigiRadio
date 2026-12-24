// uses-cert: stamp-file GOLD EC6F-6A44-84AA-5FF4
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
// uses-cert: stamp GOLD D39B-232C-8915-F82E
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
