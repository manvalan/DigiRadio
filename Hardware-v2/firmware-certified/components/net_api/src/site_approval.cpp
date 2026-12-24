// uses-cert: stamp-file GOLD A92F-BEE7-F4F7-EC6A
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

/// Whether the list holds the image.
// uses-cert: stamp GOLD 741E-9A22-5890-B77D
bool lists(const std::vector<ImageDigest>& list, const ImageDigest& image)
{
    return std::ranges::find(list, image) != list.end();
}

}  // namespace

// uses-cert: stamp GOLD C5CC-7E90-F500-9763
SiteApproval::SiteApproval(const ISiteFetch& site, ExpectedRelease expected)
    : site_(site), manifest_(SiteUrl::manifest()),
      expected_(std::move(expected))
{
}

// uses-cert: stamp GOLD 3667-EB3D-A9E1-70C7
boot::ApprovalVerdict SiteApproval::approvalOf(
    const core::Sha256Digest& image) const
{
    const SiteApprovalOutcome found = ask(ImageDigest{image});
    outcome_ = found;
    return verdictOf(found);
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

// uses-cert: stamp GOLD 3DD7-FCA2-5134-E79F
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
    if (lists(manifest->released, image)) {
        return SiteApprovalOutcome::Released;
    }
    return lists(manifest->approved, image) ? SiteApprovalOutcome::Approved
                                            : SiteApprovalOutcome::NotListed;
}


// uses-cert: stamp GOLD 3C0F-B30E-B164-9E8A
boot::ApprovalVerdict verdictOf(SiteApprovalOutcome outcome) noexcept
{
    switch (outcome) {
    case SiteApprovalOutcome::Approved:
        return boot::ApprovalVerdict::Approved;
    case SiteApprovalOutcome::Released:
        return boot::ApprovalVerdict::Released;
    default:
        return boot::ApprovalVerdict::Withheld;
    }
}
}  // namespace api
