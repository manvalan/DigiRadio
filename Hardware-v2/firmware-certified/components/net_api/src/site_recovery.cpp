// uses-cert: stamp-file GOLD A3C0-6046-8B43-3D14
/// @file
/// One read of the manifest for its recovery entry.

#include "api/site_recovery.hpp"

#include <cstddef>
#include <string_view>
#include <utility>
#include <vector>

#include "api/release_constants.hpp"
#include "api/release_manifest.hpp"

namespace api {

// uses-cert: stamp GOLD 8427-B618-A5C9-FED7
SiteRecovery::SiteRecovery(const ISiteFetch& site, ExpectedRelease expected)
    : site_(site), manifest_(SiteUrl::manifest()),
      expected_(std::move(expected))
{
}

/// The buffer is on the heap: the stack of the task is for TLS.
// uses-cert: stamp GOLD 4BBA-2CB2-ED36-C4B7
std::optional<recovery::RecoveryEntry> SiteRecovery::read() const
{
    std::vector<std::byte> buffer(
        static_cast<std::size_t>(kManifestMaxBytes.value()) + 1);
    const auto body = site_.fetch(manifest_, buffer);
    if (!body) {
        return std::nullopt;
    }
    auto manifest = parseReleaseManifest(std::string_view(
        reinterpret_cast<const char*>(body->data()), body->size()));
    if (!manifest || manifest->board != expected_.board ||
        manifest->image.project != expected_.project) {
        return std::nullopt;
    }
    return std::move(manifest->recovery);
}

}  // namespace api
