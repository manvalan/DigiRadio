// uses-cert: stamp-file GOLD 7D63-231A-AC07-A081
/// @file
/// One owner of the pads of U3 at a time: the identity watch or the fs task.
#pragma once

#include <mutex>
#include <optional>

#include "core/quantity.hpp"

namespace storage {

class U3PadLock;

/// Held while one user owns the pads; letting it go frees them. A moved
/// lease hands the pads on and frees nothing itself.
// uses-cert: stamp GOLD 33FD-84F0-27BF-7B40
class PadLease {
public:
    /// Frees the pads, unless they were handed on.
    ~PadLease();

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

    // uses-cert: stamp GOLD B537-0CFF-F047-5E21
    explicit PadLease(U3PadLock& lock) noexcept : lock_{&lock} {}

    U3PadLock* lock_;
};

/// Hands the pads of U3 to one user at a time. A user that does not get
/// them within its declared wait gives up: it never waits longer. A plain
/// mutex, tried again every kPadRetryStep, which the thread sanitizer
/// follows: it does not follow the timed lock of std::timed_mutex.
// uses-cert: stamp GOLD 8CF6-AE5F-EF5A-194A
class U3PadLock {
public:
    /// The lease, or nothing when another user kept the pads for longer
    /// than wait.
    [[nodiscard]] std::optional<PadLease> acquire(
        core::Delay<core::ms> wait);

private:
    friend class PadLease;

    /// Frees the pads. Only a lease calls it.
    // uses-cert: stamp GOLD 896D-867C-9D69-092C
    void release() noexcept { pads_.unlock(); }

    std::mutex pads_;
};

// uses-cert: stamp GOLD E6F3-2574-D9B2-B256
inline PadLease::~PadLease()
{
    if (lock_ != nullptr) {
        lock_->release();
    }
}

}  // namespace storage
