// uses-cert: stamp-file GOLD A3D5-4F07-2FE9-F1F6
/// @file
/// The legacy key read through a read-only session.

#include "svc_shell/nvs_legacy_stations.hpp"

#include <expected>
#include <optional>
#include <string>
#include <vector>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_values.hpp"
#include "boot_shell/nvs_namespaces.hpp"
#include "boot_shell/nvs_read_only_session.hpp"
#include "svc/legacy_station_constants.hpp"

// The production must have no way to write the namespace it reads here.
static_assert(!boot_shell::isProductionNamespace(svc::kLegacyNamespace),
              "the legacy namespace must stay read only");

namespace svc_shell {

namespace {

using Text = std::expected<std::optional<std::string>, svc::LegacyReadError>;

/// What a failed open or read says about the list.
// uses-cert: stamp GOLD 6062-031D-C5CF-4655
Text failureOf(boot_shell::EspCode code)
{
    if (code == boot_shell::kEspErrNvsNotFound) {
        return std::nullopt;
    }
    return std::unexpected(code == boot_shell::kEspErrNvsInvalidLength
                               ? svc::LegacyReadError::TooLarge
                               : svc::LegacyReadError::ReadFailed);
}

}  // namespace

// uses-cert: stamp GOLD D8EA-464D-9E29-7F33
NvsLegacyStations::NvsLegacyStations(boot_shell::IEspNvsApi& nvs) noexcept
    : nvs_(nvs)
{
}

// uses-cert: stamp GOLD E4A2-3888-229E-26C0
Text NvsLegacyStations::read() const
{
    const auto session = nvs_.open(svc::kLegacyNamespace,
                                   boot_shell::NvsAccess::ReadOnly);
    if (!session) {
        return failureOf(session.error());
    }
    const boot_shell::NvsReadOnlySession guard(nvs_, *session);
    // One more byte for the terminator that NVS writes.
    std::vector<char> buffer(svc::kLegacyStationsMaxBytes + 1);
    const auto written = guard.readText(svc::kLegacyStationsKey, buffer);
    if (!written) {
        return failureOf(written.error());
    }
    return std::string(buffer.data(), *written - 1);
}

}  // namespace svc_shell
