// uses-cert: stamp-file GOLD 4291-A255-721D-C8F7
/// @file
/// Port that tells whether the release site approves an image.
#pragma once

#include <cstdint>

#include "core/ids.hpp"

namespace boot {

/// Whether the site approves an image. Approved: on trial, it confirms after
/// the full hour. Released: tried by the owner, it confirms after the short
/// window. Anything that leaves the approval unknown, an error or a site out
/// of reach included, is Withheld.
enum class ApprovalVerdict : std::uint8_t { Approved, Withheld, Released };

/// The approval of an image, as published with the release. The confirm task
/// asks at every step, so the source it is given must answer without
/// waiting: composition gives it what the site read job has already found.
// uses-cert: stamp GOLD 2384-7647-7151-D629
class IImageApproval {
public:
    /// Lets the concrete source release its resources.
    virtual ~IImageApproval() = default;

    /// The verdict on the image with this digest, the SHA-256 appended to
    /// its binary.
    [[nodiscard]] virtual ApprovalVerdict approvalOf(
        const core::Sha256Digest& image) const = 0;
};

/// Approves nothing: stands in while the board has no way to read the site.
// uses-cert: stamp GOLD 035A-D59D-4172-5507
class NoImageApproval final : public IImageApproval {
public:
    /// Always Withheld.
    [[nodiscard]] ApprovalVerdict approvalOf(
        const core::Sha256Digest& image) const override;
};

}  // namespace boot
