// uses-cert: stamp-file GOLD 9EC1-2868-DB75-B257
/// @file
/// Save first, mark after.

#include "boot/marking_credential_sink.hpp"

namespace boot {

// uses-cert: stamp GOLD BF19-1DA8-EC8A-2220
MarkingCredentialSink::MarkingCredentialSink(
    IWifiCredentialSink& inner, IProductionNewerMark& mark) noexcept
    : inner_(inner), mark_(mark)
{
}

// uses-cert: stamp GOLD 71AB-F56D-6194-C429
std::expected<void, CredError> MarkingCredentialSink::save(
    const WifiCredentials& credentials)
{
    return inner_.save(credentials).transform(
        [this] { static_cast<void>(mark_.set()); });
}

}  // namespace boot
