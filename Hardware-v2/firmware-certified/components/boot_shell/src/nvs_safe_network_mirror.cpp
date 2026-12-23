// uses-cert: stamp-file GOLD C2E7-46C3-F5E1-5810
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
// uses-cert: stamp GOLD 81D6-49B3-F24A-6A85
void place(std::string_view text, std::span<char> room) noexcept
{
    static_cast<void>(text.copy(room.data(), room.size() - 1));
}

}  // namespace

// uses-cert: stamp GOLD 663B-5C37-B978-9AA5
NvsSafeNetworkMirror::NvsSafeNetworkMirror(IEspNvsApi& nvs,
                                           IEspNvsTextWriter& text) noexcept
    : nvs_(nvs), text_(text)
{
}

// uses-cert: stamp GOLD B774-2B89-DF64-BA4B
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
// uses-cert: stamp GOLD E058-E2FF-9F7A-4ED0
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
