// uses-cert: stamp-file GOLD 539F-BA12-0375-CD0D
/// @file
/// The page of the root: the setup page while the access point of the radio
/// is on, the normal page otherwise.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "net_shell/page_source.hpp"

namespace net_shell {

/// Whether the radio offers its own access point.
enum class AccessPointState : std::uint8_t {
    Off,
    On
};

/// Tells whether the access point is on.
// uses-cert: stamp GOLD CE66-60A9-2894-8FB1
class IAccessPointState {
public:
    /// Lets the concrete state release its resources.
    virtual ~IAccessPointState() = default;

    /// The state now. It is read on the server task while another task
    /// switches the access point, so the implementation must be safe for
    /// that, for example over a std::atomic.
    [[nodiscard]] virtual AccessPointState accessPoint()
        const noexcept = 0;
};

/// Chooses between two sources at every request.
// uses-cert: stamp GOLD B2CD-008B-98BE-11A7
class SwitchedPage final : public IPageSource {
public:
    /// The page with the access point off, the page with it on and the
    /// state; all must outlive this source.
    // uses-cert: stamp GOLD A2B5-1455-5F4A-0E5C
    SwitchedPage(const IPageSource& normal, const IPageSource& setup,
                 const IAccessPointState& ap) noexcept
        : normal_(normal), setup_(setup), ap_(ap)
    {
    }

    /// The page of the source chosen by the state now.
    // uses-cert: stamp GOLD 9168-E118-6C44-D207
    [[nodiscard]] std::span<const std::byte> page() const noexcept override
    {
        const bool offered = ap_.accessPoint() == AccessPointState::On;
        return offered ? setup_.page() : normal_.page();
    }

private:
    const IPageSource& normal_;
    const IPageSource& setup_;
    const IAccessPointState& ap_;
};

}  // namespace net_shell
