// uses-cert: stamp-file GOLD 8EA0-023C-4FAA-FFFD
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
// uses-cert: stamp GOLD AE12-4FA8-4EFB-43C7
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
// uses-cert: stamp GOLD E1A8-7FAE-FBD5-6EB6
class SwitchedPage final : public IPageSource {
public:
    /// The page with the access point off, the page with it on and the
    /// state; all must outlive this source.
    // uses-cert: stamp GOLD F1DF-0715-6E42-AC0D
    SwitchedPage(const IPageSource& normal, const IPageSource& setup,
                 const IAccessPointState& ap) noexcept
        : normal_(normal), setup_(setup), ap_(ap)
    {
    }

    /// The page of the source chosen by the state now.
    // uses-cert: stamp GOLD 0E4C-6A53-E15B-1A41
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
