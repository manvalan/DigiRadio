// uses-cert: stamp-file GOLD E688-2B83-9CFB-2A36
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
// uses-cert: stamp GOLD 11BC-25AB-5D49-FAE4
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

// uses-cert: stamp GOLD AF31-5B7F-FE8D-2C06
NvsLegacyStations::NvsLegacyStations(boot_shell::IEspNvsApi& nvs) noexcept
    : nvs_(nvs)
{
}

// uses-cert: stamp GOLD 94B4-096B-32CE-D7DB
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
