// uses-cert: stamp-file GOLD CBF8-3EA9-47AE-0479
/// @file
/// One owner of the pads of U3 at a time: the identity watch or the fs task.
#pragma once

#include <mutex>
#include <optional>

#include "core/quantity.hpp"

namespace storage {

/// Held while one user owns the pads; letting it go frees them. A moved
/// lease hands the pads on and frees nothing itself.
// uses-cert: stamp GOLD D46E-9848-55A9-A6AE
class PadLease {
public:
    /// Frees the pads, unless they were handed on.
    // uses-cert: stamp GOLD ECDF-8EF9-CD93-45C6
    ~PadLease()
    {
        if (lock_ != nullptr) {
            lock_->unlock();
        }
    }

    /// Takes the pads over from other.
    // uses-cert: stamp GOLD 26C2-C605-3B79-B7B3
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

    // uses-cert: stamp GOLD AE9B-0643-A980-E9E7
    explicit PadLease(std::timed_mutex& lock) noexcept : lock_{&lock} {}

    std::timed_mutex* lock_;
};

/// Hands the pads of U3 to one user at a time. A user that does not get
/// them within its declared wait gives up: it never waits longer.
// uses-cert: stamp GOLD 86A3-78AE-40B8-33B8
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
