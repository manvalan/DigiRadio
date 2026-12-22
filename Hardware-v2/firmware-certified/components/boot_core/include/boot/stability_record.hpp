// uses-cert: stamp-file GOLD BD30-E0C9-3D36-2B50
/// @file
/// What became of the write that marks the boot as stable, shared by the
/// confirm task, which makes it, and the health card, which shows it.
#pragma once

#include <atomic>
#include <cstdint>
#include <string_view>

namespace boot {

/// Where the write of the stable boot stands. Only a Recorded one lets the
/// image be confirmed.
enum class StableWrite : std::uint8_t { Pending, Failed, Recorded };

/// Last outcome of the write; Pending until the stable uptime is reached.
// uses-cert: stamp GOLD 343F-E85E-CB6A-07F7
class StabilityRecord {
public:
    /// Takes the outcome of the write just tried.
    void record(StableWrite write) noexcept;

    /// The outcome last recorded.
    [[nodiscard]] StableWrite write() const noexcept;

private:
    std::atomic<StableWrite> write_ = StableWrite::Pending;
};

/// Name of the outcome in JSON.
[[nodiscard]] std::string_view stableWriteName(StableWrite write) noexcept;

}  // namespace boot
