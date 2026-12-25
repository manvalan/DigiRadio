// uses-cert: stamp-file GOLD 0A7B-7005-879D-12F1
/// @file
/// The port that gives the bytes of a page, and the source of one page.
#pragma once

#include <cstddef>
#include <span>

#include "net_shell/page_envelope.hpp"
#include "net_shell/tagged_page.hpp"

namespace net_shell {

/// Gives the gzip bytes of the page to serve now.
// uses-cert: stamp GOLD 2D80-37BC-3662-2FA0
class IPageSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IPageSource() = default;

    /// The page, asked once for each request, on the server task. The bytes
    /// must stay valid and unchanged for the whole run: the route sends
    /// them after this call has returned.
    [[nodiscard]] virtual std::span<const std::byte> page()
        const noexcept = 0;
};

/// Always the same page, with the tag of its bytes.
// uses-cert: stamp GOLD 33AE-B962-C2B4-141A
class FixedPage final : public IPageSource, public ITaggedPageSource {
public:
    /// Gives the bytes, which must outlive the source. Their tag is
    /// computed here, once.
    // uses-cert: stamp GOLD 380A-1AAB-D5D6-3E4E
    explicit FixedPage(std::span<const std::byte> bytes)
        : image_(PageEnvelope::builtIn(bytes))
    {
    }

    /// The bytes given at construction.
    // uses-cert: stamp GOLD A800-CB44-87F8-4191
    [[nodiscard]] std::span<const std::byte> page() const noexcept override
    {
        return image_.body();
    }

    /// The bytes given at construction and their tag.
    // uses-cert: stamp GOLD 0D93-9DBF-745E-19F9
    [[nodiscard]] TaggedPage current() const noexcept override
    {
        return {image_.body(), image_.tag()};
    }

private:
    PageImage image_;
};

}  // namespace net_shell
