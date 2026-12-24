// uses-cert: stamp-file GOLD EE70-43A5-0B69-D2D1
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
// uses-cert: stamp GOLD 5F8A-48BB-F977-7475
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
// uses-cert: stamp GOLD 201F-8EF6-F7DB-65EE
class IdfSiteFetch final : public api::ISiteFetch {
public:
    /// Reads through the given parts.
    // uses-cert: stamp GOLD 3DE1-A8DD-8753-E7BA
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
