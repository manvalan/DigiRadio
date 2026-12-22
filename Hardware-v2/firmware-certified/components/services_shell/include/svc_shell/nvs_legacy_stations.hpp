// uses-cert: stamp-file GOLD 309E-F188-9A04-7913
/// @file
/// The legacy station list in NVS, read only.
#pragma once

#include <expected>
#include <optional>
#include <string>

#include "boot_shell/esp_nvs_api.hpp"
#include "svc/legacy_stations_port.hpp"

namespace svc_shell {

/// Reads the one legacy key. It opens the legacy namespace for reading only
/// and calls nothing that stores, erases or commits.
// uses-cert: stamp GOLD DFF6-AF1E-C756-2DE7
class NvsLegacyStations final : public svc::ILegacyStations {
public:
    /// Works through the NVS seam, which must outlive the reader.
    explicit NvsLegacyStations(boot_shell::IEspNvsApi& nvs) noexcept;

    /// The stored text, or nothing when the legacy saved no list.
    [[nodiscard]] std::expected<std::optional<std::string>,
                                svc::LegacyReadError>
    read() const override;

private:
    boot_shell::IEspNvsApi& nvs_;
};

}  // namespace svc_shell
