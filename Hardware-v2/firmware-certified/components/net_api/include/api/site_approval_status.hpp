// uses-cert: stamp-file GOLD DE81-762C-5429-BA49
/// @file
/// Port that tells what the last read of the release site found.
#pragma once

#include <cstdint>

namespace api {

/// What the last question to the release site ended with.
enum class SiteApprovalOutcome : std::uint8_t {
    /// Not asked in this boot, or the answer has not come yet.
    NotChecked,
    /// The manifest lists the image.
    Approved,
    /// The manifest is good and does not list the image.
    NotListed,
    /// The manifest could not be read.
    SiteUnreachable,
    /// What was read is not a manifest of this board and project.
    ManifestInvalid,
    /// The manifest lists the image as released: tried by the owner.
    Released
};

/// The last outcome. A read changes nothing.
// uses-cert: stamp GOLD E057-2A47-CBFE-CF18
class ISiteApprovalStatus {
public:
    /// Lets the concrete port release its resources.
    virtual ~ISiteApprovalStatus() = default;

    /// The outcome of the last question.
    [[nodiscard]] virtual SiteApprovalOutcome outcome() const noexcept = 0;
};

}  // namespace api
