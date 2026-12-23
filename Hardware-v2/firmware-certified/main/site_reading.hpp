// uses-cert: stamp-file GOLD A01E-89D9-8BE4-8FD5
/// @file
/// Composition of the read of the release site.
#pragma once

#include "api/site_approval.hpp"
#include "boot_shell/idf_site_api.hpp"
#include "boot_shell/idf_site_fetch.hpp"
#include "core/monotonic_clock.hpp"

namespace firmware {

/// The approval of the release site: the HTTPS client, the bounded fetch and
/// the manifest verdict.
// uses-cert: stamp GOLD C497-B2C2-6679-7D83
struct SiteReading {
    /// Builds the reading over the board clock, which times its deadline.
    explicit SiteReading(const core::IMonotonicClock& clock);

    /// HTTPS client of ESP-IDF.
    boot_shell::IdfSiteApi http;
    /// Bounded GET of the site.
    boot_shell::IdfSiteFetch fetch;
    /// Verdict of the manifest on the running image.
    api::SiteApproval approval;
};

}  // namespace firmware
