// uses-cert: stamp-file GOLD A123-DD94-6876-C43C
/// @file
/// Lock of the I2S link that lets a state change overtake the transfers.
#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <optional>

namespace aio {

/// Serialises transfers and state changes of the link. A change waits for
/// the transfer in the driver, never for those that come after it: they are
/// refused, so a writer in a loop cannot hold a change back.
// uses-cert: stamp GOLD 7B96-CEFE-B9E6-3645
class LinkGuard {
public:
    /// Lock for one transfer, or nothing when a change waits.
    [[nodiscard]] std::optional<std::unique_lock<std::mutex>> forTransfer();

    /// Lock for one change of state. Transfers that ask while it waits, or
    /// were already queued, get nothing.
    [[nodiscard]] std::unique_lock<std::mutex> forChange();

private:
    /// Takes the lock, announcing the change while it waits.
    void lockAheadOfTransfers(std::unique_lock<std::mutex>& lock);

    /// Some change is waiting for the lock.
    [[nodiscard]] bool changeWaits() const noexcept;

    std::mutex mutex_;
    /// Changes that asked for the lock and do not hold it yet.
    std::atomic<std::uint8_t> changing_{0};
};

}  // namespace aio
