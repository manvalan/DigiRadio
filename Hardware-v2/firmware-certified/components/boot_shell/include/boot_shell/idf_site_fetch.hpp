// uses-cert: stamp-file GOLD F939-CB58-3F4C-479B
/// @file
/// The release site read over the HTTPS client seam.
#pragma once

#include <cstddef>
#include <span>
#include <string>
#include <string_view>

#include "api/site_fetch.hpp"
#include "boot_shell/esp_site_api.hpp"
#include "core/monotonic_clock.hpp"

namespace boot_shell {

/// What the site is read through; the references outlive the adapter.
// uses-cert: stamp GOLD C3C0-60F3-CF68-3295
struct SiteFetchParts {
    /// The HTTPS client.
    IEspSiteApi& api;
    /// The clock of the deadline.
    const core::IMonotonicClock& clock;
    /// Address read instead of the one asked, in an emulator test build;
    /// empty in every release.
    std::string_view testUrl;
};

/// Reads status 200 bodies of the site within kSiteFetchDeadline. One task
/// at a time: the client has one request open.
// uses-cert: stamp GOLD 864D-81E1-95C0-BBBA
class IdfSiteFetch final : public api::ISiteFetch {
public:
    /// Reads through the given parts.
    // uses-cert: stamp GOLD 1360-430B-CE5F-53EA
    explicit IdfSiteFetch(const SiteFetchParts& parts) noexcept
        : parts_(parts)
    {
    }

    /// The body of the URL; see api::ISiteFetch.
    [[nodiscard]] std::expected<std::span<const std::byte>,
                                api::SiteFetchError>
    fetch(const api::SiteUrl& url,
          std::span<std::byte> buffer) const override;

private:
    using Body = std::expected<std::span<const std::byte>,
                               api::SiteFetchError>;

    [[nodiscard]] Body request(const std::string& url,
                               std::span<std::byte> buffer,
                               core::Instant<core::ms> deadline) const;
    [[nodiscard]] Body receive(std::span<std::byte> buffer,
                               core::Instant<core::ms> deadline) const;
    [[nodiscard]] Body ended(std::span<std::byte> read) const;
    [[nodiscard]] core::Delay<core::ms> left(
        core::Instant<core::ms> deadline) const;
    [[nodiscard]] api::SiteFetchError failureOf(
        EspCode code, core::Instant<core::ms> deadline) const;

    SiteFetchParts parts_;
};

}  // namespace boot_shell
