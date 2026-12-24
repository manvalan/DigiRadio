// uses-cert: stamp-file GOLD 920B-0259-F5E6-5035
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
// uses-cert: stamp GOLD 287C-3453-AF0D-0180
SiteApprovalOutcome outcomeOfFailure(SiteFetchError error)
{
    return error == SiteFetchError::TooLarge
               ? SiteApprovalOutcome::ManifestInvalid
               : SiteApprovalOutcome::SiteUnreachable;
}

/// Whether the list holds the image.
// uses-cert: stamp GOLD 0FDA-20AB-3315-9390
bool lists(const std::vector<ImageDigest>& list, const ImageDigest& image)
{
    return std::ranges::find(list, image) != list.end();
}

}  // namespace

// uses-cert: stamp GOLD 8823-D06C-DC17-EDBF
SiteApproval::SiteApproval(const ISiteFetch& site, ExpectedRelease expected)
    : site_(site), manifest_(SiteUrl::manifest()),
      expected_(std::move(expected))
{
}

// uses-cert: stamp GOLD CE39-1403-B806-547B
boot::ApprovalVerdict SiteApproval::approvalOf(
    const core::Sha256Digest& image) const
{
    const SiteApprovalOutcome found = ask(ImageDigest{image});
    outcome_ = found;
    return verdictOf(found);
}

// uses-cert: stamp GOLD 7649-34F3-BB18-040F
SiteApprovalOutcome SiteApproval::outcome() const noexcept
{
    return outcome_;
}

/// The buffer is on the heap: the stack of the confirm task is for TLS.
// uses-cert: stamp GOLD 5331-0FD0-8BA0-420B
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

// uses-cert: stamp GOLD 4C81-7B7C-D49F-DE76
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


// uses-cert: stamp GOLD DD3D-0611-5FA2-049C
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
