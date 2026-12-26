// uses-cert: stamp-file GOLD 5E7D-34FC-7269-5FA9
/// @file
/// The format port the web side holds from the start, bound to the
/// filesystem once U3 has one.
#pragma once

#include <atomic>
#include <expected>

#include "api/fs_control.hpp"

namespace storage_health {

/// api::IFsControl that answers Unavailable until a control is attached,
/// then passes every request on. Safe between tasks: the route may run
/// while the boot attaches.
// uses-cert: stamp GOLD ED82-AC65-10F8-1366
class LateFsControl final : public api::IFsControl {
public:
    /// Passes the requests to the control from now on; it must outlive
    /// this object.
    // uses-cert: stamp GOLD 8634-E43A-C28B-4F01
    void attach(api::IFsControl& control) noexcept { control_.store(&control); }

    [[nodiscard]] std::expected<void, api::PortFailure> requestFormat(
        const platform::ExplicitCommand& command) override;

private:
    std::atomic<api::IFsControl*> control_{nullptr};
};

}  // namespace storage_health
