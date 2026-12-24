// uses-cert: stamp-file GOLD DAD2-7983-7B62-1F9A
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

}  // namespace

// uses-cert: stamp GOLD 8823-D06C-DC17-EDBF
SiteApproval::SiteApproval(const ISiteFetch& site, ExpectedRelease expected)
    : site_(site), manifest_(SiteUrl::manifest()),
      expected_(std::move(expected))
{
}

// uses-cert: stamp GOLD 891E-FD47-CFE8-FD5C
boot::ApprovalVerdict SiteApproval::approvalOf(
    const core::Sha256Digest& image) const
{
    const SiteApprovalOutcome found = ask(ImageDigest{image});
    outcome_ = found;
    return found == SiteApprovalOutcome::Approved
               ? boot::ApprovalVerdict::Approved
               : boot::ApprovalVerdict::Withheld;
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

// uses-cert: stamp GOLD B551-5573-E9AA-28FA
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
