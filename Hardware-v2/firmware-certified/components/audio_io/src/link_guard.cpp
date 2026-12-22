// uses-cert: stamp-file GOLD 1C51-A012-5F31-0328
/// @file
/// The lock of the I2S link.
#include "aio/link_guard.hpp"

namespace aio {

// uses-cert: stamp GOLD A056-8F84-DE20-4CFC
std::optional<std::unique_lock<std::mutex>> LinkGuard::forTransfer()
{
    if (changeWaits()) {
        return std::nullopt;
    }
    std::unique_lock lock{mutex_};
    // A change may have asked while this transfer was queued on the lock.
    if (changeWaits()) {
        return std::nullopt;
    }
    return lock;
}

// uses-cert: stamp GOLD 848E-5F51-7066-720A
std::unique_lock<std::mutex> LinkGuard::forChange()
{
    std::unique_lock lock{mutex_, std::defer_lock};
    lockAheadOfTransfers(lock);
    return lock;
}

// uses-cert: stamp GOLD BA77-D082-0A3B-192F
void LinkGuard::lockAheadOfTransfers(std::unique_lock<std::mutex>& lock)
{
    ++changing_;
    lock.lock();
    --changing_;
}

// uses-cert: stamp GOLD A799-91FF-7445-4483
bool LinkGuard::changeWaits() const noexcept
{
    return changing_ > 0;
}

}  // namespace aio
