// uses-cert: stamp-file GOLD CB8E-73C2-E828-FE73
/// @file
/// The port that gives a page route its page, and the source of one page.
#pragma once

#include <cstddef>
#include <span>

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

/// Always the same page.
// uses-cert: stamp GOLD 32B8-12FA-36CA-9C58
class FixedPage final : public IPageSource {
public:
    /// Gives the bytes, which must outlive the source.
    // uses-cert: stamp GOLD 4048-1C9F-BBDD-A545
    explicit FixedPage(std::span<const std::byte> bytes) noexcept
        : bytes_(bytes)
    {
    }

    /// The bytes given at construction.
    // uses-cert: stamp GOLD EA95-763E-D5EB-198C
    [[nodiscard]] std::span<const std::byte> page() const noexcept override
    {
        return bytes_;
    }

private:
    std::span<const std::byte> bytes_;
};

}  // namespace net_shell
