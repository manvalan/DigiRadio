// uses-cert: stamp-file GOLD 88CE-27EB-4F32-A9BC
/// @file
/// Sink of the user's saves: stores the network and marks it newer.
#pragma once

#include <expected>

#include "boot/production_newer_mark.hpp"
#include "boot/wifi_credential_sink.hpp"
#include "boot/wifi_credentials.hpp"

namespace boot {

/// Saves through the production writer and, when that works, sets the mark.
/// A mark that cannot be written does not fail the save.
// uses-cert: stamp GOLD B943-1C36-4C19-E38B
class MarkingCredentialSink final : public IWifiCredentialSink {
public:
    /// The sink and the mark must outlive this one.
    MarkingCredentialSink(IWifiCredentialSink& inner,
                          IProductionNewerMark& mark) noexcept;

    /// The outcome of the inner sink.
    [[nodiscard]] std::expected<void, CredError> save(
        const WifiCredentials& credentials) override;

private:
    IWifiCredentialSink& inner_;
    IProductionNewerMark& mark_;
};

}  // namespace boot
