// uses-cert: stamp-file GOLD 728D-C922-CCB6-176B
/// @file
/// The two strings of the safe image, written and committed once.

#include "boot_shell/nvs_safe_network_mirror.hpp"

#include <span>
#include <string_view>

#include "boot/partition_constants.hpp"
#include "boot_shell/shell_constants.hpp"
#include "boot_shell/wiped_text.hpp"

namespace boot_shell {

namespace {

/// Copies the text into a zeroed room that is longer than it, so that the
/// terminator stays.
// uses-cert: stamp GOLD 214B-85A9-43A5-FDF4
void place(std::string_view text, std::span<char> room) noexcept
{
    static_cast<void>(text.copy(room.data(), room.size() - 1));
}

}  // namespace

// uses-cert: stamp GOLD E3EF-B7EA-CB16-EAD3
NvsSafeNetworkMirror::NvsSafeNetworkMirror(IEspNvsApi& nvs,
                                           IEspNvsTextWriter& text) noexcept
    : nvs_(nvs), text_(text)
{
}

// uses-cert: stamp GOLD 5F15-4733-682B-8EEE
std::expected<void, boot::MirrorError> NvsSafeNetworkMirror::store(
    const boot::SafeCopyCredentials& credentials)
{
    const auto session = nvs_.open(boot::kSafeWifiNamespace,
                                   NvsAccess::ReadWrite);
    if (!session) {
        return std::unexpected(boot::MirrorError::OpenFailed);
    }
    const auto result = writeBoth(*session, credentials.network());
    nvs_.close(*session);
    return result;
}

/// The password is written only after the name, and the commit only after
/// both.
// uses-cert: stamp GOLD E766-9848-DB7D-1D4B
std::expected<void, boot::MirrorError> NvsSafeNetworkMirror::writeBoth(
    NvsSessionId session, const boot::WifiCredentials& network)
{
    WipedText<kSafeWifiSsidBufferBytes> ssid;
    WipedText<kSafeWifiPassBufferBytes> pass;
    place(network.ssid(), ssid.room());
    place(network.password().reveal(), pass.room());
    if (!text_.setString(session, boot::kSafeWifiSsidKey,
                         ssid.room().data()) ||
        !text_.setString(session, boot::kSafeWifiPassKey,
                         pass.room().data())) {
        return std::unexpected(boot::MirrorError::WriteFailed);
    }
    if (!nvs_.commit(session)) {
        return std::unexpected(boot::MirrorError::CommitFailed);
    }
    return {};
}

}  // namespace boot_shell
