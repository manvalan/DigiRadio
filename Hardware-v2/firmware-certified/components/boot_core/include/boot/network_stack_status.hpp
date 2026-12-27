// uses-cert: stamp-file GOLD 8FEF-4A96-4CED-6F9F
/// @file
/// Whether the network stack started, shared between the start that asks for
/// it and the health cards that show it.
#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <limits>
#include <string_view>

#include "boot/app_server_constants.hpp"
#include "boot/json_constants.hpp"

namespace boot {

/// What the start of the network stack gave.
enum class NetworkStackStatus : std::uint8_t {
    /// The stack started, or was not asked to start yet.
    Started,
    /// The stack failed to start.
    Failed,
    /// The network start failed and is being tried again: with a confirmed
    /// image, or with no safe image to leave for.
    Retrying,
};

/// Names of the states in JSON, in the order of NetworkStackStatus.
constexpr auto kNetworkStackStatusNames = std::to_array<std::string_view>({
    kJsonStackStarted,
    kJsonStackFailed,
    kJsonStackRetrying,
});

/// Whether the default event loop exists.
enum class EventLoopStatus : std::uint8_t {
    /// It exists, or was not asked for yet.
    Ready,
    /// It could not be created.
    Failed,
};

/// Names of the states in JSON, in the order of EventLoopStatus.
constexpr auto kEventLoopStatusNames = std::to_array<std::string_view>({
    kJsonEventLoopReady,
    kJsonStackFailed,
});

/// What the start of the application server gave.
enum class AppServerStatus : std::uint8_t {
    /// Not asked yet: the network is not up, or the services are not.
    Waiting,
    /// The server started, with its routes registered.
    Started,
    /// The start failed and is being tried again.
    Failed,
};

/// Names of the states in JSON, in the order of AppServerStatus.
constexpr auto kAppServerStatusNames = std::to_array<std::string_view>({
    kJsonAppServerWaiting,
    kJsonStackStarted,
    kJsonStackFailed,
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
// uses-cert: stamp GOLD F3C7-D558-2B49-1003
struct NetworkStackReport {
    /// What the last start gave.
    NetworkStackStatus status = NetworkStackStatus::Started;
    /// Failed starts in this boot.
    StackAttempts attempts{};
    /// What the start of the application server gave.
    AppServerStatus appServer = AppServerStatus::Waiting;
    /// Whether the default event loop exists.
    EventLoopStatus eventLoop = EventLoopStatus::Ready;
};

/// The status, written by the main and confirm tasks and read by the HTTP
/// and BLE tasks.
// uses-cert: stamp GOLD 90C7-AA10-CA9C-496A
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

    /// Publishes whether the default event loop exists.
    void setEventLoop(EventLoopStatus status) noexcept;

    /// The state of the event loop last published.
    [[nodiscard]] EventLoopStatus eventLoop() const noexcept;

    /// Publishes what the start of the application server gave.
    void setAppServer(AppServerStatus status) noexcept;

    /// The state of the application server last published.
    [[nodiscard]] AppServerStatus appServer() const noexcept;

private:
    std::atomic<NetworkStackStatus> status_{NetworkStackStatus::Started};
    std::atomic<StackAttempts> attempts_{};
    std::atomic<AppServerStatus> appServer_{AppServerStatus::Waiting};
    std::atomic<EventLoopStatus> eventLoop_{EventLoopStatus::Ready};
};

/// What a task asks before it uses the network: lwIP asserts, and the
/// board restarts, when it is called with the stack down.
// uses-cert: stamp GOLD 4CF6-4E30-B66C-8231
class NetworkUpGate {
public:
    /// Reads the status in the cell, which must outlive the gate.
    // uses-cert: stamp GOLD 248B-787F-3041-E978
    explicit NetworkUpGate(const NetworkStackStatusCell& stack) noexcept
        : stack_(stack)
    {
    }

    /// True only while the status is Started.
    // uses-cert: stamp GOLD A897-834C-859A-B796
    [[nodiscard]] bool isOpen() const noexcept
    {
        return stack_.get() == NetworkStackStatus::Started;
    }

private:
    const NetworkStackStatusCell& stack_;
};

}  // namespace boot
