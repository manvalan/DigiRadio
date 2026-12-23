// uses-cert: stamp-file GOLD 8481-F1CB-B438-E6B3
/// @file
/// How little of its stack a task has left free. Each task asks about itself
/// and leaves the answer where any task may read it.
#pragma once

#include <atomic>
#include <cstdint>
#include <limits>
#include <optional>

#include "core/periodic.hpp"
#include "core/quantity.hpp"

namespace storage {

/// Seam to the scheduler.
// uses-cert: stamp GOLD 0D6A-90C2-8E38-8E32
class IStackGauge {
public:
    /// Implementations are released through this interface.
    virtual ~IStackGauge() = default;

    /// The least free stack the calling task ever had.
    [[nodiscard]] virtual core::Size<core::bytes> ownLeastFree() const = 0;
};

/// The last figure one task took of itself.
// uses-cert: stamp GOLD EF5E-53B0-0FD6-49C5
class StackMark {
public:
    /// Asks the gauge about the calling task and keeps the answer.
    void sample(const IStackGauge& gauge);

    /// The answer kept, or nothing before the first sample.
    [[nodiscard]] std::optional<core::Size<core::bytes>> read() const;

private:
    /// Stands for no sample: no stack is this large.
    static constexpr std::uint32_t kNone =
        std::numeric_limits<std::uint32_t>::max();

    std::atomic<std::uint32_t> free_{kNone};
};

/// A periodic work whose task samples its own stack after every tick.
// uses-cert: stamp GOLD 0364-30C8-63AD-AD6F
class StackSampledWork final : public core::IPeriodic {
public:
    /// All three must outlive this object.
    // uses-cert: stamp GOLD 0F03-C5F1-1421-379F
    StackSampledWork(core::IPeriodic& work, StackMark& mark,
                     const IStackGauge& gauge) noexcept
        : work_{work}, mark_{mark}, gauge_{gauge}
    {
    }

    /// Ticks the work, then samples.
    void tick(core::Instant<core::ms> now) override;

private:
    core::IPeriodic& work_;
    StackMark& mark_;
    const IStackGauge& gauge_;
};

}  // namespace storage
