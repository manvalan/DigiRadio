// uses-cert: stamp-file GOLD B4AE-B1BA-B078-1ADC
/// @file
/// The port that gives a page route its page, and the source of one page.
#pragma once

#include <cstddef>
#include <span>

namespace net_shell {

/// Gives the gzip bytes of the page to serve now.
// uses-cert: stamp GOLD A6A5-0CDD-61CE-8AE4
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
// uses-cert: stamp GOLD 77BD-B698-C414-CB6C
class FixedPage final : public IPageSource {
public:
    /// Gives the bytes, which must outlive the source.
    // uses-cert: stamp GOLD A635-1E0E-C707-CCE0
    explicit FixedPage(std::span<const std::byte> bytes) noexcept
        : bytes_(bytes)
    {
    }

    /// The bytes given at construction.
    // uses-cert: stamp GOLD 7C65-8F1F-A4D7-0382
    [[nodiscard]] std::span<const std::byte> page() const noexcept override
    {
        return bytes_;
    }

private:
    std::span<const std::byte> bytes_;
};

}  // namespace net_shell
