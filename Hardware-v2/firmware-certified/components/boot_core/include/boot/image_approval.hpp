// uses-cert: stamp-file GOLD 4256-1098-71D0-9C17
/// @file
/// Port that tells whether the release site approves an image.
#pragma once

#include <cstdint>

#include "core/ids.hpp"

namespace boot {

/// Whether the site approves an image. Anything that leaves the approval
/// unknown, an error or a site out of reach included, is Withheld.
enum class ApprovalVerdict : std::uint8_t { Approved, Withheld };

/// The approval of an image, as published with the release. The read may
/// block on the network: it belongs to the confirm task, never to a handler
/// of the HTTP server.
// uses-cert: stamp GOLD BACD-6C54-AD0A-54A4
class IImageApproval {
public:
    /// Lets the concrete source release its resources.
    virtual ~IImageApproval() = default;

    /// The verdict on the image with this digest, the SHA-256 of its app
    /// descriptor.
    [[nodiscard]] virtual ApprovalVerdict approvalOf(
        const core::Sha256Digest& image) const = 0;
};

/// Approves nothing: stands in while the board has no way to read the site.
// uses-cert: stamp GOLD 357F-F0DA-E877-87CB
class NoImageApproval final : public IImageApproval {
public:
    /// Always Withheld.
    [[nodiscard]] ApprovalVerdict approvalOf(
        const core::Sha256Digest& image) const override;
};

}  // namespace boot
