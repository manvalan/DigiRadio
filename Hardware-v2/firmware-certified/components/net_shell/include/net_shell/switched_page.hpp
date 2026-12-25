// uses-cert: stamp-file GOLD E7C4-D880-7F60-32CC
/// @file
/// The page of the root: the setup page while the access point of the radio
/// is on, the normal page otherwise.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "net_shell/page_source.hpp"
#include "net_shell/tagged_page.hpp"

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
// uses-cert: stamp GOLD DEC2-054F-39F1-5F0D
class SwitchedPage final : public IPageSource, public ITaggedPageSource {
public:
    /// The page with the access point off, the page with it on and the
    /// state; all must outlive this source.
    // uses-cert: stamp GOLD 704E-0A58-1BB9-AD2A
    SwitchedPage(const ITaggedPageSource& normal,
                 const ITaggedPageSource& setup,
                 const IAccessPointState& ap) noexcept
        : normal_(normal), setup_(setup), ap_(ap)
    {
    }

    /// The page and tag of the source chosen by the state now.
    // uses-cert: stamp GOLD C4E0-A4F5-4804-B3FB
    [[nodiscard]] TaggedPage current() const noexcept override
    {
        const bool offered = ap_.accessPoint() == AccessPointState::On;
        return offered ? setup_.current() : normal_.current();
    }

    /// The bytes of current().
    // uses-cert: stamp GOLD 44FF-04FB-6EDD-9649
    [[nodiscard]] std::span<const std::byte> page() const noexcept override
    {
        return current().bytes;
    }

private:
    const ITaggedPageSource& normal_;
    const ITaggedPageSource& setup_;
    const IAccessPointState& ap_;
};

}  // namespace net_shell
