// uses-cert: stamp-file GOLD 2BFD-7994-27E3-5D0F
/// @file
/// One read of the manifest and its verdict on an image.

#include "api/site_approval.hpp"

#include <algorithm>
#include <string_view>
#include <utility>
#include <vector>

#include "api/release_constants.hpp"

namespace api {

namespace {

/// A failed read: only a body too long says something of the manifest.
// uses-cert: stamp GOLD 3A28-BFC4-657E-673A
SiteApprovalOutcome outcomeOfFailure(SiteFetchError error)
{
    return error == SiteFetchError::TooLarge
               ? SiteApprovalOutcome::ManifestInvalid
               : SiteApprovalOutcome::SiteUnreachable;
}

}  // namespace

// uses-cert: stamp GOLD C5CC-7E90-F500-9763
SiteApproval::SiteApproval(const ISiteFetch& site, ExpectedRelease expected)
    : site_(site), manifest_(SiteUrl::manifest()),
      expected_(std::move(expected))
{
}

// uses-cert: stamp GOLD 8CD9-2768-2190-891E
boot::ApprovalVerdict SiteApproval::approvalOf(
    const core::Sha256Digest& image) const
{
    const SiteApprovalOutcome found = ask(ImageDigest{image});
    outcome_ = found;
    return found == SiteApprovalOutcome::Approved
               ? boot::ApprovalVerdict::Approved
               : boot::ApprovalVerdict::Withheld;
}

// uses-cert: stamp GOLD 242E-4BFE-FC83-93B1
SiteApprovalOutcome SiteApproval::outcome() const noexcept
{
    return outcome_;
}

/// The buffer is on the heap: the stack of the confirm task is for TLS.
// uses-cert: stamp GOLD E7EE-CD56-26E9-A972
SiteApprovalOutcome SiteApproval::ask(const ImageDigest& image) const
{
    std::vector<std::byte> buffer(
        static_cast<std::size_t>(kManifestMaxBytes.value()) + 1);
    const auto body = site_.fetch(manifest_, buffer);
    if (!body) {
        return outcomeOfFailure(body.error());
    }
    return judge(*body, image);
}

// uses-cert: stamp GOLD 5121-1CAC-E234-FE30
SiteApprovalOutcome SiteApproval::judge(std::span<const std::byte> body,
                                        const ImageDigest& image) const
{
    const std::string_view text(
        reinterpret_cast<const char*>(body.data()), body.size());
    const auto manifest = parseReleaseManifest(text);
    if (!manifest || manifest->board != expected_.board ||
        manifest->image.project != expected_.project) {
        return SiteApprovalOutcome::ManifestInvalid;
    }
    const auto& approved = manifest->approved;
    return std::ranges::find(approved, image) != approved.end()
               ? SiteApprovalOutcome::Approved
               : SiteApprovalOutcome::NotListed;
}

}  // namespace api
