// uses-cert: stamp-file GOLD 8B91-D4B0-64EB-6A25
/// @file
/// A page together with its tag, for answers that carry an ETag.
#pragma once

#include <cstddef>
#include <span>

#include "net_shell/page_tag.hpp"

namespace net_shell {

/// The gzip bytes of the page to serve and the tag of those bytes.
// uses-cert: stamp GOLD 3CAB-4BC8-12D2-BCF8
struct TaggedPage {
    /// The gzip page.
    std::span<const std::byte> bytes;
    /// The tag of exactly these bytes.
    PageTag tag;
};

/// Gives the page to serve now with its tag, in one call, so that the two
/// always belong to the same page.
// uses-cert: stamp GOLD B2F1-1721-C327-506B
class ITaggedPageSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~ITaggedPageSource() = default;

    /// The page and its tag, asked once for each request on the server
    /// task, with the same lifetime rule as IPageSource::page().
    [[nodiscard]] virtual TaggedPage current() const noexcept = 0;
};

}  // namespace net_shell
