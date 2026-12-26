// uses-cert: stamp-file GOLD 710C-7E7F-4EAB-FAE0
/// @file
/// Whether the network stack started, shared between the start that asks for
/// it and the health cards that show it.
#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <limits>
#include <string_view>

#include "boot/json_constants.hpp"

namespace boot {

/// What the start of the network stack gave.
enum class NetworkStackStatus : std::uint8_t {
    /// The stack started, or was not asked to start yet.
    Started,
    /// The stack failed to start.
    Failed,
    /// The network start failed and is being tried again: only with a
    /// confirmed image.
    Retrying,
};

/// Names of the states in JSON, in the order of NetworkStackStatus.
constexpr auto kNetworkStackStatusNames = std::to_array<std::string_view>({
    kJsonStackStarted,
    kJsonStackFailed,
    kJsonStackRetrying,
});

/// Failed starts of the network, counted up to the largest value it holds.
// uses-cert: stamp GOLD 3B59-0732-8018-31EC
class StackAttempts {
public:
    /// No failed start.
    constexpr StackAttempts() noexcept = default;

    /// The given count.
    // uses-cert: stamp GOLD A5DE-BA23-461B-C53A
    constexpr explicit StackAttempts(std::uint16_t count) noexcept
        : count_(count)
    {
    }

    /// One more, or the same once the count is full.
    // uses-cert: stamp GOLD 74FE-FB14-65B1-F3F0
    [[nodiscard]] constexpr StackAttempts next() const noexcept
    {
        if (count_ == std::numeric_limits<std::uint16_t>::max()) {
            return *this;
        }
        return StackAttempts(static_cast<std::uint16_t>(count_ + 1));
    }

    /// The count.
    // uses-cert: stamp GOLD B2DC-3FF2-F6E8-927B
    [[nodiscard]] constexpr std::uint16_t value() const noexcept
    {
        return count_;
    }

    /// Same count.
    [[nodiscard]] constexpr bool operator==(
        const StackAttempts&) const noexcept = default;

private:
    std::uint16_t count_ = 0;
};

/// The status and the failed starts, as a health card shows them.
// uses-cert: stamp GOLD F0A4-0A39-7502-4092
struct NetworkStackReport {
    /// What the last start gave.
    NetworkStackStatus status = NetworkStackStatus::Started;
    /// Failed starts in this boot.
    StackAttempts attempts{};
};

/// The status, written by the main and confirm tasks and read by the HTTP
/// and BLE tasks.
// uses-cert: stamp GOLD 6650-331E-3373-DDDD
class NetworkStackStatusCell {
public:
    /// Starts at Started: nothing has failed before the start.
    NetworkStackStatusCell() noexcept = default;

    /// Publishes what the start of the stack gave, and the failed starts.
    void set(NetworkStackStatus status,
             StackAttempts attempts = StackAttempts{}) noexcept;

    /// The status last published.
    [[nodiscard]] NetworkStackStatus get() const noexcept;

    /// The failed starts last published.
    [[nodiscard]] StackAttempts attempts() const noexcept;

private:
    std::atomic<NetworkStackStatus> status_{NetworkStackStatus::Started};
    std::atomic<StackAttempts> attempts_{};
};

}  // namespace boot
