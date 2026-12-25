// uses-cert: stamp-file GOLD 7DD5-DE00-F336-9058
/// @file
/// One owner of the pads of U3 at a time: the identity watch or the fs task.
#pragma once

#include <mutex>
#include <optional>

#include "core/quantity.hpp"

namespace storage {

/// Held while one user owns the pads; letting it go frees them. A moved
/// lease hands the pads on and frees nothing itself.
// uses-cert: stamp GOLD CBD5-371F-7450-650E
class PadLease {
public:
    /// Frees the pads, unless they were handed on.
    // uses-cert: stamp GOLD F78F-6A3F-6976-D8EC
    ~PadLease()
    {
        if (lock_ != nullptr) {
            lock_->unlock();
        }
    }

    /// Takes the pads over from other.
    // uses-cert: stamp GOLD D7EE-D90B-C199-89B3
    PadLease(PadLease&& other) noexcept : lock_{other.lock_}
    {
        other.lock_ = nullptr;
    }

    /// A lease is never copied: two holders would free the pads twice.
    PadLease(const PadLease&) = delete;
    /// Nor copied over another.
    PadLease& operator=(const PadLease&) = delete;
    /// Nor moved over another, which would drop the pads it holds.
    PadLease& operator=(PadLease&&) = delete;

private:
    friend class U3PadLock;

    // uses-cert: stamp GOLD 8E1F-4208-4D1A-5B65
    explicit PadLease(std::timed_mutex& lock) noexcept : lock_{&lock} {}

    std::timed_mutex* lock_;
};

/// Hands the pads of U3 to one user at a time. A user that does not get
/// them within its declared wait gives up: it never waits longer.
// uses-cert: stamp GOLD 62E9-D9B9-ACF6-C680
class U3PadLock {
public:
    /// The lease, or nothing when another user kept the pads for longer
    /// than wait.
    [[nodiscard]] std::optional<PadLease> acquire(
        core::Delay<core::ms> wait);

private:
    std::timed_mutex lock_;
};

}  // namespace storage
