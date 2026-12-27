// uses-cert: stamp-file GOLD B001-0CF6-19CD-3583
/// @file
/// The shutdown trace kept in memory in front of its store, so that the
/// health card reads it from any task without opening the store.
#pragma once

#include <atomic>
#include <cstdint>
#include <optional>

#include "power/ship_ports.hpp"

namespace power {

/// Forwards every record to the store and remembers what it holds. The
/// store is read once, by prime(), on the task that owns it.
// uses-cert: stamp GOLD AB38-1A8B-C361-57A8
class RememberedTrace final : public IShutdownTrace {
public:
    /// The store must outlive the trace. Nothing is read yet.
    // uses-cert: stamp GOLD 72D0-0B4B-6D2A-D40A
    explicit RememberedTrace(IShutdownTrace& store) noexcept : store_{store}
    {
    }

    /// Reads the store once: the trace left by the boot before.
    void prime();

    /// Records in the store; remembered only once the store kept it.
    [[nodiscard]] platform::PlatformStatus record(
        const ShutdownTrace& trace) override;

    /// The trace remembered; nothing before prime() or with no trace.
    [[nodiscard]] std::optional<ShutdownTrace> last() const override;

private:
    /// Remembers a trace, or nothing.
    void remember(const std::optional<ShutdownTrace>& trace) noexcept;

    IShutdownTrace& store_;
    /// The eight bytes of the trace; all ones, which decode to nothing,
    /// while there is none.
    std::atomic<std::uint64_t> bytes_{~std::uint64_t{0}};
};

}  // namespace power
