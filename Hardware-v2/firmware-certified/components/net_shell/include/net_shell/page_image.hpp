// uses-cert: stamp-file GOLD 28D9-8AA0-9C54-C955
/// @file
/// A page whose bytes have been checked against their CRC.
#pragma once

#include <cstddef>
#include <span>

#include "net_shell/page_tag.hpp"

namespace net_shell {

class PageEnvelope;

/// The gzip bytes of a page and their tag. Only PageEnvelope makes one,
/// after it has checked the bytes, so a PageImage always matches its tag.
/// It does not own the bytes: they must outlive it.
// uses-cert: stamp GOLD 96BB-AD6C-666D-23E5
class PageImage {
public:
    /// The gzip page, without the envelope.
    // uses-cert: stamp GOLD 57AB-52BF-6EB6-E2B2
    [[nodiscard]] std::span<const std::byte> body() const noexcept
    {
        return body_;
    }

    /// The tag of the page.
    // uses-cert: stamp GOLD 68F2-01B1-1604-3AD3
    [[nodiscard]] PageTag tag() const noexcept { return tag_; }

private:
    friend class PageEnvelope;

    // uses-cert: stamp GOLD 7173-13EB-BE16-6B6E
    PageImage(std::span<const std::byte> body, PageTag tag) noexcept
        : body_(body), tag_(tag)
    {
    }

    std::span<const std::byte> body_;
    PageTag tag_;
};

}  // namespace net_shell
