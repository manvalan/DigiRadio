// uses-cert: stamp-file GOLD A960-5A51-E5F4-6FA1
/// @file
/// Periodic work of the sound profiles.
#pragma once

#include "core/periodic.hpp"
#include "core/point.hpp"
#include "svc/profile_book.hpp"

namespace svc_shell {

/// Moves the delayed writing of the profiles forward.
// uses-cert: stamp GOLD 650D-5009-9196-9400
class ProfileTicker final : public core::IPeriodic {
public:
    /// Works on the book, which must outlive the ticker.
    explicit ProfileTicker(svc::ProfileBook& book) noexcept;

    /// Lets the book do what is due.
    void tick(core::Instant<core::ms> now) override;

private:
    svc::ProfileBook& book_;
};

}  // namespace svc_shell
