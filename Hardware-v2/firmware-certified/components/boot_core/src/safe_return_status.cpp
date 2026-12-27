// uses-cert: stamp-file GOLD AC19-E0FB-0969-F70D
/// @file
/// The atomic cell of the safe return status.

#include "boot/safe_return_status.hpp"

namespace boot {

// uses-cert: stamp GOLD 9421-82E9-406A-C013
void SafeReturnStatusCell::set(SafeReturnStatus status) noexcept
{
    status_.store(status, std::memory_order_relaxed);
}

// uses-cert: stamp GOLD 88C9-5139-8A48-E6B1
void SafeReturnStatusCell::clearSafeMissing() noexcept
{
    SafeReturnStatus missing = SafeReturnStatus::SafeMissing;
    status_.compare_exchange_strong(missing, SafeReturnStatus::NotFailed,
                                    std::memory_order_relaxed);
}

// uses-cert: stamp GOLD EDBA-CE6E-8B29-4965
SafeReturnStatus SafeReturnStatusCell::get() const noexcept
{
    return status_.load(std::memory_order_relaxed);
}

}  // namespace boot
