// uses-cert: stamp-file GOLD D785-4436-028E-F31A
/// @file
/// Composition of the read of the release site.
#pragma once

#include "api/site_approval.hpp"
#include "boot_shell/idf_site_api.hpp"
#include "boot_shell/idf_site_fetch.hpp"
#include "composition/site_read_job.hpp"
#include "core/monotonic_clock.hpp"

namespace firmware {

/// The approval of the release site: the HTTPS client, the bounded fetch, the
/// manifest verdict and the job that reads it on the long worker.
// uses-cert: stamp GOLD 3A53-0F99-7858-7424
struct SiteReading {
    /// Builds the reading over the board clock, which times its deadline,
    /// and the running image the site is asked about.
    SiteReading(const core::IMonotonicClock& clock,
                const boot::IRunningImage& image);

    /// HTTPS client of ESP-IDF.
    boot_shell::IdfSiteApi http;
    /// Bounded GET of the site.
    boot_shell::IdfSiteFetch fetch;
    /// Verdict of the manifest on the running image.
    api::SiteApproval approval;
    /// One read of it; the confirm task and the version route read its cell.
    composition::SiteReadJob job;
};

}  // namespace firmware
