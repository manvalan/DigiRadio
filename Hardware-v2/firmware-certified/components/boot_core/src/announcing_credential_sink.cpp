// uses-cert: stamp-file GOLD EC65-F9EB-2DEC-1F43
/// @file
/// Save first, announce after.

#include "boot/announcing_credential_sink.hpp"

namespace boot {

// uses-cert: stamp GOLD 6513-A504-A91A-932B
AnnouncingCredentialSink::AnnouncingCredentialSink(
    IWifiCredentialSink& inner, CredentialRevisionCell& revisions) noexcept
    : inner_(inner), revisions_(revisions)
{
}

// uses-cert: stamp GOLD D9D8-40E5-73C3-424A
std::expected<void, CredError> AnnouncingCredentialSink::save(
    const WifiCredentials& credentials)
{
    return inner_.save(credentials).transform(
        [this] { revisions_.advance(); });
}

}  // namespace boot
