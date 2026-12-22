// uses-cert: stamp-file GOLD 7B70-D0F6-F855-33A7
/// @file
/// Save first, announce after.

#include "boot/announcing_credential_sink.hpp"

namespace boot {

// uses-cert: stamp GOLD 5749-4D13-9BDE-33D9
AnnouncingCredentialSink::AnnouncingCredentialSink(
    IWifiCredentialSink& inner, CredentialRevisionCell& revisions) noexcept
    : inner_(inner), revisions_(revisions)
{
}

// uses-cert: stamp GOLD 6D2E-9ABA-F8BF-C1DF
std::expected<void, CredError> AnnouncingCredentialSink::save(
    const WifiCredentials& credentials)
{
    return inner_.save(credentials).transform(
        [this] { revisions_.advance(); });
}

}  // namespace boot
